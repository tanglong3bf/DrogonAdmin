<script lang="ts" setup>
import dgCard from '@/components/dg-card.vue'
import { Search, Refresh } from '@element-plus/icons-vue'
import { ElMessage } from 'element-plus'
import { onMounted, onBeforeUnmount, ref, computed, watch, nextTick } from 'vue'
import {
  getRoleList,
  getPermissionList,
  updatePermissionList
} from '@/api/role'
import { getModuleTree } from '@/api/module'
import { PermissionScope } from '@/types/enums'
import type { Module, ActionPriority, Action } from '@/types/module'
import type { PermissionConfig, Role } from '@/types/role'
import { useAuthStore } from '@/stores/auth'

const authStore = useAuthStore()

/**
 * 是否拥有任一权限操作权限
 */
const hasOperationPermission = computed(() =>
  ['permission:update'].some(authStore.hasPermission)
)

/**
 * 左侧：角色列表
 */
const roleLoading = ref(false)
const roleList = ref<Role[]>([])
const selectedRole = ref<Role>()

/**
 * 角色名过滤关键字
 */
const roleFilterText = ref('')

/**
 * 过滤后的角色列表
 */
const filteredRoleList = computed(() => {
  const text = roleFilterText.value.trim().toLowerCase()
  if (!text) {
    return roleList.value
  }
  return roleList.value.filter(role => role.name?.toLowerCase().includes(text))
})

/**
 * 加载角色列表
 */
const loadRoles = async () => {
  roleLoading.value = true
  try {
    const currentRoleId = selectedRole.value?.role_id
    const data = await getRoleList({ name: '' })
    roleList.value = data.list
    selectedRole.value =
      data.list.find(role => role.role_id === currentRoleId) ?? data.list[0]
  } finally {
    roleLoading.value = false
  }
}

/**
 * 中间：模块树
 */
const moduleLoading = ref(false)
const moduleTree = ref<Module[]>([])
const moduleFilterText = ref('')

/** 模块树过滤：按名称包含 */
const filterModule = (value: string, data: { name?: string }) =>
  !value || (data.name ?? '').includes(value)
const moduleTreeRef = ref<{ filterNode: (value: string) => void }>()
const selectedModuleId = ref<number>()
const selectedModule = ref<Module>()

/**
 * 加载模块树：加载完默认选中第一个有 actions 的模块
 */
const loadModules = async () => {
  moduleLoading.value = true
  try {
    const tree = await getModuleTree()
    moduleTree.value = tree
    // 深度优先找第一个有 actions 的模块
    const findFirstSelectable = (list: Module[]): Module | undefined => {
      for (const node of list) {
        if ((node.actions ?? []).length > 0) {
          return node
        }
        if (node.children) {
          const hit = findFirstSelectable(node.children)
          if (hit) return hit
        }
      }
      return undefined
    }
    const first = findFirstSelectable(tree)
    if (first) {
      selectedModuleId.value = first.module_id
      selectedModule.value = first
    }
  } finally {
    moduleLoading.value = false
  }
}

/**
 * 右侧：选中角色在选中模块下的权限配置
 * 以接口返回为主；接口为空时默认禁用 + 不限制
 */
const permissionList = ref<PermissionConfig[]>([])

const buildRows = (
  module: Module | undefined,
  list: PermissionConfig[]
): PermissionConfig[] => {
  if (list.length > 0) {
    return list
  }
  return (module?.actions ?? []).map(action => ({
    action_id: action.action_id,
    name: action.name,
    code: action.code,
    has_data_permission: action.has_data_permission,
    enabled: false,
    scope: PermissionScope.All
  }))
}

/**
 * 跨模块前置功能行：来自其他模块、只读展示，不参与保存
 */
interface DependencyRow extends PermissionConfig {
  source_module: string
}

/**
 * 当前模块的跨模块前置功能行（置顶展示）
 */
const dependencyRows = ref<DependencyRow[]>([])

/**
 * 表格实际渲染的行：前置行在前，本模块行在后
 */
const displayRows = computed<PermissionConfig[]>(() => [
  ...dependencyRows.value,
  ...permissionList.value
])

/**
 * 在模块树中定位某 action 所属模块
 */
