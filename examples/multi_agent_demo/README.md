# Multi-Agent Collaboration Demo（多智能体协同示例）

本目录是基于 **`liba2a-cpp`** 构建的分布式多进程多智能体协同演示系统。它完整展示了在真实微服务架构下，多个独立部署的智能体如何通过 **A2A 协议（JSON-RPC 2.0 + AgentCard）**、**服务中心动态注册与发现**、**Redis 共享对话上下文** 以及 **大语言模型（通义千问）** 协同完成多轮复杂任务。

---

## ✨ 演示亮点

- **标准 A2A 协议通信**：各 Agent 节点均暴露标准 JSON-RPC 2.0 入口（`POST /`，支持 `message/send`）及标准名片发现端点（`GET /.well-known/agent-card.json`）。
- **动态服务发现与负载均衡**：内置轻量级注册中心 `RegistryServer`，支持 Agent 自动注册、主动拉取 AgentCard、后台每 10 秒心跳续约、30 秒超时健康剔除，以及按标签（`tag`）的轮询负载均衡（Round-Robin）。
- **分布式上下文共享（RedisTaskStore）**：实现 `a2a::ITaskStore` 接口，将任务状态与多轮对话历史持久化到 Redis；当用户请求被编排器路由给下游专业 Agent 时，下游节点可直接按 `contextId` 读取跨进程历史记忆（例如追问“把刚才的结果再乘以 2”）。
- **智能意图识别与多 Agent 路由**：总控编排器（Orchestrator）负责接收用户查询并判定意图，将数学计算类请求路由给下游 `Math Agent`，将通用对话请求由自身直接回复。
- **双模式渐进架构**：同时提供**动态服务发现版（推荐）**与**静态地址部署版（基础版）**，方便对比学习架构演进。

---

## 🏗️ 系统架构

### 动态服务发现模式架构图（推荐）

```mermaid
flowchart LR
    User["终端用户<br/>interactive_client"]
    Orch["总控编排器<br/>dynamic_orchestrator<br/>(:5000)"]
    Reg["服务注册中心<br/>registry_server<br/>(:8500)"]
    Math1["数学智能体 #1<br/>dynamic_math_agent<br/>(:5001, tag: math)"]
    Math2["数学智能体 #2<br/>dynamic_math_agent<br/>(:5002, tag: math)"]
    Redis[("Redis<br/>(:6379)<br/>a2a:task:* / a2a:history:*")]
    Qwen["阿里云百炼 DashScope<br/>通义千问 (qwen-plus)"]

    User -->|"1. JSON-RPC message/send"| Orch
    Orch <-->|"读写任务与对话历史"| Redis
    Orch -->|"2. 意图识别 / 通用问答"| Qwen
    Orch -->|"3. 按 tag='math' 轮询发现"| Reg
    Orch -->|"4. A2A message/send (带 contextId)"| Math1
    Orch -->|"4. 负载均衡轮询转发"| Math2
    Math1 <-->|"读取共享历史"| Redis
    Math2 <-->|"读取共享历史"| Redis
    Math1 -->|"数学推理"| Qwen
    Math2 -->|"数学推理"| Qwen
    Orch -.->|"启动注册 + 10s 心跳"| Reg
    Math1 -.->|"启动注册 + 10s 心跳"| Reg
    Math2 -.->|"启动注册 + 10s 心跳"| Reg
```

### 多轮协同交互时序

```mermaid
sequenceDiagram
    participant C as interactive_client
    participant O as dynamic_orchestrator
    participant R as registry_server
    participant DB as RedisTaskStore
    participant M as dynamic_math_agent
    participant LLM as Qwen (qwen-plus)

    Note over O,M: 启动阶段：节点向注册中心注册，注册中心拉取 /.well-known/agent-card.json，每 10s 心跳保活

    C->>O: POST / (message/send, contextId="session-xxx", "计算 25 * 4")
    O->>DB: 保存用户消息 (RPUSH a2a:history:session-xxx)
    O->>LLM: 意图识别 (math / general)
    LLM-->>O: "math"
    O->>R: POST /v1/agent/find {"tag": "math"}
    R-->>O: 返回可用 Math Agent 列表（客户端轮询选中节点）
    O->>M: POST / (message/send, contextId, historyLength=5)
    M->>DB: 获取最近 5 条对话历史 (LRANGE)
    M->>LLM: 携带历史上下文进行数学求解
    LLM-->>M: "100"
    M-->>O: JSON-RPC Result (AgentMessage)
    O->>DB: 保存 Agent 回复到共享历史
    O-->>C: 返回最终回复 "100"
```

