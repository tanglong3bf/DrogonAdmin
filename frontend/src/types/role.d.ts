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
  description?: string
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

/**
 * 新增角色参数
 */
export interface NewRoleData {
  name: string // 角色名称
  code: string // 角色代码
  description?: string | null // 描述
  quota_type: QuotaType // 用户配额类型
  user_quota?: number | null // 配额数（quota_type 受限时必填）
  relation_type: RelationType // 部门关联类型
  dept_ids?: number[] | null // 关联部门ID列表（relation_type 非自由关联时必填）
}

/**
 * 更新角色参数
 *
 * undefined 表示不更新
 * null 表示清空
 */
export interface UpdateRoleData {
  version: number // 乐观锁版本号
  name?: string // 角色名称
  code?: string // 角色代码
  description?: string | null // 描述
  quota_type?: QuotaType // 用户配额类型
  user_quota?: number | null // 配额数
  relation_type?: RelationType // 部门关联类型
  dept_ids?: number[] | null // 关联部门ID列表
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
