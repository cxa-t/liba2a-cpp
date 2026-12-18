#include <a2a/core/jsonrpc_response.hpp>
#include <a2a/core/exception.hpp>
#include <json.hpp>

using json = nlohmann::json;

/**
 * @file jsonrpc_response.cpp
 * @brief JSON-RPC 2.0 响应信封类（JsonRpcResponse）序列化与工厂实现文件
 *
 * 基于 nlohmann/json 实现 JsonRpcResponse 的双向 JSON 转换，保证 result 与 error
 * 字段互斥输出，反序列化时兼容 string/number/null 类型的 ID 以及任意形态的 error.data，
 * 并提供 create_success / create_error 静态工厂方法。
 */

namespace a2a 
{
    std::string JsonRpcResponse::to_json() const 
    {
        try {
            json j;
            j["jsonrpc"] = _jsonrpc;
            j["id"] = _id;
            
            if (_result_json.has_value()) 
            {
                // Parse result_json_ as JSON and add it
                j["result"] = json::parse(*_result_json);
            } 
            else if (_error.has_value()) 
            {
                json error_obj;
                error_obj["code"] = _error->code;
                error_obj["message"] = _error->message;
                if (!_error->data.empty())
                    error_obj["data"] = _error->data;
                j["error"] = error_obj;
            }
            return j.dump();
        } 
        catch (const json::exception& e) 
        {
            throw A2AException(std::string("JSON serialization error: ") + e.what(), ErrorCode::InternalError);
        }
    }

    JsonRpcResponse JsonRpcResponse::from_json(const std::string& json_str) 
    {
        try {
            json j = json::parse(json_str);
            JsonRpcResponse response;
            // Extract required fields
            if (j.contains("jsonrpc"))
                response._jsonrpc = j["jsonrpc"].get<std::string>();
            if (j.contains("id")) 
            {
                // Handle both string and numeric IDs
                if (j["id"].is_string()) 
                    response._id = j["id"].get<std::string>();
                else if (j["id"].is_number()) 
                    response._id = std::to_string(j["id"].get<int>());
                else if (j["id"].is_null()) 
                    response._id = "";
            }
            
            // Check for result
            if (j.contains("result"))
                response._result_json = j["result"].dump();
            
            // Check for error
            if (j.contains("error") && j["error"].is_object()) 
            {
                JsonRpcError error;
                if (j["error"].contains("code")) 
                    error.code = j["error"]["code"].get<int>();
                if (j["error"].contains("message")) 
                    error.message = j["error"]["message"].get<std::string>();
                if (j["error"].contains("data")) 
                {
                    if (j["error"]["data"].is_string()) 
                        error.data = j["error"]["data"].get<std::string>();
                    else 
                        error.data = j["error"]["data"].dump();
                }
                response._error = error;
            }
            return response;
        } 
        catch (const json::exception& e) 
        {
            throw A2AException(std::string("JSON parsing error: ") + e.what(), ErrorCode::ParseError);
        }
    }
    JsonRpcResponse JsonRpcResponse::create_error(const std::string& id, ErrorCode code, const std::string& message) 
    {
        return JsonRpcResponse(id, JsonRpcError(code, message));
    }
    JsonRpcResponse JsonRpcResponse::create_success(const std::string& id, const std::string& result_json) 
    {
        return JsonRpcResponse(id, result_json);
    }
}