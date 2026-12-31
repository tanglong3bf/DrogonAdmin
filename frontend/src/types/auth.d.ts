import { MenuType, Sex } from './enums'

/**
 * 登录表单类型声明
 */
interface LoginFormData {
  username: string
  password: string
  captchaId: string
  captcha: string
  rememberMe: boolean
}

/**
 * 登录请求体
 */
export interface LoginRequest {
  username: string
  password: string
  captchaId: string
  captcha: string
}

/**
 * 登录响应
 */
export interface LoginResponse {
  access_token: string
  user_info: UserInfo
  menu_list: MenuResponse[]
}

/**
 * 刷新access token响应
 */
export interface RefreshResponse {
  access_token: string
}

/**
 * 用户信息
 */
export interface UserInfo {
  user_id: number
  username: string
  nickname: string
  avatar: string
  sex: Sex
  deparemnt_id: number
  roles_id?: number[]
  phone_number?: string
  email?: string
  status: 'normal' | 'disabled'
  version: number
}

/**
 * 登录时返回的目录树
 *
 * 当type为menu时，path和component必须为空，children可选
 * 当type为page时，path和component必须有值，children为空
 * 当type为out_link时，path必须有值，component和children为空
 * 注意path的格式
 */
export interface MenuResponse {
  menu_id: number
  sort_num: number
  version: number
  icon?: string
  name: string
  type: MenuType
  path?: string
  component?: string
  action_id?: number
  children?: MenuResponse[]
}

/**
 * JWT载荷
 */
export interface JwtPayload {
  user_id: number
  roles: string[]
  permissions: Record<string, string[]>
  exp?: number
  iat?: number
  jti?: string
}
