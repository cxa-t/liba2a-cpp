#ifndef ___jsonrpcREQUEST_HPP__
#define ___jsonrpcREQUEST_HPP__

/**
 * @file jsonrpc_request.hpp
 * @brief JSON-RPC 2.0 请求对象封装类（JsonRpcRequest）定义头文件
 *
 * 封装 JSON-RPC 2.0 标准请求报文的核心字段（jsonrpc、id、method、params），
 * 采用原始 JSON 字符串解耦业务参数负载，并提供与 JSON 文本之间的序列化及
 * 反序列化接口（底层基于 nlohmann::json 实现）。
 */

#pragma once

#include <string>
#include <optional>
#include <memory>

namespace a2a 
{
    /**
     * @brief JSON-RPC 2.0 Request
     */
    class JsonRpcRequest 
    {
    public:
        // 保留编译器生成的默认无参构造函数，方便在反序列化（from_json 内部先声明空对象再填充字段）
        // 或者放入 STL 容器（如 std::vector<JsonRpcRequest>）时直接构造
        JsonRpcRequest() = default;
        // params_json 默认值为 "{}"，支持调用方在不传参的情况下快速构造无参 RPC 请求
        JsonRpcRequest(const std::string& id, 
                    const std::string& method,
                    const std::string& params_json = "{}")
            : _jsonrpc("2.0")
            , _id(id)
            , _method(method)
            , _params_json(params_json) 
        {}
        
        // Getters
        const std::string& jsonrpc() const { return _jsonrpc; }
        const std::string& id() const { return _id; }
        const std::string& method() const { return _method; }
        const std::string& params_json() const { return _params_json; }
        
        // Setters
        void set_id(const std::string& id) { _id = id; }
        void set_method(const std::string& method) { _method = method; }
        void set_params_json(const std::string& params) { _params_json = params; }
        

        // 为什么这里只有声明，具体实现放在了 src/core/jsonrpc_request.cpp 中？
        // 因为序列化和反序列化需要引入重量级的第三方库 third_party/json.hpp（约 920 KB 的单头文件库 nlohmann::json）
        // 把 to_json() 和 from_json() 的实现隔离进 .cpp 文件，可以防止所有包含 jsonrpc_request.hpp 的业务文件都被迫编译庞大的 nlohmann::json 头文件
        // 这是大型 C++ 工程中控制编译时间（Compilation Firewall）的典型做法。
        /**
         * @brief Serialize to JSON string
         */
        std::string to_json() const;
        /**
         * @brief Deserialize from JSON string
         */
        static JsonRpcRequest from_json(const std::string& json);

    private:
        std::string _jsonrpc = "2.0";
        std::string _id;              //用于匹配异步响应
        std::string _method;
        // 解耦设计 它没有在请求信封层直接强绑定具体业务结构（如 MessageSendParams）
        // 而是把 params 存储为原始的 JSON 序列化字符串（默认为空对象 "{}"）
        // 这样请求头解析与具体业务参数反序列化彻底分离，上层路由根据 _method 分发到对应的 Handler 后，再由 Handler 自己把 _params_json 解析成对应的业务对象
        std::string _params_json = "{}";
    };
}
#endif