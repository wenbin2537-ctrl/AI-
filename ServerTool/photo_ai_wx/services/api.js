// API 接口模块；每个函数对应一个具体接口，统一参数与错误处理
// 参照 API_AI_README.md 与 需求.md
import req from './request.js'

// 图片相关
export async function getRawImages(iotId) {
  return req.get('/image/get/raws', { params: { iot_id: iotId } })
}

export function getDownloadUrl(storageRelativePath) {
  // 服务器返回的是 storage 相对路径，需要拼接下载接口
  return req.buildUrl('/img/download') + `?path=${encodeURIComponent(storageRelativePath)}`
}

export async function uploadImage(filePath, iotId, notify = false) {
  return req.upload('/img/convert-bin', {
    filePath,
    name: 'image',
    formData: { iot_id: iotId, notify: notify ? 'true' : 'false' }
  })
}

export async function deleteImage(iotId, fileName, notify = false) {
  return req.post('/img/delete', {
    data: { iot_id: iotId, file_name: fileName, notify }
  })
}

// IOT相关

// 在线状态
export async function checkOnline(iotId) {
  return req.get('/sys/check-oline', { params: { iotId } })
}

// Remid 提醒管理
export async function addRemid(payload) {
  // payload: { iot_id, title, content, type, month, day, hour, minute }
  return req.post('/sys/remid/add', { data: payload })
}

export async function delRemid(id) {
  return req.post('/sys/remid/del', { params: { id } })
}

export async function findRemid({ iot_id, type = '', page = 1, page_size = 20 }) {
  return req.get('/sys/remid/find', { params: { iot_id, type, page, page_size } })
}

export async function updateRemid(payload) {
  // payload: { id, title, content, type, month, day, hour, minute }
  return req.post('/sys/remid/update', { data: payload })
}

export default {
  getRawImages,
  getDownloadUrl,
  uploadImage,
  deleteImage,
  checkOnline,
  addRemid,
  delRemid,
  findRemid,
  updateRemid
}
