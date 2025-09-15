#pragma once

//单例模式的主要作用在于确保一个类在整个程序运行期间只有一个实例，并提供一个全局访问点。
//全局唯一实例：通过控制实例的创建，确保整个程序中该类只有一个对象，避免资源浪费和多重初始化问题。
//统一的访问接口：提供一个静态方法（如 GetInstance()）来获取这个唯一的实例，使得其他模块可以方便地访问这个实例，而无需反复创建对象。
//线程安全：在上述代码中，使用了 std::call_once 和 std::once_flag 来保证在多线程环境下只初始化一次实例，确保线程安全。
//集中管理资源：单例模式常用于管理全局共享资源（如配置管理、日志记录、数据库连接等），这样可以统一管理和协调访问这些资源。

#include <memory> //提供智能指针（如 std::shared_ptr、std::unique_ptr）和其他内存管理工具，帮助自动管理动态分配的内存，防止内存泄漏。
#include <mutex> //提供了多种互斥量和锁，用于实现线程同步和互斥访问，保证多线程环境下的数据安全。
#include <iostream> //提供了标准输入输出流，用于控制台输入输出。

template <typename T>
class Singleton
{
protected:
	Singleton() = default;//声明了默认构造函数，并将其设为 protected，只能在类的内部或子类中构造实例，外部无法直接创建。
	Singleton(const Singleton<T>&) = delete;//删除了拷贝构造函数，禁止通过拷贝构造来创建单例对象的副本
	Singleton& operator=(const Singleton<T>& st) = delete;//删除了赋值运算符，禁止将一个单例对象赋值给另一个对象

	static std::shared_ptr<T> _instance;//声明了一个静态成员变量，用于保存单例对象的指针
public:
	static std::shared_ptr<T> GetInstance()
	{
		static std::once_flag s_flag;//声明了一个静态局部变量，用于保证在多线程环境下只初始化一次实例
        std::call_once(s_flag, [&]() {_instance = std::shared_ptr<T>(new T); });
		//这个 lambda 表达式的作用是：在调用时将全局或静态变量 _instance 初始化为指向新创建 T 对象的 shared_ptr。
		// [&]	表示通过引用捕获当前作用域中的所有变量
		// ()	表示这个 lambda 表达式不接受任何参数。
		return _instance;
	}

	void PrintAddress() 
	{
        std::cout << _instance.get() << std::endl;//打印出单例对象实例的内存地址。
	}

	~Singleton() 
	{
		std::cout << "this is singleton destruct" << std::endl;
	}
};

template <typename T>
std::shared_ptr<T> Singleton<T>::_instance = nullptr;


