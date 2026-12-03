#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

namespace Primitive
{
    class EditorMeta
    {
    public:
        static constexpr std::size_t max_recent_scenes = 10;

        bool load(const std::filesystem::path& file_path);
        bool save(const std::filesystem::path& file_path) const;
        void add_recent_scene(const std::filesystem::path& scene_path);
        void remove_recent_scene(const std::filesystem::path& scene_path);

        const std::vector<std::filesystem::path> &get_recent_scenes() const {
          return m_recent_scenes;
        }

    	void set_open_scenes(std::vector<std::filesystem::path> scenes, std::size_t active_scene);
    	const std::vector<std::filesystem::path> &get_open_scenes() const { return m_open_scenes; }
    	std::size_t get_active_scene() const { return m_active_scene; }

    private:
        std::vector<std::filesystem::path> m_recent_scenes;
        void parse_line(const std::string &line);

       	std::vector<std::filesystem::path> m_open_scenes;
       	std::size_t m_active_scene = 0;
    };
}
