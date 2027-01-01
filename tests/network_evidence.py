# ROCLIC
"""Check reporting rules independently of the live transport and timing tests."""
import tempfile
import io
import json
from pathlib import Path
import unittest

from compatibility import fragment_counts
from profile_udp import check_convergence
from load_dedicated import read_tick_profile
from dedicated_soak import CoreCheckpoint, check_endurance_stalls, check_harbor_budget, core_progress, resource_cost


# ROCLIC
class ConvergenceEvidence(unittest.TestCase):
    def test_stable_but_divergent_clients_fail(self):
        def log(distance):
            return "".join(
                f"[WORLD] Snapshot {n} (4 entities)\n" + "".join(
                    f"[WORLD] Entity {i} position {distance if n > 2 else 0}.000, 0.000, 0.000 (player)\n"
                    for i in range(1, 5)) for n in range(1, 7))

        self.assertEqual(len(check_convergence([log(1)] * 4)), 4)
        with self.assertRaisesRegex(RuntimeError, "disagree"):
            check_convergence([log(1)] * 3 + [log(2)])
        with self.assertRaisesRegex(RuntimeError, "moving"):
            check_convergence([log(0)] * 4)
        with self.assertRaisesRegex(RuntimeError, "stable"):
            check_convergence([log(1).split("[WORLD] Snapshot 6")[0]] * 4)


class UdpHourEvidence(unittest.TestCase):
    def setUp(self):
        source = Path(__file__).resolve().parents[1] / "docs/validation/udp-hour-14f9445.json"
        self.report = json.loads(source.read_bytes())

    def test_hourly_sessions(self):
        report = self.report
        self.assertEqual(report["scope"], "moving_loopback_clients")
        self.assertEqual((report["clients"], report["duration_s"], report["tick_hz"]), (4, 3600, 30))
        self.assertEqual((report["delay_ms"], report["periodic_outage_ms"], report["outage_period_s"]),
                         (35, 150, 60))
        self.assertGreaterEqual(report["dedicated"]["elapsed_s"], 3600)
        self.assertEqual(len(report["sessions"]), 4)
        for session in report["sessions"]:
            self.assertGreaterEqual(session["samples"], 3240)
            self.assertTrue(3240 <= session["rtt_samples"] <= session["samples"])
            self.assertTrue(0 < session["rtt_ms"]["p95"] <= session["rtt_ms"]["max"])
            self.assertGreater(min(session["pongs"], session["snapshot_advance"]), 0)
            fragments = session["fragments"]
            self.assertTrue(0 < fragments["compressed"] <= fragments["total"])
            self.assertGreater(fragments["saved_bytes"], 0)

    def test_each_cut_and_direction(self):
        cuts = self.report["interruptions"]
        self.assertEqual(len(cuts), 60)
        for way in ("up", "down"):
            flow = self.report[way]
            self.assertEqual(sum(cut[way] for cut in cuts), flow["dropped"])
            self.assertLess(flow["dropped"], flow["datagrams"])
            for minute, cut in enumerate(cuts):
                start = cut["start_s"]
                self.assertTrue(2.75 + minute * 60 <= start < (minute + 1) * 60)
                end = cuts[minute + 1]["start_s"] if minute < 59 else 3599
                self.assertGreater(cut[way], 0)
                times = cut["first_after_ms"][way]
                self.assertEqual(len(times), 4)
                for delay in times:
                    self.assertTrue(0 <= delay < (end - start) * 1000 - 150)


