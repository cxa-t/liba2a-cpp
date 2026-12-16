#ifndef __MESSAGE_SEND_PARAMS_HPP__
#define __MESSAGE_SEND_PARAMS_HPP__

/**
 * @file message_send_params.hpp
 * @brief A2A 协议核心 RPC 方法请求参数模型定义头文件
 *
 * 定义消息发送参数类（MessageSendParams，支持链式构建）、任务详情查询参数
 * 结构体（TaskQueryParams）及单任务标识操作参数结构体（TaskIdParams），封装
 * 对应 JSON-RPC 请求中 params 负载的强类型字段与双向序列化接口。
 */

#pragma once

#include "agent_message.hpp"
#include <optional>

namespace a2a 
{
    /**
     * @brief Parameters for sending a message to an agent
     */
    class MessageSendParams 
    {
    public:
        MessageSendParams() = default;
        
        explicit MessageSendParams(const AgentMessage& message)
            : _message(message) 
        {}
        
        // Getters
        const AgentMessage& message() const { return _message; }
        const std::optional<int>& history_length() const { return _history_length; }
        const std::optional<std::string>& context_id() const { return _context_id; }
        const std::optional<std::string>& task_id() const { return _task_id; }
        
        // Setters
        void set_message(const AgentMessage& message) { _message = message; }
        void set_history_length(int length) { _history_length = length; }
        void set_context_id(const std::string& id) { _context_id = id; }
        void set_task_id(const std::string& id) { _task_id = id; }
        
        /**
         * @brief Serialize to JSON
         */
        std::string to_json() const;
        
        /**
         * @brief Deserialize from JSON
         */
        static MessageSendParams from_json(const std::string& json);
        
        /**
         * @brief Create a new MessageSendParams
         */
        static MessageSendParams create() { return MessageSendParams(); }
        
        /**
         * @brief Fluent API methods
         */
        MessageSendParams& with_message(const AgentMessage& message) 
        {
            _message = message;
            return *this;
        }
        
        MessageSendParams& with_history_length(int length) 
        {
            _history_length = length;
            return *this;
        }
        
        MessageSendParams& with_context_id(const std::string& id) 
        {
            _context_id = id;
            return *this;
        }
        
        MessageSendParams& with_task_id(const std::string& id) 
        {
            _task_id = id;
            return *this;
        }

    private:
        AgentMessage _message;                   // 发送给目标智能体的具体消息对象
        std::optional<int> _history_length;      // 截断控制参数。告诉服务端在返回任务结果时，最多附带最近多少条历史消息
        std::optional<std::string> _context_id;  // 指定本次消息所属的多轮会话上下文 ID，让智能体能够关联前几轮对话记忆
        std::optional<std::string> _task_id;     // 如果这条消息是对某个已有任务的追加指令（例如补充材料或回答智能体的反问），就传入该任务的 ID；如果是发起全新任务，则留空（std::nullopt）
    };

    /**
     * @brief Parameters for querying a task
     */
    // 任务查询参数结构体
    struct TaskQueryParams 
    {
        std::string id;
        std::optional<int> history_length;
        std::map<std::string, std::string> metadata;
        std::string to_json() const;
        static TaskQueryParams from_json(const std::string& json);
    };

    /**
     * @brief Parameters for task ID operations
     */
    // 单任务 ID 操作参数结构体
    struct TaskIdParams 
    {
        std::string id;
        std::string to_json() const;
        static TaskIdParams from_json(const std::string& json);
    };
}
#endif