---

## 📦 文件与目标一览

### 核心组件（头文件 / 静态库）

| 文件                                                         | 角色说明                                                     |
| :----------------------------------------------------------- | :----------------------------------------------------------- |
| [`redis_task_store.hpp`](redis_task_store.hpp) / [`redis_task_store.cpp`](redis_task_store.cpp) | 基于 `hiredis` 实现 `a2a::ITaskStore`，编译为静态库 `redis_task_store`；内置互斥锁与断线重连 |
| [`agent_registry.hpp`](agent_registry.hpp)                   | 线程安全内存注册中心核心，维护 `agent_id` 主表与 `tag` 倒排索引、超时节点清理 |
| [`registry_client.hpp`](registry_client.hpp)                 | 注册中心客户端，封装注册/注销/发现接口、后台 10 秒自动心跳线程与按标签轮询负载均衡 |
| [`http_server.hpp`](http_server.hpp)                         | 零依赖轻量级 POSIX Socket HTTP/1.1 服务器（每连接一线程，含 CORS 头） |
| [`qwen_client.hpp`](qwen_client.hpp)                         | 阿里云百炼（DashScope）通义千问 API 客户端封装（默认模型 `qwen-plus`） |

### 可执行程序

| 可执行文件             | 源码文件                                               |       默认端口        | 所属模式 | 说明                                                         |
| :--------------------- | :----------------------------------------------------- | :-------------------: | :------: | :----------------------------------------------------------- |
| `registry_server`      | [`registry_server.cpp`](registry_server.cpp)           |        `8500`         | 动态模式 | 服务注册中心，支持注册/注销/心跳/查询及 30 秒周期健康检查    |
| `dynamic_orchestrator` | [`dynamic_orchestrator.cpp`](dynamic_orchestrator.cpp) | CLI 指定（如 `5000`） | 动态模式 | 总控编排器，LLM 意图识别 + 动态服务发现 + Redis 历史持久化   |
| `dynamic_math_agent`   | [`dynamic_math_agent.cpp`](dynamic_math_agent.cpp)     | CLI 指定（如 `5001`） | 动态模式 | 数学计算节点，注册 `{"math", "calculator"}` 标签，可水平扩展多实例 |
| `redis_orchestrator`   | [`redis_orchestrator.cpp`](redis_orchestrator.cpp)     |        `5000`         | 静态模式 | 早期静态版编排器，关键词意图识别 + 直连 `http://localhost:5001` |
| `redis_math_agent`     | [`redis_math_agent.cpp`](redis_math_agent.cpp)         |        `5001`         | 静态模式 | 早期静态版数学智能体，结合 `TaskManager` 与 `RedisTaskStore` |
| `interactive_client`   | [`interactive_client.cpp`](interactive_client.cpp)     |      连接 `5000`      |   通用   | 终端交互式测试客户端，支持多轮 `contextId` 管理与彩色输出    |

---

## 🔧 环境准备与配置

### 1. 系统与依赖要求

> **平台说明**：`http_server.hpp` 直接使用 POSIX Socket（`<sys/socket.h>`、`<netinet/in.h>`、`<unistd.h>`），因此本示例适用于 **Linux / macOS（或 Windows WSL2）** 环境。

安装依赖并启动 Redis（以 Ubuntu / Debian 为例）：

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libcurl4-openssl-dev libhiredis-dev redis-server

