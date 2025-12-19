from __future__ import annotations
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional, Set, Any, Dict
import yaml


@dataclass
class ServerConfig:
    host: str = "0.0.0.0"
    port: int = 8000
    storage_root: Path = Path("storage").resolve()
    auth_required: bool = True
    tokens: Set[str] = field(default_factory=set)
    gaode_api_key: str = ""
    db_path: str = 'photo.db'
    


@dataclass
class MQTTConfig:
    host: str = "127.0.0.1"
    port: int = 1883
    username: str = ""
    password: str = ""
    topic_word_every_day: str = "" # 每日一句
    topic_refresh_time: str = "" # 刷新时间
    topic_refresh_file: str = "" # 刷新文件
    topic_fire_remid: str = "" # 触发提醒   


@dataclass
class ImgHandlerConfig:
    type: str = "png"
    quality: int = 80
    width: Optional[int] = None
    height: Optional[int] = None
    resize_mode: str = "center_shrink"

@dataclass
class TTSConfig:
    app_id: str = ""
    access_key: str = ""



@dataclass
class AppConfig:
    server: ServerConfig
    mqtt: MQTTConfig
    img: ImgHandlerConfig
    tts: TTSConfig

    def tokens(self) -> Set[str]:
        return self.server.tokens


def _to_tts(data: Dict[str, Any]) -> TTSConfig:
    tts = data.get("tts", {}) or {}
    return TTSConfig(
        app_id=str(tts.get("app-id", "")),
        access_key=str(tts.get("access-key", "")),
    )



def _to_server(data: Dict[str, Any]) -> ServerConfig:
    srv = data.get("server", {}) or {}
    return ServerConfig(
        host=str(srv.get("host", "0.0.0.0")),
        port=int(srv.get("port", 8000)),
        storage_root=Path(srv.get("storage_root", "storage")).resolve(),
        auth_required=bool(srv.get("auth_required", True)),
        tokens=set(srv.get("tokens", []) if isinstance(srv.get("tokens", []), list) else []),
        gaode_api_key=str(srv.get("gaode_api_key", "")),
        db_path=str(srv.get("db_path", "photo.db")),
    )


def _to_mqtt(data: Dict[str, Any]) -> MQTTConfig:
    mq = data.get("mqtt", {}) or {}
    topic = mq.get("topic", {}) or {}
    return MQTTConfig(
        host=str(mq.get("host", "127.0.0.1")),
        port=int(mq.get("port", 1883)),
        username=str(mq.get("username", "")),
        password=str(mq.get("password", "")),
        topic_word_every_day=str(topic.get("word-every-day", "")),
        topic_refresh_time=str(topic.get("refresh-time", "")),
        topic_refresh_file=str(topic.get("refresh-file", "")),
        topic_fire_remid=str(topic.get("fire-remid", "")),
    )


def _to_img(data: Dict[str, Any]) -> ImgHandlerConfig:
    ih = data.get("img-handler", {}) or {}
    width = ih.get("width")
    height = ih.get("height")
    return ImgHandlerConfig(
        type=str(ih.get("type", "png")).lower(),
        quality=int(ih.get("quality", 80)),
        width=int(width) if width is not None else None,
        height=int(height) if height is not None else None,
        resize_mode=str(ih.get("resize_mode", "center_shrink")).lower(),
    )


def load_config(path: Path) -> AppConfig:
    with open(path, "r", encoding="utf-8") as f:
        data = yaml.safe_load(f) or {}
    server = _to_server(data)
    mqtt = _to_mqtt(data)
    img = _to_img(data)
    tts = _to_tts(data)
    return AppConfig(server=server, mqtt=mqtt, img=img, tts=tts)    
