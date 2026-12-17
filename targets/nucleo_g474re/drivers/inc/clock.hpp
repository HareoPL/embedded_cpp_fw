/// @file clock.hpp
/// @brief Compile-time validated PLL clock configuration model for STM32G474RE.

#ifndef CLOCK_HPP_
#define CLOCK_HPP_

#include <cstdint>
#include <etl/expected.h>


// Nazwany namespace (przestrzeń nazw) w pliku .hpp:
// wszystkie typy i stałe w środku będą dostępne jako drivers::PllR, drivers::PllConfig itd.,
// dzięki czemu nie wejdą w konflikt z makrami i nazwami z CMSIS (stm32g4xx.h).
/// @brief Target-specific bare-metal CMSIS peripheral drivers for NUCLEO-G474RE.
namespace drivers::clock {

// enum class (silnie typowany enum z C++11) z jawnym typem bazowym (: std::uint8_t):
// - wartości nie "wylewają się" globalnie (piszemy PllR::Div2, a nie samo Div2),
// - nie zamienia się niejawnie w int (nie da się przypadkiem wpisać np. R = 3),
// - ma gwarantowany rozmiar 1 bajtu (uint8_t).
/// @brief Legal main PLL R output division factors (RM0440, RCC_PLLCFGR::PLLR).
enum class PllR : std::uint8_t {
    Div2 = 2U, ///< Divide VCO output by 2.
    Div4 = 4U, ///< Divide VCO output by 4.
    Div6 = 6U, ///< Divide VCO output by 6.
    Div8 = 8U, ///< Divide VCO output by 8.
};

// W C++ samo "struct PllConfig { ... };" tworzy typ (bez "typedef struct" jak w C).
// Struktura może zawierać razem: stałe (static constexpr), pola danych oraz metody (funkcje).
/// @brief Compile-time STM32G474RE HSE-to-PLL configuration and hardware limit validator.
/// @note Validates PLLM, PLLN, PLLR, VCO input/output, and Range 1 Boost SYSCLK limits (RM0440 / DS12288).
struct PllConfig {
    // static constexpr wewnątrz struct (limity STM32G474RE z RM0440 / DS12288):
    // - "static" znaczy: stała należy do TYPU PllConfig, a NIE do każdego obiektu (0 B w sizeof),
    // - "constexpr" znaczy: wartość znana w czasie kompilacji (zastępuje #define z C),
    // - nawiasy "{...}" to inicjalizacja klamrowa, która blokuje ciche obcinanie liczb (narrowing).
    static constexpr std::uint8_t  kMinM{1U};
    static constexpr std::uint8_t  kMaxM{16U};
    static constexpr std::uint8_t  kMinN{8U};
    static constexpr std::uint8_t  kMaxN{127U};

    static constexpr std::uint32_t kMinVcoInHz{2'660'000U};
    static constexpr std::uint32_t kMaxVcoInHz{16'000'000U};
    static constexpr std::uint64_t kMinVcoOutHz{96'000'000ULL};
    static constexpr std::uint64_t kMaxVcoOutHz{344'000'000ULL};
    static constexpr std::uint32_t kMaxSysclkHz{170'000'000U};

    // Pola danych struktury z wartościami domyślnymi w klamrach "{}":
    // dzięki temu nowo utworzony obiekt nigdy nie ma losowych śmieci z pamięci.
    std::uint32_t hse_hz{};          ///< External HSE crystal frequency in Hz.
    std::uint8_t  m{};               ///< Input prescaler PLLM (1..16).
    std::uint8_t  n{};               ///< VCO multiplier PLLN (8..127).
    PllR          r{PllR::Div2};     ///< Main system clock divider PLLR (2, 4, 6, or 8).

    // Metoda (funkcja składowa) struktury:
    // - [[nodiscard]] : ostrzeżenie kompilatora, jeśli ktoś wywoła metodę i zignoruje wynik,
    // - constexpr     : kompilator potrafi policzyć wynik już na etapie kompilacji (np. w static_assert),
    // - const (na końcu): obietnica, że metoda NIE modyfikuje pól obiektu (odpowiednik "const PllConfig* self" w C),
    // - noexcept      : obietnica, że metoda nigdy nie rzuci wyjątku C++ (dokumentacja intencji).
    /// @brief Computes PLL VCO input frequency (f_HSE / M).
    /// @return VCO input frequency in Hz, or 0 if M is zero.
    [[nodiscard]] constexpr std::uint32_t vco_in_hz() const noexcept {
        if (m == 0U) {
            return 0U;
        }
        return hse_hz / m;
    }

    // static_cast<std::uint64_t>(...) to bezpieczny odpowiednik rzutowania (uint64_t) z C.
    // Używamy 64 bitów przy mnożeniu, aby uniknąć przepełnienia uint32_t dla skrajnych wartości.
    /// @brief Computes PLL VCO output frequency ((f_HSE / M) * N).
    /// @return VCO output frequency in Hz.
    [[nodiscard]] constexpr std::uint64_t vco_out_hz() const noexcept {
        return static_cast<std::uint64_t>(vco_in_hz()) * n;
    }

