<script setup lang="ts">
import zhCN from 'element-plus/es/locale/lang/zh-cn'
import { ElConfigProvider } from 'element-plus'
import { onMounted } from 'vue'
import { useAuthStore } from '@/stores/auth'
import { getCurrentUser } from '@/api/user_center'

const authStore = useAuthStore()

/**
 * 刷新页面时如果已登录，从后端拉取最新用户信息
 * 用于解决跨端（如手机改了头像，电脑端刷新后能看到新头像）
 */
onMounted(async () => {
  if (!authStore.token) {
    return
  }
  try {
    const userInfo = await getCurrentUser()
    authStore.setUserInfo(userInfo)
  } catch (err) {
    // 拉取失败不阻塞页面渲染，401 会由 request 拦截器统一处理
    console.error('刷新用户信息失败：', err)
  }
})
</script>

<template>
  <el-config-provider :locale="zhCN">
    <RouterView />
  </el-config-provider>
</template>
