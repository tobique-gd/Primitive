#include "editor/layers/editor_layer.h"
#include "core/events/event_type.h"
#include "core/events/ievent.h"
#include "core/project/project_manager.h"
#include "editor/import/resource_importer_scene.h"
#include "editor/panels/inspector_panel.h"
#include "editor/project/scene_session.h"
#include "editor/ui/IconsFontAwesome6.h"
#include "editor/panels/hierarchy_panel.h"
#include "editor/panels/viewport_panel.h"
#include "editor/panels/console_panel.h"
#include "editor/ui/backend/glfw_ui_backend.h"
#include "editor/ui/backend/metal_ui_backend.h"
#include "editor/ui/ui_theme.h"
#include "imgui_internal.h"
#include "imgui.h"
#include "systems/rendering/rendering_system.h"

#include <memory>
namespace Primitive {
    EditorLayer::EditorLayer(std::shared_ptr<IWindow> window,
                            std::shared_ptr<ProjectManager> project_manager,
                            std::shared_ptr<RenderingSystem> renderer)
                            : m_window(window)
                            , m_project_manager(project_manager)
                            , m_renderer(renderer)
                            , m_editor_state(std::make_shared<EditorState>())
                            , m_launcher(m_editor_state, m_project_manager)
                            , m_scene_session(std::make_shared<SceneSession>(*m_project_manager))
                            , m_editor_panels({
                                std::make_unique<ViewportPanel>(m_editor_state, m_scene_session, window),
                                std::make_unique<ConsolePanel>(),
                                std::make_unique<HierarchyPanel>(m_editor_state, m_project_manager),
                                std::make_unique<InspectorPanel>(m_editor_state, m_project_manager)})
                             {


    }

    void EditorLayer::set_event_dispatcher(IEventDispatcher* dispatcher)
    {
        m_project_manager->set_event_dispatcher(dispatcher);
        ILayer::set_event_dispatcher(dispatcher);

        for (auto& panel : m_editor_panels)
        {
            panel->set_event_dispatcher(dispatcher);
        }
    }

    void EditorLayer::track_project_state()
    {
        const bool is_open = m_project_manager->is_project_open();

        if (is_open == m_project_was_open)
            return;

        m_project_was_open = is_open;

        if (is_open)
            m_scene_session->on_project_opened();
        else
            m_scene_session->on_project_closed();

        m_editor_state->temporary.selected_node = nullptr;
    }

    void EditorLayer::on_attach() {
        m_ui_context = std::make_unique<UIContext>(
            std::make_unique<GLFWUIBackend>(),
            std::make_unique<MetalUIBackend>(
                static_cast<MTL::Device*>(m_renderer->get_native_device())
            )
        );

        m_ui_context->init(*m_window);
    }

    void EditorLayer::on_detach() {
        if (m_project_was_open)
            m_scene_session->on_project_closed();

        if (m_ui_context) {
            m_ui_context->shutdown();
            m_ui_context.reset();
        }
    }

    void EditorLayer::on_update() {
        track_project_state();

        void* pass_descriptor = m_renderer->get_overlay_render_pass_descriptor();

            if (!pass_descriptor)
                return;

        m_ui_context->begin_frame(pass_descriptor);

        ImGuiWindowFlags host_flags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

        if (!m_project_manager->is_project_open()) {
            m_launcher.on_imgui_render(host_flags);
        }
        else {
            create_ui_layer();
            for (auto& panel : m_editor_panels) {
                panel->on_imgui_render();
            }
        }

        m_ui_context->end_frame();

        m_renderer->set_overlay_callback(
            [this](void* command_buffer, void* encoder) {
                m_ui_context->render(command_buffer, encoder);
            }
        );


    }

    namespace {
        constexpr float kItemHeight = 20.0f;
        constexpr float kBarPaddingY = 8.0f;
        constexpr float kBarHeight = kItemHeight + kBarPaddingY * 2.0f;
        constexpr float kPopupMinWidth = 180.0f;
        constexpr float kPopupRounding = 6.0f;
        constexpr float kItemRounding = 4.0f;
        constexpr float kBarEdge = 16.0f;
        constexpr float kLogoGap = 8.0f;
        constexpr ImGuiWindowFlags kMainWindowFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_MenuBar;

        float frame_pad_y() {
            return (kBarHeight - ImGui::GetFontSize()) * 0.5f;
        }

        bool begin_main_window() {
            ImGuiViewport* viewport = ImGui::GetMainViewport();

            ImGui::SetNextWindowPos(viewport->WorkPos);
            ImGui::SetNextWindowSize(viewport->WorkSize);
            ImGui::SetNextWindowViewport(viewport->ID);

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, frame_pad_y()));
            ImGui::PushStyleColor(ImGuiCol_WindowBg, UIColors::background);
            ImGui::PushStyleColor(ImGuiCol_MenuBarBg, UIColors::background);

            bool visible = ImGui::Begin("Main", nullptr, kMainWindowFlags);

            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(4);

