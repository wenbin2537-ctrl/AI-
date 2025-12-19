"""
Flask 服务：图片转换与下载
"""

import hashlib
from pathlib import Path
from typing import Dict, Any

from flask import Flask, request, jsonify, send_file
import logging

from modules.logging_setup import init_logging
from modules.config import load_config
from modules.auth import authorized as authorized_by_cfg
from modules.storage import Storage
from modules.image_processing import preprocess_image
from modules.image_converter import convert_bin, ConvertOptions
from modules.mqtt_service import MqttService
from modules.provider_service import WeatherService
from modules.local_cache import LocalCache
from modules.scheduler import TaskScheduler
from modules.db import Database, RemidMapper
from modules.tts import TTSUtil
import io

# 统一日志配置
init_logging()
logger = logging.getLogger(__name__)


# ----------------------------- Flask 应用 -----------------------------
app = Flask(__name__)

BASE_DIR = Path(__file__).parent
CONFIG_PATH = BASE_DIR / "config" / "config.yaml"
CFG = load_config(CONFIG_PATH)
STO = Storage(CFG.server.storage_root)
MQTT = MqttService(CFG.mqtt)  # 初始化 MQTT 服务
WEATHER = WeatherService(CFG.server)  # 初始化天气服务
CACHE = LocalCache()  # 初始化本地缓存


# 数据库初始化
DB_PATH = BASE_DIR / "config" / "remid.db"
DB = Database(str(DB_PATH))
DB.initialize([RemidMapper()])
REMID_MAPPER = RemidMapper()

# 初始化任务调度器（传入已初始化的 DB、Mapper 与 Cache）
SCHEDULER = TaskScheduler(MQTT, CFG.mqtt, DB, REMID_MAPPER, CACHE)


TTS = TTSUtil(CFG.tts)

def authorized(req) -> bool:
    """简易 Bearer Token 校验"""
    return authorized_by_cfg(req, CFG)


def toResp(data=None, state: int = 200, msg: str = "") -> Dict[str, Any]:
    """构建响应"""
    resp = {"state": state}
    if msg:
        resp["msg"] = msg
    resp["result"] = data
    return resp


def toRespSuccess(data=None) -> Dict[str, Any]:
    """构建成功响应"""
    return toResp(data, 200, "Success")


def toRespError(msg: str = "") -> Dict[str, Any]:
    """构建错误响应"""
    return toResp(None, 400, msg)


# ----------------------------- 工具函数 -----------------------------
def _parse_bool(v) -> bool:
    """将多种输入解析为布尔值。支持 True/False、"true"/"false"、"1"/"0"、"yes"/"no"、"on"/"off"。
    未提供或无法解析时返回 False。
    """
    if v is None:
        return False
    if isinstance(v, bool):
        return v
    s = str(v).strip().lower()
    return s in {"1", "true", "t", "yes", "y", "on"}
def _parse_week_field(raw) -> tuple[bool, str | None, str | None]:
    """解析并校验 week 字段。
    输入支持：
      - 字符串：如 "1,2,3,4,5" 或 "1, 3 ,7"
      - 数组：如 [1,2,3]
    输出： (ok, value, err)
      - ok: 是否校验通过
      - value: 规范化后的字符串（比如 "1,2,3"），若未提供则为 None
      - err: 错误描述（当 ok=False 时）
    规则：
      - 允许值 1..7（1=周一，7=周日）
      - 去重，按输入顺序保留
    """
    if raw is None or (isinstance(raw, str) and raw.strip() == ""):
        return True, None, None
    try:
        nums: list[int] = []
        seen = set()
        if isinstance(raw, (list, tuple)):
            it = raw
        elif isinstance(raw, str):
            it = [s for s in raw.split(",")]
        else:
            return False, None, "week must be string or array"
        for s in it:
            v = int(str(s).strip())
            if v < 1 or v > 7:
                return False, None, "week values must be 1..7"
            if v not in seen:
                nums.append(v)
                seen.add(v)
        value = ",".join(str(v) for v in nums)
        return True, value, None
    except Exception:
        return False, None, "invalid week format"


