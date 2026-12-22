# liba2a-cpp

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![CMake](https://img.shields.io/badge/CMake-%E2%89%A5%203.15-064F8C.svg)](https://cmake.org/)
[![Protocol](https://img.shields.io/badge/Protocol-A2A%20%2F%20JSON--RPC%202.0-green.svg)](#协议与核心-api)

一个轻量级、基于 **JSON-RPC 2.0** 的 **Agent-to-Agent (A2A) 协议** C++17 SDK，提供完整的智能体通信模型、任务生命周期管理、AgentCard 服务发现、SSE 流式交互，以及面向分布式多智能体协同的可插拔存储与演示工程。

---

## ✨ 核心特性

- **标准 A2A JSON-RPC 2.0 通信层**
	- 完整封装请求/响应信封（`JsonRpcRequest` / `JsonRpcResponse`）、7 个标准 A2A RPC 方法常量（`A2AMethods`）及协议错误码（`ErrorCode`）。
	- 内置 `A2AException`，将服务端与网络错误自动映射为结构化协议异常。
- **AgentCard 服务发现**
	- 提供 `A2ACardResolver`，默认遵循 RFC 8615 从 `/.well-known/agent-card.json` 拉取并解析远端智能体名片（能力集、技能列表、输入输出模态、提供方信息）。
- **多模态消息与任务状态机**
	- `AgentMessage` 支持多态分片负载（`TextPart` 文本、`FilePart` 文件、`DataPart` 结构化 JSON），通过 `clone()` 原型模式实现深拷贝。
	- `AgentTask` 建模完整任务聚合体（状态快照 `AgentTaskStatus`、交付工件 `Artifact`、对话历史 `history` 与扩展元数据），内置 6 态状态机（`Submitted` / `Running` / `Completed` / `Failed` / `Canceled` / `Rejected`）。
	- 全面支持 **Fluent API 链式构建器**（如 `AgentMessage::create().with_role(...).with_text(...)`）。
- **回调驱动的服务端编排与可插拔存储**
	- `TaskManager` 通过 `std::function` 回调解耦业务处理逻辑（消息接收、任务创建/更新/取消、名片查询）。
	- 抽象存储接口 `ITaskStore` 支持无缝切换存储后端：SDK 内置线程安全的内存实现 `MemoryTaskStore`，并在示例中提供基于 `hiredis` 的分布式 `RedisTaskStore`。
- **现代 C++17 工程实践**
	- 网络与核心门面类（`HttpClient`、`A2AClient`、`A2ACardResolver`、`TaskManager`）采用 **Pimpl 模式**，彻底隔离 `libcurl` 与 `nlohmann/json` 头文件污染并保持 ABI 稳定。
	- 资源独占类禁用拷贝、支持 `noexcept` 移动语义；使用 `std::optional` 精确表达协议可选字段。

---

## 🏗️ 整体架构

```mermaid
flowchart TB
    subgraph ClientSide["客户端 (Client Layer)"]
        CR["A2ACardResolver<br/>(/.well-known/agent-card.json)"]
        AC["A2AClient<br/>(send / stream / get / cancel / subscribe)"]
        HC["HttpClient<br/>(libcurl + Pimpl, 支持 SSE)"]
        CR --> HC
        AC --> HC
    end

    subgraph Protocol["协议与数据模型 (Core & Models)"]
        RPC["JsonRpcRequest / JsonRpcResponse<br/>A2AMethods / ErrorCode / A2AException"]
        MOD["AgentCard / AgentMessage (Text/File/DataPart)<br/>AgentTask / AgentTaskStatus / Artifact / A2AResponse"]
    end

    subgraph ServerSide["服务端 (Server Layer)"]
        TM["TaskManager<br/>(生命周期回调与任务状态机)"]
        ITS["ITaskStore (抽象存储接口)"]
        MTS["MemoryTaskStore<br/>(进程内线程安全)"]
        RTS["RedisTaskStore (示例扩展)<br/>(分布式多进程共享)"]
        TM --> ITS
        ITS -.-> MTS
        ITS -.-> RTS
    end

    ClientSide <-->|"HTTP / JSON-RPC 2.0 / SSE"| Protocol
    Protocol <--> ServerSide
```

---

## 📁 目录结构

```text
liba2a-cpp/
├── CMakeLists.txt                       # 根构建脚本（C++17，支持 install 导出 a2a::a2a）
├── include/a2a/                         # SDK 公开头文件
│   ├── core/                            # 协议基础层
│   │   ├── types.hpp                    # 核心枚举（MessageRole / TaskState / PartKind）与转换工具
│   │   ├── a2a_methods.hpp              # 7 个标准 JSON-RPC 方法常量与路由校验
│   │   ├── error_code.hpp               # JSON-RPC 2.0 & A2A 业务错误码（-32001 ~ -32005）
│   │   ├── exception.hpp                # A2AException 结构化异常类
│   │   ├── jsonrpc_request.hpp          # JSON-RPC 2.0 请求封装
│   │   ├── jsonrpc_response.hpp         # JSON-RPC 2.0 响应与错误对象封装
│   │   └── http_client.hpp              # 基于 libcurl + Pimpl 的 HTTP/SSE 客户端
│   ├── models/                          # A2A 核心数据模型
│   │   ├── agent_card.hpp               # AgentCard / AgentCapabilities / AgentSkill / AgentProvider
│   │   ├── message_part.hpp             # Part 抽象基类及 TextPart / FilePart / DataPart
│   │   ├── agent_message.hpp            # AgentMessage 多模态消息模型
│   │   ├── task_status.hpp              # AgentTaskStatus 状态快照与终态判定
│   │   ├── artifact.hpp                 # Artifact 任务交付工件模型
│   │   ├── agent_task.hpp               # AgentTask 任务聚合实体
│   │   ├── message_send_params.hpp      # MessageSendParams / TaskQueryParams / TaskIdParams
│   │   └── a2a_response.hpp             # A2AResponse（AgentTask | AgentMessage 标签联合）
│   ├── client/                          # 客户端门面
│   │   ├── card_resolver.hpp            # A2ACardResolver 名片解析器
│   │   └── a2a_client.hpp               # A2AClient 核心客户端
│   └── server/                          # 服务端编排与存储
│       ├── task_store.hpp               # ITaskStore 存储抽象接口
│       ├── memory_task_store.hpp        # MemoryTaskStore 内存实现
│       └── task_manager.hpp             # TaskManager 任务生命周期管理器
├── src/                                 # SDK 源码实现（与 include/a2a 一一对应）
├── third_party/
│   └── json.hpp                         # 内置 nlohmann/json 单头文件库
└── examples/                            # 示例工程
    ├── client_demo/                     # 客户端入门示例（名片发现、同步与流式消息）
    ├── echo_agent/                      # 服务端 Echo Agent 进程内自测示例
    ├── jsonrpc_test.cpp                 # JSON-RPC 2.0 序列化/反序列化验证程序
    ├── echo_agent_with_server.cpp       # 集成 cpp-httplib 的服务端骨架参考
    └── multi_agent_demo/                # 分布式多智能体协同完整示例（Redis + 服务注册发现 + LLM）
```

---

## 🛠️ 环境依赖与构建

### 依赖项

| 组件                                            |        核心库 (`liba2a`)        | `examples/multi_agent_demo` |
| :---------------------------------------------- | :-----------------------------: | :-------------------------: |
| C++17 编译器 (GCC ≥ 7 / Clang ≥ 5 / MSVC 2019+) |              必需               | 必需（推荐 Linux / macOS）  |
| CMake ≥ 3.15                                    |              必需               |            必需             |
| `libcurl`                                       |              必需               |            必需             |
| `Threads` (`pthread`)                           |              必需               |            必需             |
| `nlohmann/json`                                 | 已内置 (`third_party/json.hpp`) |           已内置            |
| `hiredis` & Redis Server                        |             不需要              |            必需             |

**Ubuntu / Debian 安装依赖示例：**

```bash
# 仅构建核心 SDK（不构建 multi_agent_demo）
sudo apt-get update
sudo apt-get install -y build-essential cmake libcurl4-openssl-dev

# 如需同时构建并运行 multi_agent_demo（需要 hiredis 与 Redis）
sudo apt-get install -y libhiredis-dev redis-server
```

### 编译与安装

```bash
git clone https://github.com/cxa-t/liba2a-cpp.git
cd liba2a-cpp

mkdir build && cd build
cmake ..
cmake --build . -j$(nproc)
```

> **提示**：如果你只需要编译核心库（例如环境中尚未安装 `hiredis` 或处于 Windows 平台），可关闭示例构建开关：
>
> ```bash
> cmake .. -DBUILD_EXAMPLES=OFF
> cmake --build .
> ```

### CMake 构建选项

| 选项                | 默认值 | 说明                                                         |
| :------------------ | :----: | :----------------------------------------------------------- |
| `BUILD_EXAMPLES`    |  `ON`  | 是否构建 `examples/` 下的所有示例程序（含 `multi_agent_demo`） |
| `BUILD_TESTS`       |  `ON`  | 是否启用 CTest 测试支持（预留 `tests/` 目录）                |
| `BUILD_SHARED_LIBS` | `OFF`  | 默认构建静态库（`liba2a.a`），设为 `ON` 可构建动态库（`liba2a.so` / `.dll`） |

### 安装并在外部 CMake 项目中引用

```bash
# 安装库文件、头文件与 CMake 导出配置
sudo cmake --install . --prefix /usr/local
```

在你的项目 `CMakeLists.txt` 中引入：

```cmake
find_package(a2a REQUIRED)

add_executable(my_agent main.cpp)
target_link_libraries(my_agent PRIVATE a2a::a2a)
```

---

## 🚀 快速开始

### 1. 客户端：发现智能体并发送消息

```cpp
#include <a2a/client/a2a_client.hpp>
#include <a2a/client/card_resolver.hpp>
#include <a2a/core/exception.hpp>
#include <iostream>

using namespace a2a;

int main() {
    try {
        // 1. 拉取远端智能体名片（默认请求 /.well-known/agent-card.json）
        A2ACardResolver resolver("http://localhost:5000");
        auto card = resolver.get_agent_card();
        std::cout << "Connected to: " << card.name()
                  << " (v" << card.version() << ")" << std::endl;

        // 2. 创建客户端并发送同步消息
        A2AClient client(card.url());
        auto msg = AgentMessage::create()
                       .with_role(MessageRole::User)
                       .with_context_id("session-001")
                       .with_text("你好，请帮我计算 128 * 64");

        auto params = MessageSendParams::create().with_message(msg);
        auto response = client.send_message(params);

        if (response.is_message()) {
            std::cout << "Reply: " << response.as_message().get_text() << std::endl;
        } else if (response.is_task()) {
            std::cout << "Task ID: " << response.as_task().id()
                      << ", State: " << to_string(response.as_task().status().state()) << std::endl;
        }

        // 3. 流式消息调用（SSE 增量回调）
        client.send_message_streaming(params, [](const std::string& event) {
            std::cout << "[SSE Event] " << event << std::endl;
        });
    } catch (const A2AException& e) {
        std::cerr << "A2A Error [" << e.error_code_value() << "]: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
```

### 2. 服务端：使用 `TaskManager` 编排智能体逻辑

```cpp
#include <a2a/server/task_manager.hpp>
#include <a2a/server/memory_task_store.hpp>
#include <iostream>
#include <memory>

using namespace a2a;

int main() {
    auto store = std::make_shared<MemoryTaskStore>();
    TaskManager manager(store);

    // 注册消息处理回调
    manager.set_on_message_received([](const MessageSendParams& params) -> A2AResponse {
        auto reply = AgentMessage::create()
                         .with_role(MessageRole::Agent)
                         .with_text("Echo: " + params.message().get_text());
        return A2AResponse(reply);
    });

    // 注册智能体名片回调
    manager.set_on_agent_card_query([](const std::string& url) -> AgentCard {
        AgentCapabilities caps;
        caps.streaming = true;
        caps.task_management = true;
        return AgentCard::create()
            .with_name("Echo Agent")
            .with_description("A simple A2A echo agent")
            .with_url(url)
            .with_version("1.0.0")
            .with_capabilities(caps);
    });

    // 注册任务生命周期钩子
    manager.set_on_task_created([](const AgentTask& task) {
        std::cout << "Task created: " << task.id() << std::endl;
    });

    // 进程内调用测试（实际部署时可接入任意 HTTP Server，如 cpp-httplib / Boost.Beast）
    auto req = MessageSendParams::create().with_message(
        AgentMessage::create().with_role(MessageRole::User).with_text("Hello A2A!"));
    auto res = manager.send_message(req);
    if (res.is_message()) {
        std::cout << res.as_message().get_text() << std::endl;
    }
    return 0;
}
```

### 3. 自定义持久化后端

继承 [`a2a::ITaskStore`](include/a2a/server/task_store.hpp) 并实现任务存取、状态更新、工件追加与历史消息查询接口，即可接入 Redis、PostgreSQL 等任意存储引擎（完整分布式实现可参考 [`examples/multi_agent_demo/redis_task_store.hpp`](examples/multi_agent_demo/redis_task_store.hpp)）。

---

## 📚 协议与核心 API

### 支持的 JSON-RPC 2.0 方法 (`A2AMethods`)

| 常量                                | 方法名                             | 传输类型  | 说明                                         |
| :---------------------------------- | :--------------------------------- | :-------: | :------------------------------------------- |
| `MESSAGE_SEND`                      | `message/send`                     | 同步 JSON | 发送消息，返回 `AgentMessage` 或 `AgentTask` |
| `MESSAGE_STREAM`                    | `message/stream`                   | 流式 SSE  | 流式发送消息并接收增量事件推送               |
| `TASK_GET`                          | `tasks/get`                        | 同步 JSON | 按 `taskId` 查询任务状态、历史消息与产出工件 |
| `TASK_CANCEL`                       | `tasks/cancel`                     | 同步 JSON | 取消未进入终态的异步任务                     |
| `TASK_SUBSCRIBE`                    | `tasks/resubscribe`                | 流式 SSE  | 断线重连后重新订阅任务流式状态推送           |
| `TASK_PUSH_NOTIFICATION_CONFIG_SET` | `tasks/pushNotificationConfig/set` | 同步 JSON | 配置任务状态变更的 Webhook 回调              |
| `TASK_PUSH_NOTIFICATION_CONFIG_GET` | `tasks/pushNotificationConfig/get` | 同步 JSON | 查询任务的推送通知配置                       |

### 错误码规范 (`ErrorCode`)

| 错误码枚举                     |   数值   |     类别      | 说明                       |
| :----------------------------- | :------: | :-----------: | :------------------------- |
| `ParseError`                   | `-32700` | JSON-RPC 标准 | 非法 JSON 文本             |
| `InvalidRequest`               | `-32600` | JSON-RPC 标准 | 不符合 JSON-RPC 2.0 结构   |
| `MethodNotFound`               | `-32601` | JSON-RPC 标准 | 方法未注册或不支持         |
| `InvalidParams`                | `-32602` | JSON-RPC 标准 | 参数缺失或格式非法         |
| `InternalError`                | `-32603` | JSON-RPC 标准 | 服务端内部运行时异常       |
| `TaskNotFound`                 | `-32001` | A2A 协议专属  | 指定的 `taskId` 不存在     |
| `TaskNotCancelable`            | `-32002` | A2A 协议专属  | 任务已处于终态，不可取消   |
| `UnsupportedOperation`         | `-32003` | A2A 协议专属  | 目标智能体不支持该操作     |
| `ContentTypeNotSupported`      | `-32004` | A2A 协议专属  | 不支持的消息 MIME 媒体类型 |
| `PushNotificationNotSupported` | `-32005` | A2A 协议专属  | 目标智能体不支持推送通知   |

### 任务生命周期状态机 (`TaskState`)

```mermaid
stateDiagram-v2
    [*] --> Submitted
    Submitted --> Running
    Submitted --> Rejected
    Submitted --> Canceled
    Running --> Completed
    Running --> Failed
    Running --> Canceled
    Completed --> [*]
    Failed --> [*]
    Canceled --> [*]
    Rejected --> [*]
```

---

## 💡 示例程序

构建完成后（`-DBUILD_EXAMPLES=ON`），可在 `build/examples/` 下运行以下示例：

| 目标程序                     | 源码路径                                                     | 说明                                                         |
| :--------------------------- | :----------------------------------------------------------- | :----------------------------------------------------------- |
| `jsonrpc_test`               | [`examples/jsonrpc_test.cpp`](examples/jsonrpc_test.cpp)     | JSON-RPC 2.0 请求/响应序列化、数字 ID、嵌套 JSON、特殊字符与异常处理验证 |
| `echo_agent`                 | [`examples/echo_agent/main.cpp`](examples/echo_agent/main.cpp) | `TaskManager` + `MemoryTaskStore` 服务端回调与进程内自测演示 |
| `client_demo`                | [`examples/client_demo/main.cpp`](examples/client_demo/main.cpp) | `A2ACardResolver` 发现名片与 `A2AClient` 同步/流式消息调用演示 |
| `echo_agent_with_server.cpp` | [`examples/echo_agent_with_server.cpp`](examples/echo_agent_with_server.cpp) | 结合 `cpp-httplib` 暴露 HTTP/A2A 端点的参考骨架              |
| **Multi-Agent Demo**         | [`examples/multi_agent_demo/`](examples/multi_agent_demo/README.md) | **完整多智能体协同实战**：包含服务注册中心、心跳与轮询负载均衡、通义千问意图路由、Redis 跨进程上下文共享及交互式终端客户端。详见 [**多智能体协同示例文档 →**](examples/multi_agent_demo/README.md) |

