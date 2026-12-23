<script setup lang="ts">
import { Action, ActionPriority } from '@/types/module'
import { ElMessage } from 'element-plus/es'
import { computed, ref, onUnmounted } from 'vue'

const props = withDefaults(
  defineProps<{
    actions: Action[]
    modelValue: ActionPriority[]
    rowOffset?: number
    rowCenters?: number[]
    // 跨模块前置功能：置于列表顶部，仅参与跨模块连线
    externalActions?: Action[]
    // 跨模块依赖连线：high_id为外部功能，low_id为本模块功能
    externalModelValue?: ActionPriority[]
  }>(),
  {
    rowOffset: 0,
    rowCenters: undefined,
    externalActions: () => [],
    externalModelValue: () => []
  }
)
const emit = defineEmits(['update:modelValue', 'update:externalModelValue'])
const linkList = computed({
  get() {
    return props.modelValue
  },
  set(val) {
    emit('update:modelValue', val)
  }
})
const mergedActions = computed(() => [
  ...props.externalActions,
  ...props.actions
])
const externalIdSet = computed(
  () => new Set(props.externalActions.map(item => item.action_id))
)

// SVG 容器引用，用于坐标转换
const svgRef = ref<SVGSVGElement>()
// 拖拽状态
const dragging = ref(false)
const startDotId = ref<number | null>(null)
const tempEndPos = ref<{ x: number; y: number } | null>(null)

/**
 * 行中心Y坐标
 */
const dotY = (index: number) =>
  props.rowCenters?.[index] ?? (index + props.rowOffset) * 50 + 15

/**
 * 计算画布高度
 */
const height = computed(() => {
  if (props.rowCenters?.length)
    return props.rowCenters[props.rowCenters.length - 1] + 15
  return (mergedActions.value.length + props.rowOffset) * 50 - 18
})

/**
 * 生成所有节点坐标
 */
const dots = computed(() => {
  const indexMap = new Map(
    mergedActions.value.map((item, i) => [item.action_id, i])
  )
  // 按 action_id 固定排序
  return [...mergedActions.value]
    .sort((a, b) => a.action_id - b.action_id)
    .map(item => ({
      id: item.action_id,
      x: 10,
      y: dotY(indexMap.get(item.action_id)!),
      external: externalIdSet.value.has(item.action_id)
    }))
})

/**
 * 生成贝塞尔连线路径
 */
const buildPath = (fromId: number, toId: number) => {
  const fromDot = dots.value.find(d => d.id === fromId)
  const toDot = dots.value.find(d => d.id === toId)
  if (!fromDot || !toDot) return ''
  const { x: x1, y: y1 } = fromDot
  const { x: x2, y: y2 } = toDot
  const controlX = x1 + (y2 - y1) / 2.5 - 20
  return `M ${x1} ${y1} C ${controlX} ${y1}, ${controlX} ${y2}, ${x2} ${y2}`
}

/**
 * 本模块正式连线路径
 */
const linkPaths = computed(() =>
  linkList.value.map(link => {
    const d = buildPath(link.high_id, link.low_id)
    if (!d)
      throw new Error(
        `权限连线异常：不存在节点ID ${link.high_id} 或 ${link.low_id}`
      )
    return { key: `${link.high_id}-${link.low_id}`, d }
  })
)

/**
 * 跨模块正式连线路径
 */
const externalLinkPaths = computed(() =>
  props.externalModelValue.flatMap(link => {
    const d = buildPath(link.high_id, link.low_id)
    return d ? [{ key: `${link.high_id}-${link.low_id}`, d }] : []
  })
)

/**
 * 拖拽时的临时连线路径
 */
const tempLinkPath = computed(() => {
  if (!dragging.value || !tempEndPos.value || startDotId.value === null)
    return ''
  const startDot = dots.value.find(d => d.id === startDotId.value)
  if (!startDot) return ''

  const { x: x1, y: y1 } = startDot
  const { x: x2, y: y2 } = tempEndPos.value
  const controlX = x1 + Math.abs(y2 - y1) / 2.5 - 20
  return `M ${x1} ${y1} C ${controlX} ${y1}, ${controlX} ${y2}, ${x2} ${y2}`
})

/**
 * 按下节点：开始拖拽
 */
const handleMouseDown = (e: MouseEvent, dotId: number) => {
  e.preventDefault()
  e.stopPropagation()

  startDotId.value = dotId
  dragging.value = true

  // 初始化临时终点为起点位置
  const startDot = dots.value.find(d => d.id === dotId)
  if (startDot) {
    tempEndPos.value = { x: startDot.x, y: startDot.y }
  }

  document.addEventListener('mousemove', handleMouseMove)
  document.addEventListener('mouseup', handleMouseUp)
}

/**
 * 鼠标移动：更新临时连线终点
 */
const handleMouseMove = (e: MouseEvent) => {
  if (!dragging.value || !svgRef.value) return

  // 将浏览器鼠标坐标转换为 SVG 内部坐标
  const rect = svgRef.value.getBoundingClientRect()
  const x = e.clientX - rect.left
  const y = e.clientY - rect.top
  tempEndPos.value = { x, y }
}

