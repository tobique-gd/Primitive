#pragma once

#include "core/events/ieventdispatcher.h"
#include "core/project/project_file.h"
#include "scene/scene_manager.h"
#include "systems/display/iwindow.h"

#include <filesystem>
#include <memory>
#include <string>

namespace Primitive
{
    class ProjectManager
    {
    public:
        static constexpr const char* project_file_name = "project.primitive";
        static constexpr const char* project_file_extension = "primitive";

        ProjectManager() = default;
        ~ProjectManager() = default;

        void set_event_dispatcher(IEventDispatcher* dispatcher)
        {
            m_event_dispatcher = dispatcher;
        }

        bool new_project(const std::filesystem::path& folder_path);
        bool open_project(const std::filesystem::path& project_file_path);
        bool save_project();
        void close_project();

        bool is_project_open() const { return !m_project_folder.empty(); }
        std::shared_ptr<SceneManager> get_scene_manager() const { return m_scene_manager; }

        std::string get_project_name() const { return m_project_folder.filename().string(); }
        const std::filesystem::path& get_project_folder() const { return m_project_folder; }

    private:
        void activate(const std::filesystem::path& project_folder, ProjectFile project_file);

        std::filesystem::path m_project_folder;
        ProjectFile m_project_file;

        std::shared_ptr<SceneManager> m_scene_manager =
            std::make_shared<SceneManager>();
        IEventDispatcher* m_event_dispatcher = nullptr;
    };
}
