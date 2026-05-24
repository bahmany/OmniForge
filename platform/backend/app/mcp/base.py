from __future__ import annotations
from dataclasses import dataclass
from typing import Any, Callable


@dataclass
class MCPRequest:
    jsonrpc: str
    method: str
    params: dict[str, Any]
    id: int | str | None = None


@dataclass
class MCPResponse:
    jsonrpc: str = "2.0"
    result: Any | None = None
    error: dict[str, Any] | None = None
    id: int | str | None = None


class MCPServer:
    def __init__(self, name: str):
        self.name = name
        self._handlers: dict[str, Callable[[dict[str, Any]], Any]] = {}

    def register(self, method: str, handler: Callable[[dict[str, Any]], Any]) -> None:
        self._handlers[method] = handler

    def handle(self, req: MCPRequest) -> MCPResponse:
        if req.jsonrpc != "2.0":
            return MCPResponse(error={"code": -32600, "message": "Invalid JSON-RPC version"}, id=req.id)
        handler = self._handlers.get(req.method)
        if not handler:
            return MCPResponse(error={"code": -32601, "message": "Method not found"}, id=req.id)
        try:
            return MCPResponse(result=handler(req.params), id=req.id)
        except Exception as exc:
            return MCPResponse(error={"code": -32000, "message": str(exc)}, id=req.id)
