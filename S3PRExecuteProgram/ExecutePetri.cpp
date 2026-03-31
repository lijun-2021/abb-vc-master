#include "ExecutePetri.h"
#include "Process.h"
#include "read_json.h"
#include <open62541.h>
#include <chrono>
#include <csignal>

// 全局变量定义
UA_Server* server = nullptr;
ExecutePetriNet* globalPetriNet = nullptr;

// 辅助函数：安全写入布尔值到OPC UA节点
static UA_StatusCode writeBoolToNode(UA_Server* server, const UA_NodeId& nodeId, UA_Boolean value) {
	if (!server || UA_NodeId_isNull(&nodeId)) {
		return UA_STATUSCODE_BADINTERNALERROR;
	}

	UA_Variant variant;
	UA_Variant_init(&variant);
	UA_Variant_setScalarCopy(&variant, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);

	UA_StatusCode status = UA_Server_writeValue(server, nodeId, variant);
	UA_Variant_clear(&variant);

	return status;
}

// 参数回调函数（完全匹配open62541的typedef）
static void dataChangeNotificationCallback2(UA_Server* server,
	UA_UInt32 monitoredItemId,
	void* monitoredItemContext,
	const UA_NodeId* nodeId,
	void* nodeContext,
	UA_UInt32 attributeId,
	const UA_DataValue* value) {

	// 标记未使用的参数以避免警告
	(void)nodeId;
	(void)nodeContext;
	(void)attributeId;

	if (!monitoredItemContext || !value) return;

	MonitoredItemContext* ctx = static_cast<MonitoredItemContext*>(monitoredItemContext);
	ExecutePlace* place = ctx->place;

	if (!place) return;

	// 检查是否有新值
	if (!value->hasValue || value->value.type != &UA_TYPES[UA_TYPES_BOOLEAN]) {
		return;
	}

	UA_Boolean newValue = *(UA_Boolean*)value->value.data;

	switch (ctx->nodeType)
	{
	case MonitoredItemContext::IS_LIVE: {
		// IsLive节点值变化
		if (newValue == UA_TRUE) {
			if (globalPetriNet) {
				globalPetriNet->notifyPlaceReady(place->id, true);
				//std::cout << "place->id:" << place->id << std::endl;
			}

			// 写入IsAccepted2
			UA_StatusCode status = writeBoolToNode(server, place->UA_Isaccepted2, UA_TRUE);
			if (status != UA_STATUSCODE_GOOD) {
				UA_LOG_WARNING(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
					"Failed to write IsAccepted2 for place %d: %s",
					place->id, UA_StatusCode_name(status));
			}
			writeBoolToNode(server, place->UA_IsPlaceId, UA_FALSE);

		}
		break;
	}

	case MonitoredItemContext::IS_ACCEPTED1: {
		// IsAccepted1节点值变化
		if (newValue == UA_TRUE) {
			place->setAccepted1(true);
		}
		break;
	}
	}
}

ExecutePlace::~ExecutePlace() {
	//cleanup();
}

void ExecutePlace::cleanup() {
	// 清理监控项上下文
	if (ctxIsLive) {
		ctxIsLive.reset();
	}

	if (ctxIsAccepted1) {
		ctxIsAccepted1.reset();
	}

	// 只有在NodeId有效时才清理
	if (!UA_NodeId_isNull(&UA_Islive)) {
		UA_NodeId_clear(&UA_Islive);
		UA_NodeId_init(&UA_Islive);
	}

	if (!UA_NodeId_isNull(&UA_Isaccepted2)) {
		UA_NodeId_clear(&UA_Isaccepted2);
		UA_NodeId_init(&UA_Isaccepted2);
	}

	if (!UA_NodeId_isNull(&UA_IsPlaceId)) {
		UA_NodeId_clear(&UA_IsPlaceId);
		UA_NodeId_init(&UA_IsPlaceId);
	}

	if (!UA_NodeId_isNull(&UA_Isaccepted1)) {
		UA_NodeId_clear(&UA_Isaccepted1);
		UA_NodeId_init(&UA_Isaccepted1);
	}
}

void ExecutePlace::createOPCUANodes(UA_Server* server) {
	if (!server) return;

	// 创建OPC UA节点
	UA_Islive = addIsliveBoolenVariable(server, false, opc_id);
	UA_Isaccepted2 = addIsaccepted2BoolenVariable(server, false, opc_id);
	UA_IsPlaceId = addIsPlaceIdBoolenVariable(server, false, opc_id);
	UA_Isaccepted1 = addIsPlaceAcceptedBoolenVariable(server, false, opc_id);

	// 分配监控项上下文
	ctxIsLive = std::make_unique<MonitoredItemContext>();
	ctxIsLive->place = this;
	ctxIsLive->nodeType = MonitoredItemContext::IS_LIVE;

	ctxIsAccepted1 = std::make_unique<MonitoredItemContext>();
	ctxIsAccepted1->place = this;
	ctxIsAccepted1->nodeType = MonitoredItemContext::IS_ACCEPTED1;
}

