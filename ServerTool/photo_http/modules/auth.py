from __future__ import annotations
from flask import Request
from .config import AppConfig


def authorized(req: Request, cfg: AppConfig) -> bool:
    if not cfg.server.auth_required:
        return True
    auth = req.headers.get("Authorization", "")
    if not auth.startswith("Bearer "):
        return False
    token = auth.split(" ", 1)[1].strip()
    return token in cfg.tokens()