#include "RedisMgr.h"
#include "const.h"
#include "ConfigMgr.h"


RedisMgr::RedisMgr() {
	auto& gCfgMgr = ConfigMgr::Inst();
	auto host = gCfgMgr["Redis"]["Host"];
	auto port = gCfgMgr["Redis"]["Port"];
	auto pwd = gCfgMgr["Redis"]["Passwd"];
	//连接池方式
	_con_pool.reset(new RedisConPool(5, host.c_str(), atoi(port.c_str()), pwd.c_str()));

	//// 使用封装的方法连接
	//if (!Connect(host, atoi(port.c_str()))) {
	//	std::cerr << "Redis connect error" << std::endl;
	//	return;
	//}

	//// 使用封装的方法认证
	//if (!pwd.empty() && !Auth(pwd)) {
	//	std::cerr << "Redis auth failed" << std::endl;
	//}
}


//析构函数
RedisMgr::~RedisMgr()
{
	Close();
}

//连接操作（注释掉采用连接池方式）
//bool RedisMgr::Connect(const std::string& host, int port)
//{
//	this->_connect = redisConnect(host.c_str(), port);
//
//	// 检查是否成功分配了 Redis 上下文
//	if (this->_connect == NULL) {
//		std::cout << "Redis connection failed: Could not allocate Redis context" << std::endl;
//		return false;
//	}
//
//	// 检查 Redis 返回的错误信息
//	if (this->_connect->err) {
//		std::cout << "Redis connection error: " << this->_connect->errstr << " at " << host << ":" << port << std::endl;
//		redisFree(this->_connect);  // 释放资源
//		this->_connect = NULL;  // 清空指针
//		return false;
//	}
//
//	std::cout << "Successfully connected to Redis at " << host << ":" << port << std::endl;
//	return true;
//}

bool RedisMgr::SelectDB(redisContext* context, int db_index) {
	// 调用 RedisConPool 的 SelectDB 方法
	return _con_pool->SelectDB(context, db_index);
}

//获取key对应的value
bool RedisMgr::Get(const std::string& key, std::string& value, int db_index )
{
	std::cout << "[DEBUG] RedisMgr::Get() start, key = " << key << std::endl;
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		std::cout << "[ERROR] Failed to get Redis connection from pool" << std::endl;
		return false;
	}
	std::cout << "[DEBUG] Got Redis connection, now sending GET command" << std::endl;

	std::cout << "[DEBUG] Begin to call redisCommand..." << std::endl;
	auto reply = (redisReply*)redisCommand(connect, "GET %s", key.c_str());
	std::cout << "[DEBUG] Finished redisCommand" << std::endl;
	if (reply == NULL) {
		std::cout << "[ GET  " << key << " ] failed" << std::endl;
		_con_pool->returnConnection(connect);
		return false;
	}
	//this->_reply = (redisReply*)redisCommand(this->_connect, "GET %s", key.c_str());
	//if (this->_reply == NULL) 
	//{
	//	std::cout << "[ GET  " << key << " ] failed" << std::endl;
	//	FreeReply();
	//	return false;
	//}

	// 检查键是否不存在
	//if (this->_reply->type == REDIS_REPLY_NIL) {
	//	std::cout << "[ GET " << key << " ] failed (Key does not exist)" << std::endl;
	//	FreeReply();
	//	return false;  // 键不存在
	//}

	if (reply->type != REDIS_REPLY_STRING) {
		std::cout << "[ GET  " << key << " ] failed" << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//if (this->_reply->type != REDIS_REPLY_STRING) {
	//	std::cout << "[ GET  " << key << " ] failed" << std::endl;
	//	FreeReply();
	//	return false;
	//}

	value = reply->str;
	freeReplyObject(reply);
	//value = this->_reply->str;
	//FreeReply();

	std::cout << "Succeed to execute command [ GET " << key << "  ]" << std::endl;
	_con_pool->returnConnection(connect);
	return true;
}

