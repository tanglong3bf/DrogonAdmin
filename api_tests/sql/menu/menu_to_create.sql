TRUNCATE TABLE "public"."sys_menu", "public"."sys_action" RESTART IDENTITY;

INSERT INTO public.sys_action (
  action_id, name, code, description, sort_num, has_data_permission,
  module_id, created_by, created_time, updated_by, updated_time,
  deleted_by, deleted_time
) VALUES
  (1, '浏览部门管理页面', 'dept:view', null, 0, false, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

INSERT INTO public.sys_menu (
  menu_id, action_id, parent_id, path, icon, name, sort_num, component,
  type, version, created_by, created_time, updated_by, updated_time,
  deleted_by, deleted_time
) VALUES
  -- 根节点：sort_num 0、3、5，另有软删除的 20 不参与取最大值
  (1, null, null, null, 'Setting', '系统管理', 0, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (2, null, null, null, 'Document', '内容管理', 5, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (8, null, null, null, null, '空目录', 3, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (7, null, null, null, null, '历史目录', 20, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000'),
  -- 系统管理的子菜单：sort_num 0、2，另有软删除的 9 不参与取最大值
  (3, null, 1, '/dept', null, '部门管理', 0, '/sys/org/Dept', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (4, null, 1, '/user', null, '用户管理', 2, '/sys/org/User', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (5, null, 1, '/deleted', null, '已删除菜单', 9, '/sys/Deleted', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000'),
  -- 内容管理的子菜单
  (6, null, 2, 'https://example.com', 'Link', '官网', 0, null, 2, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

SELECT setval('"public"."sys_menu_menu_id_seq"', 8, true);
SELECT setval('"public"."sys_action_action_id_seq"', 1, true);
