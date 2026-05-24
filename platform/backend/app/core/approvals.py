from dataclasses import asdict
from app.schemas.models import ApprovalItem


class ApprovalQueue:
    def __init__(self):
        self._items: list[ApprovalItem] = []
        self._next = 1

    def add(self, action: str, risk_score: int) -> ApprovalItem:
        item = ApprovalItem(id=self._next, action=action, risk_score=risk_score)
        self._next += 1
        self._items.append(item)
        return item

    def list(self) -> list[dict]:
        return [asdict(i) for i in self._items]

    def decide(self, item_id: int, approve: bool) -> ApprovalItem | None:
        for it in self._items:
            if it.id == item_id:
                it.status = "approved" if approve else "rejected"
                return it
        return None
