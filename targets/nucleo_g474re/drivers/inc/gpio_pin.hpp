/// @file gpio_pin.hpp
/// @brief Bare-metal CMSIS digital output pin driver for STM32G474RE.

#ifndef GPIO_PIN_HPP_
#define GPIO_PIN_HPP_

#include <cstdint>

#include "i_output_pin.hpp"

// Przestrzeń nazw sterownika GPIO — niezależna od makr CMSIS (stm32g4xx.h dołączamy dopiero w .cpp).
/// @brief Bare-metal CMSIS GPIO drivers for NUCLEO-G474RE.
namespace drivers::gpio
{
    /// @brief STM32G474RE GPIO port identifier (RM0440, RCC_AHB2ENR / GPIOA..GPIOG).
    enum class Port : std::uint8_t {            // RM0440 -> GPIO
         A = 0U, ///< Port A (GPIOA).
         B,      ///< Port B (GPIOB).
         C,      ///< Port C (GPIOC).
         D,      ///< Port D (GPIOD).
         E,      ///< Port E (GPIOE).
         F,      ///< Port F (GPIOF).
         G       ///< Port G (GPIOG).
    };

    /// @brief GPIO output stage driver type (RM0440, GPIOx_OTYPER).
    enum class OutputType : std::uint8_t {      // RM0440 -> GPIOx_OTYPER
        PushPull    = 0U, ///< Push-pull output stage (reset state).
        OpenDrain   = 1U  ///< Open-drain output stage.
    };

    /// @brief GPIO output slew-rate / speed setting (RM0440, GPIOx_OSPEEDR).
    enum class Speed : std::uint8_t {           // RM0440 -> GPIOx_OSPEEDR
        Low         = 0b00U, ///< Low speed.
        Medium      = 0b01U, ///< Medium speed.
        High        = 0b10U, ///< High speed.
        VeryHigh    = 0b11U  ///< Very high speed.
    };

    /// @brief GPIO internal pull-up / pull-down resistor configuration (RM0440, GPIOx_PUPDR).
    enum class Pull : std::uint8_t {            // RM0440 -> GPIOx_PUPDR
         None       = 0b00U, ///< No pull-up, no pull-down.
         Up         = 0b01U, ///< Internal pull-up enabled.
         Down       = 0b10U  ///< Internal pull-down enabled.
    };

    // Struktura konfiguracyjna z wartościami domyślnymi — dzięki temu w konstruktorze można pominąć
    // trzeci argument lub podać tylko wybrane pola przez C++20 designated initializers ({.initial_high = true}).
    /// @brief Configuration parameters for a digital output pin.
    struct OutputConfig {
        OutputType output_type{OutputType::PushPull}; ///< Output driver type (push-pull or open-drain).
        Speed      speed{Speed::Low};                 ///< Output slew-rate speed.
        Pull       pull{Pull::None};                  ///< Internal pull resistor configuration.
        bool       initial_high{false};               ///< Initial logic level driven before enabling output mode.
    };

    // Dziedziczenie publiczne po interfejsie IOutputPin:
    // - ": public interfaces::io::IOutputPin" oznacza, że GpioPin spełnia kontrakt IOutputPin (DIP),
    // - "final" blokuje dalsze dziedziczenie po GpioPin i pozwala kompilatorowi na dewirtualizację wywołań.
    /// @brief Concrete STM32G474RE digital output pin driver implementing IOutputPin.
    /// @note Non-copyable and non-movable hardware resource handle; configures registers in constructor (RAII).
    class GpioPin final : public interfaces::io::IOutputPin {
        public:
            // Konstruktor inicjalizuje zegar portu i rejestry GPIO od razu przy tworzeniu obiektu (RAII).
            // Uwaga: twórz obiekt wewnątrz main() po konfiguracji zegarów, a nie jako zmienną globalną.
            /// @brief Constructs and configures a GPIO pin as a digital output.
            /// @param port Target GPIO port (Port::A .. Port::G).
            /// @param pin_number Pin index within the port (0..15). Out-of-range values leave hardware untouched.
            /// @param config Output electrical settings and initial logic level (defaults to push-pull, low speed, no pull, low).
            /// @pre System clocks should be initialized; call from thread mode (non-ISR-safe due to RCC->AHB2ENR RMW).
            /// @post Enables port clock, sets initial BSRR state, configures OTYPER/OSPEEDR/PUPDR, then switches MODER to output.
            GpioPin(Port port, std::uint8_t pin_number, const OutputConfig& config = {}) noexcept;

            // "= delete" usuwa kopiowanie i przenoszenie — fizycznego pinu nie wolno zduplikować w dwóch obiektach.
            /// @brief Copy construction is deleted (unique hardware resource).
            GpioPin(const GpioPin&) = delete;
            /// @brief Copy assignment is deleted (unique hardware resource).
            GpioPin& operator=(const GpioPin&) = delete;
            /// @brief Move construction is deleted (unique hardware resource).
            GpioPin(GpioPin&&) = delete;
            /// @brief Move assignment is deleted (unique hardware resource).
            GpioPin& operator=(GpioPin&&) = delete;

            // "override" sprawdza w czasie kompilacji, że metoda faktycznie nadpisuje metodę virtual z klasy bazowej.
            /// @brief Default destructor (pin remains in its configured hardware state).
            ~GpioPin() override = default;

            /// @brief Drives the output pin to logical high level.
            /// @note Uses atomic GPIOx_BSRR write (RM0440). ISR-safe.
            void set_high() noexcept override;

            /// @brief Drives the output pin to logical low level.
            /// @note Uses atomic GPIOx_BSRR reset write (RM0440). ISR-safe.
            void set_low() noexcept override;

            /// @brief Toggles the current output pin state.
            /// @note Reads ODR and updates state atomically via BSRR; not atomic across concurrent writers to the same pin.
            void toggle() noexcept override;

            /// @brief Reads the current output state of the pin from ODR.
            /// @return True if the pin output latch is logical high, false otherwise (or if pin configuration is invalid).
            /// @note ISR-safe.
            [[nodiscard]] bool is_high() const noexcept override;

        private:
            // Pola prywatne z podkreśleniem na końcu — ukryte przed użytkownikiem klasy (enkapsulacja).
            Port port_;
            std::uint8_t  pin_number_;
            std::uint32_t pin_mask_;
    };

} // namespace drivers::gpio

#endif  /* GPIO_PIN_HPP_ */

