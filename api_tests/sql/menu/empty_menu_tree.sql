TRUNCATE TABLE "public"."sys_menu" RESTART IDENTITY;

SELECT setval('"public"."sys_menu_menu_id_seq"', 1, false);