@app.route("/img/convert-bin", methods=["POST"])
def convert_bin_api():
    """图片转换：保存原图、转换为 BIN，并通过配置的 MQTT 主题发布刷新文件事件。
    Request: multipart/form-data
      - image: 文件
      - iot_id: 字符串（设备 ID）
    Header:
      - Authorization: Bearer <token>
    """

    if not authorized(request):
        return jsonify({"error": "Invalid token or missing image"}), 401

    file = request.files.get("image")
    iot_id = request.form.get("iot_id", "").strip()

    if file is None or file.filename == "" or not iot_id:
        return toRespError("Invalid image or iot_id"), 200

    try:
        # 读取原始文件内容
        file_bytes = file.read()

        # 预处理（格式转换、尺寸调整、压缩）
        file_bytes, ext = preprocess_image(file_bytes, CFG.img)

        # 以处理后的内容 MD5 作为文件名进行去重与转换
        md5_hex = hashlib.md5(file_bytes).hexdigest()

        # 用户空间与模块化存储
        us = STO.user(iot_id)
        raw_path = us.save_raw_bytes_if_absent(md5_hex, ext, file_bytes)
        bin_path = us.bin_path(md5_hex)

        # 缺少 BIN 则执行转换；存在则跳过
        if not bin_path.exists():
            logger.info(f"Converting {raw_path} to {bin_path.parent}")
            out_path = convert_bin(
                raw_png_path=raw_path, out_dir=bin_path.parent, options=ConvertOptions()
            )
            bin_path = out_path

        logger.info(f"bin_path: {bin_path}")
        # 转换完成合法性校验
        if not (bin_path.is_file() and bin_path.stat().st_size > 0):
            return toRespError("Conversion failed"), 200

        # 可选通知：通过配置的主题模板发布 MQTT 刷新文件事件
        # 支持从 form 或 query 读取 notify，默认 False
        notify = _parse_bool(request.form.get("notify", request.args.get("notify", False)))
        rel_bin_path = us.relative_to_storage(bin_path, STO.root)
        if notify:
            topic_tpl = CFG.mqtt.topic_refresh_file
            if not topic_tpl:
                return toRespError("Refresh-file topic not configured"), 200
            topic = str(topic_tpl).format(iot_id=iot_id)
            MQTT.publish_image_converted(topic, str(rel_bin_path), iot_id)

        return toRespSuccess({"bin_path": str(rel_bin_path)}), 200
    except Exception as e:
        logger.exception("convert_bin_api failed")
        return toRespError(f"{e}"), 200


@app.route("/img/delete", methods=["POST"])
def delete_image():
    """删除图片：根据 `iot_id` 与不带后缀的文件名删除同名 RAW 与 BIN 文件。
    Request: application/json
      - iot_id: 字符串（设备/用户空间标识）
      - file_name: 字符串（不带后缀，通常为内容 MD5；也兼容 `name` 字段）
    Header:
      - Authorization: Bearer <token>

    返回：统一结构，`result = {"deleted": true|false}`；当至少一个文件被删除时为 `true`。
    """
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401

    data = request.get_json(silent=True) or {}
    iot_id = str(data.get("iot_id", "")).strip()
    stem = str(data.get("file_name", data.get("name", ""))).strip()

    if not iot_id or not stem:
        return toRespError("Missing iot_id or file_name"), 200

    safe_stem = "".join(ch for ch in stem if ch.isalnum() or ch in ("_", "-", "."))
    us = STO.user(iot_id)
    raw_path = us.raw_path(safe_stem, "png")
    bin_path = us.bin_path(safe_stem)

    deleted_raw = False
    deleted_bin = False
    try:
        if raw_path.exists():
            raw_path.unlink()
            deleted_raw = True
        if bin_path.exists():
            bin_path.unlink()
            deleted_bin = True
        # 可选通知：通过配置的主题模板发布 MQTT 刷新文件事件（notify=true 时）
        notify = _parse_bool(data.get("notify", False))
        if notify:
            rel_bin_path = us.relative_to_storage(bin_path, STO.root)
            topic_tpl = CFG.mqtt.topic_refresh_file
            if not topic_tpl:
                return toRespError("Refresh-file topic not configured"), 200
            topic = str(topic_tpl).format(iot_id=iot_id)
            MQTT.publish_image_converted(topic, str(rel_bin_path), iot_id)
        return toRespSuccess({"deleted": bool(deleted_raw or deleted_bin)}), 200
    except Exception as e:
        logger.exception("delete_image failed")
        return toRespError(str(e)), 200


@app.route("/img/download", methods=["GET"])
def download_api():
    """图片下载：根据相对路径返回文件内容。"""
    rel_path = request.args.get("path", "").strip()
    if not rel_path:
        return toRespError("Invalid token or missing path"), 200

    # 安全路径拼接，防止目录穿越
    abs_path = (STO.root / Path(rel_path)).resolve()
    base = STO.root.resolve()
    if not str(abs_path).startswith(str(base)):
        return toRespError("Forbidden path"), 200

    if not abs_path.is_file():
        return toRespError("File not found"), 200

    # 返回二进制文件
    return send_file(str(abs_path), as_attachment=True)


@app.route("/image/get/raws", methods=["GET"])
def get_image_raw():
    """获取用户所有原始图片"""
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401
    iot_id = request.args.get("iot_id", "").strip()
    if not iot_id:
        return toRespError("Invalid token or missing iot_id"), 200

    us = STO.user(iot_id)
    raws = us.to_raw_json()
    return toRespSuccess(raws), 200