/**
 * 鼠标松开：判定是否创建/解除连线
 */
const handleMouseUp = (e: MouseEvent) => {
  if (!dragging.value || !svgRef.value) {
    cleanDragState()
    return
  }

  // 计算鼠标在 SVG 内的坐标
  const rect = svgRef.value.getBoundingClientRect()
  const mouseX = e.clientX - rect.left
  const mouseY = e.clientY - rect.top

  // 查找命中的目标节点（阈值 10px）
  const targetDot = dots.value.find(dot => {
    const dx = dot.x - mouseX
    const dy = dot.y - mouseY
    return Math.sqrt(dx * dx + dy * dy) <= 10
  })

  // 命中有效目标且不是自身时，切换连线状态
  if (targetDot && targetDot.id !== startDotId.value) {
    const startExternal = externalIdSet.value.has(startDotId.value!)
    const targetExternal = externalIdSet.value.has(targetDot.id)

    if (startExternal !== targetExternal) {
      // 跨模块连线：外部功能恒为high，本模块功能为low
      const high_id = startExternal ? startDotId.value! : targetDot.id
      const low_id = startExternal ? targetDot.id : startDotId.value!
      const highAction = props.externalActions.find(
        item => item.action_id === high_id
      )!
      const lowAction = props.actions.find(item => item.action_id === low_id)!

      if (highAction.has_data_permission && !lowAction.has_data_permission) {
        ElMessage.error('非数据权限节点不可依赖于数据权限节点')
        dragging.value = false
        return
      }

      const exists = props.externalModelValue.some(
        link => link.high_id === high_id && link.low_id === low_id
      )
      emit(
        'update:externalModelValue',
        exists
          ? props.externalModelValue.filter(
              link => !(link.high_id === high_id && link.low_id === low_id)
            )
          : [...props.externalModelValue, { high_id, low_id }]
      )
    } else if (!startExternal && !targetExternal) {
      // 本模块连线：过滤并排序涉及到要操作连线的两个节点
      const [action1, action2] = props.actions
        .filter(
          item =>
            item.action_id === targetDot.id ||
            item.action_id === startDotId.value
        )
        .sort((a, b) => a.sort_num - b.sort_num)

      if (action1.has_data_permission && !action2.has_data_permission) {
        ElMessage.error('非数据权限节点不可依赖于数据权限节点')
        dragging.value = false
        return
      }

      // 优先级高低
      const high_id = action1.action_id
      const low_id = action2.action_id

      const existIndex = linkList.value.findIndex(
        link => link.high_id === high_id && link.low_id === low_id
      )

      if (existIndex > -1) {
        // 已存在 → 删除（解除连接）
        linkList.value.splice(existIndex, 1)
      } else {
        // 不存在 → 添加（创建连接）
        linkList.value.push({ high_id, low_id })
      }
    }
    // 两端均为外部节点：不支持连线，忽略
  }

  cleanDragState()
}

/**
 * 清理拖拽状态与全局事件
 */
const cleanDragState = () => {
  dragging.value = false
  startDotId.value = null
  tempEndPos.value = null
  document.removeEventListener('mousemove', handleMouseMove)
  document.removeEventListener('mouseup', handleMouseUp)
}

/**
 * 组件卸载时兜底清理事件
 */
onUnmounted(() => {
  cleanDragState()
})
</script>

<template>
  <svg ref="svgRef" width="100px" :height="height" @mouseleave="handleMouseUp">
    <!-- 连接线层 -->
    <g class="link-group">
      <!-- 本模块正式连线 -->
      <path
        v-for="item in linkPaths"
        :key="item.key"
        :d="item.d"
        stroke="#67c23a"
        stroke-width="1.5"
        fill="none"
        class="link-path"
      />
      <!-- 跨模块正式连线（虚线区分） -->
      <path
        v-for="item in externalLinkPaths"
        :key="`ext-${item.key}`"
        :d="item.d"
        stroke="#409EFF"
        stroke-width="1.5"
        stroke-dasharray="4 2"
        fill="none"
        class="link-path"
      />
      <!-- 拖拽临时连线（虚线样式区分） -->
      <path
        v-if="dragging"
        :d="tempLinkPath"
        stroke="#409EFF"
        stroke-width="1.5"
        stroke-dasharray="4 2"
        fill="none"
      />
    </g>

    <!-- 节点圆点层 -->
    <g class="node-group">
      <circle
        v-for="dot in dots"
        :key="dot.id"
        :style="{ transform: `translate(${dot.x}px, ${dot.y}px)` }"
        cx="0"
        cy="0"
        r="5"
        fill="#409EFF"
        :stroke="dot.external ? '#fff' : 'none'"
        :stroke-width="dot.external ? 2 : 0"
        class="node-circle"
        @mousedown="e => handleMouseDown(e, dot.id)"
      />
    </g>
  </svg>
</template>

<style scoped>
.node-circle {
  transition: transform 0.3s ease;
  cursor: pointer;
}

.link-path {
  transition: all 0.3s ease;
  pointer-events: none;
}
</style>
