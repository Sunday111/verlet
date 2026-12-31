#include <optional>

#include "edt/math/matrix.hpp"
#include "tool.hpp"
#include "verlet/object.hpp"

namespace verlet
{
using namespace edt::lazy_matrix_aliases;  // NOLINT

class MoveObjectsTool : public Tool
{
public:
    struct HeldObject
    {
        ObjectId index{};
        bool was_movable{};
    };

    using Tool::Tool;
    ~MoveObjectsTool() override;
    void Tick() override;
    void DrawGUI(kiki::Context&) override;
    void ClearObjectReferences() override
    {
        held_object_.reset();
        lmb_hold = false;
    }
    [[nodiscard]] ToolType GetToolType() const override { return ToolType::MoveObjects; }

private:
    void ReleaseObject(const Vec2f& mouse_position);
    [[nodiscard]] ObjectId FindObject(const Vec2f& mouse_position) const;

private:
    bool lmb_hold = false;
    std::optional<HeldObject> held_object_;
};
}  // namespace verlet
