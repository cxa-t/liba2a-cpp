#ifndef __ARTIFACT_HPP__
#define __ARTIFACT_HPP__

#pragma once

#include <string>
#include <optional>
#include <map>

namespace a2a 
{
    /**
     * @brief Artifact - represents output produced by an agent
     */
    class Artifact 
    {
    public:
        Artifact() = default;
        
        Artifact(const std::string& id, const std::string& name)
            : _id(id)
            , _name(name) 
        {}
        
        // Getters
        const std::string& id() const { return _id; }
        const std::string& name() const { return _name; }
        const std::optional<std::string>& description() const { return _description; }
        const std::optional<std::string>& mime_type() const { return _mime_type; }
        const std::optional<std::string>& url() const { return _url; }
        const std::optional<std::string>& content() const { return _content; }
        const std::map<std::string, std::string>& metadata() const { return _metadata; }
        
        // Setters
        void set_id(const std::string& id) { _id = id; }
        void set_name(const std::string& name) { _name = name; }
        void set_description(const std::string& desc) { _description = desc; }
        void set_mime_type(const std::string& type) { _mime_type = type; }
        void set_url(const std::string& url) { _url = url; }
        void set_content(const std::string& content) { _content = content; }
        void add_metadata(const std::string& key, const std::string& value) { _metadata[key] = value; }
        
        /**
         * @brief Serialize to JSON
         */
        std::string to_json() const;
        
        /**
         * @brief Deserialize from JSON
         */
        static Artifact from_json(const std::string& json);
        
        /**
         * @brief Create a new Artifact  
         */
        static Artifact create() { return Artifact(); }
        
        //例子：
        // auto artifact = Artifact::create()
        // .with_id("art-001").with_name("math_solution").with_mime_type("text/plain")
        // .with_content("42").with_metadata("solver", "qwen-max");
        /**
         * @brief Fluent API methods
         */
        Artifact& with_id(const std::string& id) 
        {
            _id = id;
            return *this;
        }
        
        Artifact& with_name(const std::string& name) 
        {
            _name = name;
            return *this;
        }
        
        Artifact& with_description(const std::string& desc) 
        {
            _description = desc;
            return *this;
        }
        
        Artifact& with_mime_type(const std::string& type) 
        {
            _mime_type = type;
            return *this;
        }
        
        Artifact& with_url(const std::string& url) 
        {
            _url = url;
            return *this;
        }
        
        Artifact& with_content(const std::string& content) 
        {
            _content = content;
            return *this;
        }
        
        Artifact& with_metadata(const std::string& key, const std::string& value) 
        {
            _metadata[key] = value;
            return *this;
        }

    private:
        std::string _id;                               // 工件唯一标识
        std::string _name;                             // 工件名称
        std::optional<std::string> _description;       // 用自然语言补充介绍这个工件的内容背景
        std::optional<std::string> _mime_type;         // 工件数据的媒体格式类型
        std::optional<std::string> _url;               // 工件的外部下载或访问地址 当产出物体积太大、不适合直接塞进 JSON 报文中传输时，服务端先将其上传至文件存储，再把下载链接填入 url_ 返回给客户端。
        std::optional<std::string> _content;           // 工件的直接文本/字符串内容 与 url_ 互补，小型结果直接放在 content_ 中随响应一步到位返回，无需客户端再发起第二次 HTTP 请求下载
        std::map<std::string, std::string> _metadata;  // 协议预留的“万能扩展口袋”，用来存放不属于 A2A 标准字段、但业务侧关心的附加指标
    };
}
#endif