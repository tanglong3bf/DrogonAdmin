#include "application/org/user/UserCqrsRepo.h"

#include "adapter/driven/persistence/ScopeCriteria.h"
#include "common/util/AttrUtils.hpp"
#include "common/util/rangesUtils.hpp"
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/Criteria.h>
#include <ranges>

using namespace std;
using namespace drogon;
using namespace drogon::orm;
using namespace drogon_model::drogon_admin_db;
using namespace drogon_admin;

Task<size_t> UserCqrsRepo::countByQueryReq(const UserQueryRequest &request,
                                           const Criteria &scopeCriteria) const
{
    Criteria criteria = buildCriteria(request) && scopeCriteria;
    co_return co_await userMapper().count(criteria);
}

// 可用插件重构？？？
Task<PaginatedResponse<UserResponse>> UserCqrsRepo::getUserPage(
    const UserQueryRequest &request,
    const DataScope &dataScope,
    const AttributesPtr &attr) const
{
    const auto scopeCriteria = buildScopeCriteria(dataScope,
                                                  SysUser::Cols::_dept_id,
                                                  SysUser::Cols::_user_id);
    const size_t count = co_await countByQueryReq(request, scopeCriteria);
    if (count == 0)
    {
        co_return PaginatedResponse<UserResponse>{1, request.pageSize(), 0, {}};
    }

    const size_t maxPage =
        (count + request.pageSize() - 1) / request.pageSize();
    const size_t page = maxPage < request.page() ? maxPage : request.page();
    if (page != request.page())
    {
        addWarning(attr, "查询页码超出范围，已自动调整到最后一页");
    }

    const auto sysUserList =
        co_await userMapper()
            .orderBy(SysUser::Cols::_user_id)
            .paginate(page, request.pageSize())
            .findBy(buildCriteria(request) && scopeCriteria);
    auto userList = buildUserList(sysUserList);
    // 获取用户id列表
    vector<std::int32_t> userIdList{};
    for (const auto &user : userList)
    {
        userIdList.push_back(*user.userId());
    }

    const auto userRolesList = co_await userRoleMapper().findBy(
        Criteria{SysUserRole::Cols::_user_id, CompareOperator::In, userIdList});
    for (auto &user : userList)
    {
        user.restoreRoles(userRolesList |
                          views::filter([&user](const SysUserRole &ur) {
                              return ur.getValueOfUserId() == user.userId();
                          }) |
                          ranges_utils::to<vector<SysUserRole>>());
    }
    co_return PaginatedResponse<UserResponse>{page,
                                              request.pageSize(),
                                              count,
                                              buildUserResponseList(userList)};
}

Criteria UserCqrsRepo::buildCriteria(const UserQueryRequest &request) const
{
    Criteria criteria{SysUser::Cols::_deleted_by, CompareOperator::IsNull};
    if (request.username())
    {
        criteria = criteria && Criteria{SysUser::Cols::_username,
                                        CompareOperator::Like,
                                        "%" + *request.username() + "%"};
    }
    if (request.nickname())
    {
        criteria = criteria && Criteria{SysUser::Cols::_nickname,
                                        CompareOperator::Like,
                                        "%" + *request.nickname() + "%"};
    }
    if (request.sex())
    {
        criteria = criteria && Criteria{SysUser::Cols::_sex,
                                        static_cast<int16_t>(*request.sex())};
    }
    if (request.deptId())
    {
        criteria =
            criteria && Criteria{SysUser::Cols::_dept_id, *request.deptId()};
    }
    if (request.phoneNumber())
    {
        criteria = criteria && Criteria{SysUser::Cols::_phone_number,
                                        CompareOperator::Like,
                                        "%" + *request.phoneNumber() + "%"};
    }
    if (request.email())
    {
        criteria = criteria && Criteria{SysUser::Cols::_email,
                                        CompareOperator::Like,
                                        "%" + *request.email() + "%"};
    }
    if (request.status())
    {
        criteria =
            criteria && Criteria{SysUser::Cols::_status,
                                 static_cast<int16_t>(*request.status())};
    }
    return criteria;
}

vector<User> UserCqrsRepo::buildUserList(
    const vector<SysUser> &sysUserList) const
{
    vector<User> userList;
    for (const auto &sysUser : sysUserList)
    {
        userList.push_back(User{sysUser});
    }
    return userList;
}

vector<UserResponse> UserCqrsRepo::buildUserResponseList(
    const vector<User> &userList) const
{
    vector<UserResponse> userResponseList;
    for (const auto &user : userList)
    {
        userResponseList.push_back(UserResponse{user});
    }
    return userResponseList;
}

inline CoroMapper<SysUser> UserCqrsRepo::userMapper()
{
    static CoroMapper<SysUser> userMapper{app().getDbClient()};
    return userMapper;
}

inline CoroMapper<SysUserRole> UserCqrsRepo::userRoleMapper()
{
    static CoroMapper<SysUserRole> userRoleMapper{app().getDbClient()};
    return userRoleMapper;
}
