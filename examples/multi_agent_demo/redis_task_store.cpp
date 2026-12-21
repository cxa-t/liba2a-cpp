#include "redis_task_store.hpp"
#include <iostream>
#include <cstdarg>
#include <json.hpp>

using json = nlohmann::json;

/**
 * @file redis_task_store.cpp
 * @brief 基于 hiredis 的分布式 Redis 任务存储（RedisTaskStore）实现文件
 *
 * 实现 ITaskStore 全部接口：任务对象以 JSON 字符串形式存储在 Redis String 中，
 * 对话历史以 Redis List 追加存储并自动保留最近 1000 条（LTRIM）；内部通过互斥锁与
 * ensure_connection() 封装线程安全的命令执行与断线重连。
 */

namespace a2a 
{
    RedisTaskStore::RedisTaskStore(const std::string& host, int port)
        : _context(nullptr)
        , _host(host)
        , _port(port) 
    {
        std::cout << "[RedisTaskStore] 连接到 Redis " << host << ":" << port << std::endl;
        // redisConnect 是 hiredis 提供的同步阻塞建连函数
        // 它接收 C 风格字符串 host.c_str() 和整型端口 port，内部会分配一个 redisContext 结构体并尝试完成与 Redis 的 TCP 三次握手
        _context = redisConnect(host.c_str(), port);
        if (_context == nullptr || _context->err) 
        {
            if (_context) 
            {
                std::string error = _context->errstr;
                redisFree(_context);
                throw std::runtime_error("Redis 连接失败: " + error);
            }
            else
                throw std::runtime_error("Redis 连接失败: 无法分配 context");
        }
        std::cout << "[RedisTaskStore] 连接成功" << std::endl;
    }

    RedisTaskStore::~RedisTaskStore() 
    {
        if (_context) 
        {
            // 关闭与 Redis 服务器之间的 TCP Socket 连接（避免连接/文件描述符泄漏）
            // 释放 redisContext 结构体及其内部读写缓冲区占用的堆内存
            redisFree(_context);
            std::cout << "[RedisTaskStore] 断开连接" << std::endl;
        }
    }

    void RedisTaskStore::ensure_connection() 
    {
        if (_context && !_context->err) 
            return;
        std::cout << "[RedisTaskStore] 重新连接..." << std::endl;
        if (_context) 
            redisFree(_context);
        _context = redisConnect(_host.c_str(), _port);
        if (_context == nullptr || _context->err) 
            throw std::runtime_error("Redis 重连失败");
    }

    // 所有上层业务接口（GET、SET、RPUSH、LRANGE 等）最终都通过它向 Redis 发送命令
    redisReply* RedisTaskStore::execute_command(const char* format, ...) 
    {
        std::lock_guard<std::mutex> lock(_mutex);
        ensure_connection();
        va_list args;
        va_start(args, format);//定位 format 后面的第一个可变参数
        // hiredis 专门用来接收 va_list 的执行函数（和 printf 对应的 vprintf 是同一个关系），它会阻塞发送命令并等待 Redis 返回
        redisReply* reply = static_cast<redisReply*>(redisvCommand(_context, format, args));
        va_end(args);// 清理 va_list（每次 va_start 必须成对调用）
        
        // 网络/连接级错误
        if (reply == nullptr) 
            throw std::runtime_error("Redis 命令执行失败");
        // Redis 服务端级错误（reply->type == REDIS_REPLY_ERROR）：
        // 连接是通的，但命令本身被 Redis 拒绝了（比如命令拼错、数据类型不匹配 WRONGTYPE、或者内存满了 OOM
        if (reply->type == REDIS_REPLY_ERROR) 
        {
            std::string error = reply->str;
            freeReplyObject(reply);
            throw std::runtime_error("Redis 错误: " + error);
        }
        return reply;
    }

    std::optional<AgentTask> RedisTaskStore::get_task(const std::string& task_id) 
    {
        try 
        {
            auto reply = execute_command("GET %s", task_key(task_id).c_str());
            
            if (reply->type == REDIS_REPLY_NIL) 
            {
                freeReplyObject(reply);
                return std::nullopt;
            }
            std::string json_str(reply->str, reply->len);
            freeReplyObject(reply);
            // 反序列化 Task
            return AgentTask::from_json(json_str);
        } 
        catch (const std::exception& e) 
        {
            std::cerr << "[RedisTaskStore] get_task 错误: " << e.what() << std::endl;
            return std::nullopt;
        }
    }

