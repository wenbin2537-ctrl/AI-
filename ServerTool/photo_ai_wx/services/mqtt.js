// MQTT 客户端封装：连接、订阅、发布，基于 utils/mqtt.min.js
import mqtt from 'mqtt/dist/mqtt'

let DEFAULT_MQTT_URL = 'wxs://wx.saisaiwa.com/mqtt'
// #ifdef H5
DEFAULT_MQTT_URL = 'wss://wx.saisaiwa.com/mqtt'
// #endif

let client = null
let connected = false
let listeners = {
  connect: [],
  error: [],
  close: []
}

// 原始消息回调注册器（观察者）: Set(fn)
const rawMessageHandlers = new Set()
// 已订阅主题集合，用于重连时自动恢复订阅
const subscribedTopics = new Set()
let lastMessageAt = 0
let watchdog = null
const WATCHDOG_INTERVAL = 5000
const HEARTBEAT_GAP = 12000

function emit(event, payload) {
  (listeners[event] || []).forEach(fn => {
    try { fn(payload) } catch (e) { console.error('MQTT listener error', e) }
  })
}

export function onConnect(fn) { listeners.connect.push(fn) }
export function onError(fn) { listeners.error.push(fn) }
export function onClose(fn) { listeners.close.push(fn) }

export function connect(url = DEFAULT_MQTT_URL, options = {}) {
  if (client) return client
  const opt = {
    reconnectPeriod: 3000,
    connectTimeout: 10_000,
    keepalive: options.keepalive ?? 15,
    clean: options.clean ?? false,
    ...options
  }
  // 使用缓存设备号构造客户端ID为 {iot_id}_wx
  const iotId = uni.getStorageSync('iot_id')
  if (iotId) {
      const rand = Math.floor(10000 + Math.random() * 90000)
      opt.clientId = `${iotId}_wx_${rand}`
  }
  client = mqtt.connect(url, opt)
  client.on('connect', () => {
    connected = true
    lastMessageAt = Date.now()
    emit('connect')
    // 重连后恢复所有已订阅主题
    try {
      subscribedTopics.forEach(t => { try { client.subscribe(t) } catch (_) {} })
    } catch (_) {}
    if (!watchdog) {
      watchdog = setInterval(() => {
        if (!connected) return
        if (!subscribedTopics.size) return
        const diff = Date.now() - lastMessageAt
        if (diff > HEARTBEAT_GAP) {
          try { client.end(true) } catch (_) {}
          client = null
          connected = false
          try { connect(url, options) } catch (_) {}
        }
      }, WATCHDOG_INTERVAL)
    }
  })
  client.on('message', (topic, payload) => {
    console.log('MQTT message', topic, payload.toString())
    lastMessageAt = Date.now()
    // 不做任何处理，直接把原始参数信息分发给已注册的回调
    rawMessageHandlers.forEach(fn => {
      try { fn(topic, payload) } catch (e) { console.error('MQTT raw handler error', e) }
    })
  })
  client.on('error', (err) => {
    emit('error', err)
  })
  client.on('close', () => {
    connected = false
    emit('close')
  })
  return client
}

export function ensureConnected() {
  // 前提条件：存在设备ID才允许建立连接
  const iotId = uni.getStorageSync('iot_id')
  if (!iotId) return Promise.resolve(false)
  if (connected) return Promise.resolve(true)
  return new Promise((resolve) => {
    const off = () => {
      // 仅一次
      listeners.connect = listeners.connect.filter(fn => fn !== on)
    }
    const on = () => { off(); resolve(true) }
    listeners.connect.push(on)
    if (!client) connect()
  })
}

export async function subscribe(topic, opts = {}) {
  // 没有设备ID不自动建立连接，直接返回
  const iotId = uni.getStorageSync('iot_id')
  if (!iotId) return
  await ensureConnected()
  subscribedTopics.add(topic)
  const subOpts = { qos: 1, ...opts }
  client.subscribe(topic, subOpts)
}

export async function unsubscribe(topic, opts = {}) {
  const iotId = uni.getStorageSync('iot_id')
  if (!iotId) return
  await ensureConnected()
  subscribedTopics.delete(topic)
  try { client.unsubscribe(topic, opts) } catch (_) {}
}

export async function publish(topic, message, opts = {}) {
  // 没有设备ID不自动建立连接，直接返回
  const iotId = uni.getStorageSync('iot_id')
  if (!iotId) return
  await ensureConnected()
  const payload = typeof message === 'string' ? message : JSON.stringify(message)
  client.publish(topic, payload, { qos: 1, retain: false, ...opts })
}

export function disconnect() {
  try { client && client.end(true) } catch (_) {}
  client = null
  connected = false
  subscribedTopics.clear()
  rawMessageHandlers.clear()
  if (watchdog) { clearInterval(watchdog); watchdog = null }
}

// 注册原始消息回调（观察者模式）
export function onMessage(fn) {
  rawMessageHandlers.add(fn)
  return () => offMessage(fn)
}

export function offMessage(fn) {
  rawMessageHandlers.delete(fn)
}

export default {
  connect,
  ensureConnected,
  subscribe,
  unsubscribe,
  publish,
  onConnect,
  onMessage,
  offMessage,
  onError,
  onClose,
  disconnect
}
