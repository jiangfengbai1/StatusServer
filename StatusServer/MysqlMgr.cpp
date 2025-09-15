#include "MysqlMgr.h"

// 析构函数
MysqlMgr::~MysqlMgr()
{
    // 如果需要清理资源，可以在这里进行，当前没有特殊清理操作
}

// 用户注册方法
int MysqlMgr::RegUser(const std::string& name, const std::string& email, const std::string& pwd)
{
    // 调用 Dao 层的注册接口
    return _dao.RegUser(name, email, pwd);
}

bool MysqlMgr::CheckEmail(const std::string& name, const std::string& email) {
    return _dao.CheckEmail(name, email);
}

bool MysqlMgr::UpdatePwd(const std::string& name, const std::string& pwd) {
    return _dao.UpdatePwd(name, pwd);
}

bool MysqlMgr::CheckPwd(const std::string& name, const std::string& pwd, UserInfo& userInfo) {
    return _dao.CheckPwd(name, pwd, userInfo);
}

// 构造函数
MysqlMgr::MysqlMgr()
{
    // 构造函数可以初始化其他资源，当前没有额外的初始化操作
}
