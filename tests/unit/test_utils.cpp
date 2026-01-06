#include <gtest/gtest.h>
#include "cuFEM/Timer.hpp"
#include "cuFEM/Logger.hpp"
#include <thread>
#include <chrono>

using namespace cuFEM;

// ============================================================================
// Timer Tests
// ============================================================================

class TimerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Reset any state
    }

    void TearDown() override {
        // Cleanup
    }
};

// Test: Basic CPU timer functionality
TEST_F(TimerTest, CPUTimerBasic) {
    Timer timer(ExecutionSpace::CPU, "TestTimer");

    EXPECT_FALSE(timer.isRunning());
    EXPECT_EQ(timer.name(), "TestTimer");

    timer.start();
    EXPECT_TRUE(timer.isRunning());

    // Sleep for approximately 100ms
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    timer.stop();
    EXPECT_FALSE(timer.isRunning());

    // Check elapsed time is reasonable (within 50ms tolerance)
    Real elapsed = timer.elapsed();
    EXPECT_GT(elapsed, 0.05);  // At least 50ms
    EXPECT_LT(elapsed, 0.20);  // Less than 200ms

    // Test milliseconds conversion
    Real elapsed_ms = timer.elapsedMilliseconds();
    EXPECT_NEAR(elapsed_ms, elapsed * 1000.0, 1e-6);
}

// Test: Timer reset
TEST_F(TimerTest, TimerReset) {
    Timer timer(ExecutionSpace::CPU);

    timer.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    timer.stop();

    Real first_elapsed = timer.elapsed();
    EXPECT_GT(first_elapsed, 0.0);

    // Reset and verify no result
    timer.reset();
    EXPECT_FALSE(timer.isRunning());
    EXPECT_THROW(timer.elapsed(), std::runtime_error);
}

// Test: Cannot get elapsed time before stop
TEST_F(TimerTest, ElapsedBeforeStop) {
    Timer timer(ExecutionSpace::CPU);

    EXPECT_THROW(timer.elapsed(), std::runtime_error);

    timer.start();
    EXPECT_THROW(timer.elapsed(), std::runtime_error);
}

// Test: Cannot stop timer that wasn't started
TEST_F(TimerTest, StopWithoutStart) {
    Timer timer(ExecutionSpace::CPU);
    EXPECT_THROW(timer.stop(), std::runtime_error);
}

// Test: Multiple start/stop cycles
TEST_F(TimerTest, MultipleStartStop) {
    Timer timer(ExecutionSpace::CPU);

    for (int i = 0; i < 3; ++i) {
        timer.start();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        timer.stop();

        Real elapsed = timer.elapsed();
        EXPECT_GT(elapsed, 0.005);
        EXPECT_LT(elapsed, 0.050);

        timer.reset();
    }
}

// Test: Timer move constructor
TEST_F(TimerTest, MoveConstructor) {
    Timer timer1(ExecutionSpace::CPU, "Original");
    timer1.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    timer1.stop();

    Real elapsed1 = timer1.elapsed();

    // Move construct
    Timer timer2(std::move(timer1));

    EXPECT_EQ(timer2.name(), "Original");
    EXPECT_NEAR(timer2.elapsed(), elapsed1, 1e-9);
}

// Test: Timer move assignment
TEST_F(TimerTest, MoveAssignment) {
    Timer timer1(ExecutionSpace::CPU, "Original");
    timer1.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    timer1.stop();

    Timer timer2(ExecutionSpace::CPU, "Other");

    // Move assign
    timer2 = std::move(timer1);

    EXPECT_EQ(timer2.name(), "Original");
    EXPECT_GT(timer2.elapsed(), 0.0);
}

// Test: Very short timing intervals
TEST_F(TimerTest, ShortIntervals) {
    Timer timer(ExecutionSpace::CPU);

    timer.start();
    // Very short operation
    volatile int dummy = 0;
    for (int i = 0; i < 1000; ++i) {
        dummy += i;
    }
    timer.stop();

    // Should measure some time, even if very small
    Real elapsed = timer.elapsed();
    EXPECT_GE(elapsed, 0.0);
    EXPECT_LT(elapsed, 0.1);  // Less than 100ms
}

// ============================================================================
// Logger Tests
// ============================================================================

class LoggerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Reset logger to default state
        Logger::setLevel(LogLevel::INFO);
        Logger::setTimestamps(false);
    }

    void TearDown() override {
        // Reset to default
        Logger::setLevel(LogLevel::INFO);
    }
};

// Test: Set and get log level
TEST_F(LoggerTest, SetGetLevel) {
    EXPECT_EQ(Logger::getLevel(), LogLevel::INFO);

    Logger::setLevel(LogLevel::DEBUG);
    EXPECT_EQ(Logger::getLevel(), LogLevel::DEBUG);

    Logger::setLevel(LogLevel::WARN);
    EXPECT_EQ(Logger::getLevel(), LogLevel::WARN);

    Logger::setLevel(LogLevel::ERROR);
    EXPECT_EQ(Logger::getLevel(), LogLevel::ERROR);

    Logger::setLevel(LogLevel::NONE);
    EXPECT_EQ(Logger::getLevel(), LogLevel::NONE);
}

// Test: Basic logging (just verify it doesn't crash)
TEST_F(LoggerTest, BasicLogging) {
    Logger::setLevel(LogLevel::DEBUG);

    EXPECT_NO_THROW(Logger::debug("Debug message"));
    EXPECT_NO_THROW(Logger::info("Info message"));
    EXPECT_NO_THROW(Logger::warn("Warning message"));
    EXPECT_NO_THROW(Logger::error("Error message"));
}

// Test: Log level filtering
TEST_F(LoggerTest, LogLevelFiltering) {
    // Set to WARN - should suppress DEBUG and INFO
    Logger::setLevel(LogLevel::WARN);

    // These should not crash even if filtered
    EXPECT_NO_THROW(Logger::debug("Should be filtered"));
    EXPECT_NO_THROW(Logger::info("Should be filtered"));
    EXPECT_NO_THROW(Logger::warn("Should appear"));
    EXPECT_NO_THROW(Logger::error("Should appear"));
}

// Test: NONE level suppresses all
TEST_F(LoggerTest, NoneLevelSuppressesAll) {
    Logger::setLevel(LogLevel::NONE);

    EXPECT_NO_THROW(Logger::debug("Suppressed"));
    EXPECT_NO_THROW(Logger::info("Suppressed"));
    EXPECT_NO_THROW(Logger::warn("Suppressed"));
    EXPECT_NO_THROW(Logger::error("Suppressed"));
}

// Test: Formatted logging
TEST_F(LoggerTest, FormattedLogging) {
    Logger::setLevel(LogLevel::DEBUG);

    EXPECT_NO_THROW(Logger::debugf("Value: {}", 42));
    EXPECT_NO_THROW(Logger::infof("Name: {}, Value: {}", "test", 3.14));
    EXPECT_NO_THROW(Logger::warnf("Count: {}", 100));
    EXPECT_NO_THROW(Logger::errorf("Failed at iteration {}", 5));
}

// Test: Formatted logging with multiple placeholders
TEST_F(LoggerTest, MultipleFormatPlaceholders) {
    Logger::setLevel(LogLevel::INFO);

    EXPECT_NO_THROW(Logger::infof("a={}, b={}, c={}", 1, 2, 3));
    EXPECT_NO_THROW(Logger::infof("x={}, y={}", 1.5, 2.5));
}

// Test: Timestamp functionality
TEST_F(LoggerTest, Timestamps) {
    Logger::setTimestamps(true);
    EXPECT_NO_THROW(Logger::info("Message with timestamp"));

    Logger::setTimestamps(false);
    EXPECT_NO_THROW(Logger::info("Message without timestamp"));
}

// Test: Empty messages
TEST_F(LoggerTest, EmptyMessages) {
    EXPECT_NO_THROW(Logger::info(""));
    EXPECT_NO_THROW(Logger::warn(""));
}

// Test: Long messages
TEST_F(LoggerTest, LongMessages) {
    std::string long_msg(1000, 'x');
    EXPECT_NO_THROW(Logger::info(long_msg));
}

// Test: Special characters in messages
TEST_F(LoggerTest, SpecialCharacters) {
    EXPECT_NO_THROW(Logger::info("Message with\nnewline"));
    EXPECT_NO_THROW(Logger::info("Message with\ttab"));
    EXPECT_NO_THROW(Logger::info("Message with \"quotes\""));
}
