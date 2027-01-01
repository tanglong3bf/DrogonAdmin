<script lang="ts" setup>
import { Search, Refresh } from '@element-plus/icons-vue'
import {
  ElMessage,
  ElMessageBox,
  FormInstance,
  FormRules
} from 'element-plus/es'
import { computed, onMounted, reactive, ref } from 'vue'
import type {
  Module,
  ModuleFormData,
  ModuleSortItem,
  Action,
  ActionPriority
} from '@/types/module'
import {
  getModuleTree,
  newModule,
  updateModule,
  deleteModule,
  sortModule,
  assignAction
} from '@/api/module'
import { VueDraggable } from 'vue-draggable-plus'
import PermissionPriorityTopology from './components/PermissionPriorityTopology.vue'
import DependencySelectDialog from './components/DependencySelectDialog.vue'
import { flattenModuleTree } from '@/utils/module'
import { useAuthStore } from '@/stores/auth'

const authStore = useAuthStore()

/**
 * 行操作按钮对应的功能代码，按有无子模块区分
 */
const operationCodes = (row: Module) =>
  (row.child_count ?? 0) > 0
    ? ['module:update', 'module:assign_actions', 'module:sort']
    : ['module:update', 'module:assign_actions', 'module:delete']

/**
 * 从后端返回的真实数据
 */
const moduleTree = ref<Module[]>([])

/**
 * 经过过滤后实际展示在表格里的数据
 */
const moduleShow = ref<Module[]>([])

/**
 * 添加child_count字段
 */
const addChildCount = (node: Module): void => {
  node.child_count = node.children ? node.children.length : 0
  if (node.children && node.children.length > 0) {
    node.children.forEach(child => addChildCount(child))
  }
}

const getModuleData = async () => {
  moduleTree.value = await getModuleTree()
  moduleTree.value.forEach(node => addChildCount(node))
  moduleShow.value = moduleTree.value
}

onMounted(async () => {
  await getModuleData()
})

/**
 * 查询表单参数
 */
const queryParams = reactive<{ name: string }>({
  name: ''
})

/**
 * 过滤数据
 */
const execModuleFilter = () => {
  const nodes = moduleTree.value
  const keyword = queryParams.name.trim()
  const filteredResult = filterModuleTree(nodes, keyword)
  moduleShow.value = filteredResult
}

/**
 * 重置查询表单数据
 */
const resetQuery = () => {
  queryParams.name = ''
  moduleShow.value = moduleTree.value
}

/**
 * 过滤模块树：返回包含 keyword 的节点及其所有父级（路径上所有祖先），并维持树结构
 * @param nodes 原始模块树
 * @param keyword 搜索关键词（模糊匹配 name 字段）
 * @returns 过滤后的模块树（只含匹配节点 + 必要祖先 + 必要后代子树）
 */
function filterModuleTree(nodes: Module[], keyword: string): Module[] {
  if (!keyword.trim())
    return nodes.map(module => ({
      ...module,
      children: module.children
        ? module.children.map(c => ({ ...c }))
        : undefined
    }))

  const collectNodes = (
    modules: Module[],
    keyword: string
  ): {
    allNodes: Map<number, Module>
    matchedNodes: Module[]
  } => {
    const flatten = (nodes: Module[]): Module[] =>
      nodes.flatMap(module => [
        module,
        ...(module.children?.length ? flatten(module.children) : [])
      ])

    const allList = flatten(modules)
    const allNodes = new Map(allList.map(m => [m.module_id, m] as const))
    const matchedNodes = allList.filter(m =>
      m.name.toLowerCase().includes(keyword)
    )

    return { allNodes, matchedNodes }
  }
  const { allNodes, matchedNodes } = collectNodes(nodes, keyword)

  if (matchedNodes.length === 0) return []

  const includedIds = new Set<number>()
  const ancestors = (node: Module): void => {
    let curr: Module | undefined = node
    while (curr) {
      includedIds.add(curr.module_id)
      curr = allNodes.get(curr.parent_id!) || undefined
    }
  }
  matchedNodes.forEach(ancestors)

  const nodeMap = new Map<number, Module>(
    Array.from(includedIds, id => [id, { ...allNodes.get(id)! }] as const)
  )

  nodeMap.forEach((node, id) => {
    const original = allNodes.get(id)
    if (original?.children?.length) {
      node.children = original.children
        .filter(child => includedIds.has(child.module_id))
        .map(child => nodeMap.get(child.module_id)!)
    }
  })

  return Array.from(nodeMap.values()).filter(
    node => node.parent_id == null || !includedIds.has(node.parent_id)
  )
}
/**
 * 模块表单数据
 */
