#pragma once

#include <functional>
#include <string>

namespace m2c {

class ProgressReporter {
public:
    using Callback = std::function<void(float fraction, const std::string& message)>;

    ProgressReporter() = default;
    explicit ProgressReporter(Callback cb) : m_callback(std::move(cb)) {}

    void report(float fraction, const std::string& message = "") {
        if (m_callback) {
            m_callback(fraction, message);
        }
    }

    void setCallback(Callback cb) { m_callback = std::move(cb); }

private:
    Callback m_callback;
};

} // namespace m2c
