
#pragma once

#include "imgui.h"
#include "scene/main/node.h"

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Primitive {

struct NodeTypeInfo {
    std::string name;
    std::string parent;

    const char* icon = nullptr;
    ImVec4 color;

    bool abstract = false;
    std::function<std::unique_ptr<Node>()> create;
};

class NodeRegistry {
public:
    static NodeRegistry& get() {
        static NodeRegistry instance;
        return instance;
    }

    template<typename T>
    void add(
        const std::string& name,
        const std::string& parent,
        const char* icon,
        const ImVec4& color
    ) {
        NodeTypeInfo info;

        info.name = name;
        info.parent = parent;
        info.icon = icon;
        info.color = color;
        info.abstract = false;

        info.create = []() {
            return std::make_unique<T>();
        };

        m_types[name] = std::move(info);
        m_order.push_back(name);
    }

    template<typename T>
    void add_abstract(
        const std::string& name,
        const std::string& parent,
        const char* icon,
        const ImVec4& color
    ) {
        NodeTypeInfo info;

        info.name = name;
        info.parent = parent;
        info.icon = icon;
        info.color = color;
        info.abstract = true;
        info.create = nullptr;

        m_types[name] = std::move(info);
        m_order.push_back(name);
    }

    const NodeTypeInfo* get(const std::string& name) const {
        auto it = m_types.find(name);

        if (it == m_types.end())
            return nullptr;

        return &it->second;
    }

    const std::vector<std::string>& get_order() const {
        return m_order;
    }

private:
    std::unordered_map<std::string, NodeTypeInfo> m_types;
    std::vector<std::string> m_order;
};

}