const module = reactive<ModuleFormData>({
  module_id: undefined,
  name: '',
  description: '',
  parent_id: undefined,
  version: undefined
})

/**
 * 是否展示新增/更新对话框
 */
const dialogVisible = ref(false)

/**
 * 定义对话框类型枚举
 */
enum DialogType {
  ADD = 0, // 新增
  UPDATE = 1 // 更新
}

/**
 * 对话框类型
 */
const dialogType = ref<DialogType>(DialogType.ADD)

/**
 * 模块表单实例
 */
const moduleForm = ref<FormInstance>()

/**
 * 表单验证规则
 */
const rules = reactive<FormRules<ModuleFormData>>({
  name: [{ required: true, message: '请输入模块名称', trigger: 'blur' }]
})

/**
 * 新增模块按钮
 */
const newModuleBtn = () => {
  module.module_id = undefined
  module.name = ''
  module.description = undefined
  module.parent_id = undefined
  module.version = 0

  dialogType.value = DialogType.ADD
  dialogVisible.value = true
}

/**
 * 取消更新/新增
 */
const cancel = () => {
  dialogVisible.value = false
}

/**
 * 根据模块id查找到原始数据
 */
const findOriginal = (
  moduleList: Module[],
  moduleId?: number
): Module | undefined => {
  if (moduleId === undefined || typeof moduleId !== 'number') {
    return undefined
  }

  const deepFind = (list: Module[]): Module | undefined =>
    list.reduce<Module | undefined>((found, module) => {
      if (found) return found
      if (module.module_id === moduleId) return module
      return deepFind(module.children ?? [])
    }, undefined)

  return deepFind(moduleList)
}

/**
 * 处理新增模块
 */
const handleAddModule = async (module: ModuleFormData): Promise<boolean> => {
  if (!module.name.trim()) {
    ElMessage.error('模块名称不可为空')
    return false
  }
  if (module.description === null) {
    module.description = undefined
  }
  await newModule(module.name, module.description, module.parent_id)
  dialogVisible.value = false
  await getModuleData()
  resetQuery()
  return true
}

/**
 * 处理更新模块
 */
const handleUpdateModule = async (
  module: ModuleFormData,
  data: Module[]
): Promise<boolean> => {
  const original = findOriginal(data, module.module_id)

  if (!original) {
    ElMessage.error('更新失败')
    console.error('没有查找到原始数据')
    return false
  }

  if (
    module.name === original.name &&
    module.description === original.description
  ) {
    ElMessage.warning('数据未发生变化，无需更新')
    return false
  }

  await updateModule(
    module.module_id!,
    module.version!,
    module.name,
    module.description === '' ? null : module.description
  )
  ElMessage.success('更新成功')
  original.name = module.name
  original.description =
    module.description === null ? undefined : module.description
  original.version = original.version + 1
  dialogVisible.value = false
  return true
}

/**
 * 提交更新/新增
 */
const submit = async (formEl?: FormInstance) => {
  if (!(await formEl?.validate())) return

  const actionHandlers = {
    [DialogType.ADD]: () => handleAddModule(module),
    [DialogType.UPDATE]: () => handleUpdateModule(module, moduleTree.value)
  }

  await actionHandlers[dialogType.value]?.()
}

/**
 * 当前正在排序的父模块ID（undefined表示正在排序顶级模块）
 */
