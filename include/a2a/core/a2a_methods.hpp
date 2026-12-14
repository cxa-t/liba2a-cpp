#ifndef __A2AMETHODS_HPP__
#define __A2AMETHODS_HPP__

/**
 * @file a2a_methods.hpp
 * @brief A2A 协议标准 JSON-RPC 方法名常量及路由校验工具定义头文件
 *
 * 集中声明 A2A 协议规范中的 7 个标准 RPC 方法常量（涵盖消息发送、流式交互、
 * 任务查询/取消/重订阅及推送通知配置），并提供判断方法合法性与流式传输属性的
 * 静态辅助函数，统一客户端请求构造与服务端路由分发契约。
 */

#pragma once

#include <string>

namespace a2a 
{
    /**
     * @brief Constants for A2A JSON-RPC method names
     */
    class A2AMethods 
    {
    public:
        // constexpr 保证所有方法名在编译期确定，直接存放在程序只读数据段（.rodata），无运行期构造开销

        // Message methods
        // 消息交互类（发起任务/对话）
        // 同步发送单条消息并等待任务返回（或返回初始异步任务对象）
        static constexpr const char* MESSAGE_SEND = "message/send";
        // 流式发送消息，服务端通过 SSE 持续推送状态增量与分片输出
        static constexpr const char* MESSAGE_STREAM = "message/stream";
        
        // Task methods
        // 任务生命周期管理类
        // 根据 taskId 轮询获取异步任务的最新状态（TaskState）、历史消息及产出物（Artifact）
        static constexpr const char* TASK_GET = "tasks/get";
        // 主动请求取消正在排队或执行中的异步任务
        static constexpr const char* TASK_CANCEL = "tasks/cancel";
        // 断线重连后，重新订阅某个正在执行中任务的流式状态推送
        static constexpr const char* TASK_SUBSCRIBE = "tasks/resubscribe";
        
        // Push notification methods
        // 异步 Webhook 推送配置类
        // 为指定任务注册回调 URL（Webhook），任务状态变更时由服务端主动推送通知
        static constexpr const char* TASK_PUSH_NOTIFICATION_CONFIG_SET = "tasks/pushNotificationConfig/set";
        // 查询当前任务已配置的推送通知参数
        static constexpr const char* TASK_PUSH_NOTIFICATION_CONFIG_GET = "tasks/pushNotificationConfig/get";
        
        // 静态路由辅助方法
        /**
         * @brief Check if a method requires streaming response
         */
        // 判断当前调用是否属于长连接流式接口
        // 网络层（HTTP Client/Server）会依据此结果决定走普通 application/json 一次性请求-响应，还是切换到 text/event-stream（SSE）流式通道
        static bool is_streaming_method(const std::string& method) 
        {
            return method == MESSAGE_STREAM || method == TASK_SUBSCRIBE;
        }
        
        /**
         * @brief Check if a method name is valid
         */
        // 服务端收到请求时的前置白名单校验
        // 如果返回 false，服务端直接抛出 A2AException(..., ErrorCode::MethodNotFound)（即 JSON-RPC -32601 错误），无需进入后续业务分发
        static bool is_valid_method(const std::string& method) 
        {
            return method == MESSAGE_SEND ||
                method == MESSAGE_STREAM ||
                method == TASK_GET ||
                method == TASK_CANCEL ||
                method == TASK_SUBSCRIBE ||
                method == TASK_PUSH_NOTIFICATION_CONFIG_SET ||
                method == TASK_PUSH_NOTIFICATION_CONFIG_GET;
        }
    };
}
#endif