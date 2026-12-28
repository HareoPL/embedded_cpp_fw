/// @file blinker.hpp
/// @brief Hardware-independent non-blocking LED blinker domain class.

#ifndef BLINKER_HPP_
#define BLINKER_HPP_

#include <cstdint>
#include "i_output_pin.hpp"

/// @brief Portable application-layer domain logic (zero MCU/CMSIS dependencies).
namespace app
{
    // Klasa nie dziedziczy po IOutputPin — ona go UŻYWA (kompozycja + Dependency Injection).
    /// @brief Non-blocking periodic output pin toggler driven by external millisecond timestamps.
    /// @note Depends only on interfaces::io::IOutputPin (DIP); 100% portable and host-testable.
    class Blinker
    {
        public:
            // Konstruktor przyjmuje referencję IOutputPin&, dzięki czemu Blinker zadziała zarówno z GpioPin na MCU, jak i z MockOutputPin w testach na PC.
            /// @brief Constructs a blinker bound to an output pin with a given toggle period.
            /// @param pin Reference to the output pin abstraction (must outlive the Blinker instance).
            /// @param period_ms Toggle interval in milliseconds (0 disables toggling).
            Blinker(interfaces::io::IOutputPin& pin, std::uint32_t period_ms) noexcept;

            // Kopiowanie i przenoszenie zablokowane (= delete), bo klasa trzyma referencję do konkretnego zasobu.
            /// @brief Copy construction is deleted.
            Blinker(const Blinker&) = delete;
            /// @brief Copy assignment is deleted.
            Blinker& operator=(const Blinker&) = delete;
            /// @brief Move construction is deleted.
            Blinker(Blinker&&) = delete;
            /// @brief Move assignment is deleted.
            Blinker& operator=(Blinker&&) = delete;

            // Nieblokująca aktualizacja — porównuje (now_ms - last_toggle_ms_) >= period_ms_.
            /// @brief Updates blinker state using the current monotonic timestamp.
            /// @param now_ms Current system time in milliseconds (unsigned wrap-around safe).
            /// @note Non-blocking; toggles the pin when elapsed time >= period_ms_ and period_ms_ > 0.
            /// @note The reference timestamp starts at 0, so the first toggle happens at the first call with now_ms >= period_ms.
            /// @note At most one toggle per call; a late call restarts the period from now_ms (missed periods are not replayed).
            /// @note Not ISR-safe: do not call concurrently with set_period_ms() on the same instance.
            void update(std::uint32_t now_ms) noexcept;

            /// @brief Changes the toggle interval at runtime.
            /// @param period_ms New toggle interval in milliseconds (0 disables toggling).
            /// @post The timestamp of the last toggle is kept, so the new period is measured from it.
            void set_period_ms(std::uint32_t period_ms) noexcept;

            /// @brief Returns the currently configured toggle interval.
            /// @return Toggle interval in milliseconds.
            [[nodiscard]] std::uint32_t period_ms() const noexcept;

        private:
            interfaces::io::IOutputPin& pin_;
            std::uint32_t period_ms_;
            std::uint32_t last_toggle_ms_{0U};
    };

} // namespace app

#endif  /* BLINKER_HPP_ */
