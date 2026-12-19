#include <a2a/models/artifact.hpp>
#include <sstream>

/**
 * @file artifact.cpp
 * @brief A2A 任务产出物模型（Artifact）JSON 序列化与反序列化实现文件
 *
 * 采用轻量级字符串拼接与查找方式，实现产出物标识、名称、可选描述/MIME 类型/
 * URL/内容以及 metadata 扩展字典的 JSON 序列化，并提供基础字符串字段的反序列化。
 */

namespace a2a 
{
    std::string Artifact::to_json() const 
    {
        std::ostringstream oss;
        oss << "{";
        // Required fields
        oss << "\"id\":\"" << _id << "\",";
        oss << "\"name\":\"" << _name << "\"";
        // Optional fields
        if (_description.has_value()) 
            oss << ",\"description\":\"" << *_description << "\"";
        if (_mime_type.has_value()) 
            oss << ",\"mimeType\":\"" << *_mime_type << "\"";
        if (_url.has_value()) 
            oss << ",\"url\":\"" << *_url << "\"";
        if (_content.has_value()) 
            oss << ",\"content\":\"" << *_content << "\"";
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

    Artifact Artifact::from_json(const std::string& json) 
    {
        Artifact artifact;
        // Extract id
        size_t id_pos = json.find("\"id\":");
        if (id_pos != std::string::npos) 
        {
            size_t start = json.find("\"", id_pos + 5) + 1;
            size_t end = json.find("\"", start);
            artifact._id = json.substr(start, end - start);
        }
        // Extract name
        size_t name_pos = json.find("\"name\":");
        if (name_pos != std::string::npos) 
        {
            size_t start = json.find("\"", name_pos + 7) + 1;
            size_t end = json.find("\"", start);
            artifact._name = json.substr(start, end - start);
        }
        // Extract description (optional)
        size_t desc_pos = json.find("\"description\":");
        if (desc_pos != std::string::npos) 
        {
            size_t start = json.find("\"", desc_pos + 14) + 1;
            size_t end = json.find("\"", start);
            artifact._description = json.substr(start, end - start);
        }
        // Extract mimeType (optional)
        size_t mime_pos = json.find("\"mimeType\":");
        if (mime_pos != std::string::npos) 
        {
            size_t start = json.find("\"", mime_pos + 11) + 1;
            size_t end = json.find("\"", start);
            artifact._mime_type = json.substr(start, end - start);
        }
        // Extract url (optional)
        size_t url_pos = json.find("\"url\":");
        if (url_pos != std::string::npos) 
        {
            size_t start = json.find("\"", url_pos + 6) + 1;
            size_t end = json.find("\"", start);
            artifact._url = json.substr(start, end - start);
        }
        // Extract content (optional)
        size_t content_pos = json.find("\"content\":");
        if (content_pos != std::string::npos) 
        {
            size_t start = json.find("\"", content_pos + 10) + 1;
            size_t end = json.find("\"", start);
            artifact._content = json.substr(start, end - start);
        }
        return artifact;
    }
}