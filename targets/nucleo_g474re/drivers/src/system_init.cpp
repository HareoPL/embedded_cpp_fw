#include <cstdint>

#include "stm32g4xx.h"

namespace {

// ARM Cortex-M4 SCB->CPACR bit positions and access mode (PM0214)
constexpr std::uint32_t kCpFullAccess = 0x3U;
constexpr std::uint32_t kCp10BitPos   = 20U;
constexpr std::uint32_t kCp11BitPos   = 22U;
constexpr std::uint32_t kFpuEnableMask =
    (kCpFullAccess << kCp10BitPos) | (kCpFullAccess << kCp11BitPos);

// STM32G474RE boots on internal HSI16 RC oscillator (RM0440)
constexpr std::uint32_t kHsiResetClockHz = 16'000'000U;

} // namespace

extern "C" {

// CMSIS global holding current SYSCLK frequency; initialized via .data after SystemInit().
std::uint32_t SystemCoreClock = kHsiResetClockHz;

void SystemInit() {
    SCB->CPACR |= kFpuEnableMask;

    __DSB(); // Ensure the CPACR write completes before flushing the pipeline,
    __ISB(); // preventing a UsageFault on the first subsequent FPU instruction.
}

} // extern "C"

