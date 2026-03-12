#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <string>
#include <iostream>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <cstdarg>
#include <cstdio>
#include <vector>

/**
 * @brief 日志级别枚举
 */
enum class LogLevel {
    Trace,
    Debug,
    Info,
    Warning,
    Error
};

/**
 * @brief 线程安全的日志记录器
 * 
 * 提供统一的日志输出接口,支持多级别日志过滤和格式化输出
 */
class Logger {
public:
    /**
     * @brief 设置日志级别,低于此级别的日志将被过滤
     * @param level 最小日志级别
     */
    static void setLevel(LogLevel level) {
        std::lock_guard<std::mutex> lock(mutex_);
        min_level_ = level;
    }

    /**
     * @brief 记录日志 (格式化版本)
     * @param level 日志级别
     * @param format 格式化字符串
     * @param ... 可变参数
     */
    static void log(LogLevel level, const char* format, ...) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (level < min_level_) {
            return;
        }

        // 格式化消息
        va_list args;
        va_start(args, format);
        
        // 先计算需要的缓冲区大小
        va_list args_copy;
        va_copy(args_copy, args);
        int size = vsnprintf(nullptr, 0, format, args_copy);
        va_end(args_copy);
        
        if (size < 0) {
            va_end(args);
            return;
        }
        
        // 分配缓冲区并格式化
        std::vector<char> buffer(size + 1);
        vsnprintf(buffer.data(), buffer.size(), format, args);
        va_end(args);
        
        // 获取当前时间
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;

        std::stringstream ss;
        ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
        ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
        
        const char* level_str = "";
        switch (level) {
            case LogLevel::Trace:   level_str = "[T]"; break;
            case LogLevel::Debug:   level_str = "[D]"; break;
            case LogLevel::Info:    level_str = "[I]"; break;
            case LogLevel::Warning: level_str = "[W]"; break;
            case LogLevel::Error:   level_str = "[E]"; break;
        }

        std::cout << ss.str() << " " << level_str << " " 
                  << buffer.data() << std::endl;
    }

private:
    static LogLevel min_level_;
    static std::mutex mutex_;
};

// 静态成员初始化
inline LogLevel Logger::min_level_ = LogLevel::Debug;
inline std::mutex Logger::mutex_;

// 便捷日志宏 (支持 printf 格式化)
#define LOG_T(fmt, ...) Logger::log(LogLevel::Trace, fmt, ##__VA_ARGS__)
#define LOG_D(fmt, ...) Logger::log(LogLevel::Debug, fmt, ##__VA_ARGS__)
#define LOG_I(fmt, ...) Logger::log(LogLevel::Info, fmt, ##__VA_ARGS__)
#define LOG_W(fmt, ...) Logger::log(LogLevel::Warning, fmt, ##__VA_ARGS__)
#define LOG_E(fmt, ...) Logger::log(LogLevel::Error, fmt, ##__VA_ARGS__)

#endif // LOGGER_HPP
