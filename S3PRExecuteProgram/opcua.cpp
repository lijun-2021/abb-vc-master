#include "opcua.h"
#include "execute_Petri.h"
#include <cstring>


UA_NodeId addPlaceVariable(UA_Server* server) {
	if (!server) return UA_NODEID_NULL;

	UA_VariableAttributes attr = UA_VariableAttributes_default;

	// 创建初始字符串值
	UA_String initStrVal = UA_STRING_ALLOC("0");

	UA_Variant_setScalarCopy(&attr.value, &initStrVal, &UA_TYPES[UA_TYPES_STRING]);

	attr.description = UA_LOCALIZEDTEXT_ALLOC("en-US", "Place_num");
	attr.displayName = UA_LOCALIZEDTEXT_ALLOC("en-US", "Place_num");
	attr.dataType = UA_TYPES[UA_TYPES_STRING].typeId;
	attr.accessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
	attr.userAccessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;

	UA_NodeId nodeId = UA_NODEID_NUMERIC(1, 62541);
	UA_QualifiedName nodeName = UA_QUALIFIEDNAME_ALLOC(1, "Place_num");
	UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
	UA_NodeId referenceTypeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);

	UA_StatusCode status = UA_Server_addVariableNode(server, nodeId, parentNodeId,
		referenceTypeId, nodeName,
		UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE),
		attr, NULL, NULL);

	// 清理分配的内存
	UA_String_clear(&initStrVal);
	UA_VariableAttributes_clear(&attr);
	UA_QualifiedName_clear(&nodeName);

	if (status != UA_STATUSCODE_GOOD) {
		UA_LOG_ERROR(UA_Log_Stdout, UA_LOGCATEGORY_SERVER,
			"Failed to add Place variable: %s", UA_StatusCode_name(status));
		return UA_NODEID_NULL;
	}

	return nodeId;
}

UA_NodeId addIsaccepted1Variable(UA_Server* server, bool initialValue) {
	if (!server) return UA_NODEID_NULL;

	UA_VariableAttributes attr = UA_VariableAttributes_default;
	UA_Boolean value = UA_Boolean(initialValue);
	UA_Variant_setScalarCopy(&attr.value, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);

	attr.description = UA_LOCALIZEDTEXT_ALLOC("en-US", "Isaccepted");
	attr.displayName = UA_LOCALIZEDTEXT_ALLOC("en-US", "Isaccepted");
	attr.dataType = UA_TYPES[UA_TYPES_BOOLEAN].typeId;
	attr.accessLevel = UA_ACCESSLEVELMASK_WRITE | UA_ACCESSLEVELMASK_READ;
	attr.userAccessLevel = UA_ACCESSLEVELMASK_WRITE | UA_ACCESSLEVELMASK_READ;

	// 使用静态或动态分配的NodeId，但不要清理它
	UA_NodeId nodeId = UA_NODEID_STRING(1, "Isaccepted");  // 使用静态分配
	// 或者如果您需要动态分配，应该复制它：
	// UA_NodeId nodeId = UA_NODEID_STRING_ALLOC(1, "Isaccepted");
	// 然后不要清理它，由调用者负责清理

	UA_QualifiedName nodeName = UA_QUALIFIEDNAME(1, "Isaccepted");
	UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
	UA_NodeId referenceTypeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);

	UA_StatusCode status = UA_Server_addVariableNode(server, nodeId, parentNodeId,
		referenceTypeId, nodeName,
		UA_NODEID_NULL, attr, NULL, NULL);

	// 清理分配的内存（除了要返回的nodeId）
	UA_VariableAttributes_clear(&attr);
	// UA_NodeId_clear(&nodeId);  // 删除这行！
	// UA_QualifiedName_clear(&nodeName);  // 使用静态分配，不需要清理

	if (status != UA_STATUSCODE_GOOD) {
		UA_LOG_ERROR(UA_Log_Stdout, UA_LOGCATEGORY_SERVER,
			"Failed to add Isaccepted1 variable: %s", UA_StatusCode_name(status));
		return UA_NODEID_NULL;
	}

	return nodeId;  // 返回有效的nodeId
}

