#include <cstdint>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "blinker.hpp"

namespace
{
    using ::testing::StrictMock;

    constexpr std::uint32_t kDefaultPeriodMs{500U};

    class MockOutputPin : public interfaces::io::IOutputPin
    {
        public:
            MOCK_METHOD(void, set_high, (), (noexcept, override));
            MOCK_METHOD(void, set_low, (), (noexcept, override));
            MOCK_METHOD(void, toggle, (), (noexcept, override));
            MOCK_METHOD(bool, is_high, (), (const, noexcept, override));
    };

    class BlinkerTest : public ::testing::Test
    {
        protected:
            StrictMock<MockOutputPin> mock_pin_{};
            app::Blinker blinker_{mock_pin_, kDefaultPeriodMs};
    };

    // Każdy TEST_F dostaje świeży fixture (nowy mock i nowy Blinker z last_toggle_ms_ == 0).
    TEST_F(BlinkerTest, DoesNotToggleBeforePeriodElapses)
    {
        EXPECT_CALL(mock_pin_, toggle()).Times(0);

        blinker_.update(0U);
        blinker_.update(250U);
        blinker_.update(499U);
    }

    // Mutanty wykrywane:
    //  - `(now_ms - last_toggle_ms_) >= period_ms_` -> `... > period_ms_`
    TEST_F(BlinkerTest, TogglesWhenPeriodElapses)
    {
        EXPECT_CALL(mock_pin_, toggle()).Times(1);

        blinker_.update(500U);
    }

    // Licznik sprawdzany po każdym update() weryfikuje moment przełączenia, a nie tylko ich liczbę.
    // Mutanty wykrywane:
    //  - `(now_ms - last_toggle_ms_) >= period_ms_` -> `... > period_ms_`
    //  - `last_toggle_ms_ = now_ms;` -> usunięta linia
    TEST_F(BlinkerTest, TogglesPeriodicallyMultipleTimes)
    {
        int togles{0};

        EXPECT_CALL(mock_pin_, toggle()).WillRepeatedly([&togles] { ++togles; });

        blinker_.update(499U);
        EXPECT_EQ(togles, 0);

        blinker_.update(500U);
        EXPECT_EQ(togles, 1);

        blinker_.update(999U);
        EXPECT_EQ(togles, 1);

        blinker_.update(1000U);
        EXPECT_EQ(togles, 2);

        blinker_.update(1499U);
        EXPECT_EQ(togles, 2);

        blinker_.update(1500U);
        EXPECT_EQ(togles, 3);
    }

    // Mutanty wykrywane:
    //  - `if (period_ms_ == 0U) { return; }` -> usunięty warunek
    //  - `(now_ms - last_toggle_ms_) >= period_ms_` -> `... > period_ms_`
    TEST_F(BlinkerTest, PeriodZeroDisablesTogglingAndSetPeriodRestoresIt)
    {
        blinker_.set_period_ms(0U);
        EXPECT_EQ(blinker_.period_ms(), 0U);

        EXPECT_CALL(mock_pin_, toggle()).Times(0);
        blinker_.update(1000U);

        ASSERT_TRUE(::testing::Mock::VerifyAndClearExpectations(&mock_pin_));

        blinker_.set_period_ms(200U);
        EXPECT_EQ(blinker_.period_ms(), 200U);

        EXPECT_CALL(mock_pin_, toggle()).Times(1);
        blinker_.update(200U);
    }

    // Przepełnienie licznika uint32_t (po ok. 49,7 dnia): różnica now_ms - last_toggle_ms_ pozostaje poprawna.
    // Mutanty wykrywane:
    //  - `(now_ms - last_toggle_ms_) >= period_ms_` -> `now_ms >= last_toggle_ms_ + period_ms_`
    //  - `last_toggle_ms_ = now_ms;` -> `last_toggle_ms_ += period_ms_;`
    //  - `last_toggle_ms_ = now_ms;` -> usunięta linia
    TEST_F(BlinkerTest, HandlesUint32TimestampWrapAround)
    {
        EXPECT_CALL(mock_pin_, toggle()).Times(1);
        blinker_.update(0xFFFF'FF00U); // last_toggle_ms_ = 0xFFFF'FF00

        // Punkt kontrolny przed przepełnieniem: 0xFFFF'FF05, minęło 5 ms.
        EXPECT_CALL(mock_pin_, toggle()).Times(0);
        blinker_.update(0xFFFF'FFFFU - kDefaultPeriodMs + (kDefaultPeriodMs / 2));

        ASSERT_TRUE(::testing::Mock::VerifyAndClearExpectations(&mock_pin_));

        EXPECT_CALL(mock_pin_, toggle()).Times(0);
        blinker_.update(0x0000'0050U); // po przepełnieniu, minęło 336 ms

        EXPECT_CALL(mock_pin_, toggle()).Times(1);
        blinker_.update(0x0000'0100U); // minęło 512 ms
    }
} // namespace
