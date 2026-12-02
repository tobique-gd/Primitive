#pragma once

#include "core/guid.h"
#include "scene/property_list.h"

#include <memory>
#include <string>
#include <vector>

class Node {
public:
    explicit Node(const std::string& name = "Node");
    virtual ~Node() = default;

    Node* add_child(std::unique_ptr<Node> child);
    bool remove_child(Node* child);

    Node* get_parent() const;
    const std::vector<std::unique_ptr<Node>>& get_children() const;

    Node* find_child(const std::string& name) const;

    const std::string& get_name() const;
    void set_name(const std::string& name);

    const Primitive::GUID& get_guid() const;

    bool is_inside_tree() const { return m_in_tree; }

    void start_tree();
    void stop_tree();

    virtual const char* get_class_name() const { return "Node"; }
    virtual void collect_properties(PropertyList& out);

protected:
    virtual void _enter_tree() {}
    virtual void _exit_tree() {}

private:
    void notify_enter_tree();
    void notify_exit_tree();

    Primitive::GUID m_guid;
    std::string m_name;
    Node* m_parent = nullptr;
    std::vector<std::unique_ptr<Node>> m_children;
    bool m_in_tree = false;
};

#define PRIMITIVE_NODE(Self, Parent) const char* get_class_name() const override { return #Self; } void collect_properties(PropertyList& out) override;
