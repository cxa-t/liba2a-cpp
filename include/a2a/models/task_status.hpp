#ifndef __TASK_STATUS_HPP__
#define __TASK_STATUS_HPP__

/**
 * @file task_status.hpp
 * @brief A2A 协议任务瞬时状态快照类（AgentTaskStatus）定义头文件
 *
 * 封装任务当前的生命周期状态枚举（TaskState）、状态变更时间戳（Timestamp）及
 * 可选的状态说明消息，提供终态判定辅助函数（is_terminal）及 JSON 双向序列化接口。
 */

#pragma once

#include "../core/types.hpp"
#include <string>
#include <chrono>

namespace a2a 
{
    /**
     * @brief Agent Task Status
     */
    class AgentTaskStatus 
    {
    public:
        // 1. 默认构造：新创建任务时默认处于“已提交”状态，并自动打上当前系统时间戳
        AgentTaskStatus() 
            : _state(TaskState::Submitted)
            , _timestamp(std::chrono::system_clock::now()) {}
        // 2. 指定状态构造（explicit 防止枚举隐式转为状态对象）：自动补全当前时间
        explicit AgentTaskStatus(TaskState state)
            : _state(state)
            , _timestamp(std::chrono::system_clock::now()) {}
        // 3. 完整构造：主要用于反序列化（from_json）时还原历史时间戳
        AgentTaskStatus(TaskState state, const Timestamp& timestamp)
            : _state(state)
            , _timestamp(timestamp) {}
        
        // Getters
        TaskState state() const { return _state; }
        const Timestamp& timestamp() const { return _timestamp; }
        const std::string& message() const { return _message; }
        
        // Setters
        void set_state(TaskState state) { _state = state; }
        void set_timestamp(const Timestamp& ts) { _timestamp = ts; }
        void set_message(const std::string& msg) { _message = msg; }
        
        /**
         * @brief Check if task is in terminal state
         */
        bool is_terminal() const 
        {
            return _state == TaskState::Completed ||
                _state == TaskState::Failed ||
                _state == TaskState::Canceled ||
                _state == TaskState::Rejected;
        }
        
        /**
         * @brief Serialize to JSON
         */
        std::string to_json() const;
        
        /**
         * @brief Deserialize from JSON
         */
        static AgentTaskStatus from_json(const std::string& json);

    private:
        TaskState _state;      // 任务的当前生命周期状态
        Timestamp _timestamp;  // 记录该状态发生的时间点 通常会转换为 ISO-8601 标准时间字符串（如 "2026-12-15T11:45:00Z"）供跨语言解析
        std::string _message;  // Optional status message 可选的附加状态描述
    };
}
#endif