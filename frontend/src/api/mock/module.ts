import { mock } from './adapter'
import mockConfig from './mock.config.json'
import type { AxiosRequestConfig } from 'axios'
import { ResponseBody } from '@/types/common'
import type { Module } from '@/types/module'

const actions = [
  [],
  [],
  [],
  [
    {
      action_id: 1,
      code: 'dept:view',
      has_data_permission: false,
      module_id: 3,
      name: '浏览部门管理页面',
      sort_num: 0,
      version: 0
    },
    {
      action_id: 2,
      code: 'dept:query',
      has_data_permission: true,
      module_id: 3,
      name: '查询部门树',
      sort_num: 1,
      version: 0
    },
    {
      action_id: 3,
      code: 'dept:create',
      has_data_permission: true,
      module_id: 3,
      name: '新增部门',
      sort_num: 2,
      version: 0
    },
    {
      action_id: 4,
      code: 'dept:sort',
      has_data_permission: true,
      module_id: 3,
      name: '排序部门',
      sort_num: 3,
      version: 0
    },
    {
      action_id: 5,
      code: 'dept:update',
      has_data_permission: true,
      module_id: 3,
      name: '更新部门',
      sort_num: 4,
      version: 0
    },
    {
      action_id: 6,
      code: 'dept:delete',
      has_data_permission: true,
      module_id: 3,
      name: '删除部门',
      sort_num: 5,
      version: 0
    }
  ],
  [
    {
      action_id: 7,
      code: 'user:view',
      has_data_permission: false,
      module_id: 4,
      name: '浏览用户管理页面',
      sort_num: 0,
      version: 0
    },
    {
      action_id: 8,
      code: 'user:query',
      has_data_permission: true,
      module_id: 4,
      name: '查询用户',
      sort_num: 1,
      version: 0
    },
    {
      action_id: 9,
      code: 'user:create',
      has_data_permission: true,
      module_id: 4,
      name: '新增用户',
      sort_num: 2,
      version: 0
    },
    {
      action_id: 10,
      code: 'user:update',
      has_data_permission: true,
      module_id: 4,
      name: '更新用户',
      sort_num: 3,
      version: 0
    },
    {
      action_id: 11,
      code: 'user:delete',
      has_data_permission: true,
      module_id: 4,
      name: '删除用户',
      sort_num: 4,
      version: 0
    }
  ],
  [],
  [
    {
      action_id: 12,
      code: 'role:view',
      has_data_permission: false,
      module_id: 6,
      name: '浏览角色管理页面',
      sort_num: 0,
      version: 0
    },
    {
      action_id: 13,
      code: 'role:query',
      has_data_permission: false,
      module_id: 6,
      name: '查询角色',
      sort_num: 1,
      version: 0
    },
    {
      action_id: 14,
      code: 'role:create',
      has_data_permission: false,
      module_id: 6,
      name: '新增角色',
      sort_num: 2,
      version: 0
    },
    {
      action_id: 15,
      code: 'role:update',
      has_data_permission: false,
      module_id: 6,
      name: '更新角色',
      sort_num: 3,
      version: 0
    },
    {
      action_id: 16,
      code: 'role:delete',
      has_data_permission: false,
      module_id: 6,
      name: '删除角色',
      sort_num: 4,
      version: 0
    }
  ],
  [
    {
      action_id: 30,
      code: 'permission:view',
      has_data_permission: false,
      module_id: 7,
      name: '浏览权限分配页面',
      sort_num: 0,
      version: 0
    },
    {
      action_id: 31,
      code: 'permission:update',
      has_data_permission: false,
      module_id: 7,
      name: '分配权限',
      sort_num: 1,
      version: 0
    }
  ],
  [],
  [
    {
      action_id: 17,
      code: 'module:view',
      has_data_permission: false,
      module_id: 9,
      name: '浏览模块管理页面',
      sort_num: 0,
      version: 0
    },
    {
      action_id: 18,
      code: 'module:query',
      has_data_permission: false,
      module_id: 9,
      name: '查询模块树',
      sort_num: 1,
      version: 0
    },
    {
      action_id: 19,
      code: 'module:create',
      has_data_permission: false,
      module_id: 9,
      name: '新增模块',
      sort_num: 2,
      version: 0
    },
    {
      action_id: 20,
      code: 'module:sort',
      has_data_permission: false,
      module_id: 9,
      name: '排序模块',
      sort_num: 3,
      version: 0
    },
    {
      action_id: 21,
      code: 'module:update',
      has_data_permission: false,
      module_id: 9,
      name: '更新模块',
      sort_num: 4,
      version: 0
    },
    {
      action_id: 22,
      code: 'module:delete',
      has_data_permission: false,
      module_id: 9,
      name: '删除模块',
      sort_num: 5,
      version: 0
    },
    {
      action_id: 23,
      code: 'module:assign_actions',
      has_data_permission: false,
      module_id: 9,
      name: '分配功能权限',
      sort_num: 6,
      version: 0
    }
  ],
  [
    {
      action_id: 24,
      code: 'menu:view',
      has_data_permission: false,
      module_id: 10,
      name: '浏览菜单管理页面',
      sort_num: 0,
      version: 0
    },
    {
      action_id: 25,
      code: 'menu:query',
      has_data_permission: false,
      module_id: 10,
      name: '查询菜单树',
      sort_num: 1,
      version: 0
    },
    {
      action_id: 26,
      code: 'menu:create',
      has_data_permission: false,
      module_id: 10,
      name: '新增菜单',
      sort_num: 2,
      version: 0
    },
    {
      action_id: 27,
      code: 'menu:sort',
      has_data_permission: false,
      module_id: 10,
      name: '排序菜单',
      sort_num: 3,
      version: 0
    },
    {
      action_id: 28,
      code: 'menu:update',
      has_data_permission: false,
      module_id: 10,
      name: '更新菜单',
      sort_num: 4,
      version: 0
    },
    {
      action_id: 29,
      code: 'menu:delete',
      has_data_permission: false,
      module_id: 10,
      name: '删除菜单',
      sort_num: 5,
      version: 0
    }
  ]
]

