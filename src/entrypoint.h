#pragma once

#include "core/application.h"

namespace Primitive {
    extern Application* create_application(int argc, char** argv);
    }

int main(int argc, char** argv)
{
    std::unique_ptr<Primitive::Application> app(
        Primitive::create_application(argc, argv)
    );

    app->run();
    return 0;
}
