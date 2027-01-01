import MockAdapter from 'axios-mock-adapter'
import instance from '@/utils/request'

/**
 * MockAdapter 实例独立创建：request.ts 不再引用 axios-mock-adapter，
 * 生产构建经 main.ts 的 DEV 条件动态导入即可整体剥离 mock 依赖；
 * 各 mock 模块从这里取实例，避免与 index.ts 形成循环依赖
 */
export const mock = new MockAdapter(instance)
