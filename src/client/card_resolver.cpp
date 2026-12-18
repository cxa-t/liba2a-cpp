#include <a2a/client/card_resolver.hpp>
#include <a2a/core/exception.hpp>

/**
 * @file card_resolver.cpp
 * @brief A2A 协议智能体名片解析器（A2ACardResolver）实现文件
 *
 * 实现 A2ACardResolver::Impl 私有结构及名片端点 URL 规范化拼接逻辑，通过 HttpClient
 * 发起 GET 请求获取并反序列化 AgentCard，同时将底层标准异常统一归一化为 A2AException 抛出。
 */

namespace a2a 
{
    // PIMPL implementation
    class A2ACardResolver::Impl 
    {
    public:
        Impl(const std::string& base_url, const std::string& agent_card_path)
            : _base_url(base_url)
            , _agent_card_path(agent_card_path)
            , _http_client() 
        {
            // Construct full URL
            if (_base_url.back() == '/')
                _base_url.pop_back();
            if (_agent_card_path.front() != '/') 
                _agent_card_url = _base_url + "/" + _agent_card_path;
            else 
                _agent_card_url = _base_url + _agent_card_path;
        }
        std::string _base_url;
        std::string _agent_card_path;
        std::string _agent_card_url;
        HttpClient _http_client;
    };

    A2ACardResolver::A2ACardResolver(const std::string& base_url, const std::string& agent_card_path)
        : _impl(std::make_unique<Impl>(base_url, agent_card_path)) 
    {}
    A2ACardResolver::~A2ACardResolver() = default;
    A2ACardResolver::A2ACardResolver(A2ACardResolver&&) noexcept = default;
    A2ACardResolver& A2ACardResolver::operator=(A2ACardResolver&&) noexcept = default;

    AgentCard A2ACardResolver::get_agent_card() 
    {
        // 保留原始协议错误：如果内部 http_client_.get(...) 或 HTTP 状态码校验已经抛出了 A2AException，第一个 catch 会原样重新抛出（throw;），避免错误码被覆盖或丢失调用上下文。
        // 兜底转换标准异常：如果 AgentCard::from_json(...) 解析非法 JSON 时抛出了 nlohmann::json::exception（它继承自 std::exception）或其他标准库异常
        //  第二个 catch 会统一把它包装成 A2AException(..., ErrorCode::InternalError)，保证上层调用方永远只需捕获 A2AException 一种异常类型。
        try {
            // Perform GET request
            auto response = _impl->_http_client.get(_impl->_agent_card_url);
            // Check response status
            if (!response.is_success())
                throw A2AException("Failed to fetch agent card: HTTP " + std::to_string(response.status_code),ErrorCode::InternalError);
            // Parse JSON response
            AgentCard card = AgentCard::from_json(response.body);
            return card;
        } 
        catch (const A2AException&) 
        {
            throw;
        } 
        catch (const std::exception& e) 
        {
            throw A2AException(std::string("Failed to get agent card: ") + e.what(),ErrorCode::InternalError);
        }
    }
    std::string A2ACardResolver::get_agent_card_url() const 
    {
        return _impl->_agent_card_url;
    }
}