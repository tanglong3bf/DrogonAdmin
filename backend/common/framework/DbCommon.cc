#include "common/framework/DbCommon.h"

drogon::orm::DbClientPtr dbClient()
{
    static const drogon::orm::DbClientPtr dbClient_ =
        drogon::app().getDbClient();
    return dbClient_;
}

tl::sql::SqlGenerator *sqlGenerator()
{
    static const auto sqlGenerator_ =
        drogon::app().getPlugin<tl::sql::SqlGenerator>();
    return sqlGenerator_;
}

tl::sql::RelationQuery *relationQuery()
{
    static const auto relationQuery_ =
        drogon::app().getPlugin<tl::sql::RelationQuery>();
    return relationQuery_;
}
