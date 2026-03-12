#include "WebSocketServer.hpp"
#include "WebSocketConnection.hpp"
#include "Logger.hpp"
#include <websocketpp/server.hpp>
#include <websocketpp/config/asio_no_tls.hpp>
#include <unordered_map>
#include <mutex>
#include <thread>
#include <memory>

// WebSocket++ 类型别名
using WsServer = websocketpp::server<websocketpp::config::asio>;
using WsConnectionHandle = websocketpp::connection_hdl;

//------------------------------------------------------------------------------
// WebSocketServer::Impl (Pimpl 实现类)
//------------------------------------------------------------------------------

class WebSocketServer::Impl {
public:
    Impl(WebSocketServer* owner, const std::string& host, uint16_t port)
        : owner_(owner)
        , host_(host)
        , port_(port)
        , next_connection_id_(1) {
        
        // 初始化 WebSocket++ 服务器
        server_.init_asio();
        
        // 设置日志级别 (关闭 WebSocket++ 自身日志)
        server_.clear_access_channels(websocketpp::log::alevel::all);
        server_.clear_error_channels(websocketpp::log::elevel::all);
        
        // 设置事件回调
        server_.set_open_handler([this](WsConnectionHandle hdl) {
            onOpen(hdl);
        });
        
        server_.set_close_handler([this](WsConnectionHandle hdl) {
            onClose(hdl);
        });
        
        server_.set_message_handler([this](WsConnectionHandle hdl, WsServer::message_ptr msg) {
            onMessage(hdl, msg);
        });
    }
    
    ~Impl() {
        stop();
    }
    
    void start() {
        try {
            // 监听端口
            server_.listen(host_, std::to_string(port_));
            
            // 开始接受连接
            server_.start_accept();
            
            // 在独立线程运行 I/O 循环
            io_thread_ = std::thread([this]() {
                try {
                    server_.run();
                } catch (const std::exception& e) {
                    LOG_E("IO thread error: %s", e.what());
                }
            });
            
            is_running_ = true;
            LOG_I("Server started at ws://%s:%d", host_.c_str(), port_);
            
        } catch (const std::exception& e) {
            throw WebSocketError("Failed to start server: " + std::string(e.what()));
        }
    }
    
    void stop() {
        if (!is_running_) {
            return;
        }
        
        is_running_ = false;
        
        try {
            // 停止接受新连接
            server_.stop_listening();
            
            // 关闭所有现有连接
            {
                std::lock_guard<std::mutex> lock(connections_mutex_);
                for (auto& pair : connections_) {
                    try {
                        auto& conn = pair.second;
                        if (conn && conn->isConnected()) {
                            conn->setConnected(false);
                            server_.close(
                                pair.first.handle,
                                websocketpp::close::status::going_away,
                                "Server shutdown"
                            );
                        }
                    } catch (...) {
                        // 忽略关闭错误
                    }
                }
                connections_.clear();
            }
            
            // 停止 I/O 循环
            server_.stop();
            
            // 等待 I/O 线程结束
            if (io_thread_.joinable()) {
                io_thread_.join();
            }
            
            LOG_I("Server stopped");
            
        } catch (const std::exception& e) {
            LOG_E("Error during shutdown: %s", e.what());
        }
    }
    
    bool isRunning() const noexcept {
        return is_running_;
    }

private:
    // 连接句柄包装器 (用于 unordered_map key)
    struct ConnectionHandleWrapper {
        WsConnectionHandle handle;
        
        ConnectionHandleWrapper(WsConnectionHandle h) : handle(h) {}
        
        bool operator==(const ConnectionHandleWrapper& other) const {
            return handle.lock() == other.handle.lock();
        }
    };
    
    // 连接句柄哈希
    struct ConnectionHandleHash {
        size_t operator()(const ConnectionHandleWrapper& wrapper) const {
            return reinterpret_cast<size_t>(wrapper.handle.lock().get());
        }
    };
    
    void onOpen(WsConnectionHandle hdl) {
        std::lock_guard<std::mutex> lock(connections_mutex_);
        
        // 创建连接对象
        auto id = next_connection_id_++;
        
        auto connection = std::shared_ptr<WebSocketConnection>(
            new WebSocketConnection(id, &server_, &hdl)
        );
        
        connections_[ConnectionHandleWrapper(hdl)] = connection;
        
        // 设置为已连接
        connection->setConnected(true);
        
        // 触发连接回调
        if (owner_->on_connection_) {
            owner_->on_connection_(connection);
        }
        
        auto addr = connection->getClientAddress();
        auto port = connection->getClientPort();
        LOG_I("New connection from %s:%d", addr.c_str(), port);
    }
    
    void onClose(WsConnectionHandle hdl) {
        std::lock_guard<std::mutex> lock(connections_mutex_);
        
        auto it = connections_.find(ConnectionHandleWrapper(hdl));
        if (it != connections_.end()) {
            auto& conn = it->second;
            if (conn) {
                // 先获取客户端信息，再设置连接状态
                auto addr = conn->getClientAddress();
                auto port = conn->getClientPort();
                
                conn->setConnected(false);
                
                // 触发关闭回调
                if (owner_->on_close_) {
                    owner_->on_close_(conn);
                }
                
                LOG_I("Connection closed: %s:%d", addr.c_str(), port);
            }
            connections_.erase(it);
        }
    }
    
    void onMessage(WsConnectionHandle hdl, WsServer::message_ptr msg) {
        std::lock_guard<std::mutex> lock(connections_mutex_);
        
        auto it = connections_.find(ConnectionHandleWrapper(hdl));
        if (it != connections_.end()) {
            auto& conn = it->second;
            if (conn) {
                if (msg->get_opcode() == websocketpp::frame::opcode::text) {
                    if (owner_->on_message_) {
                        owner_->on_message_(conn, msg->get_payload());
                    }
                } else if (msg->get_opcode() == websocketpp::frame::opcode::binary) {
                    if (owner_->on_binary_) {
                        const auto& payload = msg->get_payload();
                        std::vector<uint8_t> data(payload.begin(), payload.end());
                        owner_->on_binary_(conn, data);
                    }
                }
            }
        }
    }
    
    WebSocketServer* owner_;
    WsServer server_;
    std::string host_;
    uint16_t port_;
    std::atomic<bool> is_running_{false};
    std::thread io_thread_;
    
    std::mutex connections_mutex_;
    std::unordered_map<ConnectionHandleWrapper, 
                       std::shared_ptr<WebSocketConnection>,
                       ConnectionHandleHash> connections_;
    uint64_t next_connection_id_;
};

//------------------------------------------------------------------------------
// WebSocketServer 公开接口
//------------------------------------------------------------------------------

WebSocketServer::WebSocketServer(const std::string& host, uint16_t port)
    : impl_(std::make_unique<Impl>(this, host, port))
    , host_(host)
    , port_(port) {
}

WebSocketServer::~WebSocketServer() {
    stop();
}

void WebSocketServer::start() {
    if (is_running_) {
        throw WebSocketError("Server is already running");
    }
    
    impl_->start();
    is_running_ = true;
}

void WebSocketServer::stop() {
    if (!is_running_) {
        return;
    }
    
    impl_->stop();
    is_running_ = false;
}

bool WebSocketServer::isRunning() const noexcept {
    return is_running_;
}
