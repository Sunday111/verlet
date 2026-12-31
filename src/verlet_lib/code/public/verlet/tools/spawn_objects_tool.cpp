#include "spawn_objects_tool.hpp"

#include "kiki/ui.hpp"
#include "verlet/verlet_app.hpp"

namespace verlet
{

void SpawnObjectsTool::Tick()
{
    if (app_.GetUi().MouseClicked(kiki::ButtonId::Left) && !app_.GetUi().WantsMouse())
    {
        if (app_.RemainingObjectBudget() == 0) return;
        const auto mouse_position = app_.GetMousePositionInWorldCoordinates();

        auto rgb = edt::Math::GetRainbowColors(app_.GetTimeSeconds());

        if (!app_.solver.objects.Contains(previous_spawned_)) ClearObjectReferences();

        auto [spawned_object_id, new_object] = app_.solver.objects.Alloc();
        new_object.position = mouse_position;
        new_object.old_position = mouse_position;
        new_object.color.x() = rgb.x();
        new_object.color.y() = rgb.y();
        new_object.color.z() = rgb.z();
        new_object.color.w() = 255;
        new_object.movable = spawn_movable_objects_;

        if (link_spawned_to_previous_ && previous_spawned_.IsValid())
        {
            auto& previous_object = app_.solver.objects.Get(previous_spawned_);

            const float target_distance = previous_object.GetRadius() + new_object.GetRadius();
            app_.solver.CreateLink(spawned_object_id, previous_spawned_, target_distance);

            // if spawned object is movable spawn it nearby the object it links to
            if (new_object.movable)
            {
                const Vec2f displacement = new_object.position - previous_object.position;
                const float distance = std::sqrt(displacement.SquaredLength());
                const float zero_distance = static_cast<float>(distance == 0.f);
                const Vec2f dir = (displacement + Vec2f{zero_distance, 0.f}) / (distance + zero_distance);
                new_object.position = previous_object.position + dir * target_distance * 1.001f;
                new_object.old_position = new_object.position;
            }

            if (stabilize_chain_)
            {
                app_.solver.StabilizeChain(spawned_object_id);
            }
        }

        previous_spawned_ = spawned_object_id;
    }
}

void SpawnObjectsTool::DrawGUI(kiki::Context& ui)
{
    ui.Text("Use left mouse button to spawn objects");
    ui.Checkbox("Spawn movable objects", spawn_movable_objects_).Apply(spawn_movable_objects_);
    ui.Checkbox("Link to previous", link_spawned_to_previous_).Apply(link_spawned_to_previous_);

    if (link_spawned_to_previous_)
    {
        ui.Checkbox("Stabilize chain", stabilize_chain_).Apply(stabilize_chain_);
    }
}

}  // namespace verlet
