#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <string_view>

#include "fmt/core.h"
#include "klvk/ui/texture_viewer.hpp"

namespace verlet
{
class VerletApp;
enum class ToolType : std::uint8_t;

class AppGUI
{
public:
    explicit AppGUI(VerletApp& app) : app_{&app} {}

    static constexpr std::string_view kDefaultPresetFileName = "VerletAppPreset.json";
    static constexpr std::string_view kDefaultPositionsDumpFileName = "VerletPositionsDump.txt";

    void Render();

private:
    void GuiText(std::string_view text);

    template <typename... Args>
        requires(sizeof...(Args) > 0)
    void GuiText(const fmt::format_string<Args...>& format, Args&&... args)
    {
        GuiText(FormatTemp(format, std::forward<Args>(args)...));
    }

    template <typename... Args>
    std::string_view FormatTemp(const fmt::format_string<Args...>& format, Args&&... args)
    {
        temp_string_for_formatting_.clear();
        fmt::format_to(std::back_inserter(temp_string_for_formatting_), format, std::forward<Args>(args)...);
        return temp_string_for_formatting_;
    }

    enum class Inspector : std::uint8_t
    {
        Simulation,
        Emitters,
        Tools,
        Appearance,
        Diagnostics,
        Performance
    };

    void Sidebar();
    void InspectorWindow();
    void Simulation();
    void Emitters();
    void Tools();
    void Appearance();
    void Diagnostics();
    void Performance();
    void DestructiveActionPopups();
    void SelectTool(ToolType tool_type);

    [[nodiscard]] std::string_view ActiveToolName() const;
    [[nodiscard]] std::string_view InspectorName() const;

    VerletApp* app_;
    std::string temp_string_for_formatting_{};
    std::string positions_save_error_;
    Inspector active_inspector_ = Inspector::Simulation;
    bool inspector_open_ = true;
    size_t selected_emitter_ = 0;
    klvk::TextureViewer particle_texture_viewer_{"Particle texture"};
    bool particle_texture_open_ = false;
};
}  // namespace verlet