const currentParentId = ref<number | undefined>(undefined)

/**
 * 排序数据
 */
const sortableData = ref<ModuleSortItem[]>([])

/**
 * 排序对话框是否展示
 */
const sortDialogVisible = ref(false)

/**
 * 根据id查找模块
 */
const findModuleById = (
  moduleList: Module[],
  module_id: number
): Module | undefined => {
  for (const item of moduleList) {
    if (item.module_id === module_id) {
      return item
    }
    if (item.children && item.children.length > 0) {
      const result = findOriginal(item.children, module_id)
      if (result) return result
    }
  }
  return undefined
}

/**
 * 处理排序子模块按钮逻辑
 *
 * @param parentId 父模块ID（可选）
 * @param moduleData 原始模块数据
 * @returns 排序数据 + 弹窗显示状态
 */
const getSortSubModuleData = (
  parentId: number | undefined,
  moduleData: Module[]
): { data: ModuleSortItem[]; visible: boolean } => {
  // 无父ID：处理顶级模块
  if (parentId === undefined) {
    const data = moduleData.map(item => ({
      module_id: item.module_id,
      name: item.name,
      version: item.version
    }))
    return { data, visible: true }
  }

  // 有父ID：查找父模块并处理子模块
  const targetModule = findModuleById(moduleData, parentId)
  const data = targetModule?.children
    ? targetModule.children.map(item => ({
        module_id: item.module_id,
        name: item.name,
        version: item.version
      }))
    : []

  return { data, visible: true }
}

/**
 * 排序子模块按钮
 */
const sortSubModuleBtn = (parentId?: number) => {
  const { data, visible } = getSortSubModuleData(parentId, moduleTree.value)
  currentParentId.value = parentId
  sortableData.value = data
  sortDialogVisible.value = visible
}

/**
 * 取消排序
 */
const sortCancel = () => {
  sortDialogVisible.value = false
}

/**
 * 提交排序
 */
const sortSubmit = async () => {
  const modules = sortableData.value.map(item => ({
    module_id: item.module_id,
    version: item.version
  }))
  await sortModule(currentParentId.value, modules)

  ElMessage.success('排序成功')
  await getModuleData()
  sortDialogVisible.value = false
}

/**
 * 表格内更新模块按钮
 */
const updateModuleBtn = (row: Module) => {
  dialogType.value = DialogType.UPDATE
  module.module_id = row.module_id
  module.name = row.name
  module.description = row.description
  module.parent_id = row.parent_id
  module.version = row.version
  dialogVisible.value = true
}

/**
 * 表格内删除模块按钮
 */
const deleteModuleBtn = (moduleId: number) => {
  const moduleToDelete = findOriginal(moduleShow.value, moduleId)
  if (moduleToDelete === undefined) {
    ElMessage.warning('模块不存在，无法删除')
    return
  }
  if (moduleToDelete.children && moduleToDelete.children.length > 0) {
    ElMessage.warning('存在子模块，无法删除')
    return
  }
  void ElMessageBox.confirm(
    `请确认是否要删除 ${moduleToDelete.name} 模块`
  ).then(async () => {
    await deleteModule(moduleToDelete.module_id, moduleToDelete.version)
    ElMessage.success('删除成功')
    await getModuleData()
    queryParams.name = ''
  })
}

/**
 * 功能表单引用
 */
const actionsForm = ref<FormInstance>()

/**
 * 功能表单数据
 */
const sortableActionForm = reactive({
  module_id: 0, // 功能所属模块
  version: -1, // 模块乐观锁版本号
  actions: [] as Action[], // 本模块功能列表
  priorities: [] as ActionPriority[], // 本模块功能优先级
  dependencyActionIds: [] as number[], // 跨模块前置功能ID
  dependencyPriorities: [] as ActionPriority[] // 跨模块依赖连线
})

/**
 * 添加跨模块前置功能对话框
 */
const dependencyDialogVisible = ref(false)

/**
 * 已添加的外部前置功能，保持dependencyActionIds中的顺序
 */
