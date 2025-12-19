<template>
  <view class="container">
    <uni-section title="地理位置同步" type="line" subTitle="选择城市并同步天气数据到设备"></uni-section>
    <uni-notice-bar v-if="offline" text="设备不在线，暂不可同步" />
    <view class="card">
      <uni-combox
        v-model="keyword"
        :candidates="candidates"
        placeholder="输入城市名，如 北京/杭州"
      />
      <button class="primary" size="mini" @click="sync">确定同步</button>
    </view>
  </view>
  
</template>

<script setup>
import { ref, onMounted } from 'vue'
import { checkOnline } from '../../services/api.js'
import mqtt from '../../services/mqtt.js'
import adcodeData from '../../static/adcode.json'

const iotId = uni.getStorageSync('iot_id')
const offline = ref(false)
const candidates = ref([])
const labelToCode = ref({})
const keyword = ref('')

function initAdcodes() {
  const list = Array.isArray(adcodeData) ? adcodeData : []
  for (const prov of list) {
    const pName = prov.provice || prov.province || ''
    const cities = Array.isArray(prov.city) ? prov.city : []
    for (const c of cities) {
      if (c && c.adcode && c.name) {
        const label = pName ? `${pName}-${c.name}` : c.name
        labelToCode.value[label] = c.adcode
        candidates.value.push(label)
      }
    }
  }
}

async function refreshOnline() {
  if (!iotId) { offline.value = true; return }
  try {
    const { data } = await checkOnline(iotId)
    offline.value = !(data && data.result === true)
  } catch (_) { offline.value = true }
}

async function sync() {
  if (!iotId) return uni.showToast({ title: '请先绑定设备ID', icon: 'none' })
  await refreshOnline()
  if (offline.value) return uni.showToast({ title: '设备不在线', icon: 'none' })
  const code = labelToCode.value[keyword.value]
  if (!code) return uni.showToast({ title: '请从候选中选择城市', icon: 'none' })
  await mqtt.ensureConnected()
  const topic = `photo/${iotId}/adcode`
  mqtt.publish(topic, String(code))
  uni.showToast({ title: '已同步', icon: 'success' })
}

onMounted(() => { initAdcodes(); refreshOnline() })
</script>

<style>
.container { padding: 24rpx; }
.card { background:#fff; border-radius:16rpx; padding:24rpx; box-shadow:0 6rpx 24rpx rgba(0,0,0,0.06); display:flex; flex-direction:column; gap:20rpx; }
.primary { background:#007aff; color:#fff; border:none; border-radius:12rpx; padding:12rpx; font-size:28rpx; }
</style>