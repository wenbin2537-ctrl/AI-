<template>
  <view class="container">
    <uni-section title="设备在线状态" type="line">
      <template v-slot:right>
        <view class="section-actions" @click="refresh" hover-class="hover">
          <uni-icons type="refresh" color="#007aff" size="22" />
        </view>
      </template>
    </uni-section>
    <uni-card title="当前状态" :extra="statusText">
      <view>设备ID：{{ iotId || '未绑定' }}</view>
      <view>检测时间：{{ checkedAt ? checkedAt : '--' }}</view>
    </uni-card>
  </view>
</template>

<script setup>
import { ref, computed } from 'vue'
import { checkOnline } from '../../services/api.js'

const iotId = uni.getStorageSync('iot_id')
const online = ref(false)
const checkedAt = ref('')
const statusText = computed(()=> online.value ? '在线' : '离线')

async function refresh() {
  if (!iotId) return uni.showToast({ title: '请先绑定设备ID', icon: 'none' })
  const { data } = await checkOnline(iotId)
  online.value = !!(data && data.result === true)
  checkedAt.value = new Date().toLocaleString()
}

refresh()
</script>

<style>
.container { padding: 24rpx; }
.section-actions { display:flex; align-items:center; padding: 8rpx; border-radius: 8rpx; }
.hover { background: rgba(0,122,255,0.06); }
</style>