UA_StatusCode ExecutePlace::createMonitoredItems(UA_Server* server) {
	if (!server) {
		return UA_STATUSCODE_BADINTERNALERROR;
	}

	UA_StatusCode retval = UA_STATUSCODE_GOOD;

	// 创建IsLive监控项
	if (!UA_NodeId_isNull(&UA_Islive) && ctxIsLive) {
		UA_MonitoredItemCreateRequest monRequestLive = UA_MonitoredItemCreateRequest_default(UA_Islive);
		monRequestLive.requestedParameters.samplingInterval = 100.0; // 100ms采样间隔
		monRequestLive.requestedParameters.queueSize = 100000000;
		monRequestLive.requestedParameters.discardOldest = UA_TRUE;
		monRequestLive.monitoringMode = UA_MONITORINGMODE_REPORTING;

		UA_MonitoredItemCreateResult resultLive = UA_Server_createDataChangeMonitoredItem(
			server,
			UA_TIMESTAMPSTORETURN_BOTH,
			monRequestLive,
			(void*)ctxIsLive.get(),
			dataChangeNotificationCallback2);

		if (resultLive.statusCode == UA_STATUSCODE_GOOD) {
			monitoredItemId_IsLive = resultLive.monitoredItemId;
			std::cout << "Created monitored item for IsLive of place p" << id
				<< ", ID: " << monitoredItemId_IsLive << std::endl;
		}
		else {
			retval = resultLive.statusCode;
			std::cerr << "Failed to create monitored item for IsLive of place p" << id
				<< ": " << UA_StatusCode_name(resultLive.statusCode) << std::endl;
		}

		UA_MonitoredItemCreateResult_clear(&resultLive);
	}

	// 创建IsAccepted1监控项
	if (!UA_NodeId_isNull(&UA_Isaccepted1) && ctxIsAccepted1) {
		UA_MonitoredItemCreateRequest monRequestAccepted1 = UA_MonitoredItemCreateRequest_default(UA_Isaccepted1);
		monRequestAccepted1.requestedParameters.samplingInterval = 100.0;
		monRequestAccepted1.requestedParameters.queueSize = 10000000;
		monRequestAccepted1.requestedParameters.discardOldest = UA_TRUE;
		monRequestAccepted1.monitoringMode = UA_MONITORINGMODE_REPORTING;

		UA_MonitoredItemCreateResult resultAccepted1 = UA_Server_createDataChangeMonitoredItem(
			server,
			UA_TIMESTAMPSTORETURN_BOTH,
			monRequestAccepted1,
			(void*)ctxIsAccepted1.get(),
			dataChangeNotificationCallback2);

		if (resultAccepted1.statusCode == UA_STATUSCODE_GOOD) {
			monitoredItemId_IsAccepted1 = resultAccepted1.monitoredItemId;
			std::cout << "Created monitored item for IsAccepted1 of place p" << id
				<< ", ID: " << monitoredItemId_IsAccepted1 << std::endl;
		}
		else {
			retval = resultAccepted1.statusCode;
			std::cerr << "Failed to create monitored item for IsAccepted1 of place p" << id
				<< ": " << UA_StatusCode_name(resultAccepted1.statusCode) << std::endl;
		}

		UA_MonitoredItemCreateResult_clear(&resultAccepted1);
	}

	return retval;
}

void ExecutePlace::deleteMonitoredItems(UA_Server* server) {
	if (!server) return;
	// 监控项会在服务器关闭时自动清理
	monitoredItemId_IsLive = 0;
	monitoredItemId_IsAccepted1 = 0;
}

void ExecutePlace::low_exc() {
	if (delay < 0.1f)
	{
		std::cout << "Execute p" << id << std::endl;
		return;
	}

	if (!server || UA_NodeId_isNull(&UA_IsPlaceId)) {
		UA_LOG_WARNING(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
			"Cannot write to UA_IsPlaceId: server or node is null for p%d", id);
		return;
	}

	UA_StatusCode status = writeBoolToNode(server, UA_IsPlaceId, UA_TRUE);
	if (status != UA_STATUSCODE_GOOD) {
		UA_LOG_ERROR(UA_Log_Stdout, UA_LOGCATEGORY_SERVER,
			"Failed to write value to UA_IsPlaceId for p%d: %s",
			id, UA_StatusCode_name(status));
	}

	std::cout << "Execute p" << id << std::endl;

}

bool ExecutePlace::judge_islive() {
	//if (delay < 0.1f) return true;
	if (!is_time_place) return true;

	return globalPetriNet ? globalPetriNet->waitForPlaceReady(id, 5000) : false;
}

