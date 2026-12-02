#pragma once

#include "core/events/ievent.h"
#include "editor/panels/ieditorpanel.h"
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
