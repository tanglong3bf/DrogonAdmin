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
  (1, null, null, null, null, '系统管理', 0, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (2, 1, 1, '/dept', null, '部门管理', 0, '/sys/org/Dept', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (3, 1, 1, '/dept-copy', null, '部门管理副本', 1, '/sys/org/Dept', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

SELECT setval('"public"."sys_menu_menu_id_seq"', 3, true);
SELECT setval('"public"."sys_action_action_id_seq"', 1, true);
