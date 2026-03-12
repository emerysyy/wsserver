#ifndef WEBSOCKET_CONNECTION_HPP
#define WEBSOCKET_CONNECTION_HPP

#include <memory>
#include <string>
#include <vector>
#include <cstdint>
#include <atomic>

/**
 * @brief WebSocket 连接封装类
 * 
 * 提供消息收发、状态管理、客户端信息查询等接口
 * 使用 std::shared_ptr 管理生命周期,确保线程安全
 */
class WebSocketConnection : public std::enable_shared_from_this<WebSocketConnection> {
public:
    using ConnectionId = uint64_t;

    /**
     * @brief 析构函数
     */
    ~WebSocketConnection();

    // 禁用拷贝与赋值
    WebSocketConnection(const WebSocketConnection&) = delete;
    WebSocketConnection& operator=(const WebSocketConnection&) = delete;

    // 允许移动
    WebSocketConnection(WebSocketConnection&&) noexcept;
    WebSocketConnection& operator=(WebSocketConnection&&) noexcept;

    /**
     * @brief 获取连接唯一标识符
     * @return 连接 ID
     */
    ConnectionId getId() const noexcept { return id_; }

    /**
     * @brief 获取客户端 IP 地址
     * @return IP 地址字符串 (如 "127.0.0.1")
     */
    std::string getClientAddress() const;

    /**
     * @brief 获取客户端端口
     * @return 端口号 (失败返回 0)
     */
    uint16_t getClientPort() const;

    /**
     * @brief 发送文本消息
     * @param message 文本消息内容
     */
    void send(const std::string& message);

    /**
     * @brief 发送二进制消息
     * @param data 二进制数据
     */
    void sendBinary(const std::vector<uint8_t>& data);

    /**
     * @brief 关闭连接
     */
    void close();

    /**
     * @brief 检查连接是否有效
     * @return true 表示连接有效
     */
    bool isConnected() const noexcept { return is_connected_.load(); }

    /**
     * @brief 设置连接状态 (内部使用)
     * @param connected 连接状态
     */
    void setConnected(bool connected) { is_connected_.store(connected); }

private:
    friend class WebSocketServer;

    // Pimpl 实现类 (隐藏 WebSocket++ 类型)
    class Impl;
    
    /**
     * @brief 私有构造函数 (仅 WebSocketServer 可创建)
     */
    WebSocketConnection(ConnectionId id, void* server, void* handle);

    ConnectionId id_;                    ///< 连接唯一 ID
    std::unique_ptr<Impl> impl_;         ///< Pimpl 实现指针
    std::atomic<bool> is_connected_{false}; ///< 连接状态
};

#endif // WEBSOCKET_CONNECTION_HPP
