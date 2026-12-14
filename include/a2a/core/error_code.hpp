#ifndef __ERROR_HPP__
#define __ERROR_HPP__

/**
 * @file error_code.hpp
 * @brief JSON-RPC 2.0 标准错误码与 A2A 协议专属错误码定义头文件
 *
 * 定义基于 int32_t 的强类型枚举 ErrorCode（包含通用解析/调用错误及任务不存在、
 * 不可取消等 A2A 业务错误区间），并提供零堆内存分配的错误描述转换函数。
 */

#pragma once
// 显式指定 enum class ErrorCode 的底层存储类型为 32 位有符号整数（int32_t）
// 显式锁定 int32_t 保证了在 32 位/64 位及不同编译器平台下内存宽度一致
// 与 JSON-RPC 规范中的整型数值和 nlohmann::json 的序列化类型严格对齐
#include <cstdint>

namespace a2a 
{
    /**
     * @brief A2A error codes following JSON-RPC 2.0 specification
     */
    enum class ErrorCode : int32_t 
    {
        // JSON-RPC standard errors
        ParseError = -32700,        // 非法 JSON 字符串
        InvalidRequest = -32600,    // JSON 语法合法，但不符合 JSON-RPC 2.0 结构要求
        MethodNotFound = -32601,    // 客户端调用的 method 名称在服务端未注册或不支持
        InvalidParams = -32602,     // 方法存在，但传入的 params 缺少必填字段
        InternalError = -32603,     // SDK 或服务端内部发生未预期的运行时故障（如数据库连接断开、空指针异常等）
        
        // A2A specific errors
        // JSON-RPC 2.0 规范专门预留了 -32000 至 -32099 区间供具体应用协议定义自己的服务端错误码
        // A2A 协议正是利用这一区间定义了多智能体协作场景下的 5 种核心业务异常
        TaskNotFound = -32001,                // 查询（tasks/get）或取消（tasks/cancel）任务时，提供的 taskId 在 TaskStore（内存或 Redis）中不存在
        TaskNotCancelable = -32002,           // 尝试取消一个已经处于不可逆终态（如 Completed、Failed、Canceled）的任务
        UnsupportedOperation = -32003,        // 目标 Agent 不支持当前请求的操作（例如该 Agent 只支持同步问答，不支持流式输出或异步状态订阅）
        ContentTypeNotSupported = -32004,     // 消息分片（MessagePart）携带的媒体类型（MIME Type，如特定音频/二进制格式）超出目标 Agent 的处理能力
        PushNotificationNotSupported = -32005 // 客户端配置了任务状态变更的 Webhook 异步推送通知，但目标 Agent 未实现推送能力
    };

    /**
     * @brief Convert error code to string description
     */
    // 零开销错误描述映射函数
    // 返回 const char* 而非 std::string：这是一个 C++ 性能细节
    // 由于所有错误描述都是编译期确定的静态字符串常量（存储在程序的只读数据段 .rodata 中）
    // 直接返回指针 const char* 完全避免了在错误处理路径上触发堆内存分配（new/malloc）和字符串拷贝
    inline const char* error_code_to_string(ErrorCode code) 
    {
        switch (code) 
        {
            case ErrorCode::ParseError:
                return "Parse error";
            case ErrorCode::InvalidRequest:
                return "Invalid request";
            case ErrorCode::MethodNotFound:
                return "Method not found";
            case ErrorCode::InvalidParams:
                return "Invalid params";
            case ErrorCode::InternalError:
                return "Internal error";
            case ErrorCode::TaskNotFound:
                return "Task not found";
            case ErrorCode::TaskNotCancelable:
                return "Task not cancelable";
            case ErrorCode::UnsupportedOperation:
                return "Unsupported operation";
            case ErrorCode::ContentTypeNotSupported:
                return "Content type not supported";
            case ErrorCode::PushNotificationNotSupported:
                return "Push notification not supported";
            default:
                return "Unknown error";
        }
    }
}
#endif