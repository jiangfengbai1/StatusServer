#pragma once

/*
	MysqlMgr
主要职责	作为服务层（Service Layer）的数据库管理器，对接逻辑层（Logic Layer），统一管理数据库访问,
作用1	对外屏蔽 MysqlDao 的细节，提供更高层次、更简单的数据库访问接口（比如注册、登录、查用户等）。
作用2	以单例模式存在，确保整个系统中只有一个数据库管理者实例（避免重复创建 Dao，浪费连接资源）
*/

#include "const.h"
#include "MysqlDao.h"
#include "Singleton.h"

class MysqlMgr : public Singleton<MysqlMgr>
{
	friend class Singleton<MysqlMgr>;
public:
	~MysqlMgr();
	int RegUser(const std::string& name, const std::string& email, const std::string& pwd);
	bool CheckEmail(const std::string& name, const std::string& email);
	bool UpdatePwd(const std::string& name, const std::string& pwd);
	bool CheckPwd(const std::string& name, const std::string& pwd, UserInfo& userInfo);
private:
	MysqlMgr();
	MysqlDao  _dao;
};

