#include <a2a/core/jsonrpc_request.hpp>
#include <a2a/core/exception.hpp>
#include <json.hpp>

/**
 * @file jsonrpc_request.cpp
 * @brief JSON-RPC 2.0 请求信封类（JsonRpcRequest）序列化与反序列化实现文件
 *
 * 基于 nlohmann/json 实现 JsonRpcRequest 的 JSON 双向转换：序列化时将 params_json_
 * 解析为嵌套对象以避免二次转义，反序列化时兼容字符串与数字类型的请求 ID，并将底层
 * json::exception 精确映射为 ErrorCode::InternalError 或 ErrorCode::ParseError。
 */

using json = nlohmann::json;

namespace a2a 
{
    std::string JsonRpcRequest::to_json() const 
    {
        try {
            json j;
            j["jsonrpc"] = _jsonrpc;
            j["id"] = _id;
            j["method"] = _method;
            if (!_params_json.empty() && _params_json != "{}") 
                // Parse params_json_ as JSON object and add it
                j["params"] = json::parse(_params_json);
            return j.dump();
        } 
        catch (const json::exception& e) 
        {
            throw A2AException(std::string("JSON serialization error: ") + e.what(), ErrorCode::InternalError);
        }
    }

    JsonRpcRequest JsonRpcRequest::from_json(const std::string& json_str) 
    {
        try {
            json j = json::parse(json_str);
            JsonRpcRequest request;
            // Extract required fields
            if (j.contains("jsonrpc")) 
                request._jsonrpc = j["jsonrpc"].get<std::string>();
            if (j.contains("id")) 
            {
                // Handle both string and numeric IDs
                if (j["id"].is_string()) 
                    request._id = j["id"].get<std::string>();
                else if (j["id"].is_number()) 
                    request._id = std::to_string(j["id"].get<int>());
            }
            if (j.contains("method"))
                request._method = j["method"].get<std::string>();
            // Extract params as JSON string
            if (j.contains("params"))
                request._params_json = j["params"].dump();
            return request;
        }
        catch (const json::exception& e) 
        {
            throw A2AException(std::string("JSON parsing error: ") + e.what(), ErrorCode::ParseError);
        }
    }
}