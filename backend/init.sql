DROP TABLE IF EXISTS "public"."sys_dept";
DROP TABLE IF EXISTS "public"."sys_role";
DROP TABLE IF EXISTS "public"."sys_role_dept";
DROP TABLE IF EXISTS "public"."sys_permission";
DROP TABLE IF EXISTS "public"."sys_user";
DROP TABLE IF EXISTS "public"."sys_user_role";
DROP TABLE IF EXISTS "public"."sys_module";
DROP TABLE IF EXISTS "public"."sys_action";
DROP TABLE IF EXISTS "public"."sys_action_priority";
DROP TABLE IF EXISTS "public"."sys_menu";
DROP SEQUENCE IF EXISTS "public"."sys_dept_dept_id_seq";
CREATE SEQUENCE "public"."sys_dept_dept_id_seq" 
INCREMENT 1
MINVALUE  1
MAXVALUE 2147483647
START 1
CACHE 1;
DROP SEQUENCE IF EXISTS "public"."sys_role_role_id_seq";
CREATE SEQUENCE "public"."sys_role_role_id_seq" 
INCREMENT 1
MINVALUE  1
MAXVALUE 2147483647
START 1
CACHE 1;
DROP SEQUENCE IF EXISTS "public"."sys_user_user_id_seq";
CREATE SEQUENCE "public"."sys_user_user_id_seq" 
INCREMENT 1
MINVALUE  1
MAXVALUE 2147483647
START 1
CACHE 1;
DROP SEQUENCE IF EXISTS "public"."sys_module_module_id_seq";
CREATE SEQUENCE "public"."sys_module_module_id_seq" 
INCREMENT 1
MINVALUE  1
MAXVALUE 2147483647
START 1
CACHE 1;
DROP SEQUENCE IF EXISTS "public"."sys_action_action_id_seq";
CREATE SEQUENCE "public"."sys_action_action_id_seq" 
INCREMENT 1
MINVALUE  1
MAXVALUE 2147483647
START 1
CACHE 1;
DROP SEQUENCE IF EXISTS "public"."sys_menu_menu_id_seq";
CREATE SEQUENCE "public"."sys_menu_menu_id_seq" 
INCREMENT 1
MINVALUE  1
MAXVALUE 2147483647
START 1
CACHE 1;

CREATE TABLE "public"."sys_dept" (
  "dept_id" int4 NOT NULL DEFAULT nextval('sys_dept_dept_id_seq'::regclass),
  "name" varchar(50) COLLATE "pg_catalog"."default" NOT NULL,
  "sort_num" int4 NOT NULL,
  "parent_id" int4,
  "version" int4 NOT NULL DEFAULT 0,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL,
  "updated_by" int4 NOT NULL,
  "updated_time" timestamp(6) NOT NULL,
  "deleted_by" int4,
  "deleted_time" timestamp(6)
)
;
COMMENT ON COLUMN "public"."sys_dept"."name" IS '部门名称';
COMMENT ON COLUMN "public"."sys_dept"."sort_num" IS '部门排序';
COMMENT ON COLUMN "public"."sys_dept"."parent_id" IS '父部门id';
COMMENT ON COLUMN "public"."sys_dept"."version" IS '乐观锁版本号';
COMMENT ON COLUMN "public"."sys_dept"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_dept"."created_time" IS '创建时间';
COMMENT ON COLUMN "public"."sys_dept"."updated_by" IS '最新一次更新者';
COMMENT ON COLUMN "public"."sys_dept"."updated_time" IS '最新一次更新时间';
COMMENT ON COLUMN "public"."sys_dept"."deleted_by" IS '删除者';
COMMENT ON COLUMN "public"."sys_dept"."deleted_time" IS '删除时间';


