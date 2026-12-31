#pragma once

#include "klvk/integral_aliases.hpp"

namespace kiki
{
class Context;
}

namespace verlet
{
class VerletApp;

enum class ToolType : u8
{
    SpawnObjects,
    MoveObjects,
    DeleteObjects,
    SpawnRandomObjects
};

class Tool
{
public:
    explicit Tool(VerletApp& app) : app_(app) {}
    virtual ~Tool() = default;
    virtual void Tick() {}
    virtual void DrawInWorld() {}
    virtual void DrawGUI(kiki::Context&) {}
    virtual void ClearObjectReferences() {}
    [[nodiscard]] virtual ToolType GetToolType() const = 0;

protected:
    VerletApp& app_;  // NOLINT
};
}  // namespace verlet