const dependencyActions = computed(() => {
  const actionMap = new Map<number, Action>()
  flattenModuleTree(moduleTree.value).forEach(({ module }) => {
    module.actions?.forEach(action => {
      if (action.module_id !== sortableActionForm.module_id) {
        actionMap.set(action.action_id, action)
      }
    })
  })
  return sortableActionForm.dependencyActionIds.flatMap(id => {
    const action = actionMap.get(id)
    return action ? [action] : []
  })
})

/**
 * 外部功能所属模块名称
 */
const getDependencyModuleName = (action: Action) => {
  const match = flattenModuleTree(moduleTree.value).find(
    ({ module }) => module.module_id === action.module_id
  )
  return match?.module.name ?? `模块 ${action.module_id}`
}

const removeDependencyAction = (actionId: number) => {
  sortableActionForm.dependencyActionIds =
    sortableActionForm.dependencyActionIds.filter(id => id !== actionId)
  sortableActionForm.dependencyPriorities =
    sortableActionForm.dependencyPriorities.filter(
      link => link.high_id !== actionId && link.low_id !== actionId
    )
}

// 功能分配对话框
const actionDialogVisible = ref(false)

/**
 * 连线画布行中心
 */
const allRowCenters = computed(() =>
  [...dependencyActions.value, ...sortableActionForm.actions].map(
    (_, i) => i * 56 + 28
  )
)

// 功能优先级
const lowToHighs = computed(() => {
  const map = new Map<number, number[]>()
  sortableActionForm.priorities.forEach(link => {
    if (!map.has(link.low_id)) {
      map.set(link.low_id, [])
    }
    map.get(link.low_id)!.push(link.high_id)
  })
  return map
})
const highToLows = computed(() => {
  const map = new Map<number, number[]>()
  sortableActionForm.priorities.forEach(link => {
    if (!map.has(link.high_id)) {
      map.set(link.high_id, [])
    }
    map.get(link.high_id)!.push(link.low_id)
  })
  return map
})

/**
 * 功能分配按钮
 */
const assignActionBtn = (module_id: number) => {
  const module: Module = findOriginal(moduleTree.value, module_id)!
  const actions = (module.actions || []).map(item => ({ ...item }))
  const priorities = (module.priorities || []).map(item => ({
    ...item
  }))
  const dependencyActionIds = [...(module.dependency_action_ids ?? [])]
  const dependencyPriorities = (module.dependency_priorities || []).map(
    item => ({ ...item })
  )

  // 所有数据就绪后，一次性更新响应式数据
  sortableActionForm.module_id = module_id
  sortableActionForm.version = module.version
  sortableActionForm.actions = actions
  sortableActionForm.priorities = priorities
  sortableActionForm.dependencyActionIds = dependencyActionIds
  sortableActionForm.dependencyPriorities = dependencyPriorities

  actionDialogVisible.value = true
}

/**
 * 上移功能
 */
const moveUpAction = (actionId: number) => {
  const index = sortableActionForm.actions.findIndex(
    item => item.action_id === actionId
  )
  // 已是第一条，禁止上移
  if (index <= 0) return

  const currentItem = sortableActionForm.actions[index]
  const prevItem = sortableActionForm.actions[index - 1]
  const prevActionId = prevItem.action_id

  // 数据权限关联校验
  const highList = lowToHighs.value.get(actionId)
  if (highList?.includes(prevActionId)) {
    ElMessage.warning('存在数据权限关联，无法上移')
    return
  }

  // 交换 sort_num
  const tempSortNum = currentItem.sort_num
  currentItem.sort_num = prevItem.sort_num
  prevItem.sort_num = tempSortNum

  // 交换数组位置
  sortableActionForm.actions[index] = prevItem
  sortableActionForm.actions[index - 1] = currentItem
}

/**
 * 下移功能
 */