const findActionOwner = (
  list: Module[],
  actionId: number
): { module: Module; action: Action } | undefined => {
  for (const node of list) {
    const action = (node.actions ?? []).find(a => a.action_id === actionId)
    if (action) return { module: node, action }
    if (node.children) {
      const hit = findActionOwner(node.children, actionId)
      if (hit) return hit
    }
  }
  return undefined
}

/**
 * 加载当前模块的跨模块前置功能行
 * 按所属模块调权限接口取该角色的授权状态，接口无记录时视为未授权
 */
const loadDependencyRows = async (
  roleId: number,
  module: Module,
  isCancelled: () => boolean
) => {
  const depIds = module.dependency_action_ids ?? []
  if (depIds.length === 0) {
    dependencyRows.value = []
    return
  }
  // 按前置功能所属模块分组
  const owners = new Map<number, { module: Module; actionIds: number[] }>()
  for (const id of depIds) {
    const owner = findActionOwner(moduleTree.value, id)
    if (!owner) continue
    const entry = owners.get(owner.module.module_id) ?? {
      module: owner.module,
      actionIds: [] as number[]
    }
    entry.actionIds.push(id)
    owners.set(owner.module.module_id, entry)
  }
  const rows: DependencyRow[] = []
  for (const entry of owners.values()) {
    let granted: PermissionConfig[]
    try {
      granted = await getPermissionList(roleId, entry.module.module_id)
    } catch {
      granted = []
    }
    if (isCancelled()) return
    for (const id of entry.actionIds) {
      const action = entry.module.actions?.find(a => a.action_id === id)
      if (!action) continue
      const cfg = granted.find(g => g.action_id === id)
      rows.push({
        action_id: id,
        name: action.name,
        code: action.code,
        has_data_permission: action.has_data_permission,
        enabled: cfg?.enabled ?? false,
        scope: cfg?.scope ?? PermissionScope.All,
        source_module: entry.module.name
      })
    }
  }
  dependencyRows.value = rows
}

/**
 * 按 action_id 查找功能行
 */
const findRow = (actionId: number) =>
  permissionList.value.find(row => row.action_id === actionId)

/**
 * 数据权限范围选项
 */
interface ScopeOption {
  value: PermissionScope
  label: string
}
const scopeOptions: ScopeOption[] = [
  { value: PermissionScope.All, label: '不限制' },
  {
    value: PermissionScope.CurrentDeptAndChildDepts,
    label: '本部门及所有子部门'
  },
  { value: PermissionScope.CurrentDept, label: '本部门' },
  { value: PermissionScope.CurrentUser, label: '本人' }
]

const permissionLoading = ref(false)
const permissionSaving = ref(false)

/**
 * 保存当前角色在当前模块下的权限配置
 */
const handleSavePermission = async () => {
  if (!selectedRole.value || !selectedModule.value) {
    return
  }
  permissionSaving.value = true
  try {
    await updatePermissionList(
      selectedRole.value.role_id,
      selectedModule.value.module_id,
      selectedRole.value.version,
      permissionList.value
    )
    ElMessage.success('更新成功')
    await loadRoles()
  } finally {
    permissionSaving.value = false
  }
}

/**
 * 切换角色或模块时加载权限配置
 * 未配置过（返回空列表）时使用默认值：禁用 + 不限制
 * 快速切换时通过 onCleanup 标记作废，避免旧响应覆盖新数据
 */
watch(
  [selectedRole, selectedModule],
  async (_newVal, _oldVal, onCleanup) => {
    let cancelled = false
    onCleanup(() => {
      cancelled = true
    })

    if (!selectedRole.value || !selectedModule.value) {
      permissionList.value = []
      dependencyRows.value = []
      return
    }

    permissionLoading.value = true
    // 先清空，避免切换时短暂展示上一个角色/模块的数据
    permissionList.value = []
    dependencyRows.value = []
    try {
      const list = await getPermissionList(
        selectedRole.value.role_id,
        selectedModule.value.module_id
      )
      if (cancelled) {
        return
      }
      permissionList.value = buildRows(selectedModule.value, list)
      await loadDependencyRows(
        selectedRole.value.role_id,
        selectedModule.value,
        () => cancelled
      )
    } finally {
      if (!cancelled) {
        permissionLoading.value = false
      }
    }
  },
  { immediate: true }
)

/**
 * 切换"是否允许"开关
 * 如果下级还有启用的，不允许取消，警告并切回
 */
