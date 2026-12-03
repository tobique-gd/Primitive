#include "editor/panels/viewport_panel.h"
#include "core/events/event_type.h"
#include "core/events/rendering_events.h"
#include "editor/ui/IconsFontAwesome6.h"
#include "editor/ui/ui_theme.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "systems/rendering/rhi/texture_2d.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Primitive {
    namespace {
        struct Tool {
            const char* icon;
            const char* name;
            const char* key_label;
            ImGuiKey key;
        };

        const Tool kTools[] = {
            { ICON_FA_ARROW_POINTER,                "Select", "Q", ImGuiKey_Q },
            { ICON_FA_ARROWS_UP_DOWN_LEFT_RIGHT,    "Move",   "W", ImGuiKey_W },
            { ICON_FA_ARROW_ROTATE_LEFT,            "Rotate", "E", ImGuiKey_E },
            { ICON_FA_UP_RIGHT_FROM_SQUARE,         "Scale",  "R", ImGuiKey_R },
        };



        constexpr int kToolCount = sizeof(kTools) / sizeof(kTools[0]);
        constexpr float kEdge = 12.0f;
        constexpr float kTabHeight = 26.0f;
        constexpr float kTabPadding = 10.0f;
        constexpr float kTabInnerGap = 6.0f;
        constexpr float kTabGap = 4.0f;
        constexpr float kCloseSize = 16.0f;
        constexpr float kTabRounding = 4.0f;
        constexpr float kToolbarTop = kEdge + kTabHeight + 8.0f;
        constexpr float kToolbarWidth = 46.0f;
        constexpr float kToolbarSpeed = 12.0f;
        constexpr float kToolButtonSize = 34.0f;
        constexpr float kScrollStep = 40.0f;

        float tab_width(const std::string& name) {
            return kTabPadding * 2.0f + ImGui::CalcTextSize(name.c_str()).x + kTabInnerGap + kCloseSize;
        }
    }

    void ViewportPanel::set_texture(std::shared_ptr<Texture2D> texture) {
        m_texture = texture;
    }

    void ViewportPanel::add_scene_tab(const std::string& name) {
        m_scene_tabs.push_back({ m_next_scene_id++, name });
        m_active_scene = m_scene_tabs.size() - 1;
        m_scroll_to_active = true;
    }

    std::optional<size_t> ViewportPanel::draw_tab_strip(float width) {
        std::optional<size_t> closing;

        ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground;
        ImGui::BeginChild("SceneTabStrip", ImVec2(width, kTabHeight), ImGuiChildFlags_None, window_flags);

        for (size_t i = 0; i < m_scene_tabs.size(); i++) {
            if (i > 0) ImGui::SameLine();

            TabAction action = draw_scene_tab(m_scene_tabs[i], i == m_active_scene);
            if (action == TabAction::Close) closing = i;
            if (action == TabAction::Select) {
                m_active_scene = i;
                m_scroll_to_active = true;
            }

            bool reveal = m_scroll_to_active && i == m_active_scene;
            if (reveal) ImGui::SetScrollHereX();
        }

        m_scroll_to_active = false;

        ImGuiIO& io = ImGui::GetIO();
        bool wheel_used = ImGui::IsWindowHovered() && (io.MouseWheelH != 0.0f || io.MouseWheel != 0.0f);
        if (wheel_used) ImGui::SetScrollX(ImGui::GetScrollX() - (io.MouseWheelH + io.MouseWheel) * kScrollStep);

        ImGui::EndChild();

        return closing;
    }

    void ViewportPanel::close_scene_tab(size_t index) {
        m_scene_tabs.erase(m_scene_tabs.begin() + index);
        if (m_active_scene > index) m_active_scene--;
        m_active_scene = std::min(m_active_scene, m_scene_tabs.empty() ? 0 : m_scene_tabs.size() - 1);
    }

    ViewportPanel::TabAction ViewportPanel::draw_scene_tab(const SceneTab& tab, bool active) {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 text_size = ImGui::CalcTextSize(tab.name.c_str());
        ImVec2 size(tab_width(tab.name), kTabHeight);
        ImVec2 min = ImGui::GetCursorScreenPos();
        ImVec2 max(min.x + size.x, min.y + size.y);

        ImGui::PushID(tab.id);
        ImGui::InvisibleButton("tab", size);
        ImGui::PopID();

        bool hovered = ImGui::IsItemHovered();
        ImVec2 close_min(max.x - kTabPadding * 0.6f - kCloseSize, min.y + (kTabHeight - kCloseSize) * 0.5f);
        ImVec2 close_max(close_min.x + kCloseSize, close_min.y + kCloseSize);
        ImVec2 close_center((close_min.x + close_max.x) * 0.5f, (close_min.y + close_max.y) * 0.5f);
        bool close_hovered = hovered && ImGui::IsMouseHoveringRect(close_min, close_max);

        ImU32 background = ImGui::GetColorU32(hovered ? UIColors::button_hover : UIColors::background_tp);
        if (active) background = ImGui::GetColorU32(UIColors::content);
        ImU32 text_color = ImGui::GetColorU32(active ? UIColors::accent : UIColors::text);

        draw_list->AddRectFilled(min, max, background, kTabRounding);
        draw_list->AddText(ImVec2(min.x + kTabPadding, min.y + (kTabHeight - text_size.y) * 0.5f), text_color, tab.name.c_str());

        bool show_dot = tab.dirty && !hovered;
        bool show_close = !show_dot && (active || hovered);

        if (show_dot) draw_list->AddCircleFilled(close_center, 3.5f, text_color);
        if (show_close && close_hovered) draw_list->AddRectFilled(close_min, close_max, ImGui::GetColorU32(UIColors::button_active), 3.0f);

        ImVec2 icon_size = ImGui::CalcTextSize(ICON_FA_XMARK);
        ImVec2 icon_pos(close_center.x - icon_size.x * 0.5f, close_center.y - icon_size.y * 0.5f);
        if (show_close) draw_list->AddText(icon_pos, ImGui::GetColorU32(UIColors::text), ICON_FA_XMARK);

        if (ImGui::IsItemClicked(ImGuiMouseButton_Middle)) return TabAction::Close;
        if (!ImGui::IsItemClicked(ImGuiMouseButton_Left)) return TabAction::None;
        return close_hovered ? TabAction::Close : TabAction::Select;
    }

    void ViewportPanel::draw_scene_tabs(const ImVec2& origin) {
        ImGui::SetCursorScreenPos(ImVec2(origin.x + kEdge, origin.y + kEdge));

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(kTabGap, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kTabRounding);
        ImGui::PushStyleColor(ImGuiCol_Button, UIColors::background_tp);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, UIColors::button_hover);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, UIColors::button_active);
        ImGui::PushStyleColor(ImGuiCol_Text, UIColors::text);

        float content_width = 0.0f;
        for (const SceneTab& tab : m_scene_tabs) content_width += tab_width(tab.name) + kTabGap;
        content_width = std::max(content_width - kTabGap, 0.0f);

        float max_width = ImGui::GetWindowWidth() - kEdge * 2.0f - kTabHeight - kTabGap;
        float strip_width = std::min(content_width, std::max(max_width, 0.0f));

        std::optional<size_t> closing;
        if (!m_scene_tabs.empty()) {
            closing = draw_tab_strip(strip_width);
            ImGui::SameLine();
        }

        if (ImGui::Button(ICON_FA_PLUS, ImVec2(kTabHeight, kTabHeight))) add_scene_tab("Untitled");

        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar(3);

        if (closing) close_scene_tab(*closing);
    }

    void ViewportPanel::set_camera_captured(bool captured) {
        m_camera_captured = captured;
        m_skip_next_delta = captured;
        if (m_window) m_window->set_cursor_captured(captured);
    }

    void ViewportPanel::update_camera_capture(bool image_hovered) {
        bool should_release = m_camera_captured && !ImGui::IsMouseDown(ImGuiMouseButton_Right);
        if (should_release) return set_camera_captured(false);

        bool should_capture = !m_camera_captured && image_hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);
        if (should_capture) set_camera_captured(true);
    }

    void ViewportPanel::send_camera_input() {
        if (!m_camera_captured || !m_event_dispatcher) return;

        ImGuiIO& io = ImGui::GetIO();

        glm::vec3 move(0.0f);
        if (ImGui::IsKeyDown(ImGuiKey_W)) move.z += 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_S)) move.z -= 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_D)) move.x += 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_A)) move.x -= 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_E)) move.y += 1.0f;
        if (ImGui::IsKeyDown(ImGuiKey_Q)) move.y -= 1.0f;

        glm::vec2 look = m_skip_next_delta ? glm::vec2(0.0f) : glm::vec2(io.MouseDelta.x, io.MouseDelta.y);
        m_skip_next_delta = false;

        m_event_dispatcher->dispatch_event(std::make_shared<ViewportCameraInputEvent>(move, look, io.DeltaTime, io.KeyShift));
    }

    void ViewportPanel::handle_shortcuts() {
        bool focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
        if (!focused || m_camera_captured) return;

        if (ImGui::IsKeyPressed(ImGuiKey_T)) m_toolbar_visible = !m_toolbar_visible;

        for (int i = 0; i < kToolCount; i++) {
            if (ImGui::IsKeyPressed(kTools[i].key)) m_editor_state->temporary.selected_tool = i;
        }
    }

    void ViewportPanel::update_viewport_size(const ImVec2& avail) {
        ImVec2 scale = ImGui::GetIO().DisplayFramebufferScale;
        int width = static_cast<int>(std::round(avail.x * scale.x));
        int height = static_cast<int>(std::round(avail.y * scale.y));

        bool valid = width > 0 && height > 0;
        bool changed = width != m_last_viewport_width || height != m_last_viewport_height;
        if (!valid || !changed || !m_event_dispatcher) return;

        m_event_dispatcher->dispatch_event(std::make_shared<ViewportSizeChangedEvent>(width, height));
        m_last_viewport_width = width;
        m_last_viewport_height = height;
    }

    void draw_tool_tooltip(const Tool& tool, bool camera_captured) {
        if (camera_captured || !ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) return;

        ImVec2 item_min = ImGui::GetItemRectMin();
        ImVec2 item_max = ImGui::GetItemRectMax();

        ImGui::SetNextWindowPos(ImVec2(item_max.x + 10.0f, (item_min.y + item_max.y) * 0.5f), ImGuiCond_Always, ImVec2(0.0f, 0.5f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));
        ImGui::BeginTooltip();

        ImGui::TextUnformatted(tool.name);
        ImGui::SameLine(0.0f, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, UIColors::text_disabled);
        ImGui::Text("[%s]", tool.key_label);
        ImGui::PopStyleColor();

        ImGui::EndTooltip();
        ImGui::PopStyleVar();
    }

    void ViewportPanel::draw_toolbar(const ImVec2& origin) {
        float visible_x = origin.x + kEdge;
        float hidden_x = origin.x - kToolbarWidth - 2.0f;
        float target_x = m_toolbar_visible ? visible_x : hidden_x;
        float t = 1.0f - std::exp(-kToolbarSpeed * ImGui::GetIO().DeltaTime);
        m_toolbar_offset += (target_x - m_toolbar_offset) * t;

        ImGui::SetCursorScreenPos(ImVec2(m_toolbar_offset, origin.y + kToolbarTop));

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f, 6.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 6.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, UIColors::background_tp);

        ImGuiChildFlags child_flags = ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AutoResizeX | ImGuiChildFlags_AlwaysUseWindowPadding;
        ImGui::BeginChild("ViewportToolbar", ImVec2(0, 0), child_flags, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove);

        for (int i = 0; i < kToolCount; i++) {
            bool selected = m_editor_state->temporary.selected_tool == i;

            ImGui::PushStyleColor(ImGuiCol_Button, selected ? UIColors::content : UIColors::transparent);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, selected ? UIColors::panel : UIColors::button_hover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, UIColors::button_active);
            ImGui::PushStyleColor(ImGuiCol_Text, selected ? UIColors::accent : UIColors::text);

            if (ImGui::Button(kTools[i].icon, ImVec2(kToolButtonSize, kToolButtonSize))) m_editor_state->temporary.selected_tool = i;

            ImGui::PopStyleColor(4);

            draw_tool_tooltip(kTools[i], m_camera_captured);
        }

        ImGui::EndChild();

        ImGui::PopStyleColor();
        ImGui::PopStyleVar(4);
    }

    void ViewportPanel::on_imgui_render() {
        ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoTitleBar;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("Viewport", nullptr, window_flags);
        ImGui::PopStyleVar();

        ImVec2 viewport_pos = ImGui::GetCursorScreenPos();
        ImVec2 avail = ImGui::GetContentRegionAvail();

        send_camera_input();
        handle_shortcuts();
        update_viewport_size(avail);

        bool image_hovered = false;
        bool has_image = m_texture && avail.x > 0.0f && avail.y > 0.0f;

        if (has_image) {
            ImGui::Image(m_texture->get_native_handle(), avail);
            image_hovered = ImGui::IsItemHovered();
        }

        update_camera_capture(image_hovered);

        draw_scene_tabs(viewport_pos);
        draw_toolbar(viewport_pos);

        ImGui::End();
    }

    void ViewportPanel::on_event(std::shared_ptr<IEvent> event) {
        if (event->get_type() != EventType::NEW_FRAME_RENDERED) return;

        auto viewport_event = std::static_pointer_cast<NewFrameRenderedEvent>(event);
        set_texture(viewport_event->frame);
    }
}
