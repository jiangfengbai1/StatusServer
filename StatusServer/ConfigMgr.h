/*
定义了一个配置管理类 ConfigMgr 和一个辅助结构 SectionInfo，用于管理类似 INI 文件结构的配置信息。
其核心作用是：通过键值结构存储、访问和管理配置信息，支持按节（section）读取 key-value 数据，并作为单例类提供全局访问。
*/


#pragma once
#include <map>
#include <string>
#include "const.h"
#include "Singleton.h"

// 表示配置文件中一个 section（段）信息的结构体
struct SectionInfo 
{
	SectionInfo() 
	{
	}

	// 析构函数：清空 map 数据
	~SectionInfo() 
	{
		_section_datas.clear();
	}

	// 拷贝构造函数：实现深拷贝
	SectionInfo(const SectionInfo& src) 
	{
		_section_datas = src._section_datas;
	}

	// 拷贝赋值运算符重载：防止自赋值并实现深拷贝
	SectionInfo& operator = (const SectionInfo& src) 
	{
		if (&src == this) // 避免自我赋值
		{
			return *this;
		}
		this->_section_datas = src._section_datas;
		return *this;
	}

	// 存储一个 section 内所有 key-value 对的 map
	std::map<std::string, std::string> _section_datas;

	// operator[] 运算符重载：通过 key 获取对应的 value
	std::string  operator[](const std::string& key) 
	{
		if (_section_datas.find(key) == _section_datas.end()) 
		{
			return "";
		}
		// 这里可以添加一些边界检查  
		return _section_datas[key];
	}
};

//提升GateServer并发修改
class ConfigMgr :public Singleton<ConfigMgr>
{
	friend class Singleton<ConfigMgr>;
public:
	// 析构函数：清空配置数据
	~ConfigMgr() 
	{
		_config_map.clear();
	}

	// 通过 section 名称访问 section 对象
	// 若 section 不存在，则返回一个空的 SectionInfo 实例
	SectionInfo operator[](const std::string& section) 
	{
		if (_config_map.find(section) == _config_map.end()) 
		{
			return SectionInfo();
		}
		return _config_map[section];
	}

	// 拷贝赋值运算符重载，防止自赋值并复制 section 数据
	ConfigMgr& operator=(const ConfigMgr& src) 
	{
		if (&src == this) 
		{
			return *this;
		}
		this->_config_map = src._config_map;
		return *this;
	};

	// 拷贝构造函数，复制配置 map 数据
	ConfigMgr(const ConfigMgr& src) 
	{
		this->_config_map = src._config_map;
	}

	//提升GateServer并发修改
	// 获取全局唯一实例
	static ConfigMgr& Inst() 
	{
		static ConfigMgr cfg_mgr;
		return cfg_mgr;
	}

private:
	ConfigMgr();

	// 存储section和key-value对的map  
	std::map<std::string, SectionInfo> _config_map;
};
