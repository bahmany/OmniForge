from app.mcp.base import MCPServer


def build_registry() -> dict[str, MCPServer]:
    names = [
        "oracle", "postgres", "filesystem", "docker", "git", "obsidian",
        "shell", "cicd", "kubernetes", "browser", "redis", "qdrant"
    ]
    out: dict[str, MCPServer] = {}
    for n in names:
        s = MCPServer(name=n)
        s.register("health", lambda _p, name=n: {"ok": True, "server": name})
        out[n] = s
    return out
