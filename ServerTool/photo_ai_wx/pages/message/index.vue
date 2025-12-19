<template>
  <view class="container">
    <uni-section title="文字留言" type="line" subTitle="通过MQTT发送到设备"></uni-section>
	<uni-notice-bar v-if="offline" text="设备不在线，暂不可发送" />
    <uni-forms :modelValue="form">
      <uni-forms-item label="留言" name="msg" required>
        <uni-easyinput v-model="form.msg" maxlength="50" placeholder="请输入留言(≤50字)" />
      </uni-forms-item>
    </uni-forms>
    <view class="btns">
      <button size="mini" class="primary" @click="send">同步发送</button>
    </view>
  </view>
</template>

<script setup>
import { ref, onMounted } from 'vue'
import { checkOnline } from '../../services/api.js'
import mqtt from '../../services/mqtt.js'

const iotId = uni.getStorageSync('iot_id')
const form = ref({ msg: '' })
const offline = ref(false)

async function refreshOnline() {
  if (!iotId) { offline.value = true; return }
  try {
    const { data } = await checkOnline(iotId)
    offline.value = !(data && data.result === true)
  } catch (_) {
    offline.value = true
  }
}

async function send() {
  if (!iotId) return uni.showToast({ title: '请先绑定设备ID', icon: 'none' })
  if (!form.value.msg) return uni.showToast({ title: '请输入留言', icon: 'none' })
  await refreshOnline()
  if (offline.value) return uni.showToast({ title: '设备不在线', icon: 'none' })
  await mqtt.ensureConnected()
  const topic = `photo/${iotId}/msg`
  mqtt.publish(topic, form.value.msg)
  uni.showToast({ title: '已发送', icon: 'success' })
  form.value.msg = ''
}

onMounted(refreshOnline)
</script>

<style>
.container { padding: 24rpx; }
.btns { display:flex; gap:12rpx; margin-top: 12rpx; margin-bottom: 24rpx;}
.primary { background:#007aff; color:#fff; }
</style>