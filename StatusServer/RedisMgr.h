/*
	RedisConPool 类的设计思路是正确的，连接池、健康检查、连接复用等功能都已完成，但可以考虑在析构函数中调用 ClearConnections 确保资源清理。

	RedisMgr 类将 Redis 连接池封装得很好，支持基本的 Redis 操作方法。需要注意确保连接池的线程安全性。

	健康检查机制可以根据实际需求调整检查间隔和重试策略，以减少重连操作对性能的影响。
*/

#pragma once

#include <queue>
#include <atomic>
#include <mutex>
#include <memory>

#include "const.h"
#include "Singleton.h"
#include "hiredis.h"

//封装连接池
class RedisConPool {
public:
	RedisConPool(size_t poolSize, const char* host, int port, const char* pwd)
		: poolSize_(poolSize), host_(host), port_(port), pwd_(pwd), b_stop_(false), counter_(0), db_index(-1) {
		for (size_t i = 0; i < poolSize_; ++i) {
			auto* context = redisConnect(host, port);
			if (context == nullptr || context->err != 0) {
				if (context != nullptr) {
					redisFree(context);
				}
				continue;
			}

			auto reply = (redisReply*)redisCommand(context, "AUTH %s", pwd);
			if (reply->type == REDIS_REPLY_ERROR) {
				std::cout << "认证失败" << std::endl;
				//执行成功 释放redisCommand执行后返回的redisReply所占用的内存
				freeReplyObject(reply);
				continue;
			}

			//执行成功 释放redisCommand执行后返回的redisReply所占用的内存
			freeReplyObject(reply);
			std::cout << "认证成功" << std::endl;
			connections_.push(context);
		}

		//线程安全检查
		check_thread_ = std::thread([this]() {
			while (!b_stop_) {
				counter_++;
				if (counter_ >= 60) {
					checkThread();
					counter_ = 0;
				}

				std::this_thread::sleep_for(std::chrono::seconds(1)); // 每隔 30 秒发送一次 PING 命令
			}
			});
	}

	~RedisConPool() {
		//std::lock_guard<std::mutex> lock(mutex_);
		//while (!connections_.empty()) {
		//	connections_.pop();// ❌ 只是弹出，没有释放资源！
		//}
	}

	//正确释放资源
	void ClearConnections() {
		std::lock_guard<std::mutex> lock(mutex_);
		while (!connections_.empty()) {
			auto* context = connections_.front();
			redisFree(context);
			connections_.pop();
		}
	}

	bool SelectDB(redisContext* context, int db_index) {
		if (context == nullptr) {
			std::cerr << "Invalid Redis context." << std::endl;
			return false;
		}

		redisReply* reply = (redisReply*)redisCommand(context, "SELECT %d", db_index);
		if (reply == nullptr || reply->type == REDIS_REPLY_ERROR) {
			std::cerr << "Failed to select Redis database." << std::endl;
			return false;
		}

		freeReplyObject(reply);
		return true;
	}

	redisContext* getConnection(int db_index = -1) {
		std::unique_lock<std::mutex> lock(mutex_);
		cond_.wait(lock, [this] {
			if (b_stop_) {
				return true;
			}
			return !connections_.empty();
			});

		// 如果停止则直接返回空指针
		if (b_stop_) {
			return nullptr;
		}

		// 获取连接
		auto* context = connections_.front();
		connections_.pop();

		// 如果传入的 db_index >= 0，选择数据库
		if (db_index >= 0) {
			SelectDB(context, db_index);  // 选择数据库
		}

		return context;
	}

	void returnConnection(redisContext* context) {
		std::lock_guard<std::mutex> lock(mutex_);
		if (b_stop_) {
			return;
		}
		connections_.push(context);
		cond_.notify_one();
	}

