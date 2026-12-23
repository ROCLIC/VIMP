# ROCLIC
"""Supervise a locally configured VIMP dedicated server."""
from collections import deque
import json
import os
import pathlib
import secrets
import sqlite3
import subprocess
import tempfile
import threading
import time

from directory_store import DirectoryConflict
from game_invite import issue, read_key
from status_file import RETRY_DELAY_SECONDS, WINDOWS_RETRY_SECONDS


class ManagedServer:
    def __init__(self, bin_dir, config, resources=None, join_key=None, world="demo", *,
                 store=None, entry=None, world_capacity=None, demo_vehicles=None, vehicle_db=None):
        suffix = ".exe" if os.name == "nt" else ""
        self.executable = pathlib.Path(bin_dir).resolve() / ("vimp-server" + suffix)
        self.config = pathlib.Path(config).resolve()
        self.resources = pathlib.Path(resources).resolve() if resources else None
        self.join_key = pathlib.Path(join_key).resolve() if join_key else None
        self.world = world
        self.world_capacity = world_capacity
        if world != "demo" and (demo_vehicles is not None or vehicle_db is not None):
            raise ValueError("Vehicle options require the demo world")
        if demo_vehicles is not None and (type(demo_vehicles) is not int or not 1 <= demo_vehicles <= 32):
            raise ValueError("Demo vehicles must be an integer in 1..32")
        self.demo_vehicles = demo_vehicles
        self.vehicle_db = pathlib.Path(vehicle_db).resolve() if vehicle_db is not None else None
        if self.vehicle_db is not None and self.vehicle_db.is_dir():
            raise ValueError("Expected a file path for the vehicle database")
        minimum_capacity = (demo_vehicles or 1) + 1 if world == "demo" else 1
        # The dedicated server enforces the lower limit when spatial interest is off.
        if world_capacity is not None and (
            type(world_capacity) is not int or not minimum_capacity <= world_capacity <= 1024
        ):
            raise ValueError("World capacity must fit the selected scenario")
        self.store = store
        self.entry = entry
        if entry is not None:
            store.validate_id(entry)
            if not any(row["id"] == entry for row in store.list_servers(include_offline=True)):
                raise ValueError("Expected an enrolled directory entry for the managed server")
        if not self.executable.is_file() or not self.config.is_file():
            raise ValueError("Expected the VIMP dedicated executable and an existing configuration")
        if self.resources is not None and not self.resources.is_dir():
            raise ValueError("Expected a resource directory")
        if self.join_key is not None:
            read_key(self.join_key)

        self.lock = threading.Lock()
        self.control_lock = threading.Lock()
        self.schedule_clock = time.monotonic
        self.scheduled = None
        self.generation = None
        self.sequence = 0
        self.process = None
        self.worker = None
        self.directory = None
        self.state = "stopped"
        self.logs = deque(maxlen=120)
        self.status = None
        self.error = None
        self.exit_code = None
        self.run = 0
        self.started_at = None
        self.deadline = None
        self.restart_pending = False
        self.closing = False
        self.next_announcement = 0.0
        self.announcement_failed = False

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()

    def action(self, verb):
        with self.lock:
            if self.closing:
                raise DirectoryConflict("Supervisor is shutting down")
            if verb == "start" and self.process is None:
                self._start()
            elif verb in {"stop", "restart"} and self.state in {"starting", "running"}:
                self.restart_pending = verb == "restart"
                self._stop()
            else:
                raise DirectoryConflict("Operation unavailable for current server state")

    def schedule(self, generation, seconds, audit):
        if type(seconds) is not int or not 0 <= seconds <= 604800:
            raise ValueError("Invalid restart delay")
        with self.lock:
            if self.state != "running" or generation != self.generation or self.closing:
                raise DirectoryConflict("Instance changed")
            if not seconds and not self.scheduled:
                raise DirectoryConflict("No scheduled restart")
            audit("reschedule" if self.scheduled and seconds else "schedule" if seconds else "cancel")
            self.scheduled = {"deadline": self.schedule_clock() + seconds, "at": int(time.time()) + seconds,
                              "audit": lambda: audit("scheduled_restart")} if seconds else None

    def snapshot(self):
        with self.lock:
            status = self.status
            frame = self._frame() if self.state == "running" else {}
            return {
                "state": self.state, "run": self.run, "started_at": self.started_at,
                "pid": self.process.pid if self.process else None, "config": self.config.name, "world": self.world,
                "world_capacity": self.world_capacity,
                "demo_vehicles": (self.demo_vehicles or 1) if self.world == "demo" else None,
                "vehicle_persistence": self.vehicle_db is not None,
                "players": status["players"] if status else None,
                "capacity": status["capacity"] if status else None,
                "sampled_at": status["sampled_at"] if status else None,
                "exit_code": self.exit_code, "error": self.error,
                "invitations": self.join_key is not None,
                "entry": self.entry,
                "generation": self.generation,
                "restart_at": self.scheduled["at"] if self.scheduled else None,
                "metrics": frame.get("metrics"),
                "roster": frame.get("roster", []),
                "resources": frame.get("resources", []),
                "announcement_failed": self.announcement_failed,
                "uptime_seconds": max(0, int(time.monotonic() - self.started_clock)) if self.process else 0,
                "restart_pending": self.restart_pending, "logs": list(self.logs),
            }

    def _frame(self):
        if not self.directory:
            return {}
        try:
            with (pathlib.Path(self.directory.name) / "panel.json").open("rb") as stream:
                raw = stream.read(1048577)
            if len(raw) <= 1048576:
                frame = json.loads(raw)
                if isinstance(frame, dict):
                    return frame
        except (OSError, ValueError, RecursionError):
            pass
        return {}

    def control(self, generation, **command):
        with self.control_lock:
            with self.lock:
                if self.state != "running" or self.generation != generation:
                    raise DirectoryConflict("Instance changed")
                self.sequence += 1
                sequence = self.sequence
                root = pathlib.Path(self.directory.name)
                data = json.dumps(dict(command, sequence=sequence)).encode("ascii")
                if len(data) > 1024:
                    raise ValueError("Request too large")
                temp = root / "command.pending"
                temp.write_bytes(data)
                target = command.get("resource") or command.get("name") or command.get("session")
                tag = f"[PANEL] run {self.run} #{sequence} {command['action']} {target}"
            # Windows readers may temporarily deny replacement. Retry only the
            # unpublished file, never a command that may already be executing.
            started = time.monotonic()
            deadline = started + 3
            while True:
                with self.lock:
                    if self.state != "running" or self.generation != generation:
                        raise DirectoryConflict("Instance changed")
                    try:
                        temp.replace(root / "request.json")
                    except OSError as error:
                        remaining = started + WINDOWS_RETRY_SECONDS - time.monotonic()
                        if (os.name != "nt" or getattr(error, "winerror", None) not in (5, 32, 33)
                                or remaining <= 0):
                            self.logs.append(tag + " NOT PUBLISHED")
                            raise
                    else:
                        self.logs.append(tag + " ...")
                        break
                time.sleep(min(RETRY_DELAY_SECONDS, remaining))
            while time.monotonic() < deadline:
                time.sleep(0.05)
                with self.lock:
                    if self.generation != generation or self.state != "running":
                        break
                    frame = self._frame()
                    if frame.get("sequence") == sequence:
                        accepted = frame.get("accepted") is True
                        self.logs.append(tag + (" OK" if accepted else " REJECTED"))
                        if not accepted:
                            raise DirectoryConflict("Action rejected")
                        return sequence
            with self.lock:
                self.logs.append(tag + " UNCONFIRMED")
            raise DirectoryConflict("Missing acknowledgement")

    def invite(self, name, seconds):
        if type(seconds) is not int or not 1 <= seconds <= 300:
            raise ValueError("Invitation lifetime must be 1..300 seconds")
        with self.lock:
            if self.state != "running" or self.join_key is None:
                raise DirectoryConflict("Invitations require a running private server")
            if self.entry and self.store.blocked(self.entry, name):
                raise DirectoryConflict("Access suspended")
            return issue(read_key(self.join_key), pathlib.Path(self.directory.name) / "status.json", name, seconds)

    # ROCLIC
    def _start(self):
        directory = tempfile.TemporaryDirectory(prefix="vimp-managed-")
        root = pathlib.Path(directory.name)
        lease = root / "lease"
        status = root / "status.json"
        self.scheduled = None
        self.run += 1
        self.generation = secrets.token_hex(12)
        self.sequence = 0
        self.started_at = int(time.time())
        self.started_clock = time.monotonic()
        self.status = None
        self.exit_code = None
        self.error = None
        self.state = "starting"
        self.next_announcement = 0.0
        self.logs.append(f"[PANEL] Starting server · run {self.run}")
        try:
            lease.touch(exist_ok=False)
            command = [self.executable, "--config", self.config, "--world", self.world, "--status-file", status,
                       "--supervisor-lease", lease, "--panel-control", "1"]
            if self.world_capacity is not None:
                command += ["--world-capacity", str(self.world_capacity)]
            if self.demo_vehicles is not None:
                command += ["--demo-vehicles", str(self.demo_vehicles)]
            if self.vehicle_db is not None:
                command += ["--vehicle-db", self.vehicle_db]
            if self.resources is not None:
                command += ["--resources", self.resources]
            if self.join_key is not None:
                command += ["--join-key", self.join_key]
                if self.entry:
                    command += ["--moderation-db", self.store.database.resolve(), "--ban-scope", self.entry]
            environment = {name: value for name, value in os.environ.items()
                           if name.upper() not in {"VIMP_JOIN_TICKET", "VIMP_DIRECTORY_TOKEN"}}
            process = subprocess.Popen(
                command, cwd=self.executable.parent.parent, env=environment, stdin=subprocess.DEVNULL,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding="utf-8", errors="replace",
                creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0,
            )
        except OSError as error:
            directory.cleanup()
            self.error = "spawn_failed"
            self.state = "failed"
            self.logs.append(f"[PANEL] Could not start: {error.strerror or type(error).__name__}")
            return
        self.directory = directory
        self.process = process
        self.deadline = time.monotonic() + 12
        self.worker = threading.Thread(target=self._monitor, args=(process, lease, status), daemon=True)
        self.worker.start()

    def _stop(self):
        self.scheduled = None
        self.state = "stopping"
        self.deadline = time.monotonic() + 6
        lease = pathlib.Path(self.directory.name) / "lease"
        try:
            lease.unlink(missing_ok=True)
        except OSError:
            self.logs.append("[PANEL] Could not remove lease; no further renewals will be sent")

    def _read_logs(self, stream):
        with stream:
            for line in iter(lambda: stream.readline(2048), ""):
                with self.lock:
                    self.logs.append(line.rstrip("\r\n"))

    def _monitor(self, process, lease, status_file):
        reader = threading.Thread(target=self._read_logs, args=(process.stdout,), daemon=True)
        reader.start()
        while process.poll() is None:
            with self.lock:
                if self.state == "stopping":
                    if time.monotonic() >= self.deadline:
                        self.error = self.error or "stop_timeout"
                        try:
                            process.kill()
                        except OSError:
                            if process.poll() is None:
                                self.logs.append("[PANEL] Could not terminate the supervised process")
                                self.deadline = time.monotonic() + 3
                else:
                    self._observe(lease, status_file)
            try:
                process.wait(timeout=0.3)
            except subprocess.TimeoutExpired:
                pass
        reader.join()
        with self.lock:
            self.scheduled = None
            self.exit_code = process.returncode
            expected = self.state == "stopping" and self.exit_code == 0 and self.error is None
            if not expected:
                self.error = self.error or "unexpected_exit"
            self.state = "stopped" if expected else "failed"
            self._announce(0, self.status["capacity"] if self.status else 0, False)
            self.status = None
            self.process = None
            self.logs.append(f"[PANEL] Server exited with code {self.exit_code}")
            try:
                self.directory.cleanup()
            except OSError:
                self.logs.append("[PANEL] Could not clean temporary status files")
            self.directory = None
            restart = self.restart_pending
            self.restart_pending = False
            if restart and expected and not self.closing:
                self._start()

    def _observe(self, lease, status_file):
        if self.scheduled and self.schedule_clock() >= self.scheduled["deadline"]:
            try:
                self.scheduled["audit"]()
            except PermissionError:
                self.logs.append("[PANEL] Scheduled restart denied after permission change")
                self.scheduled = None
            except sqlite3.Error:
                self.logs.append("[PANEL] Scheduled restart skipped because audit is unavailable")
                self.scheduled = None
            else:
                self.logs.append("[PANEL] Scheduled restart triggered")
                self.restart_pending = True
                self._stop()
                return
        try:
            os.utime(lease)
        except OSError:
            self.error = "lease_failed"
            self._stop()
            return
        try:
            with status_file.open("rb") as stream:
                data = stream.read(1025)
            record = json.loads(data) if len(data) <= 1024 else {}
            if (isinstance(record, dict) and record.get("online") is True
                    and all(type(record.get(key)) is int for key in ("sampled_at", "players", "capacity"))
                    and 0 <= record["players"] <= record["capacity"]
                    and 1 <= record["capacity"] <= 1024
                    and -2 <= time.time() - record["sampled_at"] < 5):
                self.status = record
                self.state = "running"
                self.deadline = time.monotonic() + 6
                if time.monotonic() >= self.next_announcement:
                    self.next_announcement = time.monotonic() + 5
                    self._announce(record["players"], record["capacity"], True)
        except (OSError, ValueError, RecursionError):
            pass
        if time.monotonic() >= self.deadline:
            self.error = "startup_timeout" if self.state == "starting" else "status_timeout"
            self._stop()

    def _announce(self, players, capacity, online):
        if self.entry is None:
            return
        try:
            published = self.store.managed_presence(self.entry, players, capacity, online)
        except sqlite3.Error:
            published = False
        if not published and not self.announcement_failed:
            self.logs.append("[PANEL] Could not update the linked directory entry")
        self.announcement_failed = not published

    def close(self):
        with self.lock:
            self.closing = True
            self.restart_pending = False
            worker = self.worker
            if self.process is not None and self.state != "stopping":
                self._stop()
        if worker:
            worker.join(timeout=8)
# ROCLIC
