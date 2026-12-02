#include "scene/main/node.h"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

Node::Node(const std::string& name) : m_name(name) {}

Node* Node::add_child(std::unique_ptr<Node> child) {
    Node* raw = child.get();
    raw->m_parent = this;
    m_children.push_back(std::move(child));

    if (m_in_tree)
        raw->notify_enter_tree();

    return raw;
}

void Node::collect_properties(PropertyList& out) {
    out.add("name", &m_name, PropertyList::Type::String);
}

bool Node::remove_child(Node* child) {
    auto it = std::find_if(m_children.begin(), m_children.end(),
        [child](const std::unique_ptr<Node>& c) { return c.get() == child; });

    if (it == m_children.end())
        return false;

    if (child->m_in_tree)
        child->notify_exit_tree();

    child->m_parent = nullptr;
    m_children.erase(it);
    return true;
}

void Node::start_tree() {
    if (!m_in_tree)
        notify_enter_tree();
}

void Node::stop_tree() {
    if (m_in_tree)
        notify_exit_tree();
}

void Node::notify_enter_tree() {
    m_in_tree = true;
    _enter_tree();
    for (auto& c : m_children)
        c->notify_enter_tree();
}

void Node::notify_exit_tree() {
    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it)
        (*it)->notify_exit_tree();
    _exit_tree();
    m_in_tree = false;
}

Node* Node::get_parent() const {
    return m_parent;
}

const std::vector<std::unique_ptr<Node>>& Node::get_children() const {
    return m_children;
}

Node* Node::find_child(const std::string& name) const {
    for (const auto& child : m_children) {
        if (child->m_name == name)
            return child.get();
    }

    return nullptr;
}

const std::string& Node::get_name() const {
    return m_name;
}

void Node::set_name(const std::string& name) {
    m_name = name;
}

const Primitive::GUID& Node::get_guid() const {
    return m_guid;
}
