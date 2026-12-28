/// <reference types="vite/client" />

interface ImportMetaEnv {
  readonly VITE_API_BASE_URL?: string
  readonly VITE_IMG_BASE_URL?: string
}

interface ImportMeta {
  readonly env: ImportMetaEnv
}

// 供 ESLint 的原生 tsc 解析 SFC 导入（vue-tsc 自带 .vue 类型，不受影响）
declare module '*.vue' {
  import type { DefineComponent } from 'vue'
  const component: DefineComponent<object, object, unknown>
  export default component
}