CREATE TABLE "public"."sys_role" (
  "role_id" int4 NOT NULL DEFAULT nextval('sys_role_role_id_seq'::regclass),
  "name" varchar(255) COLLATE "pg_catalog"."default" NOT NULL,
  "code" varchar(255) COLLATE "pg_catalog"."default" NOT NULL,
  "description" varchar(255) COLLATE "pg_catalog"."default",
  "quota_type" int2 NOT NULL,
  "user_quota" int4,
  "relation_type" int2 NOT NULL,
  "version" int4 NOT NULL DEFAULT 0,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL,
  "updated_by" int4 NOT NULL,
  "updated_time" timestamp(6) NOT NULL,
  "deleted_by" int4,
  "deleted_time" timestamp(6)
)
;
COMMENT ON COLUMN "public"."sys_role"."role_id" IS '角色id';
COMMENT ON COLUMN "public"."sys_role"."name" IS '角色名字';
COMMENT ON COLUMN "public"."sys_role"."code" IS '角色代码';
COMMENT ON COLUMN "public"."sys_role"."description" IS '角色描述';
COMMENT ON COLUMN "public"."sys_role"."quota_type" IS '用户数量限制类型 0-不限制 1-总数量限制 2-每个部门用户数量限制';
COMMENT ON COLUMN "public"."sys_role"."user_quota" IS '用户数量限制';
COMMENT ON COLUMN "public"."sys_role"."relation_type" IS '和部门的关联关系 0-所有部门可用 1-指定部门可用 2-指定部门不可用';
COMMENT ON COLUMN "public"."sys_dept"."version" IS '乐观锁版本号';
COMMENT ON COLUMN "public"."sys_role"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_role"."created_time" IS '创建时间';
COMMENT ON COLUMN "public"."sys_role"."updated_by" IS '更新者';
COMMENT ON COLUMN "public"."sys_role"."updated_time" IS '更新时间';
COMMENT ON COLUMN "public"."sys_role"."deleted_by" IS '删除者';
COMMENT ON COLUMN "public"."sys_role"."deleted_time" IS '删除时间';

CREATE TABLE "public"."sys_role_dept" (
  "role_id" int4 NOT NULL,
  "dept_id" int4 NOT NULL,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL
)
;
COMMENT ON COLUMN "public"."sys_role_dept"."role_id" IS '角色id';
COMMENT ON COLUMN "public"."sys_role_dept"."dept_id" IS '部门id';
COMMENT ON COLUMN "public"."sys_role_dept"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_role_dept"."created_time" IS '创建时间';

CREATE TABLE "public"."sys_permission" (
  "role_id" int4 NOT NULL,
  "module_id" int4 NOT NULL,
  "action_id" int4 NOT NULL,
  "enabled" int2 NOT NULL,
  "scope" int2 NOT NULL,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL,
  "updated_by" int4 NOT NULL,
  "updated_time" timestamp(6) NOT NULL
)
;
COMMENT ON COLUMN "public"."sys_permission"."role_id" IS '角色id';
COMMENT ON COLUMN "public"."sys_permission"."module_id" IS '所属模块id';
COMMENT ON COLUMN "public"."sys_permission"."action_id" IS '功能id';
COMMENT ON COLUMN "public"."sys_permission"."enabled" IS '是否启用(0禁用 1启用)';
COMMENT ON COLUMN "public"."sys_permission"."scope" IS '权限范围(0不限制 1本部门及所有子部门 2本部门 3本人)';
COMMENT ON COLUMN "public"."sys_permission"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_permission"."created_time" IS '创建时间';
COMMENT ON COLUMN "public"."sys_permission"."updated_by" IS '更新者';
COMMENT ON COLUMN "public"."sys_permission"."updated_time" IS '更新时间';

CREATE TABLE "public"."sys_user" (
  "user_id" int4 NOT NULL DEFAULT nextval('sys_user_user_id_seq'::regclass),
  "username" varchar(20) COLLATE "pg_catalog"."default" NOT NULL,
  "password" varchar(60) COLLATE "pg_catalog"."default" NOT NULL,
  "nickname" varchar(50) COLLATE "pg_catalog"."default" NOT NULL,
  "avatar" varchar(255) COLLATE "pg_catalog"."default" NOT NULL,
  "sex" int2 NOT NULL DEFAULT 0,
  "dept_id" int4 NOT NULL,
  "phone_number" char(11) COLLATE "pg_catalog"."default",
  "email" varchar(50) COLLATE "pg_catalog"."default",
  "status" int2 NOT NULL DEFAULT 0,
  "version" int4 NOT NULL DEFAULT 0,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL,
  "updated_by" int4 NOT NULL,
  "updated_time" timestamp(6) NOT NULL,
  "deleted_by" int4,
  "deleted_time" timestamp(6)
)
;
COMMENT ON COLUMN "public"."sys_user"."username" IS '用户名';
COMMENT ON COLUMN "public"."sys_user"."password" IS '密码';
COMMENT ON COLUMN "public"."sys_user"."nickname" IS '昵称';
COMMENT ON COLUMN "public"."sys_user"."avatar" IS '头像';
COMMENT ON COLUMN "public"."sys_user"."sex" IS '性别 0-保密 1-男 2-女';
COMMENT ON COLUMN "public"."sys_user"."dept_id" IS '所属部门id';
COMMENT ON COLUMN "public"."sys_user"."phone_number" IS '电话号码';
COMMENT ON COLUMN "public"."sys_user"."email" IS '邮箱';
COMMENT ON COLUMN "public"."sys_user"."status" IS '状态 0-正常 1-禁用';
COMMENT ON COLUMN "public"."sys_user"."version" IS '乐观锁版本号';
COMMENT ON COLUMN "public"."sys_user"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_user"."created_time" IS '创建时间';
COMMENT ON COLUMN "public"."sys_user"."updated_by" IS '最后一次更新者';
COMMENT ON COLUMN "public"."sys_user"."updated_time" IS '最后一次更新时间';
COMMENT ON COLUMN "public"."sys_user"."deleted_by" IS '删除者';
COMMENT ON COLUMN "public"."sys_user"."deleted_time" IS '删除时间';

