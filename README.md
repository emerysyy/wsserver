# C++ WebSocket Server

基于 WebSocket++ 的轻量级 WebSocket 服务器实现，提供纯粹的 WebSocket 原始通信能力。

## 特性

- ✅ 纯 C++17 实现，无运行时依赖
- ✅ 基于 WebSocket++ (Header-only)
- ✅ 线程安全设计
- ✅ RAII 资源管理
- ✅ 跨平台支持 (macOS/Linux)
- ✅ 支持文本和二进制消息

## 构建要求

- CMake 3.15+
- C++17 编译器 (GCC 7+, Clang 5+, MSVC 2017+)

## 重要说明

### ASIO_STANDALONE 宏

本项目使用独立版 ASIO 库（Standalone ASIO），而非 Boost.ASIO。**必须在编译时定义 `ASIO_STANDALONE` 宏**，否则会出现编译错误。

**为什么需要这个宏？**

WebSocket++ 底层依赖 ASIO 库，而 ASIO 有两个版本：
- **Boost.ASIO**: 需要 Boost 库支持，命名空间为 `boost::asio`
- **Standalone ASIO**: 独立版本，无需 Boost，命名空间为 `asio`

本项目使用 Standalone ASIO，通过定义 `ASIO_STANDALONE` 宏告诉编译器使用独立版本，避免对 Boost 库的依赖。

**CMake 配置**

项目已在 `CMakeLists.txt` 中自动定义：

```cmake
add_definitions(-DASIO_STANDALONE)
```

**其他构建系统**

如果使用其他构建系统或 IDE，需要手动添加编译定义：

- **GCC/Clang**: `-DASIO_STANDALONE`
- **MSVC**: `/DASIO_STANDALONE`
- **Xcode**: 在 Build Settings → Preprocessor Macros 中添加 `ASIO_STANDALONE`

**注意事项**

1. 所有使用 WebSocket++ 或 ASIO 的源文件编译时都必须定义此宏
2. 如果忘记定义，会出现 `boost::asio` 相关的命名空间错误
3. 本项目已将 standalone ASIO 包含在 `third_party/asio/` 目录中

## 快速开始

### 1. 构建项目

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### 2. 运行服务器

```bash
./wsserver
```

服务器默认监听 `ws://127.0.0.1:65530`，接收消息并原样回显（Echo Server）。

## 项目结构

```
wsserver/
├── src/                      # 源代码
│   ├── WebSocketServer.hpp   # 服务器类
│   ├── WebSocketServer.cpp
│   ├── WebSocketConnection.hpp  # 连接封装
│   ├── WebSocketConnection.cpp
│   ├── Logger.hpp            # 日志工具
│   └── main.cpp              # 示例程序
├── third_party/              # 第三方库
│   ├── websocketpp/
│   ├── nlohmann/
│   └── asio/
├── CMakeLists.txt
└── README.md
```

## 使用示例

```cpp
#include "WebSocketServer.hpp"
#include "WebSocketConnection.hpp"

int main() {
    WebSocketServer server("127.0.0.1", 65530);
    
    server
        .onConnection([](std::shared_ptr<WebSocketConnection> conn) {
            std::cout << "Client connected: " << conn->getClientAddress() << std::endl;
        })
        .onMessage([](std::shared_ptr<WebSocketConnection> conn, const std::string& message) {
            std::cout << "Received: " << message << std::endl;
            conn->send(message);  // Echo
        })
        .onBinary([](std::shared_ptr<WebSocketConnection> conn, const std::vector<uint8_t>& data) {
            conn->sendBinary(data);  // Echo
        })
        .onClose([](std::shared_ptr<WebSocketConnection> conn) {
            std::cout << "Client disconnected" << std::endl;
        });
    
    server.start();
    
    // 主线程等待退出信号
    while (running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    return 0;
}
```

## 性能与限制

### 连接数限制

服务器最大并发连接数取决于：

1. **系统限制**: 文件描述符上限 (macOS: 65,536/进程)
2. **内存限制**: 约 10KB/连接 (10万连接 ≈ 1GB)
3. **性能瓶颈**: 单线程 I/O 循环

**推荐配置**:
- **保守估计**: 10,000 - 20,000 并发连接
- **理论上限**: 65,536 (受 macOS 进程文件描述符限制)

### 性能优化建议

1. 调整系统文件描述符限制
2. 监控内存使用
3. 高并发场景考虑多线程 I/O 循环

---

## 许可证

MIT License
