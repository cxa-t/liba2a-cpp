#ifndef __TASK_STORE_HPP__
#define __TASK_STORE_HPP__

/**
 * @file task_store.hpp
 * @brief A2A 服务端任务持久化存储抽象接口（ITaskStore）定义头文件
 *
 * 定义任务全生命周期存储与检索的纯虚接口契约（涵盖任务存取、局部状态更新、
 * 产出物追加及会话历史截断查询），使 TaskManager 调度层能够无缝切换内存存储
 * （MemoryTaskStore）或分布式持久化存储（如 RedisTaskStore）等不同后端实现。
 */

#pragma once

#include "../models/agent_task.hpp"
#include <string>
#include <optional>
#include <memory>

// 服务端任务持久化层的抽象纯虚接口（Strategy 策略模式 / Repository 仓储模式）
// 定义了所有任务存储后端（无论是内存版 MemoryTaskStore 还是分布式 RedisTaskStore）必须遵守的统一操作契约
namespace a2a 
{
    /**
     * @brief Interface for storing and retrieving agent tasks
     */
    class ITaskStore 
    {
    public:
        virtual ~ITaskStore() = default;
        // 任务的整体存取与存在性检查（CRUD 基础）
        /**
         * @brief Retrieve a task by its ID
         * @param task_id Task identifier
         * @return Task if found, nullopt otherwise 按主键查询完整任务对象
         */
        virtual std::optional<AgentTask> get_task(const std::string& task_id) = 0;
        
        /**
         * @brief Store or update a task
         * @param task Task to store 插入新任务或全量覆盖更新已有任务
         */
        virtual void set_task(const AgentTask& task) = 0;
        
        /**
         * @brief Update task status
         * @param task_id Task identifier
         * @param status New status
         * @param message Optional message associated with status 
         * 局部更新任务状态快照（TaskState 及可选状态说明）
         */
        virtual void update_status(const std::string& task_id, TaskState status, const std::string& message = "") = 0;
        
        /**
         * @brief Add artifact to task
         * @param task_id Task identifier
         * @param artifact Artifact to add
         * 向正在执行或刚完成的任务追加交付工件（Artifact）
         */
        virtual void add_artifact(const std::string& task_id, const Artifact& artifact) = 0;
        
        /**
         * @brief Add message to task history
         * @param task_id Task identifier
         * @param message Message to add
         * 往指定任务的对话历史中追加一条新消息
         */
        virtual void add_history_message(const std::string& task_id, const AgentMessage& message) = 0;
        
        /**
         * @brief Get history messages for a task/context
         * @param context_id Context identifier (or task_id)
         * @param max_length Maximum number of messages to return (0 = all)
         * @return Vector of history messages
         * 按会话上下文 ID（或任务 ID）拉取历史消息列表 0 = all
         */
        virtual std::vector<AgentMessage> get_history(const std::string& context_id, int max_length = 0) = 0;
        
        /**
         * @brief Delete a task
         * @param task_id Task identifier
         * @return true if task was deleted, false if not found 删除指定任务，返回 true 表示删除成功，false 表示任务本就不存在
         */
        virtual bool delete_task(const std::string& task_id) = 0;
        
        /**
         * @brief Check if task exists
         * @param task_id Task identifier
         * @return true if task exists
         * 轻量级存在性探测（在 Redis 后端中可直接对应 EXISTS 命令，无需把整个大 JSON 序列化对象拉回内存）
         */
        virtual bool task_exists(const std::string& task_id) = 0;
    };
}
#endif