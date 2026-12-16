TRUNCATE TABLE "public"."sys_role", "public"."sys_role_dept", "public"."sys_permission", "public"."sys_module", "public"."sys_action", "public"."sys_action_priority" RESTART IDENTITY;

-- 模块表数据（模块1/2正常，模块3已软删除）
INSERT INTO public.sys_module VALUES (1, '权限测试模块', null, 0, null, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (2, '无优先级模块', null, 1, null, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (3, '软删除模块', null, 2, null, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-06 10:00:00.000000');

-- 功能表数据（模块1：功能1无数据权限，功能2/3/4有数据权限；模块2：功能5无数据权限，功能6有数据权限）
INSERT INTO public.sys_action VALUES (1, '浏览权限测试页面', 'perm:view', null, 0, false, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (2, '查询权限测试数据', 'perm:query', null, 1, true, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (3, '新增权限测试数据', 'perm:create', null, 2, true, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (4, '删除权限测试数据', 'perm:delete', null, 3, true, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (5, '浏览无优先级页面', 'free:view', null, 0, false, 2, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (6, '操作无优先级数据', 'free:operate', null, 1, true, 2, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

-- 优先级表数据（模块1的上下级链：1->2->3->4）
INSERT INTO public.sys_action_priority VALUES (1, 2, 1, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (2, 3, 1, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (3, 4, 1, 1, '2026-07-22 15:32:58.000000');

-- 角色表数据（角色1/2正常，角色3已软删除）
INSERT INTO public.sys_role VALUES (1, '权限测试角色', 'perm-test-role', NULL, 0, NULL, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', NULL, NULL);
INSERT INTO public.sys_role VALUES (2, '权限测试角色-未配置', 'perm-test-role-empty', NULL, 0, NULL, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', NULL, NULL);
INSERT INTO public.sys_role VALUES (3, '软删除角色', 'perm-test-role-deleted', NULL, 0, NULL, 0, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-06 10:00:00.000000');

-- 角色1在模块1下已配置的部分权限（功能4未配置；功能3禁用）
INSERT INTO public.sys_permission VALUES (1, 1, 1, 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000');
INSERT INTO public.sys_permission VALUES (1, 1, 2, 1, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000');
INSERT INTO public.sys_permission VALUES (1, 1, 3, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000');

SELECT setval('"public"."sys_module_module_id_seq"', 3, true);
SELECT setval('"public"."sys_action_action_id_seq"', 6, true);
SELECT setval('"public"."sys_role_role_id_seq"', 3, true);