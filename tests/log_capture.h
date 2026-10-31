#pragma once
#include <gtest/gtest.h>
#include <sstream>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/ostream_sink.h>

// Mix-in for test fixtures that need to inspect spdlog output.
// Usage: inherit alongside ::testing::Test, call log_capture() to get the buffer.
class LogCapture {
protected:
    std::ostringstream log_buf_;

    void SetUp() {
        auto sink = std::make_shared<spdlog::sinks::ostream_sink_mt>(log_buf_);
        auto logger = std::make_shared<spdlog::logger>("test", sink);
        logger->set_level(spdlog::level::trace);
        logger->set_pattern("%l %v");
        spdlog::set_default_logger(logger);
    }

    void TearDown() {
        spdlog::set_default_logger(spdlog::default_logger());
    }

    std::string log_output() const { return log_buf_.str(); }
};
