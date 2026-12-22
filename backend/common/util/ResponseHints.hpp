#pragma once

#include <string>
#include <trantor/utils/Logger.h>
#include <vector>

/**
 * @brief 响应提示收集器（message/warning/error）：
 *        控制器创建，业务链路追加，最终写入响应体
 */
class ResponseHints
{
  public:
    void addMessage(const std::string &message)
    {
        LOG_INFO << "响应信息：" << message;
        messages_.push_back(message);
    }

    void addWarning(const std::string &warning)
    {
        LOG_WARN << "响应警告：" << warning;
        warnings_.push_back(warning);
    }

    void addError(const std::string &error)
    {
        LOG_ERROR << "响应报错：" << error;
        errors_.push_back(error);
    }

    const std::vector<std::string> &messages() const
    {
        return messages_;
    }

    const std::vector<std::string> &warnings() const
    {
        return warnings_;
    }

    const std::vector<std::string> &errors() const
    {
        return errors_;
    }

  private:
    std::vector<std::string> messages_;
    std::vector<std::string> warnings_;
    std::vector<std::string> errors_;
};
