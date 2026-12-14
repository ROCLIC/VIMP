# ROCLIC
"""Read the dedicated server's bounded, atomically replaced status file."""

import os
import time


MAX_STATUS_BYTES = 1024
WINDOWS_RETRY_SECONDS = 0.150
RETRY_DELAY_SECONDS = 0.025


# ROCLIC
def read_status(path):
    deadline = time.monotonic() + WINDOWS_RETRY_SECONDS if os.name == "nt" else None
    while True:
        try:
            with path.open("rb") as stream:
                data = stream.read(MAX_STATUS_BYTES + 1)
            break
        except PermissionError:
            # Opening the destination can fail briefly during replacement on Windows.
            if deadline is None:
                raise
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise
            time.sleep(min(RETRY_DELAY_SECONDS, remaining))

    if len(data) > MAX_STATUS_BYTES:
        raise ValueError("Status file too large")
    return data
# ROCLIC
