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
class VerletObject;
class TickColorStrategy
{
public:
    explicit TickColorStrategy(VerletApp& app) : app_{&app} {}
    virtual ~TickColorStrategy() = default;

    virtual ObjectColorFunction GetColorFunction() = 0;
    [[nodiscard]] virtual const refl::Type& GetType() const = 0;
    virtual void DrawGUI(kiki::Context&) {}

protected:
    [[nodiscard]] VerletApp& GetApp() const { return *app_; }

private:
    VerletApp* app_;
};
}  // namespace verlet
