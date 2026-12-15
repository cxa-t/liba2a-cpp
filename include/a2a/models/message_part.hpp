#ifndef __MESSAGE_PART_HPP__
#define __MESSAGE_PART_HPP__

/**
 * @file message_part.hpp
 * @brief A2A 多模态消息分片多态基类（Part）及具体分片类型定义头文件
 *
 * 定义抽象基类 Part 及其三大派生实现（TextPart 文本分片、FilePart 二进制文件分片、
 * DataPart 结构化数据分片），通过虚析构、clone() 原型深拷贝及静态工厂反序列化接口，
 * 支持单条智能体消息混合承载多模态内容负载。
 */

#pragma once

#include "../core/types.hpp"
#include <string>
#include <memory>
#include <vector>

namespace a2a 
{
    /**
     * @brief Base class for message parts (polymorphic)
     */
    class Part 
    {
    public:
        virtual ~Part() = default;
        virtual PartKind kind() const = 0;
        virtual std::string to_json() const = 0;
        // std::unique_ptr<Part> 是独占所有权的，无法直接拷贝；如果直接对基类指针做拷贝又会导致 对象切片（Object Slicing）
        virtual std::unique_ptr<Part> clone() const = 0;
        static std::unique_ptr<Part> from_json(const std::string& json);
    };

    /**
     * @brief Text message part
     */
    class TextPart : public Part 
    {
    public:
        TextPart() = default;
        explicit TextPart(const std::string& text) : _text(text) {}
        
        PartKind kind() const override { return PartKind::Text; }
        
        const std::string& text() const { return _text; }
        void set_text(const std::string& text) { _text = text; }
        
        std::string to_json() const override;
        std::unique_ptr<Part> clone() const override { return std::make_unique<TextPart>(_text); }

    private:
        std::string _text;
    };

    /**
     * @brief File message part
     */
    class FilePart : public Part 
    {
    public:
        FilePart() = default;
        FilePart(const std::string& filename, const std::string& mime_type, const std::vector<uint8_t>& data)
            : _filename(filename)
            , _mime_type(mime_type)
            , _data(data) 
        {}
        
        PartKind kind() const override { return PartKind::File; }
        
        const std::string& filename() const { return _filename; }
        const std::string& mime_type() const { return _mime_type; }
        const std::vector<uint8_t>& data() const { return _data; }
        void set_filename(const std::string& name) { _filename = name; }
        void set_mime_type(const std::string& type) { _mime_type = type; }
        void set_data(const std::vector<uint8_t>& data) { _data = data; }
        
        std::string to_json() const override;
        std::unique_ptr<Part> clone() const override { return std::make_unique<FilePart>(_filename, _mime_type, _data); }
    private:
        std::string _filename;      // 文件名
        std::string _mime_type;     // 媒体类型
        std::vector<uint8_t> _data; // 原始二进制字节流，在 to_json() 序列化时通常会编码为 Base64 字符串传输
    };

    /**
     * @brief Data message part (structured data)
     */
    class DataPart : public Part 
    {
    public:
        DataPart() = default;
        explicit DataPart(const std::string& data_json) : _data_json(data_json) {}
        
        PartKind kind() const override { return PartKind::Data; }
        
        const std::string& data_json() const { return _data_json; }
        void set_data_json(const std::string& json) { _data_json = json; }
        
        std::string to_json() const override;
        std::unique_ptr<Part> clone() const override { return std::make_unique<DataPart>(_data_json); }

    private:
        std::string _data_json;
    };
}
#endif