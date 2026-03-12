#include "WebSocketServer.hpp"
#include "WebSocketConnection.hpp"
#include "Logger.hpp"
#include <iostream>
#include <csignal>
#include <cstdlib>
#include <thread>
#include <chrono>

namespace {
    std::atomic<bool> g_running{true};
    WebSocketServer* g_server = nullptr;
}

void signalHandler(int signum) {
    LOG_I("Received signal %d, shutting down...", signum);
    g_running = false;
    
    if (g_server) {
        g_server->stop();
    }
}

int main(int /*argc*/, char* /*argv*/[]) {
    Logger::setLevel(LogLevel::Debug);
    
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    LOG_I("WebSocket Server starting...");
    
    try {
        WebSocketServer server("127.0.0.1", 65530);
        g_server = &server;
        
        server
            .onConnection([](std::shared_ptr<WebSocketConnection> conn) {
                LOG_I("Client connected: %s:%d", 
                      conn->getClientAddress().c_str(), conn->getClientPort());
            })
            .onMessage([](std::shared_ptr<WebSocketConnection> conn, const std::string& message) {
                LOG_T("Received: %s", message.c_str());
                conn->send(message);  // Echo
            })
            .onBinary([](std::shared_ptr<WebSocketConnection> conn, const std::vector<uint8_t>& data) {
                LOG_T("Received binary: %zu bytes", data.size());
                conn->sendBinary(data);  // Echo
            })
            .onClose([](std::shared_ptr<WebSocketConnection> conn) {
                LOG_I("Client disconnected: %s:%d",
                      conn->getClientAddress().c_str(), conn->getClientPort());
            });
        
        server.start();
        
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        LOG_I("Server stopped gracefully");
        
    } catch (const std::exception& e) {
        LOG_E("Server error: %s", e.what());
        return 1;
    }
    
    return 0;
}
