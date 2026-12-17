// Własny nagłówek zawsze jako pierwszy (sprawdza samowystarczalność systick.hpp).
#include "systick.hpp"
#include <atomic>
#include <limits>
// Nagłówki CMSIS (rejestry SysTick z core_cm4.h) trzymamy wyłącznie w .cpp.
#include "stm32g4xx.h"

// Prywatne stałe i stan wewnętrzny modułu (odpowiednik "static" z języka C).
namespace
{
    constexpr std::uint32_t kTickFreqHz{1'000U}; // Częstotliwość przerwania SysTick (1000 Hz = 1 ms)
    std::atomic<std::uint32_t> ticks_ms{0U};     // Licznik milisekund współdzielony z ISR

    // Gwarancja w czasie kompilacji, że atomic<uint32_t> korzysta ze sprzętowych instrukcji bez blokad.
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free, "std::atomic<uint32_t> must be lock-free on Cortex-M4");
} // namespace

namespace drivers::systick
{
    [[nodiscard]] bool init(std::uint32_t sysclk_hz) noexcept
    {
        // Wyliczenie liczby cykli na 1 ms i walidacja 24-bitowego zakresu STK_LOAD (PM0214).
        const std::uint32_t ticks_per_ms = sysclk_hz / kTickFreqHz;
        if(!(ticks_per_ms >= 1U && (ticks_per_ms - 1U) <= SysTick_LOAD_RELOAD_Msk))
        {
            return false;
        }

        // Licznik zlicza od N do 0 (N + 1 cykli), dlatego wpisujemy ticks_per_ms - 1.
        const std::uint32_t reload_value = ticks_per_ms - 1U;

        // Zatrzymanie SysTick przed rekonfiguracją i wyzerowanie licznika czasu.
        SysTick->CTRL = 0;
        ticks_ms.store(0U, std::memory_order_relaxed);

        // Ustawienie przeładowania i wyzerowanie bieżącej wartości (czyści też flagę COUNTFLAG).
        SysTick->LOAD = reload_value;
        SysTick->VAL = 0;

        // Uruchomienie SysTick: przerwanie (TICKINT), zegar rdzenia HCLK (CLKSOURCE) i start (ENABLE).
        SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
        SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;
        SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;

        return true;
    }

    [[nodiscard]] std::uint32_t now_ms() noexcept
    {
        // Atomowy odczyt licznika milisekund (bezpieczny także z poziomu ISR).
        return ticks_ms.load(std::memory_order_relaxed);
    }

    void delay_ms(std::uint32_t ms) noexcept
    {
        if (ms == 0U)
        {
            return;
        }

        const std::uint32_t start_ms = now_ms();

        // Maksymalna wartość uint32_t (odpowiednik UINT32_MAX wyliczany w czasie kompilacji).
        constexpr std::uint32_t kMaxMs = std::numeric_limits<std::uint32_t>::max();

        // +1 tick gwarantuje minimalny czas opóźnienia (bieżąca ms mogła być już w połowie).
        const std::uint32_t wait_ms = (ms < kMaxMs) ? (ms + 1U) : ms;

        // Odejmowanie bez znaku jest odporne na przepełnienie uint32_t (po ~49,7 dniach).
        while ((now_ms() - start_ms) < wait_ms)
        {
            // Usypia rdzeń do kolejnego przerwania (oszczędza energię zamiast pustej pętli).
            __WFI();
        }
    }
} // namespace drivers::systick

// extern "C" wyłącza name mangling C++, aby symbol trafił w tablicę wektorów startupu.
extern "C"
{
    void SysTick_Handler(void)
    {
        ticks_ms.fetch_add(1U, std::memory_order_relaxed);
    }
}
