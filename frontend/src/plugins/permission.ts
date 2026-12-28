import type { Directive } from 'vue'
import { useAuthStore } from '@/stores/auth'

/**
 * 按钮级权限指令
 *
 * 用法：v-permission="'dept:create'"，当前用户无对应功能权限时移除元素。
 * mounted时评估一次，会话期间权限变化需刷新页面后生效。
 */
export const permission: Directive<HTMLElement, string> = {
  mounted(el, binding) {
    if (!useAuthStore().permissionCodes.has(binding.value)) {
      el.parentNode?.removeChild(el)
    }
  }
}
