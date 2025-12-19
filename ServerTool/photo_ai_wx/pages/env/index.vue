<template>
  <view class="container">
    <uni-section title="环境检测" type="line" subTitle="实时订阅设备环境数据"></uni-section>
    <uni-notice-bar v-if="offline" text="设备不在线，无法订阅环境数据" />
    <view v-else class="cards">
      <uni-card title="温度" :extra="tempText" />
      <uni-card title="湿度" :extra="humidityText" />
      <uni-card title="电量" :extra="batteryText" />
      <uni-card title="充电状态" :extra="chargingText" />
    </view>
  </view>
</template>

<script setup>
import { ref, onMounted, onUnmounted, computed } from 'vue'
import { checkOnline } from '../../services/api.js'
import mqtt from '../../services/mqtt.js'

const iotId = uni.getStorageSync('iot_id')
const topic = iotId ? `photo/${iotId}/env` : ''
const offline = ref(false)
const env = ref({ temp: null, humidity: null, battery: null, is_charging: null })

const tempText = computed(() => env.value.temp == null ? '--' : `${Number(env.value.temp).toFixed(1)} °C`)
const humidityText = computed(() => env.value.humidity == null ? '--' : `${Number(env.value.humidity).toFixed(1)} %`)
const batteryText = computed(() => env.value.battery == null ? '--' : `${parseInt(env.value.battery)} %`)
const chargingText = computed(() => env.value.is_charging ? '充电中' : '未充电')

let offMsg = null
async function init() {
  if (!iotId) { offline.value = true; return }
  try {
    const { data } = await checkOnline(iotId)
    offline.value = !(data && data.result === true)
  } catch (_) { offline.value = true }
  offMsg = mqtt.onMessage((t, payload) => {
    if (t === topic) {
      try {
        const msg = JSON.parse(payload.toString())
        env.value = msg
        offline.value = false
      } catch (e) { console.warn('env parse error', e) }
    }
  })
  mqtt.subscribe(topic)
}

onMounted(init)
onUnmounted(() => {
  try { offMsg && offMsg() } catch (_) {}
  try { mqtt.unsubscribe(topic) } catch (_) {}
})
</script>

<style>
.container { padding: 24rpx; }
.cards { display:flex; flex-direction:column; gap: 12rpx; }
</style>