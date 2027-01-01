#pragma once

#include <drogon/HttpResponse.h>
#include <json/value.h>
#include <string_view>

/**
 * @brief 上传头像响应
 */
struct UploadAvatarResponse
{
    explicit UploadAvatarResponse(std::string_view filePath)
        : filePath_{filePath}
    {
    }

    Json::Value toJson() const;

  private:
    std::string filePath_;  ///< 头像路径
};

namespace drogon
{
template <>
HttpResponsePtr toResponse(const UploadAvatarResponse &response);
}  // namespace drogon