UA_NodeId addIsliveBoolenVariable(UA_Server* server, bool initialValue, const char* id) {
	if (!server || !id) {
		return UA_NODEID_NULL;
	}

	// 准备节点ID和名称
	char nodeIdStr[256];
	snprintf(nodeIdStr, sizeof(nodeIdStr), "%s_Islive", id);

	char displayNameStr[256];
	snprintf(displayNameStr, sizeof(displayNameStr), "IsLive_%s", id);

	// 创建变量属性
	UA_VariableAttributes attr = UA_VariableAttributes_default;

	UA_Boolean value = initialValue ? UA_TRUE : UA_FALSE;
	UA_Variant_setScalar(&attr.value, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);

	// 使用静态字符串常量（最简单安全的方式）
	attr.displayName = UA_LOCALIZEDTEXT("en-US", displayNameStr);
	attr.description = UA_LOCALIZEDTEXT("en-US", nodeIdStr);

	attr.dataType = UA_TYPES[UA_TYPES_BOOLEAN].typeId;
	attr.accessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
	attr.userAccessLevel = UA_ACCESSLEVELMASK_WRITE | UA_ACCESSLEVELMASK_READ;

	// 创建节点ID和名称
	UA_NodeId nodeId = UA_NODEID_STRING(1, nodeIdStr);
	UA_QualifiedName browseName = UA_QUALIFIEDNAME(1, nodeIdStr);

	// 添加到Objects文件夹下
	UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
	UA_NodeId parentReferenceNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);
	UA_NodeId variableType = UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE);

	UA_StatusCode status = UA_Server_addVariableNode(
		server, nodeId, parentNodeId, parentReferenceNodeId,
		browseName, variableType, attr, NULL, NULL);

	if (status != UA_STATUSCODE_GOOD) {
		UA_LOG_ERROR(UA_Log_Stdout, UA_LOGCATEGORY_SERVER,
			"Failed to add variable node: %s", UA_StatusCode_name(status));
		return UA_NODEID_NULL;
	}

	UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
		"Successfully created node: %s", nodeIdStr);

	// 返回节点ID的副本
	UA_NodeId result;
	UA_NodeId_copy(&nodeId, &result);
	return result;
}


UA_NodeId addIsaccepted2BoolenVariable(UA_Server* server, bool initialValue, const char* id) {
	if (!server || !id) {
		return UA_NODEID_NULL;
	}

	// 准备名称
	char nodeIdStr[256];
	snprintf(nodeIdStr, sizeof(nodeIdStr), "%s_Isaccepted2", id);

	char displayNameStr[256];
	snprintf(displayNameStr, sizeof(displayNameStr), "IsAccepted2_%s", id);

	// 简化：使用默认属性设置
	UA_VariableAttributes attr = UA_VariableAttributes_default;

	UA_Boolean value = initialValue ? UA_TRUE : UA_FALSE;
	UA_Variant_setScalar(&attr.value, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);

	// 使用静态字符串设置（简化的内存管理）
	attr.displayName = UA_LOCALIZEDTEXT("en-US", displayNameStr);
	attr.description = UA_LOCALIZEDTEXT("en-US", nodeIdStr);

	attr.dataType = UA_TYPES[UA_TYPES_BOOLEAN].typeId;
	attr.accessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
	attr.valueRank = UA_VALUERANK_SCALAR;
	attr.userAccessLevel = UA_ACCESSLEVELMASK_WRITE | UA_ACCESSLEVELMASK_READ;

	// 创建节点
	UA_NodeId nodeId = UA_NODEID_STRING(1, nodeIdStr);
	UA_QualifiedName browseName = UA_QUALIFIEDNAME(1, nodeIdStr);

	UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
	UA_NodeId parentReferenceNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);
	UA_NodeId variableType = UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE);

	UA_StatusCode status = UA_Server_addVariableNode(
		server, nodeId, parentNodeId, parentReferenceNodeId,
		browseName, variableType, attr, NULL, NULL);

	if (status != UA_STATUSCODE_GOOD) {
		UA_LOG_ERROR(UA_Log_Stdout, UA_LOGCATEGORY_SERVER,
			"Failed to add Isaccepted2 variable: %s (0x%08X)",
			UA_StatusCode_name(status), status);

		// 尝试备用方案：使用不同的命名空间
		nodeId = UA_NODEID_STRING(0, nodeIdStr);
		browseName = UA_QUALIFIEDNAME(0, nodeIdStr);

		status = UA_Server_addVariableNode(
			server, nodeId, parentNodeId, parentReferenceNodeId,
			browseName, variableType, attr, NULL, NULL);

		if (status != UA_STATUSCODE_GOOD) {
			return UA_NODEID_NULL;
		}
	}

	UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
		"Created Isaccepted2 node: %s", nodeIdStr);

	// 返回节点ID的副本
	UA_NodeId result;
	UA_NodeId_copy(&nodeId, &result);
	return result;
}