	void Close() {
		b_stop_ = true;
		cond_.notify_all();
		//
		check_thread_.join();
	}

private:
	// 每 60 秒自动巡检 Redis 连接池，修复坏连接，保持池内连接都是可用状态。
	void checkThread() {
		std::lock_guard<std::mutex> lock(mutex_); // 加锁防止并发访问连接池

		if (b_stop_) {
			// 如果标志位为停止，则直接返回
			return;
		}

		auto pool_size = connections_.size(); // 当前连接池中连接数量

		// 遍历所有连接进行健康检查
		for (int i = 0; i < pool_size && !b_stop_; i++) {
			auto* context = connections_.front(); // 取出连接
			connections_.pop(); // 从队列中移除连接临时处理

			try {
				// 向 Redis 发送 PING 命令，测试连接是否存活
				auto reply = (redisReply*)redisCommand(context, "PING");

				if (!reply) {
					// 如果没有返回结果，说明连接已失效
					std::cout << "redis ping failed" << std::endl;
					connections_.push(context); // 仍将该连接放回连接池，等待后续处理（可优化）
					continue;
				}

				// 如果返回了 reply，释放内存
				freeReplyObject(reply);

				// 连接正常，重新加入连接池
				connections_.push(context);
			}
			catch (std::exception& exp) {
				// 捕获执行 ping 时抛出的异常
				std::cout << "Error keeping connection alive: " << exp.what() << std::endl;

				// 当前连接无效，释放它
				redisFree(context);

				// 尝试重连
				context = redisConnect(host_, port_);
				if (context == nullptr || context->err != 0) {
					// 如果重连失败，释放并跳过
					if (context != nullptr) {
						redisFree(context);
					}
					continue;
				}

				// 尝试重新认证
				auto reply = (redisReply*)redisCommand(context, "AUTH %s", pwd_);
				if (reply->type == REDIS_REPLY_ERROR) {
					std::cout << "认证失败" << std::endl;
					freeReplyObject(reply);
					continue;
				}

				// 认证成功，释放 reply
				freeReplyObject(reply);
				std::cout << "认证成功" << std::endl;

				// 将新连接重新放回连接池
				connections_.push(context);
			}
		}
	}

	std::atomic<bool> b_stop_;// 用于控制连接池是否停止运行（包括定时检查线程）
	size_t poolSize_;// 连接池中允许的最大连接数
	const char* host_;// Redis 服务器地址（IP 或域名）
	const char* pwd_;// Redis 连接密码
	int port_;// Redis 端口号
	std::queue<redisContext*> connections_;// 存放可复用的 redisContext* 连接对象的队列（连接池）
	std::mutex mutex_;// 互斥锁，用于保护连接池资源的并发访问
	std::condition_variable cond_;// 条件变量，配合连接池阻塞等待/唤醒使用（如等待连接可用）

	std::thread  check_thread_;// 后台线程，用于定期检查连接池中连接的可用性（PING）
	int counter_;// 计时器（单位：秒），用于触发周期性检查逻辑
	int db_index;// 数据库索引（如果需要选择数据库）
};


class RedisMgr : public Singleton<RedisMgr>,
	public std::enable_shared_from_this<RedisMgr>
{
	friend class Singleton<RedisMgr>;
public:
	~RedisMgr();
	//bool Connect(const std::string& host, int port);注释掉，采用连接池方式

	bool Get(const std::string& key, std::string& value, int db_index = 0);
	bool Set(const std::string& key, const std::string& value, int db_index = 0);

	//bool Auth(const std::string& password);注释掉，在连接池中进行认证
	bool LPush(const std::string& key, const std::string& value, int db_index = 0);
	bool LPop(const std::string& key, std::string& value,int db_index = 0);
	bool RPush(const std::string& key, const std::string& value, int db_index = 0);
	bool RPop(const std::string& key, std::string& value, int db_index = 0);

	bool HSet(const std::string& key, const std::string& hkey, const std::string& value, int db_index = 0);
	bool HSet(const char* key, const char* hkey, const char* hvalue, size_t hvaluelen, int db_index = 0);
	std::string HGet(const std::string& key, const std::string& hkey, int db_index = 0);
	bool HDel(const std::string& key, const std::string& field, int db_index = 0);

	bool Del(const std::string& key, int db_index = 0);
	bool ExistsKey(const std::string& key, int db_index = 0);
	void Close() {
		_con_pool->Close();
		_con_pool->ClearConnections();
	}
	bool SelectDB(redisContext* context, int db_index);
	//void Close();
	//void FreeReply();
private:
	RedisMgr();
	//int default_db_index_ = 0;  // 默认选择 db0

	//redisContext* _connect;
	//redisReply* _reply;

	std::unique_ptr<RedisConPool>  _con_pool;
};

