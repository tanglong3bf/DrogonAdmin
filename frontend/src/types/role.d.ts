import type { PermissionScope, QuotaType, RelationType } from './enums'

export interface RoleDept {
  role_id: number
  dept_id: number
}

/**
 * 角色
 */
export interface Role {
  role_id: number
  name: string
  code: string
  description: string
  quota_type: QuotaType
  user_quota?: number
  relation_type: RelationType
  version: number
  depts?: RoleDept[]
}

/**
 * 角色查询参数
 */
export interface RoleQueryParams {
  name: string
  dept_id?: number
}

/**
 * 新增/更新角色参数
 */
export interface RoleFormData {
  role_id?: number
  name?: string
  code?: string
  description?: string | null
  quota_type?: QuotaType
  user_quota?: number | null
  relation_type?: RelationType
  version?: number
  dept_ids?: number[] | null
}

export interface RoleOption {
  role_id: number
  name: string
  version: number
}

/**
 * 角色在指定模块下的功能权限配置
 */
export interface PermissionConfig {
  action_id: number
  name: string
  code: string
  has_data_permission: boolean
  enabled: boolean
  scope: PermissionScope
}
