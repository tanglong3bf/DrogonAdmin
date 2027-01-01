# DrogonAdmin

基于 [Drogon 框架](https://github.com/drogonframework/drogon)和 Vue 3
技术栈搭建的通用后台管理系统，部门 / 用户 / 角色 / 模块 / 菜单全套 CRUD。

[![backend](https://github.com/tanglong3bf/DrogonAdmin/actions/workflows/backend.yml/badge.svg)](https://github.com/tanglong3bf/DrogonAdmin/actions/workflows/backend.yml)
[![frontend](https://github.com/tanglong3bf/DrogonAdmin/actions/workflows/frontend.yml/badge.svg)](https://github.com/tanglong3bf/DrogonAdmin/actions/workflows/frontend.yml)
![version](https://img.shields.io/badge/version-0.9.0-blue?logo=semver&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=c%2B%2B&logoColor=white)
![Drogon](https://img.shields.io/badge/Drogon-1.9.11-success)
![Vue](https://img.shields.io/badge/Vue-3.5-4FC08D?logo=vue.js&logoColor=white)
![Element Plus](https://img.shields.io/badge/Element%20Plus-2.13-409EFF?logo=element&logoColor=white)
![PostgreSQL](https://img.shields.io/badge/PostgreSQL-18-4169E1?logo=postgresql&logoColor=white)
![Redis](https://img.shields.io/badge/Redis-8.6-DC382D?logo=redis&logoColor=white)
![tests](https://img.shields.io/badge/pytest-699%20passing-2ea44f?logo=pytest&logoColor=white)
![license](https://img.shields.io/badge/license-MIT-green?logo=opensourceinitiative&logoColor=white)
![PRs](https://img.shields.io/badge/PRs-welcome-brightgreen)

> **项目状态**：当前处于 **v0.9.0** 阶段，API 与表结构仍在演进中（尚未发布 v1.0）。

## 功能特性

- **组织架构**：部门树（树形 CRUD + 排序 + 乐观锁）、用户管理
- **资源管理**：模块树、菜单树
- **权限授权**：角色权限分配（功能开关 + 数据范围配置）、端点级 RBAC 拦截、菜单与按钮按权限过滤
- **数据权限**：全部数据 / 本部门及子部门 / 本部门 / 仅本人四种范围，查询自动过滤、越界写操作拦截
- **功能依赖**：功能优先级关系校验，支持跨模块前置功能配置与环检测
- **认证安全**：双 token（access + refresh）、登出黑名单、图形验证码、登录失败 5 次锁 15 分钟、用户名不存在时跑 dummy
  BCrypt 防时序攻击
- **接口测试**：pytest 黑盒用例 699 个，按业务模块组织夹具 SQL

## 适用场景

- 🧪 **Drogon C++20 协程实践参考**：全链路 `co_await execSqlCoro` 的完整示例
- 📚 **DDD 分层示例**：adapter / application / domain 严格分离的 C++ 工程化实践

## 技术栈

### 后端

- C++20（Drogon 协程全链路）
- PostgreSQL 18（pipeline mode）
- Redis 8（登录失败计数 / 双 token 黑名单 / 验证码 TTL）
- BCrypt（密码哈希）
- FreeType（图形验证码 PNG 渲染）

### 前端

- Vue 3.5 + TypeScript 5.9 + Vite 7
- Element Plus 2.13 + Pinia 3 + Vue Router
- axios-mock-adapter（开发模式 mock）

## 前置依赖

启动后端前，先准备好 PostgreSQL 和 Redis。本地开发推荐用 docker ：

### Drogon 版本

请使用 1.9.11+ 版本。

运行`drogon_ctl --version`，请确保包含以下依赖：

```bash
Libraries:
  postgresql: yes  (pipeline mode: yes)
  ssl/tls backend: OpenSSL # 没有本地可跑通，线上部署最好加上
  hiredis: yes
```

### FreeType

图形验证码用 FreeType 渲染 PNG，编译前需安装：

```bash
# Ubuntu
sudo apt install libfreetype-dev
```

渲染字体默认使用仓库自带的 `backend/resources/fonts/DejaVuSansMono.ttf`（CMake 配置阶段自动复制到构建目录），无需额外准备。

### PostgreSQL

```bash
# 我这里挂载了数据卷，可自行修改为其他路径
docker run --name drogon-admin-pgsql \
      -e POSTGRES_USER=admin \
      -e POSTGRES_PASSWORD=123456 \
      -e POSTGRES_DB=drogon_admin_db \
      -p 5432:5432 \
      -v ~/docker/drogonAdminPgsqlData:/var/lib/postgresql \
      -d postgres:18.1
```

### Redis

```bash
docker run -d --name drogon-admin-redis -p 6379:6379 redis:8.6.1
```

## 快速启动

### 后端编译运行

数据库初始化（首次，需在启动后端前完成）：

```bash
psql -h localhost -U admin -d drogon_admin_db -f ./backend/init.sql
```

初始化后默认管理员账号为 `admin123`，密码 `123456`，登录后请尽快在个人中心修改。

准备数据模型类：

```bash
cd backend/domain/models/
drogon_ctl create model .
```

编译并启动：

```bash
git submodule update --init
cd backend
mkdir -p build && cd build
cmake ..
make -j"$(nproc)"
./DrogonAdminBackend    # 默认监听 0.0.0.0:8000
```

### 前端开发模式

```bash
cd frontend
yarn install
yarn dev    # 默认 http://localhost:5173
```

### 接口测试

前置条件：

1. 准备好空的数据库：`da_test_db`；
2. 后端准备好数据模型类，快速启动部分已经准备好；
3. 后端配置文件，修改数据库为`da_test_db`；
4. 启动后端；

详细的测试环境准备见 [api_tests/how_to_test.md](api_tests/how_to_test.md)。

测试时后端支持以 `--test-auth` 参数启动，开启鉴权旁路后可通过 `X-Test-Token` 请求头模拟任意用户身份。此时默认跳过鉴权，建议仅用于手动测试。

```bash
psql -h localhost -U admin -d postgres -c "CREATE DATABASE da_test_db"
```

```bash
cd api_tests
python3 -m pytest api_test_runner.py
```

## 目录结构

```
DrogonAdmin/
├── backend/                    # 后端 Drogon 工程
│   ├── adapter/                # 适配器层（驱动 driving / 被驱动 driven）
│   │   ├── driving/restful/    #   HTTP Controller
│   │   └── driven/             #   Repository / Cache / Persistence
│   ├── application/            # 应用层（Service + DTO，按限界上下文拆分）
│   │   ├── iam/                #   认证授权域（auth / role / module / menu / permission）
│   │   └── org/                #   组织域（user / dept）
│   ├── domain/                 # 领域层（领域模型 / 领域服务）
│   ├── common/                 # 通用工具（BCrypt / JWT / ParamUtils / 插件）
│   ├── resources/              # 字体资源
│   ├── config.json             # Drogon 运行配置（DB / Redis / 日志）
│   ├── init.sql                # 数据库基线脚本
│   └── CMakeLists.txt
├── frontend/                   # 前端 Vue 工程
│   ├── src/
│   │   ├── api/                #   axios 封装 + mock
│   │   ├── views/              #   页面
│   │   ├── router/             #   动态路由（按后端菜单生成）
│   │   ├── stores/             #   Pinia
│   │   └── config/
│   └── package.json
├── api_tests/                  # pytest 接口测试（含夹具 SQL）
└── ChangeLog.md                # 版本变更记录
```

## 端点权限对照表

鉴权分三层：**免登录**（白名单）、**仅登录**（带有效 access token 即可）、**功能权限**（JWT 携带对应权限码，任一命中即放行，来源
`backend/common/filter/EndpointPermissions.h`）。

| Method | Path                         | 鉴权     | 所需权限码              | 说明                                                      |
| ------ | ---------------------------- | -------- | ----------------------- | --------------------------------------------------------- |
| POST   | /login                       | 免登录   | —                       | 登录，返回双 token                                        |
| GET    | /captcha                     | 免登录   | —                       | 图形验证码（每 IP 限流）                                  |
| POST   | /refresh                     | 免登录   | —                       | 用 HttpOnly Cookie 中的 refresh token 换发新 access token |
| POST   | /logout                      | 免登录   | —                       | 登出（token 已过期也可调用），当前 access token 进黑名单  |
| GET    | /uploads/{md5}.{ext}         | 免登录   | —                       | 头像静态资源                                              |
| GET    | /user_center/me              | 仅登录   | —                       | 当前用户完整信息                                          |
| PATCH  | /user_center/basic_info      | 仅登录   | —                       | 修改本人基础信息                                          |
| PATCH  | /user_center/change_password | 仅登录   | —                       | 修改本人密码                                              |
| POST   | /user_center/upload_avatar   | 仅登录   | —                       | 上传本人头像                                              |
| GET    | /dept/tree                   | 功能权限 | `dept:query`            | 部门树                                                    |
| POST   | /dept                        | 功能权限 | `dept:create`           | 新增部门                                                  |
| PATCH  | /dept/{id}                   | 功能权限 | `dept:update`           | 更新部门                                                  |
| DELETE | /dept/{id}                   | 功能权限 | `dept:delete`           | 删除部门                                                  |
| POST   | /dept/sort                   | 功能权限 | `dept:sort`             | 部门排序                                                  |
| GET    | /user                        | 功能权限 | `user:query`            | 用户分页列表                                              |
| POST   | /user                        | 功能权限 | `user:create`           | 新增用户                                                  |
| PATCH  | /user/{id}                   | 功能权限 | `user:update`           | 更新用户                                                  |
| DELETE | /user/{id}                   | 功能权限 | `user:delete`           | 删除用户                                                  |
| GET    | /role                        | 功能权限 | `role:query`            | 角色分页列表                                              |
| POST   | /role                        | 功能权限 | `role:create`           | 新增角色                                                  |
| PATCH  | /role/{id}                   | 功能权限 | `role:update`           | 更新角色                                                  |
| DELETE | /role/{id}                   | 功能权限 | `role:delete`           | 删除角色                                                  |
| GET    | /role/assignable             | 功能权限 | `role:query`            | 当前可分配角色列表                                        |
| GET    | /role/{id}/permission        | 功能权限 | `role:query`            | 角色权限配置详情                                          |
| PUT    | /role/{id}/permission        | 功能权限 | `role:update`           | 保存角色权限配置                                          |
| GET    | /module/tree                 | 功能权限 | `module:query`          | 模块树                                                    |
| POST   | /module                      | 功能权限 | `module:create`         | 新增模块                                                  |
| PATCH  | /module/{id}                 | 功能权限 | `module:update`         | 更新模块                                                  |
| DELETE | /module/{id}                 | 功能权限 | `module:delete`         | 删除模块                                                  |
| POST   | /module/sort                 | 功能权限 | `module:sort`           | 模块排序                                                  |
| PUT    | /module/{id}/actions         | 功能权限 | `module:assign_actions` | 配置模块功能                                              |
| GET    | /menu/tree                   | 功能权限 | `menu:query`            | 菜单树                                                    |
| POST   | /menu                        | 功能权限 | `menu:create`           | 新增菜单                                                  |
| PATCH  | /menu/{id}                   | 功能权限 | `menu:update`           | 更新菜单                                                  |
| DELETE | /menu/{id}                   | 功能权限 | `menu:delete`           | 删除菜单                                                  |
| POST   | /menu/sort                   | 功能权限 | `menu:sort`             | 菜单排序                                                  |
| POST   | /test/cache/dept/invalidate  | 功能权限 | `test:cache:invalidate` | 测试辅助：部门缓存失效（仅测试种子角色授予）              |

- 所有业务端点同时注册 `OPTIONS` 路由用于 CORS 预检。
- 未入表的端点仅要求登录，不做权限拦截。

## 领域模型

本项目采用 DDD 分层架构，按限界上下文划分为 **iam**（身份与访问管理）和 **org**（组织架构）：

![DDD 领域模型](docs/images/ddd-domain-model.jpg)

- **iam**（身份与访问管理）
  - **Role 聚合**（聚合根：Role）
  - **Module 聚合**（聚合根：Module）→ 包含 Action（功能）
  - **Menu 聚合**（聚合根：Menu）→ 树形结构
- **org**（组织架构）
  - **User 聚合**（聚合根：User）
  - **Dept 聚合**（聚合根：Dept）→ 树形结构

## 部署

### 后端

编译完成后，将 `backend/build/` 目录下的以下文件拷贝到目标机器：

- `DrogonAdminBackend`（编译产物）
- `config.json`（运行配置，需按目标机器修改 DB / Redis 连接信息）
- `resources/`（字体资源，用于图形验证码）

生产环境建议修改 `config.json` 中 `run_as_daemon` 为 `true`，让 Drogon 以守护进程方式后台运行。

使用前应修改 JWT 签名密钥：优先在 `backend/main.cc` 的 beginning-advice（`registerBeginningAdvice` 中的 `setSecret` 调用）处修改；注意 `config.json` 中 JwtUtil 插件的 `secret` 配置会被 beginning-advice 的调用覆盖，仅写在配置文件里不会生效。

前后端分离部署时，跨域地址需要两边同步：

- 后端 `config.json` 的 `custom_config.allowOrigin`：默认只放行 `http://localhost:5173`，改为前端实际域名；
- 前端 `.env.production` 的 `VITE_API_BASE_URL`：改为后端实际地址（同源反向代理部署可留空相对路径）。

在目标机器上运行：

```bash
./DrogonAdminBackend
```

停止 daemon 进程：

```bash
pkill -f DrogonAdminBackend
```

### 前端

用 docker-compose.yml 准备 nginx：

```yaml
version: '3.8'

services:
  nginx:
    image: nginx:1.31.2 # 版本任意
    container_name: da-nginx # 自定义容器名称
    ports:
      - '80:80'
      # - "443:443"
    volumes:
      - ./html:/usr/share/nginx/html # 静态资源目录
      - ./nginx:/etc/nginx # nginx 配置目录
      - ./logs:/var/log/nginx # nginx 日志目录
    restart: always # 容器退出后自动重启
    environment:
      - TZ=Asia/Shanghai
```

运行起来 nginx 前需要补充 nginx.conf：

```nginx
events {
    worker_connections 1024;
}

http {
    types {
        text/html                             html;
        text/css                              css;
        application/javascript                js;
        image/png                             png;
        image/jpeg                            jpe?g;
        image/svg+xml                         svg;
    }
    default_type  application/octet-stream;

    server {
        listen       80;
        server_name  _;

        root   /usr/share/nginx/html;
        index  index.html;

        # 静态资源缺失，不跳首页，正常返回404
        location ~* \.(svg|js|css|png|jpe?g)$ {
            try_files $uri =404;
            expires 30d;
        }

        # 匹配不到的页面自动跳首页，由路由代码接管
        location / {
            try_files $uri $uri/ /index.html;
        }
    }
}
```

编译代码并拷贝到 nginx 中：

```bash
cd ./frontend
yarn build
cp ./dist/* .../html # 此路径由docker配置
```

最后运行起来:

```bash
docker-compose up
```

## 资源引用

前端中使用的默认头像来源：

[https://www.iconfont.cn/illustrations/detail?cid=33878](https://www.iconfont.cn/illustrations/detail?cid=33878)

## 开源协议 (License)

本项目基于 **MIT** 许可证开源，详情请参阅 [LICENSE](LICENSE) 文件。

### 第三方组件声明 (Third-Party Notices)

本项目中包含以下第三方开源组件：

- **BCryptCpp** - 位于 `/backend/common/util/third_party/BCryptCpp/`，基于 **ISC** 许可证开源。
- **stb_image_write.h** - 位于 `/backend/common/util/third_party/stb/`，基于 **MIT** 许可证开源。
- **DejaVuSansMono.ttf** - 位于 `/backend/resources/fonts/`，基于 **Bitstream Vera** 许可证开源。
