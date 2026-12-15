#ifndef __AGENT_MESSAGE_HPP__
#define __AGENT_MESSAGE_HPP__

/**
 * @file agent_message.hpp
 * @brief A2A 协议核心消息模型类（AgentMessage）定义头文件
 *
 * 封装智能体单轮通信消息的完整元数据（message_id、context_id、task_id、role）
 * 与多模态分片列表（parts），通过原型模式 clone() 实现深拷贝语义，并提供支持
 * 链式调用的 Fluent API 构建器及 JSON 双向序列化接口。
 */

#pragma once

#include "../core/types.hpp"
#include "message_part.hpp"
#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <ctime>

namespace a2a 
{
    /**
     * @brief Agent Message - represents a message in the A2A protocol
     */
    class AgentMessage 
    {
    public:
        AgentMessage() = default;
        
        // Copy constructor
        AgentMessage(const AgentMessage& other)
            : _message_id(other._message_id)
            , _context_id(other._context_id)
            , _task_id(other._task_id)
            , _role(other._role)
        {
            // Deep copy parts
            for (const auto& part : other._parts) 
                _parts.push_back(part->clone());
        }
        
        // Copy assignment
        AgentMessage& operator=(const AgentMessage& other) 
        {
            if (this != &other) 
            {
                _message_id = other._message_id;
                _context_id = other._context_id;
                _task_id = other._task_id;
                _role = other._role;
                // Deep copy parts
                _parts.clear();
                for (const auto& part : other._parts) 
                    _parts.push_back(part->clone());
            }
            return *this;
        }
        
        // 因为自定义了拷贝操作，编译器不会自动生成移动操作
        // 这里显式声明 恢复移动构造和移动赋值，保证在函数返回或 std::move 时直接转移指针所有权，零内存拷贝
        // Move constructor and assignment (default)
        AgentMessage(AgentMessage&&) = default;
        AgentMessage& operator=(AgentMessage&&) = default;
        
        // Getters
        const std::string& message_id() const { return _message_id; }
        const std::optional<std::string>& context_id() const { return _context_id; }
        const std::optional<std::string>& task_id() const { return _task_id; }
        MessageRole role() const { return _role; }
        const std::vector<std::unique_ptr<Part>>& parts() const { return _parts; }
        
        // Setters
        void set_message_id(const std::string& id) { _message_id = id; }
        void set_context_id(const std::string& id) { _context_id = id; }
        void set_task_id(const std::string& id) { _task_id = id; }
        void set_role(MessageRole role) { _role = role; }
        
        /**
         * @brief Add a text part to the message
         */
        void add_text_part(const std::string& text) 
        {
            _parts.push_back(std::make_unique<TextPart>(text));
        }
        
        /**
         * @brief Add a file part to the message
         */
        void add_file_part(const std::string& filename, const std::string& mime_type, const std::vector<uint8_t>& data) 
        {
            _parts.push_back(std::make_unique<FilePart>(filename, mime_type, data));
        }
        
        /**
         * @brief Add a data part to the message
         */
        void add_data_part(const std::string& data_json) 
        {
            _parts.push_back(std::make_unique<DataPart>(data_json));
        }
        
        /**
         * @brief Add a part (takes ownership)
         */
        void add_part(std::unique_ptr<Part> part) 
        {
            _parts.push_back(std::move(part));
        }
        
        /**
         * @brief Get the first text part content (convenience method)
         */
        std::string get_text() const 
        {
            for (const auto& part : _parts) 
                if (part->kind() == PartKind::Text) 
                    return static_cast<const TextPart*>(part.get())->text();
            return "";
        }
        
        /**
         * @brief Serialize to JSON
         */
        std::string to_json() const;
        
        /**
         * @brief Deserialize from JSON
         */
        static AgentMessage from_json(const std::string& json);
        
        /**
         * @brief Create a new AgentMessage with default values
         */
        static AgentMessage create() 
        {
            AgentMessage msg;
            msg._message_id = "msg-" + std::to_string(std::time(nullptr));
            return msg;
        }
        
        /**
         * @brief Fluent API methods for building messages
         * 流式链式调用设计
         */
        AgentMessage& with_message_id(const std::string& id) 
        {
            _message_id = id;
            return *this;
        }
        
        AgentMessage& with_context_id(const std::string& id) 
        {
            _context_id = id;
            return *this;
        }
        
        AgentMessage& with_task_id(const std::string& id) 
        {
            _task_id = id;
            return *this;
        }
        
        AgentMessage& with_role(MessageRole role) 
        {
            _role = role;
            return *this;
        }
        
        AgentMessage& with_text(const std::string& text) 
        {
            add_text_part(text);
            return *this;
        }

    private:
        std::string _message_id;                      // 当前消息的唯一标识符
        std::optional<std::string> _context_id;       // 多轮对话的上下文 ID
        std::optional<std::string> _task_id;          // 关联的任务 ID
        MessageRole _role = MessageRole::User;        // 发送者角色 默认 User，在多智能体编排中上游调度器给下游发消息也算 User，下游回复则为 Agent
        std::vector<std::unique_ptr<Part>> _parts;    // 存储多个多态分片（文本、文件、结构化 JSON 数据）的智能指针数组，实现单条消息的多模态复合负载
    };
}
#endif