#pragma once
#include <glm/glm.hpp>

namespace Primitive {

struct RenderView {
    glm::mat4 view{1.0f};
    glm::mat4 proj{1.0f};
    glm::mat4 view_proj{1.0f};
    glm::vec3 camera_pos{0.0f};
    glm::ivec2 viewport{1, 1};

    glm::mat4 sky_view_proj() const {
        glm::mat4 v = glm::mat4(glm::mat3(view));
        return proj * v;
    }
};

}
