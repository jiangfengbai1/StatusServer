/*
	公共头文件（常量配置和通用工具定义）
	引入常用库和命名空间；全局配置管理器声明；错误码定义 enum ErrorCodes；延迟执行工具类 Defer；宏定义
*/

#pragma once

#include <iostream>
#include <boost/beast/http.hpp>		//包含 HTTP 协议的解析和处理功能。
#include <boost/beast.hpp>		// 包含 Beast 库的所有功能，包括 HTTP、WebSocket 等
#include <boost/asio.hpp>		// 包含 Asio 网络库，用于异步 I/O 操作（如 TCP 连接）

#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/ini_parser.hpp>
#include <boost/filesystem.hpp>

#include <json/json.h>				// JSON 解析库
#include <json/value.h>				// JSON 值类型
#include <json/reader.h>			// JSON 读取器

#include <jdbc/mysql_driver.h>
#include <jdbc/mysql_connection.h>
#include <jdbc/cppconn/prepared_statement.h>
#include <jdbc/cppconn/resultset.h>
#include <jdbc/cppconn/statement.h>
#include <jdbc/cppconn/exception.h>

#include <memory>
#include <queue>


namespace beast = boost::beast;        // 定义 beast 作为 boost::beast 的别名，便于使用 Beast 库
namespace http = beast::http;           // 定义 http 作为 boost::beast::http 的别名，便于处理 HTTP 相关功能
namespace net = boost::asio;           // 定义 net 作为 boost::asio 的别名，简化 Asio 库的使用
using tcp = boost::asio::ip::tcp;      // 定义 tcp 作为 boost::asio::ip::tcp 的别名，表示 TCP 协议

class ConfigMgr;
extern ConfigMgr gCfgMgr;	//声明全局变量 gCfgMgr，表示配置管理器的实例

//定义了一个名为 ErrorCodes 的 枚举类型（enum），它的作用是用来统一管理程序中的错误码
enum ErrorCodes {
	Success = 0,
	Error_Json = 1001,  //Json解析错误
	RPCFailed = 1002,  //RPC请求错误
	VarifyExpired = 1003, //验证码过期
	VarifyCodeErr = 1004, //验证码错误
	UserExist = 1005,       //用户已经存在
	PasswdErr = 1006,    //密码错误
	EmailNotMatch = 1007,  //邮箱不匹配
	PasswdUpFailed = 1008,  //更新密码失败
	PasswdInvalid = 1009,   //密码更新失败
	TokenInvalid = 1010,   //Token失效
	UidInvalid = 1011,  //uid无效
};

// Defer类
class Defer {
public:
	// 接受一个lambda表达式或者函数指针
	Defer(std::function<void()> func) : func_(func) {}

	// 析构函数中执行传入的函数
	~Defer() {
		func_();
	}

private:
	std::function<void()> func_;
};

#define CODEPREFIX  "code_"
// 这种情况下不适合使用 using namespace std;，因为在使用 Boost.Asio 和 Boost.Beast 时，
// 许多符号（如 bind、placeholders::_1、string、timeout）可能与 标准库（std） 产生冲突。
