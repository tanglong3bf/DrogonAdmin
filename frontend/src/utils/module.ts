import type { Module } from '@/types/module'

/**
 * 扁平化模块树，返回模块及其层级路径名
 */
export const flattenModuleTree = (
  modules: Module[],
  parentPath: string[] = []
): Array<{ module: Module; pathName: string }> =>
  modules.flatMap(module => {
    const path = [...parentPath, module.name]
    return [
      { module, pathName: path.join(' / ') },
      ...flattenModuleTree(module.children ?? [], path)
    ]
  })
