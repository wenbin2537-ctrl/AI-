from apscheduler.schedulers.background import BackgroundScheduler
from apscheduler.triggers.cron import CronTrigger
from apscheduler.executors.pool import ThreadPoolExecutor
from .provider_service import get_word_every_day
from .mqtt_service import MqttService
from .config import MQTTConfig
from .local_cache import LocalCache
from .db import Database, RemidMapper
from datetime import datetime
from typing import Any, Dict
import logging
import json


class _RemidFireWorker:
    """内部类：扫描提醒并按时间字段触发，通过 MQTT 推送。

    规则与行为：
    - 依赖校验：
      * 若 `month` 有效，则必须有有效的 `day`、`hour`、`minute`。
      * 若 `day` 有效（但 `month` 无效），则必须有有效的 `hour`、`minute`。
      * 若 `hour` 有效（但 `day`/`month` 都无效），则必须有有效的 `minute`。
      * 上述依赖不满足时，将删除该记录。
    - 有效值：任一时间字段为 `-1` 或空字符串视为无效；`None` 也视为无效。
    - 触发条件：当前时间匹配有效字段组合（月/日/时/分；或日/时/分；或时/分）。
    - 在线校验：仅当 `iot_id` 在 LocalCache 中存在时才推送。
    - 去重：同一条提醒在同一分钟只推送一次（使用 LocalCache 记录最后推送分钟）。
    - 负载：推送 JSON，包含除 `create_time` 外的所有字段。
    """

    def __init__(
        self,
        db: Database,
        remid: RemidMapper,
        mqtt: MqttService,
        cfg: MQTTConfig,
        cache: LocalCache,
    ) -> None:
        self.db = db
        self.remid = remid
        self.mqtt = mqtt
        self.cfg = cfg
        self.cache = cache
        self.logger = logging.getLogger(__name__)

    @staticmethod
    def _is_valid(v: Any) -> bool:
        if v is None:
            return False
        if isinstance(v, str):
            v = v.strip()
            if v == "" or v == "-1":
                return False
            try:
                v = int(v)
            except Exception:
                return False
        if isinstance(v, int) and v == -1:
            return False
        return True

    def _parse_week_list(self, v: Any) -> list[int]:
        """从存储的 week 字段解析出周列表（1..7）。无或非法返回空列表。"""
        if v is None:
            return []
        if isinstance(v, str):
            s = v.strip()
            if not s:
                return []
            try:
                lst = []
                for part in s.split(","):
                    p = part.strip()
                    if not p:
                        continue
                    n = int(p)
                    if 1 <= n <= 7:
                        lst.append(n)
                return lst
            except Exception:
                return []
        # 其他类型不支持
        return []

    def _deps_ok(self, row: Dict[str, Any]) -> bool:
        month_ok = self._is_valid(row.get("month"))
        day_ok = self._is_valid(row.get("day"))
        hour_ok = self._is_valid(row.get("hour"))
        minute_ok = self._is_valid(row.get("minute"))
        week_list = self._parse_week_list(row.get("week"))

        # 若配置了 week（每周），则必须 hour/minute 有效
        if len(week_list) > 0:
            return hour_ok and minute_ok

        # 月度 → 需要 日/时/分
        if month_ok:
            return day_ok and hour_ok and minute_ok
        # 日度 → 需要 时/分
        if day_ok:
            return hour_ok and minute_ok
        # 小时 → 需要 分
        if hour_ok:
            return minute_ok
        # 若无任何有效时间字段组合，则视为不合法
        if minute_ok:
            return True
        
        return False

    def _should_fire(self, row: Dict[str, Any], now: datetime) -> bool:
        # 将所有字段转为 int 以便比较
        def to_int(x: Any) -> int | None:
            if not self._is_valid(x):
                return None
            try:
                return int(x)
            except Exception:
                return None

        m = to_int(row.get("month"))
        d = to_int(row.get("day"))
        h = to_int(row.get("hour"))
        mi = to_int(row.get("minute"))
        week_list = self._parse_week_list(row.get("week"))

        # 优先匹配周维度：周列表 + 时/分
        if week_list:
            wd = now.isoweekday()  # 周一=1..周日=7
            return (wd in week_list) and (h == now.hour) and (mi == now.minute)

        if m is not None:
            return (
                m == now.month and d == now.day and h == now.hour and mi == now.minute
            )
        if d is not None:
            return d == now.day and h == now.hour and mi == now.minute
        if h is not None:
            return h == now.hour and mi == now.minute
        elif mi is not None:
            return mi == now.minute
        return False

    def scan_and_fire(self) -> None:
        try:
            topic_tpl = self.cfg.topic_fire_remid
            if not topic_tpl:
                return
            now = datetime.now()
            now_key = now.strftime("%Y%m%d%H%M")

            rows = self.remid.query(self.db, filters={}, order_by="create_time", desc=True)
            for row in rows:
                rid = row.get("id")
                iot_id = str(row.get("iot_id", "")).strip()
                if not rid or not iot_id:
                    continue

                # 依赖不满足则删除
                if not self._deps_ok(row):
                    try:
                        self.remid.delete_by_id(self.db, int(rid))
                        self.logger.info(f"Deleted invalid remid record id={rid}")
                    except Exception as e:
                        self.logger.warning(f"Delete invalid remid failed id={rid}: {e}")
                    continue

                # 依赖校验已保证组合合法，不再对未参与组合的字段进行全局无效拦截

                # 在线校验
                # online = bool(self.cache.get(iot_id))
                # if not online:
                #     continue

                # 时间匹配与去重
                if self._should_fire(row, now):
                    dedup_key = f"remid-last-minute:{rid}"
                    last_minute = self.cache.get(dedup_key)
                    if last_minute == now_key:
                        continue  # 同一分钟重复触发，忽略

                    # 推送并记录去重标记
                    topic = str(topic_tpl).format(iot_id=iot_id)
                    payload = {k: v for k, v in row.items() if k != "create_time"}
                    try:
                        self.mqtt.publish(topic, json.dumps(payload, ensure_ascii=False))
                        logging.getLogger(__name__).info(
                            f"MQTT推送满足条件的提醒数据 id={rid} topic={topic}"
                        )
                        self.cache.set(dedup_key, now_key)
                    except Exception as e:
                        self.logger.error(
                            f"MQTT publish failed for remid id={rid} topic={topic}: {e}"
                        )
        except Exception as e:
            logging.getLogger(__name__).exception(f"scan_and_fire failed: {e}")


