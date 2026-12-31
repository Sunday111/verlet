#include "instance_painter.hpp"

#include "klvk/rendering/instanced_sprite_renderer_2d.hpp"
#include "klvk/texture/procedural_texture_generator.hpp"

namespace verlet
{

InstancedPainter::InstancedPainter() = default;
InstancedPainter::~InstancedPainter() = default;

void InstancedPainter::Initialize(klvk::rhi::Graphics& gpu)
{
    constexpr auto size = Vec2<size_t>{} + 128;
    renderer_ = std::make_unique<klvk::InstancedSpriteRenderer2d>(
        gpu,
        size.Cast<uint32_t>(),
        klvk::ProceduralTextureGenerator::CircleMask(size, 2));
}

const klvk::rhi::Texture& InstancedPainter::GetParticleTexture() const
{
    return renderer_->GetMask();
}

void InstancedPainter::Clear()
{
    renderer_->Clear();
}

void InstancedPainter::DrawObject(const Vec2f& translation, const Vec4<uint8_t>& color, const Vec2f scale)
{
    renderer_->Add(translation, color, scale);
}

void InstancedPainter::Render(const Mat3f& world_to_view)
{
    renderer_->Render(world_to_view);
}

}  // namespace verlet
