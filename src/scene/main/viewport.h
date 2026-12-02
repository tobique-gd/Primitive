#pragma once

#include "scene/main/node.h"
#include "systems/rendering/include/render_types.h"

#include <glm/glm.hpp>

namespace Primitive {

class Camera3D;
class RenderingSystem;

class Viewport : public Node {
public:
    enum class UpdateMode { Disabled, Once, WhenVisible, Always };

    void set_size(glm::ivec2 size);
    glm::ivec2 get_size() const { return m_size; }

    Camera3D* get_camera_3d() const { return m_camera; }
    void set_camera_3d(Camera3D* camera);

    void set_update_mode(UpdateMode mode);
    UpdateMode get_update_mode() const { return m_update_mode; }
    bool needs_update();

    RenderViewportID get_render_id() const { return m_render_id; }

protected:
    void _enter_tree() override;
    void _exit_tree() override;

    virtual bool needs_render_target() const { return true; }

private:
    glm::ivec2 m_size{1, 1};
    Camera3D* m_camera = nullptr;
    RenderViewportID m_render_id = 0;
    UpdateMode m_update_mode = UpdateMode::Always;
    bool m_update_requested = true;
    int m_samples = 4;
};

class SubViewport : public Viewport {};

class Window : public Viewport {
protected:
    bool needs_render_target() const override { return false; }
};

void update_viewports(Node& root, RenderingSystem& renderer);

}