//设置key对应的value
bool RedisMgr::Set(const std::string& key, const std::string& value, int db_index) {
	//执行redis命令行
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}

	auto reply = (redisReply*)redisCommand(connect, "SET %s %s", key.c_str(), value.c_str());
	//如果返回NULL则说明执行失败
	if (NULL == reply)
	{
		std::cout << "Execut command [ SET " << key << "  " << value << " ] failure ! " << std::endl;
		//freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//this->_reply = (redisReply*)redisCommand(this->_connect, "SET %s %s", key.c_str(), value.c_str());
	////如果返回NULL则说明执行失败
	//if (NULL == this->_reply)
	//{
	//	std::cout << "Execut command [ SET " << key << "  " << value << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}

	//如果返回NULL则说明执行失败
	if (NULL == reply)
	{
		std::cout << "Execut command [ SET " << key << "  " << value << " ] failure ! " << std::endl;
		//freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//如果执行失败则释放连接
	//if (!(this->_reply->type == REDIS_REPLY_STATUS && (strcmp(this->_reply->str, "OK") == 0 || strcmp(this->_reply->str, "ok") == 0)))
	//{
	//	std::cout << "Execut command [ SET " << key << "  " << value << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}

	//执行成功 释放redisCommand执行后返回的redisReply所占用的内存
	freeReplyObject(reply);
	//freeReplyObject(this->_reply);
	std::cout << "Execut command [ SET " << key << "  " << value << " ] success ! " << std::endl;
	_con_pool->returnConnection(connect);// 释放连接
	return true;
}

//密码认证
//bool RedisMgr::Auth(const std::string& password)
//{
//	this->_reply = (redisReply*)redisCommand(this->_connect, "AUTH %s", password.c_str());
//	if (this->_reply->type == REDIS_REPLY_ERROR) {
//		std::cout << "认证失败" << std::endl;
//		//执行成功 释放redisCommand执行后返回的redisReply所占用的内存
//		FreeReply();
//		return false;
//	}
//	else {
//		//执行成功 释放redisCommand执行后返回的redisReply所占用的内存
//		FreeReply();
//		std::cout << "认证成功" << std::endl;
//		return true;
//	}
//}


//左侧push
bool RedisMgr::LPush(const std::string& key, const std::string& value, int db_index)
{
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}

	auto reply = (redisReply*)redisCommand(connect, "LPUSH %s %s", key.c_str(), value.c_str());
	if (NULL == reply)
	{
		std::cout << "Execut command [ LPUSH " << key << "  " << value << " ] failure ! " << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//this->_reply = (redisReply*)redisCommand(this->_connect, "LPUSH %s %s", key.c_str(), value.c_str());
	//if (NULL == this->_reply)
	//{
	//	std::cout << "Execut command [ LPUSH " << key << "  " << value << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}

	if (reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
		std::cout << "Execut command [ LPUSH " << key << "  " << value << " ] failure ! " << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//if (this->_reply->type != REDIS_REPLY_INTEGER || this->_reply->integer <= 0) {
	//	std::cout << "Execut command [ LPUSH " << key << "  " << value << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}

	std::cout << "Execut command [ LPUSH " << key << "  " << value << " ] success ! " << std::endl;
	//FreeReply();
	freeReplyObject(reply);
	_con_pool->returnConnection(connect);
	return true;
}

//左侧pop
bool RedisMgr::LPop(const std::string& key, std::string& value, int db_index) {
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}

	auto reply = (redisReply*)redisCommand(connect, "LPOP %s ", key.c_str());
	if (reply == nullptr) {
		std::cout << "Execut command [ LPOP " << key << " ] failure ! " << std::endl;
		_con_pool->returnConnection(connect);
		return false;
	}
	if (reply->type == REDIS_REPLY_NIL) {
		std::cout << "Execut command [ LPOP " << key << " ] failure ! " << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//this->_reply = (redisReply*)redisCommand(this->_connect, "LPOP %s ", key.c_str());
	//if (_reply == nullptr || _reply->type == REDIS_REPLY_NIL) {
	//	std::cout << "Execut command [ LPOP " << key << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}

	value = reply->str;
	//value = _reply->str;
	std::cout << "Execut command [ LPOP " << key << " ] success ! " << std::endl;
	freeReplyObject(reply);
	_con_pool->returnConnection(connect);
	//FreeReply();
	return true;
}

//右侧push
bool RedisMgr::RPush(const std::string& key, const std::string& value, int db_index) {
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}

	auto reply = (redisReply*)redisCommand(connect, "RPUSH %s %s", key.c_str(), value.c_str());
	if (NULL == reply)
	{
		std::cout << "Execut command [ RPUSH " << key << "  " << value << " ] failure ! " << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//this->_reply = (redisReply*)redisCommand(this->_connect, "RPUSH %s %s", key.c_str(), value.c_str());
	//if (NULL == this->_reply)
	//{
	//	std::cout << "Execut command [ RPUSH " << key << "  " << value << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}

	if (reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
		std::cout << "Execut command [ RPUSH " << key << "  " << value << " ] failure ! " << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//if (this->_reply->type != REDIS_REPLY_INTEGER || this->_reply->integer <= 0) {
	//	std::cout << "Execut command [ RPUSH " << key << "  " << value << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}

	std::cout << "Execut command [ RPUSH " << key << "  " << value << " ] success ! " << std::endl;
	freeReplyObject(reply);
	_con_pool->returnConnection(connect);
	//FreeReply();
	return true;
}

//右侧pop
bool RedisMgr::RPop(const std::string& key, std::string& value, int db_index) {
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}

	auto reply = (redisReply*)redisCommand(connect, "RPOP %s ", key.c_str());
	if (reply == nullptr) {
		std::cout << "Execut command [ RPOP " << key << " ] failure ! " << std::endl;
		_con_pool->returnConnection(connect);
		return false;
	}
	if (reply->type == REDIS_REPLY_NIL) {
		std::cout << "Execut command [ RPOP " << key << " ] failure ! " << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//this->_reply = (redisReply*)redisCommand(this->_connect, "RPOP %s ", key.c_str());
	//if (_reply == nullptr || _reply->type == REDIS_REPLY_NIL) {
	//	std::cout << "Execut command [ RPOP " << key << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}

	value = reply->str;
	//value = _reply->str;
	std::cout << "Execut command [ RPOP " << key << " ] success ! " << std::endl;
	freeReplyObject(reply);
	_con_pool->returnConnection(connect);
	//FreeReply();
	return true;
}

//HashSet操作
bool RedisMgr::HSet(const std::string& key, const std::string& hkey, const std::string& value, int db_index) {
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}
	
	auto reply = (redisReply*)redisCommand(connect, "HSET %s %s %s", key.c_str(), hkey.c_str(), value.c_str());
	if (reply == nullptr) {
		std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << value << " ] failure ! " << std::endl;
		_con_pool->returnConnection(connect);
		return false;
	}
	if (reply->type != REDIS_REPLY_INTEGER) {
		std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << value << " ] failure ! " << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//this->_reply = (redisReply*)redisCommand(this->_connect, "HSET %s %s %s", key.c_str(), hkey.c_str(), value.c_str());
	//if (_reply == nullptr || _reply->type != REDIS_REPLY_INTEGER) {
	//	std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << value << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}
	std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << value << " ] success ! " << std::endl;
	freeReplyObject(reply);
	_con_pool->returnConnection(connect);
	//FreeReply();
	return true;
}

bool RedisMgr::HSet(const char* key, const char* hkey, const char* hvalue, size_t hvaluelen, int db_index)
{
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}

	const char* argv[4];
	size_t argvlen[4];
	argv[0] = "HSET";
	argvlen[0] = 4;
	argv[1] = key;
	argvlen[1] = strlen(key);
	argv[2] = hkey;
	argvlen[2] = strlen(hkey);
	argv[3] = hvalue;
	argvlen[3] = hvaluelen;

	auto reply = (redisReply*)redisCommandArgv(connect, 4, argv, argvlen);
	if (reply == nullptr) {
		std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << hvalue << " ] failure ! " << std::endl;
		_con_pool->returnConnection(connect);
		return false;
	}

	if (reply->type != REDIS_REPLY_INTEGER) {
		std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << hvalue << " ] failure ! " << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	/*this->_reply = (redisReply*)redisCommandArgv(this->_connect, 4, argv, argvlen);
	if (_reply == nullptr || _reply->type != REDIS_REPLY_INTEGER) {
		std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << hvalue << " ] failure ! " << std::endl;
		FreeReply();
		return false;
	}*/

	std::cout << "Execut command [ HSet " << key << "  " << hkey << "  " << hvalue << " ] success ! " << std::endl;
	freeReplyObject(reply);
	_con_pool->returnConnection(connect);
	//FreeReply();
	return true;
}

//HGet操作：Redis 中用来操作 哈希类型（Hash） 的命令之一。
std::string RedisMgr::HGet(const std::string& key, const std::string& hkey, int db_index)
{
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return "";
	}
	const char* argv[3];
	size_t argvlen[3];
	argv[0] = "HGET";
	argvlen[0] = 4;
	argv[1] = key.c_str();
	argvlen[1] = key.length();
	argv[2] = hkey.c_str();
	argvlen[2] = hkey.length();

	auto reply = (redisReply*)redisCommandArgv(connect, 3, argv, argvlen);
	if (reply == nullptr) {
		std::cout << "Execut command [ HGet " << key << " " << hkey << "  ] failure ! " << std::endl;
		_con_pool->returnConnection(connect);
		return "";
	}

	if (reply->type == REDIS_REPLY_NIL) {
		freeReplyObject(reply);
		std::cout << "Execut command [ HGet " << key << " " << hkey << "  ] failure ! " << std::endl;
		_con_pool->returnConnection(connect);
		return "";
	}
	/*this->_reply = (redisReply*)redisCommandArgv(this->_connect, 3, argv, argvlen);
	if (this->_reply == nullptr || this->_reply->type == REDIS_REPLY_NIL) {
		FreeReply();
		std::cout << "Execut command [ HGet " << key << " " << hkey << "  ] failure ! " << std::endl;
		return "";
	}*/

	std::string value = reply->str;
	freeReplyObject(reply);
	_con_pool->returnConnection(connect);
	//std::string value = this->_reply->str;
	//FreeReply();
	std::cout << "Execut command [ HGet " << key << " " << hkey << " ] success ! " << std::endl;
	return value;
}

//Del 操作
bool RedisMgr::Del(const std::string& key, int db_index)
{
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}

	auto reply = (redisReply*)redisCommand(connect, "DEL %s", key.c_str());
	if (reply == nullptr) {
		std::cout << "Execut command [ Del " << key << " ] failure ! " << std::endl;
		_con_pool->returnConnection(connect);
		return false;
	}

	if (reply->type != REDIS_REPLY_INTEGER) {
		std::cout << "Execut command [ Del " << key << " ] failure ! " << std::endl;
		freeReplyObject(reply);
		_con_pool->returnConnection(connect);
		return false;
	}
	//this->_reply = (redisReply*)redisCommand(this->_connect, "DEL %s", key.c_str());
	//if (this->_reply == nullptr || this->_reply->type != REDIS_REPLY_INTEGER) {
	//	std::cout << "Execut command [ Del " << key << " ] failure ! " << std::endl;
	//	FreeReply();
	//	return false;
	//}

	std::cout << "Execut command [ Del " << key << " ] success ! " << std::endl;
	freeReplyObject(reply);
	_con_pool->returnConnection(connect);
	//FreeReply();
	return true;
}

//判断键值是否存在
bool RedisMgr::ExistsKey(const std::string& key, int db_index)
{
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}

	auto reply = (redisReply*)redisCommand(connect, "exists %s", key.c_str());
	if (reply == nullptr) {
		std::cout << "Not Found [ Key " << key << " ]  ! " << std::endl;
		_con_pool->returnConnection(connect);
		return false;
	}

	if (reply->type != REDIS_REPLY_INTEGER || reply->integer == 0) {
		std::cout << "Not Found [ Key " << key << " ]  ! " << std::endl;
		_con_pool->returnConnection(connect);
		freeReplyObject(reply);
		return false;
	}
	/*this->_reply = (redisReply*)redisCommand(this->_connect, "exists %s", key.c_str());
	if (this->_reply == nullptr || this->_reply->type != REDIS_REPLY_INTEGER || this->_reply->integer == 0) {
		std::cout << "Not Found [ Key " << key << " ]  ! " << std::endl;
		FreeReply();
		return false;
	}*/

	std::cout << " Found [ Key " << key << " ] exists ! " << std::endl;
	freeReplyObject(reply);
	_con_pool->returnConnection(connect);
	//FreeReply();
	return true;
}

bool RedisMgr::HDel(const std::string& key, const std::string& field, int db_index)
{
	auto connect = _con_pool->getConnection(db_index);
	if (connect == nullptr) {
		return false;
	}

	//在const.h中定义defer
	Defer defer([&connect, this]() {
		_con_pool->returnConnection(connect);
		});

	redisReply* reply = (redisReply*)redisCommand(connect, "HDEL %s %s", key.c_str(), field.c_str());
	if (reply == nullptr) {
		std::cerr << "HDEL command failed" << std::endl;
		return false;
	}

	bool success = false;
	if (reply->type == REDIS_REPLY_INTEGER) {
		success = reply->integer > 0;
	}

	freeReplyObject(reply);
	return success;
}

//关闭连接
//void RedisMgr::Close()
//{
//	// 确保清理 _reply 和 _connect 的资源
//	FreeReply();  // 清理 _reply 内存
//	if (_connect) {
//		redisFree(_connect);
//		_connect = nullptr;
//	}
//}

//// 封装一个释放内存的函数
//void RedisMgr::FreeReply()
//{
//	if (_reply) {
//		freeReplyObject(_reply);
//		_reply = nullptr;  // 防止重复释放
//	}
//}