void ExecutePlace::setAccepted1(bool value) {
	std::lock_guard<std::mutex> lock(accepted1_mutex_);
	is_accepted1_.store(value);
	if (value) {
		accepted1_cv_.notify_all();
	}
}

bool ExecutePlace::readAccpect1() {
	if (delay < 0.1f) return true;

	std::unique_lock<std::mutex> lock(accepted1_mutex_);

	// 检查是否已经有值
	if (is_accepted1_.load()) {
		is_accepted1_.store(false);
		return true;
	}

	// 等待条件变量，最多等待5秒
	if (accepted1_cv_.wait_for(lock, std::chrono::milliseconds(5000),
		[this]() { return is_accepted1_.load(); })) {
		is_accepted1_.store(false);
		return true;
	}

	return false;
}

void ExecutePlace::writeAccpect2() {
	if (!server || UA_NodeId_isNull(&UA_Isaccepted2)) {
		UA_LOG_WARNING(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
			"Cannot write to IsAccepted2: server or node is null for p%d", id);
		return;
	}

	UA_StatusCode status = writeBoolToNode(server, UA_Isaccepted2, UA_TRUE);
	if (status != UA_STATUSCODE_GOOD) {
		UA_LOG_WARNING(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
			"Failed to write to IsAccepted2 for p%d: %s", id, UA_StatusCode_name(status));
	}
}

// ==================== ExecutePetriNet 实现 ====================

void ExecutePetriNet::notifyPlaceReady(int placeId, bool ready) {
	std::lock_guard<std::mutex> lock(place_ready_mutex_);
	place_ready_flags_[placeId] = ready;
	if (ready) {
		place_ready_cv_.notify_all();
	}
}

bool ExecutePetriNet::waitForPlaceReady(int placeId, int timeout_ms) {
	std::unique_lock<std::mutex> lock(place_ready_mutex_);

	auto it = place_ready_flags_.find(placeId);
	if (it != place_ready_flags_.end() && it->second) {
		place_ready_flags_[placeId] = false;
		return true;
	}

	if (place_ready_cv_.wait_for(lock, std::chrono::milliseconds(timeout_ms),
		[this, placeId]() {
			auto it = place_ready_flags_.find(placeId);
			return it != place_ready_flags_.end() && it->second;
		})) {
		place_ready_flags_[placeId] = false;
		return true;
	}

	//std::cerr << "Timeout waiting for place " << placeId << " to be ready" << std::endl;
	return false;
}

void ExecutePetriNet::setupMonitoredItems() {
	if (!server) {
		std::cerr << "Cannot setup monitored items: server is null" << std::endl;
		return;
	}

	std::cout << "Setting up monitored items for " << Places.size() << " places..." << std::endl;

	for (auto& place : Places) {
		if (place.second) {
			// 首先创建OPC UA节点
			place.second->createOPCUANodes(server);

			// 然后创建监控项
			UA_StatusCode status = place.second->createMonitoredItems(server);
			if (status != UA_STATUSCODE_GOOD) {
				std::cerr << "Failed to create monitored items for place p"
					<< place.second->id << ": " << UA_StatusCode_name(status) << std::endl;
			}
			else {
				std::cout << "Successfully created monitored items for place p"
					<< place.second->id << std::endl;
			}
		}
	}
	//for (auto& tran : Transitions) {
	//	if (tran->id == 4 || tran->id == 9)
	//	{
	//		tran->createOPCUANodes(server);
	//	}
	//}
	std::cout << "All monitored items setup completed" << std::endl;
}

void ExecutePetriNet::cleanupResources() {
	std::cout << "Cleaning up resources..." << std::endl;

	// 先清理所有监控项上下文
	for (auto& place : Places) {
		if (place.second) {
			// 清理上下文但不清理NodeId（由服务器管理）
			if (place.second->ctxIsLive) {
				place.second->ctxIsLive.reset();
			}
			if (place.second->ctxIsAccepted1) {
				place.second->ctxIsAccepted1.reset();
			}
		}
	}

	// 清空向量
	Places.clear();
	Transitions.clear();

	// 重置全局指针
	globalPetriNet = nullptr;

	// 清理条件变量和标志
	{
		std::lock_guard<std::mutex> lock(place_ready_mutex_);
		place_ready_flags_.clear();
	}

	std::cout << "Resources cleaned up" << std::endl;
}

void ExecutePetriNet::requestServerStop()
{
	std::cout << "Requesting server stop..." << std::endl;
	server_running_ = false;

	if (server) {
		// 优雅停止服务器
		UA_StatusCode status = UA_Server_run_shutdown(server);
		if (status != UA_STATUSCODE_GOOD) {
			std::cerr << "Warning: Server shutdown returned: "
				<< UA_StatusCode_name(status) << std::endl;
		}
	}
}

