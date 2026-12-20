
#include "log.h"

#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

class CoutCapture
{
public:
    CoutCapture() : oldBuffer_(std::cout.rdbuf(buffer_.rdbuf())) {}

    ~CoutCapture()
    {
        std::cout.rdbuf(oldBuffer_);
    }

    std::string str() const
    {
        return buffer_.str();
    }

private:
    std::ostringstream buffer_;
    std::streambuf* oldBuffer_;
};

namespace
{
void writeMessages(Logger& logger, int threadId)
{
    constexpr int MESSAGES_PER_THREAD = 100;

    for (int j = 0; j < MESSAGES_PER_THREAD; ++j)
    {
        logger(INFO) << "thread-" << threadId << "-message-" << j;
    }
}

void createThreads(std::vector<std::thread>& threads,
                   Logger& logger,
                   int threadCount)
{
    for (int i = 0; i < threadCount; ++i)
    {
        threads.emplace_back([&logger, i]() { writeMessages(logger, i); });
    }
}

void joinThreads(std::vector<std::thread>& threads)
{
    for (auto& thread : threads)
    {
        thread.join();
    }
}

void assertMessagesExist(const std::string& output, int threadId)
{
    constexpr int MESSAGES_PER_THREAD = 100;

    std::size_t previousPosition = 0;

    for (int j = 0; j < MESSAGES_PER_THREAD; ++j)
    {
        const std::string message = "thread-" + std::to_string(threadId) +
                                    "-message-" + std::to_string(j);

        const std::size_t position = output.find(message);

        assert(position != std::string::npos);

        if (j > 0)
        {
            assert(position > previousPosition);
        }

        previousPosition = position + message.size();
    }
}
} // namespace

void testLogLevels()
{
    CoutCapture capture;

    auto logger = getLogger();

    logger(DEBUG) << "debug-test";
    logger(INFO) << "info-test";
    logger(WARNING) << "warning-test";
    logger(ERROR) << "error-test";

    const std::string output = capture.str();

    assert(output.find("DEBUG") != std::string::npos);
    assert(output.find("INFO") != std::string::npos);
    assert(output.find("WARNING") != std::string::npos);
    assert(output.find("ERROR") != std::string::npos);
}

void testCustomPrefix()
{
    CoutCapture capture;

    auto logger = getLogger("A B C");

    logger(INFO) << "prefix-test";

    const std::string output = capture.str();

    assert(output.find("ABC") != std::string::npos);
    assert(output.find("A B C") == std::string::npos);
}

void testPrefixLength()
{
    CoutCapture capture;

    auto logger = getLogger("ABCDEFGHIJKLMN");

    logger(INFO) << "prefix-length-test";

    const std::string output = capture.str();

    assert(output.find("ABCDEFGHIJ") != std::string::npos);
    assert(output.find("ABCDEFGHIJK") == std::string::npos);
}

void testMessageLength()
{
    CoutCapture capture;

    auto logger = getLogger();

    const std::string message(200, 'x');

    logger(INFO) << message;

    const std::string output = capture.str();

    assert(output.find(std::string(137, 'x') + "...") != std::string::npos);
}

void testNewlineNormalization()
{
    CoutCapture capture;

    auto logger = getLogger();

    logger(INFO) << "first\nsecond\rthird\tfourth";

    const std::string output = capture.str();

    assert(output.find("first second third fourth") != std::string::npos);
}

void testMoveConstructor()
{
    CoutCapture capture;

    {
        LogMessage first(INFO, "Move");
        first << "move-test";

        LogMessage second(std::move(first));
    }

    const std::string output = capture.str();

    const std::size_t firstPosition = output.find("move-test");

    assert(firstPosition != std::string::npos);
    assert(output.find("move-test", firstPosition + 1) == std::string::npos);
}

void testMultithreading()
{
    constexpr int THREAD_COUNT = 5;

    CoutCapture capture;

    auto logger = getLogger("Thread");

    std::vector<std::thread> threads;

    createThreads(threads, logger, THREAD_COUNT);

    joinThreads(threads);

    const std::string output = capture.str();

    for (int i = 0; i < THREAD_COUNT; ++i)
    {
        assertMessagesExist(output, i);
    }
}

int main()
{
    testLogLevels();
    testCustomPrefix();
    testPrefixLength();
    testMessageLength();
    testNewlineNormalization();
    testMoveConstructor();
    testMultithreading();

    std::cout << "All tests passed!" << std::endl;

    return 0;
}