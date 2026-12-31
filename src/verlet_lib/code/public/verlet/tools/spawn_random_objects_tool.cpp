#include "spawn_random_objects_tool.hpp"

#include <algorithm>

#include "kiki/ui.hpp"
#include "verlet/verlet_app.hpp"

namespace verlet
{

void SpawnRandomObjectsTool::DrawGUI(kiki::Context& ui)
{
    ui.Text("Fills the world with objects moving in random directions");

    const auto maximum = std::max(app_.max_objects_count_, params_.count);
    ui.Slider("Count", params_.count, size_t{}, maximum, true).Apply(params_.count);
    ui.Input("Seed", params_.seed).Apply(params_.seed);

    ui.Drag("Max speed (world units/s)", params_.max_speed, 0.5f, 0.f, 240.f).Apply(params_.max_speed);
    ui.Checkbox("Movable", params_.movable).Apply(params_.movable);
}

size_t SpawnRandomObjectsTool::Spawn()
{
    return SpawnRandomObjects(app_.solver, params_, app_.RemainingObjectBudget());
}

size_t SpawnRandomObjectsTool::ReplaceAll()
{
    app_.DeleteAllObjects();
    return SpawnRandomObjects(app_.solver, params_, app_.max_objects_count_);
}

}  // namespace verlet
