from collections import deque
from dataclasses import dataclass, asdict
from threading import Lock
from time import time


@dataclass
class PlatformEvent:
    kind: str
    detail: str
    ts: float


class EventBus:
    def __init__(self, max_events: int = 1000):
        self._lock = Lock()
        self.events = deque(maxlen=max_events)

    def emit(self, kind: str, detail: str) -> None:
        with self._lock:
            self.events.append(PlatformEvent(kind=kind, detail=detail, ts=time()))

    def snapshot(self) -> list[dict]:
        with self._lock:
            return [asdict(e) for e in self.events]