void ExecutePetriNet::stop_program() {
	std::cout << "Stopping program..." << std::endl;

	// 首先停止所有活动
	server_running_ = false;

	// 停止监控线程
	if (monitor_running_) {
		monitor_running_ = false;
		if (monitor_thread.joinable()) {
			std::cout << "Stopping monitor thread..." << std::endl;
			monitor_cv_.notify_all();
			monitor_thread.join();
			std::cout << "Monitor thread stopped" << std::endl;
		}
	}

	// 延迟一段时间，确保所有操作完成
	std::this_thread::sleep_for(std::chrono::milliseconds(100));

	// 先清理监控项，再清理节点
	std::cout << "Deleting monitored items..." << std::endl;
	for (auto& place : Places) {
		if (place.second) {
			place.second->deleteMonitoredItems(server);
		}
	}

	// 等待线程结束
	if (petri_thread.joinable()) {
		std::cout << "Waiting for Petri net thread..." << std::endl;
		petri_thread.join();
	}

	if (opcua_thread.joinable()) {
		std::cout << "Waiting for OPC UA server thread..." << std::endl;
		opcua_thread.join();
	}

	// 清理资源 - 注意顺序
	std::cout << "Cleaning up resources..." << std::endl;
	cleanupResources();

	// 最后清理服务器
	if (server) {
		std::cout << "Deleting OPC UA server..." << std::endl;
		UA_Server_delete(server);
		server = nullptr;
	}

	std::cout << "Program stopped" << std::endl;
}

//void ExecutePetriNet::d3_play()
//{
//	int port = 8080;
//	MyWebsocket* mws = new MyWebsocket;
//	mws->ws->ping_interval = 10000;
//	//打开websocket端口
//	mws->ws->onopen = [&](const WebSocketChannelPtr &channel, const HttpRequestPtr &req) {
//		channel->send("connected!");
//		channel->send("wait");
//		std::cout << "websocket connected !" << std::endl;
//	};
//	//websocket的回调函数
//	mws->ws->onmessage = [&](const WebSocketChannelPtr &channel, const std::string &msg) {
//		if (sendlock)
//		{
//			auto webstart = std::chrono::high_resolution_clock::now();
//			auto webend = std::chrono::high_resolution_clock::now();
//			bool time_count = 1;
//			while (time_count)
//			{
//				std::chrono::duration<double>duration = webend - webstart;
//				if (duration.count() >= 0)
//				{
//					channel->send(d3_message);
//					sendlock = false;
//					executelock = true;
//					time_count = 0;
//				}
//				webend = std::chrono::high_resolution_clock::now();
//			}
//		}
//		channel->send("wait");
//	};
//
//	mws->ws->onclose= [&](const WebSocketChannelPtr &channel) {
//		printf("onclose\n");
//	};
//	websocket_server_t *serever = new websocket_server_t;
//	serever->port = port;
//	serever->ws = mws->ws;
//	websocket_server_run(serever);
//
//}

void ExecutePetriNet::stop_monitor_internal()
{
	if (monitor_running_) {
		monitor_running_ = false;
		monitor_cv_.notify_all();

		if (monitor_thread.joinable()) {
			std::cout << "Waiting for monitor thread to stop..." << std::endl;
			monitor_thread.join();
			std::cout << "Monitor thread stopped" << std::endl;
		}
	}
}

void ExecutePetriNet::run_place_monitor()
{
	std::cout << "Place monitor thread started" << std::endl;

	monitor_running_ = true;

	while (monitor_running_ && server_running_) {
		{
			std::unique_lock<std::mutex> lock(monitor_mutex_);
			// 每秒检查一次
			monitor_cv_.wait_for(lock, std::chrono::milliseconds(50),
				[this]() { return !monitor_running_ || !server_running_; });
		}

		if (!monitor_running_ || !server_running_) break;

		// 遍历所有库所，检查IsLive状态
		for (auto& place : Places) {
			if (place.second->delay < 0.1)
				continue;
			if (place.second) {
				resetPlaceIdWhenLive(place.second.get());
			}
		}
	}

	std::cout << "Place monitor thread stopped" << std::endl;
}

