import json
from app.mcp.base import MCPRequest, MCPServer


def invoke_server(server: MCPServer, method: str, params: dict, request_id: int = 1) -> dict:
    req = MCPRequest(jsonrpc="2.0", method=method, params=params, id=request_id)
    res = server.handle(req)
    return {"jsonrpc": "2.0", "result": res.result, "error": res.error, "id": res.id}


def stdio_roundtrip(server: MCPServer, line: str) -> str:
    obj = json.loads(line)
    req = MCPRequest(
        jsonrpc=obj.get("jsonrpc", "2.0"),
        method=obj["method"],
        params=obj.get("params", {}),
        id=obj.get("id"),
    )
    res = server.handle(req)
    return json.dumps({"jsonrpc": res.jsonrpc, "result": res.result, "error": res.error, "id": res.id})
