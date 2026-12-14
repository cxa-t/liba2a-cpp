#ifndef __TYPES_HPP__
#define __TYPES_HPP__

#pragma once

#include <map>
#include <string>
#include <vector>
#include <memory>
#include <optional>    // C++17 特性，用于表示协议中“可选字段”
#include <functional>
#include <chrono>      // 处理任务时间戳

namespace a2a 
{

    // Forward declarations
    // 提前声明这 5 个核心数据模型类
    // 在只需要用到这些类的指针或引用时，无需包含它们对应的头文件，从而降低头文件之间的循环依赖并加快编译速度
    class AgentTask;
    class AgentMessage;
    class AgentCard;
    class MessageSendParams;
    class A2AResponse;

    // Type aliases
    // 统一使用标准库系统时钟的时间点类型，用于记录任务创建、状态变更的时间
    using Timestamp = std::chrono::system_clock::time_point;
    // Simplified, use nlohmann::json in practice
    using Json = std::map<std::string, std::string>; 
    // 用于异步事件或任务完成后的回调通知
    using Callback = std::function<void()>;

    // 强类型枚举 enum class
    // 消息发送者角色
    enum class MessageRole 
    {
        User,  //发起请求的用户或上游调度器（Orchestrator）
        Agent, //执行任务并返回结果的智能体
        System //系统级提示或控制指令
    };
    // 任务状态机
    enum class TaskState 
    {
        Submitted, //已提交
        Running,   //运行中
        Completed, //已完成
        Failed,    //处理失败
        Canceled,  //取消
        Rejected   //拒绝执行
    };
    // 消息负载分片类型
    enum class PartKind 
    {
        Text, // 纯文本内容
        File, // 文件附件（如 URI 引用或 Base64 编码数据）
        Data  // 结构化数据（如 JSON 表单/参数）
    };
    // 底层传输协议
    enum class AgentTransport 
    {
        JsonRpc,   //JSON-RPC 2.0
        Http       //普通 Http 端点
    };

    // 枚举与字符串的双向序列化工具函数由于底层网络传输使用 JSON（文本格式），C++ 内存中的枚举值与网络报文中的字符串需要频繁互相转换：
    //构造 JSON-RPC 请求或响应报文时，将 C++ 枚举序列化为协议规定的小写字符串
    inline std::string to_string(MessageRole role) 
    {
        switch (role) 
        {
            case MessageRole::User: return "user";
            case MessageRole::Agent: return "agent";
            case MessageRole::System: return "system";
            default: return "unknown";
        }
    }
    //构造 JSON-RPC 请求或响应报文时，将 C++ 枚举序列化为协议规定的小写字符串
    inline std::string to_string(TaskState state) 
    {
        switch (state) 
        {
            case TaskState::Submitted: return "submitted";
            case TaskState::Running: return "running";
            case TaskState::Completed: return "completed";
            case TaskState::Failed: return "failed";
            case TaskState::Canceled: return "canceled";
            case TaskState::Rejected: return "rejected";
            default: return "unknown";
        }
    }
    // 反序列化解析对方发来的 JSON 报文时，把字符串还原为强类型枚举
    // 如果遇到未知字符串，提供了默认回退值（MessageRole::User）以保证解析不会崩溃
    inline MessageRole message_role_from_string(const std::string& str)
    {
        if (str == "user") return MessageRole::User;
        if (str == "agent") return MessageRole::Agent;
        if (str == "system") return MessageRole::System;
        return MessageRole::User;
    }
    // 反序列化解析对方发来的 JSON 报文时，把字符串还原为强类型枚举
    // 如果遇到未知字符串，提供了默认回退值（TaskState::Submitted）以保证解析不会崩溃
    inline TaskState task_state_from_string(const std::string& str) 
    {
        if (str == "submitted") return TaskState::Submitted;
        if (str == "running") return TaskState::Running;
        if (str == "completed") return TaskState::Completed;
        if (str == "failed") return TaskState::Failed;
        if (str == "canceled") return TaskState::Canceled;
        if (str == "rejected") return TaskState::Rejected;
        return TaskState::Submitted;
    }
}
#endif