-- 大小写不敏感的用户名唯一索引（不包含已软删除用户）
CREATE UNIQUE INDEX IF NOT EXISTS "uk_sys_user_username_active"
ON "public"."sys_user" (lower("username"))
WHERE "deleted_by" IS NULL;

CREATE TABLE "public"."sys_user_role" (
  "user_id" int4 NOT NULL,
  "role_id" int4 NOT NULL,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL
)
;
COMMENT ON COLUMN "public"."sys_user_role"."user_id" IS '用户id';
COMMENT ON COLUMN "public"."sys_user_role"."role_id" IS '角色id';
COMMENT ON COLUMN "public"."sys_user_role"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_user_role"."created_time" IS '创建时间';

CREATE TABLE "public"."sys_module" (
  "module_id" int4 NOT NULL DEFAULT nextval('sys_module_module_id_seq'::regclass),
  "name" varchar(50) COLLATE "pg_catalog"."default" NOT NULL,
  "description" varchar(255) COLLATE "pg_catalog"."default",
  "sort_num" int4 NOT NULL,
  "parent_id" int4,
  "version" int4 NOT NULL DEFAULT 0,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL,
  "updated_by" int4 NOT NULL,
  "updated_time" timestamp(6) NOT NULL,
  "deleted_by" int4,
  "deleted_time" timestamp(6)
)
;
COMMENT ON COLUMN "public"."sys_module"."module_id" IS '模块id';
COMMENT ON COLUMN "public"."sys_module"."name" IS '模块名称';
COMMENT ON COLUMN "public"."sys_module"."description" IS '模块描述';
COMMENT ON COLUMN "public"."sys_module"."sort_num" IS '模块排序';
COMMENT ON COLUMN "public"."sys_module"."parent_id" IS '父模块id';
COMMENT ON COLUMN "public"."sys_module"."version" IS '乐观锁版本号';
COMMENT ON COLUMN "public"."sys_module"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_module"."created_time" IS '创建时间';
COMMENT ON COLUMN "public"."sys_module"."updated_by" IS '最新一次更新者';
COMMENT ON COLUMN "public"."sys_module"."updated_time" IS '最新一次更新时间';
COMMENT ON COLUMN "public"."sys_module"."deleted_by" IS '删除者';
COMMENT ON COLUMN "public"."sys_module"."deleted_time" IS '删除时间';

CREATE TABLE "public"."sys_action" (
  "action_id" int4 NOT NULL DEFAULT nextval('sys_action_action_id_seq'::regclass),
  "name" varchar(50) COLLATE "pg_catalog"."default" NOT NULL,
  "code" varchar(50) COLLATE "pg_catalog"."default" NOT NULL,
  "description" varchar(255) COLLATE "pg_catalog"."default",
  "sort_num" int4 NOT NULL,
  "has_data_permission" bool NOT NULL DEFAULT false,
  "module_id" int4 NOT NULL,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL,
  "updated_by" int4 NOT NULL,
  "updated_time" timestamp(6) NOT NULL,
  "deleted_by" int4,
  "deleted_time" timestamp(6)
)
;
COMMENT ON COLUMN "public"."sys_action"."action_id" IS '功能id';
COMMENT ON COLUMN "public"."sys_action"."name" IS '功能名称';
COMMENT ON COLUMN "public"."sys_action"."code" IS '功能代码';
COMMENT ON COLUMN "public"."sys_action"."description" IS '功能描述';
COMMENT ON COLUMN "public"."sys_action"."sort_num" IS '功能排序';
COMMENT ON COLUMN "public"."sys_action"."has_data_permission" IS '是否有数据权限';
COMMENT ON COLUMN "public"."sys_action"."module_id" IS '所属模块id';
COMMENT ON COLUMN "public"."sys_action"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_action"."created_time" IS '创建时间';
COMMENT ON COLUMN "public"."sys_action"."updated_by" IS '最新一次更新者';
COMMENT ON COLUMN "public"."sys_action"."updated_time" IS '最新一次更新时间';
COMMENT ON COLUMN "public"."sys_action"."deleted_by" IS '删除者';
COMMENT ON COLUMN "public"."sys_action"."deleted_time" IS '删除时间';

