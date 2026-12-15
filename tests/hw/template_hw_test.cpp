/**
 * @file template_hw_test.cpp
 * @brief Starter template for on-target bare-metal tests on NUCLEO-G474RE.
 *
 * Build via:
 *   cmake -DBUILD_HW_TESTS=ON -DCMAKE_BUILD_TYPE=Debug -S . -B out/HwTests -G Ninja
 *   cmake --build out/HwTests --target hw_tests
 *
 * Flash out/HwTests/hw_tests.elf and inspect `g_hw_test_summary` in Live Watch
 * (or attach a UART logger callback once Stage 3a LPUART1 is implemented).
 */

#include "hw_test_runner.hpp"
#include "stm32g4xx.h"

#include <cstdint>

#include <etl/circular_buffer.h>
#include <etl/expected.h>
#include <etl/platform.h>

namespace {

// STM32G474xx Category 3 device ID in DBGMCU->IDCODE[11:0] (RM0440)
constexpr std::uint32_t kStm32G474DevId = 0x469U;

void test_mcu_device_id(hw_test::TestContext& ctx) {
    const std::uint32_t dev_id = DBGMCU->IDCODE & DBGMCU_IDCODE_DEV_ID_Msk;
    HW_EXPECT(ctx, dev_id == kStm32G474DevId);
}

void test_reset_clock_is_hsi16(hw_test::TestContext& ctx) {
    // Out of reset, SYSCLK defaults to HSI16 (RCC_CFGR_SWS_HSI, RM0440)
    const std::uint32_t sws = RCC->CFGR & RCC_CFGR_SWS_Msk;
    HW_EXPECT(ctx, sws == RCC_CFGR_SWS_HSI);
}

void test_etl_bare_metal_profile(hw_test::TestContext& ctx) {
    static_assert(!etl::traits::using_exceptions, "ETL exceptions must stay disabled on MCU");
    static_assert(etl::traits::using_cpp20, "MCU firmware must compile in C++20 mode");

    etl::circular_buffer<std::uint8_t, 4U> ring{};
    ring.push(0x42U);

    const etl::expected<std::uint8_t, int> res{ring.front()};
    HW_EXPECT(ctx, res.has_value());
    HW_EXPECT(ctx, res.value() == 0x42U);
}

} // namespace

// Global summary inspected in Cortex-Debug Live Watch
volatile hw_test::Summary g_hw_test_summary{};

int main() {
    // Pass your LPUART1 write wrapper as the second argument once Stage 3a is ready.
    hw_test::Runner runner{g_hw_test_summary, nullptr};

    runner.run("mcu_device_id_is_stm32g474", test_mcu_device_id);
    runner.run("reset_sysclk_is_hsi16", test_reset_clock_is_hsi16);
    runner.run("etl_bare_metal_profile", test_etl_bare_metal_profile);

    while (true) {
        __NOP();
    }
}
