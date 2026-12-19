#include <a2a/models/agent_task.hpp>
#include <sstream>

/**
 * @file agent_task.cpp
 * @brief A2A 任务聚合根模型（AgentTask）JSON 序列化与反序列化实现文件
 *
 * 采用轻量级字符串拼接与查找方式，实现任务 ID、上下文 ID、状态对象及可选产出物/
 * 历史消息/元数据字典的完整 JSON 序列化；反序列化目前仅解析 id、contextId 与
 * 嵌套的 status 对象，arrays 与 metadata 为占位简化实现。
 */

namespace a2a 
{
    std::string AgentTask::to_json() const 
    {
        std::ostringstream oss;
        oss << "{";
        // Required fields
        oss << "\"id\":\"" << _id << "\",";
        oss << "\"contextId\":\"" << _context_id << "\",";
        oss << "\"status\":" << _status.to_json();
        // Artifacts array
        if (!_artifacts.empty()) 
        {
            oss << ",\"artifacts\":[";
            for (size_t i = 0; i < _artifacts.size(); ++i) 
            {
                if (i > 0) oss << ",";
                oss << _artifacts[i].to_json();
            }
            oss << "]";
        }
        
        // History array
        if (!_history.empty()) 
        {
            oss << ",\"history\":[";
            for (size_t i = 0; i < _history.size(); ++i) 
            {
                if (i > 0) oss << ",";
                oss << _history[i].to_json();
            }
            oss << "]";
        }
        
        // Metadata
        if (!_metadata.empty()) 
        {
            oss << ",\"metadata\":{";
            bool first = true;
            for (const auto& [key, value] : _metadata)
            {
                if (!first) oss << ",";
                oss << "\"" << key << "\":\"" << value << "\"";
                first = false;
            }
            oss << "}";
        }
        oss << "}";
        return oss.str();
    }

    AgentTask AgentTask::from_json(const std::string& json) 
    {
        AgentTask task;
        // Extract id
        size_t id_pos = json.find("\"id\":");
        if (id_pos != std::string::npos) 
        {
            size_t start = json.find("\"", id_pos + 5) + 1;
            size_t end = json.find("\"", start);
            task._id = json.substr(start, end - start);
        }
        // Extract contextId
        size_t ctx_pos = json.find("\"contextId\":");
        if (ctx_pos != std::string::npos) 
        {
            size_t start = json.find("\"", ctx_pos + 12) + 1;
            size_t end = json.find("\"", start);
            task._context_id = json.substr(start, end - start);
        }
        // Extract status
        size_t status_pos = json.find("\"status\":");
        if (status_pos != std::string::npos) 
        {
            size_t start = status_pos + 9;
            size_t brace_count = 0;
            size_t end = start;
            for (size_t i = start; i < json.length(); ++i) 
            {
                if (json[i] == '{') brace_count++;
                else if (json[i] == '}') 
                {
                    brace_count--;
                    if (brace_count == 0) 
                    {
                        end = i + 1;
                        break;
                    }
                }
            }
            std::string status_json = json.substr(start, end - start);
            task._status = AgentTaskStatus::from_json(status_json);
        }
        // Extract artifacts (simplified)
        size_t artifacts_pos = json.find("\"artifacts\":[");
        if (artifacts_pos != std::string::npos) 
        {
            // Simplified array parsing
            // In production, use proper JSON library
        }
        // Extract history (simplified)
        size_t history_pos = json.find("\"history\":[");
        if (history_pos != std::string::npos) 
        {
            // Simplified array parsing
            // In production, use proper JSON library
        }
        return task;
    }
}