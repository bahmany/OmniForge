from fastapi import APIRouter, WebSocket, WebSocketDisconnect
from app.core.runtime import runtime

ws_router = APIRouter()


@ws_router.websocket('/api/v1/ws/events')
async def ws_events(websocket: WebSocket):
    await websocket.accept()
    runtime.event_bus.emit('system', 'ws-connected')
    try:
        while True:
            _ = await websocket.receive_text()
            await websocket.send_json({'events': runtime.event_bus.snapshot()})
    except WebSocketDisconnect:
        return
