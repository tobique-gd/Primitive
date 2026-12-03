#pragma once

#include "core/project/project_manager.h"
#include "editor/project/editor_meta.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace Primitive
{
	struct SceneTab
	{
		std::string name;
		std::filesystem::path path;
		GUID guid = GUID::INVALID;
		bool dirty = false;
	};

	class SceneSession
	{
	public:
		explicit SceneSession(ProjectManager &project_manager);

		void on_project_opened();
		void on_project_closed();
		bool create();
        bool open(const std::filesystem::path &scene_path);
        bool open(GUID guid, const std::filesystem::path& path);
		bool activate(size_t index);
		void close(size_t index);

		const std::vector<SceneTab> &get_tabs() const { return m_tabs; }
		size_t get_active() const { return m_active; }

	private:
		void save() const;

		ProjectManager &m_project_manager;
		EditorMeta m_meta;
		std::filesystem::path m_meta_path;
		std::vector<SceneTab> m_tabs;
		size_t m_active = 0;
		int m_untitled_count = 0;
	};
}
