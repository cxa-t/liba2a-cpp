#include "a2a/client/a2a_client.hpp"
#include "a2a/core/jsonrpc_request.hpp"
#include "a2a/core/jsonrpc_response.hpp"
#include "a2a/core/a2a_methods.hpp"
#include "a2a/core/exception.hpp"
#include <sstream>

/**
 * @file a2a_client.cpp
 * @brief A2A 协议核心客户端门面类（A2AClient）实现文件
 *
 * 实现 A2AClient::Impl 私有结构及同步 RPC 请求封装管道（send_rpc_request），
 * 完成同步/流式消息发送、任务查询、任务取消及重订阅等接口的参数序列化、
 * 响应反序列化与 JSON-RPC 错误到 A2AException 的自动转换。
 */

namespace a2a 
{

    // Helper to generate UUID (simplified)
    static std::string generate_uuid() 
    {
        static int counter = 0;
        std::ostringstream oss;
        oss << "req-" << ++counter << "-" << std::time(nullptr);
        return oss.str();
    }

    // PIMPL implementation
    class A2AClient::Impl 
    {
    public:
        explicit Impl(const std::string& base_url)
            : _base_url(base_url)
            , _http_client() 
        {
            // 为了规范化 URL，防止后面拼接接口路径时出现双斜杠
            if (_base_url.back() == '/') 
                _base_url.pop_back();
        }
        
        std::string _base_url;
        HttpClient _http_client;
        
        // Helper to send JSON-RPC request
        JsonRpcResponse send_rpc_request(const std::string& method, const std::string& params_json) 
        {
            // Create JSON-RPC request
            JsonRpcRequest request(generate_uuid(), method, params_json);
            std::string request_json = request.to_json();

            // Send HTTP POST
            auto http_response = _http_client.post(_base_url, request_json, "application/json");

            // Check HTTP status
            if (!http_response.is_success())
                throw A2AException("HTTP request failed: " + std::to_string(http_response.status_code), ErrorCode::InternalError);
            
            // Parse JSON-RPC response
            JsonRpcResponse rpc_response = JsonRpcResponse::from_json(http_response.body);
            
            // Check for JSON-RPC error
            if (rpc_response.is_error()) 
            {
                const auto& error = *rpc_response.error();
                throw A2AException(error.message, static_cast<ErrorCode>(error.code));
            }
            return rpc_response;
        }
    };

    A2AClient::A2AClient(const std::string& base_url)
        : _impl(std::make_unique<Impl>(base_url))
    {}
    A2AClient::~A2AClient() = default;
    A2AClient::A2AClient(A2AClient&&) noexcept = default;
    A2AClient& A2AClient::operator=(A2AClient&&) noexcept = default;

    A2AResponse A2AClient::send_message(const MessageSendParams& params) 
    {
        // Serialize params to JSON
        std::string params_json = params.to_json();
        // Send JSON-RPC request
        auto response = _impl->send_rpc_request(A2AMethods::MESSAGE_SEND, params_json);
        // Parse result
        if (!response.result_json().has_value()) 
            throw A2AException("No result in response", ErrorCode::InternalError);
        const std::string& result_json = *response.result_json();
        
        // Determine if result is Task or Message
        // Check for "kind" field or "status" field to distinguish
        if (result_json.find("\"status\":") != std::string::npos) 
        {
            // It's a Task
            AgentTask task = AgentTask::from_json(result_json);
            return A2AResponse(task);
        } 
        else 
        {
            // It's a Message
            AgentMessage message = AgentMessage::from_json(result_json);
            return A2AResponse(message);
        }
    }

    void A2AClient::send_message_streaming(const MessageSendParams& params, std::function<void(const std::string&)> callback) 
    {
        // Serialize params to JSON
        std::string params_json = params.to_json();
        // Create JSON-RPC request
        JsonRpcRequest request(generate_uuid(), A2AMethods::MESSAGE_STREAM, params_json);
        std::string request_json = request.to_json();
        // Send streaming POST request
        _impl->_http_client.post_stream(_impl->_base_url, request_json, "application/json", callback);
    }

    AgentTask A2AClient::get_task(const std::string& task_id) 
    {
        // 构造并序列化请求参数
        // Create params
        TaskIdParams params;
        params.id = task_id;
        std::string params_json = params.to_json();
        // Send JSON-RPC request
        auto response = _impl->send_rpc_request(A2AMethods::TASK_GET, params_json);   
        // Parse result
        if (!response.result_json().has_value())
            throw A2AException("No result in response", ErrorCode::InternalError);
        return AgentTask::from_json(*response.result_json());
    }

    AgentTask A2AClient::cancel_task(const std::string& task_id) 
    {
        // Create params
        TaskIdParams params;
        params.id = task_id;
        std::string params_json = params.to_json();
        // Send JSON-RPC request
        auto response = _impl->send_rpc_request(A2AMethods::TASK_CANCEL, params_json);
        // Parse result
        if (!response.result_json().has_value())
            throw A2AException("No result in response", ErrorCode::InternalError);
        return AgentTask::from_json(*response.result_json());
    }

    // 订阅（监听）一个已有任务的后续状态变化和产出物推送
    void A2AClient::subscribe_to_task(const std::string& task_id, std::function<void(const std::string&)> callback) 
    {
        // Create params
        TaskIdParams params;
        params.id = task_id;
        std::string params_json = params.to_json();
        // Create JSON-RPC request
        JsonRpcRequest request(generate_uuid(), A2AMethods::TASK_SUBSCRIBE, params_json);
        std::string request_json = request.to_json();
        // Send streaming POST request
        _impl->_http_client.post_stream(_impl->_base_url, request_json, "application/json", callback);
    }
    void A2AClient::set_timeout(long seconds) { _impl->_http_client.set_timeout(seconds); }
}