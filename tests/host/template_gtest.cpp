/**
 * @file template_gtest.cpp
 * @brief Starter template for host-native C++20 unit tests using GoogleTest + GoogleMock.
 *
 * Demonstrates three core patterns used in embedded C++ DIP testing:
 *   1. TEST(...)       - simple unit test for pure logic
 *   2. TEST_F(...)     - test fixture with shared SetUp()/TearDown()
 *   3. MOCK_METHOD     - mocking a hardware interface (DIP) with GoogleMock
 *
 * Run via:
 *   cmake -DBUILD_HOST_TESTS=ON -S . -B out/HostTests -G Ninja
 *   cmake --build out/HostTests
 *   ctest --test-dir out/HostTests --output-on-failure
 */

#include <cstdint>

#include <etl/circular_buffer.h>
#include <etl/expected.h>
#include <etl/platform.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace {

using ::testing::InSequence;
using ::testing::StrictMock;

// ============================================================================
// Example pure domain code (in real tests, include headers from app/ & interfaces/)
// ============================================================================

constexpr std::uint32_t calculate_lpuart_brr(std::uint32_t fck_hz, std::uint32_t baud) {
    return static_cast<std::uint32_t>(
        (256ULL * static_cast<std::uint64_t>(fck_hz)) / static_cast<std::uint64_t>(baud)
    );
}

class IDigitalOutput {
public:
    virtual ~IDigitalOutput() = default;
    virtual void write(bool high) = 0;
};

class LedToggleService {
public:
    explicit LedToggleService(IDigitalOutput& pin) : pin_(pin) {}

    void toggle() {
        state_ = !state_;
        pin_.write(state_);
    }

    [[nodiscard]] bool is_on() const {
        return state_;
    }

private:
    IDigitalOutput& pin_;
    bool state_{false};
};

// ============================================================================
// 1. Simple TEST(TestSuiteName, TestCaseName)
//    - EXPECT_* continues the test on failure (collects all mismatches)
//    - ASSERT_* aborts the current test immediately (use for preconditions)
// ============================================================================

TEST(TemplatePureLogicTest, CalculatesLpuartBrrWithinValidHardwareRange) {
    constexpr std::uint32_t kPclkHz = 16'000'000U;
    constexpr std::uint32_t kBaud   = 115'200U;

    const std::uint32_t brr = calculate_lpuart_brr(kPclkHz, kBaud);

    ASSERT_GE(brr, 0x300U);   // RM0440 minimum LPUART_BRR value
    EXPECT_LE(brr, 0xFFFFFU); // RM0440 20-bit LPUART_BRR maximum
    EXPECT_EQ(brr, 35'555U);
}

// ============================================================================
// 2. GoogleMock class for hardware interface (DIP)
// ============================================================================

class MockDigitalOutput : public IDigitalOutput {
public:
    MOCK_METHOD(void, write, (bool high), (override));
};

// ============================================================================
// 3. Test Fixture (TEST_F) combining shared setup with StrictMock
//    StrictMock fails the test if any unexpected hardware call happens.
// ============================================================================

class TemplateLedServiceFixture : public ::testing::Test {
protected:
    void SetUp() override {
        // Optional per-test initialization
    }

    void TearDown() override {
        // Optional per-test cleanup
    }

    StrictMock<MockDigitalOutput> mock_pin_{};
    LedToggleService sut_{mock_pin_}; // SUT = System Under Test
};

TEST_F(TemplateLedServiceFixture, StartsOffAndAlternatesPinLevelOnEachToggle) {
    EXPECT_FALSE(sut_.is_on());

    {
        InSequence seq;
        EXPECT_CALL(mock_pin_, write(true)).Times(1);
        EXPECT_CALL(mock_pin_, write(false)).Times(1);
    }

    sut_.toggle();
    EXPECT_TRUE(sut_.is_on());

    sut_.toggle();
    EXPECT_FALSE(sut_.is_on());
}

// ============================================================================
// 4. ETL Profile & Zero-Exception Smoke Test
// ============================================================================

TEST(TemplateEtlTest, UsesNonThrowingProfileAndFixedCapacityContainers) {
    static_assert(!etl::traits::using_exceptions, "ETL exceptions must stay disabled");
    static_assert(etl::traits::using_cpp20, "Host tests must compile in C++20 mode");

    etl::circular_buffer<std::uint8_t, 4U> ring{};
    ring.push(0xAAU);
    ring.push(0x55U);

    ASSERT_EQ(ring.size(), 2U);
    EXPECT_EQ(ring.front(), 0xAAU);
    ring.pop();
    EXPECT_EQ(ring.front(), 0x55U);

    const etl::expected<std::uint32_t, int> ok_result{170'000'000U};
    const etl::expected<std::uint32_t, int> err_result{etl::unexpected<int>{-1}};

    ASSERT_TRUE(ok_result.has_value());
    EXPECT_EQ(ok_result.value(), 170'000'000U);
    EXPECT_FALSE(err_result.has_value());
    EXPECT_EQ(err_result.error(), -1);
}

} // namespace
