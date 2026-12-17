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

namespace clk = drivers::clock;
namespace sysTick = drivers::systick;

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

    sysTick::delay_ms(5000);

    /* Loop forever */
    while (true)
    {
        __NOP();
    }

}
