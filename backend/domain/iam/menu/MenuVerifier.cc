#include "MenuVerifier.h"

#include "common/exception/BusinessException.h"

using namespace std;
using namespace drogon;
using namespace drogon::orm;

Task<> MenuVerifier::verifyMenuIsDirectory(const int32_t menuId) const
{
    const auto menu = co_await menuRepository_->getById(menuId);
    if (!menu)
    {
        LOG_WARN << "菜单校验失败：指定的菜单id不存在，menuId=" << menuId;
        throw BusinessException("指定的菜单id不存在");
    }
    if (!menu->isDirectory())
    {
        LOG_WARN << "菜单校验失败：指定的菜单不是目录，menuId=" << menuId;
        throw BusinessException("指定的菜单不是目录", drogon::k409Conflict);
    }
}

Task<> MenuVerifier::verifyMenuNameNotDuplicated(
    const string &name,
    const optional<int32_t> &parentId) const
{
    const auto count =
        co_await menuRepository_->countNameByParentId(name, parentId);
    if (count > 0)
    {
        LOG_WARN << "菜单校验失败：同级下已存在同名菜单，name=" << name
                 << ", parentId="
                 << (parentId ? to_string(parentId.value()) : "(null)");
        throw BusinessException("同级下已存在同名菜单", drogon::k409Conflict);
    }
}

Task<> MenuVerifier::verifyActionNotUsed(
    const vector<std::int32_t> &actionIds) const
{
    const auto count = co_await menuRepository_->countByActionIds(actionIds);
    if (count > 0)
    {
        LOG_WARN << "菜单校验失败：功能已被使用，actionIds 数量="
                 << actionIds.size();
        throw BusinessException("功能已被使用", drogon::k409Conflict);
    }
}

Task<> MenuVerifier::verifyParentNotSelfOrDescendant(
    const int32_t menuId,
    const int32_t parentId) const
{
    if (co_await menuRepository_->isAncestorOrSelf(menuId, parentId))
    {
        LOG_WARN << "菜单校验失败：不能将菜单移动到自身或其子菜单下，menuId="
                 << menuId << ", parentId=" << parentId;
        throw BusinessException("不能将菜单移动到自身或其子菜单下",
                                drogon::k409Conflict);
    }
}

Task<> MenuVerifier::verifyNoSubMenu(const int32_t menuId) const
{
    const auto count = co_await menuRepository_->countSubMenu(menuId);
    if (count > 0)
    {
        LOG_WARN << "菜单校验失败：存在子菜单，无法删除，menuId=" << menuId;
        throw BusinessException("存在子菜单，无法删除", drogon::k409Conflict);
    }
}
