from __future__ import annotations
from dataclasses import dataclass, asdict
from threading import Lock


@dataclass
class AuditEvent:
    id: int
    kind: str
    detail: str


class InMemoryStore:
    def __init__(self):
        self._lock = Lock()
        self._audit: list[AuditEvent] = []
        self._next_id = 1

    def add_event(self, kind: str, detail: str) -> dict:
        with self._lock:
            ev = AuditEvent(id=self._next_id, kind=kind, detail=detail)
            self._next_id += 1
            self._audit.append(ev)
            return asdict(ev)

    def list_events(self) -> list[dict]:
        with self._lock:
            return [asdict(x) for x in self._audit]
