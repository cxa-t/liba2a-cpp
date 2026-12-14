#ifndef __EXCEPTION_HPP__
#define __EXCEPTION_HPP__

/**
 * @file exception.hpp
 * @brief A2A C++ SDK 自定义协议异常类（A2AException）定义头文件
 *
 * 继承自标准异常 std::runtime_error，内部封装结构化的协议错误码（ErrorCode）
 * 与可选的 JSON-RPC 请求标识（request_id），使底层业务逻辑抛出的异常能够无缝
 * 转换为符合 JSON-RPC 2.0 规范的错误响应报文。
 */

#pragma once

#include "error_code.hpp"
#include <stdexcept>
#include <string>

namespace a2a 
{
    /**
     * @brief Exception class for A2A protocol errors
     */
    class A2AException : public std::runtime_error 
    {
    public:
        /**
         * @brief Construct exception with message and error code
         */
        // 构造方式 1：仅包含错误描述与错误码
        A2AException(const std::string& message, ErrorCode code)
            : std::runtime_error(message)
            , _error_code(code)
            , _request_id() 
        {}

        /**
         * @brief Construct exception with message, error code, and request ID
         */
        // 构造方式 2：额外绑定请求 ID（request_id）
        A2AException(const std::string& message, ErrorCode code, const std::string& request_id)
            : std::runtime_error(message)
            , _error_code(code)
            , _request_id(request_id) 
        {}

        //noexcept 关键字
        //这三个只读 Getter 方法全部标记为 noexcept（承诺绝不抛出异常）
        //在 C++ 异常处理流程中（即在 catch 块里处理当前异常时），如果访问异常属性的方法本身又抛出新异常，会直接触发 std::terminate() 导致整个进程崩溃
        //因此给异常类的属性读取函数加 noexcept 是标准且严谨的 C++ 最佳实践

        /**
         * @brief Get the error code
         */
        ErrorCode error_code() const noexcept 
        {
            return _error_code;
        }
        
        /**
         * @brief Get the request ID (if available)
         */
        const std::string& request_id() const noexcept 
        {
            return _request_id;
        }
        
        /**
         * @brief Get error code as integer
         */
        // ErrorCode 是强类型枚举（enum class），C++ 禁止它隐式转换为整数
        // 这个方法内部用 static_cast<int32_t> 显式提取出底层整型数值（如 -32001）
        // 方便直接赋值给 nlohmann::json 对象
        int32_t error_code_value() const noexcept 
        {
            return static_cast<int32_t>(_error_code);
        }

    private:
        ErrorCode _error_code;
        std::string _request_id;
    };

}
#endif