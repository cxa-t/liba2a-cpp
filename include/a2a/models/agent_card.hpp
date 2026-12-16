#ifndef __AGENT_CARD_HPP__
#define __AGENT_CARD_HPP__

/**
 * @file agent_card.hpp
 * @brief A2A 协议智能体名片模型（AgentCard）及能力/技能结构体定义头文件
 *
 * 定义智能体服务发现的核心元数据模型 AgentCard 及其关联结构体（AgentCapabilities
 * 协议能力集、AgentSkill 业务技能单元、AgentProvider 提供方信息），支持链式构建
 * （Fluent API）与 JSON 双向序列化，用于多智能体网络中的能力宣告与动态路由匹配。
 */

#pragma once

#include "../core/types.hpp"
#include <string>
#include <vector>
#include <map>
#include <optional>

namespace a2a 
{
    /**
     * @brief Agent Capabilities
     */
    // 协议级通信能力开关
    struct AgentCapabilities 
    {
        bool streaming = false;              // 是否支持 message/stream 和 tasks/resubscribe SSE 流式响应
        bool push_notifications = false;     // 是否支持 tasks/pushNotificationConfig/set Webhook 异步推送通知
        bool task_management = true;         // 是否支持异步任务状态查询（tasks/get）与取消（tasks/cancel）
        std::string to_json() const;
        static AgentCapabilities from_json(const std::string& json);
    };
    /**
     * @brief Agent Skill - a unit of capability
     */
    struct AgentSkill 
    {
        std::string name;                       // 技能名称
        std::string description;                // 自然语言描述
        std::vector<std::string> input_modes;   // 该技能支持的输入模态列表
        std::vector<std::string> output_modes;  // 该技能支持的输出模态列表
        std::string to_json() const;
        static AgentSkill from_json(const std::string& json);
    };

    /**
     * @brief Agent Provider information
     */
    struct AgentProvider 
    {
        std::string name;                // 记录开发或托管该智能体的开发者名称
        std::string organization;        // 所属组织
        std::optional<std::string> url;  // 主页链接
        std::string to_json() const;
        static AgentProvider from_json(const std::string& json);
    };

    /**
     * @brief Agent Card - conveys key information about an agent
     */
    class AgentCard 
    {
    public:
        AgentCard() = default;
        
        // Getters
        const std::string& name() const { return _name; }
        const std::string& description() const { return _description; }
        const std::string& url() const { return _url; }
        const std::string& version() const { return _version; }
        const std::string& protocol_version() const { return _protocol_version; }
        const std::optional<std::string>& icon_url() const { return _icon_url; }
        const std::optional<std::string>& documentation_url() const { return _documentation_url; }
        const AgentCapabilities& capabilities() const { return _capabilities; }
        const std::vector<std::string>& default_input_modes() const { return _default_input_modes; }
        const std::vector<std::string>& default_output_modes() const { return _default_output_modes; }
        const std::vector<AgentSkill>& skills() const { return _skills; }
        AgentTransport preferred_transport() const { return _preferred_transport; }
        const std::optional<AgentProvider>& provider() const { return _provider; }
        
        // Setters
        void set_name(const std::string& name) { _name = name; }
        void set_description(const std::string& desc) { _description = desc; }
        void set_url(const std::string& url) { _url = url; }
        void set_version(const std::string& version) { _version = version; }
        void set_protocol_version(const std::string& version) { _protocol_version = version; }
        void set_icon_url(const std::string& url) { _icon_url = url; }
        void set_documentation_url(const std::string& url) { _documentation_url = url; }
        void set_capabilities(const AgentCapabilities& caps) { _capabilities = caps; }
        void set_preferred_transport(AgentTransport transport) { _preferred_transport = transport; }
        void set_provider(const AgentProvider& provider) { _provider = provider; }
        
        void add_input_mode(const std::string& mode) { _default_input_modes.push_back(mode); }
        void add_output_mode(const std::string& mode) { _default_output_modes.push_back(mode); }
        void add_skill(const AgentSkill& skill) { _skills.push_back(skill); }
        
        /**
         * @brief Serialize to JSON
         */
        std::string to_json() const;
        
        /**
         * @brief Deserialize from JSON
         */
        static AgentCard from_json(const std::string& json);
        
        /**
         * @brief Create a new AgentCard
         */
        static AgentCard create() { return AgentCard(); }
        
        /**
         * @brief Fluent API methods
         */
        AgentCard& with_name(const std::string& name) 
        {
            _name = name;
            return *this;
        }
        
        AgentCard& with_description(const std::string& desc) 
        {
            _description = desc;
            return *this;
        }
        
        AgentCard& with_url(const std::string& url) 
        {
            _url = url;
            return *this;
        }
        
        AgentCard& with_version(const std::string& version) 
        {
            _version = version;
            return *this;
        }
        
        AgentCard& with_capabilities(const AgentCapabilities& caps) 
        {
            _capabilities = caps;
            return *this;
        }
        
        AgentCard& with_input_mode(const std::string& mode) 
        {
            _default_input_modes.push_back(mode);
            return *this;
        }
        
        AgentCard& with_output_mode(const std::string& mode) 
        {
            _default_output_modes.push_back(mode);
            return *this;
        }
        
        AgentCard& with_skill(const AgentSkill& skill) 
        {
            _skills.push_back(skill);
            return *this;
        }

    private:
        std::string _name;                                             // 智能体名称
        std::string _description;                                      // 功能总述
        std::string _url;                                              // 接收 JSON-RPC 请求的 Endpoint 地址
        std::string _version;                                          // 智能体自身版本号
        std::string _protocol_version = "0.3.0";                       // 锁定所遵循的 A2A 协议规范版本
        std::optional<std::string> _icon_url;                          // 图标链接
        std::optional<std::string> _documentation_url;                 // 接口文档链接
        AgentCapabilities _capabilities;                               // 
        std::vector<std::string> _default_input_modes = {"text"};
        std::vector<std::string> _default_output_modes = {"text"};
        std::vector<AgentSkill> _skills;
        AgentTransport _preferred_transport = AgentTransport::JsonRpc; // 默认首选 JSON-RPC 2.0 传输方式
        std::optional<AgentProvider> _provider;                        // 提供方信息
    };
}
#endif