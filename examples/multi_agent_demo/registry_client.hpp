#ifndef __REGISTRY_CLIENT_HPP__
#define __REGISTRY_CLIENT_HPP__
#pragma once

#include "agent_registry.hpp"
#include <curl/curl.h>
#include <json.hpp>
#include <string>
#include <vector>
#include <stdexcept>
#include <thread>
#include <atomic>

/**
 * @file registry_client.hpp
 * @brief 多智能体服务注册中心客户端（RegistryClient）头文件
 *
 * 基于 libcurl 封装对 RegistryServer（默认 8500 端口）的注册、注销、按标签发现与
 * 全量查询接口；注册成功后自动启动后台心跳线程（每 10 秒续约，析构时 join 回收），
 * 并内置基于标签的简单轮询负载均衡（select_agent_by_tag）。
 */

using json = nlohmann::json;

// CURL 回调函数
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* userp) 
{
    userp->append((char*)contents, size * nmemb);
    return size * nmemb;
}

/**
 * @brief 注册中心客户端
 */
class RegistryClient 
{
public:
    explicit RegistryClient(const std::string& registry_url = "http://localhost:8500")
        : _registry_url(registry_url)
        , _heartbeat_running(false) 
    {}
    
    ~RegistryClient() { stop_heartbeat(); }
    
    // 注册 Agent
    bool register_agent(const AgentRegistration& registration) 
    {
        json request = registration.to_json();
        auto response = post("/v1/agent/register", request.dump());
        if (response.contains("success") && response["success"].get<bool>()) 
        {
            // 保存注册信息用于心跳
            _current_registration = registration;
            // 启动心跳线程
            start_heartbeat();
            return true;
        }
        return false;
    }
    
    // 注销 Agent
    bool deregister_agent(const std::string& agent_id) 
    {
        stop_heartbeat();
        json request = {{"id", agent_id}};
        auto response = post("/v1/agent/deregister", request.dump());
        return response.contains("success") && response["success"].get<bool>();
    }
    
    // 根据标签查找 Agent
    std::vector<AgentRegistration> find_agents_by_tag(const std::string& tag) 
    {
        json request = {{"tag", tag}};
        auto response = post("/v1/agent/find", request.dump());
        std::vector<AgentRegistration> result;
        if (response.contains("agents") && response["agents"].is_array()) 
            for (const auto& agent_json : response["agents"]) 
                result.push_back(AgentRegistration::from_json(agent_json));
        return result;
    }
    
    // 获取所有 Agent
    std::vector<AgentRegistration> get_all_agents() 
    {
        auto response = get("/v1/agents");
        std::vector<AgentRegistration> result;
        if (response.contains("agents") && response["agents"].is_array()) 
            for (const auto& agent_json : response["agents"]) 
                result.push_back(AgentRegistration::from_json(agent_json));
        return result;
    }
    
    // 选择一个 Agent（负载均衡：轮询）
    std::string select_agent_by_tag(const std::string& tag) 
    {
        auto agents = find_agents_by_tag(tag);
        if (agents.empty()) 
            throw std::runtime_error("No agent found with tag: " + tag);
        // 简单轮询
        static std::map<std::string, size_t> round_robin_index;
        size_t& index = round_robin_index[tag];
        std::string address = agents[index % agents.size()].address;
        index++;
        return address;
    }

private:
    // 发送 POST 请求
    json post(const std::string& path, const std::string& body) 
    {
        CURL* curl = curl_easy_init();
        if (!curl) 
            throw std::runtime_error("Failed to initialize CURL");
        std::string url = _registry_url + path;
        std::string response_body;
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
        CURLcode res = curl_easy_perform(curl);
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        if (res != CURLE_OK) 
            throw std::runtime_error("CURL error: " + std::string(curl_easy_strerror(res)));
        return json::parse(response_body);
    }
    
    // 发送 GET 请求
    json get(const std::string& path) 
    {
        CURL* curl = curl_easy_init();
        if (!curl) 
            throw std::runtime_error("Failed to initialize CURL");
        std::string url = _registry_url + path;
        std::string response_body;
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
        CURLcode res = curl_easy_perform(curl); // 阻塞发起 HTTP GET 请求，直到收到完整响应或超时/出错才返回状态码 res
        curl_easy_cleanup(curl); // 无论请求成功还是失败，都立刻释放 curl 句柄，防止抛出异常时发生内存泄漏
        if (res != CURLE_OK) 
            throw std::runtime_error("CURL error: " + std::string(curl_easy_strerror(res)));
        return json::parse(response_body);
    }
    
    // 启动心跳线程
    void start_heartbeat() 
    {
        if (_heartbeat_running) 
            return;
        _heartbeat_running = true;
        _heartbeat_thread = std::thread([this]() {
            while (_heartbeat_running) 
            {
                try 
                {
                    json request = {{"id", _current_registration.id}};
                    post("/v1/agent/heartbeat", request.dump());
                } 
                catch (const std::exception& e) { /**忽略心跳错误 */ }
                std::this_thread::sleep_for(std::chrono::seconds(10));
            }
        });
    }
    
    // 停止心跳线程
    void stop_heartbeat() 
    {
        if (!_heartbeat_running) 
            return;
        _heartbeat_running = false;
        if (_heartbeat_thread.joinable()) 
            _heartbeat_thread.join();
    }
    std::string _registry_url;
    AgentRegistration _current_registration;
    std::atomic<bool> _heartbeat_running; // 用来在多线程之间安全地共享“心跳线程是否继续运行”的开关状态
    std::thread _heartbeat_thread;
};
#endif