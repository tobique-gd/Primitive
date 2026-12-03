#pragma once

#include "core/events/ievent.h"
#include "editor/panels/ieditorpanel.h"
#include "imgui.h"
#include "systems/display/iwindow.h"
#include "systems/rendering/rhi/texture_2d.h"
#include <memory>

namespace Primitive {
    class ViewportPanel : public IEditorPanel {
        public:
            ViewportPanel(std::shared_ptr<EditorState> state, std::shared_ptr<IWindow> window)
                : m_editor_state(std::move(state))
                , m_window(std::move(window)) {}
            ~ViewportPanel() = default;
            void on_imgui_render() override;

            void set_texture(std::shared_ptr<Texture2D> texture);
            void on_event(std::shared_ptr<IEvent> event) override ;

            bool m_toolbar_visible = true;
            float m_toolbar_offset = 0.0f;

            struct SceneTab {
                int id;
                std::string name;
                bool open = true;
                bool dirty = false;
            };

            enum class TabAction { None, Select, Close };

            TabAction draw_scene_tab(const SceneTab& tab, bool active);
            void draw_scene_tabs(const ImVec2& origin);
            void add_scene_tab(const std::string& name);
            void close_scene_tab(size_t index);
            void set_camera_captured(bool captured);
            void update_camera_capture(bool image_hovered);
            void send_camera_input();
            void handle_shortcuts();
            void update_viewport_size(const ImVec2& avail);
            void draw_toolbar(const ImVec2 &origin);

            std::optional<size_t> draw_tab_strip(float width);
            bool m_scroll_to_active = false;

            std::vector<SceneTab> m_scene_tabs;
            size_t m_active_scene = 0;
            int m_next_scene_id = 0;



        private:
            std::shared_ptr<Texture2D> m_texture;
            std::shared_ptr<EditorState> m_editor_state;
            int m_last_viewport_width;
            int m_last_viewport_height;

            std::shared_ptr<IWindow> m_window;
            bool m_camera_captured = false;
            bool m_skip_next_delta = false;
    };
}
