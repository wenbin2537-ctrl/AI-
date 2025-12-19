# API 文档

## 前言
此项目支持使用 MQTT 接入指定服务器，同时也支持基于 Flask 的 HTTP 接入。
- MQTT 用于转发发布数据；HTTP 提供图片上传、下载以及系统/设备相关接口。
- 通过外部配置文件 `config.yaml` 读取 MQTT 服务器地址、端口、用户名、密码与简易 Token 等参数。

## 统一响应与鉴权
- 鉴权：接口需在 Header 携带 `Authorization: Bearer <token>`，除特别说明。
- 统一响应结构（除 401 场景外）：
  - 成功：`{"state":200,"msg":"Success","result":<data>}`
  - 失败：`{"state":400,"msg":"<错误描述>","result":null}`
- 未授权：返回 401（例如 `{"error":"Invalid token"}` 或 `{"error":"Invalid token or missing image"}`）。


## 图片接口

### 图片转换
> 将外部上传的图片转换为 LVGL BIN，并保存到设备目录；可选地按配置的主题发布刷新文件事件（当 `notify=true` 时）。

- Method: `POST`
- URL: `/img/convert-bin`
- Header:
  - `Authorization: Bearer <token>`
- Request Body: `multipart/form-data`
  - `image`: 文件，必填
  - `iot_id`: 字符串，必填，设备 ID
  - `notify`: 布尔，选填，默认 `false`；为 `true` 时会发布刷新文件事件到 MQTT。
- Response:
  - 成功：`{"state":200,"msg":"Success","result":{"bin_path":"<相对路径>"}}`
  - 失败：`{"state":400,"msg":"Invalid image or iot_id"}` 等
  - 未授权：`401 {"error":"Invalid token or missing image"}`

发布主题：当 `notify=true` 时，使用 `config.yaml` 的 `mqtt.topic.refresh-file` 模板（如 `photo/{iot_id}/refresh_file`），服务将自动填充 `{iot_id}` 并发布。

处理步骤：
- 读取原始文件内容并进行图片预处理（格式、尺寸、压缩）
- 以处理后内容 MD5 作为文件名进行去重与转换
- 缺少 BIN 则执行转换，存在则跳过
- 当 `notify=true` 时，通过配置的刷新文件主题发布事件


### 图片下载
> 根据相对路径返回文件。

- Method: `GET`
- URL: `/img/download`
- Header: 无
- Query:
  - `path`: 字符串，必填，要下载的图片相对路径
- Response:
  - 成功：直接返回文件内容
  - 失败：`{"state":400,"msg":"Forbidden path"}` 或 `{"state":400,"msg":"File not found"}` 等


### 获取用户所有原始图片
- Method: `GET`
- URL: `/image/get/raws`
- Header:
  - `Authorization: Bearer <token>`
- Query:
  - `iot_id`: 字符串，必填
- Response:
  - 成功：`{"state":200,"msg":"Success","result":[...]}`
  - 失败：`{"state":400,"msg":"Invalid token or missing iot_id"}`
  - 未授权：`401 {"error":"Invalid token"}`


### 获取用户所有 BIN 图片
- Method: `GET`
- URL: `/image/get/bins`
- Header:
  - `Authorization: Bearer <token>`
- Query:
  - `iot_id`: 字符串，必填
- Response：同上（raws），未授权返回 401。


## 图片预处理
> 上传转换前根据 `config.yaml` 的 `img-handler` 配置，对图片进行格式、尺寸与压缩预处理。

配置项示例（`config.yaml`）：
```
img-handler:
  type: png                 # 目标格式，当前强制使用 png 以兼容 LVGL 转换
  quality: 80               # 压缩质量(0-100)，PNG映射为 compress_level
  width: 480                # 目标宽度
  height: 320               # 目标高度
  resize_mode: center_shrink # 尺寸调整方式：crop/scale/stretch/center_shrink
```

尺寸调整说明：
- `crop`: 等比缩放后居中裁剪，输出固定尺寸
- `scale`: 等比例缩放以适配在目标框内，不拉伸，可能小于目标尺寸
- `stretch`: 强制拉伸到目标尺寸，可能失真
- `center_shrink`: 围绕中心仅在超出时缩小，不拉伸不放大

处理流程：
- 校验并转换到目标格式（PNG），矫正 EXIF 方向
- 根据 `width/height/resize_mode` 进行尺寸调整
- 按 `quality` 映射 PNG 压缩等级进行压缩优化
- 保存至用户 `raw` 目录后，继续后续 BIN 转换与 MQTT 发布流程


## 系统与设备接口

### 在线状态检查
> 检查设备是否在线（通过本地缓存的 MQTT 事件）。

- Method: `GET`
- URL: `/sys/check-oline`
- Header:
  - `Authorization: Bearer <token>`
- Query:
  - `iotId`: 字符串，必填
- Response:
  - 成功：`{"state":200,"msg":"Success","result":true|false}`
  - 失败：`{"state":400,"msg":"Missing iotId"}`
  - 未授权：`401 {"error":"Invalid token"}`


## Remid 提醒接口
> 面向设备的提醒/待办的数据管理接口（表 `remid`）。

