#include <a2a/models/agent_card.hpp>
#include <sstream>

/**
 * @file agent_card.cpp
 * @brief A2A 智能体名片（AgentCard）及相关元数据结构体序列化实现文件
 *
 * 采用轻量级字符串拼接与查找方式，实现 AgentCapabilities、AgentSkill、
 * AgentProvider 及顶层 AgentCard 的 JSON 序列化（to_json）与基础字段反序列化
 * （from_json）。注：当前 from_json 为简化实现，仅提取核心字段。
 */

namespace a2a 
{
    // AgentCapabilities implementation
    std::string AgentCapabilities::to_json() const 
    {
        std::ostringstream oss;
        oss << "{"
            << "\"streaming\":" << (streaming ? "true" : "false") << ","
            << "\"pushNotifications\":" << (push_notifications ? "true" : "false") << ","
            << "\"taskManagement\":" << (task_management ? "true" : "false")
            << "}";
        return oss.str();
    }

    AgentCapabilities AgentCapabilities::from_json(const std::string& json) 
    {
        AgentCapabilities caps;
        caps.streaming = json.find("\"streaming\":true") != std::string::npos;
        caps.push_notifications = json.find("\"pushNotifications\":true") != std::string::npos;
        caps.task_management = json.find("\"taskManagement\":true") != std::string::npos;
        return caps;
    }

    // AgentSkill implementation
    std::string AgentSkill::to_json() const 
    {
        std::ostringstream oss;
        oss << "{"
            << "\"name\":\"" << name << "\","
            << "\"description\":\"" << description << "\"";
        if (!input_modes.empty()) 
        {
            oss << ",\"inputModes\":[";
            for (size_t i = 0; i < input_modes.size(); ++i) 
            {
                if (i > 0) oss << ",";
                oss << "\"" << input_modes[i] << "\"";
            }
            oss << "]";
        }
        if (!output_modes.empty()) 
        {
            oss << ",\"outputModes\":[";
            for (size_t i = 0; i < output_modes.size(); ++i) 
            {
                if (i > 0) oss << ",";
                oss << "\"" << output_modes[i] << "\"";
            }
            oss << "]";
        }
        oss << "}";
        return oss.str();
    }

    AgentSkill AgentSkill::from_json(const std::string& json) 
    {
        AgentSkill skill;
        // Extract name
        size_t name_pos = json.find("\"name\":");
        if (name_pos != std::string::npos) 
        {
            size_t start = json.find("\"", name_pos + 7) + 1;
            size_t end = json.find("\"", start);
            skill.name = json.substr(start, end - start);
        }
        // Extract description
        size_t desc_pos = json.find("\"description\":");
        if (desc_pos != std::string::npos) 
        {
            size_t start = json.find("\"", desc_pos + 14) + 1;
            size_t end = json.find("\"", start);
            skill.description = json.substr(start, end - start);
        }
        return skill;
    }

    // AgentProvider implementation
    std::string AgentProvider::to_json() const 
    {
        std::ostringstream oss;
        oss << "{"
            << "\"name\":\"" << name << "\","
            << "\"organization\":\"" << organization << "\"";
        if (url.has_value()) 
            oss << ",\"url\":\"" << *url << "\"";
        oss << "}";
        return oss.str();
    }

    AgentProvider AgentProvider::from_json(const std::string& json) 
    {
        AgentProvider provider;
        // Extract name
        size_t name_pos = json.find("\"name\":");
        if (name_pos != std::string::npos) 
        {
            size_t start = json.find("\"", name_pos + 7) + 1;
            size_t end = json.find("\"", start);
            provider.name = json.substr(start, end - start);
        }
        // Extract organization
        size_t org_pos = json.find("\"organization\":");
        if (org_pos != std::string::npos) 
        {
            size_t start = json.find("\"", org_pos + 15) + 1;
            size_t end = json.find("\"", start);
            provider.organization = json.substr(start, end - start);
        }
        return provider;
    }

    // AgentCard implementation
    std::string AgentCard::to_json() const 
    {
        std::ostringstream oss;
        oss << "{";
        // Required fields
        oss << "\"name\":\"" << _name << "\",";
        oss << "\"description\":\"" << _description << "\",";
        oss << "\"url\":\"" << _url << "\",";
        oss << "\"version\":\"" << _version << "\",";
        oss << "\"protocolVersion\":\"" << _protocol_version << "\",";
        oss << "\"capabilities\":" << _capabilities.to_json() << ",";
        // Default input modes
        oss << "\"defaultInputModes\":[";
        for (size_t i = 0; i < _default_input_modes.size(); ++i) 
        {
            if (i > 0) oss << ",";
            oss << "\"" << _default_input_modes[i] << "\"";
        }
        oss << "],";
        
        // Default output modes
        oss << "\"defaultOutputModes\":[";
        for (size_t i = 0; i < _default_output_modes.size(); ++i) 
        {
            if (i > 0) oss << ",";
            oss << "\"" << _default_output_modes[i] << "\"";
        }
        oss << "],";
        
        // Skills
        oss << "\"skills\":[";
        for (size_t i = 0; i < _skills.size(); ++i) 
        {
            if (i > 0) oss << ",";
            oss << _skills[i].to_json();
        }
        oss << "],";
        
        // Preferred transport
        oss << "\"preferredTransport\":\"" 
            << (_preferred_transport == AgentTransport::JsonRpc ? "jsonrpc" : "http") 
            << "\"";
        
        // Optional fields
        if (_icon_url.has_value()) 
            oss << ",\"iconUrl\":\"" << *_icon_url << "\"";
        if (_documentation_url.has_value()) 
            oss << ",\"documentationUrl\":\"" << *_documentation_url << "\"";
        if (_provider.has_value()) 
            oss << ",\"provider\":" << _provider->to_json();
        oss << "}";
        return oss.str();
    }

    AgentCard AgentCard::from_json(const std::string& json) 
    {
        AgentCard card;
        // Extract name
        size_t name_pos = json.find("\"name\":");
        if (name_pos != std::string::npos) 
        {
            size_t start = json.find("\"", name_pos + 7) + 1;
            size_t end = json.find("\"", start);
            card._name = json.substr(start, end - start);
        }
        // Extract description
        size_t desc_pos = json.find("\"description\":");
        if (desc_pos != std::string::npos) 
        {
            size_t start = json.find("\"", desc_pos + 14) + 1;
            size_t end = json.find("\"", start);
            card._description = json.substr(start, end - start);
        }
        // Extract url
        size_t url_pos = json.find("\"url\":");
        if (url_pos != std::string::npos) 
        {
            size_t start = json.find("\"", url_pos + 6) + 1;
            size_t end = json.find("\"", start);
            card._url = json.substr(start, end - start);
        }
        // Extract version
        size_t ver_pos = json.find("\"version\":");
        if (ver_pos != std::string::npos) 
        {
            size_t start = json.find("\"", ver_pos + 10) + 1;
            size_t end = json.find("\"", start);
            card._version = json.substr(start, end - start);
        }
        // Extract protocolVersion
        size_t proto_pos = json.find("\"protocolVersion\":");
        if (proto_pos != std::string::npos) 
        {
            size_t start = json.find("\"", proto_pos + 18) + 1;
            size_t end = json.find("\"", start);
            card._protocol_version = json.substr(start, end - start);
        }
        // Extract capabilities
        size_t caps_pos = json.find("\"capabilities\":");
        if (caps_pos != std::string::npos) 
        {
            size_t start = caps_pos + 15;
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
            std::string caps_json = json.substr(start, end - start);
            card._capabilities = AgentCapabilities::from_json(caps_json);
        }
        return card;
    }
}