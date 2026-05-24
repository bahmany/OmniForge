from app.core.approvals import ApprovalQueue
from app.security.sql_firewall import validate_sql
from app.mcp.registry import build_registry


def test_sql_classification():
    assert validate_sql("select * from t").classification == "read_only"
    assert validate_sql("select * from a join b on a.id=b.id").classification == "read_only_complex"
    assert validate_sql("update t set a=1").classification == "mutating"


def test_approval_queue_flow():
    q = ApprovalQueue()
    item = q.add("sql:delete from t", 95)
    assert item.status == "pending"
    q.decide(item.id, approve=True)
    assert q.list()[-1]["status"] == "approved"


def test_mcp_registry_count():
    reg = build_registry()
    assert len(reg) >= 12
