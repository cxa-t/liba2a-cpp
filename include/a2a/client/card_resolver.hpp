#ifndef __CARD_RESOLVER_HPP__
#define __CARD_RESOLVER_HPP__

/**
 * @file card_resolver.hpp
 * @brief A2A 协议智能体名片解析器（A2ACardResolver）定义头文件
 *
 * 封装从远程智能体标准发现端点（默认 /.well-known/agent-card.json）通过 HTTP GET
 * 拉取并反序列化 AgentCard 元信息的客户端工具类，采用 Pimpl 模式隔离底层网络实现。
 */

#pragma once

#include "../models/agent_card.hpp"
#include "../core/http_client.hpp"
#include <string>
#include <memory>

namespace a2a 
{
    /**
     * @brief Resolves Agent Card information from an A2A-compatible endpoint
     */
    // 在正式使用 A2AClient 向某个远程智能体派发任务之前，通常先通过 A2ACardResolver 访问该智能体公开的元信息端点，拉取并解析它的电子名片
    class A2ACardResolver 
    {
    public:
        /**
         * @brief Construct resolver with base URL
         * @param base_url Base URL of the agent service
         * @param agent_card_path Path to agent card (default: "/.well-known/agent-card.json") A2A 协议遵循互联网标准（RFC 8615 Well-Known URIs）约定的默认名片暴露路径
         */
        explicit A2ACardResolver(const std::string& base_url, const std::string& agent_card_path = "/.well-known/agent-card.json");
        
        ~A2ACardResolver();
        
        // Disable copy, enable move
        A2ACardResolver(const A2ACardResolver&) = delete;
        A2ACardResolver& operator=(const A2ACardResolver&) = delete;
        A2ACardResolver(A2ACardResolver&&) noexcept;
        A2ACardResolver& operator=(A2ACardResolver&&) noexcept;
        
        /**
         * @brief Get the agent card asynchronously
         * @return AgentCard object
         * @throws A2AException if request fails or JSON is invalid
         */
        AgentCard get_agent_card();
        
        /**
         * @brief Get the full agent card URL
         */
        std::string get_agent_card_url() const;

    private:
        class Impl;
        std::unique_ptr<Impl> _impl;
    };

}
#endif