#include "UserCenterController.h"

using namespace std;
using namespace drogon;

Task<HttpResponsePtr> UserCenterController::updateBasicInfo(
    const HttpRequestPtr req,
    const UserInfoUpdateRequest request) const
{
    const auto userId = req->getAttributes()->get<int32_t>("userId");
    co_await userCenterService_->updateBasicInfo(userId, request);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}

Task<HttpResponsePtr> UserCenterController::changePassword(
    const HttpRequestPtr req,
    const ChangePasswordRequest request) const
{
    const auto userId = req->getAttributes()->get<int32_t>("userId");
    co_await userCenterService_->changePassword(userId, request);
    co_return HttpResponse::newHttpResponse(k204NoContent, CT_NONE);
}

Task<HttpResponsePtr> UserCenterController::uploadAvatar(
    const HttpRequestPtr req) const
{
    const auto userId = req->getAttributes()->get<int32_t>("userId");

    const auto versionStr = req->getParameter("version");
    if (!isInteger(versionStr))
    {
        LOG_WARN << "上传头像参数校验失败：version 不是整数，userId=" << userId;
        throw BusinessException("版本号必须为整数",
                                drogon::k422UnprocessableEntity);
    }
    int32_t version;
    try
    {
        version = stoi(versionStr);
    }
    catch (const std::out_of_range &)
    {
        LOG_WARN << "上传头像参数校验失败：version 超出整数范围，userId="
                 << userId;
        throw BusinessException("版本号超出整数范围",
                                drogon::k422UnprocessableEntity);
    }

    MultiPartParser parser;
    parser.parse(req);
    const auto &files = parser.getFilesMap();

    if (!files.contains("avatar"))
    {
        LOG_WARN << "上传头像参数校验失败：缺少 avatar 文件，userId=" << userId;
        throw BusinessException("缺少头像文件");
    }

    const HttpFile &avatarFile = files.at("avatar");

    string_view content = avatarFile.fileContent();
    string_view extension = avatarFile.getFileExtension();
    if (content.size() > 5 * 1024 * 1024)
    {
        LOG_WARN << "上传头像参数校验失败：文件过大，userId=" << userId
                 << ", size=" << content.size();
        throw BusinessException("头像文件过大");
    }

    if (extension != "jpg" && extension != "jpeg" && extension != "png")
    {
        LOG_WARN << "上传头像参数校验失败：不支持的格式，userId=" << userId
                 << ", extension=" << extension;
        throw BusinessException("不支持的图片格式，请改用jpg/jpeg/png");
    }

    const auto response =
        co_await userCenterService_->uploadAvatar(userId,
                                                  {.content = string(content),
                                                   .extension =
                                                       string(extension),
                                                   .md5 = avatarFile.getMd5()},
                                                  version);
    co_return toResponse(response);
}

Task<HttpResponsePtr> UserCenterController::getCurrentUser(
    const HttpRequestPtr req) const
{
    const auto userId = req->getAttributes()->get<int32_t>("userId");
    const auto userResponse = co_await userCenterService_->getCurrentUser(
        userId);
    co_return toResponse(userResponse);
}
