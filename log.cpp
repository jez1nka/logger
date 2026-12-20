
#include "log.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <thread>

namespace
{

constexpr std::size_t MAX_PREFIX_LENGTH = 10;
constexpr std::size_t MAX_MESSAGE_LENGTH = 140;

std::mutex outputMutex;

const char* levelToString(LogLevel level)
{
    switch (level)
    {
    case DEBUG:
        return "DEBUG";
    case INFO:
        return "INFO";
    case WARNING:
        return "WARNING";
    case ERROR:
        return "ERROR";
    default:
        return "INFO";
    }
}

std::size_t utf8CharLength(const std::string& text, std::size_t pos)
{
    unsigned char ch = static_cast<unsigned char>(text[pos]);

    std::size_t length = 1;

    if ((ch & 0xE0) == 0xC0)
        length = 2;
    else if ((ch & 0xF0) == 0xE0)
        length = 3;
    else if ((ch & 0xF8) == 0xF0)
        length = 4;
    else
        return 1;

    if (pos + length > text.size())
        return 1;

    for (std::size_t i = 1; i < length; ++i)
    {
        unsigned char next = static_cast<unsigned char>(text[pos + i]);

        if ((next & 0xC0) != 0x80)
            return 1;
    }

    return length;
}

std::string sanitizePrefix(const std::string& prefix)
{
    std::string result;

    for (std::size_t i = 0; i < prefix.size();)
    {
        const unsigned char ch = static_cast<unsigned char>(prefix[i]);
        const std::size_t length = utf8CharLength(prefix, i);

        if (ch == ' ' || ch == '\t' || ch < 32 || ch == 127)
        {
            ++i;
            continue;
        }

        if (result.size() + length > MAX_PREFIX_LENGTH)
            break;

        result.append(prefix, i, length);
        i += length;
    }

    return result;
}

std::string sanitizeMessage(const std::string& message)
{
    std::string result;

    for (std::size_t i = 0; i < message.size();)
    {
        unsigned char ch = static_cast<unsigned char>(message[i]);
        std::size_t length = utf8CharLength(message, i);

        if (ch == '\n' || ch == '\r' || ch == '\t')
        {
            result += ' ';
            ++i;
            continue;
        }

        if (ch < 32 || ch == 127)
        {
            ++i;
            continue;
        }

        result.append(message, i, length);
        i += length;
    }

    if (result.size() > MAX_MESSAGE_LENGTH)
    {
        std::size_t limit = MAX_MESSAGE_LENGTH - 3;

        while (limit > 0 &&
               (static_cast<unsigned char>(result[limit]) & 0xC0) == 0x80)
        {
            --limit;
        }

        result.resize(limit);
        result += "...";
    }

    return result;
}

} // namespace

LogMessage::LogMessage(LogLevel level, std::string prefix)
    : level_(level), prefix_(sanitizePrefix(prefix))
{
}

LogMessage::LogMessage(LogMessage&& other) noexcept
    : level_(other.level_), prefix_(std::move(other.prefix_)),
      stream_(std::move(other.stream_)), active_(other.active_)
{

    other.active_ = false;
}

LogMessage::~LogMessage()
{
    if (!active_)
    {
        return;
    }

    try
    {
        const std::string message = sanitizeMessage(stream_.str());

        const auto now = std::chrono::system_clock::now();

        const std::time_t time = std::chrono::system_clock::to_time_t(now);

        std::ostringstream threadId;
        threadId << std::this_thread::get_id();

        std::lock_guard<std::mutex> lock(outputMutex);

        std::tm localTime{};

        const std::tm* timeInfo = std::localtime(&time);

        if (timeInfo != nullptr)
        {
            localTime = *timeInfo;
        }

        std::cout << std::put_time(&localTime, "%d.%m.%Y %H:%M:%S") << "; "
                  << levelToString(level_) << "; ";

        if (!prefix_.empty())
        {
            std::cout << prefix_;
        }

        std::cout << "(" << threadId.str() << "): " << message << '\n';
    }
    catch (...)
    {
    }
}

LogMessage& LogMessage::operator<<(std::ostream& (*manip)(std::ostream&))
{
    manip(stream_);
    return *this;
}

Logger::Logger(std::string prefix) : prefix_(sanitizePrefix(prefix)) {}

LogMessage Logger::operator()(LogLevel level) const
{
    return LogMessage(level, prefix_);
}

Logger getLogger()
{
    return Logger{};
}

Logger getLogger(std::string prefix)
{
    return Logger{std::move(prefix)};
}