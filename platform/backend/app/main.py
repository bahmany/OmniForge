from fastapi import FastAPI
from app.api.routes import router
from app.api.ws import ws_router

app = FastAPI(title='Autonomous Enterprise AI Platform')
app.include_router(router)
app.include_router(ws_router)
