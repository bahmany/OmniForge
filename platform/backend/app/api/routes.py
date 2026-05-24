from fastapi import APIRouter, HTTPException
from app.schemas.models import PlanRequest, PlanResponse, SqlRequest, SqlValidation, MCPInvokeRequest
from app.security.sql_firewall import validate_sql
from app.mcp.transports import invoke_server
from app.agents.workflow import run_hierarchical_plan
from app.agents.langgraph_stub import run_supervisor_cycle
from app.core.runtime import runtime

router = APIRouter(prefix="/api/v1")


def _audit(kind: str, detail: str) -> None:
    runtime.event_bus.emit(kind, detail)
    runtime.audit_store.add_event(kind, detail)


@router.get("/healthz")
def healthz() -> dict:
    return {
        "ok": True,
        "primary_model": runtime.residency.primary_model,
        "loaded": runtime.residency.loaded_models(),
        "mcp_servers": sorted(runtime.mcp_registry.keys()),
    }


@router.post("/plan", response_model=PlanResponse)
def plan(req: PlanRequest) -> PlanResponse:
    phases = ["Core infrastructure", "MCP ecosystem", "LangGraph orchestration", "Realtime dashboard", "Obsidian memory", "Repository ingestion", "Self-healing", "Enterprise hardening"]
    st = run_hierarchical_plan(req.goal)
    _audit("agent", f"{st.active_agent}:{st.status}")
    for n in run_supervisor_cycle(req.goal):
        _audit("graph", f"{n.node}:{n.output}")
    return PlanResponse(goal=req.goal, phases=phases)


@router.post("/sql/validate", response_model=SqlValidation)
def sql_validate(req: SqlRequest) -> SqlValidation:
    decision = validate_sql(req.sql)
    _audit("sql_validate", f"risk={decision.risk_score} allowed={decision.allowed}")
    if decision.requires_human_approval:
        runtime.approvals.add(action=f"sql:{req.sql[:120]}", risk_score=decision.risk_score)
    if decision.risk_score >= 80:
        raise HTTPException(status_code=400, detail=decision.model_dump())
    return decision


@router.get('/audit/events')
def audit_events() -> dict:
    return {'events': runtime.audit_store.list_events()}


@router.get("/events")
def events() -> dict:
    return {"events": runtime.event_bus.snapshot()}


@router.get("/approvals")
def list_approvals() -> dict:
    return {"items": runtime.approvals.list()}


@router.post("/approvals/{item_id}/approve")
def approve(item_id: int) -> dict:
    item = runtime.approvals.decide(item_id, approve=True)
    if not item:
        raise HTTPException(status_code=404, detail="Approval item not found")
    _audit("approval", f"approved:{item_id}")
    return {"item": item}


@router.post("/approvals/{item_id}/reject")
def reject(item_id: int) -> dict:
    item = runtime.approvals.decide(item_id, approve=False)
    if not item:
        raise HTTPException(status_code=404, detail="Approval item not found")
    _audit("approval", f"rejected:{item_id}")
    return {"item": item}


@router.get("/mcp/{server}/health")
def mcp_health(server: str) -> dict:
    s = runtime.mcp_registry.get(server)
    if not s:
        raise HTTPException(status_code=404, detail="Unknown MCP server")
    out = invoke_server(s, "health", {}, request_id=1)
    if out["error"]:
        raise HTTPException(status_code=500, detail=out["error"])
    return out["result"]


@router.post("/mcp/invoke")
def mcp_invoke(req: MCPInvokeRequest) -> dict:
    s = runtime.mcp_registry.get(req.server)
    if not s:
        raise HTTPException(status_code=404, detail="Unknown MCP server")
    out = invoke_server(s, req.method, req.params, request_id=2)
    _audit("mcp", f"{req.server}.{req.method}")
    if out["error"]:
        raise HTTPException(status_code=400, detail=out["error"])
    return out
