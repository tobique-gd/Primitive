#include "editor/project/editor_meta.h"

#include <charconv>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace Primitive
{
    namespace
    {
        constexpr std::string_view section_header = "[editor_meta]";
        constexpr std::string_view scene_key = "scene=";
        constexpr std::string_view open_key = "open=";
        constexpr std::string_view active_key = "active=";
    }

    bool EditorMeta::load(const std::filesystem::path& file_path)
    {
        std::ifstream stream(file_path);

        if (!stream)
            return false;

        m_recent_scenes.clear();
        m_open_scenes.clear();
        m_active_scene = 0;

        std::string line;

        while (std::getline(stream, line))
            parse_line(line);

        return true;
    }

    bool EditorMeta::save(const std::filesystem::path& file_path) const
    {
        std::error_code error;
        std::filesystem::create_directories(file_path.parent_path(), error);

        if (error)
            return false;

        std::ofstream stream(file_path, std::ios::trunc);

        if (!stream)
            return false;

        stream << section_header << '\n';

        for (const std::filesystem::path& scene : m_recent_scenes)
            stream << scene_key << scene.generic_string() << '\n';

        for (const std::filesystem::path& scene : m_open_scenes)
            stream << open_key << scene.generic_string() << '\n';

        stream << active_key << m_active_scene << '\n';

        return stream.good();
    }

    void EditorMeta::parse_line(const std::string& line)
    {
        if (line.starts_with(scene_key))
        {
            m_recent_scenes.emplace_back(line.substr(scene_key.size()));
            return;
        }

        if (line.starts_with(open_key))
        {
            m_open_scenes.emplace_back(line.substr(open_key.size()));
            return;
        }

        if (!line.starts_with(active_key))
            return;

        std::from_chars(line.data() + active_key.size(), line.data() + line.size(), m_active_scene);
    }

    void EditorMeta::add_recent_scene(const std::filesystem::path& scene_path)
    {
        remove_recent_scene(scene_path);
        m_recent_scenes.insert(m_recent_scenes.begin(), scene_path);

        if (m_recent_scenes.size() <= max_recent_scenes)
            return;

        m_recent_scenes.erase(m_recent_scenes.begin() + max_recent_scenes, m_recent_scenes.end());
    }

    void EditorMeta::remove_recent_scene(const std::filesystem::path& scene_path)
    {
        std::erase(m_recent_scenes, scene_path);
    }

    void EditorMeta::set_open_scenes(std::vector<std::filesystem::path> scenes, std::size_t active_scene)
    {
        m_open_scenes = std::move(scenes);
        m_active_scene = active_scene;
    }
}