CREATE TABLE "public"."sys_action_priority" (
  "high_id" int4 NOT NULL,
  "low_id" int4 NOT NULL,
  "module_id" int4 NOT NULL,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL
)
;
COMMENT ON COLUMN "public"."sys_action_priority"."high_id" IS '高优先级功能id';
COMMENT ON COLUMN "public"."sys_action_priority"."low_id" IS '低优先级功能id';
COMMENT ON COLUMN "public"."sys_action_priority"."module_id" IS '所属模块id';
COMMENT ON COLUMN "public"."sys_action_priority"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_action_priority"."created_time" IS '创建时间';

CREATE TABLE "public"."sys_menu" (
  "menu_id" int4 NOT NULL DEFAULT nextval('sys_menu_menu_id_seq'::regclass),
  "action_id" int4,
  "parent_id" int4,
  "path" varchar(50) COLLATE "pg_catalog"."default",
  "icon" varchar(50) COLLATE "pg_catalog"."default",
  "name" varchar(50) COLLATE "pg_catalog"."default" NOT NULL,
  "sort_num" int4 NOT NULL,
  "component" varchar(50) COLLATE "pg_catalog"."default",
  "type" int2 NOT NULL,
  "version" int4 NOT NULL DEFAULT 0,
  "created_by" int4 NOT NULL,
  "created_time" timestamp(6) NOT NULL,
  "updated_by" int4 NOT NULL,
  "updated_time" timestamp(6) NOT NULL,
  "deleted_by" int4,
  "deleted_time" timestamp(6)
)
;
COMMENT ON COLUMN "public"."sys_menu"."menu_id" IS '菜单id';
COMMENT ON COLUMN "public"."sys_menu"."action_id" IS '功能id';
COMMENT ON COLUMN "public"."sys_menu"."parent_id" IS '父菜单id';
COMMENT ON COLUMN "public"."sys_menu"."path" IS '路径';
COMMENT ON COLUMN "public"."sys_menu"."icon" IS '图标';
COMMENT ON COLUMN "public"."sys_menu"."name" IS '菜单名称';
COMMENT ON COLUMN "public"."sys_menu"."sort_num" IS '菜单排序';
COMMENT ON COLUMN "public"."sys_menu"."component" IS '组件';
COMMENT ON COLUMN "public"."sys_menu"."type" IS '菜单类型';
COMMENT ON COLUMN "public"."sys_menu"."version" IS '乐观锁版本号';
COMMENT ON COLUMN "public"."sys_menu"."created_by" IS '创建者';
COMMENT ON COLUMN "public"."sys_menu"."created_time" IS '创建时间';
COMMENT ON COLUMN "public"."sys_menu"."updated_by" IS '最新一次更新者';
COMMENT ON COLUMN "public"."sys_menu"."updated_time" IS '最新一次更新时间';
COMMENT ON COLUMN "public"."sys_menu"."deleted_by" IS '删除者';
COMMENT ON COLUMN "public"."sys_menu"."deleted_time" IS '删除时间';

-- 部门表数据
INSERT INTO "public"."sys_dept" VALUES (1, '钱途无量有限公司', 0, NULL, 0, 1, '2026-01-10 21:47:30', 1, '2026-01-10 21:47:30', NULL, NULL);
INSERT INTO "public"."sys_dept" VALUES (2, '人事部', 0, 1, 0, 1, '2026-01-10 21:48:02', 1, '2026-01-10 21:48:02', NULL, NULL);
INSERT INTO "public"."sys_dept" VALUES (3, '财务部', 1, 1, 0, 1, '2026-01-10 21:48:27', 1, '2026-01-10 21:48:27', NULL, NULL);
INSERT INTO "public"."sys_dept" VALUES (4, '技术部', 2, 1, 0, 1, '2026-01-10 21:48:48', 1, '2026-01-10 21:48:48', NULL, NULL);
INSERT INTO "public"."sys_dept" VALUES (5, 'xx项目开发组', 0, 4, 0, 1, '2026-01-10 21:49:11', 1, '2026-01-10 21:49:11', NULL, NULL);
INSERT INTO "public"."sys_dept" VALUES (6, 'yy项目开发组', 1, 4, 0, 1, '2026-01-10 21:49:34', 1, '2026-01-10 21:49:34', NULL, NULL);
INSERT INTO "public"."sys_dept" VALUES (7, '分公司', 1, NULL, 0, 1, '2026-01-10 21:49:55', 1, '2026-01-10 21:49:55', NULL, NULL);
INSERT INTO "public"."sys_dept" VALUES (8, '财务部', 0, 7, 0, 1, '2026-01-10 21:50:15', 1, '2026-01-10 21:50:15', NULL, NULL);

