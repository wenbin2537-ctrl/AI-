<template>
  <view class="container">
    <uni-notice-bar v-if="!iotId" text="请先在绑定页绑定设备ID" />

    <view v-else>
      <!-- 顶部导航移除 -->
      <uni-section :title="isEdit ? '编辑提醒' : '新增提醒'" type="line" />

      <!-- 模板与内容 -->
      <view class="card">
        <view class="row">
          <text class="label">模板</text>
          <!-- 使用 uni-segmented-control，宽度平均铺满 -->
          <uni-segmented-control class="seg-fill" :current="typeIndex" :values="typeNames" styleType="button" @clickItem="onTypeTab" />
        </view>

        <!-- 用药提醒：类型0，标题固定，用药清单（名称+剂量） -->
        <view v-if="typeIndex===0">
          <view class="row header"><text class="label">用药清单</text>
            <button class="small primary med-add" @click="addMedicine">添加药品</button>
          </view>
          <view v-if="medicines.length===0" class="hint hint-small">请点击“添加药品”</view>
          <view v-for="(m,i) in medicines" :key="i" class="med-row">
            <uni-easyinput v-model="m.name" placeholder="药品名称" />
            <uni-easyinput v-model="m.dose" placeholder="剂量" />
            <uni-icons type="closeempty" size="20" color="#ff3b30" @click="removeMedicine(i)" />
          </view>
        </view>

        <!-- 作息提醒：类型1，标题固定，内容单选（起床/睡觉） -->
        <view v-else-if="typeIndex===1">
          <view class="row"><text class="label">内容</text>
            <uni-data-checkbox v-model="scheduleKey" :localdata="scheduleOptions" />
          </view>
        </view>

        <!-- 纪念日/生日提醒：类型2，标题单选（生日/纪念日），内容自由输入 -->
        <view v-else-if="typeIndex===2">
          <view class="row"><text class="label">标题</text>
            <uni-data-checkbox v-model="annivTitle" :localdata="annivTitleOptions" />
          </view>
          <view class="row"><text class="label">内容</text>
            <uni-easyinput type="textarea" v-model="annivContent" placeholder="填写提醒内容" />
          </view>
        </view>

        <!-- 其他：类型3，标题与内容均手写 -->
        <view v-else>
          <view class="row"><text class="label">标题</text>
            <uni-easyinput v-model="otherTitle" placeholder="标题" />
          </view>
          <view class="row"><text class="label">内容</text>
            <uni-easyinput type="textarea" v-model="otherContent" placeholder="内容" />
          </view>
        </view>
      </view>

      <!-- 时间项：可添加多个，但每类仅能添加一次；被添加项必须设定值 -->
      <uni-section title="时间项" type="line" subTitle="添加后需选择具体数值" />
      <view class="time-head">
        <button class="small primary-outline time-btn" @click="addTimeItem">添加时间项</button>
      </view>

      <view class="time-card" v-if="added.year">
        <view class="time-row">
          <text class="label">年</text>
          <picker :range="years" @change="(e)=> form.year = years[e.detail.value]">
            <view class="pval">{{ form.year ?? '请选择' }}</view>
          </picker>
          <uni-icons type="closeempty" size="20" color="#ff3b30" @click="removeTimeItem('year')" />
        </view>
      </view>
      <view class="time-card" v-if="added.month">
        <view class="time-row">
          <text class="label">月</text>
          <picker :range="months" @change="(e)=> form.month = months[e.detail.value]">
            <view class="pval">{{ form.month >= 0 ? form.month : '请选择' }}</view>
          </picker>
          <uni-icons type="closeempty" size="20" color="#ff3b30" @click="removeTimeItem('month')" />
        </view>
      </view>
      <view class="time-card" v-if="added.day">
        <view class="time-row">
          <text class="label">日</text>
          <picker :range="days" @change="(e)=> form.day = days[e.detail.value]">
            <view class="pval">{{ form.day >= 0 ? form.day : '请选择' }}</view>
          </picker>
          <uni-icons type="closeempty" size="20" color="#ff3b30" @click="removeTimeItem('day')" />
        </view>
      </view>
      <view class="time-card" v-if="added.hour">
        <view class="time-row">
          <text class="label">时</text>
          <picker :range="hours" @change="(e)=> form.hour = hours[e.detail.value]">
            <view class="pval">{{ form.hour >= 0 ? form.hour : '请选择' }}</view>
          </picker>
          <uni-icons type="closeempty" size="20" color="#ff3b30" @click="removeTimeItem('hour')" />
        </view>
      </view>
      <view class="time-card" v-if="added.minute">
        <view class="time-row">
          <text class="label">分</text>
          <picker :range="minutes" @change="(e)=> form.minute = minutes[e.detail.value]">
            <view class="pval">{{ form.minute >= 0 ? form.minute : '请选择' }}</view>
          </picker>
          <uni-icons type="closeempty" size="20" color="#ff3b30" @click="removeTimeItem('minute')" />
        </view>
      </view>

      <!-- 周（多选）：与 年/月/日 互斥，只允许 周+时+分 -->
      <view class="time-card" v-if="added.week">
        <view class="time-row week-row">
          <text class="label">周</text>
          <view class="week-group">
            <view v-for="w in weeks" :key="w" class="week-chip" :class="{selected: weeksSelected.includes(w)}" @click="toggleWeek(w)">{{ weekLabel(w) }}</view>
          </view>
          <uni-icons type="closeempty" size="20" color="#ff3b30" @click="removeTimeItem('week')" />
        </view>
      </view>

      <!-- 底部操作：删除与保存并排，宽度一致 -->
      <view class="btns" v-if="isEdit">
        <button class="btn danger" @click="onDelete">删除</button>
        <button class="btn primary" @click="onSave">保存修改</button>
      </view>
      <view class="btns" v-else>
        <button class="btn primary" @click="onSave">创建提醒</button>
      </view>
    </view>
  </view>
