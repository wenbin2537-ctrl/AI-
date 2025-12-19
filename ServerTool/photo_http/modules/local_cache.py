from __future__ import annotations
from typing import Any, Dict, Optional
import threading
import time
import logging


class LocalCache:
    def __init__(self) -> None:
        self._store: Dict[str, Any] = {}
        self._lock = threading.RLock()
        self._created_at = time.time()
        self._last_updated = self._created_at
        self._set_count = 0
        self._get_count = 0
        self._delete_count = 0

    def set(self, key: str, value: Any) -> None:
        if not isinstance(key, str):
            raise TypeError("key must be str")
        with self._lock:
            self._store[key] = value
            self._last_updated = time.time()
            self._set_count += 1

    def get(self, key: str, default: Optional[Any] = None) -> Any:
        if not isinstance(key, str):
            raise TypeError("key must be str")
        with self._lock:
            self._get_count += 1
            return self._store.get(key, default)

    def delete(self, key: str) -> bool:
        if not isinstance(key, str):
            raise TypeError("key must be str")
        with self._lock:
            existed = key in self._store
            if existed:
                del self._store[key]
                self._last_updated = time.time()
                self._delete_count += 1
            return existed

    def size(self) -> int:
        with self._lock:
            return len(self._store)

    def info(self) -> Dict[str, Any]:
        with self._lock:
            keys_preview = list(self._store.keys())[:10]
            return {
                "size": len(self._store),
                "created_at": self._created_at,
                "last_updated": self._last_updated,
                "set_count": self._set_count,
                "get_count": self._get_count,
                "delete_count": self._delete_count,
                "keys_preview": keys_preview,
            }

    def print_info(self) -> None:
        logging.info(f"LocalCache info: {self.info()}")

    def clear(self) -> None:
        with self._lock:
            self._store.clear()
            self._last_updated = time.time()