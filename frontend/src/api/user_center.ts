import { isUploadAvatarResponse } from '@/types/guard'
import type {
  UploadAvatarResponse,
  UserInfoUpdateRequest,
  UserPasswordUpdateRequest
} from '@/types/user'
import type { UserInfo } from '@/types/auth'
import request, { validateResponse } from '@/utils/request'

/**
 * 用户修改自己的基础信息
 */
export const updateUserBasicInfo = (
  userInfoUpdateRequest: UserInfoUpdateRequest
): Promise<undefined> => {
  return request.patch('/user_center/basic_info', {
    ...userInfoUpdateRequest
  })
}

/**
 * 更新用户密码接口
 */
export const changePassword = (
  userPasswordUpdateRequest: UserPasswordUpdateRequest
): Promise<undefined> => {
  return request.patch('/user_center/change_password', {
    ...userPasswordUpdateRequest
  })
}

/**
 * 上传用户头像
 */
export const uploadAvatar = (file: File, version: number) => {
  const formData = new FormData()
  formData.append('avatar', file)
  return validateResponse<UploadAvatarResponse>(
    request.post('/user_center/upload_avatar', formData, {
      params: { version },
      headers: { 'Content-Type': 'multipart/form-data' }
    }),
    isUploadAvatarResponse
  )
}

/**
 * 获取当前登录用户完整信息
 */
export const getCurrentUser = (): Promise<UserInfo> => {
  return request.get('/user_center/me')
}
