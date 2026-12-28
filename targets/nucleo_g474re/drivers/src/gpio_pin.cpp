#include "gpio_pin.hpp"
#include "stm32g4xx.h"
#include <cstdint>
namespace
{
    constexpr std::uint32_t kMaxPinNumber{15U};
    constexpr std::uint32_t kModeOutput{0x01U};   //  wartość 2-bitowa dla trybu Output w GPIOx_MODER
    constexpr std::uint32_t kTwoBitMask{0x03U};   //  maska 2-bitowa dla MODER / OSPEEDR / PUPDR
    constexpr std::uint32_t kBsrrResetShift{16U}; //  przesunięcie bitów BRy w rejestrze GPIOx_BSRR

    [[nodiscard]] GPIO_TypeDef* port_to_regs(drivers::gpio::Port port) noexcept
    {
        using enum drivers::gpio::Port;

        switch (port)
        {
        case A:
            return GPIOA;
        case B:
            return GPIOB;
        case C:
            return GPIOC;
        case D:
            return GPIOD;
        case E:
            return GPIOE;
        case F:
            return GPIOF;
        case G:
            return GPIOG;

        default:
            return nullptr;
        }
    }

    void enable_port_clock(drivers::gpio::Port port) noexcept
    {
        // Weryfikacja przy kompilacji, że bity w tym MCU faktycznie są ciągłe
        static_assert((RCC_AHB2ENR_GPIOAEN << 0U) == RCC_AHB2ENR_GPIOAEN);
        static_assert((RCC_AHB2ENR_GPIOAEN << 1U) == RCC_AHB2ENR_GPIOBEN);
        static_assert((RCC_AHB2ENR_GPIOAEN << 2U) == RCC_AHB2ENR_GPIOCEN);
        static_assert((RCC_AHB2ENR_GPIOAEN << 3U) == RCC_AHB2ENR_GPIODEN);
        static_assert((RCC_AHB2ENR_GPIOAEN << 4U) == RCC_AHB2ENR_GPIOEEN);
        static_assert((RCC_AHB2ENR_GPIOAEN << 5U) == RCC_AHB2ENR_GPIOFEN);
        static_assert((RCC_AHB2ENR_GPIOAEN << 6U) == RCC_AHB2ENR_GPIOGEN);

        const auto bit_pos = static_cast<std::uint32_t>(port);

        RCC->AHB2ENR |= (RCC_AHB2ENR_GPIOAEN << bit_pos);

        // Dummy readback — gwarantuje aktywację zegara przed zapisem do GPIOx
        [[maybe_unused]] const std::uint32_t delay = RCC->AHB2ENR;
    }

    // Referencja "volatile std::uint32_t& reg" wiąże się bezpośrednio z rejestrem MMIO z CMSIS (__IO uint32_t).
    // Kopia "temp" NIE jest volatile, żeby wykonać operacje bitowe w szybkim rejestrze CPU i zrobić
    // dokładnie jeden fizyczny odczyt oraz jeden fizyczny zapis do sprzętu (bez stanów pośrednich).
    void write_2bit_field(volatile std::uint32_t& reg, std::uint32_t shift, std::uint32_t value) noexcept
    {
        std::uint32_t temp = reg;
        temp &= ~(kTwoBitMask << shift);
        temp |= (value & kTwoBitMask) << shift;
        reg = temp;
    }
}

namespace drivers::gpio
{
    // Lista inicjalizacyjna konstruktora (: port_{port}, ...) tworzy pola od razu z właściwymi wartościami
    // jeszcze PRZED wejściem w ciało { ... }. Kolejność na liście powinna odpowiadać kolejności pól w klasie.
    GpioPin::GpioPin(Port port, std::uint8_t pin_number, const OutputConfig& config) noexcept
        : port_{port}, // lista inicjalizacyjna
        pin_number_{pin_number},
        pin_mask_{(pin_number <= kMaxPinNumber) ? (1UL << pin_number) : 0U}
    { // cialo konstruktora
        GPIO_TypeDef* gpio_ptr = port_to_regs(port_);

        if (pin_mask_ == 0U || gpio_ptr == nullptr || pin_number_ > kMaxPinNumber)
        {
            return ;
        }

        enable_port_clock(port_);

        // Najpierw ustawiamy stan wyjścia przez BSRR (bez wywoływania metod virtual w konstruktorze)
        // i parametry elektryczne (OTYPER/OSPEEDR/PUPDR), a dopiero na końcu przełączamy MODER w Output,
        // dzięki czemu unikamy glitcha na pinie przy starcie.
        if(config.initial_high)
        {
            gpio_ptr->BSRR = pin_mask_;
        }else
        {
            gpio_ptr->BSRR = pin_mask_ << kBsrrResetShift;
        }

        const std::uint32_t shift_2bit = static_cast<std::uint32_t>(pin_number_) * 2U;

        if(config.output_type == OutputType::OpenDrain)
        {
            gpio_ptr-> OTYPER |= pin_mask_;      // 1: Output open-drain
        }else
        {
             gpio_ptr->OTYPER &= ~(pin_mask_);  // 0: Output push-pull (reset state)
        }

        write_2bit_field(gpio_ptr->OSPEEDR, shift_2bit, static_cast<std::uint32_t>(config.speed));

        write_2bit_field(gpio_ptr->PUPDR, shift_2bit, static_cast<std::uint32_t>(config.pull));

        write_2bit_field(gpio_ptr->MODER, shift_2bit, kModeOutput);
    }

    void GpioPin::set_high() noexcept
    {
        GPIO_TypeDef* gpio_ptr = port_to_regs(port_);
        if(gpio_ptr == nullptr)
        {
            return;
        }

        gpio_ptr->BSRR = pin_mask_;
    }

    void GpioPin::set_low() noexcept
    {
        GPIO_TypeDef* gpio_ptr = port_to_regs(port_);
        if(gpio_ptr == nullptr)
        {
            return;
        }

        gpio_ptr->BSRR = pin_mask_ << kBsrrResetShift;
    }

    void GpioPin::toggle() noexcept
    {
        if(is_high())
        {
            set_low();
        }else
        {
            set_high();
        }

    }

    bool GpioPin::is_high() const noexcept
    {
        const auto* gpio_ptr = port_to_regs(port_);

        return (gpio_ptr != nullptr) && ((gpio_ptr->ODR & pin_mask_) != 0U);
    }
}
