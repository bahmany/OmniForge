from dataclasses import dataclass, asdict, field


@dataclass
class PlanRequest:
    goal: str


@dataclass
class PlanResponse:
    goal: str
    phases: list[str]


@dataclass
class SqlRequest:
    sql: str


@dataclass
class SqlValidation:
    allowed: bool
    reason: str
    risk_score: int
    requires_human_approval: bool
    classification: str = "read_only"

    def model_dump(self) -> dict:
        return asdict(self)


@dataclass
class ApprovalItem:
    action: str
    risk_score: int
    status: str = "pending"
    id: int | None = None


@dataclass
class MCPInvokeRequest:
    server: str
    method: str
    params: dict = field(default_factory=dict)