const actionPriority = [
  [],
  [],
  [],
  [
    {
      high_id: 2,
      low_id: 3
    },
    {
      high_id: 2,
      low_id: 4
    },
    {
      high_id: 2,
      low_id: 5
    },
    {
      high_id: 5,
      low_id: 6
    }
  ],
  [
    {
      high_id: 7,
      low_id: 8
    },
    {
      high_id: 8,
      low_id: 9
    },
    {
      high_id: 8,
      low_id: 10
    },
    {
      high_id: 10,
      low_id: 11
    }
  ],
  [],
  [
    {
      high_id: 12,
      low_id: 13
    },
    {
      high_id: 13,
      low_id: 14
    },
    {
      high_id: 13,
      low_id: 15
    },
    {
      high_id: 15,
      low_id: 16
    }
  ],
  [
    {
      high_id: 30,
      low_id: 31
    }
  ],
  [],
  [
    {
      high_id: 18,
      low_id: 19
    },
    {
      high_id: 18,
      low_id: 20
    },
    {
      high_id: 18,
      low_id: 21
    },
    {
      high_id: 21,
      low_id: 22
    },
    {
      high_id: 18,
      low_id: 23
    }
  ],
  [
    {
      high_id: 25,
      low_id: 26
    },
    {
      high_id: 25,
      low_id: 27
    },
    {
      high_id: 25,
      low_id: 28
    },
    {
      high_id: 28,
      low_id: 29
    }
  ]
]

/**
 * 获取模块树接口mock
 */
if (mockConfig.module.get_module_tree) {
  mock
    .onGet('/module/tree')
    .reply((config: AxiosRequestConfig): [number, ResponseBody<Module[]>?] => {
      console.log(config)
      return [
        200,
        {
          data: [
            {
              children: [
                {
                  children: [
                    {
                      actions: actions[3],
                      priorities: actionPriority[3],
                      module_id: 3,
                      name: '部门管理',
                      parent_id: 2,
                      sort_num: 0,
                      version: 0
                    },
                    {
                      actions: actions[4],
                      priorities: actionPriority[4],
                      dependency_action_ids: [2],
                      dependency_priorities: [{ high_id: 2, low_id: 8 }],
                      module_id: 4,
                      name: '用户管理',
                      parent_id: 2,
                      sort_num: 1,
                      version: 0
                    }
                  ],
                  module_id: 2,
                  name: '组织架构',
                  parent_id: 1,
                  sort_num: 0,
                  version: 0
                },
                {
                  children: [
                    {
                      actions: actions[6],
                      priorities: actionPriority[6],
                      module_id: 6,
                      name: '角色管理',
                      parent_id: 5,
                      sort_num: 0,
                      version: 0
                    },
                    {
                      actions: actions[7],
                      priorities: actionPriority[7],
                      dependency_action_ids: [13, 18],
                      dependency_priorities: [
                        { high_id: 13, low_id: 30 },
                        { high_id: 18, low_id: 30 }
                      ],
                      module_id: 7,
                      name: '权限分配',
                      parent_id: 5,
                      sort_num: 1,
                      version: 0
                    }
                  ],
                  module_id: 5,
                  name: '权限管理',
                  parent_id: 1,
                  sort_num: 1,
                  version: 0
                },
                {
                  children: [
                    {
                      actions: actions[9],
                      priorities: actionPriority[9],
                      module_id: 9,
                      name: '模块管理',
                      parent_id: 8,
                      sort_num: 0,
                      version: 0
                    },
                    {
                      actions: actions[10],
                      priorities: actionPriority[10],
                      module_id: 10,
                      name: '菜单管理',
                      parent_id: 8,
                      sort_num: 1,
                      version: 0
                    }
                  ],
                  module_id: 8,
                  name: '资源管理',
                  parent_id: 1,
                  sort_num: 2,
                  version: 0
                }
              ],
              module_id: 1,
              name: '系统管理',
              sort_num: 0,
              version: 0
            }
          ]
        }
      ]
    })
}

/**
 * 新增模块接口mock
 */
if (mockConfig.module.new_module) {
  mock.onPost('/module').reply((config: AxiosRequestConfig): [number] => {
    console.log(config)
    return [201]
  })
}

/**
 * 更新模块接口mock
 */
if (mockConfig.module.update_module) {
  mock
    .onPatch(/^\/module\/[1-9]\d*$/)
    .reply((config: AxiosRequestConfig): [number] => {
      console.log(config)
      return [204]
    })
}

/**
 * 删除模块接口mock
 */
if (mockConfig.module.delete_module) {
  mock
    .onDelete(/^\/module\/[1-9]\d*$/)
    .reply((config: AxiosRequestConfig): [number] => {
      console.log(config)
      return [204]
    })
}

/**
 * 排序模块接口mock
 */
if (mockConfig.module.sort_module) {
  mock.onPost('/module/sort').reply((config: AxiosRequestConfig): [number] => {
    console.log(config)
    return [204]
  })
}

/**
 * 分配功能接口mock
 */
if (mockConfig.module.assign_actions) {
  mock
    .onPut(/^\/module\/[1-9]\d*\/actions$/)
    .reply((config: AxiosRequestConfig): [number] => {
      console.log(config)
      return [204]
    })
}