void ExecutePetriNet::resetPlaceIdWhenLive(ExecutePlace* place)
{
	if (!place || !server) return;

	// 检查IsLive是否为真
	UA_Variant variant;
	UA_Variant_init(&variant);

	UA_StatusCode status = UA_Server_readValue(server, place->UA_Islive, &variant);

	if (status == UA_STATUSCODE_GOOD && variant.type == &UA_TYPES[UA_TYPES_BOOLEAN]) {
		UA_Boolean isLive = *(UA_Boolean*)variant.data;

		if (isLive == UA_TRUE) {
			// 延迟一小段时间，确保客户端有足够时间读取
			std::this_thread::sleep_for(std::chrono::milliseconds(100));

			// 重置PlaceId为False
			UA_StatusCode resetStatus = writeBoolToNode(server, place->UA_IsPlaceId, UA_FALSE);
			if (resetStatus != UA_STATUSCODE_GOOD) {
				UA_LOG_WARNING(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
					"Failed to reset PlaceId to FALSE for p%d: %s",
					place->id, UA_StatusCode_name(resetStatus));
			}
			/*else {
				UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
					"Auto-reset PlaceId to FALSE for p%d (IsLive was TRUE)", place->id);
			}*/

			//// 同时重置IsAccepted2为False
			//UA_StatusCode status2 = writeBoolToNode(server, place->UA_Isaccepted2, UA_FALSE);
			//if (status2 != UA_STATUSCODE_GOOD) {
			//	UA_LOG_WARNING(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
			//		"Failed to reset IsAccepted2 for place p%d: %s",
			//		place->id, UA_StatusCode_name(status2));
			//}
		}
	}

	UA_Variant_clear(&variant);
}

void ExecutePetriNet::stop_monitor()
{
	stop_monitor_internal();
}
void ExecutePetriNet::read_data() {
	read_place_json(*this);
	read_trans_json(*this);
	build_connections(*this);
	read_tokens_json(*this);
	//read_human_json(*this);
	init_node();
	
	globalPetriNet = this;      

	std::cout << "Petri net loaded: " << Places.size() << " places, "
		<< Transitions.size() << " transitions" << std::endl;
}
//void ExecutePetriNet::read_data() {
//	// 读取数据
//	std::vector<int> m0 = readVector<int>(kInitMark);
//	std::vector<std::vector<int>> pre = readMatrix(kPrePath, m0.size());
//	std::vector<std::vector<int>> post = readMatrix(kPostPath, m0.size());
//	std::vector<int> delays = readVector<int>(kTimePath);
//
//	markings = m0;
//
//	// 设置全局引用
//	globalPetriNet = this;
//
//	// 创建库所
//	for (size_t i = 0; i < m0.size(); ++i) {
//		auto place = std::make_unique<ExecutePlace>(i, m0[i]);
//		place->delay = static_cast<float>(delays[i]);
//		Places.push_back(std::move(place));
//	}
//
//	// 创建变迁
//	for (size_t i = 0; i < pre[0].size(); ++i) {
//		auto trans = std::make_unique<ExecuteTransition>(i);
//
//		for (size_t j = 0; j < pre.size(); ++j) {
//			if (pre[j][i] != 0) {
//				trans->PreVertex.push_back(std::make_pair(Places[j].get(), 1));
//				Places[j]->PostVertex.push_back(std::make_pair(trans.get(), 1));
//			}
//			if (post[j][i] != 0) {
//				trans->PostVertex.push_back(std::make_pair(Places[j].get(), 1));
//				Places[j]->PreVertex.push_back(std::make_pair(trans.get(), 1));
//			}
//		}
//		Transitions.push_back(std::move(trans));
//	}
//
//	std::cout << "Petri net loaded: " << Places.size() << " places, "
//		<< Transitions.size() << " transitions" << std::endl;
//}

void ExecutePetriNet::run_opcua_server() {
	std::cout << "Starting OPC UA server..." << std::endl;

	// 重置状态
	server_running_ = false;
	UA_Boolean Runflag = UA_FALSE;
	// 创建服务器
	server = UA_Server_new();
	if (!server) {
		std::cerr << "Fatal error: Cannot create OPC UA server!" << std::endl;
		return;
	}

	try {
		UA_ServerConfig* config = UA_Server_getConfig(server);
		UA_StatusCode status = UA_ServerConfig_setMinimal(config, 48410, NULL);
		if (status != UA_STATUSCODE_GOOD) {
			std::cerr << "Failed to configure server: " << UA_StatusCode_name(status) << std::endl;
			UA_Server_delete(server);
			server = nullptr;
			return;
		}

		std::cout << "OPC UA server configured successfully" << std::endl;

		// 设置监控项
		setupMonitoredItems();

		// 标记服务器为运行中
		server_running_ = true;
		Runflag = UA_TRUE;
		std::cout << "OPC UA server is running on port 48410" << std::endl;
		std::cout << "Press Ctrl+C to stop the server" << std::endl;

		// 运行服务器
		status = UA_Server_run(server, &Runflag);

		if (status != UA_STATUSCODE_GOOD && status != UA_STATUSCODE_BADSHUTDOWN) {
			std::cerr << "Server run returned: " << UA_StatusCode_name(status) << std::endl;
		}
	}
	catch (const std::exception& e) {
		std::cerr << "Exception in OPC UA server: " << e.what() << std::endl;
	}

	std::cout << "Shutting down OPC UA server..." << std::endl;

	// 标记服务器停止
	server_running_ = false;
	Runflag = UA_FALSE;

	// 等待所有操作完成
	std::this_thread::sleep_for(std::chrono::milliseconds(200));

	std::cout << "OPC UA server stopped" << std::endl;
}