const moveDownAction = (actionId: number) => {
  const index = sortableActionForm.actions.findIndex(
    item => item.action_id === actionId
  )
  const maxIndex = sortableActionForm.actions.length - 1
  // 已是最后一条，禁止下移
  if (index >= maxIndex) return

  const currentItem = sortableActionForm.actions[index]
  const nextItem = sortableActionForm.actions[index + 1]
  const nextActionId = nextItem.action_id

  // 数据权限关联校验
  const lowList = highToLows.value.get(actionId)
  if (lowList?.includes(nextActionId)) {
    ElMessage.warning('存在数据权限关联，无法下移')
    return
  }

  // 交换 sort_num
  const tempSortNum = currentItem.sort_num
  currentItem.sort_num = nextItem.sort_num
  nextItem.sort_num = tempSortNum

  // 交换数组位置
  sortableActionForm.actions[index] = nextItem
  sortableActionForm.actions[index + 1] = currentItem
}

/**
 * 新增功能
 */
const addAction = () => {
  sortableActionForm.actions.push({
    action_id: Date.now(),
    name: '',
    code: '',
    module_id: sortableActionForm.module_id,
    sort_num: sortableActionForm.actions.length,
    has_data_permission: false
  })
}

/**
 * 删除功能
 */
const removeAction = (action_id: number) => {
  if (
    sortableActionForm.priorities.some(
      item => item.high_id === action_id || item.low_id === action_id
    )
  ) {
    ElMessage.warning('存在数据权限关联，无法删除')
    return
  }
  if (
    sortableActionForm.dependencyPriorities.some(
      item => item.high_id === action_id || item.low_id === action_id
    )
  ) {
    ElMessage.warning('存在跨模块前置依赖，无法删除')
    return
  }
  sortableActionForm.actions = sortableActionForm.actions?.filter(
    item => item.action_id !== action_id
  )
}

/**
 * 切换功能的数据权限开关
 * 依赖规则：低优先级(low)功能的数据权限 依赖 高优先级(high)功能的数据权限
 */
const changeActionDataPermission = (action_id: number) => {
  const targetAction = sortableActionForm.actions.find(
    item => item.action_id === action_id
  )
  if (!targetAction) return

  // 递归获取所有上游高优先级功能ID（所有指向当前功能的节点）
  const getAllHighIds = (id: number, visited = new Set<number>()): number[] => {
    const directHighs = lowToHighs.value.get(id) || []
    const result: number[] = []
    directHighs
      .filter(highId => !visited.has(highId))
      .forEach(highId => {
        visited.add(highId)
        result.push(highId)
        result.push(...getAllHighIds(highId, visited))
      })
    return result
  }

  // 递归获取所有下游低优先级功能ID（当前功能指向的所有节点）
  const getAllLowIds = (id: number, visited = new Set<number>()): number[] => {
    const directLows = highToLows.value.get(id) || []
    const result: number[] = []
    directLows
      .filter(lowId => !visited.has(lowId))
      .forEach(lowId => {
        visited.add(lowId)
        result.push(lowId)
        result.push(...getAllLowIds(lowId, visited))
      })
    return result
  }

  // 关闭数据权限
  if (!targetAction.has_data_permission) {
    const allUpstreamIds = getAllHighIds(action_id)
    const hasEnabledUpstream = sortableActionForm.actions.some(
      item =>
        allUpstreamIds.includes(item.action_id) && item.has_data_permission
    )

    if (hasEnabledUpstream) {
      ElMessage.warning(
        '存在此功能依赖的上级功能，请先关闭对应上级功能数据权限'
      )
      targetAction.has_data_permission = true
    }
    return
  }

  // 开启数据权限
  const allDownstreamIds = getAllLowIds(action_id)
  const hasDisabledDownstream = sortableActionForm.actions.some(
    item =>
      allDownstreamIds.includes(item.action_id) && !item.has_data_permission
  )

  if (hasDisabledDownstream) {
    ElMessage.warning('存在依赖此功能的下级功能，请先开启对应下级功能数据权限')
    targetAction.has_data_permission = false
    return
  }
}

/**
 * 取消功能分配
 */