</template>

<script setup>
// 通知编辑页：支持唯一时间项添加，已添加项必须选择具体值；删除按钮在导航栏右侧
import { ref, computed } from 'vue'
import { onLoad } from '@dcloudio/uni-app'
import api from '../../services/api.js'

const iotId = uni.getStorageSync('iot_id')
const id = ref(null)
const isEdit = computed(() => !!id.value)

// 类型
const typeNames = ['用药提醒','作息提醒','纪念日','其他']
const typeIndex = ref(0)
function onTypeTab({ currentIndex }) { typeIndex.value = currentIndex }

// 顶部导航已移除

// 模板数据
const medicines = ref([]) // [{ name, dose }]
function addMedicine() { medicines.value.push({ name: '', dose: '' }) }
function removeMedicine(i) { medicines.value.splice(i, 1) }

const scheduleOptions = [ { text: '起床', value: '起床' }, { text: '睡觉', value: '睡觉' } ]
const scheduleKey = ref('起床')

const annivTitleOptions = [ { text: '生日', value: '生日' }, { text: '纪念日', value: '纪念日' } ]
const annivTitle = ref('生日')
const annivContent = ref('')

const otherTitle = ref('')
const otherContent = ref('')

// 时间字段
const form = ref({
  year: null, // 前端辅助字段，不入参
  month: -1,
  day: -1,
  hour: -1,
  minute: -1
})
// 周多选
const weeksSelected = ref([])

// 已添加的时间项集合，保证唯一
const added = ref({ year: false, month: false, day: false, hour: false, minute: false, week: false })

// 选择范围
const years = (() => { const y = new Date().getFullYear(); return Array.from({length: 11}, (_,i)=> y-5+i) })()
const months = Array.from({ length: 12 }, (_, i) => i + 1)
const days = Array.from({ length: 31 }, (_, i) => i + 1)
const hours = Array.from({ length: 24 }, (_, i) => i)
const minutes = Array.from({ length: 60 }, (_, i) => i)
const weeks = Array.from({ length: 7 }, (_, i) => i + 1) // 1-7

function toggleWeek(w) {
  const i = weeksSelected.value.indexOf(w)
  if (i >= 0) weeksSelected.value.splice(i, 1)
  else weeksSelected.value.push(w)
}

function weekLabel(w) {
  const map = ['一','二','三','四','五','六','日']
  return map[w-1] || String(w)
}

