#include "Logger.h"
#include <spdlog/sinks/callback_sink.h>

namespace m2c {

std::shared_ptr<spdlog::logger> Logger::s_logger;
Logger::LogCallback Logger::s_callback;

void Logger::init(const std::string& logFilePath) {
    std::vector<spdlog::sink_ptr> sinks;

    // Console sink
    auto consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    consoleSink->set_level(spdlog::level::debug);
    sinks.push_back(consoleSink);

    // File sink (optional)
    if (!logFilePath.empty()) {
        auto fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFilePath, true);
        fileSink->set_level(spdlog::level::trace);
        sinks.push_back(fileSink);
    }

    // Callback sink for GUI integration
    auto callbackSink = std::make_shared<spdlog::sinks::callback_sink_mt>(
        [](const spdlog::details::log_msg& msg) {
            if (s_callback) {
                s_callback(msg.level, std::string(msg.payload.data(), msg.payload.size()));
            }
        }
    );
    callbackSink->set_level(spdlog::level::trace);
    sinks.push_back(callbackSink);

    s_logger = std::make_shared<spdlog::logger>("mesh2cad", sinks.begin(), sinks.end());
    s_logger->set_level(spdlog::level::trace);
    s_logger->set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");

    spdlog::set_default_logger(s_logger);
}

std::shared_ptr<spdlog::logger> Logger::get() {
    if (!s_logger) {
        init();
    }
    return s_logger;
}

void Logger::setCallback(LogCallback cb) {
    s_callback = std::move(cb);
}

} // namespace m2c
