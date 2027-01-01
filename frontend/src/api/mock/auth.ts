import { mock } from './adapter'
import { Random } from 'mockjs'
import axios from 'axios'
import MockAdapter from 'axios-mock-adapter'
import type { ResponseBody } from '@/types/common'
import type { LoginResponse } from '@/types/auth'
import mockConfig from './mock.config.json'
import type { AxiosRequestConfig } from 'axios'

/**
 * 构造mock JWT：按钮级权限过滤需解码payload中的permissions，
 * 签名部分仅为占位（前端不验签）
 */
const mockAccessToken = (() => {
  const encode = (obj: object) =>
    btoa(JSON.stringify(obj))
      .replace(/\+/g, '-')
      .replace(/\//g, '_')
      .replace(/=+$/, '')
  return [
    encode({ alg: 'HS256', typ: 'JWT' }),
    encode({
      user_id: 1,
      roles: ['admin'],
      permissions: {
        '0': [
          'dept:view',
          'dept:query',
          'dept:create',
          'dept:sort',
          'dept:update',
          'dept:delete',
          'user:view',
          'user:query',
          'user:create',
          'user:update',
          'user:delete',
          'role:view',
          'role:query',
          'role:create',
          'role:update',
          'role:delete',
          'permission:view',
          'permission:update',
          'module:view',
          'module:query',
          'module:create',
          'module:sort',
          'module:update',
          'module:delete',
          'module:assign_actions',
          'menu:view',
          'menu:query',
          'menu:create',
          'menu:sort',
          'menu:update',
          'menu:delete'
        ]
      }
    }),
    'mock-signature'
  ].join('.')
})()

/**
 * 登录接口mock
 */
if (mockConfig.auth.login) {
  mock
    .onPost('/login')
    .reply(
      (config: AxiosRequestConfig): [number, ResponseBody<LoginResponse>] => {
        console.log(config)
        const body = config.data as string | undefined
        if (body === undefined || body.length === 0) {
          return [401, { code: -1, error: '用户名或密码错误' }]
        }
        const { username, password } = JSON.parse(body) as {
          username: string
          password: string
        }
        const normalized = username?.trim().toLowerCase()
        if (normalized !== 'admin123' || password !== '123456') {
          return [401, { code: -1, error: '用户名或密码错误' }]
        }
        return [
          200,
          {
            data: {
              access_token: mockAccessToken,
              user_info: {
                user_id: 1,
                username: 'admin123',
                nickname: '超级管理员',
                avatar: Random.image('150x150', '#888', '#FFF', 'avatar'),
                sex: 1,
                deparemnt_id: 1,
                roles_id: [1],
                phone_number: '13388886666',
                email: 'admin123@dr-admin.com',
                status: 'normal',
                version: 0
              },
              menu_list: [
                {
                  menu_id: 1,
                  icon: 'ion:settings-sharp',
                  name: '系统管理',
                  type: 0,
                  sort_num: 0,
                  version: 0,
                  children: [
                    {
                      menu_id: 2,
                      icon: 'ion:settings-sharp',
                      name: '组织架构',
                      type: 0,
                      sort_num: 0,
                      version: 0,
                      children: [
                        {
                          menu_id: 5,
                          path: '/sys/org/dept',
                          icon: 'mingcute:department-fill',
                          name: '部门管理',
                          component: '/sys/org/Dept',
                          type: 1,
                          sort_num: 0,
                          version: 0
                        },
                        {
                          menu_id: 6,
                          path: '/sys/org/user',
                          icon: 'ri:user-fill',
                          name: '用户管理',
                          component: '/sys/org/User',
                          type: 1,
                          sort_num: 1,
                          version: 0
                        }
                      ]
                    },
                    {
                      menu_id: 3,
                      icon: 'ion:settings-sharp',
                      name: '权限管理',
                      type: 0,
                      sort_num: 1,
                      version: 0,
                      children: [
                        {
                          menu_id: 7,
                          path: '/sys/authorization/role',
                          icon: 'fa6-solid:user-gear',
                          name: '角色管理',
                          component: '/sys/authorization/Role',
                          type: 1,
                          sort_num: 0,
                          version: 0
                        },
                        {
                          menu_id: 8,
                          path: '/sys/authorization/permission',
                          icon: 'ix:user-key',
                          name: '权限分配',
                          component: '/sys/authorization/Permission',
                          type: 1,
                          action_id: 30,
                          sort_num: 1,
                          version: 0
                        }
                      ]
                    },
                    {
                      menu_id: 4,
                      icon: 'ion:settings-sharp',
                      name: '资源管理',
                      type: 0,
                      sort_num: 2,
                      version: 0,
                      children: [
                        {
                          menu_id: 9,
                          path: '/sys/resources/module',
                          icon: 'tdesign:module-filled',
                          name: '模块管理',
                          component: '/sys/resources/Module',
                          type: 1,
                          action_id: 17,
                          sort_num: 0,
                          version: 0
                        },
                        {
                          menu_id: 10,
                          path: '/sys/resources/menu',
                          icon: 'fluent-mdl2:context-menu',
                          name: '菜单管理',
                          component: '/sys/resources/Menu',
                          type: 1,
                          action_id: 24,
                          sort_num: 1,
                          version: 0
                        }
                      ]
                    }
                  ]
                },
                {
                  menu_id: 11,
                  path: 'https://github.com/tanglong3bf/DrogonAdmin',
                  icon: 'octicon:mark-github-24',
                  name: '源码地址',
                  type: 2,
                  sort_num: 1,
                  version: 0
                }
              ]
            }
          }
        ]
      }
    )
}

/**
 * 刷新access token接口mock
 */
if (mockConfig.auth.refresh) {
  mock.onPost('/refresh').reply(200, {
    data: { access_token: mockAccessToken }
  })
}

/**
 * 退出登录接口mock
 */
if (mockConfig.auth.logout) {
  mock.onPost('/logout').reply(204)
}

/**
 * 验证码接口mock
 *
 * Login.vue 用全局 axios 实例拉验证码，不经过 request 实例，
 * 需在全局 axios 上另挂adapter
 */
if (mockConfig.auth.captcha) {
  const bareMock = new MockAdapter(axios, { onNoMatch: 'passthrough' })
  bareMock.onGet(/\/captcha$/).reply(() => {
    const canvas = document.createElement('canvas')
    canvas.width = 120
    canvas.height = 40
    const ctx = canvas.getContext('2d')
    if (ctx !== null) {
      ctx.fillStyle = '#f0f2f5'
      ctx.fillRect(0, 0, canvas.width, canvas.height)
      ctx.fillStyle = '#606266'
      ctx.font = 'bold 24px monospace'
      ctx.fillText(Random.string(4), 25, 28)
    }
    const base64 = canvas.toDataURL('image/png').split(',')[1] ?? ''
    const blob = new Blob(
      [Uint8Array.from(atob(base64), char => char.charCodeAt(0))],
      { type: 'image/png' }
    )
    return [200, blob, { 'x-captcha-id': Random.guid() }]
  })
}