class Evidence(unittest.TestCase):
    def setUp(self):
        source = Path(__file__).resolve().parents[1] / "docs/validation/harbor-soak-1907f1e.json"
        self.report = json.loads(source.read_bytes())

    def test_recorded_endurance_and_peak_compatibility(self):
        source = Path(__file__).resolve().parents[1] / "docs/validation/harbor-endurance-14f9445.json"
        report = json.loads(source.read_bytes())
        check_harbor_budget(report, endurance=True)
        profile = report["initial_tick_window"]

        def read(strict=True):
            return read_tick_profile("VIMP_TICK_PROFILE " + json.dumps(profile), 30, True,
                                     require_lifetime=True, require_peak=strict)

        read(False)
        with self.assertRaisesRegex(RuntimeError, "peak tick"):
            read()
        # Synthetic phase breakdown for parser checks only. Original data predates peak capture.
        lifetime = profile["lifetime"]
        peak = lifetime["peak"] = dict(tick=profile["total_ticks"], work_ns=lifetime["max_work_ns"],
                                       simulation_ns=0, lua_ns=1, receive_ns=2, sessions_ns=3, replication_ns=4)
        read()
        with self.assertRaisesRegex(ValueError, "max_work_ns"):
            check_endurance_stalls(report)
        original = lifetime.copy()
        try:
            lifetime["max_work_ns"] = peak["work_ns"] = 499_999_999
            with self.assertRaisesRegex(ValueError, "max_finish_delay_ns"):
                check_endurance_stalls(report)
            lifetime["max_finish_delay_ns"] = 499_999_999
            check_endurance_stalls(report)
            for key in ("max_work_ns", "max_finish_delay_ns"):
                lifetime[key] = 500_000_000
                peak["work_ns"] = lifetime["max_work_ns"]
                with self.assertRaisesRegex(ValueError, key):
                    check_endurance_stalls(report)
                lifetime[key] -= 1
        finally:
            lifetime.update(original)
            peak["work_ns"] = lifetime["max_work_ns"]
        for key, invalid in (("tick", 1), ("tick", profile["total_ticks"] + 1),
                             ("lua_ns", -1), ("sessions_ns", peak["work_ns"]), ("work_ns", 0)):
            original = peak[key]
            peak[key] = invalid
            with self.assertRaisesRegex(RuntimeError, "peak"):
                read()
            peak[key] = original

    def test_extended_peak_costs(self):
        source = Path(__file__).resolve().parents[1] / "docs/validation/harbor-endurance-d69940e.json"
        report = json.loads(source.read_bytes())
        check_endurance_stalls(report)
        peak = report["initial_tick_window"]["lifetime"]["peak"]
        peak.update(admission_ns=1, maintenance_ns=2, reporting_ns=3, status_ns=4)
        check_endurance_stalls(report)
        peak.update(stop_check_ns=1, idle_check_ns=2, expiry_ns=3)
        check_endurance_stalls(report)
        for key in ("stop_check_ns", "idle_check_ns", "expiry_ns"):
            old = peak.pop(key)
            with self.assertRaisesRegex(RuntimeError, "phase costs"):
                check_endurance_stalls(report)
            for invalid in (False, -1, peak["work_ns"]):
                peak[key] = invalid
                with self.assertRaisesRegex(RuntimeError, "phase costs"):
                    check_endurance_stalls(report)
            peak[key] = old
        for value in (-1, False, peak["work_ns"]):
            peak["status_ns"] = value
            with self.assertRaisesRegex(RuntimeError, "phase costs"):
                check_endurance_stalls(report)
        del peak["status_ns"]
        with self.assertRaisesRegex(RuntimeError, "phase costs"):
            check_endurance_stalls(report)

    def test_core_checkpoint_keeps_last_complete_record(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "test.partial.json"
            log = Path(directory) / "server.log"
            writer = CoreCheckpoint(path)
            counters = (123, 1.0, None)
            first = b'[CORE-CHECKPOINT] {"observed_ticks":150}\n'
            second = b'[CORE-CHECKPOINT] {"observed_ticks":300}\n'
            log.write_bytes(first + second[:-4])
            writer.update(log, [], counters, counters, 5)
            original = path.read_bytes()
            self.assertEqual(json.loads(original)["lifetime"]["observed_ticks"], 150)
            with self.assertRaises(FileExistsError):
                CoreCheckpoint(path)
            log.write_bytes(first + second)
            writer.update(log, [], counters, counters, 10)
            snapshot = json.loads(path.read_bytes())
            self.assertEqual(snapshot["lifetime"]["observed_ticks"], 300)
            self.assertFalse(snapshot["final_verified"])

    def test_core_finish_peak(self):
        source = Path(__file__).resolve().parents[1] / "docs/validation/harbor-core-six-288a5af.json"
        report = json.loads(source.read_bytes())
        check_endurance_stalls(report, six_hours=True)
        # Synthetic correlation to exercise the new schema on a legacy recording.
        profile = report["initial_tick_window"]
        summary = profile["lifetime"]
        delay = summary["max_finish_delay_ns"]
        index = 1 if delay == profile["finish_delay_ns"]["max"] else profile["total_ticks"]
        peak = summary["finish_peak"] = dict(tick=index, rate_hz=30, work_ns=1000,
                                             start_delay_ns=delay + 33333333 - 1000, finish_delay_ns=delay)
        check_endurance_stalls(report, six_hours=True)
        for key, value in (("tick", 0), ("rate_hz", 0), ("start_delay_ns", 0),
                           ("work_ns", False), ("finish_delay_ns", delay + 1)):
            old = peak[key]
            peak[key] = value
            with self.assertRaisesRegex(RuntimeError, "finish peak"):
                check_endurance_stalls(report, six_hours=True)
            peak[key] = old

    def test_core_progress_is_read_only_and_never_certifies_a_run(self):
        source = Path(__file__).resolve().parents[1] / "docs/validation/harbor-core-six-288a5af.json"
        row = json.loads(source.read_bytes())["waves"][0]
        def record(number):
            return json.dumps(dict(row, wave=number, elapsed_s=number * 450, cpu_s=number)).encode() + b"\r\n"
        self.assertEqual(core_progress(io.BytesIO())["completed_waves"], 0)
        partial = core_progress(io.BytesIO(record(1) + record(2)[:-5]))
        self.assertEqual(partial["completed_waves"], 1)
        self.assertAlmostEqual(partial["max_cpu_percent"], 100 / 450)
        with self.assertRaisesRegex(ValueError, "wave 2"):
            core_progress(io.BytesIO(record(1) + record(3)))
        complete = b"".join(record(i) for i in range(1, 97))
        self.assertFalse(core_progress(io.BytesIO(complete))["final_verified"])
        with self.assertRaisesRegex(ValueError, "96 waves"):
            core_progress(io.BytesIO(complete + record(97)))

    def test_core_twelve_hour_budget(self):
        source = Path(__file__).resolve().parents[1] / "docs/validation/harbor-core-six-288a5af.json"
        report = json.loads(source.read_bytes())
        with self.assertRaisesRegex(ValueError, "Incomplete Harbor"):
            check_endurance_stalls(report, twelve_hours=True)
        # Synthetic boundary cases only. No fixture is written to the evidence directory.
        report["waves"] = [dict(report["waves"][0], wave=i, elapsed_s=i * 450, cpu_s=i)
                           for i in range(1, 97)]
        report.update(after_warmup_delta_bytes=0, graceful_disconnects=96 * 128)
        profile = report["initial_tick_window"]
        lifetime = profile["lifetime"]
        profile["total_ticks"] = lifetime["observed_ticks"] = 1296000
        for resource in report["resources"].values():
            resource["ticks"] = 1296000
        with self.assertRaisesRegex(ValueError, "Missing Core finish peak"):
            check_endurance_stalls(report, twelve_hours=True)
        for delay in (99_999_999, 100_000_000):
            lifetime["max_finish_delay_ns"] = delay
            lifetime["finish_peak"] = dict(tick=1296000, rate_hz=30, work_ns=1000,
                                           start_delay_ns=delay + 33333333 - 1000, finish_delay_ns=delay)
            if delay < 100_000_000:
                check_endurance_stalls(report, twelve_hours=True)
            else:
                with self.assertRaisesRegex(ValueError, "100 ms"):
                    check_endurance_stalls(report, twelve_hours=True)

    def test_core_six_hour_limits(self):
        source = Path(__file__).resolve().parents[1] / "docs/validation/harbor-endurance-c8bf1cf.json"
        report = json.loads(source.read_bytes())
        with self.assertRaisesRegex(ValueError, "Incomplete Harbor"):
            check_endurance_stalls(report, six_hours=True)
        # Boundary fixture only. Never write synthetic data to a measured report.
        report["wave_seconds"] = 450
        for number, row in enumerate(report["waves"], 1):
            row.update(elapsed_s=450 * number, cpu_s=number)
        profile = report["initial_tick_window"]
        profile["total_ticks"] = profile["lifetime"]["observed_ticks"] = 648000
        for resource in report["resources"].values():
            resource["ticks"] = 648000
        check_endurance_stalls(report, six_hours=True)
        row = report["waves"][-1]
        for key, value, reason in (("cpu_s", 51.5, "CPU"), ("cpu_s", 46, "CPU"),
                                   ("cpu_s", float("nan"), "CPU"), ("cpu_s", False, "CPU"),
                                   ("peak_sampled_bytes", 64 * 1024**2, "RSS"),
                                   ("drained_rss_bytes", 64 * 1024**2, "RSS"),
                                   ("elapsed_s", 21599, "wave 48")):
            old = row[key]
            row[key] = value
            with self.assertRaisesRegex(ValueError, reason):
                check_endurance_stalls(report, six_hours=True)
            row[key] = old
        profile["total_ticks"] = profile["lifetime"]["observed_ticks"] = 647999
        with self.assertRaisesRegex(ValueError, "coverage"):
            check_endurance_stalls(report, six_hours=True)

    def test_measured_peak_matches_first_window(self):
        source = Path(__file__).resolve().parents[1] / "docs/validation/harbor-peak-2a32e10.json"
        report = json.loads(source.read_bytes())
        self.assertEqual(report["graceful_disconnects"], 256)
        profile = report["initial_tick_window"]
        peak = profile["lifetime"]["peak"]

        def read():
            read_tick_profile("VIMP_TICK_PROFILE " + json.dumps(profile), 30, True, require_peak=True)

        read()
        self.assertGreater(profile["total_ticks"], profile["sample_ticks"])
        original = peak.copy()
        for key, invalid in (("tick", profile["total_ticks"]), ("tick", 1.5),
                             ("receive_ns", float("nan")), ("sessions_ns", True)):
            peak[key] = invalid
            with self.assertRaisesRegex(RuntimeError, "peak"):
                read()
            peak.update(original)

    def test_recorded_budget(self):
        check_harbor_budget(self.report)

    def test_short_run_cannot_pass_endurance(self):
        with self.assertRaisesRegex(ValueError, "Incomplete Harbor"):
            check_harbor_budget(self.report, endurance=True)

    def test_endurance_rejects_boundary_and_missing_data(self):
        # Boundary fixture only. Measurements come from dedicated_soak.py.
        report = self.report
        rows = report["waves"]
        report["waves"] = [dict(rows[i % 6], wave=i + 1, elapsed_s=150 * (i + 1))
                           for i in range(48)]
        report["graceful_disconnects"] = 6144
        profile = report["initial_tick_window"]
        profile.update(total_ticks=216000, lifetime=dict(observed_ticks=216000, deadline_misses=215))
        report["resources"] = {name: dict(samples=7200, ticks=216000, heap_bytes=16, peak_heap_bytes=32)
                               for name in ("harbor-layout", "harbor-beacon")}
        check_harbor_budget(report, endurance=True)
        for obj, key, value in ((profile["lifetime"], "deadline_misses", 216),
                                (profile["lifetime"], "observed_ticks", 8192),
                                (report, "resources", {}), (report["waves"][-1], "elapsed_s", float("inf"))):
            with self.subTest(key=key):
                old, obj[key] = obj[key], value
                with self.assertRaises(ValueError):
                    check_harbor_budget(report, endurance=True)
                obj[key] = old

    def test_missing_sessions(self):
        self.report["graceful_disconnects"] -= 1
        with self.assertRaises(ValueError):
            check_harbor_budget(self.report)

    def test_latency_limit(self):
        self.report["waves"][2]["rtt_ms"]["p95"] = 100
        with self.assertRaises(ValueError):
            check_harbor_budget(self.report)

    # ROCLIC
    def test_memory_limit(self):
        rows = self.report["waves"]
        limit = 32 * 1024 * 1024
        rows[-1]["drained_rss_bytes"] = rows[0]["drained_rss_bytes"] + limit
        self.report["after_warmup_delta_bytes"] = limit
        with self.assertRaises(ValueError):
            check_harbor_budget(self.report)

    def test_resource_samples_must_progress(self):
        log = "".join(
            f"[LUA-PROFILE] name=harbor-{name} active=true ticks={tick} tick_wall_ns={tick * 20} "
            "max_tick_wall_ns=25 lua_heap_bytes=40 lua_peak_heap_bytes=60\n"
            for name in ("layout", "beacon") for tick in (30, 60))
        self.assertEqual(resource_cost(log)["harbor-layout"]["mean_tick_ns"], 20)
        for broken in (log.replace("ticks=60", "ticks=30"), log.replace("harbor-beacon", "other"),
                       log + "[RESOURCE] Disabled harbor-layout: error"):
            with self.assertRaises((ValueError, RuntimeError)):
                resource_cost(broken)

    def test_negotiation_is_not_receipt(self):
        self.assertIsNone(fragment_counts("[NET] Negotiated extensions=47 compression=true", "Received"))
        line = "[WORLD] Received fragments=2 compressed=1 saved_bytes=32"
        self.assertEqual(fragment_counts(line, "Received"), dict(total=2, compressed=1, saved_bytes=32))
        self.assertIsNone(fragment_counts(line, "Queued"))
        for invalid in (line + "\n" + line, line.replace("compressed=1", "compressed=3"),
                        line.replace("compressed=1", "compressed=0"), line.replace("32", "0")):
            with self.assertRaises(ValueError):
                fragment_counts(invalid, "Received")


if __name__ == "__main__":
    unittest.main()
# ROCLIC