const handleEnabledChange = (
  action: PermissionConfig,
  enabled: string | number | boolean
) => {
  const newVal = Boolean(enabled)
  // 只有"从启用切到禁用"才需要校验下级
  if (!newVal && hasEnabledChild(action.action_id)) {
    ElMessage.warning(`存在启用的下级功能，无法取消"${action.name}"`)
    return // 不改 action.enabled，el-switch 自动回滚
  }
  // 只有"从禁用切到启用"才需要校验上级
  if (newVal && hasDisabledParent(action.action_id)) {
    ElMessage.warning(`存在禁用的上级功能，无法启用"${action.name}"`)
    return
  }
  action.enabled = newVal
  // 关闭时自动把授权范围压到"不限制"
  if (!newVal) {
    action.scope = PermissionScope.All
  }
}

/**
 * 当前模块的优先级关系
 */
const currentPriorities = computed<ActionPriority[]>(
  () => selectedModule.value?.priorities ?? []
)

/**
 * 按 action_id 查找行（含顶部只读的跨模块前置行）
 */
const findAnyRow = (actionId: number) =>
  findRow(actionId) ??
  dependencyRows.value.find(row => row.action_id === actionId)

/**
 * 某 action 的直接上级（含跨模块前置）/ 直接下级
 */
const getParents = (actionId: number) => [
  ...currentPriorities.value
    .filter(p => p.low_id === actionId)
    .map(p => p.high_id),
  ...(selectedModule.value?.dependency_priorities ?? [])
    .filter(p => p.low_id === actionId)
    .map(p => p.high_id)
]

const getChildren = (actionId: number) =>
  currentPriorities.value.filter(p => p.high_id === actionId).map(p => p.low_id)

/**
 * 递归计算某 action 受所有上级约束后，可选的最宽 scope（值越小越宽）
 */
const getWidestAllowedScope = (actionId: number): PermissionScope => {
  const parents = getParents(actionId)
  if (parents.length === 0) return PermissionScope.All // 链起点，不限制
  let widest = PermissionScope.All
  for (const highId of parents) {
    const scope = findAnyRow(highId)?.scope
    if (scope !== undefined) {
      // 不能比上级宽，也不能超过上级自身允许的最宽 scope（递归向上）
      widest = Math.max(widest, scope, getWidestAllowedScope(highId))
    }
  }
  return widest
}

/**
 * 上级 action 改 scope 后，向下传播约束
 */
const propagateDown = (actionId: number, scope: PermissionScope) => {
  for (const lowId of getChildren(actionId)) {
    const row = findRow(lowId)
    if (row && row.scope < scope) {
      row.scope = scope
    }
    propagateDown(lowId, scope)
  }
}

/**
 * 检查某 action 是否有"启用的下级"
 * 有则上级不能取消（开关禁用）
 */
const hasEnabledChild = (actionId: number): boolean =>
  getChildren(actionId).some(
    lowId => findRow(lowId)?.enabled === true || hasEnabledChild(lowId)
  )

/**
 * 检查某 action 是否有"禁用的上级"（含跨模块前置）
 * 有则下级不能启用
 */
const hasDisabledParent = (actionId: number): boolean =>
  getParents(actionId).some(
    highId => findAnyRow(highId)?.enabled !== true || hasDisabledParent(highId)
  )

/**
 * 用户修改某个 action 的 scope
 */
const handleScopeChange = (
  action: PermissionConfig,
  value: PermissionScope
) => {
  action.scope = value
  propagateDown(action.action_id, value)
}

/**
 * 优先级连线：定位每行 action 的纵向位置
 */
const actionListRef = ref<HTMLElement>()
const priorityLines = ref<string[]>([])
const dependencyLines = ref<string[]>([])
const priorityDots = ref<Array<{ id: number; x: number; y: number }>>([])
const svgSize = ref({ width: 0, height: 0 })

