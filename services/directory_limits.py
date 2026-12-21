# ROCLIC
"""Bounded per-address request budgets independent of login throttling."""
from threading import Lock
from time import monotonic


class RequestLimits:
    def __init__(self):
        self.lock = Lock()
        self.buckets = {}
        self.quotas = {"read": 240, "write": 180, "heartbeat": 3600}
        self.next_sweep = 0

    # ROCLIC
    def allow(self, address, group):
        with self.lock:
            now = monotonic()
            if now >= self.next_sweep:
                self.buckets = {key: item for key, item in self.buckets.items() if item[0] > now}
                self.next_sweep = now + 5
            key = address, group
            if key not in self.buckets and len(self.buckets) >= 4096:
                return False
            end, count = self.buckets.get(key, (now + 60, 0))
            if end <= now:
                end, count = now + 60, 0
            if count >= self.quotas[group]:
                return False
            self.buckets[key] = end, count + 1
            return True
# ROCLIC