const assignCancel = () => {
  actionDialogVisible.value = false
}

/**
 * 提交功能分配
 */
const assignSubmit = () => {
  void actionsForm.value?.validate(async valid => {
    if (!valid) {
      ElMessage.error('请检查表单数据')
      return
    }
    // 未连线的跨模块节点无实际意义，不随请求提交
    const connectedDependencyIds =
      sortableActionForm.dependencyActionIds.filter(id =>
        sortableActionForm.dependencyPriorities.some(
          link => link.high_id === id
        )
      )
    await assignAction(
      sortableActionForm.module_id,
      sortableActionForm.version,
      sortableActionForm.actions,
      sortableActionForm.priorities,
      connectedDependencyIds,
      sortableActionForm.dependencyPriorities
    )
    ElMessage.success('分配成功')
    await getModuleData()
    actionDialogVisible.value = false
  })
}
/**
 * 检查数组中指定字段是否重复
 */
const validateUnique = (field: 'name' | 'code', message: string) => {
  return (_rule: unknown, value: string, callback: (error?: Error) => void) => {
    const list = sortableActionForm.actions
    // 找出所有相同值的项（排除空值）
    const duplicates = list.filter(item => item[field] && item[field] === value)
    if (duplicates.length > 1) {
      callback(new Error(message))
    } else {
      callback()
    }
  }
}
</script>

