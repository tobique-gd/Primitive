#pragma once

#include "core/events/event_type.h"
#include "core/events/ievent.h"
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include "systems/rendering/rhi/texture_2d.h"
#include <memory>

namespace Primitive {
    struct NewFrameRenderedEvent : public IEvent {
        std::shared_ptr<Texture2D> frame;

        NewFrameRenderedEvent(std::shared_ptr<Texture2D> frame) : frame(std::move(frame)) {}

        inline EventType get_type() const override { return EventType::NEW_FRAME_RENDERED; }
    };

    struct ViewportSizeChangedEvent : public IEvent {
        int width;
        int height;

        ViewportSizeChangedEvent(int v_width, int v_height) : width(v_width), height(v_height) {}

        inline EventType get_type() const override { return EventType::VIEWPORT_SIZE_CHANGED; }
    };

    struct ViewportCameraInputEvent : public IEvent {
        ViewportCameraInputEvent(glm::vec3 move, glm::vec2 look, float dt, bool fast)
            : move(move), look(look), dt(dt), fast(fast) {}

        EventType get_type() const override { return EventType::VIEWPORT_CAMERA_INPUT; }

        glm::vec3 move;
        glm::vec2 look;
        float dt;
        bool fast;
    };
}
