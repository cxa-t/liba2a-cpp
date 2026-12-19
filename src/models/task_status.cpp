#include <a2a/models/task_status.hpp>
#include <sstream>
#include <iomanip>
#include <ctime>

namespace a2a 
{
    // Helper to convert timestamp to ISO 8601 string
    static std::string timestamp_to_iso8601(const Timestamp& ts) 
    {
        // 转换为 C 风格的秒级时间戳
        auto time_t_val = std::chrono::system_clock::to_time_t(ts);
        std::tm tm_val;
    // 跨平台线程安全时间戳转换
    // 标准的 std::gmtime() 返回的是指向内部静态共享缓冲区的指针，在多线程并发调用时会互相覆盖、产生数据竞争
    // 这里使用条件编译，在 Windows 下调用 gmtime_s，在 Linux/macOS 下调用 gmtime_r，把结果安全写入栈上局部变量 tm_val，实现了零锁的线程安全与跨平台兼容。
    #ifdef _WIN32
        gmtime_s(&tm_val, &time_t_val);
    #else
        gmtime_r(&time_t_val, &tm_val);
    #endif
        
        std::ostringstream oss;
        oss << std::put_time(&tm_val, "%Y-%m-%dT%H:%M:%S");
        // Add milliseconds
        // 取出毫秒余数，并补零加Z后缀，输出符合 A2A 规范的标准 UTC 时间戳：2026-12-19T12:28:00.042Z
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(ts.time_since_epoch()) % 1000;
        oss << "." << std::setfill('0') << std::setw(3) << ms.count() << "Z";
        return oss.str();
    }

    std::string AgentTaskStatus::to_json() const 
    {
        std::ostringstream oss;
        oss << "{"
            << "\"state\":\"" << to_string(_state) << "\","
            << "\"timestamp\":\"" << timestamp_to_iso8601(_timestamp) << "\"";
        
        if (!_message.empty())
            oss << ",\"message\":\"" << _message << "\"";
        oss << "}";
        return oss.str();
    }

    AgentTaskStatus AgentTaskStatus::from_json(const std::string& json) 
    {
        AgentTaskStatus status;
        // Extract state
        size_t state_pos = json.find("\"state\":");
        if (state_pos != std::string::npos) 
        {
            size_t start = json.find("\"", state_pos + 8) + 1;
            size_t end = json.find("\"", start);
            std::string state_str = json.substr(start, end - start);
            status._state = task_state_from_string(state_str);
        }
        // Extract timestamp (simplified - just use current time)
        status._timestamp = std::chrono::system_clock::now();
        // Extract message (optional)
        size_t msg_pos = json.find("\"message\":");
        if (msg_pos != std::string::npos) 
        {
            size_t start = json.find("\"", msg_pos + 10) + 1;
            size_t end = json.find("\"", start);
            status._message = json.substr(start, end - start);
        }
        return status;
    }
}