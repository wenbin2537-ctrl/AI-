<template>
  <view class="container">
    <uni-notice-bar v-if="!iotId" text="请先在绑定页绑定设备ID" />

    <view v-else>
      <uni-section title="已有提醒" type="line" />
      <uni-list>
        <uni-list-item
          v-for="item in items"
          :key="item.id"
          :title="formatTitle(item)"
          :note="formatNote(item)"
          clickable
          @click="toEdit(item)"
        />
      </uni-list>

      <!-- 右下角悬浮新增按钮 -->
      <uni-fab :content="[]" @fabClick="toCreate" :horizontal="'right'" :vertical="'bottom'" :pattern="fabPattern" />
    </view>
  </view>
</template>

<script setup>
// 通知列表页：展示现有提醒，点击进入编辑页；右下角悬浮按钮新增
import { ref, onMounted } from 'vue'
import { onShow } from '@dcloudio/uni-app'
import api from '../../services/api.js'

const iotId = uni.getStorageSync('iot_id')
const items = ref([])

function formatTitle(it) {
  const typeNames = ['用药提醒','作息提醒','纪念日/生日','其他']
  return it.title && it.title.trim() ? it.title : typeNames[it.type || 0]
}
function pad(n) { return String(n).padStart(2, '0') }
function formatTime(it) {
  const hasHm = (it.hour !== undefined && it.hour !== -1) && (it.minute !== undefined && it.minute !== -1)
  const hmStr = hasHm ? `${pad(it.hour)}:${pad(it.minute)}` : ''
  // week: 字符串或数组
  let weekArr = []
  if (it.week !== undefined && it.week !== null && it.week !== -1) {
    if (Array.isArray(it.week)) weekArr = it.week.map(n => Number(n)).filter(n => n>=1 && n<=7)
    else if (typeof it.week === 'string') weekArr = it.week.split(',').map(s => Number(s.trim())).filter(n => n>=1 && n<=7)
  }
  if (weekArr.length > 0) {
    const map = ['一','二','三','四','五','六','日']
    const ws = weekArr.map(n => map[n-1]).join('、')
    return hmStr ? `周${ws} ${hmStr}` : `周${ws}`
  }
  const hasDate = (it.month !== undefined && it.month !== -1) && (it.day !== undefined && it.day !== -1)
  if (hasDate) {
    const md = `${it.month}月${it.day}日`
    return hmStr ? `${md} ${hmStr}` : md
  }
  if (hasHm) return `每日 ${hmStr}`
  return ''
}
function formatNote(it) {
  const timeStr = formatTime(it)
  const content = it.content || ''
  return timeStr ? `${timeStr}${content ? ' · ' + content : ''}` : content
}

async function load() {
  if (!iotId) return
  const { data } = await api.findRemid({ iot_id: iotId, page_size: -1 })
  const list = (data && data.result && data.result.items) || data.items || []
  items.value = Array.isArray(list) ? list : []
}

function toEdit(it) {
  uni.navigateTo({ url: `/pages/notify/edit?id=${it.id}` })
}
function toCreate() {
  uni.navigateTo({ url: '/pages/notify/edit' })
}

const fabPattern = {
  buttonColor: '#007aff'
}

onMounted(load)
onShow(load)
</script>

<style>
.container { padding: 16rpx; }
.label { color:#444; }
.hint { color:#8f8f94; padding: 16rpx; }
</style>