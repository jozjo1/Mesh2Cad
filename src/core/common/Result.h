#pragma once

#include <string>
#include <variant>
#include <optional>

namespace m2c {

struct Error {
    enum class Code {
        FileNotFound,
        ImportFailed,
        InvalidMesh,
        SegmentationFailed,
        DetectionFailed,
        FittingFailed,
        BRepConstructionFailed,
        SewingFailed,
        ValidationFailed,
        ExportFailed,
        InvalidArgument,
        Cancelled,
        Unknown
    };

    Code code;
    std::string message;
    std::string detail;
};

template <typename T>
class Result {
public:
    static Result success(T value) { return Result{std::move(value)}; }
    static Result failure(Error error) { return Result{std::move(error)}; }

    bool isOk() const { return std::holds_alternative<T>(m_data); }
    bool isError() const { return !isOk(); }

    const T& value() const { return std::get<T>(m_data); }
    T& value() { return std::get<T>(m_data); }
    const Error& error() const { return std::get<Error>(m_data); }

private:
    explicit Result(T value) : m_data(std::move(value)) {}
    explicit Result(Error error) : m_data(std::move(error)) {}
    std::variant<T, Error> m_data;
};

template <>
class Result<void> {
public:
    static Result success() { return Result{true}; }
    static Result failure(Error error) { return Result{std::move(error)}; }

    bool isOk() const { return m_ok; }
    bool isError() const { return !m_ok; }
    const Error& error() const { return *m_error; }

private:
    explicit Result(bool) : m_ok(true) {}
    explicit Result(Error error) : m_ok(false), m_error(std::move(error)) {}
    bool m_ok = false;
    std::optional<Error> m_error;
};

} // namespace m2c
