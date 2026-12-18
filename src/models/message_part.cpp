#include <a2a/models/message_part.hpp>
#include <sstream>
#include <iomanip>
#include <algorithm>

/**
 * @file message_part.cpp
 * @brief A2A 协议多模态消息分片（TextPart/FilePart/DataPart）序列化与工厂实现文件
 *
 * 实现 UTF-8 安全的 JSON 字符串转义、标准 Base64 二进制编码、三大分片子类的
 * JSON 序列化方法，以及基于 "kind" 字段分发的多态工厂反序列化方法 Part::from_json。
 */

namespace a2a 
{
    // Helper function to escape JSON string
    // 把任意一段普通 C++ 字符串（例如包含双引号、换行符、中文/Emoji UTF-8 字节或控制字符），安全地转换成可以直接放进 JSON "..." 里面、不会破坏 JSON 语法的转义后字符串
    static std::string escape_json_string(const std::string& input) 
    {
        std::ostringstream oss;
        // char 默认是有符号的
        // UTF-8 编码的中文的每一个字节的值通常都大于 127（即 0x80 ~ 0xFF）。如果用普通的 char 遍历，这些字节就会变成负数！
        // 一旦变成负数，下面判断 if (c < 0x20) 就会全部误判为 true，导致所有中文都被错误地当成控制字符转义成 \u...（甚至打印出 ffffffe4 这种乱码）。
        // 改成 unsigned char 后，字节值范围是 0 ~ 255（0x00 ~ 0xFF），UTF-8 字节就不会变成负数，能够原样安全通过
        for (unsigned char c : input) // Use unsigned char to handle UTF-8 properly
        {  
            switch (c) 
            {
                // 字符串内部如果直接出现双引号、反斜杠或这几个常见控制字符（退格、换页、换行、回车、制表符），会导致 JSON 解析器报错
                // 这里把它们分别转成对应的两字符转义序列（例如真正的换行符 0x0A 转成字面量的 \n）
                case '"':  oss << "\\\""; break;
                case '\\': oss << "\\\\"; break;
                case '\b': oss << "\\b"; break;
                case '\f': oss << "\\f"; break;
                case '\n': oss << "\\n"; break;
                case '\r': oss << "\\r"; break;
                case '\t': oss << "\\t"; break;
                default:
                    if (c < 0x20) // ASCII 码 0x00 ~ 0x1F（十进制 0 ~ 31）全是不可见的控制字符 禁止出现
                    {
                        // Control characters only (0x00-0x1F)
                        oss << "\\u"  << std::hex << std::setw(4) << std::setfill('0') 
                            << static_cast<int>(c);//如果不强转成 int，oss << c 会把它当成字符直接输出（不可见控制字符），而不是输出数字
                    } 
                    else 
                        oss << static_cast<char>(c); // Normal characters including UTF-8 bytes (0x20-0xFF)
            }
        }
        return oss.str();
    }

    // Base64 encoding helper (simplified)
    static std::string base64_encode(const std::vector<uint8_t>& data) 
    {
        static const char* base64_chars = 
            "ABCDEFGHIJKLMNOPQRSTUVWXYZ"  // 0 ~ 25
            "abcdefghijklmnopqrstuvwxyz"  // 26 ~ 51
            "0123456789+/";               // 52 ~ 63
        std::string ret;
        int i = 0;
        int j = 0;
        uint8_t char_array_3[3];
        uint8_t char_array_4[4];
        size_t in_len = data.size();
        const uint8_t* bytes_to_encode = data.data();
        // 每攒满 3 个字节就做一次位运算切分 进行base64编码
        // 3 个字节 24bit 拆成 4 个 6bit 索引
        while (in_len--) 
        {
            char_array_3[i++] = *(bytes_to_encode++);
            if (i == 3) 
            {
                char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;//高六位
                char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);//低两位和高四位
                char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
                char_array_4[3] = char_array_3[2] & 0x3f;
                for(i = 0; i < 4; i++)
                    ret += base64_chars[char_array_4[i]];
                i = 0;
            }
        }
        // 处理末尾不足 3 个字节的“尾巴”并补 =
        if (i) 
        {
            for(j = i; j < 3; j++)
                char_array_3[j] = '\0';
            
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            
            for (j = 0; j < i + 1; j++)
                ret += base64_chars[char_array_4[j]];
            
            while((i++ < 3))
                ret += '=';
        }
        return ret;
    }

    // TextPart implementation
    std::string TextPart::to_json() const 
    {
        std::ostringstream oss;
        oss << "{"
            << "\"kind\":\"text\","
            << "\"text\":\"" << escape_json_string(_text) << "\""
            << "}";
        return oss.str();
    }

    // FilePart implementation
    std::string FilePart::to_json() const 
    {
        std::ostringstream oss;
        oss << "{"
            << "\"kind\":\"file\","
            << "\"file\":{"
            << "\"filename\":\"" << _filename << "\","
            << "\"mimeType\":\"" << _mime_type << "\","
            << "\"data\":\"" << base64_encode(_data) << "\""
            << "}}";
        return oss.str();
    }

    // DataPart implementation
    std::string DataPart::to_json() const 
    {
        std::ostringstream oss;
        oss << "{"
            << "\"kind\":\"data\","
            << "\"data\":" << _data_json
            << "}";
        return oss.str();
    }

    // Part factory method
    std::unique_ptr<Part> Part::from_json(const std::string& json) 
    {
        // Simplified parsing - in production use nlohmann/json
        // Determine kind
        size_t kind_pos = json.find("\"kind\":");
        if (kind_pos == std::string::npos)
            return nullptr;
        // {"kind":"text","text":"hello"}
        size_t kind_start = json.find("\"", kind_pos + 7) + 1; // 跳过 "kind": 这 7 个字符（注意 \" 在内存里只算 1 个字符）。
        size_t kind_end = json.find("\"", kind_start);
        std::string kind = json.substr(kind_start, kind_end - kind_start);
        
        if (kind == "text") 
        {
            size_t text_pos = json.find("\"text\":");
            if (text_pos != std::string::npos) 
            {
                size_t text_start = json.find("\"", text_pos + 7) + 1;
                size_t text_end = json.find("\"", text_start);
                std::string text = json.substr(text_start, text_end - text_start);
                return std::make_unique<TextPart>(text);
            }
        } 
        else if (kind == "file") 
        {
            // Simplified file parsing
            // 硬编码的占位符：根本没有去解析 JSON 里的 filename、mimeType 和 Base64 data，而是直接返回默认 FilePart
            return std::make_unique<FilePart>("file.dat", "application/octet-stream", std::vector<uint8_t>());
        } 
        else if (kind == "data") 
        {
            size_t data_pos = json.find("\"data\":");
            if (data_pos != std::string::npos) 
            {
                size_t data_start = data_pos + 7;
                size_t brace_count = 0;
                size_t data_end = data_start;
                for (size_t i = data_start; i < json.length(); ++i) 
                {
                    if (json[i] == '{' || json[i] == '[') brace_count++;
                    else if (json[i] == '}' || json[i] == ']') 
                    {
                        if (brace_count > 0) brace_count--;
                        else 
                        {
                            data_end = i;
                            break;
                        }
                    }
                }
                std::string data = json.substr(data_start, data_end - data_start);
                return std::make_unique<DataPart>(data);
            }
        }
        return nullptr;
    }
}