#pragma once

#include <drogon/HttpFilter.h>
#include <string>

/**
 * @brief 登录检查过滤器：校验 JWT 并把 userId 写入请求 attributes
 *
 * 由 GlobalFilters 插件全局挂载，免鉴权路径通过其 exempt 配置排除。
 */
class LoginCheckFilter : public drogon::HttpFilter<LoginCheckFilter>
{
  public:
    void doFilter(const drogon::HttpRequestPtr &req,
                  drogon::FilterCallback &&fcb,
                  drogon::FilterChainCallback &&fccb) override;

    /// 测试鉴权：启动时由 main 调用，确定本次进程的凭据
    static void initTestAuth(bool enable, const std::string &configuredToken);

  private:
    /// 测试鉴权：本次进程的随机凭据，未启用时为空
    static std::string testAuthToken_;
};
