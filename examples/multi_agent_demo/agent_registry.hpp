#ifndef __AGENT_REGISTRY_HPP__
#define __AGENT_REGISTRY_HPP__
#pragma once

#include <string>
#include <vector>
#include <map>
#include <set>
#include <mutex>
#include <chrono>
#include <json.hpp>

/**
 * @file agent_registry.hpp
 * @brief 多智能体服务注册中心（AgentRegistry）与注册信息模型头文件
 *
 * 定义 AgentRegistration 数据结构（含 JSON 双向转换及 A2A AgentCard 存储），
 * 实现基于 std::mutex 的线程安全内存注册中心，维护 agent_id 主表与 tag 倒排索引，
 * 支持智能体注册、注销、心跳续约、按标签发现及超时健康检查清理。
 */

using json = nlohmann::json;

/**
 * @brief Agent 注册信息
 */
struct AgentRegistration 
{
    std::string id;              // Agent 唯一 ID
    std::string name;            // Agent 名称
    std::string address;         // Agent 地址 (http://host:port)
    std::vector<std::string> tags;  // Agent 标签 (如 "math", "translation")
    std::chrono::system_clock::time_point last_heartbeat;  // 最后心跳时间
    json agent_card;             // Agent Card (A2A 协议标准)
    // 序列化
    json to_json() const 
    {
        json j = 
        {
            {"id", id},
            {"name", name},
            {"address", address},
            {"tags", tags},
            {"last_heartbeat", std::chrono::system_clock::to_time_t(last_heartbeat)}
        };
        if (!agent_card.empty()) 
        {
            j["agent_card"] = agent_card;
        }
        return j;
    }
    
    // 反序列化
    static AgentRegistration from_json(const json& j) 
    {
        AgentRegistration reg;
        reg.id = j.at("id").get<std::string>();
        reg.name = j.at("name").get<std::string>();
        reg.address = j.at("address").get<std::string>();
        reg.tags = j.at("tags").get<std::vector<std::string>>();
        reg.last_heartbeat = std::chrono::system_clock::now();
        if (j.contains("agent_card")) {
            reg.agent_card = j["agent_card"];
        }
        return reg;
    }
};

/**
 * @brief Agent 注册中心
 */
class AgentRegistry 
{
public:
    explicit AgentRegistry(int heartbeat_timeout_sec = 30, int cleanup_interval_sec = 60)
        : _heartbeat_timeout(heartbeat_timeout_sec)
        , _cleanup_interval(cleanup_interval_sec) 
    {}
    
    // 注册 Agent
    bool register_agent(const AgentRegistration& registration) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto& reg = _agents[registration.id];
        reg = registration;
        reg.last_heartbeat = std::chrono::system_clock::now();
        // 按标签索引
        for (const auto& tag : registration.tags) 
            _tags_index[tag].insert(registration.id);
        return true;
    }
    
    // 注销 Agent
    bool deregister_agent(const std::string& agent_id) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto it = _agents.find(agent_id);
        if (it == _agents.end()) 
            return false;        
        // 从标签索引中移除
        for (const auto& tag : it->second.tags)
            _tags_index[tag].erase(agent_id);
        _agents.erase(it);
        return true;
    }
    
    // 心跳
    bool heartbeat(const std::string& agent_id) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto it = _agents.find(agent_id);
        if (it == _agents.end()) 
            return false;
        it->second.last_heartbeat = std::chrono::system_clock::now();
        return true;
    }
    
    // 根据标签查找 Agent
    std::vector<AgentRegistration> find_agents_by_tag(const std::string& tag) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::vector<AgentRegistration> result;
        auto tag_it = _tags_index.find(tag);
        if (tag_it == _tags_index.end())
            return result;
        for (const auto& agent_id : tag_it->second) 
        {
            auto agent_it = _agents.find(agent_id);
            if (agent_it != _agents.end()) 
                result.push_back(agent_it->second);
        }
        return result;
    }
    
    // 获取所有 Agent
    std::vector<AgentRegistration> get_all_agents() 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::vector<AgentRegistration> result;
        for (const auto& pair : _agents) 
            result.push_back(pair.second);
        return result;
    }
    
    // 健康检查，移除超时的 Agent
    void check_health() 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto now = std::chrono::system_clock::now();
        std::vector<std::string> to_remove;
    
        for (const auto& pair : _agents) 
        {
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - pair.second.last_heartbeat).count();
            if (elapsed > _heartbeat_timeout) 
                to_remove.push_back(pair.first);
        }
        
        // 移除超时的 Agent
        for (const auto& agent_id : to_remove) 
        {
            auto it = _agents.find(agent_id);
            if (it != _agents.end()) 
            {
                // 从标签索引中移除
                for (const auto& tag : it->second.tags) 
                {
                    auto tag_it = _tags_index.find(tag);
                    if (tag_it != _tags_index.end()) 
                    {
                        tag_it->second.erase(agent_id);
                        // 如果这个标签下已经没有 Agent 了，顺手删掉空键释放内存
                        if (tag_it->second.empty()) 
                            _tags_index.erase(tag_it);
                    }
                }
                _agents.erase(it);
            }
        }
    }
private:
    std::mutex _mutex;
    std::map<std::string, AgentRegistration> _agents;  // agent_id -> registration
    std::map<std::string, std::set<std::string>> _tags_index;  // tag -> agent_ids
    int _heartbeat_timeout;  // 心跳超时时间（秒）超过这个时间没发心跳，健康检查时会认为该 Agent 已下线
    int _cleanup_interval;   // 清理间隔（秒）
};
#endif