function addTimeItem() {
  let choices = [
    { key: 'year', name: '年' },
    { key: 'month', name: '月' },
    { key: 'day', name: '日' },
    { key: 'hour', name: '时' },
    { key: 'minute', name: '分' },
    { key: 'week', name: '周' }
  ].filter(c => !added.value[c.key])
  // 周与 年/月/日 互斥：若已添加周，则只允许添加时/分；若已添加任一 年/月/日，则不允许添加周
  if (added.value.week) {
    choices = choices.filter(c => c.key === 'hour' || c.key === 'minute')
  }
  if (added.value.year || added.value.month || added.value.day) {
    choices = choices.filter(c => c.key !== 'week')
  }
  if (choices.length === 0) return uni.showToast({ title: '时间项已全部添加', icon: 'none' })
  uni.showActionSheet({
    itemList: choices.map(c => c.name),
    success: (res) => {
      const sel = choices[res.tapIndex]
      if (sel) {
        added.value[sel.key] = true
        // 依赖约束：年→月/日；月→日；时→分；日→时/分；周→时/分且与年/月/日互斥
        if (sel.key === 'year') { added.value.month = true; added.value.day = true }
        if (sel.key === 'month') { added.value.day = true }
        if (sel.key === 'hour') { added.value.minute = true }
        if (sel.key === 'day') { added.value.hour = true; added.value.minute = true }
        if (sel.key === 'week') {
          // 清除互斥项
          removeTimeItem('year'); removeTimeItem('month'); removeTimeItem('day')
          // 周需要时分
          added.value.hour = true; added.value.minute = true
          // 初始化至少选择一个周
          if (weeksSelected.value.length === 0) weeksSelected.value = [1]
        }
        // 不设置默认值，要求用户显式选择，保存时校验
      }
    }
  })
}

function removeTimeItem(key) {
  // 绑定关系删除：
  // 周↔时↔分 为一组；日↔时↔分 为一组；年↔月↔日 为一组；月↔日 为一组
  const removeSingle = (k) => {
    added.value[k] = false
    if (k === 'year') form.value.year = null
    if (k === 'month') form.value.month = -1
    if (k === 'day') form.value.day = -1
    if (k === 'hour') form.value.hour = -1
    if (k === 'minute') form.value.minute = -1
    if (k === 'week') weeksSelected.value = []
  }

  // 周组：删除任一（week/hour/minute）都清掉三者
  if (added.value.week && (key === 'week' || key === 'hour' || key === 'minute')) {
    ['week','hour','minute'].forEach(removeSingle)
    return
  }
  // 日组：删除任一（day/hour/minute）都清掉三者
  if (added.value.day && (key === 'day' || key === 'hour' || key === 'minute')) {
    ['day','hour','minute'].forEach(removeSingle)
    return
  }
  // 年组：删除任一（year/month/day）都清掉三者
  if (added.value.year && (key === 'year' || key === 'month' || key === 'day')) {
    ['year','month','day'].forEach(removeSingle)
    return
  }
  // 月组：删除任一（month/day）都清掉两者
  if (added.value.month && (key === 'month' || key === 'day')) {
    ['month','day'].forEach(removeSingle)
    return
  }
  // 仅有时分（无周/日）时，删除任一也应同时移除两者
  if (!added.value.week && !added.value.day && (key === 'hour' || key === 'minute') && (added.value.hour || added.value.minute)) {
    ['hour','minute'].forEach(removeSingle)
    return
  }
  // 默认：仅删除自身
  removeSingle(key)
}

function validate() {
  // 模板校验
  if (typeIndex.value === 0 && medicines.value.length === 0) return '请添加药品'
  if (typeIndex.value === 1 && !scheduleKey.value) return '请选择内容'
  if (typeIndex.value === 2 && !annivTitle.value) return '请选择标题'
  if (typeIndex.value === 3 && !otherTitle.value) return '请填写标题'
  // 至少存在一个时间项
  const hasAnyTime = added.value.year || added.value.month || added.value.day || added.value.hour || added.value.minute || added.value.week
  if (!hasAnyTime) return '请至少添加一个时间项'
  // 依赖校验
  if (added.value.year) {
    if (!added.value.month || !added.value.day) return '已添加“年”，必须同时添加“月”和“日”'
    if (!(form.value.year)) return '请设置年份'
  }
  if (added.value.month && !added.value.day) return '已添加“月”，必须同时添加“日”'
  if (added.value.hour && !added.value.minute) return '已添加“时”，必须同时添加“分”'
  if (added.value.day && (!added.value.hour || !added.value.minute)) return '已添加“日”，必须同时添加“时”和“分”'
  // 周与 年/月/日 互斥
  if (added.value.week && (added.value.year || added.value.month || added.value.day)) return '“周”与“年/月/日”互斥，请移除其他时间项'
  // 周需要时分
  if (added.value.week && (!added.value.hour || !added.value.minute)) return '已添加“周”，必须同时添加“时”和“分”'
  if (added.value.week && weeksSelected.value.length === 0) return '请选择至少一个周几'
  // 被添加的时间项必须有值，不允许 -1 或空
  if (added.value.month && !(form.value.month >= 1 && form.value.month <= 12)) return '请设置月份'
  if (added.value.day && !(form.value.day >= 1 && form.value.day <= 31)) return '请设置日期'
  if (added.value.hour && !(form.value.hour >= 0 && form.value.hour <= 23)) return '请设置小时'
  if (added.value.minute && !(form.value.minute >= 0 && form.value.minute <= 59)) return '请设置分钟'
  return ''
}

