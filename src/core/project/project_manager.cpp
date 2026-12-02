#include "core/project/project_manager.h"
#include "core/events/window_events.h"
#include "core/log/log.h"
#include "editor/import/resource_importer_scene.h"

#include <iostream>
#include <memory>
#include <system_error>
#include <utility>

namespace Primitive
{
    namespace
    {
        bool abort_creation(const std::filesystem::path& project_folder)
        {
            std::error_code error;
            std::filesystem::remove_all(project_folder, error);

            return false;
        }
    }

    bool ProjectManager::new_project(const std::filesystem::path& folder_path)
    {
        std::error_code error;

        if (std::filesystem::exists(folder_path, error))
            return false;

        std::filesystem::create_directories(folder_path, error);

        if (error)
            return false;

        ProjectFile project_file;

        if (!project_file.save(folder_path / project_file_name))
            return abort_creation(folder_path);

        activate(folder_path, std::move(project_file));

        return true;
    }

    bool ProjectManager::open_project(const std::filesystem::path& project_file_path)
    {
        std::error_code error;

        if (!std::filesystem::is_regular_file(project_file_path, error))
            return false;

        ProjectFile project_file;

        if (!project_file.load(project_file_path))
            return false;

        activate(project_file_path.parent_path(), std::move(project_file));

        EditorSceneFormatImporter imp = EditorSceneFormatImporter(*this);
        std::filesystem::path p = std::filesystem::path("assets/models/stanford_dragon_split_4.glb");
        GUID s = imp.import_scene(p);

        get_scene_manager()->set_open_scene_guid(s);

        if (m_event_dispatcher)
        {
            m_event_dispatcher->dispatch_event(
                std::make_shared<WindowResizeEvent>(0, 0) // unused params since it maximises after opening
            );
        }

        return true;
    }

    bool ProjectManager::save_project()
    {
        if (!is_project_open())
            return false;

        return m_project_file.save(m_project_folder / project_file_name);
    }

    void ProjectManager::close_project()
    {
        m_project_folder.clear();
        m_project_file = ProjectFile();
        m_scene_manager = std::make_shared<SceneManager>();
    }

    void ProjectManager::activate(const std::filesystem::path& project_folder, ProjectFile project_file)
    {
        m_project_folder = project_folder;
        m_project_file = std::move(project_file);
        m_scene_manager = std::make_shared<SceneManager>();
    }
}
