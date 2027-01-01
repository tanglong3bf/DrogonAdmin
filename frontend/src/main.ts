import './assets/common.scss'
import 'element-plus/dist/index.css'
import { createApp } from 'vue'
import { createPinia } from 'pinia'
import piniaPluginPersistedstate from 'pinia-plugin-persistedstate'

import App from './App.vue'
import router from './router'

// 注册本地图标集合，避免运行时访问远程图标服务
import './plugins/iconify'

// 按钮级权限指令
import { permission } from './plugins/permission'

// 引入element-plus的图标
import * as ElementPlusIconsVue from '@element-plus/icons-vue'

const app = createApp(App)

// 注册所有的element-plus的图标
for (const [key, component] of Object.entries(ElementPlusIconsVue)) {
  app.component(key, component)
}

// pinia
const pinia = createPinia()
// pinia持久化存储
pinia.use(piniaPluginPersistedstate)
app.use(pinia)

// 按钮级权限指令（内部用到pinia）
app.directive('permission', permission)

// mock 仅开发环境加载（内部用到pinia，须在 app.use(pinia) 之后）：
// 生产构建此条件为 false，动态导入被摇掉，产物不含 mock 依赖，只连真实后端
if (import.meta.env.DEV) {
  await import('./api/mock')
}

// 路由
app.use(router)

app.mount('#app')
