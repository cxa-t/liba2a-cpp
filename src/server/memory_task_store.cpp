#include <a2a/server/memory_task_store.hpp>
#include <algorithm>

/**
 * @file memory_task_store.cpp
 * @brief 基于内存字典与互斥锁的线程安全任务存储（MemoryTaskStore）实现文件
 *
 * 实现 ITaskStore 接口定义的全部任务存取、增量状态更新、产出物追加及会话历史
 * 截断查询操作，所有方法均通过 std::lock_guard<std::mutex> 保证并发安全，并以
 * 值拷贝语义隔离内部存储状态与外部调用线程。
 */

namespace a2a 
{
    std::optional<AgentTask> MemoryTaskStore::get_task(const std::string& task_id) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto it = _tasks.find(task_id);
        if (it != _tasks.end()) 
            return it->second;
        return std::nullopt;
    }

    void MemoryTaskStore::set_task(const AgentTask& task) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _tasks[task.id()] = task;
    }

    void MemoryTaskStore::update_status(const std::string& task_id, TaskState status, const std::string& message) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto it = _tasks.find(task_id);
        if (it != _tasks.end()) 
        {
            AgentTaskStatus new_status(status);
            if (!message.empty()) 
                new_status.set_message(message);
            it->second.set_status(new_status);
        }
    }

    void MemoryTaskStore::add_artifact(const std::string& task_id, const Artifact& artifact) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto it = _tasks.find(task_id);
        if (it != _tasks.end())
            it->second.add_artifact(artifact);
    }

    void MemoryTaskStore::add_history_message(const std::string& task_id, const AgentMessage& message) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto it = _tasks.find(task_id);
        if (it != _tasks.end()) 
            it->second.add_history_message(message);
    }

    std::vector<AgentMessage> MemoryTaskStore::get_history(const std::string& context_id, int max_length) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        // 查找对应的 task
        auto it = _tasks.find(context_id);
        if (it == _tasks.end()) 
            return {};
        
        const auto& history = it->second.history();
        
        // 如果 max_length <= 0 或大于历史长度，返回全部 约定俗成的写法——传 0 或负数表示“不限制条数，全部返回”
        if (max_length <= 0 || static_cast<size_t>(max_length) >= history.size()) 
            return history;
        
        // 返回最近的 max_length 条消息
        return std::vector<AgentMessage>(history.end() - max_length, history.end());
    }

    bool MemoryTaskStore::delete_task(const std::string& task_id) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto it = _tasks.find(task_id);
        if (it != _tasks.end()) 
        {
            _tasks.erase(it);
            return true;
        }
        return false;
    }

    bool MemoryTaskStore::task_exists(const std::string& task_id) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        return _tasks.find(task_id) != _tasks.end();
    }

    size_t MemoryTaskStore::size() const 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        return _tasks.size();
    }

    void MemoryTaskStore::clear()
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _tasks.clear();
    }
}