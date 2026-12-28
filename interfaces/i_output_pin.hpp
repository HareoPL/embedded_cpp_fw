/// @file i_output_pin.hpp
/// @brief Hardware-independent digital output pin interface (DIP contract).

#ifndef I_OUTPUT_PIN_HPP_
#define I_OUTPUT_PIN_HPP_

// Przestrzeń nazw dla abstrakcyjnych kontraktów I/O (zero zależności od CMSIS / STM32).
/// @brief Hardware-independent digital I/O interfaces.
namespace interfaces::io {

    // Klasa interfejsowa: zawiera wyłącznie metody czysto wirtualne (= 0) i brak pól danych.
    // Nie da się utworzyć samego obiektu IOutputPin — służy jako kontrakt dla sterowników (GpioPin) i mocków.
    /// @brief Abstract contract for a single digital output pin.
    class IOutputPin {
    public:
        // Wirtualny destruktor z "= default" (domyślna, pusta realizacja wygenerowana przez kompilator).
        /// @brief Virtual default destructor.
        virtual ~IOutputPin() = default;

        // "virtual ... = 0" oznacza metodę czysto wirtualną (klasa pochodna MUSI ją zaimplementować).
        // "noexcept" gwarantuje brak wyjątków C++ (zarówno na MCU z -fno-exceptions, jak i w testach na hoście).
        /// @brief Drives the output pin to logical high level.
        virtual void set_high() noexcept = 0;

        /// @brief Drives the output pin to logical low level.
        virtual void set_low() noexcept = 0;

        /// @brief Toggles the current output pin state.
        virtual void toggle() noexcept = 0;

        // "[[nodiscard]]" wymusza użycie zwracanej wartości; "const" za metodą gwarantuje brak modyfikacji obiektu.
        /// @brief Reads the current output state of the pin.
        /// @return True if the pin output is logical high, false otherwise.
        [[nodiscard]] virtual bool is_high() const noexcept = 0;
    };

} // namespace interfaces::io

#endif  /* I_OUTPUT_PIN_HPP_ */
