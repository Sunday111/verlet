#include "spawn_color_strategy_rainbow.hpp"

#include "edt/math/math.hpp"
#include "kiki/ui.hpp"
#include "verlet/verlet_app.hpp"

namespace verlet
{
[[nodiscard]] ObjectColorFunction SpawnColorStrategyRainbow::GetColorFunction()
{
    return [t = edt::Math::DegToRad(phase_degrees_) +
                frequency_ * GetApp().GetTimeSeconds()]([[maybe_unused]] const VerletObject& object)
    {
        auto rgb = edt::Math::GetRainbowColors(t);
        Vec4<uint8_t> c;
        c.x() = rgb.x();
        c.y() = rgb.y();
        c.z() = rgb.z();
        c.w() = 255;
        return c;
    };
}

void SpawnColorStrategyRainbow::DrawGUI(kiki::Context& ui)
{
    ui.Slider("Phase (deg)", phase_degrees_, 0.f, 180.f).Apply(phase_degrees_);
    ui.Drag("Frequency (rad/s)", frequency_, 0.05f, 0.f, 2.f).Apply(frequency_);
    frequency_ = std::max(frequency_, 0.f);
}
}  // namespace verlet
