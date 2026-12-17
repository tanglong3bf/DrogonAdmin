<script setup lang="ts">
import type { Module } from '@/types/module'
import { flattenModuleTree } from '@/utils/module'
import { ElMessage } from 'element-plus/es'
import { computed, ref, watch } from 'vue'

const props = defineProps<{
  // 对话框显隐
  modelValue: boolean
  // 完整模块树
  modules: Module[]
  // 当前配置的模块，其功能不可作为前置节点
  currentModuleId: number
  // 已添加的前置功能ID，不再出现在候选列表
  excludeActionIds: number[]
}>()

const emit = defineEmits(['update:modelValue', 'confirm'])

const visible = computed({
  get: () => props.modelValue,
  set: (val: boolean) => emit('update:modelValue', val)
})

const selectedIds = ref<number[]>([])

// 每次打开时清空上次勾选
watch(
  () => props.modelValue,
  val => {
    if (val) selectedIds.value = []
  }
)

/**
 * 候选分组：其他模块下有功能且未被添加过的
 */
const optionGroups = computed(() => {
  const exclude = new Set(props.excludeActionIds)
  return flattenModuleTree(props.modules)
    .filter(
      ({ module }) =>
        module.module_id !== props.currentModuleId &&
        (module.actions?.length ?? 0) > 0
    )
    .map(({ module, pathName }) => ({
      module_id: module.module_id,
      name: pathName,
      actions: (module.actions ?? []).filter(
        action => !exclude.has(action.action_id)
      )
    }))
    .filter(group => group.actions.length > 0)
})

const handleConfirm = () => {
  if (selectedIds.value.length === 0) {
    ElMessage.warning('请选择要添加的前置功能')
    return
  }
  emit('confirm', [...selectedIds.value])
  visible.value = false
}
</script>

<template>
  <el-dialog
    title="添加跨模块前置功能"
    v-model="visible"
    width="560px"
    append-to-body
    destroy-on-close
  >
    <el-alert
      title="只能选择其他模块的功能，添加后仅用于依赖连线，不能修改其自身属性。"
      type="info"
      :closable="false"
      show-icon
      class="dependency-select-alert"
    />
    <el-empty
      v-if="optionGroups.length === 0"
      description="暂无可添加的其他模块功能"
      :image-size="72"
    />
    <el-scrollbar v-else max-height="360px">
      <el-checkbox-group v-model="selectedIds">
        <div
          v-for="group in optionGroups"
          :key="group.module_id"
          class="dependency-option-group"
        >
          <div class="dependency-option-module">{{ group.name }}</div>
          <el-checkbox
            v-for="action in group.actions"
            :key="action.action_id"
            :value="action.action_id"
            class="dependency-option-action"
          >
            <span>{{ action.name }}</span>
            <span class="dependency-option-code">{{ action.code }}</span>
          </el-checkbox>
        </div>
      </el-checkbox-group>
    </el-scrollbar>
    <template #footer>
      <el-button @click="visible = false">取 消</el-button>
      <el-button type="primary" @click="handleConfirm">添加</el-button>
    </template>
  </el-dialog>
</template>

<style scoped>
.dependency-select-alert {
  margin-bottom: 16px;
}

.dependency-option-group {
  margin-bottom: 16px;
}

.dependency-option-module {
  margin-bottom: 8px;
  color: var(--el-text-color-secondary);
  font-size: 12px;
  font-weight: 600;
  /* el-checkbox-group自带line-height:0，需显式恢复，否则标题被裁切 */
  line-height: 18px;
}

.dependency-option-action {
  display: flex;
  width: 100%;
  margin-right: 0;
  margin-bottom: 8px;
}

.dependency-option-code {
  margin-left: 8px;
  color: var(--el-text-color-secondary);
  font-family: monospace;
  font-size: 12px;
}
</style>
