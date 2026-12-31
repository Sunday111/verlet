#include "verlet/object.hpp"
#include "verlet/tools/tool.hpp"

namespace verlet
{
class SpawnObjectsTool : public Tool
{
public:
    using Tool::Tool;
    void Tick() override;
    void DrawGUI(kiki::Context&) override;
    void ClearObjectReferences() override { previous_spawned_ = kInvalidObjectId; }
    [[nodiscard]] ToolType GetToolType() const override { return ToolType::SpawnObjects; }

private:
    bool spawn_movable_objects_ = true;
    bool link_spawned_to_previous_ = false;
    bool stabilize_chain_ = true;
    ObjectId previous_spawned_;
};
}  // namespace verlet
