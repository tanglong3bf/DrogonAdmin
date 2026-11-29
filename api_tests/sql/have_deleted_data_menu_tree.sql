TRUNCATE TABLE "public"."sys_menu" RESTART IDENTITY;

INSERT INTO public.sys_menu (
  menu_id, action_id, parent_id, path, icon, name, sort_num, component,
  type, version, created_by, created_time, updated_by, updated_time,
  deleted_by, deleted_time
) VALUES
  (1, null, null, null, null, '保留根', 0, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (2, null, 1, '/kept', null, '保留子', 0, '/Kept', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (3, null, 1, '/deleted', null, '已删除子', 1, '/Deleted', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 15:46:05.000000'),
  (4, null, null, null, null, '已删除根', 1, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 15:46:05.000000'),
  (5, null, 4, '/orphan', null, '不读取的子菜单', 0, '/Orphan', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (6, null, null, null, null, '另一保留根', 2, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

SELECT setval('"public"."sys_menu_menu_id_seq"', 6, true);
