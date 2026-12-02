#pragma once

#include "core/events/window_events.h"
#include "systems/display/iwindow.h"
#include "core/layers/layer_stack.h"
#include "systems/display/display_system.h"
#include "systems/rendering/backends/metal/metal_renderer.h"
#include "systems/rendering/rendering_system.h"

#include <iostream>
#include <memory>
#include <filesystem>

namespace Primitive {

    class Application
    {
    public:
      Application(int argc, char **argv) {
            parse_arguments(argc, argv);

            _display_system = std::make_shared<DisplaySystem>();
            _window = _display_system->create_window();
            _window->set_event_callback([this](IEvent& e) { on_event(e); });

            _project_manager = std::make_shared<ProjectManager>();
            _layer_stack = std::make_shared<LayerStack>();
            _renderer = std::make_shared<MetalRenderer>();

            _renderer->init(*_window, _project_manager);

            if (argc > 1) {
                std::filesystem::path project_path = argv[1];
                _project_manager->open_project(project_path);
                _window->maximize();
            }
        }

        virtual ~Application() = default;

        void on_event(IEvent& e)
        {
            if (e.get_type() == EventType::WINDOW_RESIZE)
            {
                auto& resize = static_cast<WindowResizeEvent&>(e);
                _renderer->on_window_resize(resize.width, resize.height);
            }
        }

        void run()
        {
            while (!_window->should_close())
            {
                _renderer->begin_frame();

                _window->on_update();
                _layer_stack->on_update();

                _renderer->end_frame();
            }
        }

    protected:

        void parse_arguments(int argc, char** argv)
        {
            if (argc > 1)
                _project_path = std::filesystem::path(argv[1]);
        }

        std::filesystem::path _project_path;

        std::shared_ptr<IWindow> _window;
        std::shared_ptr<LayerStack> _layer_stack;
        std::shared_ptr<ProjectManager> _project_manager;
        std::shared_ptr<RenderingSystem> _renderer;
        std::shared_ptr<DisplaySystem> _display_system;
    };
}