void ExecutePetriNet::run_petri_logic() {
	std::cout << "Starting Petri net logic..." << std::endl;

	// 启动监控线程
	//monitor_thread = std::thread(&ExecutePetriNet::run_place_monitor, this);

	// 等待服务器启动
	for (int i = 0; i < 50 && !server_running_; ++i) {
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}

	if (!server_running_) {
		std::cerr << "Petri net logic: Server did not start" << std::endl;
		return;
	}

	std::cout << "Petri net logic: Server is running, waiting for user input..." << std::endl;
	std::cout << "Press Enter to start executing the optimal path..." << std::endl;
	std::cin.get();

	if (optimal_path.empty()) {
		std::cout << "No optimal path defined!" << std::endl;
		return;
	}

	std::cout << "Executing optimal path with " << optimal_path.size() << " transitions..." << std::endl;

	auto pathCopy = optimal_path;
	size_t executedCount = 0;

	while (!pathCopy.empty() && server_running_) {

		int transitionId = pathCopy.front();

		//std::cout << "transitionId: " << transitionId << std::endl;
		//std::cout << "key: " << Transition_id.at(transitionId) << std::endl;
		//std::cout << "map size: " << Transitions.size() << std::endl;

		if (transitionId < 0 || transitionId >= static_cast<int>(Transitions.size())) {
			std::cerr << "Invalid transition ID: " << transitionId << std::endl;
			break;
		}

		ExecuteTransition* currentTrans = Transitions[Transition_id[transitionId]].get();

		if (executelock)
		{
			// 检查前置库所是否就绪
			bool all_ready = true;

			for (const auto& pre : currentTrans->PreVertex_) {
				ExecutePlace* place = static_cast<ExecutePlace*>(pre);

				//if (place->delay < 0.1f) {
				//	continue;  // 跳过无延迟的库所
				//}
				if (!place->is_time_place)continue;

				//if (place->token >= 2 && (place->id == 2 || place->id == 6 || place->id == 10 || place->id == 8 || place->id == 12 || place->id == 15 || place->id == 17))
				//	continue;

				if (place->color == PlaceColor::Storage|| place->color == PlaceColor::Device)continue;


				//std::cout << "  Checking place p" << place->id << "..." << std::endl;
				// 检查当前 IsLive 值
				UA_Variant variant;
				UA_Variant_init(&variant);
				UA_StatusCode status = UA_Server_readValue(server, place->UA_Islive, &variant);

				UA_Boolean currentIsLive = UA_FALSE;
				if (status == UA_STATUSCODE_GOOD && variant.type == &UA_TYPES[UA_TYPES_BOOLEAN]) {
					currentIsLive = *(UA_Boolean*)variant.data;
				}
				UA_Variant_clear(&variant);


				// 如果已经是 TRUE，直接重置并继续
				if (currentIsLive == UA_TRUE) {

					// 重置 IsAccepted2
					std::this_thread::sleep_for(std::chrono::milliseconds(500));

					writeBoolToNode(server, place->UA_Isaccepted2, UA_FALSE);

					continue;  // 已经就绪，继续下一个
				}

				// 如果当前不是 TRUE，则等待
				bool isReady = place->judge_islive();

				if (!isReady) {
					all_ready = false;
					break;
				}

				// 重置 IsAccepted2
				std::this_thread::sleep_for(std::chrono::milliseconds(500));

				writeBoolToNode(server, place->UA_Isaccepted2, UA_FALSE);

				//if (place->id == 9)
				//{
				//	for (const auto& pre_tran : place->PreVertex)
				//	{
				//		ExecuteTransition* _tran = static_cast<ExecuteTransition*>(pre_tran.first);
				//		UA_StatusCode status3 = writeBoolToNode(server, _tran->UA_TranId, UA_FALSE);
				//	}
				//}
			}

			if (!all_ready) {
				std::this_thread::sleep_for(std::chrono::milliseconds(1000));
				continue;  // 重试
			}

			if (all_ready) {
				bool allsendsuccess = true;
				// 触发后置库所
				executedCount++;
				std::cout << "Fired transition t" << currentTrans->id
					<< " (" << executedCount << "/" << optimal_path.size() << ")" << std::endl;
				std::string TempString;
				//d3_message = TempString.append("t").append(std::to_string(currentTrans->id));
				for (const auto& post : currentTrans->PostVertex_) {
					ExecutePlace* place = static_cast<ExecutePlace*>(post);
					//if (place->token = 1  && (place->id == 2 || place->id == 6 || place->id == 10 ||
					//	place->id == 8 || place->id == 12
					//	|| place->id == 15 || place->id == 17))
					//{
					//	//std::cout << "  Place p" << place->id << std::endl;
					//	// 检查当前 IsLive 值
					//	UA_Variant variant;
					//	UA_Variant_init(&variant);
					//	UA_StatusCode status = UA_Server_readValue(server, place->UA_Islive, &variant);
					//	UA_Boolean currentIsLive = UA_FALSE;
					//	if (status == UA_STATUSCODE_GOOD && variant.type == &UA_TYPES[UA_TYPES_BOOLEAN]) {
					//		currentIsLive = *(UA_Boolean*)variant.data;
					//	}
					//	//std::cout << "  Place p" << place->id <<"currentIsLive: "<< currentIsLive << std::endl;
					//	UA_Variant_clear(&variant);
					//	// 如果已经是 TRUE，直接重置并继续
					//	if (currentIsLive == UA_TRUE) {
					//		// 立即重置 PlaceId 为 False
					//		UA_StatusCode resetStatus = writeBoolToNode(server, place->UA_IsPlaceId, UA_FALSE);
					//	}
					//	//else
					//	//{
					//	//	UA_StatusCode resetStatus = writeBoolToNode(server, place->UA_IsPlaceId, UA_FALSE);
					//	//}
					//	//std::this_thread::sleep_for(std::chrono::milliseconds(100));
					//}
					//if(place->id==15||place->id==16)
					//	std::this_thread::sleep_for(std::chrono::seconds(2));

					//if (currentTrans->id == 4 || currentTrans->id == 9)
					//{
					//	UA_StatusCode status = writeBoolToNode(server, currentTrans->UA_TranId, UA_TRUE);
					//}

					place->low_exc();


					while (!place->readAccpect1()) {
						;
					}

				}
				if (allsendsuccess == true)
				{
					// 执行变迁
					fire(Transitions[currentTrans->id_str]);

					pathCopy.erase(pathCopy.begin());
				}


			}
			std::this_thread::sleep_for(std::chrono::seconds(1));
			//sendlock = true;
			//executelock = false;
		}
	}

	if (executedCount == optimal_path.size()) {
		std::cout << "Optimal path execution completed successfully!" << std::endl;
	}
	else {
		std::cout << "Optimal path execution partially completed: "
			<< executedCount << "/" << optimal_path.size() << " transitions fired" << std::endl;
	}

	// 停止监控线程
	stop_monitor();

	std::cout << "Petri net logic finished" << std::endl;
	requestServerStop();
}

