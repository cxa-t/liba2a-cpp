#ifndef __AGENT_TASK_HPP__
#define __AGENT_TASK_HPP__

/**
 * @file agent_task.hpp
 * @brief A2A 协议核心任务聚合模型类（AgentTask）定义头文件
 *
 * 汇总任务唯一标识（id）、会话上下文（context_id）、瞬时状态快照（AgentTaskStatus）、
 * 对话消息历史（AgentMessage 列表）、交付产出物（Artifact 列表）及扩展元数据，
 * 构成任务存储与生命周期管理的核心实体，并提供链式构建器及 JSON 双向序列化接口。
 */

#pragma once

#include "task_status.hpp"
#include "artifact.hpp"
#include "agent_message.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>

namespace a2a 
{
    /**
     * @brief Agent Task - represents a task that can be processed by an agent
     */
    class AgentTask 
    {
    public:
        AgentTask() = default;
        
        AgentTask(const std::string& id, const std::string& context_id)
            : _id(id)
            , _context_id(context_id)
            , _status(TaskState::Submitted) {}
        
        // Getters
        const std::string& id() const { return _id; }
        const std::string& context_id() const { return _context_id; }
        const AgentTaskStatus& status() const { return _status; }
        const std::vector<Artifact>& artifacts() const { return _artifacts; }
        const std::vector<AgentMessage>& history() const { return _history; }
        const std::map<std::string, std::string>& metadata() const { return _metadata; }
        
        // Setters
        void set_id(const std::string& id) { _id = id; }
        void set_context_id(const std::string& context_id) { _context_id = context_id; }
        // 既支持传入带时间戳和说明文本的完整 AgentTaskStatus 对象，也允许业务代码直接传一个枚举，内部自动构造带当前系统时间的状态快照
        void set_status(const AgentTaskStatus& status) { _status = status; }
        void set_status(TaskState state) { _status = AgentTaskStatus(state); }
        
        /**
         * @brief Add an artifact to the task
         */
        void add_artifact(const Artifact& artifact) { _artifacts.push_back(artifact); }
        
        /**
         * @brief Add a message to the history
         */
        void add_history_message(const AgentMessage& message) { _history.push_back(message); }
        
        /**
         * @brief Add metadata
         */
        void add_metadata(const std::string& key, const std::string& value) { _metadata[key] = value; }
        
        /**
         * @brief Check if task is in terminal state
         */
        bool is_terminal() const { return _status.is_terminal(); }
        
        /**
         * @brief Serialize to JSON
         */
        std::string to_json() const;
        
        /**
         * @brief Deserialize from JSON
         */
        static AgentTask from_json(const std::string& json);
        
        /**
         * @brief Create a new AgentTask
         */
        static AgentTask create() { return AgentTask(); }
        
        /**
         * @brief Fluent API methods
         */
        AgentTask& with_id(const std::string& id) 
        {
            _id = id;
            return *this;
        }
        
        AgentTask& with_context_id(const std::string& context_id) 
        {
            _context_id = context_id;
            return *this;
        }
        
        AgentTask& with_status(TaskState state) 
        {
            _status = AgentTaskStatus(state);
            return *this;
        }
        
        AgentTask& with_artifact(const Artifact& artifact) 
        {
            _artifacts.push_back(artifact);
            return *this;
        }
        
        AgentTask& with_history_message(const AgentMessage& message) 
        {
            _history.push_back(message);
            return *this;
        }
    private:
        std::string _id;                                    // 任务的全局唯一标识符
        std::string _context_id;                            // 所属多轮会话的上下文 ID
        AgentTaskStatus _status;                            // 任务的当前瞬时状态快照
        std::vector<Artifact> _artifacts;                   // 任务执行产出的交付工件列表
        std::vector<AgentMessage> _history;                 // 该任务生命周期内的完整对话消息历史列表
        std::map<std::string, std::string> _metadata;       // 任务级别的扩展元数据键值对字典
    };
}
#endif