const computePriorityLines = async (attempt = 0) => {
  await nextTick()
  const listEl = actionListRef.value
  if (!listEl) return
  const listRect = listEl.getBoundingClientRect()
  const centerMap = new Map<number, number>()
  // el-table 的行顺序与 displayRows 一致，用行下标对应 action_id
  const rows = Array.from(
    listEl.querySelectorAll<HTMLElement>('.el-table__body tr')
  )
  rows.forEach((rowEl, index) => {
    const row = displayRows.value[index]
    const rowRect = rowEl.getBoundingClientRect()
    if (!row || rowRect.height === 0) return
    centerMap.set(
      row.action_id,
      rowRect.top - listRect.top + rowRect.height / 2
    )
  })

  // 表格行可能分帧渲染，行数未对齐时下一帧重试
  if (
    displayRows.value.length > 0 &&
    centerMap.size < displayRows.value.length &&
    attempt < 20
  ) {
    requestAnimationFrame(() => {
      void computePriorityLines(attempt + 1)
    })
    return
  }

  const lines: string[] = []
  const dots: Array<{ id: number; x: number; y: number }> = []
  const dotX = 10 // 圆点 x 位置（与参考组件一致）
  const listHeight = listEl.offsetHeight

  // 为每个 action 生成圆点
  centerMap.forEach((y, id) => {
    dots.push({ id, x: dotX, y })
  })

  // 先计算所有连线的 controlX 候选
  interface LineTmp {
    y1: number
    y2: number
    controlX: number
  }
  const tmpLines: LineTmp[] = []
  for (const p of currentPriorities.value) {
    const y1 = centerMap.get(p.high_id)
    const y2 = centerMap.get(p.low_id)
    if (y1 === undefined || y2 === undefined) continue
    // 与参考组件公式一致，但钳制 controlX 不小于 dotX，避免向左凸出压到文字
    const rawControlX = dotX + (y2 - y1) / 2.5 - 20
    const controlX = Math.max(dotX, rawControlX)
    tmpLines.push({ y1, y2, controlX })
  }

  // 跨模块前置连线：high_id 为顶部只读前置行，low_id 为本模块行
  const depTmpLines: LineTmp[] = []
  for (const p of selectedModule.value?.dependency_priorities ?? []) {
    const y1 = centerMap.get(p.high_id)
    const y2 = centerMap.get(p.low_id)
    if (y1 === undefined || y2 === undefined) continue
    const rawControlX = dotX + (y2 - y1) / 2.5 - 20
    depTmpLines.push({ y1, y2, controlX: Math.max(dotX, rawControlX) })
  }

  // 找到最大的 controlX（曲线最右凸出的位置）
  const maxControlX = [...tmpLines, ...depTmpLines].reduce(
    (max, l) => Math.max(max, l.controlX),
    dotX
  )

  // SVG 宽度 = 最大 controlX + 边距
  const svgW = Math.max(40, maxControlX + 5)

  // 不用缩放，直接按原公式画（因为 SVG 已经够宽）
  for (const l of tmpLines) {
    lines.push(
      `M ${dotX} ${l.y1} C ${l.controlX} ${l.y1}, ${l.controlX} ${l.y2}, ${dotX} ${l.y2}`
    )
  }
  dependencyLines.value = depTmpLines.map(
    l =>
      `M ${dotX} ${l.y1} C ${l.controlX} ${l.y1}, ${l.controlX} ${l.y2}, ${dotX} ${l.y2}`
  )
  priorityLines.value = lines
  priorityDots.value = dots
  svgSize.value = { width: svgW, height: listHeight }
}

watch([permissionList, dependencyRows], () => computePriorityLines(), {
  immediate: true,
  flush: 'post'
})

/**
 * 表格容器尺寸变化后重新计算连线
 */
let priorityResizeObserver: ResizeObserver | undefined

watch(
  actionListRef,
  el => {
    priorityResizeObserver?.disconnect()
    if (!el) return
    priorityResizeObserver = new ResizeObserver(() => {
      void computePriorityLines()
    })
    priorityResizeObserver.observe(el)
  },
  { flush: 'post' }
)

onBeforeUnmount(() => priorityResizeObserver?.disconnect())

/**
 * 判断模块是否可选（有 actions）
 */
const isModuleSelectable = (data: Module) => (data.actions ?? []).length > 0

/**
 * 树节点点击：没有 actions 的模块不允许选中
 */
const handleModuleClick = (data: Module) => {
  if (!isModuleSelectable(data)) {
    return
  }
  selectedModuleId.value = data.module_id
  selectedModule.value = data
}

/**
 * 重置角色过滤
 */
const resetRoleFilter = () => {
  roleFilterText.value = ''
}

/**
 * 重置模块过滤
 */
const resetModuleFilter = () => {
  moduleFilterText.value = ''
  moduleTreeRef.value?.filterNode?.('')
}

/**
 * 模块树关键字过滤
 */
const handleModuleFilter = () => {
  moduleTreeRef.value?.filterNode?.(moduleFilterText.value)
}

