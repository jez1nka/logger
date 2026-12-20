
#pragma once

#include <ostream>
#include <sstream>
#include <string>
#include <utility>

enum LogLevel
{
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

class LogMessage
{
public:
    LogMessage(LogLevel level, std::string prefix);

    LogMessage(const LogMessage&) = delete;
    LogMessage& operator=(const LogMessage&) = delete;

    LogMessage(LogMessage&& other) noexcept;

    ~LogMessage();

    template <typename T> LogMessage& operator<<(T&& value)
    {
        stream_ << std::forward<T>(value);
        return *this;
    }

    LogMessage& operator<<(std::ostream& (*manip)(std::ostream&));

private:
    LogLevel level_;
    std::string prefix_;
    std::ostringstream stream_;
    bool active_ = true;
};

class Logger
{
public:
    explicit Logger(std::string prefix = "");

    LogMessage operator()(LogLevel level) const;

    template <typename T> LogMessage operator<<(T&& value) const
    {
        LogMessage message(INFO, prefix_);
        message << std::forward<T>(value);
        return message;
    }

private:
    std::string prefix_;
};

Logger getLogger();
Logger getLogger(std::string prefix);