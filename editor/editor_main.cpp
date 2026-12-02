#include "editor/layers/editor_layer.h"
#include "core/layers/render_layer.h"

#include "entrypoint.h"
#include "editor/node_registration.cpp"

namespace Primitive {
    class Editor : public Application
    {
    public:
        Editor(int argc, char** argv)
            : Application(argc, argv)
        {
            register_node_types();

            _layer_stack->push_layer(
                std::make_shared<RenderLayer>(_renderer, _project_manager)
            );

            _layer_stack->push_layer(
                std::make_shared<EditorLayer>(_window, _project_manager, _renderer)
            );
        }

        ~Editor() override = default;
    };

    Application* create_application(int argc, char** argv)
    {
        return new Editor(argc, argv);
    }
}
