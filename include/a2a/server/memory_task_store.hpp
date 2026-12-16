#ifndef __MEMORY_TASK_STORE_HPP__
#define __MEMORY_TASK_STORE_HPP__

/**
 * @file memory_task_store.hpp
 * @brief 基于内存字典与互斥锁的线程安全任务存储实现类（MemoryTaskStore）头文件
 *
 * 继承并实现 ITaskStore 抽象接口，使用 std::map 在进程内存中维护任务状态与历史，
 * 结合 mutable std::mutex 保障多线程并发读写及只读查询下的线程安全，适用于单机
 * 部署与轻量级智能体场景。
 */

#pragma once

#include "task_store.hpp"
#include <map>
#include <mutex>

namespace a2a 
{
    /**
     * @brief In-memory implementation of ITaskStore
     * Thread-safe using mutex
     */
    class MemoryTaskStore : public ITaskStore 
    {
    public:
        MemoryTaskStore() = default;
        ~MemoryTaskStore() override = default;
        
        // ITaskStore implementation
        std::optional<AgentTask> get_task(const std::string& task_id) override;
        
        void set_task(const AgentTask& task) override;
        
        void update_status(const std::string& task_id,
                        TaskState status,
                        const std::string& message = "") override;
        
        void add_artifact(const std::string& task_id,
                        const Artifact& artifact) override;
        
        void add_history_message(const std::string& task_id,
                                const AgentMessage& message) override;
        
        std::vector<AgentMessage> get_history(const std::string& context_id,
                                            int max_length = 0) override;
        
        bool delete_task(const std::string& task_id) override;
        
        bool task_exists(const std::string& task_id) override;
        
        /**
         * @brief Get number of tasks in store
         */
        size_t size() const;
        
        /**
         * @brief Clear all tasks
         */
        void clear();

    private:
        // 接口中的方法是常成员函数
        // const 成员函数内部不允许修改任何非 mutable 成员变量，而加锁本身会修改 mutex_ 的内部锁定状态
        // 加上 mutable 关键字后，就能在只读查询方法中合法地获取互斥锁，既保证外部调用的常量正确性，又保证读取期间不会发生并发读写崩溃。
        mutable std::mutex _mutex;
        std::map<std::string, AgentTask> _tasks;
    };

}
#endif