void ExecutePetriNet::execute_program() {
	std::cout << "Starting execution program..." << std::endl;

	try {
		read_data();
		opcua_thread = std::thread(&ExecutePetriNet::run_opcua_server, this);

		// 等待服务器启动
		std::this_thread::sleep_for(std::chrono::milliseconds(1000));

		if (!server_running_) {
			std::cerr << "Failed to start OPC UA server" << std::endl;
			if (opcua_thread.joinable()) opcua_thread.join();
			return;
		}

		petri_thread = std::thread(&ExecutePetriNet::run_petri_logic, this);

		//d3_thread = std::thread(&ExecutePetriNet::d3_play, this);
		std::cout << "\nProgram started successfully!" << std::endl;

		// 等待线程完成
		petri_thread.join();
		opcua_thread.join();
		//d3_thread.join();
	}
	catch (const std::exception& e) {
		std::cerr << "Error in execute_program: " << e.what() << std::endl;
	}

	std::cout << "Execution program finished" << std::endl;
}

void ExecuteTransition::createOPCUANodes(UA_Server* server)
{
	UA_TranId = addTranIdBoolenVariable(server, false, opc_id);
}

bool ExecutePetriNet::is_enabled(std::shared_ptr<ExecuteTransition> trans)
{
	const auto& m = node->marking;
	//1.前置库所中都应该有托肯

	for (const auto& pre_place_name : trans->PreVertex_string) {
		if (m.find(pre_place_name) == m.end())
		{
			return false;
		}
	}
	
	//2.后置库所满足容量要求
	for (const auto& post_place_name : trans->PostVertex_string) {
		auto p_it = Places.find(post_place_name);
		if (p_it == Places.end()) continue;
		if (p_it->second->capacity == 1) {
			// 如果 multimap m 中已有 token，则不可激发
			if (m.find(post_place_name) != m.end()) {
				//if (trans_name == "t_c.3-4.1")cout << "原因2" << endl;
				return false;
			}
		}
	}

	return true;
}

