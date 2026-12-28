/**
 ******************************************************************************
 * @file           : main.cpp
 * @author         : Jan Lukaszewicz
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 ******************************************************************************
 */

#include "main.hpp"
#include "clock.hpp"
#include "systick.hpp"
#include "gpio_pin.hpp"
#include "blinker.hpp"

namespace clk = drivers::clock;
namespace sysTick = drivers::systick;
namespace gpio = drivers::gpio;

constexpr gpio::Port kLd2Port{gpio::Port::A};
constexpr std::uint8_t kLd2Pin{5U};
constexpr std::uint32_t kLd2ToggleDelay{1000U};

int main()
{
    const auto clock_result = clk::configure_system_clock(clk::kClock170MHz);
    if (!clock_result)
    {
        while (true)
        {
            __NOP();
        }
    }

    const auto sysTick_result = sysTick::init(SystemCoreClock);
    if(!sysTick_result)
    {
        while (true)
        {
            __NOP();
        }
    }

    gpio::GpioPin ld2{kLd2Port, kLd2Pin};
    app::Blinker ld2_blinker{ld2, kLd2ToggleDelay};

    /* Loop forever */
    while (true)
    {
        ld2_blinker.update(sysTick::now_ms());
    }

}
