from app.mcp.registry import build_registry
from app.core.events import EventBus


def test_registry_has_required_servers():
    reg = build_registry()
    for name in ["oracle", "postgres", "filesystem", "docker", "git", "obsidian", "shell", "cicd", "kubernetes", "browser", "redis", "qdrant"]:
        assert name in reg


def test_event_bus_snapshot():
    bus = EventBus(max_events=2)
    bus.emit("agent", "Supervisor:running")
    data = bus.snapshot()
    assert len(data) == 1
    assert data[0]["kind"] == "agent"
