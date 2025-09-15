#include "AsioIOServicePool.h"

AsioIOServicePool::AsioIOServicePool(std::size_t size) :
	//初始化成员列表
	_ioServices(size), _works(size), _nextIOService(0)
{
	//初始化每一个 io_context 对应的 executor_work_guard；保持它不自动退出。
	for (std::size_t i = 0; i < size; ++i)
	{
		//_works[i] = std::unique_ptr<Work>(new Work(_ioServices[i]));
		//在boost1.66之后，io_context::work被移除，使用executor_work_guard替代
		_works[i] = std::make_unique<Work>(boost::asio::make_work_guard(_ioServices[i]));
	}

	//为每个 io_context 启动一个独立的线程，并在线程中运行它的事件循环 run()
	for (std::size_t i = 0; i < _ioServices.size(); ++i)
	{
		_threads.emplace_back([this, i]()
			{
				_ioServices[i].run();
			});
	}
}

//析构函数，释放线程与资源
AsioIOServicePool::~AsioIOServicePool()
{
	Stop();
	std::cout << "AsioIOServicePool destruct" << std::endl;
}

//获取一个 io_context（采用轮询方式返回），用于执行异步任务
boost::asio::io_context& AsioIOServicePool::GetIOService()
{
	auto& service = _ioServices[_nextIOService++];// 取出当前索引的 io_context，并自增
	if (_nextIOService == _ioServices.size()) // 如果到末尾，就从头再来
	{
		_nextIOService = 0;
	}
	return service;
}

void AsioIOServicePool::Stop() 
{
	//因为仅仅执行work.reset并不能让iocontext从run的状态中退出
	//当iocontext已经绑定了读或写的监听事件后，还需要手动stop该服务。
	// 直接通过 _ioServices 停止每个 io_context
	for (auto& io_service : _ioServices)
	{
		io_service.stop();  // 停止 io_context停止它当前的事件循环
	}

	for (auto& work : _works) 
	{
		//把服务先停止
		//work->get_io_context().stop();//boost::asio::executor_work_guard 没有 get_io_context() 方法
		work.reset(); //在不需要继续执行任务时，必须调用 reset() 来释放 work_guard，从而让 io_context 退出 run()。
	}

	for (auto& t : _threads)
	{
		t.join();//确保主线程在退出之前，等待每一个子线程完成。即使子线程在 stop() 后已经停止处理任务，join() 仍然会确保它们正确地完成清理工作并退出。
	}
}