# 启动 Redis 服务并验证连通性
sudo systemctl start redis-server
redis-cli ping   # 期望输出: PONG
```

### 2. 配置阿里云百炼（通义千问）API Key

运行前请将源码中的 DashScope API Key 替换为你自己的有效密钥：

- **动态模式**：
	- `dynamic_orchestrator.cpp` 中的 `API_KEY` 常量
	- `dynamic_math_agent.cpp` 中的 `API_KEY` 常量
- **静态模式**：
	- `redis_orchestrator.cpp` 中 `main()` 内的 `api_key`
	- `redis_math_agent.cpp` 中 `main()` 内的 `api_key`

> **安全提示**：切勿将真实的生产 API Key 提交到公开代码仓库。

### 3. 编译构建

在仓库根目录执行 CMake 构建（默认开启 `BUILD_EXAMPLES=ON`）：

```bash
cd liba2a-cpp
mkdir -p build && cd build
cmake ..
cmake --build . -j$(nproc)
```

编译完成后，所有可执行文件位于 `build/examples/multi_agent_demo/` 目录下。

---

## 🚀 运行指南

以下所有命令假设当前工作目录为 `build/examples/multi_agent_demo/`，且本地 Redis 已运行在 `127.0.0.1:6379`。

### 方式一：动态服务发现模式（推荐）

打开 **4 ~ 5 个终端窗口**，按顺序启动各组件：

**终端 1：启动服务注册中心（默认端口 `8500`）**

```bash
./registry_server
```

**终端 2：启动 Math Agent 实例 1（端口 `5001`）**

```bash
# 用法: ./dynamic_math_agent <agent_id> <port> <registry_url> [redis_host] [redis_port]
./dynamic_math_agent math-1 5001 http://localhost:8500 127.0.0.1 6379
```

**终端 3（可选，演示多实例负载均衡）：启动 Math Agent 实例 2（端口 `5002`）**

```bash
./dynamic_math_agent math-2 5002 http://localhost:8500 127.0.0.1 6379
```

**终端 4：启动总控编排器 Orchestrator（端口 `5000`）**

```bash
# 用法: ./dynamic_orchestrator <agent_id> <port> <registry_url> [redis_host] [redis_port]
./dynamic_orchestrator orch-1 5000 http://localhost:8500 127.0.0.1 6379
```

**终端 5：启动交互式测试客户端**

```bash
./interactive_client
```

> 启动两个 `dynamic_math_agent` 实例后，在终端连续发送数学问题，可在两个节点终端中观察到请求被按轮询策略交替分发；若手动 `Ctrl+C` 停止其中一个实例，约 30~60 秒后注册中心健康检查会自动将其剔除。

---

### 方式二：静态地址部署模式（基础版）

无需启动 `registry_server`，适合快速体验 `TaskManager` + `RedisTaskStore` 的基础跨进程共享机制。

**终端 1：启动静态版 Math Agent（默认监听 `5001`）**

```bash
# 用法: ./redis_math_agent [port] [redis_host] [redis_port]
./redis_math_agent 5001 127.0.0.1 6379
```

**终端 2：启动静态版 Orchestrator（默认监听 `5000`，固定转发至 `http://localhost:5001`）**

```bash
# 用法: ./redis_orchestrator [port] [redis_host] [redis_port]
./redis_orchestrator 5000 127.0.0.1 6379
```

**终端 3：启动交互式测试客户端**

```bash
./interactive_client
```

---

## 💬 交互式客户端使用示例

`interactive_client` 默认连接 `http://localhost:5000/`，每次启动自动生成唯一会话 ID（`session-<timestamp>`）并附带在请求的 `contextId` 中。

### 内置终端命令

| 命令            | 说明                                            |
| :-------------- | :---------------------------------------------- |
| 直接输入文本    | 向编排器发送消息                                |
| `new`           | 重置并生成新的 `session_id`，开启全新对话上下文 |
| `clear`         | 清屏并保留当前会话 ID                           |
| `quit` / `exit` | 退出客户端                                      |

