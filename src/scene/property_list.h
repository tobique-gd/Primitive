
#pragma once

#include <functional>
#include <string>
#include <vector>

class PropertyList {
public:
    enum class Type {
        Float,
        Int,
        Bool,
        String,
        Vec2,
        Vec3,
        Color
    };

    struct Property {
        std::string name;
        Type type;

        std::function<void*(void)> get;
        std::function<void(const void*)> set;

        float min = 0.0f;
        float max = 0.0f;
        float speed = 0.1f;

        bool has_range = false;
        bool read_only = false;
    };

    void add(Property property) {
        m_properties.push_back(std::move(property));
    }

    template<typename T>
    void add(
        const std::string& name,
        T* value,
        Type type
    ) {
        Property property;
        property.name = name;
        property.type = type;

        property.get = [value]() -> void* {
            return value;
        };

        property.set = [value](const void* new_value) {
            if (value)
                *value = *static_cast<const T*>(new_value);
        };

        add(std::move(property));
    }

    PropertyList& range(float min, float max) {
        if (!m_properties.empty()) {
            auto& property = m_properties.back();
            property.min = min;
            property.max = max;
            property.has_range = true;
        }
        return *this;
    }

    PropertyList& speed(float value) {
        if (!m_properties.empty())
            m_properties.back().speed = value;
        return *this;
    }

    const std::vector<Property>& get_properties() const {
        return m_properties;
    }

private:
    std::vector<Property> m_properties;
};
