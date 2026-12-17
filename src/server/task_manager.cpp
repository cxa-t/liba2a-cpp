#include <a2a/server/task_manager.hpp>
#include <a2a/server/memory_task_store.hpp>
#include <a2a/core/exception.hpp>
#include <sstream>

/**
 * @file task_manager.cpp
 * @brief A2A 服务端核心任务生命周期与业务调度管理器（TaskManager）实现文件
 *
 * 实现 TaskManager::Impl 私有结构及任务创建、查询、终态校验取消、状态/工件增量更新、
 * 同步/简化流式消息分发和默认名片回退逻辑，默认采用 MemoryTaskStore 作为底层存储，
 * 并通过生命周期回调将协议调度与具体智能体业务逻辑解耦。
 */

namespace a2a 
{
    // Helper to generate UUID (simplified)
    static std::string generate_task_id() 
    {
        static int counter = 0;
        std::ostringstream oss;
        oss << "task-" << ++counter << "-" << std::time(nullptr);
        return oss.str();
    }

    static std::string generate_context_id() 
    {
        static int counter = 0;
        std::ostringstream oss;
        oss << "ctx-" << ++counter << "-" << std::time(nullptr);
        return oss.str();
    }

    // PIMPL implementation
    class TaskManager::Impl 
    {
    public:
        // 开箱即用的依赖注入：构造时如果外部没有传入自定义的 ITaskStore（如 RedisTaskStore），这里直接通过三元表达式自动创建一个 MemoryTaskStore 实例兜底
        explicit Impl(std::shared_ptr<ITaskStore> task_store)
            : _task_store(task_store ? task_store : std::make_shared<MemoryTaskStore>())
            , _on_message_received()
            , _on_task_created()
            , _on_task_cancelled()
            , _on_task_updated()
            , _on_agent_card_query() 
        {}
        
        std::shared_ptr<ITaskStore> _task_store;
        MessageCallback _on_message_received;
        TaskCallback _on_task_created;
        TaskCallback _on_task_cancelled;
        TaskCallback _on_task_updated;
        AgentCardCallback _on_agent_card_query;
    };

    TaskManager::TaskManager(std::shared_ptr<ITaskStore> task_store)
        : _impl(std::make_unique<Impl>(task_store)) 
    {}
    TaskManager::~TaskManager() = default;
    TaskManager::TaskManager(TaskManager&&) noexcept = default;
    TaskManager& TaskManager::operator=(TaskManager&&) noexcept = default;
    // 注册回调函数
    // 1、收到一条新消息时
    void TaskManager::set_on_message_received(MessageCallback callback) 
    {
        _impl->_on_message_received = std::move(callback);
    }
    // 2、一个新任务刚刚创建好的时候
    void TaskManager::set_on_task_created(TaskCallback callback) 
    {
        _impl->_on_task_created = std::move(callback);
    }
    // 3、某个任务被取消时
    void TaskManager::set_on_task_cancelled(TaskCallback callback) 
    {
        _impl->_on_task_cancelled = std::move(callback);
    }
    // 4、任务状态或者内容发生变更时
    void TaskManager::set_on_task_updated(TaskCallback callback) 
    {
        _impl->_on_task_updated = std::move(callback);
    }
    // 5、外部来查询当前agent card的时候
    void TaskManager::set_on_agent_card_query(AgentCardCallback callback) 
    {
        _impl->_on_agent_card_query = std::move(callback);
    }

    AgentTask TaskManager::create_task(const std::string& context_id, const std::string& task_id) 
    {
        std::string actual_context_id = context_id.empty() ? generate_context_id() : context_id;
        std::string actual_task_id = task_id.empty() ? generate_task_id() : task_id;
        
        AgentTask task(actual_task_id, actual_context_id);
        task.set_status(TaskState::Submitted);
        
        // Store task
        _impl->_task_store->set_task(task);
        
        // Call callback
        if (_impl->_on_task_created)
            _impl->_on_task_created(task);
        return task;
    }

    AgentTask TaskManager::get_task(const std::string& task_id) 
    {
        auto task_opt = _impl->_task_store->get_task(task_id);
        if (!task_opt.has_value()) 
            throw A2AException("Task not found: " + task_id, ErrorCode::TaskNotFound); 
        // task_opt 的类型是 std::optional<AgentTask>，而这个函数的返回类型要求是 AgentTask
        // 必须将里面的AgentTask取出来返回就可以
        return *task_opt;
    }