    void RedisTaskStore::set_task(const AgentTask& task) 
    {
        try 
        {
            std::string json_str = task.to_json();
            auto reply = execute_command("SET %s %s", task_key(task.id()).c_str(), json_str.c_str());
            freeReplyObject(reply);
            std::cout << "[RedisTaskStore] 保存任务: " << task.id() << std::endl;
        } 
        catch (const std::exception& e) 
        {
            std::cerr << "[RedisTaskStore] set_task 错误: " << e.what() << std::endl;
        }
    }

    bool RedisTaskStore::task_exists(const std::string& task_id) 
    {
        try 
        {
            auto reply = execute_command("EXISTS %s", task_key(task_id).c_str());
            bool exists = (reply->integer == 1);
            freeReplyObject(reply);
            return exists;
        } 
        catch (const std::exception& e) 
        {
            std::cerr << "[RedisTaskStore] task_exists 错误: " << e.what() << std::endl;
            return false;
        }
    }

    bool RedisTaskStore::delete_task(const std::string& task_id) 
    {
        try 
        {
            auto reply = execute_command("DEL %s", task_key(task_id).c_str());
            bool deleted = (reply->integer > 0);
            freeReplyObject(reply);
            return deleted;
        } 
        catch (const std::exception& e) 
        {
            std::cerr << "[RedisTaskStore] delete_task 错误: " << e.what() << std::endl;
            return false;
        }
    }

    void RedisTaskStore::update_status(const std::string& task_id, TaskState status, const std::string& message) 
    {
        try 
        {
            auto task = get_task(task_id);
            if (task.has_value()) 
            {
                AgentTaskStatus new_status(status);
                if (!message.empty()) 
                    new_status.set_message(message);
                task->set_status(new_status);
                set_task(*task);
            }
        } 
        catch (const std::exception& e) 
        {
            std::cerr << "[RedisTaskStore] update_status 错误: " << e.what() << std::endl;
        }
    }

    void RedisTaskStore::add_artifact(const std::string& task_id, const Artifact& artifact) 
    {
        try 
        {
            auto task = get_task(task_id);
            if (task.has_value()) 
            {
                task->add_artifact(artifact);
                set_task(*task);
            }
        }
        catch (const std::exception& e) 
        {
            std::cerr << "[RedisTaskStore] add_artifact 错误: " << e.what() << std::endl;
        }
    }

    void RedisTaskStore::add_history_message(const std::string& task_id, const AgentMessage& message) 
    {
        try 
        {
            std::string json_str = message.to_json();
            // 使用 Redis List 存储历史消息
            auto reply = execute_command("RPUSH %s %s", history_key(task_id).c_str(), json_str.c_str());
            freeReplyObject(reply);
            std::cout << "[RedisTaskStore] 添加历史消息到: " << task_id 
                    << " (角色: " << (message.role() == MessageRole::User ? "User" : "Agent") << ")"
                    << std::endl;
            // 可选：限制历史长度（保留最近 1000 条）
            reply = execute_command("LTRIM %s -1000 -1", history_key(task_id).c_str());
            freeReplyObject(reply);
        } 
        catch (const std::exception& e) 
        {
            std::cerr << "[RedisTaskStore] add_history_message 错误: " << e.what() << std::endl;
        }
    }

    std::vector<AgentMessage> RedisTaskStore::get_history(const std::string& context_id, int max_length) 
    {
        std::vector<AgentMessage> history;
        try 
        {
            redisReply* reply;
            if (max_length <= 0) 
                // 获取所有历史
                reply = execute_command("LRANGE %s 0 -1", history_key(context_id).c_str());
            else 
                // 获取最近 N 条
                reply = execute_command("LRANGE %s -%d -1", history_key(context_id).c_str(), max_length);
            if (reply->type == REDIS_REPLY_ARRAY) 
            {
                std::cout << "[RedisTaskStore] 获取历史: " << context_id << " (数量: " << reply->elements << ")" << std::endl;
                for (size_t i = 0; i < reply->elements; ++i) 
                {
                    if (reply->element[i]->type == REDIS_REPLY_STRING) 
                    {
                        std::string json_str(reply->element[i]->str, reply->element[i]->len);
                        try 
                        {
                            auto message = AgentMessage::from_json(json_str);
                            history.push_back(message);
                        } 
                        catch (const std::exception& e) 
                        {
                            std::cerr << "[RedisTaskStore] 反序列化消息失败: " << e.what() << std::endl;
                        }
                    }
                }
            }
            freeReplyObject(reply);
        } 
        catch (const std::exception& e) 
        {
            std::cerr << "[RedisTaskStore] get_history 错误: " << e.what() << std::endl;
        }
        return history;
    }
}