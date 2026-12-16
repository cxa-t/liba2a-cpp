#ifndef __TASK_MANAGER_HPP__
#define __TASK_MANAGER_HPP__

/**
 * @file task_manager.hpp
 * @brief A2A 服务端核心任务生命周期与业务调度管理器（TaskManager）定义头文件
 *
 * 作为服务端核心编排引擎，封装任务创建、状态机流转、取消校验、工件追加及
 * 同步/流式消息分发逻辑；通过 ITaskStore 依赖注入解耦存储后端，通过 std::function
 * 生命周期回调机制（消息接收、任务创建/更新/取消、名片查询）解耦具体智能体业务逻辑，
 * 并采用 Pimpl 模式隔离内部并发与实现细节。
 */

#pragma once

#include "task_store.hpp"
#include "../models/agent_task.hpp"
#include "../models/agent_card.hpp"
#include "../models/agent_message.hpp"
#include "../models/message_send_params.hpp"
#include "../models/a2a_response.hpp"
#include <functional>
#include <memory>
#include <string>

namespace a2a 
{

    /**
     * @brief Task Manager - manages the complete lifecycle of agent tasks
     */
    class TaskManager 
    {
    public:
        /**
         * @brief Callback type for message received
         * Returns either AgentMessage or AgentTask
         */
        using MessageCallback = std::function<A2AResponse(const MessageSendParams&)>;
        
        /**
         * @brief Callback type for task lifecycle events
         */
        using TaskCallback = std::function<void(const AgentTask&)>;
        
        /**
         * @brief Callback type for agent card query
         */
        using AgentCardCallback = std::function<AgentCard(const std::string& agent_url)>;
        
        /**
         * @brief Construct with optional custom task store
         */
        explicit TaskManager(std::shared_ptr<ITaskStore> task_store = nullptr);
        
        ~TaskManager();
        
        // Disable copy, enable move
        TaskManager(const TaskManager&) = delete;
        TaskManager& operator=(const TaskManager&) = delete;
        TaskManager(TaskManager&&) noexcept;
        TaskManager& operator=(TaskManager&&) noexcept;
        
        // === Lifecycle Callbacks ===
        
        /**
         * @brief Set callback for when a message is received
         * This is the main handler for agent logic
         */
        // 这是每个智能体最重要的入口。当服务端收到 message/send 请求时，会触发这个回调
        // 开发者在回调里处理请求后，既可以直接返回一条即时 AgentMessage，也可以返回一个跟踪进度的 AgentTask
        void set_on_message_received(MessageCallback callback);
        
        /**
         * @brief Set callback for when a task is created
         * 新任务创建入库时触发（可用于日志审计或初始化资源）
         */
        void set_on_task_created(TaskCallback callback);
        
        /**
         * @brief Set callback for when a task is cancelled
         * 任务被取消时触发（可用于通知后台推理线程及时中止计算、释放 GPU 算力）
         */
        void set_on_task_cancelled(TaskCallback callback);
        
        /**
         * @brief Set callback for when a task is updated
         * 任务状态变更（如进入 Running 或 Completed）或产出新工件时触发（非常适合用来驱动 SSE 推送或 Webhook 通知）
         */
        void set_on_task_updated(TaskCallback callback);
        
        /**
         * @brief Set callback for agent card queries
         * 当外部访问名片端点时动态生成或返回当前智能体的 AgentCard
         */
        void set_on_agent_card_query(AgentCardCallback callback);
        
        // === Task Operations ===
        
        /**
         * @brief Create a new task
         * @param context_id Optional context ID (generated if not provided)
         * @param task_id Optional task ID (generated if not provided)
         * @return Created task
         * 创建处于 Submitted 状态的新任务 写入 ITaskStore 并触发 on_task_created 回调
         */
        AgentTask create_task(const std::string& context_id = "", const std::string& task_id = "");
        
        /**
         * @brief Get a task by ID
         * @param task_id Task identifier
         * @return Task if found
         * @throws A2AException if not found
         * 从存储中检索任务；若不存在则抛出 A2AException(ErrorCode::TaskNotFound)
         */
        AgentTask get_task(const std::string& task_id);
        
        /**
         * @brief Cancel a task
         * @param task_id Task identifier
         * @return Updated task
         * @throws A2AException if task cannot be cancelled
         * 先检查任务是否已处于终态（is_terminal()），若已结束则抛出 ErrorCode::TaskNotCancelable
         * 否则将状态更新为 TaskState::Canceled 并触发 on_task_cancelled 回调
         */
        AgentTask cancel_task(const std::string& task_id);
        
        /**
         * @brief Update task status
         * @param task_id Task identifier
         * @param status New status
         * @param message Optional message
         * 推进任务状态，并可顺便把附带的过程消息写入历史记录，同时触发 on_task_updated
         */
        void update_status(const std::string& task_id, TaskState status, const AgentMessage* message = nullptr);
        
        /**
         * @brief Add artifact to task
         * @param task_id Task identifier
         * @param artifact Artifact to add
         * 将执行生成的交付工件追加到指定任务中，并触发更新事件
         */
        void return_artifact(const std::string& task_id, const Artifact& artifact);
        
        // === Message Processing ===
        
        /**
         * @brief Process a message (non-streaming)
         * @param params Message parameters
         * @return Response (Task or Message)
         * 校验并执行挂载的 on_message_received_ 回调（若未设置处理器则抛出错误）
         */
        A2AResponse send_message(const MessageSendParams& params);
        
        /**
         * @brief Process a message (streaming)
         * @param params Message parameters
         * @param callback Called for each event
         * 流式处理消息，每产生一段增量结果或状态更新便通过 callback 实时推出
         */
        void send_message_streaming(const MessageSendParams& params, std::function<void(const std::string&)> callback);
        
        // 对外提供名片查询与底层存储句柄访问
        /**
         * @brief Get agent card
         * @param agent_url Agent URL
         * @return AgentCard
         */
        AgentCard get_agent_card(const std::string& agent_url);
        
        /**
         * @brief Get the task store
         * @return Shared pointer to task store
         */
        std::shared_ptr<ITaskStore> get_task_store() const;

    private:
        class Impl;
        std::unique_ptr<Impl> _impl;
    };
}
#endif