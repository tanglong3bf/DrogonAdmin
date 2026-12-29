<script lang="ts" setup>
import { onMounted, ref, watch } from 'vue'
import Header from './components/Header.vue'
import Aside from './components/Aside.vue'
import { useRouter } from 'vue-router/dist/vue-router.mjs'
import { useCommonStore } from '@/stores/common'
import { syncRoutes } from '@/router/dynamic'

const menuExpand = ref(true)

const router = useRouter()
const commonStore = useCommonStore()

onMounted(() => syncRoutes(router))

watch(
  () => commonStore.menuList,
  () => syncRoutes(router),
  { deep: true }
)
</script>

<template>
  <el-container class="layout-container">
    <el-aside :width="menuExpand ? '220px' : '80px'">
      <Aside :menu-expand="menuExpand" />
    </el-aside>
    <el-container>
      <el-header height="104px">
        <Header
          :menu-expand="menuExpand"
          @toggle-menu="menuExpand = !menuExpand"
        />
      </el-header>
      <el-main>
        <router-view />
      </el-main>
    </el-container>
  </el-container>
</template>

<style lang="scss" scoped>
.layout-container {
  width: 100%;
  height: 100%;
  .el-aside {
    border-right: 1px solid #dbdfe999;
    transition-duration: 0.3s;
  }
  .el-main {
    padding-top: 0;
  }
  .el-header,
  .el-main {
    background-color: #fafafa;
  }
}
</style>
