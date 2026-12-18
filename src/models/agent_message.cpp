#include <a2a/models/agent_message.hpp>
#include <sstream>

/**
 * @file agent_message.cpp
 * @brief A2A 协议智能体消息模型（AgentMessage）JSON 序列化与反序列化实现文件
 *
 * 采用轻量级字符串拼接与查找方式，实现消息标识、角色枚举、可选上下文/任务 ID 及多态
 * parts 分片数组的双向 JSON 转换，反序列化时通过大括号配对切分数组元素并委托
 * Part::from_json 工厂方法重建具体分片对象。
 */

namespace a2a 
{
    std::string AgentMessage::to_json() const 
    {
        std::ostringstream oss;
        oss << "{";
        // Required fields
        oss << "\"messageId\":\"" << _message_id << "\",";
        oss << "\"role\":\"" << to_string(_role) << "\"";
        
        // Optional fields
        if (_context_id.has_value()) 
            oss << ",\"contextId\":\"" << *_context_id << "\"";
        
        if (_task_id.has_value()) 
            oss << ",\"taskId\":\"" << *_task_id << "\"";
        
        // Parts array
        oss << ",\"parts\":[";
        for (size_t i = 0; i < _parts.size(); ++i) 
        {
            if (i > 0) oss << ",";
            oss << _parts[i]->to_json();
        }
        oss << "]";
        oss << "}";
        return oss.str();
    }

    AgentMessage AgentMessage::from_json(const std::string& json) 
    {
        AgentMessage msg;
        // Extract messageId
        size_t msg_id_pos = json.find("\"messageId\":");
        if (msg_id_pos != std::string::npos) 
         {
            size_t start = json.find("\"", msg_id_pos + 12) + 1;
            size_t end = json.find("\"", start);
            msg._message_id = json.substr(start, end - start);
        }
        // Extract role
        size_t role_pos = json.find("\"role\":");
        if (role_pos != std::string::npos) 
        {
            size_t start = json.find("\"", role_pos + 7) + 1;
            size_t end = json.find("\"", start);
            std::string role_str = json.substr(start, end - start);
            msg._role = message_role_from_string(role_str);
        }
        
        // Extract contextId (optional)
        size_t ctx_id_pos = json.find("\"contextId\":");
        if (ctx_id_pos != std::string::npos) 
        {
            size_t start = json.find("\"", ctx_id_pos + 12) + 1;
            size_t end = json.find("\"", start);
            msg._context_id = json.substr(start, end - start);
        }
        
        // Extract taskId (optional)
        size_t task_id_pos = json.find("\"taskId\":");
        if (task_id_pos != std::string::npos) 
        {
            size_t start = json.find("\"", task_id_pos + 9) + 1;
            size_t end = json.find("\"", start);
            msg._task_id = json.substr(start, end - start);
        }
        
        // Extract parts array (simplified)
        size_t parts_pos = json.find("\"parts\":[");
        if (parts_pos != std::string::npos) 
        {
            size_t array_start = parts_pos + 9;
            size_t array_end = json.find("]", array_start);
            std::string parts_json = json.substr(array_start, array_end - array_start);
            // Parse each part (very simplified)
            int brace_count = 0;
            size_t part_start = 0;
            for (size_t i = 0; i < parts_json.length(); ++i) 
            {
                if (parts_json[i] == '{') 
                {
                    if (brace_count == 0) part_start = i;
                    brace_count++;
                } 
                else if (parts_json[i] == '}') 
                {
                    brace_count--;
                    if (brace_count == 0) 
                    {
                        std::string part_json = parts_json.substr(part_start, i - part_start + 1);
                        auto part = Part::from_json(part_json);
                        if (part) 
                            msg._parts.push_back(std::move(part));
                    }
                }
            }
        }
        return msg;
    }
}