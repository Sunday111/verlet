#pragma once

#include <memory>

#include "edt/math/matrix.hpp"

namespace klvk
{
namespace rhi
{
class Texture;
class Graphics;
}  // namespace rhi
class InstancedSpriteRenderer2d;
}  // namespace klvk

namespace verlet
{

using namespace edt::lazy_matrix_aliases;  // NOLINT

// Collects circles (position, radius, color) every frame and draws them
// in one instanced draw call through klvk.
class InstancedPainter
{
public:
    InstancedPainter();
    InstancedPainter(InstancedPainter&&) = delete;
    InstancedPainter(const InstancedPainter&) = delete;
    ~InstancedPainter();

    void Initialize(klvk::rhi::Graphics& gpu);
    [[nodiscard]] const klvk::rhi::Texture& GetParticleTexture() const;

    void Clear();
    void DrawObject(const Vec2f& translation, const Vec4<uint8_t>& color, const Vec2f scale);

    void Render(const Mat3f& world_to_view);

private:
    std::unique_ptr<klvk::InstancedSpriteRenderer2d> renderer_;
};

}  // namespace verlet
