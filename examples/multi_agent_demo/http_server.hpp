#ifndef __HTTP_SERVER_HPP__
#define __HTTP_SERVER_HPP__
#pragma once

#include <string>
#include <functional>
#include <map>
#include <thread>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <sstream>

/**
 * @file http_server.hpp
 * @brief 多智能体示例专用的轻量级 POSIX Socket HTTP/1.1 服务器
 *
 * 零第三方依赖，基于 socket/bind/listen/accept 与每连接一线程（detach）模型，
 * 提供路径级 RequestHandler 回调注册、简易请求体提取及 JSON 响应（含 CORS 头）封装，
 * 仅适用于 Linux/macOS 下的多智能体 Demo 通信演示。
 */

class HttpServer 
{
public:
    using RequestHandler = std::function<std::string(const std::string&)>;
    
    explicit HttpServer(int port) : _port(port), _running(false) {}
    
    ~HttpServer() { stop(); }
    
    void register_handler(const std::string& path, RequestHandler handler) { _handlers[path] = handler; }    
    void start() 
    {
        _running = true;
        // 创建 socket
        int server_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (server_fd < 0) 
            throw std::runtime_error("Failed to create socket");
        // 设置 socket 选项
        // 服务器重启时，旧端口可能还处于 TIME_WAIT 状态，加上 SO_REUSEADDR 可以立刻重新绑定同一个端口，避免报错 Address already in use
        int opt = 1;
        setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        
        // 绑定地址
        struct sockaddr_in address;
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = INADDR_ANY;  // 绑定本机所有网卡 (0.0.0.0)
        address.sin_port = htons(_port);       // 主机字节序转网络字节序（大端）
        if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) 
        {
            close(server_fd);
            throw std::runtime_error("Failed to bind to port " + std::to_string(_port));
        }
        
        // 监听 最多允许 10 个未完成握手的连接在队列里排队等待
        if (listen(server_fd, 10) < 0) 
        {
            close(server_fd);
            throw std::runtime_error("Failed to listen on port " + std::to_string(_port));
        }
        std::cout << "HTTP Server listening on port " << _port << std::endl;

        // 接受连接
        while (_running) 
        {
            struct sockaddr_in client_addr;
            socklen_t client_len = sizeof(client_addr);
            int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
            if (client_fd < 0) { continue; }
            // 处理请求（在新线程中）
            std::thread([this, client_fd]() {
                this->handle_client(client_fd);
            }).detach();
        }
        close(server_fd);
    }
    
    void stop() { _running = false; }
private:
    void handle_client(int client_fd) 
    {
        char buffer[8192] = {0};
        ssize_t bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
        if (bytes_read <= 0) 
        {
            close(client_fd);
            return;
        }
        std::string request(buffer, bytes_read);
        // 解析 HTTP 请求
        std::istringstream request_stream(request);
        std::string method, path, version;
        request_stream >> method >> path >> version;
        // 提取请求体
        std::string body;
        size_t body_pos = request.find("\r\n\r\n");
        if (body_pos != std::string::npos)
            body = request.substr(body_pos + 4);
        
        // 查找处理器
        std::string response_body;
        int status_code = 200;
        auto it = _handlers.find(path);
        if (it != _handlers.end())
        {
            try 
            {
                response_body = it->second(body);
            } 
            catch (const std::exception& e) 
            {
                status_code = 500;
                response_body = std::string("{\"error\":\"") + e.what() + "\"}";
            }
        } 
        else 
        {
            status_code = 404;
            response_body = "{\"error\":\"Not Found\"}";
        }
        
        // 构造 HTTP 响应
        std::ostringstream response;
        response << "HTTP/1.1 " << status_code << " OK\r\n";
        response << "Content-Type: application/json\r\n";
        response << "Content-Length: " << response_body.length() << "\r\n";
        response << "Access-Control-Allow-Origin: *\r\n";
        response << "\r\n";
        response << response_body;
        std::string response_str = response.str();
        write(client_fd, response_str.c_str(), response_str.length());
        close(client_fd);
    }
    int _port;
    bool _running;
    std::map<std::string, RequestHandler> _handlers;
};
#endif