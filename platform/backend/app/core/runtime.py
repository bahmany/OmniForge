from app.core.events import EventBus
from app.core.store import InMemoryStore
from app.core.approvals import ApprovalQueue
from app.services.residency import ModelResidencyManager
from app.mcp.registry import build_registry


class RuntimeState:
    def __init__(self):
        self.event_bus = EventBus()
        self.audit_store = InMemoryStore()
        self.approvals = ApprovalQueue()
        self.residency = ModelResidencyManager(primary_model="qwen2.5-coder:14b")
        self.mcp_registry = build_registry()


runtime = RuntimeState()
