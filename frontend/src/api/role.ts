import request, { validateResponse } from '@/utils/request'
import type {
  PermissionConfig,
  Role,
  RoleFormData,
  RoleOption,
  RoleQueryParams
} from '@/types/role'
import { PaginatedResponse } from '@/types/common'
import {
  isPaginatedResponse,
  isPermissionConfigList,
  isRole
} from '@/types/guard'

/**
 * 获取角色列表
 */
export const getRoleList = (queryParams: RoleQueryParams) => {
  return validateResponse<PaginatedResponse<Role>>(
    request.get('/role', { params: queryParams }),
    isPaginatedResponse(isRole)
  )
}

/**
 * 新增一个角色
 */
export const newRole = (data: RoleFormData) => {
  return request.post('/role', {
    code: data.code,
    name: data.name,
    description: data.description?.trim() || undefined,
    quota_type: data.quota_type,
    user_quota: data.quota_type !== 0 ? data.user_quota : undefined,
    relation_type: data.relation_type,
    dept_ids: data.relation_type !== 0 ? data.dept_ids : undefined
  })
}

/**
 * 更新角色
 */
export const updateRole = (role_id: number, role: RoleFormData) => {
  return request.patch(`/role/${role_id}`, { ...role, role_id: undefined })
}

/**
 * 删除角色
 */
export const deleteRole = (role_id: number, version: number) => {
  return request.delete(`/role/${role_id}`, { params: { version } })
}

/**
 * 获取指定部门可以使用的角色列表
 */
export const getAssignableRoles = (dept_id?: number): Promise<RoleOption[]> => {
  return request.get('/role/assignable', { params: { dept_id } })
}

/**
 * 获取指定角色在指定模块下的功能权限配置
 */
export const getPermissionList = (role_id: number, module_id: number) => {
  return validateResponse<PermissionConfig[]>(
    request.get(`/role/${role_id}/permission`, { params: { module_id } }),
    isPermissionConfigList
  )
}

/**
 * 保存指定角色在指定模块下的功能权限配置
 */
export const updatePermissionList = (
  role_id: number,
  module_id: number,
  version: number,
  permissions: PermissionConfig[]
) => {
  return request.put(
    `/role/${role_id}/permission`,
    {
      version,
      permissions: permissions.map(({ action_id, enabled, scope }) => ({
        action_id,
        enabled,
        scope
      }))
    },
    { params: { module_id } }
  )
}
