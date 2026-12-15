#ifndef __HTTP_CLIENT_HPP__
#define __HTTP_CLIENT_HPP__

/**
 * @file http_client.hpp
 * @brief 基于 libcurl 与 Pimpl 模式的 HTTP/HTTPS 客户端封装头文件
 *
 * 提供支持同步 GET/POST 请求、SSE 流式响应回调（post_stream）、超时控制及自定义
 * 请求头管理的 HttpClient 类，采用 Pimpl 模式彻底隔离底层 libcurl 头文件依赖，
 * 并通过禁止拷贝、启用移动语义确保底层连接句柄的独占资源安全。
 */

#pragma once

#include <string>
#include <map>
#include <memory>
#include <functional>

namespace a2a 
{
    /**
     * @brief HTTP Response
     */
    struct HttpResponse 
    {
        int status_code;
        std::string body;
        std::map<std::string, std::string> headers;
        bool is_success() const { return status_code >= 200 && status_code < 300; }
    };

    /**
     * @brief HTTP Client wrapper (uses libcurl internally)
     */
    class HttpClient 
    {
    public:
        HttpClient();
        ~HttpClient();
        
        // Disable copy, enable move
        // 为什么禁止拷贝？：每个 HttpClient 实例内部独占一个底层的 CURL* 连接句柄（以及自定义请求头链表 curl_slist*）
        // 如果允许拷贝，两个对象共享同一个底层连接句柄会导致多线程冲突或析构时双重释放（Double Free）
        // 因此显式 = delete 拷贝构造和拷贝赋值，防止误用
        // 为什么支持移动（noexcept）？：允许把 HttpClient 对象通过 std::move 高效转移所有权（例如作为函数返回值返回，或存进 std::vector）
        // 且移动操作仅仅是交换内部的 std::unique_ptr<Impl> 指针，零内存开销且绝不抛出异常（noexcept）。
        // (由于 Impl 在头文件中是不完整类型，析构函数 ~HttpClient() 和移动构造/赋值不能在头文件中直接写 = default，必须放在已经看到 Impl 完整定义的 .cpp 文件中实现)
        HttpClient(const HttpClient&) = delete;
        HttpClient& operator=(const HttpClient&) = delete;
        HttpClient(HttpClient&&) noexcept;
        HttpClient& operator=(HttpClient&&) noexcept;
        
        /**
         * @brief Perform GET request
         */
        HttpResponse get(const std::string& url);
        
        /**
         * @brief Perform POST request
         */
        HttpResponse post(const std::string& url, const std::string& body, const std::string& content_type = "application/json");
        
        /**
         * @brief Perform POST request with streaming response
         * @param callback Called for each chunk of data received
         */
        void post_stream(const std::string& url, const std::string& body, const std::string& content_type, std::function<void(const std::string&)> callback);
        
        /**
         * @brief Set request timeout in seconds
         */
        void set_timeout(long seconds);
        
        /**
         * @brief Add custom header
         */
        void add_header(const std::string& key, const std::string& value);
        
        /**
         * @brief Clear all custom headers
         */
        void clear_headers();

    private:
        // 把所有的私有成员和实现细节全部“打包”放进一个前置声明的结构体 Impl 中，而在对外暴露的头文件 .h 里
        // 只保留一个指向 Impl 的智能指针（通常是 std::unique_ptr<Impl>）
        // 彻底隔离第三方 C 库依赖：libcurl 需要引入 <curl/curl.h> 以及一堆宏和全局函数指针（如 CURL*、curl_slist*）
        // 通过把所有 libcurl 句柄和状态隐藏在 Impl 前向声明中（具体定义写在 src/core/http_client.cpp 里）
        // 外部业务代码只需包含 http_client.hpp，完全不需要安装或感知 <curl/curl.h> 的存在，大幅降低头文件污染和编译耗时。   
        // 二进制兼容性（ABI 稳定）：未来即使把底层 HTTP 引擎从 libcurl 替换成 cpp-httplib 或 Boost.Beast，只要 http_client.hpp 不变，依赖该 SDK 的所有上层代码甚至无需重新编译头文件。
        class Impl;
        std::unique_ptr<Impl> _impl;
    };
}
#endif