async function onSave() {
  if (!iotId) return uni.showToast({ title: '请先绑定设备ID', icon: 'none' })
  const err = validate()
  if (err) return uni.showToast({ title: err, icon: 'none' })
  const payload = {
    iot_id: iotId,
    type: typeIndex.value,
    title: computeTitle(),
    content: computeContent(),
    month: added.value.month ? form.value.month : -1,
    day: added.value.day ? form.value.day : -1,
    hour: added.value.hour ? form.value.hour : -1,
    minute: added.value.minute ? form.value.minute : -1,
    week: added.value.week ? weeksSelected.value.slice() : []
  }
  try {
    if (isEdit.value) {
      const { data } = await api.updateRemid({ id: id.value, ...payload })
      const updated = (data && data.result && data.result.updated) || data.updated || 0
      if (updated >= 1) {
        uni.showToast({ title: '已保存', icon: 'success' })
        uni.navigateBack()
      } else {
        uni.showToast({ title: '保存失败', icon: 'none' })
      }
    } else {
      const { data } = await api.addRemid(payload)
      const newId = (data && data.result && data.result.id) || data.id
      if (newId) {
        uni.showToast({ title: '创建成功', icon: 'success' })
        uni.navigateBack()
      } else {
        uni.showToast({ title: '创建失败', icon: 'none' })
      }
    }
  } catch (e) {
    console.error('save remid error', e)
    uni.showToast({ title: '接口错误', icon: 'none' })
  }
}

async function onDelete() {
  if (!isEdit.value) return
  const ok = await new Promise(r => {
    uni.showModal({ title: '确认删除', content: form.value.title || '此提醒', success: (res)=> r(res.confirm) })
  })
  if (!ok) return
  const { data } = await api.delRemid(id.value)
  const deleted = (data && data.result && data.result.deleted) || data.deleted || 0
  if (deleted >= 1) {
    uni.showToast({ title: '已删除', icon: 'success' })
    uni.navigateBack()
  } else {
    uni.showToast({ title: '删除失败', icon: 'none' })
  }
}

onLoad(async (query) => {
  id.value = query && query.id ? Number(query.id) : null
  if (isEdit.value) {
    // 通过列表接口拉取并定位当前项
    const { data } = await api.findRemid({ iot_id: iotId, page_size: -1 })
    const arr = (data && data.result && data.result.items) || data.items || []
    const it = arr.find(x => x.id === id.value)
    if (it) {
      typeIndex.value = it.type || 0
      // 初始化模板字段
      if (typeIndex.value === 0) {
        const lines = (it.content || '').split(/\r?\n/).map(s => s.trim()).filter(Boolean)
        medicines.value = lines.map(s => {
          // 兼容新格式：药品: 名称 数量X
          const m = s.match(/药品:\s*(\S+)\s+数量(.*)$/)
          if (m) return { name: (m[1]||'').trim(), dose: (m[2]||'').trim() }
          // 旧格式：名称 剂量
          const parts = s.split(/\s+/)
          return { name: parts[0] || '', dose: parts.slice(1).join(' ') || '' }
        })
      } else if (typeIndex.value === 1) {
        scheduleKey.value = (it.content === '睡觉') ? '睡觉' : '起床'
      } else if (typeIndex.value === 2) {
        annivTitle.value = (it.title === '纪念日') ? '纪念日' : '生日'
        annivContent.value = it.content || ''
      } else {
        otherTitle.value = it.title || ''
        otherContent.value = it.content || ''
      }
      // 初始化时间项：仅将非 -1 的字段视为已添加
      if (it.month !== undefined && it.month !== -1) { added.value.month = true; form.value.month = it.month }
      if (it.day !== undefined && it.day !== -1) { added.value.day = true; form.value.day = it.day }
      if (it.hour !== undefined && it.hour !== -1) { added.value.hour = true; form.value.hour = it.hour }
      if (it.minute !== undefined && it.minute !== -1) { added.value.minute = true; form.value.minute = it.minute }
      // 兼容 week 为字符串或数组
      if (it.week !== undefined && it.week !== null && it.week !== -1) {
        let arr = []
        if (Array.isArray(it.week)) arr = it.week.map(n => Number(n)).filter(n => n>=1 && n<=7)
        else if (typeof it.week === 'string') arr = it.week.split(',').map(s => Number(s.trim())).filter(n => n>=1 && n<=7)
        if (arr.length > 0) { added.value.week = true; weeksSelected.value = arr }
      }
      // 若存在周，则移除互斥的年/月/日
      if (added.value.week) { removeTimeItem('year'); removeTimeItem('month'); removeTimeItem('day') }
    }
  }
})