class TaskScheduler:
    def __init__(self, mqtt: MqttService, cfg: MQTTConfig, db: Database, remid: RemidMapper, cache: LocalCache):
        self.mqtt = mqtt
        self.cfg = cfg
        self.scheduler = BackgroundScheduler(executors={"default": ThreadPoolExecutor(10)})

        # 任务：每日一句
        self.scheduler.add_job(
            self.job_get_word_every_day,
            trigger=CronTrigger(hour=1, minute=0),
        )

        # 任务：刷新时间
        self.scheduler.add_job(
            self.job_refresh_time,
            trigger=CronTrigger(hour=0, minute=0, second=1),
        )

        # 提醒扫描与触发（每分钟）
        self._remid_worker = _RemidFireWorker(db=db, remid=remid, mqtt=mqtt, cfg=cfg, cache=cache)
        self.scheduler.add_job(
            self._remid_worker.scan_and_fire,
            trigger=CronTrigger(minute="*", second=0),
        )

        self.scheduler.start()

    def job_get_word_every_day(self):
        """获取每日一句"""
        word = get_word_every_day()
        if word is None:
            return
        print(word)
        # 发布 MQTT 消息
        self.mqtt.publish(
            topic=self.cfg.topic_word_every_day,
            payload=json.dumps(word, ensure_ascii=False),
            retain=True,
        )

    def job_refresh_time(self):
        """获取刷新时间"""
        # 获取当天时间yyyy-MM-dd
        refresh_time = datetime.now().strftime("%Y-%m-%d")
        # 发布 MQTT 消息
        self.mqtt.publish(
            topic=self.cfg.topic_refresh_time,
            payload=refresh_time,
            retain=True,
        )