    AgentTask TaskManager::cancel_task(const std::string& task_id) 
    {
        auto task_opt = _impl->_task_store->get_task(task_id);
        if (!task_opt.has_value()) 
            throw A2AException("Task not found: " + task_id, ErrorCode::TaskNotFound);

        AgentTask task = *task_opt;
        // Check if task can be cancelled
        // 检查任务当前是否处于终态（Terminal State）
        if (task.is_terminal()) 
            throw A2AException( "Task is in terminal state and cannot be cancelled", ErrorCode::TaskNotCancelable);
        
        // Update status
        _impl->_task_store->update_status(task_id, TaskState::Canceled);
        
        // Get updated task
        task = *_impl->_task_store->get_task(task_id);
        
        // Call callback
        if (_impl->_on_task_cancelled) 
            _impl->_on_task_cancelled(task);
        return task;
    }

    void TaskManager::update_status(const std::string& task_id, TaskState status, const AgentMessage* message) 
    {
        std::string msg_text;
        // 解引用取出 AgentMessage 对象，把它追加到该任务的历史消息记录中
        if (message) 
            _impl->_task_store->add_history_message(task_id, *message); 
        _impl->_task_store->update_status(task_id, status, msg_text);
        // Get updated task and call callback
        auto task_opt = _impl->_task_store->get_task(task_id);
        if (task_opt.has_value() && _impl->_on_task_updated) 
            _impl->_on_task_updated(*task_opt);
    }

    void TaskManager::return_artifact(const std::string& task_id, const Artifact& artifact) 
    {
        _impl->_task_store->add_artifact(task_id, artifact);
        // Get updated task and call callback
        auto task_opt = _impl->_task_store->get_task(task_id);
        if (task_opt.has_value() && _impl->_on_task_updated) 
            _impl->_on_task_updated(*task_opt);
    }

    A2AResponse TaskManager::send_message(const MessageSendParams& params) 
    {
        if (!_impl->_on_message_received)
            throw A2AException("OnMessageReceived callback not set", ErrorCode::InternalError);
        
        // Check if message has task ID
        // 如果没有 task_id：说明客户端发来的是一条全新的消息（还没关联具体任务），直接跳过这个 if 块，交给下面的用户回调去决定是直接回复，还是调用 create_task 新建一个任务。
        // 如果有 task_id：说明客户端想在某个已经存在的任务上继续发消息（比如多轮追问、补充材料）
        if (params.message().task_id().has_value()) 
        {
            // Update existing task
            const std::string& task_id = *params.message().task_id();
            auto task_opt = _impl->_task_store->get_task(task_id);
            if (!task_opt.has_value()) 
                throw A2AException("Task not found: " + task_id, ErrorCode::TaskNotFound);
            // Add message to history
            _impl->_task_store->add_history_message(task_id, params.message());
        }
        // Call user callback
        return _impl->_on_message_received(params);
    }
    // 只是一个“伪流式”的简化实现
    void TaskManager::send_message_streaming(const MessageSendParams& params, std::function<void(const std::string&)> callback) 
    {
        if (!_impl->_on_message_received)
            throw A2AException("OnMessageReceived callback not set", ErrorCode::InternalError);
        
        // For streaming, we would need to:
        // 1. Create or get task
        // 2. Call user callback
        // 3. Stream events as they occur
        // This is a simplified implementation
        auto response = _impl->_on_message_received(params);
        // Send response as event
        if (response.is_task())
            callback(response.as_task().to_json());
        else 
            callback(response.as_message().to_json());
    }

    AgentCard TaskManager::get_agent_card(const std::string& agent_url) 
    {
        if (!_impl->_on_agent_card_query) 
        {
            // Return default card
            return AgentCard::create()
                .with_name("Unknown Agent")
                .with_description("No description available")
                .with_url(agent_url)
                .with_version("1.0.0");
        }
        return _impl->_on_agent_card_query(agent_url);
    }

    std::shared_ptr<ITaskStore> TaskManager::get_task_store() const 
    {
        return _impl->_task_store;
    }
}