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
#include <map>
#include <typeindex>
#include <set>
#include"MyWebsocket.h"

/*==================================================
					前向声明
==================================================*/

class TokenAttribute; 
class Workpiece;
class Device;
class Human;

struct OutputData;

class Token;
class ExecutePlace;
class ExecuteTransition;
class ExecuteNode;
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
	//std::vector<std::pair<Vertex*, std::string>> PreVertex;
	//std::vector<std::pair<Vertex*, std::string>> PostVertex;
	std::vector<Vertex*> PreVertex_;
	std::vector<Vertex*> PostVertex_;
	std::vector<std::string> PreVertex_string;
	std::vector<std::string> PostVertex_string;
	//std::vector<std::pair<Vertex*, int>> PreVertex;
	//std::vector<std::pair<Vertex*, int>> PostVertex;

	Vertex(int n = 0) : id(n) {}
	virtual ~Vertex() = default;
};

/*==================================================
					PlaceColor
==================================================*/

enum class PlaceColor {
	Empty,					// 空的占位（explicit empty）
	Workpiece,				// 只放工件
	Device,					// 只放 AGV
	Storage,				// 只放立库资源（storage）
	OnDevice,				// AGV 上放着工件（carry_workpiece）
	InStorage,				// 工件已放入立库（workpiece_storage）
	CarryStorage			// 三元组合：AGV 搬运并占用 storage（carry_storage）
};

/*==================================================
					Place
==================================================*/

class ExecutePlace : public Vertex {
private:
	mutable std::mutex token_mutex_;

	// 条件变量用于等待IsAccepted1
	std::condition_variable accepted1_cv_;
	std::mutex accepted1_mutex_;
	std::atomic<bool> is_accepted1_{ false };

public:
	int capacity = 100; 
	PlaceColor color = PlaceColor::Empty;
	bool is_time_place = false;
	bool is_control_place = false;
	std::string human_id = "";
	float proficiency = 1.0f;			//熟练度
	int stage = 0;						//工序

	//short token = 0;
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

	ExecutePlace() : Vertex(0) {
		id_str = "";
		opc_id = nullptr;
	}
	//ExecutePlace(int n, int mark);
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
	//ExecuteTransition(int n) : Vertex(n) {
	//	id_str = "t" + std::to_string(id);
	//	opc_id = id_str.c_str();
	//}
	ExecuteTransition() : Vertex(0) {
		id_str = "";
		opc_id = nullptr;
	}
	void createOPCUANodes(UA_Server* server);

	//bool is_enable() {
	//	for (const auto& pre : PreVertex) {
	//		if (static_cast<ExecutePlace*>(pre.first)->token < pre.second)
	//			return false;
	//	}
	//	return true;
	//}

	//void fire() {
	//	if (!is_enable()) return;

	//	// 消耗前置库所的token
	//	for (const auto& pre : PreVertex) {
	//		static_cast<ExecutePlace*>(pre.first)->token -= pre.second;
	//	}

	//	// 产生后置库所的token
	//	for (const auto& post : PostVertex) {
	//		static_cast<ExecutePlace*>(post.first)->token += post.second;
	//	}
	//}

	virtual ~ExecuteTransition() = default;
};

class Token {
public:
	std::string inplace;                // 当前所在库所
	int waiting_time = 0;               // 在库所等待时间
	std::shared_ptr<TokenAttribute> token_attribute;

	Token() = default;

	Token(const std::string& inplace,
		std::shared_ptr<TokenAttribute> token_attribute,
		int waiting_time = 0)
		: inplace(inplace),
		waiting_time(waiting_time),
		token_attribute(token_attribute) {
	}

	static void print_token(const std::shared_ptr<Token>& token);

	static void print_token(const std::shared_ptr<Token>& token, std::ostream& os);
};

/*==================================================
					Node
==================================================*/

class ExecuteNode {
public:
	// Petri网标识
	std::multimap<std::string, std::shared_ptr<Token>> marking;

	//// 立库工件:计数初始化所有workpiece，int=0
	//std::unordered_map<std::shared_ptr<Workpiece>, int> workpiece_instorage_counter;

	//// 工件序列:(顺序：workpiece_id)初始化所有顺序并将id全部置为-1
	//std::vector<int> already_workpiece;

	// 时间消耗
	int cost = 0;

