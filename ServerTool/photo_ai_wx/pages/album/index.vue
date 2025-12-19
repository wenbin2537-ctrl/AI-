<template>
	<view class="container">
		<uni-notice-bar v-if="!iotId" text="请先在绑定页绑定设备ID" />

		<scroll-view v-else scroll-y class="scroll" lower-threshold="80" @scrolltolower="loadMore">
			<view v-if="loading" class="hint">加载中...</view>
			<view v-else-if="images.length===0" class="hint">暂无图片</view>
			<view v-else class="waterfall">
				<view v-for="(img, idx) in visibleImages" :key="img.alias || img.fileName" class="cell"
					@click="onTapImage(img, idx)" @longpress="onLongPress(img)">
					<image :src="buildImgUrl(img.url)" mode="widthFix" :lazy-load="true" class="photo" />
					<view v-if="editMode" class="check" :class="{ active: isSelected(img) }">
						<uni-icons :type="isSelected(img) ? 'checkmarkempty' : 'circle'" size="20" color="#fff" />
					</view>
				</view>
			</view>
		</scroll-view>

        <view v-if="editMode && iotId" class="selectionbar">
            <button class="exit-btn" @click="exitSelection">退出选择</button>
            <text class="seltext">已选择{{ selectedCount }}张图片</text>
            <view class="trash-btn" :class="{ disabled: selectedCount===0 }" @click="selectedCount>0 && deleteSelected()">
                <uni-icons type="trash" size="22" color="#ff3b30" />
            </view>
        </view>

        <view v-if="iotId && !editMode && !uploading" class="fab" @click="uploadMany">
            <uni-icons type="plusempty" size="28" color="#ffffff" />
        </view>

        <!-- 上传进度遮罩 -->
        <view v-if="uploading" class="upload-overlay">
          <view class="upload-box">
            <text class="upload-title">正在上传</text>
            <view class="progress">
              <view class="bar" :style="{ width: `${uploadPercent}%` }"></view>
            </view>
            <text class="upload-sub">{{ uploadDone }} / {{ uploadTotal }}，失败 {{ uploadFail }}</text>
          </view>
        </view>
	</view>
</template>

<script setup>
	// 相册管理：瀑布流、懒加载、上传多张、长按进入选择并批量删除
	import {
		ref,
		computed,
		onMounted
	} from 'vue'
	import api from '../../services/api.js'

	const iotId = uni.getStorageSync('iot_id')
	const images = ref([])
	const loading = ref(false)
	const editMode = ref(false)
	const selected = ref(new Set())
  const selectedCount = computed(() => selected.value.size)
  const visibleCount = ref(20)
  const visibleImages = computed(() => images.value.slice(0, visibleCount.value))

  // 上传进度状态
  const uploading = ref(false)
  const uploadTotal = ref(0)
  const uploadDone = ref(0)
  const uploadFail = ref(0)
  const uploadPercent = computed(() => uploadTotal.value ? Math.round(uploadDone.value / uploadTotal.value * 100) : 0)

	function buildImgUrl(url) {
		return api.getDownloadUrl(url)
	}

	function loadImages() {
		if (!iotId) return
		loading.value = true
		const cacheKey = `album_raws_${iotId}`
		const cached = uni.getStorageSync(cacheKey)
		if (cached) images.value = cached
		api.getRawImages(iotId).then(({
			data
		}) => {
			if (data && data.state === 200) {
				images.value = data.result || []
				uni.setStorageSync(cacheKey, images.value)
				visibleCount.value = Math.min(20, images.value.length)
			} else {
				uni.showToast({
					title: data?.msg || '加载失败',
					icon: 'none'
				})
			}
		}).catch((e) => {
			uni.showToast({
				title: '网络错误',
				icon: 'none'
			})
			console.error(e)
		}).finally(() => loading.value = false)
	}

	function onTapImage(img, index) {
		if (editMode.value) {
			toggleSelect(img)
		} else {
			const urls = images.value.map(i => buildImgUrl(i.url))
			uni.previewImage({
				urls,
				current: index
			})
		}
	}

	function onLongPress(img) {
		editMode.value = true
		toggleSelect(img)
	}

	function toggleSelect(img) {
		const key = img.fileName
		const set = selected.value
		if (set.has(key)) set.delete(key)
		else set.add(key)
	}

  function isSelected(img) {
    return selected.value.has(img.fileName)
  }

  function exitSelection() {
    selected.value.clear()
    editMode.value = false
  }

	async function deleteSelected() {
		if (selected.value.size === 0) return
		const ok = await new Promise(r => {
			uni.showModal({
				title: '删除确认',
				content: `删除所选 ${selected.value.size} 张图片？`,
				success: (res) => r(res.confirm)
			})
		})
		if (!ok) return
    const toDelete = images.value.filter(it => selected.value.has(it.fileName))
    for (let i = 0; i < toDelete.length; i++) {
      const img = toDelete[i]
      const fileName = img.fileName.replace(/\.[a-zA-Z0-9]+$/, '')
      const notify = i === toDelete.length - 1
      try {
        const { data } = await api.deleteImage(iotId, fileName, notify)
        if (!(data && data.state === 200)) {
          uni.showToast({
            title: data?.msg || '部分删除失败',
            icon: 'none'
          })
        }
      } catch (e) {
        console.error('delete error', e)
      }
    }
		images.value = images.value.filter(it => !selected.value.has(it.fileName))
		selected.value.clear()
		editMode.value = false
		uni.showToast({
			title: '已删除',
			icon: 'success'
		})
	}

	function loadMore() {
		if (visibleCount.value < images.value.length) {
			visibleCount.value = Math.min(visibleCount.value + 20, images.value.length)
		}
	}

  async function uploadMany() {
    if (!iotId) {
      uni.showToast({
        title: '请先绑定设备',
        icon: 'none'
      })
      return
    }
    try {
      const choose = await uni.chooseImage({
        count: 9
      })
      const files = choose?.tempFilePaths?.length ? choose.tempFilePaths : (choose?.tempFiles?.map(f => f
        .path) || [])
      if (!files || files.length === 0) return
      uploading.value = true
      uploadTotal.value = files.length
      uploadDone.value = 0
      uploadFail.value = 0
      let okCount = 0, failCount = 0
      for (let i = 0; i < files.length; i++) {
        const file = files[i]
        try {
          let path = file
          // #ifndef H5
          if (uni.compressImage) {
            const compressed = await uni.compressImage({
              src: file,
              quality: 80
            }).catch(() => null)
            if (compressed && compressed.tempFilePath) {
              path = compressed.tempFilePath
            }
          }
          // #endif
          
          const notify = i === files.length - 1
          const { data } = await api.uploadImage(path, iotId, notify)
          if (data && data.state === 200) okCount++
          else failCount++
        } catch (err) {
          console.error('upload error', err)
          failCount++
        }
        uploadDone.value++
        uploadFail.value = failCount
      }
      uni.showToast({
        title: `上传成功 ${okCount} / ${files.length}`,
        icon: okCount ? 'success' : 'none'
      })
      if (okCount) loadImages()
    } catch (err) {
      console.error('choose images error', err)
      uni.showToast({
        title: '选择图片失败',
        icon: 'none'
      })
    } finally {
      uploading.value = false
    }
  }

	onMounted(() => {
		loadImages()
	})
