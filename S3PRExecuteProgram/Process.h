#pragma once
#include "ExecutePetri.h"

#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <memory>
#include <utility>
#include <stdexcept>

using namespace std;

/*==================================================
					前向声明
==================================================*/
class Place;
class Transition;
class SpaceZone;
class Workpiece;
class Device;
class Storage;
class Human;

/*==================================================
					SpaceZone
==================================================*/

class SpaceZone {
public:
	std::string ID;//身份标识
	std::map<std::string, std::vector<std::vector<std::vector<float>>>> boundary_position;			//空间区域边界位置，(位置ID,3维向量（x,y,z）)表示
	std::map<std::string, std::vector<std::vector<std::vector<float>>>> in;							//空间区域入口位置，(位置ID,3维向量（x,y,z）)表示
	std::map<std::string, std::vector<std::vector<std::vector<float>>>> out;						//空间区域出口位置，(位置ID,3维向量（x,y,z）)表示
	std::map<std::string, shared_ptr<Place>>places;													//库所状态{托肯类型：数量}

	// 1. 默认构造函数（无参）：初始化ID为空字符串，容器默认空，智能指针nullptr
	SpaceZone() : ID("") {}

	// 2. 带参构造函数（仅初始化核心ID）：适合快速创建对象
	SpaceZone(const std::string& id) : ID(id) {}

	// 3. 全参构造函数（按需初始化所有核心成员）：适合复杂场景
	SpaceZone(const std::string& id,
		const std::map<std::string, std::vector<std::vector<std::vector<float>>>>& boundary,
		const std::map<std::string, std::vector<std::vector<std::vector<float>>>>& in_pos,
		const std::map<std::string, std::vector<std::vector<std::vector<float>>>>& out_pos,
		const std::map<std::string, shared_ptr<Place>>& ps)
		: ID(id), boundary_position(boundary), in(in_pos), out(out_pos), places(ps) {
	}
};

/*==================================================
					Workpiece
==================================================*/

class Workpiece {
public:
	// 标识信息
	std::string ID;							//身份标识
	std::string name_id;					//K0
	std::string order_id;					//订单号（同一订单最好一起加工）
	std::string serial_id;					//系列号（同一系列号的工件是一样的，同一系列号的网格部分同时加工多个）
	int numid;								//数字id

	// 工艺流程	
	std::vector<std::string> process_flow;	// 工作流程<工序名称，所需设备名称>

	// 位置
	shared_ptr<SpaceZone> space_zone;		//所处空间区域
	shared_ptr<Place> place;				//所处库所

	std::unordered_map<std::string, std::string> assemble_place;		//(分支点库所：加工库所)

	// 加工
	int robot_work = -1;					//机器人加工顺序(-1为还未分配)
	std::vector<int> per_worktime;			//vector[stage] = 对应工序的加工时间

	Workpiece() = default;

	Workpiece(const std::string& ID) :ID(ID) {}

	Workpiece(const std::string& ID,
		int numid, int robot_work,
		const std::vector<int>& per_worktime)
		:ID(ID), robot_work(robot_work), numid(numid), per_worktime(per_worktime) {
	}

	void print_workpiece() const;
};

/*==================================================
					Device
==================================================*/

class Device {
public:
	std::string ID;													//身份标识
	shared_ptr<Place> place;										//所处库所
	int TimeInPlace;												// 在库所内的停留时间
	std::vector<pair<std::string, shared_ptr<Transition>>>schedule;	//工作流程调度<工序名称，变迁对象指针>

	// 1. 默认构造函数（无参）
	Device() : ID(""), TimeInPlace(0) {}

	// 2. 核心参数构造函数（初始化ID）
	Device(const string& id) : ID(id), TimeInPlace(0) {}

	// 3. 全参构造函数（复杂场景）
	Device(const string& id,
		const shared_ptr<Place>& p,
		int time_in_p,
		const vector<pair<string, shared_ptr<Transition>>>& sch)
		: ID(id), place(p), TimeInPlace(time_in_p), schedule(sch) {
	}

	~Device() = default;
};

/*==================================================
					Storage
==================================================*/

class Storage {
public:
	std::string ID;			//身份标识
	int TimeInPlace;		// 在库所内的停留时间

	Storage(const string& id) : ID(id), TimeInPlace(0) {}
};

/*==================================================
					TokenAttribute
==================================================*/

class TokenAttribute {
public:
	//对应库所颜色
	PlaceColor color;

	//属性指针
	shared_ptr<Workpiece> workpiece;
	shared_ptr<Device> device;
	shared_ptr<Storage> storage;

	TokenAttribute(PlaceColor color,
		shared_ptr<Workpiece> workpiece,
		shared_ptr<Device> device,
		shared_ptr<Storage> storage)
		:color(color), workpiece(workpiece), device(device), storage(storage) {
	}

	//string和颜色类型转换，用于txt的读写
	static string color_to_string(PlaceColor c)
	{
		switch (c) {
		case PlaceColor::Workpiece:		return "Workpiece";
		case PlaceColor::Device:		return "Device";
		case PlaceColor::Storage:		return "Storage";
		case PlaceColor::CarryStorage:	return"CarryStorage";
		case PlaceColor::OnDevice:		return"OnDevice";
		case PlaceColor::InStorage:		return"InStorage";
		case PlaceColor::Empty:			return"Empty";
		default:						return "Empty";
		}
	}

	static inline PlaceColor string_to_place_color(const std::string& s)
	{
		if (s == "Empty")          return PlaceColor::Empty;
		if (s == "Workpiece")      return PlaceColor::Workpiece;
		if (s == "Device")         return PlaceColor::Device;
		if (s == "Storage")        return PlaceColor::Storage;
		if (s == "OnDevice")       return PlaceColor::OnDevice;
		if (s == "InStorage")      return PlaceColor::InStorage;
		if (s == "CarryStorage")   return PlaceColor::CarryStorage;

		throw std::runtime_error("Unknown PlaceColor string: " + s);
	}
};

/*==================================================
					Human
==================================================*/

class Human {
public:
	std::string ID;					//身份标识
	float proficiency;				//人员熟练度
	std::string place_name;
	shared_ptr<Place> place;		//所处库所
	Human() = default;
};

