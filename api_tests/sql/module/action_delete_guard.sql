TRUNCATE TABLE "public"."sys_role", "public"."sys_permission", "public"."sys_module", "public"."sys_action", "public"."sys_menu", "public"."sys_action_priority" RESTART IDENTITY;

-- 模块表数据（模块1功能被权限/菜单使用；模块3功能被模块2引用为前置）
INSERT INTO public.sys_module VALUES (1, '模块-1', NULL, 0, NULL, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', NULL, NULL);
INSERT INTO public.sys_module VALUES (2, '模块-2', NULL, 1, NULL, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', NULL, NULL);
INSERT INTO public.sys_module VALUES (3, '模块-3', NULL, 2, NULL, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', NULL, NULL);

-- 功能表数据（功能1已分配权限；功能2被菜单使用；功能3被模块2引用为前置；功能4为模块2的依赖low端）
INSERT INTO public.sys_action VALUES (1, '功能-1', 'action-1', null, 0, false, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (2, '功能-2', 'action-2', null, 1, false, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (3, '功能-3', 'action-3', null, 0, false, 3, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (4, '功能-4', 'action-4', null, 0, false, 2, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

-- 跨模块依赖边（模块2的功能4依赖模块3的功能3，module_id归属low端所在模块2）
INSERT INTO public.sys_action_priority VALUES (3, 4, 2, 1, '2026-07-22 15:32:58.000000');

-- 菜单表数据（菜单1使用功能2）
INSERT INTO public.sys_menu VALUES (1, 2, NULL, '/test', NULL, '测试菜单', 0, '/path', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', NULL, NULL);

-- 角色与权限数据（角色1在模块1下已配置功能1的权限）
INSERT INTO public.sys_role VALUES (1, '删除守卫角色', 'del-guard-role', NULL, 0, NULL, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', NULL, NULL);
INSERT INTO public.sys_permission VALUES (1, 1, 1, 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000');

SELECT setval('"public"."sys_module_module_id_seq"', 3, true);
SELECT setval('"public"."sys_action_action_id_seq"', 4, true);
SELECT setval('"public"."sys_menu_menu_id_seq"', 1, true);
SELECT setval('"public"."sys_role_role_id_seq"', 1, true);
