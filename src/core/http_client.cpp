#include "a2a/core/http_client.hpp"
#include "a2a/core/exception.hpp"
#include <curl/curl.h>
#include <sstream>
#include <cstring>

/**
 * @file http_client.cpp
 * @brief 基于 libcurl 的 HTTP/HTTPS 客户端实现文件
 *
 * 实现 HttpClient::Impl 私有结构及同步 GET/POST、SSE 流式回调（post_stream）等
 * 网络传输方法，通过静态 write/stream 回调函数与 userp 上下文指针桥接 C 语言
 * libcurl 回调机制与 C++ std::function，并将底层网络错误封装为 A2AException 抛出。
 */

namespace a2a 
{
    // Callback for writing response data
    // libcurl 中最核心的数据接收回调函数
    // contents libcurl内部缓冲区
    // size 单个数据包的大小
    // nmemb 这次收到多少个数据包
    // userp 收取数据包并存下来的地址
    static size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) 
    {
        size_t total_size = size * nmemb;
        std::string* response = static_cast<std::string*>(userp);
        response->append(static_cast<char*>(contents), total_size);
        return total_size;
    }

    // Callback for streaming data
    static size_t stream_callback(void* contents, size_t size, size_t nmemb, void* userp) 
    {
        size_t total_size = size * nmemb;
        auto callback = static_cast<std::function<void(const std::string&)>*>(userp);
        std::string chunk(static_cast<char*>(contents), total_size);
        (*callback)(chunk);
        return total_size;
    }

    // PIMPL implementation
    class HttpClient::Impl 
    {
    public:
        // 默认 HTTP 请求超时时间为 30 秒
        Impl() : _timeout(30L) { curl_global_init(CURL_GLOBAL_DEFAULT); }
        
        ~Impl() { curl_global_cleanup(); }
        
        long _timeout; // 官方文档要求超时参数必须严格传递 long 类型，否则在部分 64 位平台上可能读取错位
        std::map<std::string, std::string> _headers;
    };

    HttpClient::HttpClient() : _impl(std::make_unique<Impl>()) {}
    HttpClient::~HttpClient() = default;
    // 直接使用移动语义转移curl的句柄
    HttpClient::HttpClient(HttpClient&&) noexcept = default;
    HttpClient& HttpClient::operator=(HttpClient&&) noexcept = default;

    HttpResponse HttpClient::get(const std::string& url) 
    {
        // 创建一个独立的 HTTP 通信会话句柄 CURL*（类似于浏览器打开一个新标签页）
        CURL* curl = curl_easy_init();
        // 内存不足或底层初始化失败会返回 nullptr，这里直接抛出自定义的 A2AException
        if (!curl)
            throw A2AException("Failed to initialize CURL", ErrorCode::InternalError);

        std::string response_body;
        HttpResponse response;
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());             // 指定目标 URL
        // 注册之前的 write_callback，并把局部字符串 response_body 的地址作为 userp 透传进去，用来接收服务器发回的数据
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);

        curl_easy_setopt(curl, CURLOPT_TIMEOUT, _impl->_timeout); // 从 Pimpl 实现对象 _impl 中读取超时秒数（long 类型 30秒）
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L); // 表示自动跟随 HTTP 重定向（比如服务端返回 301 或 302 跳转时，libcurl 会自动去请求新地址）
        
        // Add custom headers
        struct curl_slist* header_list = nullptr;
        for (const auto& [key, value] : _impl->_headers) 
        {
            std::string header = key + ": " + value;
            header_list = curl_slist_append(header_list, header.c_str());
        }
        if (header_list) // 只有当确实添加了至少一个请求头时，才调用 CURLOPT_HTTPHEADER 把链表挂载到 curl 句柄上
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, header_list);
        
        // 阻塞式发起网络连接、发送 GET 请求、等待响应并不断触发 write_callback 填充 response_body
        CURLcode res = curl_easy_perform(curl);
        // 检查的是传输层是否成功（比如 DNS 解析失败、连接超时、SSL 证书错误、断网），而不是 HTTP 状态码
        // （就算服务器返回 404 Not Found 或 500 Internal Server Error，只要成功把响应收下来了，res 依然是 CURLE_OK）
        if (res != CURLE_OK) 
        {
            // 在 throw 之前手动释放了 header_list 和 curl 句柄，防止异常路径导致内存泄漏
            curl_slist_free_all(header_list);
            curl_easy_cleanup(curl);
            // 把 CURLcode 枚举值翻译成人类可读的英文错误描述（如 "Timeout was reached"）
            throw A2AException(std::string("CURL error: ") + curl_easy_strerror(res), ErrorCode::InternalError);
        }
        // 获取服务端返回的 HTTP 状态码
        long status_code;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status_code);
        // 将接收到的 response_body 赋值给 response.body
        response.status_code = static_cast<int>(status_code);
        response.body = response_body;
        // 释放请求头链表内存（即使 header_list 是 nullptr，调用这个函数也是安全的）header_list 和 curl 句柄
        curl_slist_free_all(header_list);
        curl_easy_cleanup(curl);
        
        return response;
    }

    HttpResponse HttpClient::post(const std::string& url, const std::string& body, const std::string& content_type) 
    {
        // 创建一个独立的 HTTP 通信会话句柄 CURL*
        // 内存不足或底层初始化失败会返回 nullptr，这里直接抛出自定义的 A2AException
        CURL* curl = curl_easy_init();
        if (!curl) 
            throw A2AException("Failed to initialize CURL", ErrorCode::InternalError);
        
        std::string response_body;
        HttpResponse response;
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_POST, 1L); // 显式将 HTTP 请求方法切换为 POST
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str()); // 把要发送的数据首地址交给 libcurl
        // 明确告诉 libcurl 请求体一共有多少字节 
        // 如果不显式传这个 libcurl 会自己去扫 body 找 \0。如果请求体里恰好包含二进制的 \0 字节，数据就会被提前截断；显式传入更安全，也能省去 libcurl 自己遍历计算长度的开销。
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, body.length());
        // 用来接收服务器返回的响应内容并存进 response_body 里 并设置超时时间防止无限期等待
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, _impl->_timeout);
        
        // Set headers
        // 设置 Content-Type 与自定义请求头
        struct curl_slist* header_list = nullptr;
        // 为了覆盖默认值，明确告知服务端发来的是 JSON（如 application/json）或其他指定格式
        header_list = curl_slist_append(header_list, ("Content-Type: " + content_type).c_str());
        
        for (const auto& [key, value] : _impl->_headers) 
        {
            std::string header = key + ": " + value;
            header_list = curl_slist_append(header_list, header.c_str());
        }
        // 把链表挂载到 curl 句柄上
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, header_list);
        
        // 阻塞式执行 curl_easy_perform(curl) 发送请求并接收响应；
        CURLcode res = curl_easy_perform(curl);
        // 如果传输层出错（超时、断网、SSL 失败等），释放 header_list 和 curl 后抛出 A2AException；
        if (res != CURLE_OK) 
        {
            curl_slist_free_all(header_list);
            curl_easy_cleanup(curl);
            throw A2AException(std::string("CURL error: ") + curl_easy_strerror(res), ErrorCode::InternalError );
        }
        // 获取http状态码
        long status_code;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status_code);
        // 拿到服务端response构造自己的response
        response.status_code = static_cast<int>(status_code);
        response.body = response_body;
        // 释放链表头和curl句柄
        curl_slist_free_all(header_list);
        curl_easy_cleanup(curl);
        return response;
    }
    // libcurl（纯C）调用 stream_callback、callback为上层回调处理函数 stream_callback 调用
    // 流式 POST 请求（比如 SSE / Server-Sent Events，AI 大模型打字机式流式回复）
    void HttpClient::post_stream(const std::string& url, const std::string& body, const std::string& content_type, 
                                std::function<void(const std::string&)> callback) 
    {
        // 创建一个独立的curl操作句柄
        CURL* curl = curl_easy_init();
        if (!curl) 
            throw A2AException("Failed to initialize CURL", ErrorCode::InternalError);
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str()); // url
        curl_easy_setopt(curl, CURLOPT_POST, 1L); // post方法
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str()); //请求体指针
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, body.length()); // 精确的字节长度
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, stream_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &callback);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, _impl->_timeout);
        
        // Set headers
        struct curl_slist* header_list = nullptr;
        header_list = curl_slist_append(header_list, ("Content-Type: " + content_type).c_str());
        // HTTP 的标准请求头，用来明确告诉服务器：“我要的是 SSE 事件流（一点一点持续推给我），不要等全部生成完再一次性返回普通 JSON。”
        header_list = curl_slist_append(header_list, "Accept: text/event-stream");
        
        for (const auto& [key, value] : _impl->_headers) 
        {
            std::string header = key + ": " + value;
            header_list = curl_slist_append(header_list, header.c_str());
        }
        // 把链表挂载到 curl 句柄上
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, header_list);
        // 拿到传输层状态码
        CURLcode res = curl_easy_perform(curl);
        // 因为无论请求成功还是失败，清理资源都是“必做动作” 所以更简洁
        curl_slist_free_all(header_list);
        curl_easy_cleanup(curl);
        if (res != CURLE_OK) 
            throw A2AException(std::string("CURL error: ") + curl_easy_strerror(res),ErrorCode::InternalError);
    }
    void HttpClient::set_timeout(long seconds) { _impl->_timeout = seconds; }
    void HttpClient::add_header(const std::string& key, const std::string& value) { _impl->_headers[key] = value; }
    void HttpClient::clear_headers() { _impl->_headers.clear(); }
}
