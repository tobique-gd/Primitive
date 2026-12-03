#include "editor/project/scene_session.h"
#include "core/log/log.h"
#include "editor/import/resource_importer_scene.h"
#include "scene/scene.h"

#include <algorithm>
#include <iostream>
#include <utility>

namespace Primitive
{
	SceneSession::SceneSession(ProjectManager &project_manager) :
			m_project_manager(project_manager)
	{
	}

	void SceneSession::on_project_opened() {
        m_meta_path = m_project_manager.get_project_folder()
            / ".primitive" / "editor_meta.cfg";

        m_meta = EditorMeta();
        m_meta.load(m_meta_path);

        m_tabs.clear();
        m_active = 0;
        m_untitled_count = 0;


        EditorSceneFormatImporter importer(m_project_manager);
        for (const auto& path : m_meta.get_open_scenes())
        {
            GUID guid = importer.import_scene(
                m_project_manager.get_project_folder() / path
            );

            if (guid != GUID::INVALID) {
                open(guid, path);
            }
        }

        if (!m_tabs.empty())
            activate(std::min(m_meta.get_active_scene(), m_tabs.size() - 1));
        else
            create();

	}

	void SceneSession::on_project_closed()
	{
		save();
		m_tabs.clear();
		m_meta = EditorMeta();
		m_meta_path.clear();
		m_active = 0;
		m_untitled_count = 0;
	}

	bool SceneSession::create()
	{
		SceneTab tab;
		tab.name = m_untitled_count == 0 ? "Untitled" : "Untitled " + std::to_string(m_untitled_count + 1);
		tab.guid = m_project_manager.get_scene_manager()->create_scene(tab.name);

		m_untitled_count++;
		m_tabs.push_back(tab);

		return activate(m_tabs.size() - 1);
	}

	bool SceneSession::open(const std::filesystem::path &scene_path)
	{
		auto existing = std::find_if(m_tabs.begin(), m_tabs.end(), [&](const SceneTab &tab) { return tab.path == scene_path; });

		if (existing != m_tabs.end())
			return activate(static_cast<size_t>(existing - m_tabs.begin()));

		SceneTab tab;
		tab.name = scene_path.stem().string();
		tab.path = scene_path;
		m_tabs.push_back(tab);

		if (activate(m_tabs.size() - 1))
			return true;

		m_tabs.pop_back();

		return false;
	}

	// debug function for opening
	bool SceneSession::open(GUID scene_guid, const std::filesystem::path& path)
	{
		if (scene_guid == GUID::INVALID)
			return false;


		auto existing = std::find_if(m_tabs.begin(), m_tabs.end(), [&](const SceneTab &tab) { return tab.guid == scene_guid; });

		if (existing != m_tabs.end())
			return activate(static_cast<size_t>(existing - m_tabs.begin()));

		SceneTab tab;
		tab.guid = scene_guid;
		tab.path = path;
		m_tabs.push_back(tab);

		if (activate(m_tabs.size() - 1))
		{
			auto scene = m_project_manager.get_scene_manager()->get_open_scene();
			m_tabs.back().name = (scene && !scene->name.empty()) ? scene->name : "Imported Scene";
			return true;
		}


		m_tabs.pop_back();

		return false;
	}


	bool SceneSession::activate(size_t index)
	{
		if (index >= m_tabs.size())
			return false;

		SceneTab &tab = m_tabs[index];

		if (tab.guid == GUID::INVALID)
			return false;

		if (!m_project_manager.get_scene_manager()->set_open_scene_guid(tab.guid))
			return false;

		m_active = index;

		if (!tab.path.empty())
			m_meta.add_recent_scene(tab.path);

		save();

		return true;
	}

	void SceneSession::close(size_t index)
	{
		if (index >= m_tabs.size())
			return;

		bool was_active = index == m_active;

		m_project_manager.get_scene_manager()->delete_scene(m_tabs[index].guid);
		m_tabs.erase(m_tabs.begin() + index);

		if (m_tabs.empty())
		{
			m_active = 0;
			return save();
		}

		if (index < m_active)
			m_active--;

		m_active = std::min(m_active, m_tabs.size() - 1);

		if (was_active)
			activate(m_active);

		save();
	}

	void SceneSession::save() const
	{
		if (m_meta_path.empty())
			return;

		std::vector<std::filesystem::path> paths;
		size_t saved_active = 0;

		for (size_t i = 0; i < m_tabs.size(); i++)
		{
			if (m_tabs[i].path.empty())
				continue;

			if (i <= m_active)
				saved_active = paths.size();

			paths.push_back(m_tabs[i].path);
		}

		EditorMeta meta = m_meta;
		meta.set_open_scenes(std::move(paths), saved_active);
		meta.save(m_meta_path);
	}
}
