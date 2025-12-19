from __future__ import annotations

from typing import TYPE_CHECKING

from .mapper_base import BaseMapper

if TYPE_CHECKING:
    from .database import Database


class RemidMapper(BaseMapper):
    table_name = "remid"
    primary_key = "id"
    insert_columns = (
        "title",
        "content",
        "iot_id",
        "type",
        "month",
        "day",
        "hour",
        "minute",
        "week",
    )
    update_columns = (
        "title",
        "content",
        "iot_id",
        "type",
        "month",
        "day",
        "hour",
        "minute",
        "week",
    )
    select_columns = (
        "id",
        "title",
        "content",
        "iot_id",
        "type",
        "month",
        "day",
        "hour",
        "minute",
        "week",
        "create_time",
    )

    def create_table(self, db: "Database") -> None:
        ddl = """
        CREATE TABLE IF NOT EXISTS remid (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            title VARCHAR(255) NOT NULL,
            content TEXT DEFAULT '',
            iot_id VARCHAR(255),
            type INTEGER NOT NULL DEFAULT 0,
            month INTEGER NOT NULL,
            day INTEGER NOT NULL,
            hour INTEGER NOT NULL,
            minute INTEGER NOT NULL,
            week VARBINARY(25) NULL,
            create_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        );
        """
        with db.connection() as conn:
            # 创建表结构（若不存在）
            conn.executescript(ddl)
            # 索引
            conn.execute("CREATE INDEX IF NOT EXISTS idx_remid_iot_id ON remid (iot_id)")

    # --- 便捷查询 ---
    def list_by_iot_id(
        self,
        db: "Database",
        iot_id: str,
        order_by: str | None = "create_time",
        desc: bool = True,
        limit: int | None = None,
        offset: int | None = None,
    ):
        return self.query(
            db,
            filters={"iot_id": iot_id},
            order_by=order_by,
            desc=desc,
            limit=limit,
            offset=offset,
        )

    def list_by_iot_id_and_type(
        self,
        db: "Database",
        iot_id: str,
        type_: int,
        order_by: str | None = "create_time",
        desc: bool = True,
        limit: int | None = None,
        offset: int | None = None,
    ):
        return self.query(
            db,
            filters={"iot_id": iot_id, "type": type_},
            order_by=order_by,
            desc=desc,
            limit=limit,
            offset=offset,
        )