onMounted(() => {
  void loadRoles()
  void loadModules()
})
</script>

<template>
  <el-row :gutter="16">
    <!-- 左侧：角色选择 -->
    <el-col :span="5">
      <dg-card>
        <div class="panel-header">
          <span>选择角色</span>
        </div>
        <el-input
          v-model="roleFilterText"
          placeholder="按角色名过滤"
          clearable
          :prefix-icon="Search"
          class="filter-input"
        >
          <template #append>
            <el-button :icon="Refresh" @click="resetRoleFilter" />
          </template>
        </el-input>
        <el-scrollbar v-loading="roleLoading" class="panel-scroll">
          <div class="role-group">
            <div
              v-for="role in filteredRoleList"
              :key="role.role_id"
              class="role-item"
              :class="{ 'is-selected': role.role_id === selectedRole?.role_id }"
              @click="selectedRole = role"
            >
              <div class="role-item-name">{{ role.name }}</div>
              <div class="role-item-code">{{ role.code }}</div>
            </div>
            <el-empty
              v-if="!roleLoading && filteredRoleList.length === 0"
              description="无匹配角色"
              :image-size="60"
            />
          </div>
        </el-scrollbar>
      </dg-card>
    </el-col>

    <!-- 中间：模块选择 -->
    <el-col :span="7">
      <dg-card>
        <div class="panel-header">
          <span>选择模块</span>
        </div>
        <el-input
          v-model="moduleFilterText"
          placeholder="按模块名过滤"
          clearable
          :prefix-icon="Search"
          class="filter-input"
          @keyup.enter="handleModuleFilter"
        >
          <template #append>
            <el-button :icon="Refresh" @click="resetModuleFilter" />
          </template>
        </el-input>
        <el-scrollbar v-loading="moduleLoading" class="panel-scroll">
          <el-tree
            ref="moduleTreeRef"
            :data="moduleTree"
            :props="{ label: 'name', children: 'children' }"
            node-key="module_id"
            default-expand-all
            :expand-on-click-node="false"
            :filter-node-method="filterModule"
            @node-click="handleModuleClick"
          >
            <template #default="{ data }">
              <span
                class="tree-node-label"
                :class="{
                  'is-disabled-node': !isModuleSelectable(data),
                  'is-selected-node': data.module_id === selectedModuleId
                }"
              >
                {{ data.name }}
              </span>
            </template>
          </el-tree>
        </el-scrollbar>
      </dg-card>
    </el-col>

    <!-- 右侧：选中模块的功能列表（表格） -->
    <el-col :span="12">
      <dg-card>
        <div class="panel-header">
          功能列表<span v-if="selectedModule" class="panel-module-name"
            >：{{ selectedModule.name }}</span
          >
        </div>
        <el-empty v-if="!selectedModule" description="请在中间选择模块" />
        <el-empty
          v-else-if="permissionList.length === 0"
          description="该模块未配置功能"
        />
        <el-scrollbar v-else v-loading="permissionLoading" class="panel-scroll">
          <div
            ref="actionListRef"
            class="action-list"
            :style="{ paddingRight: svgSize.width + 'px' }"
          >
            <el-table
              :data="displayRows"
              row-key="action_id"
              size="small"
              stripe
              :row-class-name="
                ({ row }) => (row.source_module ? 'dependency-row' : '')
              "
            >
              <el-table-column label="功能名称" min-width="120">
                <template #default="{ row }">
                  {{ row.name }}
                  <el-tag
                    v-if="row.source_module"
                    size="small"
                    type="info"
                    effect="light"
                    class="dep-tag"
                  >
                    {{ row.source_module }}
                  </el-tag>
                </template>
              </el-table-column>
              <el-table-column prop="code" label="功能代码" min-width="110" />
              <el-table-column label="是否允许" width="90" align="center">
                <template #default="{ row }">
                  <el-switch
                    :disabled="!hasOperationPermission || !!row.source_module"
                    :model-value="row.enabled"
                    @change="
                      (val: string | number | boolean) =>
                        handleEnabledChange(row, val)
                    "
                  />
                </template>
              </el-table-column>
              <el-table-column label="授权范围" width="180">
                <template #default="{ row }">
                  <el-select
                    :model-value="row.scope"
                    size="small"
                    class="action-item-select"
                    :disabled="
                      !hasOperationPermission ||
                      !!row.source_module ||
                      !row.enabled ||
                      !row.has_data_permission
                    "
                    @change="
                      (val: PermissionScope) => handleScopeChange(row, val)
                    "
                  >
                    <el-option
                      v-for="opt in scopeOptions"
                      :key="opt.value"
                      :label="opt.label"
                      :value="opt.value"
                      :disabled="
                        opt.value < getWidestAllowedScope(row.action_id)
                      "
                    />
                  </el-select>
                </template>
              </el-table-column>
            </el-table>
            <!-- 优先级连线层 -->
            <svg
              v-if="priorityLines.length > 0 || dependencyLines.length > 0"
              class="priority-lines"
              :width="svgSize.width"
              :height="svgSize.height"
            >
              <path
                v-for="(line, idx) in dependencyLines"
                :key="`dep-${idx}`"
                :d="line"
                stroke="#409eff"
                stroke-width="1.5"
                stroke-dasharray="5 4"
                fill="none"
              />
              <path
                v-for="(line, idx) in priorityLines"
                :key="idx"
                :d="line"
                stroke="#67c23a"
                stroke-width="1.5"
                fill="none"
              />
              <circle
                v-for="dot in priorityDots"
                :key="dot.id"
                :cx="dot.x"
                :cy="dot.y"
                r="5"
                fill="#409EFF"
              />
            </svg>
          </div>
        </el-scrollbar>
        <div v-if="permissionList.length > 0" class="panel-toolbar">
          <el-button
            v-permission="'permission:update'"
            type="primary"
            :loading="permissionSaving"
            @click="handleSavePermission"
          >
            更新
          </el-button>
        </div>
      </dg-card>
    </el-col>
  </el-row>
