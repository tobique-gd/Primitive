#pragma once

#include "scene/resources/main/resource.h"
#include <vector>
#include "meshoptimizer.h"
#include "systems/rendering/include/formats.h"

class Mesh : public Resource {
    public:
        std::vector<VertexFormat> vertices;
        std::vector<uint32_t> indices;

        std::vector<meshopt_Meshlet> meshlets;
        std::vector<uint32_t> meshlet_vertices;
        std::vector<unsigned char> meshlet_triangles;
        std::vector<meshopt_Bounds> meshlet_bounds;








};
