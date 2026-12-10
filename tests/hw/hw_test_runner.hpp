/**
 * @file hw_test_runner.hpp
 * @brief Zero-heap, bare-metal C++20 on-target test runner for STM32G474RE.
 *
 * GoogleTest requires dynamic memory allocation and full STL streams, which are
 * intentionally disabled in this bare-metal firmware (-fno-exceptions, -fno-rtti,
 * zero heap). This lightweight runner lets you run hardware-level smoke/driver tests
 * directly on NUCLEO-G474RE and inspect results via debugger Live Watch or UART.
 */

#ifndef HW_TEST_RUNNER_HPP_
#define HW_TEST_RUNNER_HPP_

#include <cstdint>
#include <string_view>

namespace hw_test {

/// Summary visible in Cortex-Debug Live Watch even before UART is implemented.
struct Summary {
    std::uint32_t total{0U};
    std::uint32_t passed{0U};
    std::uint32_t failed{0U};
    std::uint32_t last_failed_line{0U};
    const char* last_failed_test{nullptr};
};

/// Context passed into each on-target test function.
struct TestContext {
    const char* name{nullptr};
    bool ok{true};
    std::uint32_t failed_line{0U};

    void check(bool condition, std::uint32_t line) {
        if (!condition && ok) {
            ok = false;
            failed_line = line;
        }
    }
};

using TestFn = void (*)(TestContext& ctx);
using LogFn  = void (*)(std::string_view message);

/// Zero-heap on-target test runner.
class Runner {
public:
    explicit Runner(volatile Summary& summary, LogFn log_fn = nullptr)
        : summary_(summary), log_fn_(log_fn) {}

    Runner(const Runner&) = delete;
    Runner& operator=(const Runner&) = delete;

    void run(const char* name, TestFn test_fn) {
        TestContext ctx{};
        ctx.name = name;

        test_fn(ctx);

        summary_.total = summary_.total + 1U;
        if (ctx.ok) {
            summary_.passed = summary_.passed + 1U;
            log("[PASS] ");
        } else {
            summary_.failed = summary_.failed + 1U;
            summary_.last_failed_test = name;
            summary_.last_failed_line = ctx.failed_line;
            log("[FAIL] ");
        }

        if (name != nullptr) {
            log(name);
        }
        log("\r\n");
    }

    [[nodiscard]] bool all_passed() const {
        return (summary_.total > 0U) && (summary_.failed == 0U);
    }

private:
    void log(std::string_view message) const {
        if (log_fn_ != nullptr) {
            log_fn_(message);
        }
    }

    volatile Summary& summary_;
    LogFn log_fn_;
};

} // namespace hw_test

/// Records failure with source line number without exceptions or heap.
#define HW_EXPECT(ctx, condition) (ctx).check(static_cast<bool>(condition), static_cast<std::uint32_t>(__LINE__))

#endif // HW_TEST_RUNNER_HPP_
