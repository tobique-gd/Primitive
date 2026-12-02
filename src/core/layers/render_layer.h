#pragma once

#include "core/layers/ilayer.h"
#include "core/project/project_manager.h"
#include "editor/camera/fly_camera.h"
#include "scene/main/viewport.h"
#include "scene/3d/camera_3d.h"
#include "systems/rendering/rendering_system.h"

#include <memory>

namespace Primitive {
    class RenderLayer : public ILayer {
    public:
        RenderLayer(std::shared_ptr<RenderingSystem> renderer,
                    std::shared_ptr<ProjectManager> project_manager);

        void on_attach() override;
        void on_detach() override;
        void on_update() override;
        void on_event(std::shared_ptr<IEvent> event) override;

    private:
        std::shared_ptr<ProjectManager> m_project_manager;
        std::shared_ptr<RenderingSystem> m_renderer;

        std::unique_ptr<Window> m_root;
        SubViewport* m_scene_view = nullptr;
        Camera3D *m_camera = nullptr;

        FlyCamera m_fly_camera;
    };
}