bool ExecutePetriNet::fire(std::shared_ptr<ExecuteTransition> trans)
{
	vector<std::shared_ptr<TokenAttribute>> token_attribute_set;
	token_attribute_set.reserve(trans->PreVertex_.size());

	if (!trans) {
		std::cerr << "trans is null" << std::endl;
		return false;
	}
	if (!node) {
		std::cerr << "node is null\n";
		return false;
	}

	if (!is_enabled(trans))return false;

	for (const auto& pre_place : trans->PreVertex_string) {
		std::string pre_place_name = pre_place;
		auto token_iter = node->marking.find(pre_place_name);//默认删第一个token的位置
		if (token_iter == node->marking.end()) {
			std::cerr << "Fire transition " << trans->id_str << " failed..." << std::endl;
			return false;
		}
		token_attribute_set.push_back(token_iter->second->token_attribute);
		remove_token(token_iter);
	}

	for (const auto& post_place : trans->PostVertex_string) {
		std::string post_place_name = post_place;
		if (post_place_name.empty()) {
			std::cerr << "Fire transition " << trans->id_str << " failed..." << std::endl;
			return false;
		}
		create_token(post_place_name, token_attribute_set);
	}

	return true;
}
void ExecutePetriNet::remove_token(std::multimap<std::string, std::shared_ptr<Token>>::iterator token_iter)//删除token
{
	node->marking.erase(token_iter);
}



std::shared_ptr<Token> ExecutePetriNet::create_token(std::string place_name, vector<std::shared_ptr<TokenAttribute>>& attrs)
{
	auto color = Places[place_name]->color;
	auto new_token = make_shared<Token>();
	new_token->inplace = place_name;
	new_token->waiting_time = 0;

	auto get_workpiece = [&](const vector<std::shared_ptr<TokenAttribute>>& v) -> std::shared_ptr<Workpiece> {
		for (auto& a : v) if (a && a->workpiece) return a->workpiece;
		return nullptr;
		};
	auto get_storage = [&](const vector<shared_ptr<TokenAttribute>>& v) -> shared_ptr<Storage> {
		for (auto& a : v) if (a && a->storage) return a->storage;
		return nullptr;
		};
	auto get_device = [&](const vector<shared_ptr<TokenAttribute>>& v) -> shared_ptr<Device> {
		for (auto& a : v) if (a && a->device) return a->device;
		return nullptr;
		};
	auto wp_ptr = get_workpiece(attrs);
	auto dev_ptr = get_device(attrs);
	auto st_ptr = get_storage(attrs);

	switch (color) {
	case PlaceColor::Empty:
		return nullptr;

	case PlaceColor::Workpiece:
		new_token->token_attribute = make_shared<TokenAttribute>(color, wp_ptr, nullptr, nullptr);
		break;

	case PlaceColor::Device:
		new_token->token_attribute = make_shared<TokenAttribute>(color, nullptr, dev_ptr, nullptr);
		break;

	case PlaceColor::Storage:
		new_token->token_attribute = make_shared<TokenAttribute>(color, nullptr, nullptr, st_ptr);
		break;

	case PlaceColor::OnDevice:
		new_token->token_attribute = make_shared<TokenAttribute>(color, wp_ptr, dev_ptr, nullptr);
		break;

	case PlaceColor::InStorage:
		new_token->token_attribute = make_shared<TokenAttribute>(color, wp_ptr, nullptr, st_ptr);
		break;

	case PlaceColor::CarryStorage:
		new_token->token_attribute = make_shared<TokenAttribute>(color, wp_ptr, dev_ptr, st_ptr);
		break;

	default:
		return nullptr;
	}

	node->marking.emplace(place_name, new_token);

	//Token::print_token(new_token);
	return new_token;
}
void ExecutePetriNet::init_node() {
	if (!node) {
		std::cerr << "create new node!" << std::endl;
		node = make_shared<ExecuteNode>();
	}
	node->marking.clear();

	auto agv_a_token = make_shared<Token>("p7", make_shared<TokenAttribute>(PlaceColor::Device, nullptr, make_shared<Device>("agv_a"), nullptr));
	node->marking.emplace("p7", agv_a_token);
	auto agv_d_token = make_shared<Token>("p8", make_shared<TokenAttribute>(PlaceColor::Device, nullptr, make_shared<Device>("agv_d"), nullptr));
	node->marking.emplace("p8", agv_d_token);

	for (int id = 0; id <= 3; ++id) {
		string workpiece_id = "workpiece_" + to_string(id);
		node->marking.emplace("p1", make_shared<Token>("p1", make_shared<TokenAttribute>(PlaceColor::Workpiece, make_shared<Workpiece>(workpiece_id), nullptr, nullptr )));
	}
	for (int id = 4; id <=7 ; ++id) {
		string workpiece_id = "workpiece_" + to_string(id);
		node->marking.emplace("p2", make_shared<Token>("p2", make_shared<TokenAttribute>(PlaceColor::Workpiece, make_shared<Workpiece>(workpiece_id), nullptr, nullptr)));
	}
}
