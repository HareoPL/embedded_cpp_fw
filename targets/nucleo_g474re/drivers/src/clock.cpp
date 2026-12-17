// Własny nagłówek zawsze jako pierwszy #include (sprawdza, czy clock.hpp jest samowystarczalny).
#include "clock.hpp"
// Nagłówki CMSIS (rejestry STM32G474RE) zamykamy wyłącznie tutaj w .cpp — nie wyciekają do .hpp.
#include "stm32g4xx.h"

// Anonimowy namespace — wszystkie stałe i funkcje pomocnicze w środku są prywatne dla tego pliku .cpp
// (nowoczesny odpowiednik "static" z języka C).
namespace
{
    constexpr std::uint32_t kTimeoutIterations{1'000'000U}; // Limit iteracji oczekiwania na flagi sprzętowe
    constexpr std::uint32_t kBoostThresholdHz{150'000'000U}; // Powyżej 150 MHz wymagany Range 1 Boost Mode (RM0440)
    constexpr std::uint32_t kAhbStabilizeNops{150U};        // >= 1 us przy HCLK = 85 MHz (85 cykli = 1 us)

    // Funkcja pomocnicza z timeoutem zamiast gołej pętli while (chroni przed zawieszeniem MCU przy awarii kwarcu).
    // Parametr "const volatile std::uint32_t& reg":
    // - "&" (referencja) przekazuje rejestr bez kopiowania i bez ryzyka nullptr,
    // - "volatile" zmusza kompilator (-O2), aby w każdej iteracji fizycznie odczytywał rejestr z pamięci MMIO.
    bool wait_for_flag(const volatile std::uint32_t& reg, std::uint32_t mask, std::uint32_t expected) noexcept
    {
        for (std::uint32_t i = 0U; i < kTimeoutIterations; i++)
        {
            // Nawiasy wokół (reg & mask) są obowiązkowe — operator "==" ma wyższy priorytet niż "&"!
            if((reg & mask) == expected)
            {
                return true;
            }
        }

        return false;
    }

    // Zamienia czytelny dla człowieka dzielnik PllR (2/4/6/8) na 2-bitowy kod rejestru RCC_PLLCFGR::PLLR (RM0440).
    constexpr std::uint32_t encode_pllr(drivers::clock::PllR r) noexcept
    {
        // using enum (C++20): pozwala pisać samo "Div2" zamiast "drivers::clock::PllR::Div2" w obrębie tej funkcji.
        using enum drivers::clock::PllR;

        switch (r)
        {
        case Div2:
            return (0x00U << RCC_PLLCFGR_PLLR_Pos);

        case Div4:
            return (0x01U << RCC_PLLCFGR_PLLR_Pos);

        case Div6:
            return (0x02U << RCC_PLLCFGR_PLLR_Pos);

        case Div8:
            return (0x03U << RCC_PLLCFGR_PLLR_Pos);

        default:
            return (0x00U << RCC_PLLCFGR_PLLR_Pos);
        }
    }

} // namespace

