from __future__ import annotations
from dataclasses import dataclass
from hashlib import md5
from pathlib import Path
from typing import Any, Dict, Optional
import math


def _safe_name(name: str) -> str:
    # Simple sanitization to avoid path traversal and illegal characters
    return "".join(ch for ch in name if ch.isalnum() or ch in ("_", "-", "."))

def _short_md5(name: str) -> str:
    """返回 name 的 MD5 哈希的前 8 个字符"""
    return md5(name.encode()).hexdigest()[:8]

@dataclass
class UserSpace:
    root: Path

    def raw_dir(self) -> Path:
        d = self.root / "raw"
        d.mkdir(parents=True, exist_ok=True)
        return d

    def bin_dir(self) -> Path:
        d = self.root / "bin"
        d.mkdir(parents=True, exist_ok=True)
        return d

    def ensure(self) -> None:
        self.raw_dir()
        self.bin_dir()

    def raw_path(self, stem: str, ext: str = "png") -> Path:
        return self.raw_dir() / f"{stem}.{ext}"

    def bin_path(self, stem: str) -> Path:
        return self.bin_dir() / f"{stem}.bin"

    def raw_exists(self, stem: str, ext: str = "png") -> bool:
        return self.raw_path(stem, ext).exists()

    def bin_exists(self, stem: str) -> bool:
        return self.bin_path(stem).exists()
    
    def to_raw_json(self) -> list[Dict[str, Any]]:
        """遍历 raw 目录，构建 {fileName, fileSize(kb), url} 列表"""
        d = self.raw_dir()
        storage_root = self.root.parent
        items: list[Dict[str, Any]] = []
        for p in d.iterdir():
            if p.is_file():
                size_bytes = p.stat().st_size
                size_kb = math.ceil(size_bytes / 1024) if size_bytes else 0
                items.append({
                    "fileName": p.name,
                    "fileSize": size_kb,
                    "alias": _short_md5(p.name),
                    "url": self.relative_to_storage(p, storage_root),
                })
        return items

    def to_bin_json(self) -> list[Dict[str, Any]]:
        """遍历 bin 目录，构建 {fileName, fileSize(kb), url} 列表"""
        d = self.bin_dir()
        storage_root = self.root.parent
        items: list[Dict[str, Any]] = []
        for p in d.iterdir():
            if p.is_file():
                size_bytes = p.stat().st_size
                size_kb = math.ceil(size_bytes / 1024) if size_bytes else 0
                items.append({
                    "fileName": p.name,
                    "fileSize": size_kb,
                    "alias": _short_md5(p.name),
                    "url": self.relative_to_storage(p, storage_root),
                })
        return items

    def save_raw_bytes_if_absent(self, stem: str, ext: str, data: bytes) -> Path:
        p = self.raw_path(stem, ext)
        if not p.exists():
            p.write_bytes(data)
        return p

    def relative_to_storage(self, path: Path, storage_root: Path) -> str:
        try:
            return str(path.relative_to(storage_root).as_posix())
        except Exception:
            return str(path.as_posix())


class Storage:
    def __init__(self, storage_root: Path):
        self.root = storage_root
        self.root.mkdir(parents=True, exist_ok=True)

    def user(self, user_id: str) -> UserSpace:
        uid = _safe_name(user_id or "default")
        us = UserSpace(self.root / uid)
        us.ensure()
        return us

    @staticmethod
    def md5_bytes(data: bytes) -> str:
        return md5(data).hexdigest()