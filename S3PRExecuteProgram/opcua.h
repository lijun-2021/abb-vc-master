#pragma once
#include <iostream>
#include <open62541.h>
#include <string>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <csignal>
#include <atomic>

#pragma comment(lib, "wsock32.lib")
#pragma comment(lib, "ws2_32.lib")


/************************在OPC UA中添加place变量*************************************/
UA_NodeId addPlaceVariable(UA_Server* server);

/************************在OPCUA中添加库所返回信号变量*************************************/
UA_NodeId addIsaccepted1Variable(UA_Server* server, bool initialValue);

/************************在OPC UA中添加激活函数变量*************************************/
UA_NodeId addIsliveBoolenVariable(UA_Server* server, bool initialValue, const char* id);

/************************在OPC UA中添加激活函数返回信号变量*************************************/
UA_NodeId addIsaccepted2BoolenVariable(UA_Server* server, bool initialValue, const char* id);

/************************在OPC UA中添加place变量*************************************/
UA_NodeId addIsPlaceIdBoolenVariable(UA_Server* server, bool initialValue, const char* id);

/************************在OPCUA中添加库所返回信号变量*************************************/
UA_NodeId addIsPlaceAcceptedBoolenVariable(UA_Server* server, bool initialValue, const char* id);

UA_NodeId addTranIdBoolenVariable(UA_Server* server, bool initialValue, const char* id);