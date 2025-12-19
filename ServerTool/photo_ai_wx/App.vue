<script>
  import mqtt from './services/mqtt.js'
	export default {
		onLaunch: function() {
			console.log('App Launch')
			// 启动时检查是否已绑定设备ID
			const iotId = uni.getStorageSync('iot_id')
			if (!iotId) {
				// 未绑定则跳转到绑定页面
				uni.reLaunch({ url: '/pages/bind/index' })
			} else {
				// 已绑定，首次进入自动建立全局MQTT连接并订阅环境主题
				const topic = `photo/${iotId}/env`
				mqtt.ensureConnected().then(() => {
					try { mqtt.subscribe(topic, { qos: 1 }) } catch (_) {}
				})
			}
		},
		onShow: function() {
			console.log('App Show')
			const iotId = uni.getStorageSync('iot_id')
			if (iotId) {
				mqtt.ensureConnected()
			}
		},
		onHide: function() {
			console.log('App Hide')
		}
		}
</script>

<style>
	/*每个页面公共css */
</style>