@app.route("/image/get/bins", methods=["GET"])
def get_image_bin():
    """获取用户所有转换后的图片"""
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401
    iot_id = request.args.get("iot_id", "").strip()
    if not iot_id:
        return toRespError("Invalid token or missing iot_id"), 200

    us = STO.user(iot_id)
    bins = us.to_bin_json()
    return toRespSuccess(bins), 200


@app.route("/iot/adcode", methods=["GET"])
def iot_adcode_api():
    """根据请求来源IP获取高德区域编码（adcode）。
    来源IP仅从请求头 `X-Forwarded-For` 或 `remote_addr` 解析。
    Header:
      - Authorization: Bearer <token>
    """

    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401

    if not CFG.server.gaode_api_key:
        return toRespError("Gaode API key not configured"), 200

    ip = (
        (request.headers.get("X-Forwarded-For", "") or request.remote_addr or "")
        .split(",")[0]
        .strip()
    )
    if not ip:
        return toRespError("Missing ip"), 200

    try:
        adcode = WEATHER.get_iot_adcode(ip)
        if not adcode:
            return toRespError("Adcode not found"), 200
        return toRespSuccess({"ip": ip, "adcode": adcode}), 200
    except Exception as e:
        logger.exception("iot_adcode_api failed")
        return toRespError(f"{e}"), 200


@app.route("/iot/weather", methods=["POST"])
def iot_weather_api():
    """根据请求参数中的 adcode 获取基础天气信息，不进行 IP 自动解析。
    Query:
      - adcode: 必填
    Header:
      - Authorization: Bearer <token>
    """

    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401

    if not CFG.server.gaode_api_key:
        return toRespError("Gaode API key not configured"), 200

    adcode = request.args.get("adcode", "").strip()
    if not adcode:
        return toRespError("Missing adcode"), 200

    try:
        weather = WEATHER.get_weather(adcode)
        if not weather:
            return toRespError("Weather not found"), 200
        return toRespSuccess(weather), 200
    except Exception as e:
        logger.exception("iot_weather_api failed")
        return toRespError(f"{e}"), 200


@app.route("/mqtt/event", methods=["POST"])
def mqtt_receive_event():
    """接收MQTT事件"""
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401
    json = request.get_json(silent=True) or {}
    if json.get("event") == "client.connected":
        CACHE.set(json["iotId"], json)
    elif json.get("event") == "client.disconnected":
        CACHE.delete(json.get("iotId", ""))
    logger.info(f"mqtt_receive_event: {json}")
    return toRespSuccess(), 200


@app.route("/health", methods=["GET"])
def health_check():
    """健康检查接口：无需鉴权。
    返回应用基本健康状态与 MQTT 连接情况。
    """
    return (
        jsonify(
            {
                "status": "ok",
                "mqtt_connected": MQTT.check_connected(),
            }
        ),
        200,
    )


@app.route("/sys/check-oline")
def get_check_online():
    """检查设备是否在线"""
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401
    iot_id = request.args.get("iotId", "").strip()
    if not iot_id:
        return jsonify({"error": "Missing iotId"}), 400
    event = CACHE.get(iot_id)
    if not event:
        return toRespSuccess(False), 200
    return toRespSuccess(True), 200


# ----------------------------- Remid 系列接口 -----------------------------


@app.route("/sys/remid/add", methods=["POST"])
def sys_remid_add():
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401
    data = request.get_json(silent=True) or {}

    iot_id = str(data.get("iot_id", "")).strip()
    title = str(data.get("title", "")).strip()
    content = str(data.get("content", ""))
    month = data.get("month")
    day = data.get("day")
    hour = data.get("hour")
    minute = data.get("minute")
    type_ = data.get("type", 0)
    week_raw = data.get("week", None)

    if not iot_id:
        return toRespError("Missing iot_id"), 200
    if not title or month is None or day is None or hour is None or minute is None:
        return toRespError("Missing required fields: title/month/day/hour/minute"), 200

    try:
        month = int(month)
        day = int(day)
        hour = int(hour)
        minute = int(minute)
        type_ = int(type_)
    except Exception:
        return toRespError("Invalid number fields"), 200

    # 基本范围校验（可按需调整）
    if not (month <= 12 and day <= 31 and hour <= 23 and minute <= 59 and type_ >= 0):
        return toRespError("Invalid field ranges"), 200

    ok, week_val, err = _parse_week_field(week_raw)
    if not ok:
        return toRespError(err or "Invalid week"), 200

    try:
        new_id = REMID_MAPPER.insert(
            DB,
            {
                "title": title,
                "content": content,
                "iot_id": iot_id,
                "type": type_,
                "month": month,
                "day": day,
                "hour": hour,
                "minute": minute,
                "week": week_val,
            },
        )
        return toRespSuccess({"id": new_id}), 200
    except Exception as e:
        logger.exception("sys_remid_add failed")
        return toRespError(str(e)), 200


