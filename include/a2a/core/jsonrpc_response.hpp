#ifndef __JSONRPC_RESPONSE_HPP__
#define __JSONRPC_RESPONSE_HPP__

/**
 * @file jsonrpc_response.hpp
 * @brief JSON-RPC 2.0 响应对象（JsonRpcResponse）及错误结构体（JsonRpcError）定义头文件
 *
 * 封装 JSON-RPC 2.0 标准响应报文结构，利用 C++17 std::optional 精确建模
 * result 与 error 互斥的协议契约，提供成功/错误响应的静态工厂构造方法及
 * JSON 双向序列化接口。
 */

#pragma once

#include "error_code.hpp"
#include <string>
#include <optional>

namespace a2a 
{
    /**
     * @brief JSON-RPC 2.0 Error object
     */
    struct JsonRpcError 
    {
        // 字段与协议映射：对应 JSON-RPC 2.0 规范中 error 对象的三个标准字段
        int32_t code;        // 整型错误码
        std::string message; // 简短错误描述
        std::string data;    // Optional additional data 可选的附加调试信息
        
        JsonRpcError() : code(0) {}
        JsonRpcError(int32_t c, const std::string& msg) 
            : code(c), message(msg) {}
        JsonRpcError(ErrorCode ec, const std::string& msg)
            : code(static_cast<int32_t>(ec)), message(msg) {}
    };

    /**
     * @brief JSON-RPC 2.0 Response
     */
    class JsonRpcResponse 
    {
    public:
        JsonRpcResponse() = default;
        
        // Success response
        JsonRpcResponse(const std::string& id, const std::string& result_json)
            : _jsonrpc("2.0")
            , _id(id)
            , _result_json(result_json)
            , _error() {}
        
        // Error response
        JsonRpcResponse(const std::string& id, const JsonRpcError& error)
            : _jsonrpc("2.0")
            , _id(id)
            , _result_json()
            , _error(error) {}
        
        // Getters
        const std::string& jsonrpc() const { return _jsonrpc; }
        const std::string& id() const { return _id; }
        const std::optional<std::string>& result_json() const { return _result_json; }
        const std::optional<JsonRpcError>& error() const { return _error; }
        
        bool is_error() const { return _error.has_value(); }
        bool is_success() const { return _result_json.has_value(); }
        
        /**
         * @brief Serialize to JSON string
         */
        std::string to_json() const;
        
        /**
         * @brief Deserialize from JSON string
         */
        static JsonRpcResponse from_json(const std::string& json);
        
        /**
         * @brief Create error response
         */
        static JsonRpcResponse create_error(const std::string& id, ErrorCode code, const std::string& message);
        
        /**
         * @brief Create success response
         */
        static JsonRpcResponse create_success(const std::string& id, const std::string& result_json);

    private:
        std::string _jsonrpc = "2.0";
        std::string _id;
        std::optional<std::string> _result_json;
        std::optional<JsonRpcError> _error;
    };
}
#endif