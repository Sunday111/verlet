#pragma once

#include "refl/get_type_info.hpp"
#include "verlet/coloring/object_color_function.hpp"

namespace kiki
{
class Context;
}

namespace verlet
{
class VerletApp;
class SpawnColorStrategy
{
public:
    explicit SpawnColorStrategy(const VerletApp& app) : app_{&app} {}
    virtual ~SpawnColorStrategy() = default;
    [[nodiscard]] virtual ObjectColorFunction GetColorFunction() = 0;
    [[nodiscard]] virtual const refl::Type& GetType() const = 0;
    virtual void DrawGUI(kiki::Context&) {}

    [[nodiscard]] const VerletApp& GetApp() const { return *app_; }

private:
    const VerletApp* app_ = nullptr;
};
}  // namespace verlet