// Zagnieżdżona przestrzeń nazw (C++17) dopasowana do deklaracji w clock.hpp.
namespace drivers::clock
{
    Result configure_system_clock(const PllConfig& config) noexcept
    {
        // Krok 0: Walidacja konfiguracji w runtime (gdyby ktoś przekazał dynamiczną strukturę bez static_assert).
        // Błąd zwracamy przez etl::unexpected<Error> zamiast rzucać wyjątek C++ lub wieszać MCU w while(1).
        if(!config.is_valid())
        {
            return etl::unexpected<Error>{Error::InvalidConfig};
        }

        // Krok 1 (PWR — zasilanie rdzenia, RM0440):
        // Włączamy zegar kontrolera PWR na szynie APB1; dummy read (static_cast<void>) zapewnia 2 cykle opóźnienia szyny.
        RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
        static_cast<void>(RCC->APB1ENR1);   // dummy read

        // Ustawiamy Range 1 (VOS = 01) przez zmienną lokalną cr1 (jeden czysty zapis RMW do rejestru,
        // aby nigdy nie wpisać chwilowo zabronionej wartości VOS = 00 Reserved).
        std::uint32_t cr1 = PWR->CR1;
        cr1 &= ~(0x3U << PWR_CR1_VOS_Pos);  // clear VOS (można też użyć maski CMSIS: PWR_CR1_VOS_Msk)
        cr1 |= PWR_CR1_VOS_0;               // set Range 1
        PWR->CR1 = cr1;

        // Czekamy, aż regulator zakończy przełączanie napięcia (flaga VOSF == 0).
        if(!wait_for_flag(PWR->SR2, PWR_SR2_VOSF_Msk, 0U))
        {
            return etl::unexpected<Error>{Error::SwitchTimeout};
        }

        // Dla zegara > 150 MHz (np. 170 MHz) wymagany jest Range 1 Boost Mode (wyzerowanie bitu R1MODE = 0 w PWR->CR5).
        if(config.sysclk_hz() > kBoostThresholdHz)
        {
            PWR->CR5 &= ~PWR_CR5_R1MODE; // 0: Main regulator in range 1 boost mode.
        }

        // Krok 2 (FLASH — Wait States i pamięć podręczna, RM0440):
        // Zanim przyspieszymy zegar, ustawiamy 4 Wait States (wymagane dla 170 MHz) oraz włączamy Prefetch, I-Cache i D-Cache.
        std::uint32_t acr = FLASH->ACR;
        acr &= ~(FLASH_ACR_LATENCY);
        acr |= FLASH_ACR_LATENCY_4WS | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
        FLASH->ACR = acr;
        // Odczyt zwrotny potwierdza, że pamięć Flash przyjęła nowe opóźnienia przed podniesieniem SYSCLK.
        if (!wait_for_flag(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_4WS))
        {
            return etl::unexpected<Error>{Error::SwitchTimeout};
        }

        // Krok 3 (HSE — zewnętrzny kwarc 24 MHz na NUCLEO-G474RE, UM2505 / RM0440):
        // Uruchamiamy oscylator HSE i czekamy na sprzętowe potwierdzenie stabilności (flaga HSERDY).
        RCC->CR |= RCC_CR_HSEON;
        if(!wait_for_flag(RCC->CR, RCC_CR_HSERDY_Msk, RCC_CR_HSERDY))
        {
            return etl::unexpected<Error>{Error::HseTimeout};
        }

        // Krok 4 (PLL — konfiguracja i uruchomienie głównej pętli PLL, RM0440):
        // Rejestr RCC->PLLCFGR można bezpiecznie zmieniać dopiero po wyłączeniu PLL (PLLON = 0 i PLLRDY == 0).
        RCC->CR &= ~RCC_CR_PLLON;
        if(!wait_for_flag(RCC->CR, RCC_CR_PLLRDY, 0U))
        {
            return etl::unexpected<Error>{Error::PllTimeout};
        }


        // Składamy konfigurację PLL: źródło HSE, PLLM (kodowane jako M-1), PLLN, PLLR (już przesunięte w encode_pllr) oraz PLLREN.
        // Rzutowanie static_cast<std::uint32_t> wykonujemy PRZED przesunięciem "<<", aby uniknąć promocji uint8_t do signed int.
        std::uint32_t pllcfgr = {0U}; // clear register, Reset value: 0x0000 1000
        pllcfgr |= RCC_PLLCFGR_PLLSRC_HSE;
        pllcfgr |= (static_cast<std::uint32_t>(config.m - 1U) << RCC_PLLCFGR_PLLM_Pos); // -1 becouse the regiseter PLLM started from 0  for num 1
        pllcfgr |= (static_cast<std::uint32_t>(config.n) << RCC_PLLCFGR_PLLN_Pos);
        pllcfgr |= encode_pllr(config.r);
        pllcfgr |= RCC_PLLCFGR_PLLREN;
        RCC->PLLCFGR = pllcfgr;

        // Uruchamiamy PLL i czekamy na zablokowanie częstotliwości (flaga statusu PLLRDY, nie bit sterujący PLLON).
        RCC->CR |= RCC_CR_PLLON;
        if(!wait_for_flag(RCC->CR, RCC_CR_PLLRDY, RCC_CR_PLLRDY))
        {
            return etl::unexpected<Error>{Error::PllTimeout};
        }

        // Krok 5 (Bezpieczne, dwustopniowe przełączenie SYSCLK: 16 MHz -> 85 MHz -> 170 MHz, RM0440):
        // Aby uniknąć nagłego skoku prądu (>10x) i przysiadu napięcia VCORE przy przeskoku powyżej 80 MHz,
        // najpierw ustawiamy preskaler AHB na /2 (HPRE = DIV2), a szyny APB1 i APB2 na /1.
        std::uint32_t cfgr = RCC->CFGR;
        cfgr &= ~(RCC_CFGR_HPRE_Msk | RCC_CFGR_PPRE1_Msk | RCC_CFGR_PPRE2_Msk);
        cfgr |= RCC_CFGR_HPRE_DIV2 | RCC_CFGR_PPRE1_DIV1 | RCC_CFGR_PPRE2_DIV1;
        RCC->CFGR = cfgr;

        // Przełączamy źródło SYSCLK (SW) na PLL i czekamy na sprzętowe potwierdzenie w bitach statusu SWS.
        cfgr = RCC->CFGR;
        cfgr &= ~RCC_CFGR_SW_Msk;
        cfgr |= RCC_CFGR_SW_PLL;
        RCC->CFGR = cfgr;
        if(!wait_for_flag(RCC->CFGR, RCC_CFGR_SWS_Msk, RCC_CFGR_SWS_PLL))
        {
            return etl::unexpected<Error>{Error::SwitchTimeout};
        }

        // Odczekujemy >= 1 us na pośrednim taktowaniu HCLK = 85 MHz (stabilizacja regulatora napięcia).
        for (std::uint32_t i = 0U; i < kAhbStabilizeNops; i++)
        {
            __NOP();
        }

        // Zdejmujemy dzielnik AHB (HPRE = DIV1) — rdzeń i szyny pracują już na pełnych 170 MHz!
        cfgr = RCC->CFGR;
        cfgr &= ~RCC_CFGR_HPRE_Msk;
        cfgr |= RCC_CFGR_HPRE_DIV1;
        RCC->CFGR = cfgr;

        // Krok 6: Aktualizacja globalnej zmiennej CMSIS SystemCoreClock i zwrot ustawionej częstotliwości w etl::expected.
        SystemCoreClock = config.sysclk_hz();

        return config.sysclk_hz();
    }

} // namespace drivers::clock
