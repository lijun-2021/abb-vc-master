#pragma once
#include "opcua.h"
#include "input.h"
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <algorithm>
#include <memory>
#include"MyWebsocket.h"

// 前向声明
class ExecutePlace;
class ExecuteTransition;
class ExecutePetriNet;

// 全局变量声明
extern UA_Server* server;
extern ExecutePetriNet* globalPetriNet;

// 监控项回调上下文结构
struct MonitoredItemContext {
	ExecutePlace* place;
	enum NodeType {
		IS_LIVE,
		IS_ACCEPTED1
	} nodeType;
};

class Vertex {
public:
	int id;
	bool enable = false;
	std::vector<std::pair<Vertex*, int>> PreVertex;
	std::vector<std::pair<Vertex*, int>> PostVertex;

	Vertex(int n = 0) : id(n) {}
	virtual ~Vertex() = default;
};

class ExecutePetriNet {
private:
	std::mutex data_mutex_;
	std::condition_variable data_cv_;
	std::atomic<bool> data_ready_{ false };

	// 条件变量用于等待库所就绪
	std::condition_variable place_ready_cv_;
	std::mutex place_ready_mutex_;
	std::unordered_map<int, bool> place_ready_flags_;

	// 服务器运行标志
	std::atomic<bool> server_running_{ false };
	std::atomic<bool> server_stop_requested_{ false };

	void stop_monitor_internal();

public:
	std::vector<std::unique_ptr<ExecutePlace>> Places;
	std::vector<std::unique_ptr<ExecuteTransition>> Transitions;
	std::vector<int> markings;
	std::vector<int> goal;
	std::vector<int> optimal_path;
	bool sendlock = false;
	//std::string d3_message;
	bool executelock = true;

	std::thread petri_thread;
	std::thread opcua_thread;
	//std::thread d3_thread;

	// 添加监控线程相关成员
	std::thread monitor_thread;
	std::atomic<bool> monitor_running_{ false };
	std::mutex monitor_mutex_;
	std::condition_variable monitor_cv_;

	// 添加监控函数
	void run_place_monitor();
	void resetPlaceIdWhenLive(ExecutePlace* place);
	void stop_monitor();


	ExecutePetriNet() = default;

	// 数据操作
	void read_data();
	void run_opcua_server();
	void run_petri_logic();
	void execute_program();
	void stop_program();
	//void d3_play();

	// 监控项管理
	void setupMonitoredItems();
	void notifyPlaceReady(int placeId, bool ready);
	bool waitForPlaceReady(int placeId, int timeout_ms = 5000);

	// 资源管理
	void cleanupResources();

	// 服务器状态
	bool isServerRunning() const { return server_running_; }
	void requestServerStop();

	~ExecutePetriNet() {
		stop_program();
	}
};

class ExecutePlace : public Vertex {
private:
	mutable std::mutex token_mutex_;

	// 条件变量用于等待IsAccepted1
	std::condition_variable accepted1_cv_;
	std::mutex accepted1_mutex_;
	std::atomic<bool> is_accepted1_{ false };

public:
	short token = 0;
	float delay = 0;
	std::string id_str;
	const char* opc_id;

	UA_NodeId UA_Islive = UA_NODEID_NULL;
	UA_NodeId UA_Isaccepted2 = UA_NODEID_NULL;
	UA_NodeId UA_IsPlaceId = UA_NODEID_NULL;
	UA_NodeId UA_Isaccepted1 = UA_NODEID_NULL;

	// 监控项上下文
	std::unique_ptr<MonitoredItemContext> ctxIsLive;
	std::unique_ptr<MonitoredItemContext> ctxIsAccepted1;

	// 监控项ID
	UA_UInt32 monitoredItemId_IsLive = 0;
	UA_UInt32 monitoredItemId_IsAccepted1 = 0;

	ExecutePlace(int n, int mark);
	virtual ~ExecutePlace();

	void low_exc();
	bool judge_islive();

	// IsAccepted1状态管理
	void setAccepted1(bool value);
	bool readAccpect1();
	void writeAccpect2();

	// OPC UA节点管理
	void createOPCUANodes(UA_Server* server);
	UA_StatusCode createMonitoredItems(UA_Server* server);
	void deleteMonitoredItems(UA_Server* server);
	void cleanup();
};

class ExecuteTransition : public Vertex {
public:
	
	// OPC UA节点管理
	UA_NodeId UA_TranId = UA_NODEID_NULL;
	std::string id_str;
	const char* opc_id;
	ExecuteTransition(int n) : Vertex(n) {
		id_str = "t" + std::to_string(id);
		opc_id = id_str.c_str();
	}
	void createOPCUANodes(UA_Server* server);

	bool is_enable() {
		for (const auto& pre : PreVertex) {
			if (static_cast<ExecutePlace*>(pre.first)->token < pre.second)
				return false;
		}
		return true;
	}

	void fire() {
		if (!is_enable()) return;

		// 消耗前置库所的token
		for (const auto& pre : PreVertex) {
			static_cast<ExecutePlace*>(pre.first)->token -= pre.second;
		}

		// 产生后置库所的token
		for (const auto& post : PostVertex) {
			static_cast<ExecutePlace*>(post.first)->token += post.second;
		}
	}

	virtual ~ExecuteTransition() = default;
};