    /// @brief Computes resulting SYSCLK frequency (f_VCO_OUT / R).
    /// @return System clock frequency in Hz, or 0 if R is zero.
    [[nodiscard]] constexpr std::uint32_t sysclk_hz() const noexcept {
        // Tutaj "const auto" jest dobrą praktyką, bo typ (std::uint32_t) widać od razu po prawej stronie.
        const auto r_div = static_cast<std::uint32_t>(r);
        if (r_div == 0U) {
            return 0U;
        }
        return static_cast<std::uint32_t>(vco_out_hz() / r_div);
    }

    /// @brief Validates all PLL dividers and intermediate frequencies against STM32G474RE limits.
    /// @return True if configuration is exact and within RM0440 / DS12288 Range 1 Boost limits.
    [[nodiscard]] constexpr bool is_valid() const noexcept {
        const auto r_div = static_cast<std::uint32_t>(r);
        if (r_div == 0U) {
            return false;
        }

        // Uwaga na short-circuit (&&): jeśli m < 1 (np. m == 0), prawa strona (hse_hz % m) się NIE wykona.
        const bool m_ok = (m >= kMinM) && (m <= kMaxM) && ((hse_hz % m) == 0U);
        const bool n_ok = (n >= kMinN) && (n <= kMaxN);

        // Tu świadomie piszemy jawny typ (std::uint32_t / std::uint64_t) zamiast auto,
        // bo szerokość bitowa ma znaczenie i nie widać jej bezpośrednio po prawej stronie "=".
        const std::uint32_t vco_in    = vco_in_hz();
        const bool          vco_in_ok = (vco_in >= kMinVcoInHz) && (vco_in <= kMaxVcoInHz);

        const std::uint64_t vco_out    = vco_out_hz();
        const bool          vco_out_ok = (vco_out >= kMinVcoOutHz) && (vco_out <= kMaxVcoOutHz);

        const bool sysclk_ok = (sysclk_hz() <= kMaxSysclkHz) && ((vco_out % r_div) == 0U);

        return m_ok && n_ok && vco_in_ok && vco_out_ok && sysclk_ok;
    }
};

// inline constexpr (od C++17):
// pozwala zdefiniować stałą w pliku nagłówkowym .hpp dołączanym do wielu plików .cpp
// bez błędu linkera "multiple definition" (wszystkie pliki dzielą tę samą jedną definicję).
// Inicjalizacja po nazwach pól (.hse_hz = ...) to C++20 designated initializers —
// kolejność pól MUSI zgadzać się z kolejnością deklaracji w struct PllConfig.
/// @brief Default 170 MHz PLL preset for NUCLEO-G474RE (24 MHz HSE: M=6, N=85, R=2).
inline constexpr PllConfig kClock170MHz{
    .hse_hz = 24'000'000U,
    .m      = 6U,
    .n      = 85U,
    .r      = PllR::Div2,
};

// static_assert: sprawdzenie w czasie kompilacji (0 B Flash, 0 cykli CPU na MCU).
// Jeśli ktokolwiek wpisze błędny dzielnik (np. .n = 84U), kompilacja przerwie się z poniższym komunikatem.
static_assert(kClock170MHz.is_valid(), "kClock170MHz violates STM32G474RE PLL/VCO limits (RM0440/DS12288)");
static_assert(kClock170MHz.sysclk_hz() == 170'000'000U, "kClock170MHz must produce exactly 170 MHz SYSCLK");

/// @brief Error codes returned by system clock configuration routines.
enum class Error : std::uint8_t{
    InvalidConfig = 1U, ///< Provided PllConfig violates STM32G474RE hardware limits.
    HseTimeout,         ///< HSE oscillator failed to stabilize (HSERDY timeout).
    PllTimeout,         ///< Main PLL failed to stop or lock (PLLRDY timeout).
    SwitchTimeout,      ///< Voltage scaling, Flash latency, or SYSCLK switch timed out.
};

/// @brief Result type carrying the configured SYSCLK frequency in Hz on success, or an Error.
using Result = etl::expected<std::uint32_t, Error>;

/// @brief Configures STM32G474RE power scaling, Flash wait states, HSE, PLL, and SYSCLK.
/// @param config Validated HSE-to-PLL divider configuration (e.g. kClock170MHz).
/// @return Configured SYSCLK frequency in Hz on success, or Error on validation/hardware timeout.
/// @pre Must be called from thread mode during startup before enabling peripherals that depend on SYSCLK.
/// @post Updates CMSIS SystemCoreClock on success. Blocking, non-ISR-safe.
/// @note Performs two-step AHB prescaler ramp (HPRE /2 -> /1) for frequencies above 80 MHz (RM0440).
[[nodiscard]] Result configure_system_clock(const PllConfig& config) noexcept;



} // namespace drivers::clock

#endif /* CLOCK_HPP_ */
