import { UserInfo } from '@/types/auth'
import { decodeJwtPayload } from '@/utils/jwt'
import { defineStore } from 'pinia'
import { computed, ref } from 'vue'

export const useAuthStore = defineStore(
  'auth',
  () => {
    /**
     * 令牌
     */
    const token = ref<string | undefined>(undefined)

    /**
     * 设置令牌
     */
    const setToken = (newToken?: string) => {
      token.value = newToken
    }

    /**
     * 用户信息
     */
    const userInfo = ref<UserInfo | undefined>(undefined)

    /**
     * 设置用户信息
     */
    const setUserInfo = (newUserInfo?: UserInfo) => {
      userInfo.value = newUserInfo
    }

    /**
     * 已启用的功能代码集合
     *
     * 从JWT载荷解码，随token自动更新（登录、刷新、持久化恢复）
     */
    const permissionCodes = computed<ReadonlySet<string>>(() => {
      const payload = decodeJwtPayload(token.value)
      const codes = new Set<string>()
      for (const group of Object.values(payload?.permissions ?? {})) {
        if (Array.isArray(group)) {
          for (const code of group) {
            codes.add(code)
          }
        }
      }
      return codes
    })

    /**
     * 判断是否拥有指定功能权限
     */
    const hasPermission = (code: string) => permissionCodes.value.has(code)

    return {
      token,
      setToken,
      userInfo,
      setUserInfo,
      permissionCodes,
      hasPermission
    }
  },
  {
    persist: true
  }
)
