import type { JwtPayload } from '@/types/auth'

/**
 * 解码JWT载荷（base64url）
 *
 * 仅读取claims
 * token缺失或解码失败时返回undefined
 */
export const decodeJwtPayload = (token?: string): JwtPayload | undefined => {
  if (!token) {
    return undefined
  }
  const segments = token.split('.')
  if (segments.length !== 3) {
    return undefined
  }
  try {
    const base64 = segments[1].replace(/-/g, '+').replace(/_/g, '/')
    const padded = base64 + '='.repeat((4 - (base64.length % 4)) % 4)
    return JSON.parse(atob(padded)) as JwtPayload
  } catch {
    return undefined
  }
}