### 典型多轮协同对话测试

```text
您> 你好，请简单介绍一下你自己
Agent> 你好！我是一个智能助手……             # 路由至 Orchestrator 通用对话

您> 帮我计算 (15 + 25) * 3 等于多少
Agent> 120                                 # 识别为 math 意图，转发至 Math Agent

您> 把刚才的结果再除以 6
Agent> 20                                  # Math Agent 从 Redis 读取同一 contextId 的历史记录，理解“刚才的结果”
```

---

## 🔌 接口与存储参考

### 1. 注册中心 HTTP API (`http://localhost:8500`)

| 方法与路径                  | 请求体示例                                                   | 说明                                                         |
| :-------------------------- | :----------------------------------------------------------- | :----------------------------------------------------------- |
| `POST /v1/agent/register`   | `{"id":"math-1","name":"Math Agent","address":"http://localhost:5001","tags":["math","calculator"]}` | 注册节点并由注册中心主动拉取其 `/.well-known/agent-card.json` |
| `POST /v1/agent/deregister` | `{"id":"math-1"}`                                            | 主动注销节点                                                 |
| `POST /v1/agent/heartbeat`  | `{"id":"math-1"}`                                            | 节点心跳续约（默认 30 秒超时）                               |
| `POST /v1/agent/find`       | `{"tag":"math"}`                                             | 按标签发现所有存活节点                                       |
| `GET /v1/agents`            | 无                                                           | 获取注册中心内所有在线节点及其 AgentCard                     |

**使用 `curl` 查看当前在线智能体：**

```bash
curl -s http://localhost:8500/v1/agents | python3 -m json.tool
```

### 2. Agent A2A 端点

- **获取智能体名片**：

	```bash
	curl -s http://localhost:5000/.well-known/agent-card.json | python3 -m json.tool
	curl -s http://localhost:5001/.well-known/agent-card.json | python3 -m json.tool
	```

- **发送 A2A JSON-RPC 消息**：

	```bash
	curl -s -X POST http://localhost:5000/ \
	  -H "Content-Type: application/json" \
	  -d '{
	    "jsonrpc": "2.0",
	    "id": "1",
	    "method": "message/send",
	    "params": {
	      "message": {
	        "role": "user",
	        "contextId": "demo-session-1",
	        "parts": [{"kind": "text", "text": "计算 12 * 12"}]
	      }
	    }
	  }'
	```

### 3. Redis Key 设计 (`RedisTaskStore`)

| Key 模式                   | Redis 类型 | 说明                                                         |
| :------------------------- | :--------: | :----------------------------------------------------------- |
| `a2a:task:<task_id>`       |  `String`  | 存储序列化后的 `AgentTask` JSON 对象                         |
| `a2a:history:<context_id>` |   `List`   | 按时间顺序通过 `RPUSH` 追加 `AgentMessage` JSON，并通过 `LTRIM -1000 -1` 自动保留最近 1000 条消息 |

可通过 `redis-cli` 实时检查共享上下文：

```bash
redis-cli KEYS "a2a:*"
redis-cli LRANGE "a2a:history:<你的session_id>" 0 -1
```

---

## ⚠️ 注意事项

1. **轻量 HTTP Server 定位**：`http_server.hpp` 为零依赖教学演示实现（固定 8KB 读缓冲、每连接 `detach` 线程、未支持 HTTPS/Chunked 编码），生产环境请替换为 `cpp-httplib`、`Boost.Beast`、`Crow` 或 `Drogon` 等成熟网络库。
2. **客户端连接地址**：`interactive_client` 默认请求 `http://localhost:5000/`，因此启动 Orchestrator 时请使用 `5000` 端口（或同步修改 `interactive_client.cpp` 中的目标 URL）。
3. **跨主机部署**：`dynamic_orchestrator.cpp` 与 `dynamic_math_agent.cpp` 默认将自身注册地址拼接为 `http://localhost:<port>`，如需跨机器部署，请将 `listen_address` 修改为节点实际可达的 IP 或域名。