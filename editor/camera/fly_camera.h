#pragma once

#include "scene/3d/camera_3d.h"

#include <algorithm>
#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>

namespace Primitive {

struct FlyCameraInput {
    glm::vec3 move{0.0f};
    glm::vec2 look{0.0f};
    float dt = 0.0f;
    bool fast = false;
};

class FlyCamera {
public:
    float speed = 3.0f;
    float fast_multiplier = 4.0f;
    float sensitivity = 0.005f;

    void apply(Camera3D& cam, const FlyCameraInput& in) const {
        cam.rotation.y -= in.look.x * sensitivity;
        cam.rotation.x -= in.look.y * sensitivity;
        cam.rotation.x = std::clamp(cam.rotation.x, -1.55f, 1.55f);

        const glm::mat4 r =
            glm::rotate(glm::mat4(1.0f), cam.rotation.y, glm::vec3(0, 1, 0)) *
            glm::rotate(glm::mat4(1.0f), cam.rotation.x, glm::vec3(1, 0, 0));

        const glm::vec3 forward = glm::vec3(r * glm::vec4(0, 0, -1, 0));
        const glm::vec3 right = glm::vec3(r * glm::vec4(1, 0, 0, 0));
        const glm::vec3 up = glm::vec3(0, 1, 0);

        const float s = speed * (in.fast ? fast_multiplier : 1.0f) * in.dt;
        cam.position += (right * in.move.x + up * in.move.y + forward * in.move.z) * s;
    }
};

}
