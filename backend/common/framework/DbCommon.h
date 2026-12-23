#pragma once

#include "SqlGenerator/src/SqlGenerator.h"
#include "common/util/plugins/RelationQuery/src/RelationQuery.hpp"
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/DbClient.h>

/**
 * @brief 获取默认数据库客户端（函数级 static 缓存）
 */
drogon::orm::DbClientPtr dbClient();

/**
 * @brief 获取 SqlGenerator 插件（函数级 static 缓存）
 */
tl::sql::SqlGenerator *sqlGenerator();

/**
 * @brief 获取 RelationQuery 插件（函数级 static 缓存）
 */
tl::sql::RelationQuery *relationQuery();
