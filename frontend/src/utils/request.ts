import axios, {
  type AxiosResponse,
  type AxiosError,
  type AxiosRequestConfig,
  type InternalAxiosRequestConfig
} from 'axios'
import { useAuthStore } from '@/stores/auth'
import { ElMessage } from 'element-plus'
import { ResponseBody } from '@/types/common'
import { RefreshResponse } from '@/types/auth'
import MockAdapter from 'axios-mock-adapter'
import { API_BASE_URL } from '@/config'
import router from '@/router'

const instance = axios.create({
  baseURL: API_BASE_URL,
  timeout: 5000
})

/**
 * 批量提示信息
 */
const ElMessageList = (
  message: string | string[],
  type: 'success' | 'info' | 'warning' | 'error'
) => {
  if (typeof message === 'string') {
    ElMessage({ message, type })
  } else {
    message.forEach(message =>
      ElMessage({
        message,
        type
      })
    )
  }
}

/**
 * 每次请求时添加 token
 */
instance.interceptors.request.use(
  config => {
    const authStore = useAuthStore()
    const token = authStore.token
    if (token !== undefined) {
      config.headers['Authorization'] = `Bearer ${token}`
    }
    return config
  },
  error => {
    return Promise.reject(
      error instanceof Error ? error : new Error(String(error))
    )
  }
)

/**
 * 带重试标记的请求配置
 */
interface RetryableConfig extends InternalAxiosRequestConfig {
  _retry?: boolean
}

/**
 * 重新构造的重试请求配置
 */
interface RetryRequestConfig extends AxiosRequestConfig {
  _retry?: boolean
}

/**
 * 正在进行的刷新请求
 *
 * 并发请求同时收到401时共用同一次刷新，避免重复请求刷新接口
 */
let refreshTask: Promise<string> | undefined

/**
 * 使用HttpOnly Cookie中的refresh token刷新access token
 */
const refreshAccessToken = (): Promise<string> => {
  if (refreshTask === undefined) {
    refreshTask = (
      instance.post('/refresh', undefined, {
        withCredentials: true
      }) as unknown as Promise<RefreshResponse>
    )
      .then(data => {
        const accessToken = data?.access_token
        if (typeof accessToken !== 'string' || accessToken === '') {
          throw new Error('刷新响应缺少access_token')
        }
        useAuthStore().setToken(accessToken)
        return accessToken
      })
      .finally(() => {
        refreshTask = undefined
      })
  }
  return refreshTask
}

/**
 * 响应拦截器
 */
instance.interceptors.response.use(
  (
    response: AxiosResponse<ResponseBody<unknown>>
  ): AxiosResponse | Promise<AxiosResponse> => {
    // 204 响应体为空
    if (response.status === 204) {
      return undefined as unknown as AxiosResponse
    }

    // 正常响应
    if (response.status >= 200 && response.status < 300) {
      const responseData: ResponseBody<unknown> = response.data ?? {}
      const { data, message, warning, error, code } = responseData

      // 2xx 不应有error
      if (error !== undefined) {
        ElMessageList(error, 'error')
        return Promise.reject(
          new Error(
            `2xx响应异常携带错误信息：${typeof error === 'string' ? error : error.join(', ')}`
          )
        )
      }

      // 2xx code可选，有的话必须非负
      if (code !== undefined && code < 0) {
        ElMessage({
          message: `2xx响应异常：code(${code}) 不应小于零`,
          type: 'error'
        })
        return Promise.reject(new Error(`2xx响应code非法：${code}`))
      }

      // 201 默认提示创建成功
      if (response.status === 201) {
        if (message === undefined) {
          ElMessage({ message: '创建成功', type: 'success' })
        } else {
          ElMessageList(message, 'success')
        }
      } else {
        // 其他2xx状态码
        if (message !== undefined) {
          ElMessageList(message, 'success')
        } else if (warning !== undefined) {
          ElMessageList(warning, 'warning')
        }
      }

      // 2xx正常返回数据（解包后与 AxiosResponse 结构不同，断言绕过声明层）
      return data as AxiosResponse
    }

    // validateStatus 默认只对 2xx 进入成功分支，此处不可达，保留原响应兜底
    return response
  },
  async (error: AxiosError<ResponseBody<unknown>>) => {
    const authStore = useAuthStore()
    const response = error.response
    const originalConfig = error.config as RetryableConfig | undefined

    // access token过期或无效：先用refresh token刷新，再重试原请求
    // 刷新接口和登录接口本身返回401时不再重试，走下面的统一处理
    if (
      response?.status === 401 &&
      originalConfig !== undefined &&
      originalConfig._retry !== true &&
      originalConfig.url !== '/refresh' &&
      originalConfig.url !== '/login' &&
      originalConfig.url !== '/logout'
    ) {
      originalConfig._retry = true
      // 不能直接复用error.config重试：它已被axios处理过，与axios-mock-adapter的
      // passThrough组合时响应体不会被反序列化（拿到的是JSON字符串），
      // 所以这里重新构造一份干净的配置，_retry用于防止无限重试
      const retryConfig: RetryRequestConfig = {
        method: originalConfig.method,
        url: originalConfig.url,
        params: originalConfig.params as unknown,
        data: originalConfig.data as unknown,
        headers: originalConfig.headers,
        responseType: originalConfig.responseType,
        _retry: true
      }
      // 重试时会重新经过请求拦截器，自动携带最新的access token
      try {
        await refreshAccessToken()
        return await instance.request(retryConfig)
      } catch {
        return await Promise.reject(error)
      }
    }

    // 404
    if (response && response.status === 404) {
      const requestUrl = (response.request as XMLHttpRequest | undefined)
        ?.responseURL
      console.error(`${requestUrl ?? ''} 路径不存在`)
      ElMessage.error('接口或资源不存在')
    }
    // 4xx/5xx
    else if (response && response.status >= 400 && response.status < 600) {
      const responseData: ResponseBody<unknown> = response.data ?? {}
      const { error: resError, code, message, warning } = responseData

      // 4xx/5xx code必须有且为负值
      if (code === undefined || code >= 0) {
        ElMessage.error('未知错误')
        return Promise.reject(new Error(`4xx/5xx响应code非法：${code}`))
      }

      // 4xx/5xx 不可以有message、warn
      if (message !== undefined || warning !== undefined) {
        ElMessage.error('未知错误')
        return Promise.reject(
          new Error(
            `4xx/5xx响应异常携带非法字段：message=${String(message)}, warning=${String(warning)}（不符合规范要求）`
          )
        )
      }

      // 4xx/5xx error可选
      if (resError !== undefined) {
        ElMessageList(resError, 'error')
      } else {
        ElMessage({
          message: `请求失败(${response.status})：${code}`,
          type: 'error'
        })
      }

      // 401表示token无效或已过期，清除token
      if (response.status === 401) {
        authStore.setToken(undefined)
        void router.replace('/login')
      }
    } else {
      // 无响应
      ElMessage.error('网络错误或服务器未响应')
    }

    return Promise.reject(error)
  }
)

/**
 * 响应体格式检查
 */
export async function validateResponse<T>(
  promise: Promise<T>,
  validator: (data: unknown) => data is T
): Promise<T> {
  const response = await promise
  if (!validator(response)) {
    ElMessage.error('未知错误')
    throw new Error('响应体格式错误')
  }
  return response
}

export const mock = new MockAdapter(instance)

export default instance