            return visible;
        }

        bool begin_top_menu(const char* label, float bar_top) {
            ImGui::SetCursorPosY(bar_top);
            ImGui::AlignTextToFramePadding();
            ImGui::SetNextWindowSizeConstraints(ImVec2(kPopupMinWidth, 0.0f), ImVec2(FLT_MAX, FLT_MAX));

            ImVec4 border = UIColors::text;
            border.w = 0.12f;

            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, kBarHeight - ImGui::GetTextLineHeight()));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 4.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, kPopupRounding);
            ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, UIColors::panel);
            ImGui::PushStyleColor(ImGuiCol_Border, border);

            bool open = ImGui::BeginMenu(label);

            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(4);

            if (!open) return false;

            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 6.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 4.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_MenuItemRounding, kItemRounding);
            ImGui::PushStyleColor(ImGuiCol_Text, UIColors::text);
            ImGui::PushStyleColor(ImGuiCol_TextDisabled, UIColors::text_disabled);

            return true;
        }

        void end_top_menu() {
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(3);
            ImGui::EndMenu();
        }

        void draw_logo(float item_y) {
            ImGui::SetCursorPosY(item_y);

            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kItemRounding);
            ImGui::PushStyleColor(ImGuiCol_Button, UIColors::content);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, UIColors::button_hover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, UIColors::button_active);
            ImGui::Button("L", ImVec2(kItemHeight, kItemHeight));
            ImGui::PopStyleColor(3);
            ImGui::PopStyleVar();

            ImGui::SameLine(0.0f, kLogoGap);
        }

        ImVec4 play_icon_color(bool hovered, bool active) {
            if (active) return UIColors::text;
            if (hovered) return ImLerp(UIColors::text_disabled, UIColors::text, 0.5f);
            return UIColors::text_disabled;
        }

        bool draw_play_button(float bar_width, float item_y) {
            const char* icon = ICON_FA_PLAY;
            const ImVec2 button_size(32.0f, kItemHeight);

            ImGui::SetCursorPos(ImVec2((bar_width - button_size.x) * 0.5f, item_y));

            ImGui::PushStyleColor(ImGuiCol_Button, UIColors::transparent);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, UIColors::transparent);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, UIColors::transparent);
            bool clicked = ImGui::Button("##Play", button_size);
            ImGui::PopStyleColor(3);

            const ImVec4 color = play_icon_color(ImGui::IsItemHovered(), ImGui::IsItemActive());
            const ImVec2 icon_size = ImGui::CalcTextSize(icon);
            const ImVec2 rect_min = ImGui::GetItemRectMin();
            const ImVec2 icon_pos(rect_min.x + (button_size.x - icon_size.x) * 0.5f, rect_min.y + (button_size.y - icon_size.y) * 0.5f);
            ImGui::GetWindowDrawList()->AddText(icon_pos, ImGui::ColorConvertFloat4ToU32(color), icon);

            return clicked;
        }

        void draw_breadcrumb(float bar_top, float bar_width) {
            const char* project = "Project Name";
            const char* separator = "  /  ";
            const char* scene = "Scene 8";

            const float project_w = ImGui::CalcTextSize(project).x;
            const float separator_w = ImGui::CalcTextSize(separator).x;
            const float scene_w = ImGui::CalcTextSize(scene).x;
            const float total_w = project_w + separator_w + scene_w;

            const ImVec2 win_pos = ImGui::GetWindowPos();
            const float x = win_pos.x + bar_width - total_w - kBarEdge;
            const float y = win_pos.y + bar_top + (kBarHeight - ImGui::GetTextLineHeight()) * 0.5f;

            const ImU32 dim = ImGui::ColorConvertFloat4ToU32(UIColors::text_disabled);
            const ImU32 bright = ImGui::ColorConvertFloat4ToU32(UIColors::text);

            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            draw_list->AddText(ImVec2(x, y), dim, project);
            draw_list->AddText(ImVec2(x + project_w, y), dim, separator);
            draw_list->AddText(ImVec2(x + project_w + separator_w, y), bright, scene);
        }

        void draw_menu_bar() {
            if (!ImGui::BeginMenuBar()) return;

            const float bar_top = ImGui::GetCursorPosY();
            const float bar_width = ImGui::GetWindowWidth();
            const float item_y = bar_top + kBarPaddingY;

            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, frame_pad_y()));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 0.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, UIColors::text_disabled);
            ImGui::PushStyleColor(ImGuiCol_Header, UIColors::selection);
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, UIColors::panel_hover);
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, UIColors::selection);

            draw_logo(item_y);

            if (begin_top_menu("Scene", bar_top)) {
                ImGui::MenuItem("New Scene");
                ImGui::MenuItem("Open Scene");
                end_top_menu();
            }

            if (begin_top_menu("Project", bar_top)) end_top_menu();
            if (begin_top_menu("View", bar_top)) end_top_menu();
            if (begin_top_menu("Window", bar_top)) end_top_menu();

            draw_play_button(bar_width, item_y);
            draw_breadcrumb(bar_top, bar_width);

            ImGui::PopStyleColor(4);
            ImGui::PopStyleVar(2);

            ImGui::EndMenuBar();
        }
    }

    void EditorLayer::create_ui_layer() {
        bool visible = begin_main_window();

        if (visible) draw_menu_bar();

        ImGui::DockSpace(ImGui::GetID("Dockspace"), ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_PassthruCentralNode);

        ImGui::End();
    }

    void EditorLayer::on_event(std::shared_ptr<IEvent> event) {
        if (event->get_type() == EventType::WINDOW_RESIZE) {
            m_window->maximize();
        }

        for (auto& panels : m_editor_panels) {
            panels->on_event(event);
        }

    }

}
