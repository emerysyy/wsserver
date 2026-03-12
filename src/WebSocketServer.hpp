#ifndef WEBSOCKET_SERVER_HPP
#define WEBSOCKET_SERVER_HPP

#include <string>
#include <memory>
#include <atomic>
#include <cstdint>
#include <functional>

// 前向声明
class WebSocketConnection;

/**
 * @brief WebSocket 服务器异常
 */
class WebSocketError : public std::runtime_error {
public:
    explicit WebSocketError(const std::string& message)
        : std::runtime_error(message) {}
};

/**
 * @brief WebSocket 服务器回调类型定义
 */
using ConnectionCallback = std::function<void(std::shared_ptr<WebSocketConnection>)>;
using MessageCallback = std::function<void(std::shared_ptr<WebSocketConnection>, const std::string&)>;
using BinaryCallback = std::function<void(std::shared_ptr<WebSocketConnection>, const std::vector<uint8_t>&)>;

/**
 * @brief WebSocket 服务器核心类
 * 
 * 提供 WebSocket 服务器启动、停止、连接管理等核心功能
 * 使用 Pimpl 惯用法隐藏 WebSocket++ 实现细节
 */
class WebSocketServer {
public:
    /**
     * @brief 构造函数
     * @param host 绑定的主机地址 (默认 "127.0.0.1")
     * @param port 监听端口 (默认 65530)
     */
    explicit WebSocketServer(const std::string& host = "127.0.0.1", uint16_t port = 65530);
    
    /**
     * @brief 析构函数,自动停止服务器
     */
    ~WebSocketServer();
    
    // 禁用拷贝与赋值
    WebSocketServer(const WebSocketServer&) = delete;
    WebSocketServer& operator=(const WebSocketServer&) = delete;
    
    /**
     * @brief 设置连接建立回调
     * @param callback 回调函数
     * @return 自身引用 (支持链式调用)
     */
    WebSocketServer& onConnection(ConnectionCallback callback) {
        on_connection_ = std::move(callback);
        return *this;
    }
    
    /**
     * @brief 设置文本消息回调
     * @param callback 回调函数
     * @return 自身引用 (支持链式调用)
     */
    WebSocketServer& onMessage(MessageCallback callback) {
        on_message_ = std::move(callback);
        return *this;
    }
    
    /**
     * @brief 设置二进制消息回调
     * @param callback 回调函数
     * @return 自身引用 (支持链式调用)
     */
    WebSocketServer& onBinary(BinaryCallback callback) {
        on_binary_ = std::move(callback);
        return *this;
    }
    
    /**
     * @brief 设置连接关闭回调
     * @param callback 回调函数
     * @return 自身引用 (支持链式调用)
     */
    WebSocketServer& onClose(ConnectionCallback callback) {
        on_close_ = std::move(callback);
        return *this;
    }
    
    /**
     * @brief 启动 WebSocket 服务器
     * @throws WebSocketError 启动失败时抛出
     */
    void start();
    
    /**
     * @brief 停止 WebSocket 服务器
     */
    void stop();
    
    /**
     * @brief 检查服务器是否正在运行
     * @return true 表示正在运行
     */
    bool isRunning() const noexcept;
    
    /**
     * @brief 获取监听端口
     * @return 端口号
     */
    uint16_t getPort() const noexcept { return port_; }
    
    /**
     * @brief 获取绑定主机
     * @return 主机地址
     */
    const std::string& getHost() const noexcept { return host_; }

private:
    friend class WebSocketConnection;
    
    // Pimpl 实现类
    class Impl;
    std::unique_ptr<Impl> impl_;
    
    std::string host_;
    uint16_t port_;
    std::atomic<bool> is_running_{false};
    
    // 回调函数
    ConnectionCallback on_connection_;
    MessageCallback on_message_;
    BinaryCallback on_binary_;
    ConnectionCallback on_close_;
};

#endif // WEBSOCKET_SERVER_HPP
