import { mock } from './adapter'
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
                  name: '系统管理员',
                  quota_type: 1,
                  role_id: 1,
                  user_quota: 3,
                  relation_type: 2,
                  version: 0,
                  depts: [
                    { role_id: 1, dept_id: 7 },
                    { role_id: 1, dept_id: 8 }
                  ]
                },
                {
                  code: 'test',
                  description: 'test_test_test',
                  name: '测试角色',
                  quota_type: 2,
                  role_id: 2,
                  user_quota: 1,
                  relation_type: 0,
                  version: 0,
                  depts: []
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
 * 功能元数据
 */
const actionMeta: Record<number, { name: string; code: string; hdp: boolean }> =
  {
    1: { name: '浏览部门管理页面', code: 'dept:view', hdp: false },
    2: { name: '查询部门树', code: 'dept:query', hdp: true },
    3: { name: '新增部门', code: 'dept:create', hdp: true },
    4: { name: '排序部门', code: 'dept:sort', hdp: true },
    5: { name: '更新部门', code: 'dept:update', hdp: true },
    6: { name: '删除部门', code: 'dept:delete', hdp: true },
    7: { name: '浏览用户管理页面', code: 'user:view', hdp: false },
    8: { name: '查询用户', code: 'user:query', hdp: true },
    9: { name: '新增用户', code: 'user:create', hdp: true },
    10: { name: '更新用户', code: 'user:update', hdp: true },
    11: { name: '删除用户', code: 'user:delete', hdp: true },
    12: { name: '浏览角色管理页面', code: 'role:view', hdp: false },
    13: { name: '查询角色', code: 'role:query', hdp: false },
    14: { name: '新增角色', code: 'role:create', hdp: false },
    15: { name: '更新角色', code: 'role:update', hdp: false },
    16: { name: '删除角色', code: 'role:delete', hdp: false },
    17: { name: '浏览模块管理页面', code: 'module:view', hdp: false },
    18: { name: '查询模块树', code: 'module:query', hdp: false },
    19: { name: '新增模块', code: 'module:create', hdp: false },
    20: { name: '排序模块', code: 'module:sort', hdp: false },
    21: { name: '更新模块', code: 'module:update', hdp: false },
    22: { name: '删除模块', code: 'module:delete', hdp: false },
    23: { name: '分配功能权限', code: 'module:assign_actions', hdp: false },
    24: { name: '浏览菜单管理页面', code: 'menu:view', hdp: false },
    25: { name: '查询菜单树', code: 'menu:query', hdp: false },
    26: { name: '新增菜单', code: 'menu:create', hdp: false },
    27: { name: '排序菜单', code: 'menu:sort', hdp: false },
    28: { name: '更新菜单', code: 'menu:update', hdp: false },
    29: { name: '删除菜单', code: 'menu:delete', hdp: false },
    30: { name: '浏览权限分配页面', code: 'permission:view', hdp: false },
    31: { name: '分配权限', code: 'permission:update', hdp: false }
  }

/**
 * 角色授权数据
 * 结构：角色id -> 模块id -> [功能id, enabled, scope][]
 */
const rolePermissionSeed: Record<
  number,
  Record<number, [number, number, number][]>
> = {
  // 系统管理员：全部启用，scope=不限制
  1: {
    3: [
      [1, 1, 0],
      [2, 1, 0],
      [3, 1, 0],
      [4, 1, 0],
      [5, 1, 0],
      [6, 1, 0]
    ],
    4: [
      [7, 1, 0],
      [8, 1, 0],
      [9, 1, 0],
      [10, 1, 0],
      [11, 1, 0]
    ],
    6: [
      [12, 1, 0],
      [13, 1, 0],
      [14, 1, 0],
      [15, 1, 0],
      [16, 1, 0]
    ],
    7: [
      [30, 1, 0],
      [31, 1, 0]
    ],
    9: [
      [17, 1, 0],
      [18, 1, 0],
      [19, 1, 0],
      [20, 1, 0],
      [21, 1, 0],
      [22, 1, 0],
      [23, 1, 0]
    ],
    10: [
      [24, 1, 0],
      [25, 1, 0],
      [26, 1, 0],
      [27, 1, 0],
      [28, 1, 0],
      [29, 1, 0]
    ]
  },
  // 测试角色：只读类启用，dept:query/user:query 数据范围为本部门及子部门
  2: {
    3: [
      [1, 1, 0],
      [2, 1, 1],
      [3, 0, 0],
      [4, 0, 0],
      [5, 0, 0],
      [6, 0, 0]
    ],
    4: [
      [7, 1, 0],
      [8, 1, 1],
      [9, 0, 0],
      [10, 0, 0],
      [11, 0, 0]
    ],
    6: [
      [12, 0, 0],
      [13, 1, 0],
      [14, 0, 0],
      [15, 0, 0],
      [16, 0, 0]
    ],
    7: [
      [30, 1, 0],
      [31, 0, 0]
    ],
    9: [
      [17, 0, 0],
      [18, 1, 0],
      [19, 0, 0],
      [20, 0, 0],
      [21, 0, 0],
      [22, 0, 0],
      [23, 0, 0]
    ],
    10: [
      [24, 1, 0],
      [25, 1, 0],
      [26, 0, 0],
      [27, 0, 0],
      [28, 1, 0],
      [29, 0, 0]
    ]
  }
}

/**
 * 获取角色权限配置mock
 * 按 role_id + module_id 返回，未配置的模块返回空列表
 */
if (mockConfig.role.get_permission_list) {
  mock
    .onGet(/\/role\/\d+\/permission/)
    .reply(
      (
        config: AxiosRequestConfig
      ): [number, ResponseBody<PermissionConfig[]>] => {
        console.log(config)
        const roleId = Number(
          /\/role\/(\d+)\/permission/.exec(config.url ?? '')?.[1]
        )
        const moduleId = Number(
          (config.params as { module_id?: string | number } | undefined)
            ?.module_id
        )
        const seed = rolePermissionSeed[roleId]?.[moduleId] ?? []
        const data: PermissionConfig[] = seed.map(
          ([actionId, enabled, scope]) => ({
            action_id: actionId,
            name: actionMeta[actionId].name,
            code: actionMeta[actionId].code,
            has_data_permission: actionMeta[actionId].hdp,
            enabled: enabled === 1,
            scope: scope as PermissionScope
          })
        )
        return [200, { data }]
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
