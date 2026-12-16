#ifndef __A2A_RESPONSE_HPP__
#define __A2A_RESPONSE_HPP__

/**
 * @file a2a_response.hpp
 * @brief A2A 协议统一响应结果包装类（A2AResponse）定义头文件
 *
 * 采用标签联合（Tagged Union）设计封装 message/send 接口的两种合法返回形态
 * （有状态异步任务 AgentTask 或无状态直接回复 AgentMessage），提供隐式转换构造、
 * 类型判断（is_task / is_message）及强类型访问器接口。
 */

#pragma once

#include "agent_task.hpp"
#include "agent_message.hpp"

namespace a2a 
{

    /**
     * @brief A2A Response - can be either AgentTask or AgentMessage
     */
    class A2AResponse 
    {
    public:
        // 明确标识当前响应对象内部承载的是 AgentTask 还是 AgentMessage
        enum class Type 
        {
            Task,
            Message
        };
        
        A2AResponse(const AgentTask& task)
            : _type(Type::Task)
            , _task(task)
            , _message() 
        {}
        
        A2AResponse(const AgentMessage& message)
            : _type(Type::Message)
            , _task()
            , _message(message) 
        {}
        
        Type type() const { return _type; }
        
        bool is_task() const { return _type == Type::Task; }
        bool is_message() const { return _type == Type::Message; }
        
        const AgentTask& as_task() const { return _task; }
        const AgentMessage& as_message() const { return _message; }

    private:
        Type _type;
        AgentTask _task;
        AgentMessage _message;
    };
}
#endif