	//// 激发次数
	//int counter = 0;
};
/*==================================================
					PetriNet
==================================================*/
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
	//std::vector<std::unique_ptr<ExecutePlace>> Places;
	//std::vector<std::unique_ptr<ExecuteTransition>> Transitions;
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

	//--------------------petri网相关----------------------
	std::unordered_map<std::string, std::shared_ptr<ExecutePlace>>Places;				//保存的是这个petri网里所有库所的对象，格式为{"库所id": 库所对象指针}
	std::unordered_map<std::string, std::shared_ptr<ExecuteTransition>>Transitions;		//保存的是这个petri网里所有变迁的对象，格式为{ "变迁id": 变迁对象指针 }
	std::unordered_map<std::string, std::shared_ptr<Workpiece>>workpiece;
	std::unordered_map<std::string, std::shared_ptr<Device>>device;
	std::unordered_map<std::string, std::shared_ptr<Human>>humans;

	std::vector<std::string> Place_id;
	std::vector<std::string> Transition_id;
	std::shared_ptr<ExecuteNode> node;
	//---------------------初始化相关----------------------

	//std::vector<shared_ptr<Transition>> trans_group;						//需要连续激发的变迁
	//std::unordered_map<std::string, std::vector<int>> all_workpiece_pre_seq;//string为库所名（pc2_1-pc2_10,pb4_1-pb4-16以及pc4_1-pc4_10):工件加工的序列
	//std::unordered_map<std::string, int> place_workpiece_counter;			//工位对应的计数器，用于记录每个工位加工到哪里了

	//---------------------对应关系表----------------------

	std::vector<std::shared_ptr<Workpiece>>workpiece_id;					//（工件id：工件指针）（固定表）工件id找工件
	std::vector<std::string>init_door_places;								//（固定表）
	std::vector<std::string>init_grid_places;								//（固定表)
	std::vector<std::string> door_workpiece_place;							//传入的门板数组转成库所名（固定表）	（0-15：pb4_1-pb4-16）
	std::vector<std::string> grid_workpiece_place;							//传入的网格数组转成库所名（固定表）	（0-9：pc4_1-pc4-10）
	std::vector<std::string> pre_door_workpiece_place;						//传入的预装门板数组转成库所名（固定表）（0-4：pb2_1-pb2-4）
	std::vector<std::string> pre_grid_workpiece_place;						//传入的预装网格数组转成库所名（固定表）（0-9：pc2_1-pb2-10）
	std::vector<std::string> assembly_workpiece_place;						//传入的总成数组转成库所名（固定表）	（0-14：pd2_1-pd2-15）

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


	bool fire(std::shared_ptr<ExecuteTransition> trans);
	void remove_token(std::multimap<std::string, std::shared_ptr<Token>>::iterator token_iter);
	bool is_enabled(std::shared_ptr<ExecuteTransition> trans);
	void init_node();

	struct CompareLambda {
		bool operator()(const std::pair<int, std::string>& a, const std::pair<int, std::string>& b) {
			if (a.first != b.first) {
				return a.first > b.first; // lambda升序
			}
			return a.second > b.second;
		}
	};
	int compute_delay(std::shared_ptr<Token> token, const vector<vector<int>> grid_pre_workpiece_seq);

	//寻找可激发变迁  F1
	std::set<std::string>Get_possible_firable_trans(const std::multimap<std::string, std::shared_ptr<Token>>& m);//存储有token的库所其后置变迁可能是可激发变迁，并用中间变量（possible_firable_trans）存储 F1-1
	bool judge_possible_firable_trans(const std::shared_ptr<ExecuteNode>& curr_node, const std::string& trans_name);
	std::priority_queue<std::pair<int, std::string>, vector<std::pair<int, std::string>>, ExecutePetriNet::CompareLambda> search_firable_transition(std::shared_ptr<ExecuteNode>& node, const vector<vector<int>> grid_pre_workpiece_seq);
	std::unordered_map<std::string, vector<std::shared_ptr<Token>>> group_Fire(std::shared_ptr<ExecuteNode> curr_node, int lambda);
	vector<std::shared_ptr<Token>> single_Fire(const std::string& trans_name, std::shared_ptr<ExecuteNode> curr_node, int lambda, vector<vector<int>> grid_pre_workpiece_seq);


	std::shared_ptr<Token> create_token(std::string place_name, vector<std::shared_ptr<TokenAttribute>>& attrs);
	//int seq_Fire(shared_ptr<Node> node, shared_ptr<OutputData> outputdata, shared_ptr<FireObserver>& observer, shared_ptr<Petrinet>& pn);
	//void remove_token(std::shared_ptr<ExecuteNode>curr_node, std::multimap<std::string, std::shared_ptr<Token>>::iterator token_iter);
	int compute_delay(std::shared_ptr<Token> curr_token);
	int compute_lambda(const std::string& trans_name, std::shared_ptr<ExecuteNode>& curr_node);
	int compute_lambda(const std::string& trans_name, std::shared_ptr<ExecuteNode>& curr_node, const vector<vector<int>> grid_pre_workpiece_seq);

	std::shared_ptr<ExecuteNode> init_node(std::shared_ptr<ExecuteNode> node, const std::vector<std::vector<int>>& door_pre_workpiece_seq, const std::vector<std::vector<int>>& grid_pre_workpiece_seq, const vector<int>& robot_workpiece_seq);
	void init_door_workpiece(const vector<vector<int>>& door_workpiece_workplace);
	void init_grid_workpiece(const vector<vector<int>>& grid_workpiece_workplace_seq);
	void init_assembly_workpiece(const vector<vector<int>>& assembly_workpiece_workplace_seq);
	void init_robot_workpiece(const vector<int>& robot_workpiece_workplace_seq);
	void init_petrinet();

	void add_place(std::shared_ptr<ExecutePlace> place) {
		Places[place->id_str] = place;
	}
	void add_transition(std::shared_ptr<ExecuteTransition> trans) {
		Transitions[trans->id_str] = trans;
	}
	//void add_human(std::shared_ptr<Human> human) {
	//	humans[human->ID] = human;
	//}

};
