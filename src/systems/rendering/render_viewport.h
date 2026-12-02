#pragma once

#include "systems/rendering/include/render_view.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <memory>

namespace Primitive {

class IDevice;
class IFramebuffer;
class Texture2D;

class RenderViewport {
public:
    RenderViewport(IDevice& device, glm::ivec2 size, int samples,
                   uint32_t color_format, uint32_t depth_format);

    void set_size(glm::ivec2 size);
    glm::ivec2 size() const { return m_size; }

    IFramebuffer* target() const { return m_framebuffer.get(); }
    std::shared_ptr<Texture2D> texture() const;

    RenderView view;
    bool has_view = false;

private:
    glm::ivec2 m_size;
    std::shared_ptr<IFramebuffer> m_framebuffer;
};

}
