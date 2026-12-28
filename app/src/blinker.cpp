#include "blinker.hpp"

namespace app
{
    Blinker::Blinker(interfaces::io::IOutputPin& pin, std::uint32_t period_ms) noexcept
        : pin_{pin}, period_ms_{period_ms} // referencja pin_ musi zostac przypisana odrazu na liscie nie w ciele.
    {

    }

    void Blinker::update(std::uint32_t now_ms) noexcept
    {
        if (period_ms_ == 0U)
        {
            return;
        }


        if((now_ms - last_toggle_ms_) >= period_ms_)
        {
            pin_.toggle();
            last_toggle_ms_ = now_ms;
        }
    }

    void Blinker::set_period_ms(std::uint32_t period_ms) noexcept
    {
        period_ms_ = period_ms;
    }

    std::uint32_t Blinker::period_ms() const noexcept
    {
        return period_ms_;
    }
}
