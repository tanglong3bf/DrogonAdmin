import { Random } from 'mockjs'
import { mock } from '@/utils/request'
import mockConfig from './mock.config.json'
import type { AxiosRequestConfig } from 'axios'
import { ResponseBody } from '@/types/common'
import { UploadAvatarResponse } from '@/types/user'

/**
 * 更新用户基础信息mock
 */
if (mockConfig.user_center.update_basic_info) {
  mock
    .onPatch('/user_center/basic_info')
    .reply((config: AxiosRequestConfig): [number, ResponseBody<unknown>?] => {
      console.log(config)
      const body = config.data as string | undefined
      if (body === undefined || body.length === 0) {
        return [400, { code: -1, error: '请求体缺少要修改的数据' }]
      }
      const { nickname, sex, phone_number, email } = JSON.parse(body) as {
        nickname?: unknown
        sex?: unknown
        phone_number?: unknown
        email?: unknown
      }
      if (
        nickname === undefined &&
        sex === undefined &&
        phone_number === undefined &&
        email === undefined
      ) {
        return [400, { code: -1, error: '请求体缺少要修改的数据' }]
      }
      return [204]
    })
}

/**
 * 更新用户密码mock
 */
if (mockConfig.user_center.change_password) {
  mock
    .onPatch('/user_center/change_password')
    .reply((config: AxiosRequestConfig): [number, ResponseBody<unknown>?] => {
      console.log(config)
      const body = config.data as string | undefined
      if (body === undefined || body.length === 0) {
        return [400, { code: -1, error: '请求体缺少参数' }]
      }
      const { oldPassword, newPassword } = JSON.parse(body) as {
        oldPassword?: unknown
        newPassword?: unknown
      }
      if (oldPassword === undefined || newPassword === undefined) {
        return [400, { code: -1, error: '请求体缺少必备参数' }]
      }
      return [204]
    })
}

let times = 0
/**
 * 上传用户头像mock
 */
if (mockConfig.user_center.upload_avatar) {
  mock
    .onPost('/user_center/upload_avatar')
    .reply(
      (
        config: AxiosRequestConfig
      ): [number, ResponseBody<UploadAvatarResponse>] => {
        console.log(config)
        return [
          200,
          {
            data: {
              file_path: Random.image(
                '150x150',
                '#888',
                '#FFF',
                `avatar ${times++}`
              )
            }
          }
        ]
      }
    )
}
