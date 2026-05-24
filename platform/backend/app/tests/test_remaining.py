from app.core.store import InMemoryStore
from app.agents.langgraph_stub import run_supervisor_cycle


def test_store_audit_events():
    s = InMemoryStore()
    s.add_event('agent', 'Planner:planned')
    events = s.list_events()
    assert len(events) == 1
    assert events[0]['id'] == 1


def test_langgraph_stub_cycle():
    out = run_supervisor_cycle('build platform')
    nodes = [x.node for x in out]
    assert nodes == ['Supervisor', 'Planner', 'Coding', 'Validation']
