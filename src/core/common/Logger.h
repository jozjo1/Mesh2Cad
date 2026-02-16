#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/callback_sink.h>
#include <functional>
#include <memory>
#include <string>

namespace m2c {

class Logger {
public:
    using LogCallback = std::function<void(spdlog::level::level_enum, const std::string&)>;

    static void init(const std::string& logFilePath = "");
    static std::shared_ptr<spdlog::logger> get();
    static void setCallback(LogCallback cb);

private:
    static std::shared_ptr<spdlog::logger> s_logger;
    static LogCallback s_callback;
};

#define M2C_LOG_TRACE(...) ::m2c::Logger::get()->trace(__VA_ARGS__)
#define M2C_LOG_DEBUG(...) ::m2c::Logger::get()->debug(__VA_ARGS__)
#define M2C_LOG_INFO(...)  ::m2c::Logger::get()->info(__VA_ARGS__)
#define M2C_LOG_WARN(...)  ::m2c::Logger::get()->warn(__VA_ARGS__)
#define M2C_LOG_ERROR(...) ::m2c::Logger::get()->error(__VA_ARGS__)

} // namespace m2c
