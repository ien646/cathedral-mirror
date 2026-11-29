#include <cathedral/editor/editor_window/logs_panel.hpp>

#include <cathedral/editor/colors.hpp>

#include <imgui.h>

namespace cathedral::editor
{
    void logs_panel::tick()
    {
        collect_logs();
        ImGui::Begin(WINDOW_ID);
        {
            if (ImGui::GetIO().MouseWheel > 0.0F) // Scroll up
            {
                _autoscroll = false;
            }
            ImGui::Checkbox("Auto scroll to end", &_autoscroll);
            ImGui::SameLine(0, 50);
            ImGui::Checkbox("Debug", &_debug_enabled);
            ImGui::SameLine();
            ImGui::Checkbox("Info", &_info_enabled);
            ImGui::SameLine();
            ImGui::Checkbox("Warn", &_warn_enabled);
            ImGui::SameLine();
            ImGui::Checkbox("Error", &_error_enabled);
            ImGui::TextDisabled("%s", std::format("Stored log lines: {}", _lines.size()).c_str());

            const auto button_size = ImGui::CalcTextSize("Clear").x + ImGui::GetStyle().FramePadding.x;
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - button_size);
            if (ImGui::Button("Clear"))
            {
                _lines.clear();
            }

            if (ImGui::BeginListBox("##log_lines", ImGui::GetContentRegionAvail()))
            {
                size_t index = 0;
                for (const auto& [level, message] : _lines)
                {
                    CATHEDRAL_DEFER(++index);
                    const std::optional<ImVec4> color = [this, level] -> std::optional<ImVec4> {
                        switch (level)
                        {
                        case log_level::DEBUG:
                            if (_debug_enabled)
                            {
                                return colors::TEXT_DEBUG_YELLOW;
                            }
                            return {};
                        case log_level::INFO:
                            if (_info_enabled)
                            {
                                return colors::TEXT_INFO_BLUE;
                            }
                            return {};
                        case log_level::WARNING:
                            if (_warn_enabled)
                            {
                                return colors::TEXT_WARNING_YELLOW;
                            }
                            return {};
                        case log_level::ERROR:
                            if (_error_enabled)
                            {
                                return colors::TEXT_ERROR_RED;
                            }
                            return {};
                        default:
                            CRITICAL_ERROR("Unhandled log level");
                        }
                    }();

                    if (color)
                    {
                        ImGui::PushStyleColor(ImGuiCol_Text, *color);
                        ImGui::TextWrapped("[%zi] %s", index, message.c_str());
                        ImGui::PopStyleColor();
                    }
                }
                if (_autoscroll)
                {
                    ImGui::SetScrollHereY();
                }
                ImGui::EndListBox();
            }
        }

        ImGui::End();
    }

    void logs_panel::collect_logs()
    {
        for (auto& line : get_global_log_database().take_log_lines())
        {
            _lines.push_back(MOVE(line));
        }
    }
} // namespace cathedral::editor