-- 角色表数据
INSERT INTO "public"."sys_role" VALUES (1, '系统管理员', 'admin', NULL, 1, 3, 2, 0, 1, '2026-03-29 00:00:00', 1, '2026-04-02 21:53:40', NULL, NULL);
INSERT INTO "public"."sys_role" VALUES (2, '测试角色', 'test', 'test_test_test', 2, 1, 0, 0, 1, '2026-03-29 00:00:00', 1, '2026-03-29 00:00:00', NULL, NULL);

-- 角色部门表数据
INSERT INTO "public"."sys_role_dept" VALUES (1, 7, 1, '2026-04-02 21:53:40.210895');
INSERT INTO "public"."sys_role_dept" VALUES (1, 8, 1, '2026-04-02 21:53:40.210895');

-- 用户表数据
INSERT INTO "public"."sys_user" VALUES (1, 'admin123', '$2a$10$MuPdGRLkS0VxgmPQFHfEVOWgD5wbqpftQM1zHqzTSbHZdCI8i7BUe', '超级管理员', '#', 1, 1, NULL, NULL, 0, 0, 1, '2026-04-03 22:28:44', 1, '2026-04-03 22:28:44', NULL, NULL);
INSERT INTO "public"."sys_user" VALUES (2, 'test_user', '$2a$10$A338sTdf07BbCuhvO5YlLurBRg2ft/t930zM2UuaufdN37nVdMWYa', '测试用户', '#', 1, 7, NULL, NULL, 0, 0, 1, '2026-04-03 22:28:44', 1, '2026-04-03 22:28:44', NULL, NULL);

-- 用户角色表数据
INSERT INTO "public"."sys_user_role" VALUES (1, 1, 1, '2026-04-03 22:28:44');
INSERT INTO "public"."sys_user_role" VALUES (2, 2, 1, '2026-04-03 22:28:44');

