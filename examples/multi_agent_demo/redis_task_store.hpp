#ifndef __REDIS_TASK_STORE_HPP__
#define __REDIS_TASK_STORE_HPP__
#pragma once

#include <a2a/server/task_store.hpp>
#include <hiredis/hiredis.h>
#include <memory>
#include <string>
#include <vector>
#include <mutex>
#include <stdexcept>

/**
 * @file redis_task_store.hpp
 * @brief 基于 hiredis 的分布式 Redis 任务存储（RedisTaskStore）头文件
 *
 * 继承并实现 ITaskStore 接口，使用 Redis 共享存储任务状态与对话历史，支持多进程/
 * 跨机器部署的智能体共享上下文；内置统一的 a2a: 键前缀、断线重连辅助与互斥锁保护。
 */

namespace a2a 
{

    /**
     * @brief Redis-based TaskStore implementation for distributed deployment
     * 
     * This implementation uses Redis to store tasks and history messages,
     * allowing multiple agents in different processes/machines to share the same storage.
     */
    class RedisTaskStore : public ITaskStore 
    {
    public:
        /**
         * @brief Construct with Redis connection parameters
         * @param host Redis host (default: localhost)
         * @param port Redis port (default: 6379)
         */
        explicit RedisTaskStore(const std::string& host = "127.0.0.1", int port = 6379);//Redis 的默认本机地址和默认端口
        
        ~RedisTaskStore();
        
        // Disable copy, enable move
        RedisTaskStore(const RedisTaskStore&) = delete;
        RedisTaskStore& operator=(const RedisTaskStore&) = delete;
        RedisTaskStore(RedisTaskStore&&) noexcept = default;
        RedisTaskStore& operator=(RedisTaskStore&&) noexcept = default;
        
        // ITaskStore interface implementation
        std::optional<AgentTask> get_task(const std::string& task_id) override;
        void set_task(const AgentTask& task) override;
        bool task_exists(const std::string& task_id) override;
        bool delete_task(const std::string& task_id) override;
        void update_status(const std::string& task_id, TaskState status, const std::string& message = "") override;
        void add_artifact(const std::string& task_id, const Artifact& artifact) override;
        void add_history_message(const std::string& task_id, const AgentMessage& message) override;
        std::vector<AgentMessage> get_history(const std::string& context_id, int max_length = 0) override;

    private:
        /**
         * @brief Get Redis key for task
         */
        std::string task_key(const std::string& task_id) const { return "a2a:task:" + task_id; }
        
        /**
         * @brief Get Redis key for history
         */
        std::string history_key(const std::string& context_id) const { return "a2a:history:" + context_id; }
        
        /**
         * @brief Execute Redis command and check for errors
         */
        redisReply* execute_command(const char* format, ...);
        
        /**
         * @brief Reconnect to Redis if connection is lost
         */
        void ensure_connection();
        
        redisContext* _context;
        std::string _host;
        int _port;
        mutable std::mutex _mutex;
    };
}
#endif