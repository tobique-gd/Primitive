#include "systems/rendering/render_viewport.h"

#include "systems/rendering/rhi/device.h"
#include "systems/rendering/rhi/framebuffer.h"
#include "systems/rendering/rhi/texture_2d.h"

namespace Primitive {

RenderViewport::RenderViewport(IDevice& device, glm::ivec2 size, int samples,
                               uint32_t color_format, uint32_t depth_format) : m_size(size)
{
    FramebufferDesc fb{};
    fb.width = size.x;
    fb.height = size.y;
    fb.sample_count = samples;
    fb.color_attachment.format = static_cast<decltype(fb.color_attachment.format)>(color_format);
    fb.depth_attachment.format = static_cast<decltype(fb.depth_attachment.format)>(depth_format);

    m_framebuffer = device.create_framebuffer(fb);
}

void RenderViewport::set_size(glm::ivec2 size) {
    if (size.x <= 0 || size.y <= 0 || size == m_size)
        return;

    m_size = size;
    m_framebuffer->resize(size.x, size.y);
}

std::shared_ptr<Texture2D> RenderViewport::texture() const {
    return std::static_pointer_cast<Texture2D>(m_framebuffer->get_color_attachment());
}

}
