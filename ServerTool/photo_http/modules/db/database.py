import sqlite3
from contextlib import contextmanager
from typing import Iterable, Optional


class Database:
    """轻量级数据库管理类

    - 每次操作/每个请求打开一个新连接，用完即关闭。
    - 不包含任何具体表的业务逻辑；仅负责连接与初始化调度。
    """

    def __init__(self, db_path: str, timeout: float = 5.0) -> None:
        self.db_path = db_path
        self.timeout = timeout

    @contextmanager
    def connection(self):
        """提供带 PRAGMA 的连接上下文管理器。"""
        conn = sqlite3.connect(self.db_path, timeout=self.timeout)
        try:
            conn.row_factory = sqlite3.Row
            # 基础性能/可靠性设置
            conn.execute("PRAGMA journal_mode=WAL;")
            conn.execute("PRAGMA synchronous=NORMAL;")
            conn.execute("PRAGMA foreign_keys=ON;")
            yield conn
            conn.commit()
        finally:
            conn.close()

    def initialize(self, mappers: Optional[Iterable["BaseMapper"]] = None) -> None:
        """初始化数据库结构：委托各 mapper 创建表。

        参数 mappers: 传入实现了 BaseMapper 的实例序列，用于创建各自的表。
        """
        if not mappers:
            return
        for mapper in mappers:
            # 交由具体 mapper 完成其表的 DDL 创建
            mapper.create_table(self)