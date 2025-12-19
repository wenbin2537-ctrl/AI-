<template>
	<view class="container">
		<uni-section title="绑定设备ID" type="line" subTitle="当前设备信息"></uni-section>
		<uni-forms :modelValue="form">
			<uni-forms-item name="iot_id" label="设备ID" required>
				<uni-easyinput v-model="form.iot_id" :disabled="hasBound" clearable="false"
					:placeholder="hasBound ? '' : '请输入设备ID'" />
			</uni-forms-item>
		</uni-forms>
		<view class="btns">
			<button class="primary" size="mini" @click="onBind" v-if="!hasBound">绑定</button>
			<button class="danger" size="mini" @click="onUnbind" v-if="hasBound">解绑</button>
		</view>
		<uni-notice-bar v-if="!hasBound" text="当前未绑定设备ID，请输入设备号后点击绑定" />
	</view>
</template>

<script setup>
	// 绑定设备ID页面（只读显示 + 解绑）
	import {
		ref,
		computed,
		onMounted
	} from 'vue'
	import mqtt from '../../services/mqtt.js'

	const form = ref({
		iot_id: ''
	})
	const boundId = ref('')
	const hasBound = computed(() => !!boundId.value)

	onMounted(() => {
		const cached = uni.getStorageSync('iot_id') || ''
		boundId.value = cached
		form.value.iot_id = cached
	})

	function onBind() {
		const id = (form.value.iot_id || '').trim()
		if (!id) {
			return uni.showToast({
				title: '请输入设备ID',
				icon: 'none'
			})
		}
		if (id.length > 64) {
			return uni.showToast({
				title: '长度需≤64',
				icon: 'none'
			})
		}
		uni.setStorageSync('iot_id', id)
		boundId.value = id
		// 绑定成功后立即建立全局MQTT连接
		try {
			mqtt.ensureConnected()
		} catch (_) {}
		uni.showToast({
			title: '绑定成功',
			icon: 'success'
		})
		setTimeout(() => {
			uni.reLaunch({
				url: '/pages/index/index'
			})
		}, 200)
	}

	function onUnbind() {
		// 关闭MQTT连接，清空存储与页面栈，回到绑定页
		try {
			mqtt.disconnect()
		} catch (_) {}
		try {
			uni.clearStorageSync()
		} catch (_) {}
		boundId.value = ''
		form.value.iot_id = ''
		uni.showToast({
			title: '已解绑',
			icon: 'success'
		})
		setTimeout(() => {
			uni.reLaunch({
				url: '/pages/bind/index'
			})
		}, 200)
	}
</script>

<style>
	.container {
		padding: 24rpx;
	}

	.btns {
		display: flex;
		gap: 16rpx;
		margin-top: 24rpx;
		margin-bottom: 24rpx;
	}

	.primary {
		background: #007aff;
		color: #fff;
	}

	.danger {
		background: #ff3b30;
		color: #fff;
	}
</style>