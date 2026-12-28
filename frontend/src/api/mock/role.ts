import { mock } from '@/utils/request'
import mockConfig from './mock.config.json'
import type { AxiosRequestConfig } from 'axios'
import { PaginatedResponse, ResponseBody } from '@/types/common'
import type { PermissionConfig, Role } from '@/types/role'
import { PermissionScope } from '@/types/enums'

/**
 * 获取角色列表mock
 */
if (mockConfig.role.get_role_list) {
  mock
    .onGet('/role')
    .reply(
      (
        config: AxiosRequestConfig
      ): [number, ResponseBody<PaginatedResponse<Role>>] => {
        console.log(config)
        return [
          200,
          {
            data: {
              page: 1,
              page_size: 10,
              total: 2,
              list: [
                {
                  code: 'admin',
                  description: 'aaa',
                  name: '系统管理员',
                  quota_type: 1,
                  role_id: 1,
                  user_quota: 3,
                  relation_type: 1,
                  version: 0,
                  depts: [
                    { role_id: 1, dept_id: 1 },
                    { role_id: 1, dept_id: 7 }
                  ]
                },
                {
                  code: 'test_role',
                  description: 'testtesttest',
                  name: '测试角色',
                  quota_type: 2,
                  role_id: 2,
                  user_quota: 3,
                  relation_type: 0,
                  version: 0
                },
                {
                  code: 'test_role222',
                  description: 'testtesttest222',
                  name: '测试角色222',
                  quota_type: 2,
                  role_id: 3,
                  user_quota: 3,
                  relation_type: 2,
                  version: 0,
                  depts: [
                    { role_id: 3, dept_id: 4 },
                    { role_id: 3, dept_id: 5 },
                    { role_id: 3, dept_id: 6 }
                  ]
                }
              ]
            }
          }
        ]
      }
    )
}

if (mockConfig.role.new_role) {
  mock.onPost('/role').reply((config: AxiosRequestConfig): [number] => {
    console.log(config)
    return [201]
  })
}

if (mockConfig.role.update_role) {
  mock
    .onPatch(/^\/role\/[1-9]\d*$/)
    .reply((config: AxiosRequestConfig): [number] => {
      console.log(config)
      return [204]
    })
}

if (mockConfig.role.delete_role) {
  mock
    .onDelete(/^\/role\/[1-9]\d*$/)
    .reply((config: AxiosRequestConfig): [number] => {
      console.log(config)
      return [204]
    })
}

if (mockConfig.role.get_role_option) {
  mock
    .onGet(/^\/role\/assignable(\?dept_id=([1-9]\d*)?)?/)
    .reply((config: AxiosRequestConfig): [number, ResponseBody<unknown>] => {
      console.log(config)
      return [
        200,
        {
          data: [
            {
              role_id: 1,
              name: '系统管理员',
              version: 0
            },
            {
              role_id: 2,
              name: '测试角色',
              version: 0
            }
          ]
        }
      ]
    })
}

/**
 * 获取角色权限配置mock
 * 按 module_id 返回，未配置的模块返回空列表
 */
if (mockConfig.role.get_permission_list) {
  const permissionMap: Record<number, PermissionConfig[]> = {
    // 部门管理（module_id = 3）
    3: [
      {
        action_id: 1,
        name: '浏览部门管理页面',
        code: 'dept:view',
        has_data_permission: false,
        enabled: true,
        scope: PermissionScope.All
      },
      {
        action_id: 2,
        name: '查询部门树',
        code: 'dept:query',
        has_data_permission: true,
        enabled: true,
        scope: PermissionScope.All
      },
      {
        action_id: 3,
        name: '新增部门',
        code: 'dept:create',
        has_data_permission: true,
        enabled: true,
        scope: PermissionScope.All
      },
      {
        action_id: 4,
        name: '排序部门',
        code: 'dept:sort',
        has_data_permission: true,
        enabled: true,
        scope: PermissionScope.All
      },
      {
        action_id: 5,
        name: '更新部门',
        code: 'dept:update',
        has_data_permission: true,
        enabled: true,
        scope: PermissionScope.All
      },
      {
        action_id: 6,
        name: '删除部门',
        code: 'dept:delete',
        has_data_permission: true,
        enabled: true,
        scope: PermissionScope.All
      }
    ]
  }

  mock
    .onGet(/\/role\/\d+\/permission/)
    .reply(
      (
        config: AxiosRequestConfig
      ): [number, ResponseBody<PermissionConfig[]>] => {
        console.log(config)
        const moduleId = Number(
          (config.params as { module_id?: string | number } | undefined)
            ?.module_id
        )
        return [200, { data: permissionMap[moduleId] ?? [] }]
      }
    )
}

/**
 * 保存角色权限配置mock
 */
if (mockConfig.role.update_permission_list) {
  mock
    .onPut(/\/role\/\d+\/permission/)
    .reply((config: AxiosRequestConfig): [number] => {
      console.log(config)
      return [204]
    })
}
