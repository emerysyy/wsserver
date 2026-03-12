#include "WebSocketConnection.hpp"
#include "Logger.hpp"
#include <websocketpp/server.hpp>
#include <websocketpp/config/asio_no_tls.hpp>
#include <cstring>

// WebSocket++ 类型别名
using WsServer = websocketpp::server<websocketpp::config::asio>;
using WsConnectionHandle = websocketpp::connection_hdl;

//------------------------------------------------------------------------------
// WebSocketConnection::Impl (Pimpl 实现类)
//------------------------------------------------------------------------------

class WebSocketConnection::Impl {
public:
    Impl(WsServer* server, WsConnectionHandle handle)
        : server_(server)
        , handle_(handle) {
    }
    
    WsServer* server_;
    WsConnectionHandle handle_;
};

//------------------------------------------------------------------------------
// 构造与析构
//------------------------------------------------------------------------------

WebSocketConnection::WebSocketConnection(ConnectionId id, void* server, void* handle)
    : id_(id)
    , impl_(std::make_unique<Impl>(
          static_cast<WsServer*>(server),
          *static_cast<WsConnectionHandle*>(handle)))
    , is_connected_(false) {
    LOG_T("WebSocketConnection init, id=%llu", id_);
}

WebSocketConnection::~WebSocketConnection() {
    LOG_T("WebSocketConnection deinit, id=%llu", id_);
    
    if (isConnected()) {
        close();
    }
}

//------------------------------------------------------------------------------
// 移动语义
//------------------------------------------------------------------------------

WebSocketConnection::WebSocketConnection(WebSocketConnection&& other) noexcept
    : id_(other.id_)
    , impl_(std::move(other.impl_))
    , is_connected_(other.is_connected_.load()) {
    other.is_connected_ = false;
}

WebSocketConnection& WebSocketConnection::operator=(WebSocketConnection&& other) noexcept {
    if (this != &other) {
        id_ = other.id_;
        impl_ = std::move(other.impl_);
        is_connected_ = other.is_connected_.load();
        
        other.is_connected_ = false;
    }
    return *this;
}

//------------------------------------------------------------------------------
// 公开接口
//------------------------------------------------------------------------------

std::string WebSocketConnection::getClientAddress() const {
    if (!impl_ || !impl_->server_) {
        return "Unknown";
    }
    
    try {
        auto connection = impl_->server_->get_con_from_hdl(impl_->handle_);
        std::string endpoint = connection->get_remote_endpoint();
        size_t pos = endpoint.rfind(':');
        if (pos != std::string::npos) {
            return endpoint.substr(0, pos);
        }
        return endpoint;
    } catch (const std::exception& e) {
        LOG_E("Failed to get client address: %s", e.what());
        return "Unknown";
    }
}

uint16_t WebSocketConnection::getClientPort() const {
    if (!impl_ || !impl_->server_) {
        return 0;
    }
    
    try {
        auto connection = impl_->server_->get_con_from_hdl(impl_->handle_);
        std::string endpoint = connection->get_remote_endpoint();
        size_t pos = endpoint.rfind(':');
        if (pos != std::string::npos) {
            return static_cast<uint16_t>(std::stoi(endpoint.substr(pos + 1)));
        }
        return 0;
    } catch (const std::exception& e) {
        LOG_E("Failed to get client port: %s", e.what());
        return 0;
    }
}

void WebSocketConnection::send(const std::string& message) {
    if (!isConnected() || !impl_ || !impl_->server_) {
        LOG_W("Cannot send message: connection not ready, id=%llu", id_);
        return;
    }
    
    try {
        impl_->server_->send(impl_->handle_, message, websocketpp::frame::opcode::text);
    } catch (const std::exception& e) {
        LOG_E("Failed to send message: %s", e.what());
    }
}

void WebSocketConnection::sendBinary(const std::vector<uint8_t>& data) {
    if (!isConnected() || !impl_ || !impl_->server_) {
        LOG_W("Cannot send binary: connection not ready, id=%llu", id_);
        return;
    }
    
    try {
        impl_->server_->send(impl_->handle_, data.data(), data.size(), websocketpp::frame::opcode::binary);
    } catch (const std::exception& e) {
        LOG_E("Failed to send binary: %s", e.what());
    }
}

void WebSocketConnection::close() {
    if (!isConnected()) {
        return;
    }
    
    is_connected_ = false;
    
    if (impl_ && impl_->server_) {
        try {
            impl_->server_->close(impl_->handle_, websocketpp::close::status::normal, "Closing");
        } catch (const std::exception& e) {
            LOG_E("Failed to close connection: %s", e.what());
        }
    }
}
