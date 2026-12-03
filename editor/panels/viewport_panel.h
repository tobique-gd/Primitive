#pragma once

#include "core/events/ievent.h"
#include "editor/panels/ieditorpanel.h"
#include "editor/project/scene_session.h"
#include "imgui.h"
#include "systems/display/iwindow.h"
#include "systems/rendering/rhi/texture_2d.h"

#include <cstddef>
#include <memory>
#include <optional>

namespace Primitive
{
	class ViewportPanel : public IEditorPanel
	{
	public:
		ViewportPanel(std::shared_ptr<EditorState> state, std::shared_ptr<SceneSession> session, std::shared_ptr<IWindow> window) :
				m_editor_state(std::move(state)),
				m_scene_session(std::move(session)),
				m_window(std::move(window))
		{
		}

		~ViewportPanel() = default;

		void on_imgui_render() override;
		void on_event(std::shared_ptr<IEvent> event) override;

		void set_texture(std::shared_ptr<Texture2D> texture);

	private:
		enum class TabAction
		{
			None,
			Select,
			Close
		};

		TabAction draw_scene_tab(const SceneTab &tab, size_t index, bool active);
		std::optional<size_t> draw_tab_strip(float width);
		void draw_scene_tabs(const ImVec2 &origin);
		void draw_toolbar(const ImVec2 &origin);
		void set_camera_captured(bool captured);
		void update_camera_capture(bool image_hovered);
		void send_camera_input();
		void handle_shortcuts();
		void update_viewport_size(const ImVec2 &avail);

		std::shared_ptr<Texture2D> m_texture;
		std::shared_ptr<EditorState> m_editor_state;
		std::shared_ptr<SceneSession> m_scene_session;
		std::shared_ptr<IWindow> m_window;

		bool m_scroll_to_active = false;
		bool m_toolbar_visible = true;
		float m_toolbar_offset = 0.0f;

		int m_last_viewport_width = 0;
		int m_last_viewport_height = 0;
		bool m_camera_captured = false;
		bool m_skip_next_delta = false;
	};
}
