#pragma once

#include "DrAdminObject.hpp"
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/DbClient.h>
#include <drogon/utils/coroutine.h>
#include <exception>
#include <memory>

/**
 * @brief 事务会话句柄（即 drogon 事务客户端）
 */
using Tx = drogon::orm::DbClientPtr;

/**
 * @brief 工作单元：封装事务的开起/提交/回滚机制，
 *        应用层只需声明原子性边界
 */
class UnitOfWork : public DrAdminObject<UnitOfWork>
{
  public:
    template <typename Work>
    drogon::Task<> execute(Work &&work) const
    {
        const auto trans =
            co_await drogon::app().getDbClient()->newTransactionCoro();
        try
        {
            co_await work(trans);
        }
        catch (const std::exception &e)
        {
            LOG_WARN << "事务执行失败，已回滚：" << e.what();
            trans->rollback();
            throw;
        }
    }
};

using UnitOfWorkPtr = std::shared_ptr<UnitOfWork>;
