from __future__ import annotations

from typing import Any, Dict, List, Optional, Tuple, TYPE_CHECKING
import math

if TYPE_CHECKING:
    from .database import Database


class BaseMapper:
    """通用 Mapper 抽象基类，提供可扩展的 CRUD 能力。

    子类需至少实现：
    - table_name: 表名
    - create_table(db): 创建表的 DDL
    - insert_columns: 插入时允许的字段列表（不含自增主键、默认时间等）
    - update_columns: 更新时允许的字段列表
    - select_columns: 查询返回的字段列表
    - primary_key: 主键列名（默认 'id'）
    """

    table_name: str
    primary_key: str = "id"
    insert_columns: Tuple[str, ...] = ()
    update_columns: Tuple[str, ...] = ()
    select_columns: Tuple[str, ...] = ()

    # --- 结构 ---
    def create_table(self, db: "Database") -> None:  # pragma: no cover - 由子类实现
        raise NotImplementedError

    # --- 通用 CRUD ---
    def insert(self, db: "Database", data: Dict[str, Any]) -> int:
        if not self.insert_columns:
            raise ValueError("insert_columns is not defined in mapper")
        cols = [c for c in self.insert_columns if c in data]
        if not cols:
            raise ValueError("No valid columns in data to insert")
        placeholders = ", ".join(["?" for _ in cols])
        sql = f"INSERT INTO {self.table_name} ({', '.join(cols)}) VALUES ({placeholders})"
        params = tuple(data[c] for c in cols)
        with db.connection() as conn:
            cur = conn.execute(sql, params)
            return int(cur.lastrowid)

    def update_by_id(self, db: "Database", id_value: Any, updates: Dict[str, Any]) -> int:
        if not updates:
            return 0
        allowed = [k for k in updates.keys() if (not self.update_columns) or (k in self.update_columns)]
        if not allowed:
            return 0
        set_clause = ", ".join([f"{k}=?" for k in allowed])
        sql = f"UPDATE {self.table_name} SET {set_clause} WHERE {self.primary_key}=?"
        params = tuple(updates[k] for k in allowed) + (id_value,)
        with db.connection() as conn:
            cur = conn.execute(sql, params)
            return int(cur.rowcount)

    def delete_by_id(self, db: "Database", id_value: Any) -> int:
        sql = f"DELETE FROM {self.table_name} WHERE {self.primary_key}=?"
        with db.connection() as conn:
            cur = conn.execute(sql, (id_value,))
            return int(cur.rowcount)

    def get_by_id(self, db: "Database", id_value: Any) -> Optional[Dict[str, Any]]:
        cols = self.select_columns or ("*",)
        select_cols = ", ".join(cols)
        sql = f"SELECT {select_cols} FROM {self.table_name} WHERE {self.primary_key}=?"
        with db.connection() as conn:
            cur = conn.execute(sql, (id_value,))
            row = cur.fetchone()
            return dict(row) if row else None

    def list_all(
        self,
        db: "Database",
        order_by: Optional[str] = None,
        desc: bool = False,
        limit: Optional[int] = None,
        offset: Optional[int] = None,
    ) -> List[Dict[str, Any]]:
        cols = self.select_columns or ("*",)
        select_cols = ", ".join(cols)
        sql = f"SELECT {select_cols} FROM {self.table_name}"
        params: List[Any] = []
        if order_by:
            sql += f" ORDER BY {order_by} {'DESC' if desc else 'ASC'}"
        if limit is not None:
            sql += " LIMIT ?"
            params.append(limit)
        if offset is not None:
            sql += " OFFSET ?"
            params.append(offset)
        with db.connection() as conn:
            cur = conn.execute(sql, tuple(params))
            return [dict(row) for row in cur.fetchall()]

    def query(
        self,
        db: "Database",
        filters: Dict[str, Any],
        order_by: Optional[str] = None,
        desc: bool = False,
        limit: Optional[int] = None,
        offset: Optional[int] = None,
    ) -> List[Dict[str, Any]]:
        cols = self.select_columns or ("*",)
        select_cols = ", ".join(cols)
        sql = f"SELECT {select_cols} FROM {self.table_name}"
        params: List[Any] = []
        if filters:
            where_clause = " AND ".join([f"{k}=?" for k in filters.keys()])
            sql += f" WHERE {where_clause}"
            params.extend(filters.values())
        if order_by:
            sql += f" ORDER BY {order_by} {'DESC' if desc else 'ASC'}"
        if limit is not None:
            sql += " LIMIT ?"
            params.append(limit)
        if offset is not None:
            sql += " OFFSET ?"
            params.append(offset)
        with db.connection() as conn:
            cur = conn.execute(sql, tuple(params))
            return [dict(row) for row in cur.fetchall()]

    def paginate(
        self,
        db: "Database",
        filters: Optional[Dict[str, Any]] = None,
        order_by: Optional[str] = None,
        desc: bool = False,
        page: int = 1,
        page_size: int = 20,
    ) -> Dict[str, Any]:
        """便捷分页查询。

        - 自动计算总数与总页数，修正非法页码
        - 返回结构：{ items, total, page, page_size, total_pages, has_next, has_prev }
        """
        filters = filters or {}
        page = max(1, int(page))
        raw_page_size = int(page_size)

        # 统计总数
        where_sql = ""
        params: List[Any] = []
        if filters:
            where_sql = " WHERE " + " AND ".join([f"{k}=?" for k in filters.keys()])
            params.extend(filters.values())

        count_sql = f"SELECT COUNT(*) AS cnt FROM {self.table_name}{where_sql}"
        with db.connection() as conn:
            cur = conn.execute(count_sql, tuple(params))
            row = cur.fetchone()
            total = int(row[0]) if row else 0

        # 特殊：page_size == -1 时不分页，返回全部数据
        if raw_page_size == -1:
            items = self.query(
                db,
                filters=filters,
                order_by=order_by,
                desc=desc,
                limit=None,
                offset=None,
            )
            return {
                "items": items,
                "total": total,
                "page": 1,
                "page_size": -1,
                "total_pages": 1,
                "has_next": False,
                "has_prev": False,
            }

        # 正常分页路径
        page_size = max(1, raw_page_size)
        total_pages = max(1, int(math.ceil(total / page_size))) if total > 0 else 1
        page = min(page, total_pages)
        offset = (page - 1) * page_size

        items = self.query(
            db,
            filters=filters,
            order_by=order_by,
            desc=desc,
            limit=page_size,
            offset=offset,
        )

        return {
            "items": items,
            "total": total,
            "page": page,
            "page_size": page_size,
            "total_pages": total_pages,
            "has_next": page < total_pages,
            "has_prev": page > 1,
        }