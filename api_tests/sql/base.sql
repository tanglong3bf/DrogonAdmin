TRUNCATE TABLE "public"."sys_dept", "public"."sys_user_role", "public"."sys_role", "public"."sys_module", "public"."sys_action", "public"."sys_permission" RESTART IDENTITY;

-- 部门表数据
INSERT INTO "public"."sys_dept" VALUES (1, '技术部', 0, NULL, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);

-- 用户角色关联
INSERT INTO "public"."sys_user_role" VALUES (1, 1, 1, '2026-01-01 00:00:00');

-- 角色表数据
INSERT INTO "public"."sys_role" VALUES (1, '测试超级管理员', 'test-admin', 'API 测试专用', 0, NULL, 0, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);

-- 模块表数据
INSERT INTO "public"."sys_module" VALUES (1, '系统管理', NULL, 0, NULL, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_module" VALUES (2, '组织架构', NULL, 0, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_module" VALUES (3, '部门管理', NULL, 0, 2, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_module" VALUES (4, '用户管理', NULL, 1, 2, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_module" VALUES (5, '权限管理', NULL, 1, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_module" VALUES (6, '角色管理', NULL, 0, 5, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_module" VALUES (7, '权限分配', NULL, 1, 5, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_module" VALUES (8, '资源管理', NULL, 2, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_module" VALUES (9, '模块管理', NULL, 0, 8, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_module" VALUES (10, '菜单管理', NULL, 1, 8, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);

-- 功能表数据
INSERT INTO "public"."sys_action" VALUES (2, '查询部门树', 'dept:query', NULL, 1, true, 3, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (3, '新增部门', 'dept:create', NULL, 2, true, 3, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (5, '更新部门', 'dept:update', NULL, 4, true, 3, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (6, '删除部门', 'dept:delete', NULL, 5, true, 3, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (4, '排序部门', 'dept:sort', NULL, 3, true, 3, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (8, '查询用户', 'user:query', NULL, 1, true, 4, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (9, '新增用户', 'user:create', NULL, 2, true, 4, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (10, '更新用户', 'user:update', NULL, 3, true, 4, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (11, '删除用户', 'user:delete', NULL, 4, true, 4, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (13, '查询角色', 'role:query', NULL, 1, false, 6, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (14, '新增角色', 'role:create', NULL, 2, false, 6, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (15, '更新角色', 'role:update', NULL, 3, false, 6, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (16, '删除角色', 'role:delete', NULL, 4, false, 6, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (18, '查询模块树', 'module:query', NULL, 1, false, 9, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (19, '新增模块', 'module:create', NULL, 2, false, 9, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (21, '更新模块', 'module:update', NULL, 4, false, 9, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (22, '删除模块', 'module:delete', NULL, 5, false, 9, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (20, '排序模块', 'module:sort', NULL, 3, false, 9, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (23, '分配功能权限', 'module:assign_actions', NULL, 6, false, 9, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (25, '查询菜单树', 'menu:query', NULL, 1, false, 10, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (26, '新增菜单', 'menu:create', NULL, 2, false, 10, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (28, '更新菜单', 'menu:update', NULL, 4, false, 10, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (29, '删除菜单', 'menu:delete', NULL, 5, false, 10, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (27, '排序菜单', 'menu:sort', NULL, 3, false, 10, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);
INSERT INTO "public"."sys_action" VALUES (32, '测试-清理部门缓存', 'test:cache:invalidate', NULL, 1, false, 3, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00', NULL, NULL);

-- 权限表数据
INSERT INTO "public"."sys_permission" VALUES (1, 3, 2, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 3, 3, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 3, 5, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 3, 6, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 3, 4, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 4, 8, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 4, 9, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 4, 10, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 4, 11, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 6, 13, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 6, 14, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 6, 15, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 6, 16, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 9, 18, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 9, 19, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 9, 21, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 9, 22, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 9, 20, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 9, 23, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 10, 25, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 10, 26, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 10, 28, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 10, 29, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 10, 27, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');
INSERT INTO "public"."sys_permission" VALUES (1, 3, 32, 1, 0, 1, '2026-01-01 00:00:00', 1, '2026-01-01 00:00:00');

SELECT setval('"public"."sys_dept_dept_id_seq"', 1, true);
SELECT setval('"public"."sys_role_role_id_seq"', 1, true);
SELECT setval('"public"."sys_module_module_id_seq"', 10, true);
SELECT setval('"public"."sys_action_action_id_seq"', 32, true);