</template>

<style scoped lang="scss">
.panel-header {
  font-size: 15px;
  font-weight: 600;
  padding-bottom: 10px;
  margin-bottom: 12px;
  border-bottom: 1px solid var(--el-border-color-lighter);
}

.panel-module-name {
  font-size: 12px;
  font-weight: 400;
  color: var(--el-text-color-secondary);
}

.panel-toolbar {
  display: flex;
  justify-content: flex-end;
  margin-top: 12px;
}

.filter-input {
  margin-bottom: 12px;
}

.panel-scroll {
  height: 480px;
}

.role-group {
  display: flex;
  flex-direction: column;
  gap: 4px;
}

.role-item {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 12px;
  padding: 8px 10px;
  border: 1px solid transparent;
  border-radius: 6px;
  cursor: pointer;
  transition: all 0.2s;

  &:hover {
    background-color: var(--el-fill-color-light);
  }

  &.is-selected {
    border-color: var(--el-color-primary-light-7);
    background-color: var(--el-color-primary-light-9);
    color: var(--el-color-primary);
  }
}

.role-item-name {
  font-size: 14px;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.role-item-code {
  flex-shrink: 0;
  font-size: 12px;
  color: var(--el-text-color-secondary);
}

.action-list {
  display: flex;
  flex-direction: column;
  position: relative;
}

.action-item-select {
  width: 132px;
}

.dep-tag {
  margin-left: 6px;
  transform: scale(0.85);
  transform-origin: left center;
}

:deep(.el-table) {
  --el-table-border-color: var(--el-border-color-lighter);
  font-size: 13px;

  th.el-table__cell {
    font-weight: 600;
    color: var(--el-text-color-regular);
    background-color: var(--el-fill-color-light);
  }

  .el-table__cell {
    padding: 6px 0;
  }

  .cell {
    padding: 0 10px;
  }

  // 跨模块前置功能行：警告色背景，优先级压过 stripe
  tr.dependency-row > td.el-table__cell {
    background-color: var(--el-color-warning-light-9) !important;
  }

  tr.dependency-row:hover > td.el-table__cell {
    background-color: var(--el-color-warning-light-8) !important;
  }
}

.priority-lines {
  position: absolute;
  top: 0;
  right: 0;
  left: auto;
  pointer-events: none;
}

.tree-node-label {
  &.is-disabled-node {
    color: var(--el-text-color-placeholder);
    cursor: not-allowed;
  }

  &.is-selected-node {
    color: var(--el-color-primary);
    font-weight: 600;
  }
}

:deep(.el-tree-node__content:has(.is-disabled-node)) {
  cursor: not-allowed;
}
</style>