UA_NodeId addIsPlaceIdBoolenVariable(UA_Server* server, bool initialValue, const char* id) {
	if (!server || !id) {
		return UA_NODEID_NULL;
	}

	// 准备节点ID和名称
	char nodeIdStr[256];
	snprintf(nodeIdStr, sizeof(nodeIdStr), "%s_IsPlaceId", id);

	char displayNameStr[256];
	snprintf(displayNameStr, sizeof(displayNameStr), "IsPlaceId_%s", id);

	// 创建变量属性
	UA_VariableAttributes attr = UA_VariableAttributes_default;

	UA_Boolean value = initialValue ? UA_TRUE : UA_FALSE;
	UA_Variant_setScalar(&attr.value, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);

	// 使用静态字符串常量（最简单安全的方式）
	attr.displayName = UA_LOCALIZEDTEXT("en-US", displayNameStr);
	attr.description = UA_LOCALIZEDTEXT("en-US", nodeIdStr);

	attr.dataType = UA_TYPES[UA_TYPES_BOOLEAN].typeId;
	attr.accessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
	attr.userAccessLevel = UA_ACCESSLEVELMASK_WRITE | UA_ACCESSLEVELMASK_READ;

	// 创建节点ID和名称
	UA_NodeId nodeId = UA_NODEID_STRING(1, nodeIdStr);
	UA_QualifiedName browseName = UA_QUALIFIEDNAME(1, nodeIdStr);

	// 添加到Objects文件夹下
	UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
	UA_NodeId parentReferenceNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);
	UA_NodeId variableType = UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE);

	UA_StatusCode status = UA_Server_addVariableNode(
		server, nodeId, parentNodeId, parentReferenceNodeId,
		browseName, variableType, attr, NULL, NULL);

	if (status != UA_STATUSCODE_GOOD) {
		UA_LOG_ERROR(UA_Log_Stdout, UA_LOGCATEGORY_SERVER,
			"Failed to add variable node: %s", UA_StatusCode_name(status));
		return UA_NODEID_NULL;
	}

	UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
		"Successfully created node: %s", nodeIdStr);

	// 返回节点ID的副本
	UA_NodeId result;
	UA_NodeId_copy(&nodeId, &result);
	return result;
}