<template>
  <!-- 过滤数据表单 -->
  <dg-card>
    <el-form
      ref="queryForm"
      :model="queryParams"
      :inline="true"
      label-width="68px"
    >
      <el-form-item label="模块名称">
        <el-input v-model="queryParams.name" placeholder="模块名称" clearable />
      </el-form-item>
      <el-form-item>
        <el-button
          type="primary"
          :icon="Search"
          size="small"
          @click="execModuleFilter"
          >搜索</el-button
        >
        <el-button :icon="Refresh" size="small" @click="resetQuery"
          >重置</el-button
        >
      </el-form-item>
    </el-form>
  </dg-card>
  <!-- 主体数据展示 -->
  <dg-card>
    <!-- 按钮 -->
    <el-row :gutter="10">
      <el-col :span="1.5">
        <el-button v-permission="'module:create'" @click="newModuleBtn"
          >新增模块</el-button
        >
        <el-button
          v-permission="'module:sort'"
          :disabled="moduleTree.length <= 1"
          @click="sortSubModuleBtn(undefined)"
          >排序</el-button
        >
      </el-col>
    </el-row>
    <!-- 表格 -->
    <el-table :data="moduleShow" row-key="module_id" default-expand-all>
      <el-table-column prop="name" label="模块名称" min-width="120px" />
      <el-table-column fixed="right" label="操作">
        <template #default="{ row }">
          <span
            v-if="!operationCodes(row).some(authStore.hasPermission)"
            style="color: #909399; font-size: 12px"
            >无操作权限</span
          >
          <el-button
            v-permission="'module:update'"
            plain
            type="primary"
            @click="updateModuleBtn(row)"
            >更新</el-button
          >
          <el-button
            v-permission="'module:assign_actions'"
            plain
            type="warning"
            @click="assignActionBtn(row.module_id)"
            >设置功能</el-button
          >
          <el-button
            v-if="row.child_count > 0"
            v-permission="'module:sort'"
            plain
            type="primary"
            :disabled="row.child_count === 1"
            @click="sortSubModuleBtn(row.module_id)"
            >子模块排序</el-button
          >
          <el-button
            v-else
            v-permission="'module:delete'"
            plain
            type="danger"
            @click="deleteModuleBtn(row.module_id)"
            >删除</el-button
          >
        </template>
      </el-table-column>
    </el-table>
  </dg-card>
  <!-- 新增/更新 对话框 -->
  <el-dialog
    v-model="dialogVisible"
    :title="dialogType ? '更新模块' : '新增模块'"
    width="400px"
  >
    <el-form ref="moduleForm" :rules="rules" :model="module" label-width="80px">
      <el-form-item label="模块名称" prop="name">
        <el-input v-model="module.name" placeholder="请输入模块名称" />
      </el-form-item>
      <el-form-item label="模块描述" prop="description">
        <el-input
          v-model="module.description"
          placeholder="请输入模块描述"
          type="textarea"
        />
      </el-form-item>
      <el-form-item
        v-if="dialogType === DialogType.ADD"
        label="所属模块"
        prop="parent_id"
      >
        <el-cascader
          v-model="module.parent_id"
          :options="moduleTree"
          clearable
          placeholder="请选择父模块，可为空"
          :props="{
            checkStrictly: true,
            emitPath: false,
            value: 'module_id',
            label: 'name',
            children: 'children'
          }"
        />
      </el-form-item>
    </el-form>
    <template #footer>
      <el-button @click="cancel()">取 消</el-button>
      <el-button type="primary" @click="submit(moduleForm)">提 交</el-button>
    </template>
  </el-dialog>
  <!-- 子模块排序对话框 -->
  <el-dialog v-model="sortDialogVisible" title="排序" width="400px">
    <VueDraggable ref="drag" v-model="sortableData">
      <div v-for="item in sortableData" :key="item.module_id" class="sort-item">
        {{ item.name }}
      </div>
    </VueDraggable>
    <template #footer>
      <el-button @click="sortCancel()">取 消</el-button>
      <el-button type="primary" @click="sortSubmit()">提 交</el-button>
    </template>
  </el-dialog>
  <!-- 功能设置对话框 -->
  <el-dialog
    v-model="actionDialogVisible"
    title="设置功能"
    width="650px"
    destroy-on-close
  >
    <div class="dependency-toolbar">
      <el-button type="primary" plain @click="dependencyDialogVisible = true">
        添加跨模块前置功能
      </el-button>
    </div>
    <p style="margin-block: 0 15px; font-weight: bolder">
      <span style="margin-left: 55px">功能名称</span>
      <span style="margin-left: 110px">功能代码</span>
      <el-tooltip effect="light" placement="top">
        <template #content>
          为true表示在权限管理页面中<br />可以为此功能设置数据权限
        </template>
        <span style="margin-left: 42px">数据权限</span></el-tooltip
      ><span style="margin-left: 55px">操作</span
      ><span style="margin-left: 55px">优先级</span>
    </p>
    <div class="action-edit-layout">
      <el-form
        ref="actionsForm"
        class="action-edit-form"
        :model="sortableActionForm"
      >
        <div
          v-for="action in dependencyActions"
          :key="`dependency-${action.action_id}`"
          class="dependency-action-row"
        >
          <div class="dependency-name-cell">
            <span
              class="dependency-source"
              :title="getDependencyModuleName(action)"
            >
              {{ getDependencyModuleName(action) }}
            </span>
            <el-input :model-value="action.name" disabled />
          </div>
          <el-input
            :model-value="action.code"
            disabled
            style="margin-left: 20px; margin-top: 12px; width: 100px"
          />
          <el-switch
            :model-value="action.has_data_permission"
            disabled
            style="margin-left: 20px; margin-top: 16px"
          />
          <div class="dependency-remove">
            <el-button
              type="danger"
              size="small"
              plain
              @click="removeDependencyAction(action.action_id)"
            >
              移除节点
            </el-button>
          </div>
        </div>
        <div
          v-for="(action, index) in sortableActionForm.actions"
          :key="action.action_id"
          class="action-row"
        >
          <el-form-item
            :prop="'actions.' + index + '.name'"
            :rules="[
              {
                required: true,
                message: '请输入功能名称',
                trigger: 'blur'
              },
              {
                validator: validateUnique('name', '功能名称不能重复'),
                trigger: 'blur'
              }
            ]"
            style="margin-bottom: 0"
          >
            <el-input v-model="action.name" />
          </el-form-item>
          <el-form-item
            :prop="'actions.' + index + '.code'"
            :rules="[
              {
                required: true,
                message: '请输入功能代码',
                trigger: 'blur'
              },
              {
                validator: validateUnique('code', '功能代码不能重复'),
                trigger: 'blur'
              },
              {
                pattern: /^[a-zA-Z0-9_:]+$/,
                message: '不支持的符号',
                trigger: 'blur'
              }
            ]"
            style="margin-left: 20px; margin-bottom: 0"
          >
            <el-input v-model="action.code" style="width: 100px" />
          </el-form-item>
          <el-switch
            v-model="action.has_data_permission"
            size="default"
            style="--el-switch-on-color: #13ce66; margin-left: 20px"
            inline-prompt
            @change="changeActionDataPermission(action.action_id)"
          />
          <el-button-group direction="horizontal" style="margin-left: 25px">
            <el-button
              type="primary"
              size="small"
              icon="SortDown"
              :disabled="index === sortableActionForm.actions.length - 1"
              @click="moveDownAction(action.action_id)"
            />
            <el-button
              type="danger"
              size="small"
              icon="Delete"
              @click="removeAction(action.action_id)"
            />
            <el-button
              type="primary"
              size="small"
              icon="SortUp"
              :disabled="index === 0"
              @click="moveUpAction(action.action_id)"
            />
          </el-button-group>
        </div>
        <el-form-item>
          <el-button type="primary" @click="addAction">新增功能</el-button>
        </el-form-item>
      </el-form>
      <div class="priority-canvas">
        <permission-priority-topology
          v-model="sortableActionForm.priorities"
          v-model:external-model-value="sortableActionForm.dependencyPriorities"
          :actions="sortableActionForm.actions"
          :external-actions="dependencyActions"
          :row-centers="allRowCenters"
        />
      </div>
    </div>
    <template #footer>
      <el-button @click="assignCancel()">取 消</el-button>
      <el-button type="primary" @click="assignSubmit()">提 交</el-button>
    </template>
  </el-dialog>

  <!-- 添加跨模块前置功能 -->
  <dependency-select-dialog
    v-model="dependencyDialogVisible"
    :modules="moduleTree"
    :current-module-id="sortableActionForm.module_id"
    :exclude-action-ids="sortableActionForm.dependencyActionIds"
    @confirm="ids => sortableActionForm.dependencyActionIds.push(...ids)"
  />