-- 模块表数据
INSERT INTO public.sys_module VALUES (1, '系统管理', null, 0, null, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (2, '组织架构', null, 0, 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (3, '部门管理', null, 0, 2, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (4, '用户管理', null, 1, 2, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (5, '权限管理', null, 1, 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (6, '角色管理', null, 0, 5, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (7, '权限分配', null, 1, 5, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (8, '资源管理', null, 2, 1, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (9, '模块管理', null, 0, 8, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_module VALUES (10, '菜单管理', null, 1, 8, 0, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

--- 功能表数据
--- 部门管理（module_id=3）
INSERT INTO public.sys_action VALUES (1, '浏览部门管理页面', 'dept:view', null, 0, false, 3, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (2, '查询部门树', 'dept:query', null, 1, true, 3, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (3, '新增部门', 'dept:create', null, 2, true, 3, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (4, '排序部门', 'dept:sort', null, 3, true, 3, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (5, '更新部门', 'dept:update', null, 4, true, 3, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (6, '删除部门', 'dept:delete', null, 5, true, 3, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
--- 用户管理（module_id=4）
INSERT INTO public.sys_action VALUES (7, '浏览用户管理页面', 'user:view', null, 0, false, 4, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (8, '查询用户', 'user:query', null, 1, true, 4, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (9, '新增用户', 'user:create', null, 2, true, 4, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (10, '更新用户', 'user:update', null, 3, true, 4, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (11, '删除用户', 'user:delete', null, 4, true, 4, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
--- 角色管理（module_id=6）
INSERT INTO public.sys_action VALUES (12, '浏览角色管理页面', 'role:view', null, 0, false, 6, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (13, '查询角色', 'role:query', null, 1, false, 6, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (14, '新增角色', 'role:create', null, 2, false, 6, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (15, '更新角色', 'role:update', null, 3, false, 6, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (16, '删除角色', 'role:delete', null, 4, false, 6, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
--- 权限分配
INSERT INTO public.sys_action VALUES (30, '浏览权限分配页面', 'permission:view', null, 0, false, 7, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (31, '分配权限', 'permission:update', null, 1, false, 7, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
--- 模块管理（module_id=9）
INSERT INTO public.sys_action VALUES (17, '浏览模块管理页面', 'module:view', null, 0, false, 9, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (18, '查询模块树', 'module:query', null, 1, false, 9, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (19, '新增模块', 'module:create', null, 2, false, 9, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (20, '排序模块', 'module:sort', null, 3, false, 9, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (21, '更新模块', 'module:update', null, 4, false, 9, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (22, '删除模块', 'module:delete', null, 5, false, 9, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (23, '分配功能权限', 'module:assign_actions', null, 6, false, 9, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
--- 菜单管理（module_id=10）
INSERT INTO public.sys_action VALUES (24, '浏览菜单管理页面', 'menu:view', null, 0, false, 10, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (25, '查询菜单树', 'menu:query', null, 1, false, 10, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (26, '新增菜单', 'menu:create', null, 2, false, 10, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (27, '排序菜单', 'menu:sort', null, 3, false, 10, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (28, '更新菜单', 'menu:update', null, 4, false, 10, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);
INSERT INTO public.sys_action VALUES (29, '删除菜单', 'menu:delete', null, 5, false, 10, 1, '2026-07-05 14:46:05.000000', 1, '2026-07-05 14:46:05.000000', null, null);

--- 优先级表数据
--- 部门管理
INSERT INTO public.sys_action_priority VALUES (2, 3, 3, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (2, 4, 3, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (2, 5, 3, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (5, 6, 3, 1, '2026-07-22 15:32:58.000000');
--- 用户管理
INSERT INTO public.sys_action_priority VALUES (2, 8, 4, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (7, 8, 4, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (8, 9, 4, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (8, 10, 4, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (10, 11, 4, 1, '2026-07-22 15:32:58.000000');
--- 角色管理
INSERT INTO public.sys_action_priority VALUES (13, 14, 6, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (13, 15, 6, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (15, 16, 6, 1, '2026-07-22 15:32:58.000000');
--- 权限分配
INSERT INTO public.sys_action_priority VALUES (13, 30, 7, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (18, 30, 7, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (30, 31, 7, 1, '2026-07-22 15:32:58.000000');
--- 模块管理
INSERT INTO public.sys_action_priority VALUES (18, 19, 9, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (18, 20, 9, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (18, 21, 9, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (21, 22, 9, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (18, 23, 9, 1, '2026-07-22 15:32:58.000000');
--- 菜单管理
INSERT INTO public.sys_action_priority VALUES (25, 26, 10, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (25, 27, 10, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (25, 28, 10, 1, '2026-07-22 15:32:58.000000');
INSERT INTO public.sys_action_priority VALUES (28, 29, 10, 1, '2026-07-22 15:32:58.000000');

--- 权限表数据
--- 部门管理
insert into public.sys_permission values (1, 3, 1, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 3, 2, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 3, 3, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 3, 4, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 3, 5, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 3, 6, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 3, 6, 0, 0, 1, '2026-12-14 18:03:04.243543', 1, '2026-12-14 18:03:04.243543');
insert into public.sys_permission values (2, 3, 5, 0, 0, 1, '2026-12-14 18:03:04.243547', 1, '2026-12-14 18:03:04.243547');
insert into public.sys_permission values (2, 3, 4, 0, 0, 1, '2026-12-14 18:03:04.243549', 1, '2026-12-14 18:03:04.243549');
insert into public.sys_permission values (2, 3, 3, 0, 0, 1, '2026-12-14 18:03:04.243550', 1, '2026-12-14 18:03:04.243550');
insert into public.sys_permission values (2, 3, 2, 1, 1, 1, '2026-12-14 18:03:04.243551', 1, '2026-12-14 18:03:19.609625');
insert into public.sys_permission values (2, 3, 1, 1, 0, 1, '2026-12-14 18:03:04.243553', 1, '2026-12-14 18:03:04.243553');
--- 用户管理
insert into public.sys_permission values (1, 4, 7, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 4, 8, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 4, 9, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 4, 10, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 4, 11, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 4, 11, 0, 0, 1, '2026-12-31 22:05:50.692007', 1, '2026-12-31 22:05:50.692007');
insert into public.sys_permission values (2, 4, 10, 0, 0, 1, '2026-12-31 22:05:50.692009', 1, '2026-12-31 22:05:50.692009');
insert into public.sys_permission values (2, 4, 9, 0, 0, 1, '2026-12-31 22:05:50.692010', 1, '2026-12-31 22:05:50.692010');
insert into public.sys_permission values (2, 4, 8, 1, 1, 1, '2026-12-31 22:05:50.692011', 1, '2026-12-31 22:05:50.692011');
insert into public.sys_permission values (2, 4, 7, 1, 0, 1, '2026-12-31 22:05:50.692012', 1, '2026-12-31 22:05:50.692012');
--- 角色管理
insert into public.sys_permission values (1, 6, 12, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 6, 13, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 6, 14, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 6, 15, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 6, 16, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 6, 16, 0, 0, 1, '2026-12-31 22:10:55.598912', 1, '2026-12-31 22:10:55.598912');
insert into public.sys_permission values (2, 6, 15, 0, 0, 1, '2026-12-31 22:10:55.598914', 1, '2026-12-31 22:10:55.598914');
insert into public.sys_permission values (2, 6, 14, 0, 0, 1, '2026-12-31 22:10:55.598915', 1, '2026-12-31 22:10:55.598915');
insert into public.sys_permission values (2, 6, 13, 1, 0, 1, '2026-12-31 22:10:55.598916', 1, '2026-12-31 22:10:55.598916');
insert into public.sys_permission values (2, 6, 12, 0, 0, 1, '2026-12-31 22:10:55.598917', 1, '2026-12-31 22:10:55.598917');
--- 权限分配
insert into public.sys_permission values (1, 7, 30, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 7, 31, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 7, 31, 0, 0, 1, '2026-12-31 22:26:02.435632', 1, '2026-12-31 22:26:02.435632');
insert into public.sys_permission values (2, 7, 30, 1, 0, 1, '2026-12-31 22:26:02.435634', 1, '2026-12-31 22:26:02.435634');
--- 模块管理
insert into public.sys_permission values (1, 9, 17, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 9, 18, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 9, 19, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 9, 20, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 9, 21, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 9, 22, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 9, 23, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 9, 17, 0, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 9, 18, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 9, 19, 0, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 9, 20, 0, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 9, 21, 0, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 9, 22, 0, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 9, 23, 0, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
--- 菜单管理
insert into public.sys_permission values (1, 10, 24, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 10, 25, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 10, 26, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 10, 27, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 10, 28, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (1, 10, 29, 1, 0, 1, '2026-12-13 16:48:37.000000', 1, '2026-12-13 16:48:37.000000');
insert into public.sys_permission values (2, 10, 29, 0, 0, 1, '2026-12-14 18:03:31.259788', 1, '2026-12-14 18:03:31.259788');
insert into public.sys_permission values (2, 10, 28, 1, 0, 1, '2026-12-14 18:03:31.259790', 1, '2026-12-14 18:03:31.259790');
insert into public.sys_permission values (2, 10, 27, 0, 0, 1, '2026-12-14 18:03:31.259791', 1, '2026-12-14 18:03:31.259791');
insert into public.sys_permission values (2, 10, 26, 0, 0, 1, '2026-12-14 18:03:31.259793', 1, '2026-12-14 18:03:31.259793');
insert into public.sys_permission values (2, 10, 25, 1, 0, 1, '2026-12-14 18:03:31.259793', 1, '2026-12-14 18:03:31.259793');
insert into public.sys_permission values (2, 10, 24, 1, 0, 1, '2026-12-14 18:03:31.259795', 1, '2026-12-14 18:03:31.259795');

--- 菜单表数据
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (1, null, null, null, 'ion:settings-sharp', '系统管理', 0, null, 0, 0, 1, '2026-11-10 14:28:53.000000', 1, '2026-11-10 11:57:29.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (2, null, 1, null, 'ion:settings-sharp', '组织架构', 0, null, 0, 0, 1, '2026-11-10 14:28:54.000000', 1, '2026-11-10 14:28:58.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (3, null, 1, null, 'ion:settings-sharp', '权限管理', 1, null, 0, 0, 1, '2026-11-10 14:30:05.000000', 1, '2026-11-10 14:30:07.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (4, null, 1, null, 'ion:settings-sharp', '资源管理', 2, null, 0, 0, 1, '2026-11-10 14:31:03.000000', 1, '2026-11-10 14:31:08.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (5, 1, 2, '/sys/org/dept', 'mingcute:department-fill', '部门管理', 0, '/sys/org/Dept', 1, 0, 1, '2026-11-10 14:32:14.000000', 1, '2026-11-10 14:32:15.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (6, 7, 2, '/sys/org/user', 'ri:user-fill', '用户管理', 1, '/sys/org/User', 1, 0, 1, '2026-11-10 14:34:56.000000', 1, '2026-11-10 14:34:57.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (7, 12, 3, '/sys/authorization/role', 'fa6-solid:user-gear', '角色管理', 0, '/sys/authorization/Role', 1, 0, 1, '2026-11-10 14:36:32.000000', 1, '2026-11-10 14:36:35.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (8, 30, 3, '/sys/authorization/permission', 'ix:user-key', '权限分配', 1, '/sys/authorization/Permission', 1, 0, 1, '2026-11-10 14:38:39.000000', 1, '2026-11-10 14:38:41.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (9, 17, 4, '/sys/resources/module', 'tdesign:module-filled', '模块管理', 0, '/sys/resources/Module', 1, 0, 1, '2026-11-10 15:19:49.000000', 1, '2026-11-10 15:19:52.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (10, 24, 4, '/sys/resources/menu', 'fluent-mdl2:context-menu', '菜单管理', 1, '/sys/resources/Menu', 1, 0, 1, '2026-11-10 15:20:39.000000', 1, '2026-11-10 15:20:41.000000', null, null);
INSERT INTO public.sys_menu (menu_id, action_id, parent_id, path, icon, name, sort_num, component, type, version, created_by, created_time, updated_by, updated_time, deleted_by, deleted_time) VALUES (11, null, null, 'https://github.com/tanglong3bf/DrogonAdmin', 'octicon:mark-github-24', '源码地址', 1, null, 2, 0, 1, '2026-11-11 16:00:39.000000', 1, '2026-11-11 16:00:41.000000', null, null);

ALTER SEQUENCE "public"."sys_dept_dept_id_seq"
OWNED BY "public"."sys_dept"."dept_id";
SELECT setval('"public"."sys_dept_dept_id_seq"', 8, true);
ALTER SEQUENCE "public"."sys_role_role_id_seq"
OWNED BY "public"."sys_role"."role_id";
SELECT setval('"public"."sys_role_role_id_seq"', 2, true);
ALTER SEQUENCE "public"."sys_user_user_id_seq"
OWNED BY "public"."sys_user"."user_id";
SELECT setval('"public"."sys_user_user_id_seq"', 2, true);
ALTER SEQUENCE "public"."sys_module_module_id_seq"
OWNED BY "public"."sys_module"."module_id";
SELECT setval('"public"."sys_module_module_id_seq"', 10, true);
ALTER SEQUENCE "public"."sys_action_action_id_seq"
OWNED BY "public"."sys_action"."action_id";
SELECT setval('"public"."sys_action_action_id_seq"', 31, true);
ALTER SEQUENCE "public"."sys_menu_menu_id_seq"
OWNED BY "public"."sys_menu"."menu_id";
SELECT setval('"public"."sys_menu_menu_id_seq"', 11, true);

ALTER TABLE "public"."sys_dept" ADD CONSTRAINT "sys_dept_pkey" PRIMARY KEY ("dept_id");
ALTER TABLE "public"."sys_role" ADD CONSTRAINT "sys_role_pkey" PRIMARY KEY ("role_id");
ALTER TABLE "public"."sys_role_dept" ADD CONSTRAINT "sys_role_dept_pkey" PRIMARY KEY ("role_id", "dept_id");
ALTER TABLE "public"."sys_permission" ADD CONSTRAINT "sys_permission_pkey" PRIMARY KEY ("role_id", "action_id");
ALTER TABLE "public"."sys_user" ADD CONSTRAINT "sys_user_pkey" PRIMARY KEY ("user_id");
ALTER TABLE "public"."sys_user_role" ADD CONSTRAINT "sys_user_role_pkey" PRIMARY KEY ("user_id", "role_id");
ALTER TABLE "public"."sys_module" ADD CONSTRAINT "sys_module_pkey" PRIMARY KEY ("module_id");
ALTER TABLE "public"."sys_action" ADD CONSTRAINT "sys_action_pkey" PRIMARY KEY ("action_id");
ALTER TABLE "public"."sys_action_priority" ADD CONSTRAINT "sys_action_priority_pkey" PRIMARY KEY ("high_id", "low_id");
ALTER TABLE "public"."sys_menu" ADD CONSTRAINT "sys_menu_pkey" PRIMARY KEY ("menu_id");
