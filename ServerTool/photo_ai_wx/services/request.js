// axios风格的请求封装，基于 uni.request/uni.uploadFile 实现
// 说明：遵循需求文档，统一管理 BaseURL 与 Bearer Token；支持在运行时变更。

const DEFAULT_BASE_URL = 'https://wx.saisaiwa.com'
const DEFAULT_BEARER_TOKEN = 'photo-token-temp' // 可被本地缓存覆盖

// 读取/保存全局配置到本地缓存，便于动态调整
function getBaseUrl() {
  return uni.getStorageSync('base_url') || DEFAULT_BASE_URL
}

function setBaseUrl(url) {
  uni.setStorageSync('base_url', url)
}

function getToken() {
  // 优先读取本地缓存，其次默认值
  const t = uni.getStorageSync('auth_token')
  return t ? t : DEFAULT_BEARER_TOKEN
}

function setToken(token) {
  uni.setStorageSync('auth_token', token)
}

function buildUrl(path) {
  const base = getBaseUrl()
  if (!path) return base
  if (path.startsWith('http')) return path
  const sep = path.startsWith('/') ? '' : '/'
  return `${base}${sep}${path}`
}

// 基础请求封装，风格与 axios 接近（返回 Promise，resolve 为 { data, status }）
function request(method, url, { data = {}, headers = {}, params = {} } = {}) {
  const finalUrl = buildUrl(withParams(url, params))
  const authHeader = `Bearer ${getToken()}`
  return new Promise((resolve, reject) => {
    uni.request({
      url: finalUrl,
      method,
      data,
      header: {
        'Authorization': authHeader,
        'Content-Type': headers['Content-Type'] || 'application/json',
        ...headers
      },
      sslVerify: true,
      success: (res) => {
        resolve({ data: res.data, status: res.statusCode, raw: res })
      },
      fail: (err) => {
        reject(err)
      }
    })
  })
}

function get(url, options = {}) {
  return request('GET', url, options)
}

function post(url, options = {}) {
  return request('POST', url, options)
}

// 文件上传（multipart/form-data）
function upload(path, { filePath, name = 'image', formData = {}, headers = {} } = {}) {
  const url = buildUrl(path)
  const authHeader = `Bearer ${getToken()}`
  return new Promise((resolve, reject) => {
    uni.uploadFile({
      url,
      filePath,
      name,
      formData,
      header: {
        'Authorization': authHeader,
        ...headers
      },
      success: (res) => {
        let data = res.data
        try { data = JSON.parse(res.data) } catch (_) {}
        resolve({ data, status: res.statusCode, raw: res })
      },
      fail: (err) => reject(err)
    })
  })
}

// 工具：拼接 query 参数
function withParams(url, params) {
  const keys = Object.keys(params || {})
  if (!keys.length) return url
  const parts = []
  keys.forEach(k => {
    const v = params[k]
    if (v === undefined || v === null) return
    if (Array.isArray(v)) {
      v.forEach(item => {
        parts.push(`${encodeURIComponent(k)}=${encodeURIComponent(String(item))}`)
      })
    } else {
      parts.push(`${encodeURIComponent(k)}=${encodeURIComponent(String(v))}`)
    }
  })
  if (!parts.length) return url
  const joiner = url.includes('?') ? '&' : '?'
  return `${url}${joiner}${parts.join('&')}`
}

export default {
  getBaseUrl,
  setBaseUrl,
  getToken,
  setToken,
  buildUrl,
  request,
  get,
  post,
  upload
}