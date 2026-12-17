/// @file systick.hpp
/// @brief 1 ms Cortex-M4 SysTick timebase driver for NUCLEO-G474RE.

#ifndef SYSTICK_HPP_
#define SYSTICK_HPP_

#include <cstdint>

// Przestrzeń nazw dla sterownika zegara systemowego SysTick (1 tick = 1 ms).
/// @brief Cortex-M4 SysTick 1 ms timebase driver.
namespace drivers::systick
{

/// @brief Initializes SysTick to generate an interrupt every 1 ms.
/// @param sysclk_hz Current core clock frequency (HCLK) in Hz (e.g. 170000000).
/// @return True on success, false if reload value is out of 24-bit STK_LOAD range.
/// @pre System clock must already be configured; call from thread mode (non-ISR-safe).
/// @post Resets millisecond counter to 0 and enables SysTick with processor clock and IRQ.
/// @note Uses Cortex-M4 SysTick registers STK_CTRL, STK_LOAD, STK_VAL (PM0214).
[[nodiscard]] bool init(std::uint32_t sysclk_hz) noexcept;

/// @brief Returns elapsed time in milliseconds since init().
/// @return Monotonic 32-bit millisecond counter (wraps around after ~49.7 days).
/// @note Lock-free and ISR-safe (atomic relaxed load).
[[nodiscard]] std::uint32_t now_ms() noexcept;

/// @brief Blocks execution for at least the requested number of milliseconds.
/// @param ms Minimum delay duration in milliseconds (0 returns immediately).
/// @pre SysTick must be initialized via init() and interrupts must be enabled.
/// @note Blocking, non-ISR-safe. Safe across 32-bit wrap-around; uses WFI while waiting (PM0214).
void delay_ms(std::uint32_t ms) noexcept;

} // namespace drivers::systick

#endif  /* SYSTICK_HPP_ */