@app.route("/sys/remid/del", methods=["POST"])
def sys_remid_del():
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401
    rid = request.args.get("id", None)
    if rid is None:
        return toRespError("Missing id"), 200

    try:
        rid = int(rid)
    except Exception:
        return toRespError("Invalid id"), 200

    try:
        row = REMID_MAPPER.get_by_id(DB, rid)
        if not row:
            return toRespError("Record not found"), 200
        deleted = REMID_MAPPER.delete_by_id(DB, rid)
        return toRespSuccess({"deleted": deleted}), 200
    except Exception as e:
        logger.exception("sys_remid_del failed")
        return toRespError(str(e)), 200


@app.route("/sys/remid/find", methods=["GET"])
def sys_remid_find():
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401
    iot_id = request.args.get("iot_id", "").strip()
    type_q = request.args.get("type", None)
    page = request.args.get("page", 1)
    page_size = request.args.get("page_size", 20)

    if not iot_id:
        return toRespError("Missing iot_id"), 200

    try:
        page = int(page)
        page_size = int(page_size)
        filters = {"iot_id": iot_id}
        if type_q is not None and str(type_q).strip() != "":
            filters["type"] = int(type_q)
    except Exception:
        return toRespError("Invalid pagination or type"), 200

    try:
        result = REMID_MAPPER.paginate(
            DB,
            filters=filters,
            order_by="create_time",
            desc=True,
            page=page,
            page_size=page_size,
        )
        return toRespSuccess(result), 200
    except Exception as e:
        logger.exception("sys_remid_find failed")
        return toRespError(str(e)), 200


@app.route("/sys/remid/update", methods=["POST"])
def sys_remid_update():
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401
    data = request.get_json(silent=True) or {}

    rid = data.get("id")
    if rid is None:
        return toRespError("Missing id"), 200
    try:
        rid = int(rid)
    except Exception:
        return toRespError("Invalid id"), 200

    required_fields = ["title", "content", "type", "month", "day", "hour", "minute"]
    for f in required_fields:
        if f not in data:
            return toRespError(f"Missing field: {f}"), 200

    try:
        updates = {
            "title": str(data.get("title", "")).strip(),
            "content": str(data.get("content", "")),
            "type": int(data.get("type", 0)),
            "month": int(data.get("month")),
            "day": int(data.get("day")),
            "hour": int(data.get("hour")),
            "minute": int(data.get("minute")),
        }
        # 可选字段：week
        ok, week_val, err = _parse_week_field(data.get("week", None))
        if not ok:
            return toRespError(err or "Invalid week"), 200
        if week_val is not None:
            updates["week"] = week_val
    except Exception:
        return toRespError("Invalid number fields in update"), 200

    # 基本范围校验（可按需调整）
    if not (
        updates["month"] <= 12
        and updates["day"] <= 31
        and updates["hour"] <= 23
        and updates["minute"] <= 59
        and updates["type"] >= 0
        and updates["title"]
    ):
        return toRespError("Invalid field ranges or empty required values"), 200

    try:
        affected = REMID_MAPPER.update_by_id(DB, rid, updates)
        row = REMID_MAPPER.get_by_id(DB, rid)
        if not row:
            return toRespError("Record not found"), 200
        return toRespSuccess({"updated": affected}), 200
    except Exception as e:
        logger.exception("sys_remid_update failed")
        return toRespError(str(e)), 200



# ----------------------------- TTS语音合成接口 -----------------------------

@app.route("/ai/tts", methods=["POST"])
def text_to_tts():
    """
    文本转语音接口
    ---
    tags:
      - TTS
    parameters:
      - name: text
        in: body
        type: string
        required: true
        description: 要转换为语音的文本
    responses:
      200:
        description: 成功返回语音文件
        schema:
          type: file
    """
    if not authorized(request):
        return jsonify({"error": "Invalid token"}), 401
    data = request.get_json(silent=True) or {}
    text = data.get("text", None)
    if text is None:
        return toRespError("Missing text"), 200
    try:
        # local_ogg = "C:/Users/ADMIN/Downloads/activation.ogg"
        audio_data = TTS.tts(text)
        # audio_data = open(local_ogg, "rb").read()
        return send_file(io.BytesIO(audio_data), mimetype="audio/ogg", as_attachment=True, download_name="tts.ogg"), 200
    except Exception as e:
        logger.exception("text_to_tts failed")
        return toRespError(str(e)), 200




if __name__ == "__main__":
    # 在容器/本地运行服务
    app.run(host=CFG.server.host, port=CFG.server.port, debug=False)
