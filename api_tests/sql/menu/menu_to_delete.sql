TRUNCATE TABLE "public"."sys_menu", "public"."sys_action" RESTART IDENTITY;

INSERT INTO public.sys_action (
  action_id, name, code, description, sort_num, has_data_permission,
  module_id, created_by, created_time, updated_by, updated_time,
  deleted_by, deleted_time
) VALUES
  (1, '浏览部门管理页面', 'dept:view', null, 0, false, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (2, '管理用户', 'user:manage', null, 1, false, 1, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

INSERT INTO public.sys_menu (
  menu_id, action_id, parent_id, path, icon, name, sort_num, component,
  type, version, created_by, created_time, updated_by, updated_time,
  deleted_by, deleted_time
) VALUES
  -- 根节点：3 个未删除根菜单（系统管理 0、内容管理 5、历史归档 6），软删除的 10 不展示
  (1, null, null, null, 'Setting', '系统管理', 0, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (2, null, null, null, 'Document', '内容管理', 5, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  -- 系统管理的子菜单：sort_num 0/1/2/3，软删除的 11 不参与统计
  (3, 1, 1, '/dept', null, '部门管理', 0, '/sys/org/Dept', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (4, null, 1, '/user', null, '用户管理', 2, '/sys/org/User', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (5, null, 1, '/archive', null, '归档管理', 3, '/sys/Archive', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (6, null, 1, null, 'Folder', '系统工具', 1, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  -- 内容管理的子菜单：sort_num 0/1/2/3
  (7, null, 2, 'https://example.com', 'Link', '官网', 0, null, 2, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (8, null, 2, null, null, '内容目录', 2, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (9, null, 2, '/dept-old', null, '部门管理', 1, '/sys/DeptOld', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  -- 软删除数据：不展示、不参与子菜单统计
  (10, null, null, null, null, '旧系统管理', 20, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-06 10:00:00.000000'),
  (11, null, 1, '/old', null, '历史菜单', 9, '/sys/Old', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-06 10:00:00.000000'),
  (12, null, 2, '/old-content', null, '旧内容', 9, '/sys/OldContent', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-06 10:00:00.000000'),
  -- 子菜单全部软删除的父菜单：唯一子节点 14 已软删除，可被删除
  (13, null, null, null, null, '历史归档', 6, null, 0, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  (14, null, 13, '/old-file', null, '历史文件', 0, '/sys/OldFile', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', 1, '2026-07-06 10:00:00.000000'),
  -- version 为 2 的菜单：验证乐观锁命中与不命中
  (15, null, 2, '/pending', null, '待删除页面', 3, '/sys/Pending', 1, 2, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null),
  -- 父菜单 11 已软删除：验证删除只校验自身子菜单
  (16, null, 11, '/orphan', null, '孤儿菜单', 0, '/sys/Orphan', 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

SELECT setval('"public"."sys_menu_menu_id_seq"', 16, true);
SELECT setval('"public"."sys_action_action_id_seq"', 2, true);