// 计算标题与内容
function computeTitle() {
  if (typeIndex.value === 0) return '用药提醒'
  if (typeIndex.value === 1) return '作息提醒'
  if (typeIndex.value === 2) return annivTitle.value
  return otherTitle.value
}
function computeContent() {
  if (typeIndex.value === 0) return medicines.value
    .map(m => `药品: ${(m.name || '').trim()} ${ (m.dose || '').trim() ? `数量${(m.dose || '').trim()}` : '' }`.trim())
    .filter(s => s.replace(/药品:\s*/,'').trim())
    .join('\n')
  if (typeIndex.value === 1) return scheduleKey.value
  if (typeIndex.value === 2) return annivContent.value
  return otherContent.value
}
</script>

<style>
.container { padding: 16rpx; }
.card { background: #fff; border-radius: 16rpx; padding: 16rpx; box-shadow: 0 6rpx 18rpx rgba(0,0,0,0.06); }
.row { display:flex; align-items:center; gap: 12rpx; margin: 12rpx 0; flex-wrap: nowrap; }
.row.header { justify-content: space-between; }
.label { color:#444; width: 180rpx; }
.hint { color:#8f8f94; padding: 16rpx; }
.hint-small { font-size: 24rpx; }
.med-add { margin-left: auto; }
.med-row { display:grid; grid-template-columns: 1fr 1fr auto; gap: 12rpx; align-items:center; margin: 12rpx 0; }
.time-head { display:flex; justify-content:flex-end; margin: 12rpx 0; }
.time-card { background:#fff; border-radius: 16rpx; padding: 16rpx; margin-bottom: 12rpx; box-shadow: 0 6rpx 18rpx rgba(0,0,0,0.06); }
.time-row { display:flex; gap: 12rpx; align-items:center; margin: 12rpx 0; }
.pval { min-width: 120rpx; background:#f7f7fa; padding: 6rpx 10rpx; border-radius: 12rpx; text-align:center; }
.small { background:#f2f2f7; color:#333; padding: 0 16rpx; height: 56rpx; line-height: 56rpx; border-radius: 999rpx; font-size: 26rpx; }
.small.primary { background:#007aff; color:#fff; }
.small.primary-outline { background:#fff; color:#007aff; border: 2rpx solid #007aff; }
.time-btn { min-width: 280rpx; border-radius: 8rpx; }
.btns { display:flex; gap: 12rpx; margin: 16rpx 0; }
.btn { flex: 1; }
.primary { background:#007aff; color:#fff; height: 68rpx; line-height: 68rpx; border-radius: 12rpx; font-size: 28rpx; }
.danger { background:#ff3b30; color:#fff; height: 68rpx; line-height: 68rpx; border-radius: 12rpx; font-size: 28rpx; }
/* 满宽均分的模板tab（使用组件自身），容器充满剩余空间 */
.seg-fill { flex: 1; margin-bottom: 16rpx; }
/* 周多选chips */
.week-group { display: grid; grid-template-columns: repeat(7, 1fr); gap: 8rpx; flex: 1; }
.week-chip { text-align:center; padding: 12rpx 0; border-radius: 12rpx; background:#f2f2f7; color:#333; }
.week-chip.selected { background:#007aff; color:#fff; }
.btns { margin-top: 48rpx; }
.trash-btn { position: fixed; top: 12rpx; left: 12rpx; background: rgba(255,255,255,0.85); backdrop-filter: saturate(180%) blur(10px); border: 1rpx solid rgba(0,0,0,0.08); border-radius: 999rpx; padding: 8rpx; z-index: 100; }
/* 满宽均分的模板tab */
.tabbar { flex: 1; display: grid; grid-template-columns: repeat(4, 1fr); gap: 8rpx; }
.tab { text-align:center; padding: 14rpx 0; border-radius: 999rpx; background:#f2f2f7; color:#333; font-size: 26rpx; white-space: nowrap; }
.tab.active { background:#007aff; color:#fff; }
</style>