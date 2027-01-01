<script setup lang="ts">
import { useRoute, useRouter } from 'vue-router/dist/vue-router.mjs'
import { useCommonStore } from '@/stores/common'
import MenuItem from './MenuItem.vue'
import { ElMessage } from 'element-plus/es'

import Logo from '/public/drogon-logo.svg'

const router = useRouter()
const route = useRoute()
const commonStore = useCommonStore()

defineProps<{ menuExpand: boolean }>()

/**
 * 选中某一个菜单
 */
const menuSelect = (to: string) => {
  const isOutLink = to.startsWith('http://') || to.startsWith('https://')

  // 外链直接跳转
  if (isOutLink) {
    window.open(to, '_blank')
    return
  }

  // 组件不存在时不会注册路由，这里不跳转，避免被重定向到首页且无任何反馈
  if (router.resolve(to).matched.length === 0) {
    ElMessage.warning('该菜单对应的组件不存在，路由未注册，请联系管理员')
    return
  }

  void router.push(to)
}
</script>

<template>
  <div class="header">
    <el-image class="logo" :src="Logo" fit="fill" />
    <el-text v-if="menuExpand" class="website-name" size="large" line-clamp="1"
      >Drogon Admin</el-text
    >
  </div>
  <el-scrollbar>
    <el-menu
      :default-active="route.path"
      unique-opened
      :collapse="!menuExpand"
      @select="menuSelect"
    >
      <MenuItem :list="commonStore.menuList" />
    </el-menu>
  </el-scrollbar>
</template>

<style lang="scss" scoped>
:deep(.el-menu--collapse) {
  width: auto !important;
}
.header {
  height: 60px;
  display: flex;
  justify-content: flex-start;
  align-items: center;
  .logo {
    width: 36px !important;
    height: 36px;
    margin-left: 28px;
    flex-shrink: 0;
  }
  .website-name {
    margin-left: 5px;
    opacity: 1;
    font-weight: 500;
  }
}
.el-scrollbar {
  height: calc(100% - 60px);
  .el-menu {
    border-right: 0;
  }
}
</style>
