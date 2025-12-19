<template>
  <view class="home">
    <uni-card class="hero" is-shadow="true">
      <view class="hero-head">
        <image class="logo" src="/static/logo.svg" mode="aspectFit"/>
        <view class="titles">
          <text class="app-name">AI智能相册</text>
          <text class="app-sub">微信小程序 · 设备控制中心</text>
        </view>
      </view>
      <view class="hero-foot">
        <view class="kv">
          <text class="kv-label">设备ID</text>
          <text class="kv-value" :class="{ weak: !isBound }">{{ iotId || '未绑定' }}</text>
        </view>
        <button class="bind-btn" size="mini" @click="goBind">{{ isBound ? '更换设备' : '去绑定' }}</button>
      </view>
    </uni-card>

    <uni-notice-bar v-if="!isBound" showIcon text="请先绑定设备ID，才能使用全部功能" />

    <uni-section title="快捷功能" type="line" subTitle="触手可达的设备能力"></uni-section>

    <view class="grid-wrap">
      <uni-grid :column="3" :showBorder="false" :square="false">
        <uni-grid-item v-for="item in menus" :key="item.url">
          <view class="menu-item" @click="to(item.url)">
            <view class="icon-wrap" :style="{ background: item.bg }">
              <uni-icons :type="item.icon" color="#fff" size="28" />
            </view>
            <text class="menu-text">{{ item.text }}</text>
          </view>
        </uni-grid-item>
      </uni-grid>
    </view>

    <uni-section title="设备工具" type="line" subTitle="查看、同步与管理"></uni-section>
    <view class="tools">
      <uni-card is-shadow="true" class="tool-card" @click="to('/pages/online/index')">
        <view class="tool">
          <uni-icons type="info" color="#5856d6" size="28"/>
          <view class="tool-texts">
            <text class="tool-title">设备在线状态</text>
            <text class="tool-sub">查看设备是否在线、最近连接时间</text>
          </view>
        </view>
      </uni-card>
      <uni-card is-shadow="true" class="tool-card" @click="to('/pages/geo/index')">
        <view class="tool">
          <uni-icons type="location-filled" color="#00c7be" size="28"/>
          <view class="tool-texts">
            <text class="tool-title">地理位置同步</text>
            <text class="tool-sub">选择城市并同步到设备</text>
          </view>
        </view>
      </uni-card>
      <uni-card is-shadow="true" class="tool-card" @click="to('/pages/env/index')">
        <view class="tool">
          <uni-icons type="settings" color="#ff9f0a" size="28"/>
          <view class="tool-texts">
            <text class="tool-title">环境检测信息</text>
            <text class="tool-sub">实时温湿度、电量与充电状态</text>
          </view>
        </view>
      </uni-card>
    </view>
  </view>
</template>

<script setup>
import { ref, computed, onMounted } from 'vue'
import { onShow } from '@dcloudio/uni-app'

const iotId = ref('')
const isBound = computed(() => !!iotId.value)

const menus = [
  { text: '相册管理', icon: 'image', bg: '#ff9500', url: '/pages/album/index' },
  { text: '提醒事项', icon: 'notification', bg: '#ff3b30', url: '/pages/notify/index' },
  { text: '文字留言', icon: 'chat', bg: '#34c759', url: '/pages/message/index' },
]

function refreshIotId() {
  try { iotId.value = uni.getStorageSync('iot_id') || '' } catch (_) { iotId.value = '' }
}

function goBind() { uni.navigateTo({ url: '/pages/bind/index' }) }

function to(url) {
  if (!isBound.value && url !== '/pages/bind/index') {
    uni.showModal({
      title: '未绑定设备',
      content: '使用该功能前，请先绑定设备ID。是否前往绑定？',
      confirmText: '去绑定',
      success(res) { if (res.confirm) goBind() }
    })
    return
  }
  uni.navigateTo({ url })
}

onMounted(refreshIotId)

onShow(() => {
  const id = uni.getStorageSync('iot_id')
  if (!id) {
    uni.reLaunch({ url: '/pages/bind/index' })
  }
})
</script>

<style>
.home { padding: 24rpx; background: linear-gradient(180deg, #f8f9fb 0%, #ffffff 100%); }
.hero { border-radius: 24rpx; }
.hero-head { display:flex; align-items:center; gap:20rpx; }
.logo { width: 96rpx; height: 96rpx; border-radius: 20rpx; }
.titles { display:flex; flex-direction:column; }
.app-name { font-size: 36rpx; font-weight: 600; color: #1c1c1e; }
.app-sub { font-size: 24rpx; color:#8e8e93; margin-top: 6rpx; }
.hero-foot { margin-top: 16rpx; display:flex; align-items:center; justify-content:space-between; }
.kv { display:flex; align-items:center; gap:12rpx; }
.kv-label { font-size: 24rpx; color:#8e8e93; }
.kv-value { font-size: 28rpx; color:#1c1c1e; }
.kv-value.weak { color:#ff3b30; }
.bind-btn { background:#007aff; color:#fff; }
.grid-wrap { margin-top: 16rpx; }
.menu-item { display:flex; flex-direction:column; align-items:center; padding:24rpx 0; }
.icon-wrap { width:64rpx; height:64rpx; border-radius:18rpx; display:flex; align-items:center; justify-content:center; }
.menu-text { margin-top: 12rpx; font-size: 26rpx; color:#1c1c1e; }
.tools { margin-top: 8rpx; display:flex; flex-direction:column; gap: 16rpx; }
.tool-card { border-radius: 20rpx; }
.tool { display:flex; align-items:center; gap:16rpx; }
.tool-texts { display:flex; flex-direction:column; }
.tool-title { font-size: 28rpx; color:#1c1c1e; }
.tool-sub { font-size: 24rpx; color:#8e8e93; margin-top: 4rpx; }
</style>
