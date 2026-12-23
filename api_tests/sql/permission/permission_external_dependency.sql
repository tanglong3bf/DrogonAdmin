TRUNCATE TABLE "public"."sys_role", "public"."sys_role_dept", "public"."sys_permission", "public"."sys_module", "public"."sys_action", "public"."sys_action_priority" RESTART IDENTITY;

-- 模块表数据（模块1含跨模块前置依赖，模块2为前置功能来源模块）
INSERT INTO public.sys_module VALUES (1, '跨模块前置模块', null, 0, null, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (2, '前置来源模块', null, 1, null, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

-- 功能表数据（模块1：功能1无数据权限，功能2/3有数据权限；模块2：功能4有数据权限）
INSERT INTO public.sys_action VALUES (1, '浏览前置测试页面', 'ext:view', null, 0, false, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (2, '查询前置测试数据', 'ext:query', null, 1, true, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (3, '新增前置测试数据', 'ext:create', null, 2, true, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (4, '跨模块前置查询', 'src:query', null, 0, true, 2, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

-- 优先级表数据（模块1内链：1->2、1->3；跨模块连线：4->2，high属于模块2、module_id归属模块1）
INSERT INTO public.sys_action_priority VALUES (1, 2, 1, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (1, 3, 1, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (4, 2, 1, 1, '2026-07-22 15:32:58.000000');

-- 角色表数据（角色1已配置权限，角色2完全未配置）
INSERT INTO public.sys_role VALUES (1, '跨模块前置角色', 'ext-dep-role', NULL, 0, NULL, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', NULL, NULL);
INSERT INTO public.sys_role VALUES (2, '跨模块前置角色-未配置', 'ext-dep-role-empty', NULL, 0, NULL, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', NULL, NULL);

-- 角色1的权限（模块1：功能1启用，功能2/3禁用；模块2：跨模块前置功能4禁用）
INSERT INTO public.sys_permission VALUES (1, 1, 1, 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000');
INSERT INTO public.sys_permission VALUES (1, 1, 2, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000');
INSERT INTO public.sys_permission VALUES (1, 1, 3, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000');
INSERT INTO public.sys_permission VALUES (1, 2, 4, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000');

SELECT setval('"public"."sys_module_module_id_seq"', 2, true);
SELECT setval('"public"."sys_action_action_id_seq"', 4, true);
SELECT setval('"public"."sys_role_role_id_seq"', 2, true);
