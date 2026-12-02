#pragma once

#include "core/project/project_manager.h"
#include "editor/editor_state.h"

#include "imgui.h"

#include <memory>
#include <utility>



namespace Primitive {

    class Launcher {
    public:
        Launcher(std::shared_ptr<EditorState> editor_state, std::shared_ptr<ProjectManager> project_manager)
            : m_editor_state(std::move(editor_state)), m_project_manager(std::move(project_manager)) {}

        ~Launcher() = default;

        void on_imgui_render(ImGuiWindowFlags window_flags);

    private:
        void draw_toolbar();
        void import_project();
        void browse_location();
        void draw_project_list();
        void draw_create_project_window();

        std::shared_ptr<EditorState> m_editor_state;
        std::shared_ptr<ProjectManager> m_project_manager;

        ImGuiTextFilter m_filter;
        char m_new_project_name[128] = "";
        char m_new_project_location[256] = "";
        int m_selected_project = -1;
        bool m_create_project_window_open = false;

    };
}
