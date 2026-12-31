#include "app_gui.hpp"

#include <algorithm>
#include <array>
#include <exception>
#include <thread>

#include "kiki/ui.hpp"
#include "klvk/error_handling.hpp"
#include "klvk/platform/file_dialog.hpp"
#include "klvk/vulkan/texture.hpp"
#include "verlet/coloring/spawn_color/spawn_color_strategy.hpp"
#include "verlet/coloring/tick_color/tick_color_strategy.hpp"
#include "verlet/coloring/tick_color/tick_color_strategy_velocity.hpp"
#include "verlet/emitters/burst_emitter.hpp"
#include "verlet/emitters/emitter.hpp"
#include "verlet/emitters/flat_emitter.hpp"
#include "verlet/emitters/radial_emitter.hpp"
#include "verlet/tools/delete_objects_tool.hpp"
#include "verlet/tools/move_objects_tool.hpp"
#include "verlet/tools/spawn_objects_tool.hpp"
#include "verlet/tools/spawn_random_objects_tool.hpp"
#include "verlet/tools/tool.hpp"
#include "verlet/verlet_app.hpp"
#include "window_size_limits.hpp"

namespace verlet
{
namespace
{
constexpr float kInspectorGap = 8.f;

float SidebarWidth(kiki::Context& ui)
{
    return std::min(ui.Size().x(), std::max(160.f, ui.Measure("Objects: 0000000").x() + 32.f * ui.Scale()));
}
}  // namespace

void AppGUI::GuiText(std::string_view text)
{
    app_->GetUi().Text(text);
}

void AppGUI::Render()
{
    auto& ui = app_->GetUi();
    if (app_->tool_ && ui.KeyPressed(kiki::Key::Escape) && !ui.WantsKeyboard() && !ui.HasModal())
    {
        app_->tool_.reset();
    }

    Sidebar();
    if (inspector_open_) InspectorWindow();
    if (particle_texture_open_)
    {
        const klvk::Texture& texture = app_->GetParticleTexture();
        particle_texture_viewer_.Draw(
            *app_,
            texture.GetView(),
            texture.GetSize(),
            "Circle mask",
            &particle_texture_open_,
            klvk::TextureChannels::Red);
    }
    DestructiveActionPopups();
}

void AppGUI::Sidebar()
{
    auto& ui = app_->GetUi();
    if (ui.BeginWindow(
            "Verlet",
            {.position = {},
             .size = {SidebarWidth(ui), ui.Size().y()},
             .fixed = true,
             .autosize = true,
             .save = false}))
    {
        if (ui.Button(app_->IsPaused() ? "Play###playback" : "Pause###playback"))
        {
            app_->SetPaused(!app_->IsPaused());
        }
        ui.SameLine();
        if (ui.Button("Step")) app_->RequestStep();

        GuiText("Objects: {}", app_->solver.objects.ObjectsCount());
        GuiText("Budget: {}", app_->max_objects_count_);
        GuiText("FPS: {:.0f}", app_->GetFramerate());
        ui.Separator();

        GuiText("Tool: {}", ActiveToolName());
        ui.Separator();

        constexpr std::array navigation{
            std::pair{"Simulation", Inspector::Simulation},
            std::pair{"Emitters", Inspector::Emitters},
            std::pair{"Tools", Inspector::Tools},
            std::pair{"Appearance", Inspector::Appearance},
            std::pair{"Diagnostics", Inspector::Diagnostics},
            std::pair{"Performance", Inspector::Performance},
        };
        for (const auto& [name, inspector] : navigation)
        {
            const bool selected = inspector_open_ && active_inspector_ == inspector;
            if (ui.Selectable(name, selected))
            {
                if (selected)
                {
                    inspector_open_ = false;
                }
                else
                {
                    active_inspector_ = inspector;
                    inspector_open_ = true;
                }
            }
        }
    }
    ui.EndWindow();
}

void AppGUI::InspectorWindow()
{
    auto& ui = app_->GetUi();
    const auto viewport = ui.Size();
    const float offset = SidebarWidth(ui) + kInspectorGap;
    const float x = viewport.x() - offset >= 320.f ? offset : 0.f;
    const auto title = FormatTemp("{}###Verlet inspector", InspectorName());
    const auto width = std::min(340.f * ui.Scale(), viewport.x() - x);
    if (ui.BeginWindow(
            title,
            {.position = {x, 0.f},
             .size = {width, std::min(620.f * ui.Scale(), viewport.y())},
             .minimum = {std::min(320.f, width), std::min(180.f, viewport.y())}},
            &inspector_open_))
    {
        ui.PushId(InspectorName());
        switch (active_inspector_)
        {
        case Inspector::Simulation:
            Simulation();
            break;
        case Inspector::Emitters:
            Emitters();
            break;
        case Inspector::Tools:
            Tools();
            break;
        case Inspector::Appearance:
            Appearance();
            break;
        case Inspector::Diagnostics:
            Diagnostics();
            break;
        case Inspector::Performance:
            Performance();
            break;
        }
        ui.PopId();
    }
    ui.EndWindow();
}

void AppGUI::Simulation()
{
    auto& ui = app_->GetUi();
    bool by_saturation = app_->max_objects_saturation_.has_value();
    if (ui.Checkbox("Limit by saturation", by_saturation).Apply(by_saturation))
    {
        if (by_saturation)
        {
            const auto capacity = app_->ObjectsCapacity();
            const float share =
                capacity == 0 ? 0.f : static_cast<float>(app_->max_objects_count_) / static_cast<float>(capacity);
            app_->max_objects_saturation_ = std::clamp(share, 0.f, 1.f);
        }
        else
        {
            app_->max_objects_saturation_.reset();
        }
    }

    if (app_->max_objects_saturation_)
    {
        float percent = *app_->max_objects_saturation_ * 100.f;
        if (ui.Slider("Saturation (%)", percent, 0.f, 100.f).Apply(percent))
        {
            *app_->max_objects_saturation_ = percent / 100.f;
        }
    }
    else
    {
        auto& budget = app_->max_objects_count_;
        ui.Slider("Object budget", budget, size_t{}, std::max(app_->ObjectsCapacity(), budget), true).Apply(budget);
    }
    GuiText("World capacity: {}", app_->ObjectsCapacity());

    const auto size = app_->GetWindow().GetSize();
    const auto extent = [&ui](std::string_view label, std::uint32_t value)
    {
        return ui.Drag(label, value, 1., WindowSizeLimits::kMinimumExtent, WindowSizeLimits::kMaximumExtent);
    };
    const auto width = extent("Width (px)", size.x());
    const auto height = extent("Height (px)", size.y());
    if ((width.committed && width.value != size.x()) || (height.committed && height.value != size.y()))
    {
        app_->GetWindow().SetSize(width.committed ? width.value : size.x(), height.committed ? height.value : size.y());
    }

    const size_t maximum_threads = std::max(1u, std::thread::hardware_concurrency());
    const auto current = app_->solver.GetThreadsCount();
    if (const auto threads = ui.Input("Collision threads", current); threads.committed)
    {
        const auto count = std::clamp(threads.value, size_t{1}, maximum_threads);
        if (count != current) app_->solver.SetThreadsCount(count);
    }
    GuiText("Available threads: {}", maximum_threads);

    ui.Separator();
    GuiText("Files");
    static constexpr std::array preset_filters{klvk::FileDialog::Filter{.name = "Preset", .extensions = "json"}};
    static constexpr std::array positions_filters{
        klvk::FileDialog::Filter{.name = "Positions dump", .extensions = "txt"}};

    if (ui.Button("Save preset"))
    {
        const auto suggested = app_->GetExecutableDir() / kDefaultPresetFileName;
        if (auto path = app_->SaveFileDialog("Save preset", preset_filters, suggested)) app_->SaveAppState(*path);
    }
    if (ui.Button("Load preset"))
    {
        const auto suggested = app_->GetExecutableDir() / kDefaultPresetFileName;
        if (auto path = app_->OpenFileDialog("Load preset", preset_filters, suggested))
            klvk::ErrorHandling::InvokeAndCatchAll([&] { app_->LoadAppState(*path); });
    }
    if (ui.Button("Save positions"))
    {
        const auto suggested = app_->GetExecutableDir() / kDefaultPositionsDumpFileName;
        if (auto path = app_->SaveFileDialog("Save positions", positions_filters, suggested))
        {
            positions_save_error_.clear();
            try
            {
                app_->SavePositions(*path);
            }
            catch (const std::exception& error)
            {
                positions_save_error_ = error.what();
            }
        }
    }
    if (!positions_save_error_.empty()) GuiText("Could not save positions: {}", positions_save_error_);

    ui.Separator();
    GuiText("Objects");
    if (ui.Button("Delete all objects")) ui.OpenModal("Delete all objects?");
}

void AppGUI::Emitters()
{
    auto& ui = app_->GetUi();
    const auto emitter_count = app_->GetEmitters().size();
    if (ui.Button("+ Radial"))
    {
        app_->AddEmitter(std::make_unique<RadialEmitter>());
        selected_emitter_ = emitter_count;
    }
    ui.SameLine();
    if (ui.Button("+ Burst"))
    {
        app_->AddEmitter(std::make_unique<BurstEmitter>());
        selected_emitter_ = emitter_count;
    }
    ui.SameLine();
    if (ui.Button("+ Flat"))
    {
        app_->AddEmitter(std::make_unique<FlatEmitter>());
        selected_emitter_ = emitter_count;
    }
    if (ui.Button("Enable all")) app_->EnableAllEmitters();
    ui.SameLine();
    if (ui.Button("Disable all")) app_->DisableAllEmitters();

    auto emitters = app_->GetEmitters();
    if (emitters.empty())
    {
        ui.Space(ui.LineHeight());
        GuiText("No emitters yet.");
        GuiText("Add an emitter to begin.");
        return;
    }

    selected_emitter_ = std::min(selected_emitter_, emitters.size() - 1);
    ui.Separator();
    GuiText("Emitter list");
    for (size_t index = 0; index < emitters.size(); ++index)
    {
        auto& emitter = emitters[static_cast<std::ptrdiff_t>(index)];
        ui.PushId(index);
        ui.Checkbox("##enabled", emitter.enabled).Apply(emitter.enabled);
        ui.SameLine();
        const auto kind = emitter.GetType() == EmitterType::Radial  ? "Radial"
                          : emitter.GetType() == EmitterType::Burst ? "Burst"
                                                                    : "Flat";
        if (ui.Selectable(FormatTemp("{} {}", index + 1, kind), selected_emitter_ == index))
        {
            selected_emitter_ = index;
        }
        ui.PopId();
    }

    ui.Separator();
    GuiText("Selected emitter");
    ui.PushId(selected_emitter_);
    auto& selected = emitters[static_cast<std::ptrdiff_t>(selected_emitter_)];
    if (ui.Button("Clone"))
    {
        selected.clone_requested = true;
        selected_emitter_ = emitters.size();
    }
    ui.SameLine();
    if (ui.Button("Delete")) ui.OpenModal("Delete emitter?");
    selected.GUI(ui);
    ui.PopId();
}

void AppGUI::Tools()
{
    auto& ui = app_->GetUi();
    const auto selected = [this](ToolType type)
    {
        return app_->tool_ && app_->tool_->GetToolType() == type;
    };
    if (ui.Radio("None", !app_->tool_)) app_->tool_.reset();
    ui.SameLine();
    if (ui.Radio("Spawn###Spawn tool", selected(ToolType::SpawnObjects))) SelectTool(ToolType::SpawnObjects);
    ui.SameLine();
    if (ui.Radio("Move", selected(ToolType::MoveObjects))) SelectTool(ToolType::MoveObjects);
    if (ui.Radio("Delete", selected(ToolType::DeleteObjects))) SelectTool(ToolType::DeleteObjects);
    ui.SameLine();
    if (ui.Radio("Random", selected(ToolType::SpawnRandomObjects))) SelectTool(ToolType::SpawnRandomObjects);

    if (!app_->tool_)
    {
        GuiText("Choose a tool to see its options.");
        return;
    }

    ui.Separator();
    GuiText("Tool options");
    app_->tool_->DrawGUI(ui);
    if (auto* random = dynamic_cast<SpawnRandomObjectsTool*>(app_->tool_.get()))
    {
        if (ui.Button("Spawn")) (void)random->Spawn();
        ui.SameLine();
        if (ui.Button("Replace all")) ui.OpenModal("Replace all objects?");
    }
}

void AppGUI::Appearance()
{
    auto& ui = app_->GetUi();
    auto color = app_->GetBackgroundColor();
    if (ui.ColorEdit("Background", color).Apply(color)) app_->SetBackgroundColor(color);

    ui.Separator();
    GuiText("Spawn colors");
    app_->spawn_color_strategy_->DrawGUI(ui);

    ui.Separator();
    GuiText("Motion colors");
    const bool none = !app_->tick_color_strategy_;
    if (ui.Radio("None", none)) app_->tick_color_strategy_.reset();
    ui.SameLine();
    const bool velocity = app_->tick_color_strategy_ &&
                          &app_->tick_color_strategy_->GetType() == refl::GetTypeInfo<TickColorStrategyVelocity>();
    if (ui.Radio("Velocity", velocity) && !velocity)
    {
        app_->tick_color_strategy_ = std::make_unique<TickColorStrategyVelocity>(*app_);
    }
    if (app_->tick_color_strategy_) app_->tick_color_strategy_->DrawGUI(ui);
}

void AppGUI::Diagnostics()
{
    auto& ui = app_->GetUi();
    ui.Checkbox("Particle texture", particle_texture_open_).Apply(particle_texture_open_);
    ui.Separator();
    GuiText("World overlays");
    auto& options = app_->GetDiagnosticRenderer().options;
    ui.Checkbox("Enabled", options.enabled).Apply(options.enabled);
    ui.BeginDisabled(!options.enabled);
    ui.Checkbox("Emitter previews", options.show_emitters).Apply(options.show_emitters);
    ui.Checkbox("Links", options.show_links).Apply(options.show_links);
    ui.EndDisabled();
    GuiText("Includes disabled emitters.");
}

void AppGUI::Performance()
{
    auto& ui = app_->GetUi();
    auto milliseconds = [](auto duration)
    {
        return std::chrono::duration<float, std::milli>{duration}.count();
    };
    const auto& stats = app_->GetPerfStats();
    GuiText("FPS: {:.1f}", app_->GetFramerate());
    GuiText("Objects: {}", app_->solver.objects.ObjectsCount());

    edt::Vec2f max_delta{};
    float max_length_squared = -1.f;
    for (const auto& object : app_->solver.objects.Objects())
    {
        const auto delta = object.position - object.old_position;
        const auto length_squared = delta.SquaredLength();
        if (length_squared <= max_length_squared) continue;
        max_length_squared = length_squared;
        max_delta = delta;
    }
    GuiText("Max movement delta: ({:.3f}, {:.3f})", max_delta.x(), max_delta.y());

    ui.Separator();
    GuiText("Timing");
    GuiText("Simulation: {:.3f} ms", milliseconds(stats.sim_update.total));
    GuiText("  Apply links: {:.3f} ms", milliseconds(stats.sim_update.apply_links));
    GuiText("  Rebuild grid: {:.3f} ms", milliseconds(stats.sim_update.rebuild_grid));
    GuiText("  Solve collisions: {:.3f} ms", milliseconds(stats.sim_update.solve_collisions));
    GuiText("  Update positions: {:.3f} ms", milliseconds(stats.sim_update.update_positions));
    GuiText("Render: {:.3f} ms", milliseconds(stats.render.total));
    GuiText("  Set circle loop: {:.3f} ms", milliseconds(stats.render.set_circle_loop));
}

void AppGUI::DestructiveActionPopups()
{
    auto& ui = app_->GetUi();
    if (ui.BeginModal("Delete emitter?"))
    {
        GuiText("Delete emitter {}?", selected_emitter_ + 1);
        if (ui.Button("Cancel")) ui.CloseModal();
        ui.SameLine();
        if (ui.Button("Delete emitter"))
        {
            auto emitters = app_->GetEmitters();
            if (selected_emitter_ < emitters.size())
                emitters[static_cast<std::ptrdiff_t>(selected_emitter_)].pending_kill = true;
            if (emitters.size() > 1) selected_emitter_ = std::min(selected_emitter_, emitters.size() - 2);
            ui.CloseModal();
        }
        ui.EndModal();
    }

    if (ui.BeginModal("Delete all objects?"))
    {
        GuiText("Delete all {} objects?", app_->solver.objects.ObjectsCount());
        if (ui.Button("Cancel")) ui.CloseModal();
        ui.SameLine();
        if (ui.Button("Delete all"))
        {
            app_->DeleteAllObjects();
            ui.CloseModal();
        }
        ui.EndModal();
    }

    if (ui.BeginModal("Replace all objects?"))
    {
        GuiText("Replace all {} existing objects?", app_->solver.objects.ObjectsCount());
        if (ui.Button("Cancel")) ui.CloseModal();
        ui.SameLine();
        if (ui.Button("Replace all"))
        {
            if (auto* random = dynamic_cast<SpawnRandomObjectsTool*>(app_->tool_.get())) (void)random->ReplaceAll();
            ui.CloseModal();
        }
        ui.EndModal();
    }
}

void AppGUI::SelectTool(ToolType type)
{
    if (app_->tool_ && app_->tool_->GetToolType() == type) return;
    switch (type)
    {
    case ToolType::SpawnObjects:
        app_->tool_ = std::make_unique<SpawnObjectsTool>(*app_);
        break;
    case ToolType::MoveObjects:
        app_->tool_ = std::make_unique<MoveObjectsTool>(*app_);
        break;
    case ToolType::DeleteObjects:
        app_->tool_ = std::make_unique<DeleteObjectsTool>(*app_);
        break;
    case ToolType::SpawnRandomObjects:
        app_->tool_ = std::make_unique<SpawnRandomObjectsTool>(*app_);
        break;
    }
}

std::string_view AppGUI::ActiveToolName() const
{
    if (!app_->tool_) return "None";
    switch (app_->tool_->GetToolType())
    {
    case ToolType::SpawnObjects:
        return "Spawn";
    case ToolType::MoveObjects:
        return "Move";
    case ToolType::DeleteObjects:
        return "Delete";
    case ToolType::SpawnRandomObjects:
        return "Random";
    }
    return "None";
}

std::string_view AppGUI::InspectorName() const
{
    switch (active_inspector_)
    {
    case Inspector::Simulation:
        return "Simulation";
    case Inspector::Emitters:
        return "Emitters";
    case Inspector::Tools:
        return "Tools";
    case Inspector::Appearance:
        return "Appearance";
    case Inspector::Diagnostics:
        return "Diagnostics";
    case Inspector::Performance:
        return "Performance";
    }
    return "Inspector";
}
}  // namespace verlet