</template>

<style scoped lang="scss">
.query {
  padding-bottom: 0;
}

.dg-card {
  margin-bottom: 20px;
}

:deep(.el-input) {
  width: 186px;
}

.el-table {
  margin-top: 15px;
}

.sort-item {
  user-select: none;
  width: fit-content;
  height: 30px;
  line-height: 30px;
  margin-bottom: 10px;
  margin-left: 20px;
  padding: 0 15px;
  color: #409eff;
  border: 1px solid #409eff;
  border-radius: 10px;
  cursor: pointer;
}

:deep(.sortable-chosen) {
  cursor: pointer;
}

.dependency-toolbar {
  display: flex;
  align-items: center;
  justify-content: flex-end;
  margin-bottom: 16px;
}

.action-edit-layout {
  display: flex;
  align-items: flex-start;
}

.action-edit-form {
  flex: 0 0 auto;
}

.priority-canvas {
  position: relative;
  width: 100px;
  height: 100%;
  min-height: 100px;
  margin-left: 10px;
}

.dependency-action-row {
  display: flex;
  align-items: flex-start;
  height: 56px;
  background: var(--el-fill-color-light);
  border-radius: 4px;
}

.dependency-name-cell {
  width: 186px;
  flex-shrink: 0;
}

.action-row {
  display: flex;
  align-items: center;
  height: 56px;
}

.action-row :deep(.el-form-item) {
  height: 32px;
  margin-bottom: 0;
}

.dependency-source {
  display: block;
  height: 12px;
  max-width: 186px;
  overflow: hidden;
  color: var(--el-text-color-secondary);
  font-size: 11px;
  line-height: 12px;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.dependency-remove {
  margin-left: 40px;
  margin-top: 16px;
}
</style>