UA_NodeId addIsPlaceAcceptedBoolenVariable(UA_Server* server, bool initialValue, const char* id) {
	if (!server || !id) {
		return UA_NODEID_NULL;
	}

	// 准备节点ID和名称
	char nodeIdStr[256];
	snprintf(nodeIdStr, sizeof(nodeIdStr), "%s_IsPlacePlaceAccepted", id);

	char displayNameStr[256];
	snprintf(displayNameStr, sizeof(displayNameStr), "IsPlacePlaceAccepted_%s", id);

	// 创建变量属性
	UA_VariableAttributes attr = UA_VariableAttributes_default;

	UA_Boolean value = initialValue ? UA_TRUE : UA_FALSE;
	UA_Variant_setScalar(&attr.value, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);

	// 使用静态字符串常量（最简单安全的方式）
	attr.displayName = UA_LOCALIZEDTEXT("en-US", displayNameStr);
	attr.description = UA_LOCALIZEDTEXT("en-US", nodeIdStr);

	attr.dataType = UA_TYPES[UA_TYPES_BOOLEAN].typeId;
	attr.accessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
	attr.userAccessLevel = UA_ACCESSLEVELMASK_WRITE | UA_ACCESSLEVELMASK_READ;

	// 创建节点ID和名称
	UA_NodeId nodeId = UA_NODEID_STRING(1, nodeIdStr);
	UA_QualifiedName browseName = UA_QUALIFIEDNAME(1, nodeIdStr);

	// 添加到Objects文件夹下
	UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
	UA_NodeId parentReferenceNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);
	UA_NodeId variableType = UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE);

	UA_StatusCode status = UA_Server_addVariableNode(
		server, nodeId, parentNodeId, parentReferenceNodeId,
		browseName, variableType, attr, NULL, NULL);

	if (status != UA_STATUSCODE_GOOD) {
		UA_LOG_ERROR(UA_Log_Stdout, UA_LOGCATEGORY_SERVER,
			"Failed to add variable node: %s", UA_StatusCode_name(status));
		return UA_NODEID_NULL;
	}

	UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
		"Successfully created node: %s", nodeIdStr);

	// 返回节点ID的副本
	UA_NodeId result;
	UA_NodeId_copy(&nodeId, &result);
	return result;
}

UA_NodeId addTranIdBoolenVariable(UA_Server * server, bool initialValue, const char * id)
{

	if (!server || !id) {
		return UA_NODEID_NULL;
	}

	// 准备节点ID和名称
	char nodeIdStr[256];
	snprintf(nodeIdStr, sizeof(nodeIdStr), "%s_", id);

	char displayNameStr[256];
	snprintf(displayNameStr, sizeof(displayNameStr), "_%s", id);

	// 创建变量属性
	UA_VariableAttributes attr = UA_VariableAttributes_default;

	UA_Boolean value = initialValue ? UA_TRUE : UA_FALSE;
	UA_Variant_setScalar(&attr.value, &value, &UA_TYPES[UA_TYPES_BOOLEAN]);

	// 使用静态字符串常量（最简单安全的方式）
	attr.displayName = UA_LOCALIZEDTEXT("en-US", displayNameStr);
	attr.description = UA_LOCALIZEDTEXT("en-US", nodeIdStr);

	attr.dataType = UA_TYPES[UA_TYPES_BOOLEAN].typeId;
	attr.accessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
	attr.userAccessLevel = UA_ACCESSLEVELMASK_WRITE | UA_ACCESSLEVELMASK_READ;

	// 创建节点ID和名称
	UA_NodeId nodeId = UA_NODEID_STRING(1, nodeIdStr);
	UA_QualifiedName browseName = UA_QUALIFIEDNAME(1, nodeIdStr);

	// 添加到Objects文件夹下
	UA_NodeId parentNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
	UA_NodeId parentReferenceNodeId = UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES);
	UA_NodeId variableType = UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE);

	UA_StatusCode status = UA_Server_addVariableNode(
		server, nodeId, parentNodeId, parentReferenceNodeId,
		browseName, variableType, attr, NULL, NULL);

	if (status != UA_STATUSCODE_GOOD) {
		UA_LOG_ERROR(UA_Log_Stdout, UA_LOGCATEGORY_SERVER,
			"Failed to add variable node: %s", UA_StatusCode_name(status));
		return UA_NODEID_NULL;
	}

	UA_LOG_INFO(UA_Log_Stdout, UA_LOGCATEGORY_USERLAND,
		"Successfully created node: %s", nodeIdStr);

	// 返回节点ID的副本
	UA_NodeId result;
	UA_NodeId_copy(&nodeId, &result);
	return result;
}



