#include "delete_objects_tool.hpp"

#include <algorithm>

#include "kiki/ui.hpp"
#include "verlet/verlet_app.hpp"

namespace verlet
{
void DeleteObjectsTool::Tick()
{
    if (app_.GetUi().MouseClicked(kiki::ButtonId::Left) && !app_.GetUi().WantsMouse())
    {
        app_.solver.DeleteObjectsInRadius(app_.GetMousePositionInWorldCoordinates(), delete_radius_);
    }
}

void DeleteObjectsTool::DrawInWorld()
{
    auto& painter = app_.GetPainter();
    painter.DrawObject(app_.GetMousePositionInWorldCoordinates(), {255, 0, 0, 127}, delete_radius_ + Vec2f{});
}

void DeleteObjectsTool::DrawGUI(kiki::Context& ui)
{
    ui.Text("Left click to delete objects");
    ui.Drag("Delete radius (world units)", delete_radius_, 0.1, 0.f).Apply(delete_radius_);
    delete_radius_ = std::max(delete_radius_, 0.f);
}
}  // namespace verlet