</script>

<style>
	.container {
		padding: 0;
		background: #f7f8fa;
		min-height: 100vh;
	}

	.scroll {
		height: 100vh;
		padding-bottom: 120rpx;
	}

	.hint {
		color: #8f8f94;
		padding: 24rpx;
		text-align: center;
	}

	.waterfall {
		column-count: 2;
		column-gap: 12rpx;
		padding: 12rpx;
	}

	.cell {
		break-inside: avoid;
		margin-bottom: 12rpx;
		position: relative;
	}

	.photo {
		width: 100%;
		border-radius: 16rpx;
		box-shadow: 0 6rpx 18rpx rgba(0, 0, 0, 0.08);
		background: #fff;
	}

	.check {
		position: absolute;
		top: 12rpx;
		right: 12rpx;
		width: 36rpx;
		height: 36rpx;
		border-radius: 36rpx;
		background: rgba(0, 0, 0, 0.25);
		display: flex;
		align-items: center;
		justify-content: center;
	}

	.check.active {
		background: rgba(0, 122, 255, 0.9);
	}

  .selectionbar {
    position: fixed;
    bottom: 0rpx;
    left: 0rpx;
    right: 0rpx;
    height: 135rpx;
    background: #ffffff;
    border-radius: 20rpx;
    box-shadow: 0 -6rpx 18rpx rgba(0, 0, 0, 0.06);
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 0 24rpx;
  }

  .exit-btn {
    position: absolute;
    height: 64rpx;
    line-height: 64rpx;
    padding: 0 28rpx;
    border-radius: 999rpx;
    border: 2rpx solid #007aff;
    background: #ffffff;
    color: #007aff;
    font-size: 26rpx;
  }

	.seltext {
		flex: 1;
		text-align: center;
		color: #222;
		font-size: 28rpx;
	}

	.trash-btn {
		position: absolute;
		right: 33rpx;
		width: 80rpx;
		height: 80rpx;
		border-radius: 64rpx;
		border: 1px solid rgba(255, 255, 255, 0.65);
		background: rgba(255, 255, 255, 0.35);
		backdrop-filter: blur(10px);
		-webkit-backdrop-filter: blur(10px);
		display: flex;
		align-items: center;
		justify-content: center;
		box-shadow: 0 6rpx 16rpx rgba(0, 0, 0, 0.08);
	}

	.trash-btn.disabled {
		opacity: 0.5;
		pointer-events: none;
	}

  .fab {
    position: fixed;
    right: 40rpx;
    bottom: 50rpx;
    width: 96rpx;
    height: 96rpx;
    border-radius: 96rpx;
    background: #007aff;
    display: flex;
    align-items: center;
    justify-content: center;
    box-shadow: 0 8rpx 24rpx rgba(0, 122, 255, 0.35);
  }

  /* 上传进度遮罩样式 */
  .upload-overlay {
    position: fixed;
    top: 0; left: 0; right: 0; bottom: 0;
    background: rgba(0,0,0,0.35);
    display: flex;
    align-items: center;
    justify-content: center;
    z-index: 999;
  }
  .upload-box {
    width: 70%;
    max-width: 600rpx;
    background: #fff;
    border-radius: 16rpx;
    box-shadow: 0 6rpx 18rpx rgba(0,0,0,0.12);
    padding: 24rpx;
    text-align: center;
  }
  .upload-title { color:#222; font-size: 30rpx; }
  .upload-sub { color:#666; font-size: 26rpx; display:block; margin-top: 12rpx; }
  .progress { height: 18rpx; background:#f2f2f7; border-radius: 12rpx; overflow:hidden; margin: 16rpx 0; }
  .progress .bar { height: 100%; background:#007aff; width: 0%; transition: width 0.2s ease; }
</style>
