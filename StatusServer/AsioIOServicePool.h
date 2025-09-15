#pragma once
/*
AsioIOServicePool 的主要任务是通过 Boost.Asio 提供的异步操作机制，管理 I/O 操作的线程池。
这使得你可以异步地处理 I/O 请求，比如发送网络请求、读写文件、处理套接字等，而不会阻塞线程。
主要作用：它是一个 I/O 服务线程池，用于管理多个 io_context 实例，每个 io_context 运行在独立的线程中，负责处理异步操作。
线程池管理：AsioIOServicePool 会根据需要创建多个线程，每个线程对应一个 io_context，这些线程会异步执行一些任务，如：
网络请求的处理（例如异步发送 HTTP 请求、gRPC 请求）。
文件 I/O 操作。
其他异步事件驱动的操作。
异步任务调度：通过 io_context::run()，每个线程可以处理它所管理的异步任务，确保在多个线程间并行执行，避免阻塞主线程。
*/



#include <vector>
#include <boost/asio.hpp>
#include "Singleton.h"  // 自定义的单例模板类
#include <iostream>

// IO服务线程池类，基于Boost.Asio实现，并采用单例模式管理
class AsioIOServicePool : public Singleton<AsioIOServicePool>
{
	// 让 Singleton 能访问 AsioIOServicePool 的私有构造函数
	friend Singleton<AsioIOServicePool>;

public:
	// 类型别名：Boost 的 IO 服务类
	using IOService = boost::asio::io_context;

	//using Work = boost::asio::io_context::work;//在boost1.66之后被移除
	// Boost 1.66以后，work机制改为 executor_work_guard，用于保持 io_context 活跃
	using Work = boost::asio::executor_work_guard<boost::asio::io_context::executor_type>;

	// 用unique_ptr智能指针包装work_guard，方便自动释放资源
	using WorkPtr = std::unique_ptr<Work>;

	// 析构函数，释放线程与资源
	~AsioIOServicePool();

	// 禁用拷贝构造和赋值（保持单例模式）
	AsioIOServicePool(const AsioIOServicePool&) = delete;
	AsioIOServicePool& operator=(const AsioIOServicePool&) = delete;

	// 获取一个 io_context（采用轮询方式返回），用于执行异步任务
	boost::asio::io_context& GetIOService();

	// 停止所有的 io_context，并等待所有线程退出
	void Stop();

private:
	// 私有构造函数：创建指定数量的 io_context 和线程（默认2个）
	AsioIOServicePool(std::size_t size = 2);

	// 存放多个 io_context，每个代表一个异步执行环境
	std::vector<IOService> _ioServices;

	// 保活器：对应每个 io_context，防止其因任务完成而自动退出
	std::vector<WorkPtr> _works;

	// 对应线程集合：每个线程负责运行一个 io_context::run()
	std::vector<std::thread> _threads;

	// 当前轮询的下标：用于实现 round-robin 调度策略
	std::size_t _nextIOService;
};


