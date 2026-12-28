import { Sex } from './enums'
import { Status } from './enums'

export interface UserRole {
  user_id: number
  role_id: number
}

/**
 * 用户
 */
export interface User {
  user_id: number
  avatar: string
  username: string
  nickname: string
  sex: Sex
  dept_id: number
  phone_number?: string
  email?: string
  status: Status
  version: number
  user_roles: UserRole[]
}

/**
 * 新增/更新用户参数（表单状态用，提交时转换为 NewUserData / UpdateUserData）
 */
export interface UserFormData {
  user_id?: number
  username?: string
  nickname?: string
  sex?: Sex
  dept_id?: number
  phone_number?: string | null
  email?: string | null
  status?: Status
  version?: number
  role_ids?: number[]
}

/**
 * 新增用户参数
 */
export interface NewUserData {
  username: string // 登录名
  nickname: string // 昵称
  sex: Sex // 性别
  dept_id: number // 所属部门ID
  phone_number?: string | null // 手机号
  email?: string | null // 邮箱
  status: Status // 账号状态
  role_ids?: number[] // 角色ID列表
}

/**
 * 更新用户参数（不支持修改 username）
 *
 * undefined 表示不更新
 * null 表示清空
 */
export interface UpdateUserData {
  version: number // 乐观锁版本号
  nickname?: string // 昵称
  sex?: Sex // 性别
  dept_id?: number // 所属部门ID
  phone_number?: string | null // 手机号，null表示清空
  email?: string | null // 邮箱，null表示清空
  status?: Status // 账号状态
  role_ids?: number[] // 角色ID列表
}

/**
 * 更新用户信息请求体
 *
 * undefined 表示不更新
 * null 表示更新为空
 */
export interface UserInfoUpdateRequest {
  nickname?: string
  sex?: Sex
  phone_number?: string | null
  email?: string | null
  version: number
}

/**
 * 更新用户密码请求体
 */
export interface UserPasswordUpdateRequest {
  old_password: string
  new_password: string
  version: number
}

export interface UploadAvatarResponse {
  file_path: string
}

export interface UserQueryParams {
  username?: string
  nickname?: string
  sex?: Sex
  dept_id?: number
  phone_number?: string
  email?: string
  status?: number
}
