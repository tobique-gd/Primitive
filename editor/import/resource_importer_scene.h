#pragma once

#include "core/project/project_manager.h"
#include "scene/resources/3d/mesh.h"
#include "scene/scene.h"
#include "systems/rendering/include/formats.h"
#include <filesystem>
#include <vector>

class aiMesh;

namespace Primitive {
    class EditorSceneFormatImporter {
        public:
            EditorSceneFormatImporter(std::shared_ptr<ProjectManager> project_manager);
            ~EditorSceneFormatImporter() = default;
            GUID import_scene(std::filesystem::path& path);

        private:
            Mesh build_meshlets(const std::vector<VertexFormat>& vertices, const std::vector<uint32_t>& indices);
            void extract_vertices(const aiMesh* mesh, std::vector<VertexFormat>& vertices);
            void extract_indices(const aiMesh* mesh, std::vector<uint32_t>& indices);
            void ensure_winding_order(const std::vector<VertexFormat>& vertices, std::vector<uint32_t>& indices);

            std::shared_ptr<ProjectManager> m_project_manager;
    };
}