数据字段：
- `id`: 主键
- `title`: 标题（必填）
- `content`: 内容（可空）
- `iot_id`: 设备标识（必填，已建立索引）
- `type`: 类型（整型，非空，默认 0）
- `month/day/hour/minute`: 定时字段（必填）
- `week`: 周字段（选填），逗号分隔的 1..7（1=周一，7=周日），如 `"1,2,3,4,5"`；也可传数组 `[1,2,3]`，服务端会进行去重与规范化。
- `create_time`/`update_time`: 创建/更新时间

### 新增提醒
- Method: `POST`
- URL: `/sys/remid/add`
- Header:
  - `Authorization: Bearer <token>`
- Body(JSON):
  - `iot_id`(必填), `title`(必填), `content`(选填),
  - `month`(1-12), `day`(1-31), `hour`(0-23), `minute`(0-59),
  - `type`(>=0，默认 0)
  - `week`(选填)：字符串或数组，取值 1..7（1=周一，7=周日），逗号分隔；合法则写入，否则返回错误。
- Response:
  - 成功：`{"state":200,"msg":"Success","result":{"id":<new_id>}}`
  - 失败：`{"state":400,"msg":"Missing iot_id"}`、`{"state":400,"msg":"Missing required fields: title/month/day/hour/minute"}` 等

示例：
```json
{
  "iot_id": "dev-001",
  "title": "喝水提醒",
  "content": "每小时一次",
  "month": 11,
  "day": 3,
  "hour": 9,
  "minute": 30,
  "type": 0,
  "week": "1,2,3,4,5"
}
```

### 删除提醒（按 id）
- Method: `POST`
- URL: `/sys/remid/del`
- Header:
  - `Authorization: Bearer <token>`
- Body(JSON):
- `id`: 整数，必填
- Response:
  - 成功：`{"state":200,"msg":"Success","result":{"deleted":1}}`
  - 失败：`{"state":400,"msg":"Record not found"}` 或 `{"state":400,"msg":"Invalid id"}`

示例：
```json
{ "id": 123 }
```

### 查询提醒（分页与类型过滤）
- Method: `GET`
- URL: `/sys/remid/find`
- Header:
  - `Authorization: Bearer <token>`
- Query:
  - `iot_id`: 字符串，必填
  - `type`: 整数，选填（若提供则按类型过滤）
  - `page`: 整数，选填，默认 `1`
  - `page_size`: 整数，选填，默认 `20`
- Response（分页结构）：
```json
{
  "state": 200,
  "msg": "Success",
  "result": {
    "page": 1,
    "page_size": 20,
    "total_items": 3,
    "total_pages": 1,
    "items": [
      {
        "id": 123,
        "title": "喝水提醒",
        "content": "每小时一次",
        "iot_id": "dev-001",
        "type": 0,
        "month": 11,
        "day": 3,
        "hour": 9,
        "minute": 30,
        "week": "1,2,3,4,5",
        "create_time": "2024-11-03 10:00:00",
        "update_time": "2024-11-03 10:00:00"
      }
    ]
  }
}
```

### 更新提醒（按 id 全量更新）
- Method: `POST`
- URL: `/sys/remid/update`
- Header:
  - `Authorization: Bearer <token>`
- Body(JSON)：除 `iot_id` 外所有字段必填（`iot_id` 不允许更新）
  - `id`, `title`, `content`, `type(>=0)`, `month(1-12)`, `day(1-31)`, `hour(0-23)`, `minute(0-59)`
  - `week`(选填)：同新增的定义，若提供则更新；不提供则保持不变。
  - 说明：若传入 `iot_id` 字段将被忽略，不会更新设备标识。
- Response：
  - 成功：`{"state":200,"msg":"Success","result":{"updated":1}}`
  - 失败：`{"state":400,"msg":"Invalid field ranges or empty required values"}` 等


## 物联网接口

### 根据来源 IP 获取高德区域编码
- Method: `GET`
- URL: `/iot/adcode`
- Header:
  - `Authorization: Bearer <token>`
- 说明：从 `X-Forwarded-For` 或 `remote_addr` 解析来源 IP。
- Response:
  - 成功：`{"state":200,"msg":"Success","result":{"ip":"1.2.3.4","adcode":"xxxxx"}}`
  - 失败：`{"state":400,"msg":"Gaode API key not configured"}` 或 `{"state":400,"msg":"Missing ip"}` 等

### 根据 adcode 获取天气
- Method: `POST`
- URL: `/iot/weather`
- Header:
  - `Authorization: Bearer <token>`
- Query:
  - `adcode`: 字符串，必填
- Response:
  - 成功：`{"state":200,"msg":"Success","result":{...天气数据...}}`
  - 失败：`{"state":400,"msg":"Weather not found"}` 等


## MQTT 事件回调（内部）
- Method: `POST`
- URL: `/mqtt/event`
- Header:
  - `Authorization: Bearer <token>`
- Body(JSON):
  - `event`: `client.connected` 或 `client.disconnected`
  - 其他字段：`iotId` 等，用于缓存在线状态
- 说明：该接口用于记录设备在线状态，一般由 MQTT 代理或网关调用，非前端业务接口。