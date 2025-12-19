from __future__ import annotations
import json
import time
import logging
from typing import Any, Dict
import paho.mqtt.client as mqtt

from .config import MQTTConfig


class MqttService:
    def __init__(self, cfg: MQTTConfig):
        self.cfg = cfg
        self.client = mqtt.Client()
        if cfg.username:
            self.client.username_pw_set(cfg.username, cfg.password or "")
        self._connect()

    def _connect(self) -> None:
        try:
            self.client.connect(self.cfg.host, self.cfg.port, keepalive=30)
        except Exception as e:
            logging.warning(f"MQTT initial connect failed: {e}")
        self.client.loop_start()

    def _ensure_connected(self) -> None:
        # Try quick reconnect before publish when disconnected
        if not self.client.is_connected():
            try:
                self.client.reconnect()
            except Exception as e:
                logging.warning(f"MQTT reconnect failed: {e}")

    def check_connected(self) -> bool:
        return self.client.is_connected()

    def publish(
        self, topic: str, payload: Any, qos: int = 0, retain: bool = False
    ) -> None:
        self._ensure_connected()
        res = self.client.publish(topic, str(payload), qos=qos, retain=retain)
        if res.rc != mqtt.MQTT_ERR_SUCCESS:
            logging.error(f"MQTT publish rc={res.rc} topic={topic}")

    def publish_image_converted(
        self, topic: str, bin_path_rel: str, iot_id: str
    ) -> None:
        payload = {
            "binPath": bin_path_rel,
            "iotId": iot_id,
            "timestamp": int(time.time()),
        }
        self.publish(topic, payload)
