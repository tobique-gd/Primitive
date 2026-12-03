#include "editor/panels/hierarchy_panel.h"
#include "editor/editor_state.h"
#include "editor/ui/IconsFontAwesome6.h"
#include "editor/ui/ui_theme.h"

#include "imgui.h"
#include "scene/main/node.h"
#include "scene/node_registry.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Primitive {

    namespace {
        constexpr float kButtonSize = 28.0f;
        constexpr float kDialogButtonWidth = 90.0f;
        constexpr const char* kAddNodeDialog = "Add Node";

        char g_filter[128] = "";
        char g_type_filter[128] = "";
        std::string g_selected_type;

        struct NodeStyle {
            const char* icon;
            ImVec4 color;
        };

        NodeStyle style_for(Node* node) {
            if (!node)
                return { ICON_FA_CIRCLE_NODES, UIColors::text_disabled };

            const auto* info = NodeRegistry::get().get(node->get_class_name());

            if (!info)
                return { ICON_FA_CIRCLE_NODES, UIColors::text_disabled };

            return { info->icon ? info->icon : ICON_FA_CIRCLE_NODES, info->color };
        }

        bool contains_nocase(const std::string& haystack, const char* needle) {
            if (!needle || !*needle)
                return true;

            auto it = std::search(
                haystack.begin(), haystack.end(),
                needle, needle + std::strlen(needle),
                [](char a, char b) {
                    return std::tolower(static_cast<unsigned char>(a)) ==
                           std::tolower(static_cast<unsigned char>(b));
                });

            return it != haystack.end();
        }

        bool matches_filter(Node* node) {
            if (!node)
                return false;

            if (!g_filter[0])
                return true;

            if (contains_nocase(node->get_name(), g_filter))
                return true;

            for (const auto& child : node->get_children()) {
                if (matches_filter(child.get()))
                    return true;
            }

            return false;
        }

        std::vector<const NodeTypeInfo*> children_of(const std::string& parent) {
            std::vector<const NodeTypeInfo*> result;

            for (const auto& name : NodeRegistry::get().get_order()) {
                const NodeTypeInfo* info = NodeRegistry::get().get(name);

                if (info && info->parent == parent)
                    result.push_back(info);
            }

            return result;
        }

        bool type_matches_filter(const NodeTypeInfo* info) {
            if (!g_type_filter[0])
                return true;

            if (!info->abstract && contains_nocase(info->name, g_type_filter))
                return true;

            for (const NodeTypeInfo* child : children_of(info->name)) {
                if (type_matches_filter(child))
                    return true;
            }

            return false;
        }

        void draw_type_tree(const std::string& parent, bool& confirmed);

        void draw_type_row(const NodeTypeInfo* info, bool& confirmed) {
            const auto children = children_of(info->name);
            const bool selectable = !info->abstract;

            ImGuiTreeNodeFlags flags =
                ImGuiTreeNodeFlags_OpenOnArrow |
                ImGuiTreeNodeFlags_SpanAvailWidth |
                ImGuiTreeNodeFlags_FramePadding |
                ImGuiTreeNodeFlags_DefaultOpen;

            if (children.empty())
                flags |= ImGuiTreeNodeFlags_Leaf;

            if (selectable && g_selected_type == info->name)
                flags |= ImGuiTreeNodeFlags_Selected;

            if (g_type_filter[0])
                ImGui::SetNextItemOpen(true, ImGuiCond_Always);

            const bool opened = ImGui::TreeNodeEx(info->name.c_str(), flags, "%s", "");

            if (selectable && ImGui::IsItemClicked(ImGuiMouseButton_Left) && !ImGui::IsItemToggledOpen())
                g_selected_type = info->name;

            if (selectable && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                g_selected_type = info->name;
                confirmed = true;
            }

            ImGui::SameLine(0.0f, 2.0f);

            ImGui::PushStyleColor(ImGuiCol_Text, selectable ? info->color : UIColors::text_disabled);
            ImGui::TextUnformatted(info->icon ? info->icon : ICON_FA_CIRCLE_NODES);
            ImGui::PopStyleColor();

            ImGui::SameLine(0.0f, 8.0f);

            ImGui::PushStyleColor(ImGuiCol_Text, selectable ? UIColors::text : UIColors::text_disabled);
            ImGui::TextUnformatted(info->name.c_str());
            ImGui::PopStyleColor();

            if (!opened)
                return;

            draw_type_tree(info->name, confirmed);
            ImGui::TreePop();
        }

        void draw_type_tree(const std::string& parent, bool& confirmed) {
            for (const NodeTypeInfo* info : children_of(parent)) {
                if (!type_matches_filter(info))
                    continue;

                draw_type_row(info, confirmed);
            }
        }

        std::unique_ptr<Node> create_selected_node() {
            const NodeTypeInfo* info = NodeRegistry::get().get(g_selected_type);

            if (!info || !info->create)
                return nullptr;

            return info->create();
        }

        void open_add_node_dialog() {
            g_type_filter[0] = '\0';
            g_selected_type.clear();
            ImGui::OpenPopup(kAddNodeDialog);
        }

        std::unique_ptr<Node> draw_add_node_dialog() {
            ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
            ImGui::SetNextWindowSize(ImVec2(420.0f, 492.0f), ImGuiCond_Appearing);

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));
            const bool visible = ImGui::BeginPopupModal(kAddNodeDialog, nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings);
            ImGui::PopStyleVar();

            if (!visible)
                return nullptr;

            if (ImGui::IsWindowAppearing())
                ImGui::SetKeyboardFocusHere();

            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputTextWithHint("##type_filter", ICON_FA_MAGNIFYING_GLASS "  Search", g_type_filter, sizeof(g_type_filter));

            constexpr float kFooterPadding = 6.0f;
            const float footer_height = kButtonSize + kFooterPadding + ImGui::GetStyle().ItemSpacing.y;

            ImGui::PushStyleColor(ImGuiCol_ChildBg, UIColors::input);
            ImGui::PushStyleColor(ImGuiCol_Header, UIColors::selection);
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, UIColors::button_hover);
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, UIColors::button_active);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 4.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 2.0f));

            bool confirmed = false;

            ImGui::BeginChild("##type_tree", ImVec2(0.0f, -footer_height), ImGuiChildFlags_Borders);
            draw_type_tree("", confirmed);
            ImGui::EndChild();

            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(4);

            ImGui::Dummy(ImVec2(0.0f, kFooterPadding - ImGui::GetStyle().ItemSpacing.y));

            const float spacing = ImGui::GetStyle().ItemSpacing.x;
            const float buttons_width = kDialogButtonWidth * 2.0f + spacing;

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - buttons_width);

            if (ImGui::Button("Cancel", ImVec2(kDialogButtonWidth, kButtonSize)))
                ImGui::CloseCurrentPopup();

            ImGui::SameLine();

            ImGui::BeginDisabled(g_selected_type.empty());

            ImGui::PushStyleColor(ImGuiCol_Button, UIColors::accent);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, UIColors::accent_hover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, UIColors::accent_active);
            ImGui::PushStyleColor(ImGuiCol_Text, UIColors::background);

            if (ImGui::Button("Add", ImVec2(kDialogButtonWidth, kButtonSize)))
                confirmed = true;

            ImGui::PopStyleColor(4);
            ImGui::EndDisabled();

            std::unique_ptr<Node> result;

            if (confirmed) {
                result = create_selected_node();
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();

            return result;
        }

        bool icon_button(const char* label, const char* tooltip, float icon_scale = 1.0f) {
            ImGui::PushStyleColor(ImGuiCol_Button, UIColors::transparent);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, UIColors::button_hover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, UIColors::button_active);
            ImGui::PushStyleColor(ImGuiCol_Text, UIColors::text);

            ImGui::SetWindowFontScale(icon_scale);
            const bool clicked = ImGui::Button(label, ImVec2(kButtonSize, kButtonSize));
            ImGui::SetWindowFontScale(1.0f);

            ImGui::PopStyleColor(4);

            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                ImGui::SetTooltip("%s", tooltip);

            return clicked;
        }
    }

    void HierarchyPanel::add_node_to_scene(std::unique_ptr<Node> node) {
        if (!node)
            return;

        auto scene = m_project_manager->get_scene_manager()->get_open_scene();

        if (!scene)
            return;

        Node* selected_node = m_editor_state->temporary.selected_node;

        if (selected_node) {
            selected_node->add_child(std::move(node));
            return;
        }

        scene->get_root()->add_child(std::move(node));
    }

    void HierarchyPanel::on_imgui_render() {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 4.0f));

        ImGui::Begin("World Inspector");

        ImGui::PopStyleVar(2);

        auto scene = m_project_manager->get_scene_manager()->get_open_scene();

        if (!scene) {
            ImGui::End();
            return;
        }

        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);

        if (icon_button(ICON_FA_PLUS "###add_node", "Add node", 1.2f))
            open_add_node_dialog();

        add_node_to_scene(draw_add_node_dialog());

        ImGui::SameLine();

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, (kButtonSize - ImGui::GetFontSize()) * 0.5f));

        ImGui::SetNextItemWidth(-FLT_MIN);

        ImGui::InputTextWithHint("##hierarchy_filter", ICON_FA_MAGNIFYING_GLASS "  Filter", g_filter, sizeof(g_filter));

        ImGui::PopStyleVar();
        ImGui::PopStyleVar();

        ImGui::Dummy(ImVec2(0.0f, 2.0f));

        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 4.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 2.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_IndentSpacing, 18.0f);

        ImGui::PushStyleColor(ImGuiCol_Header, UIColors::content);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, UIColors::button_hover);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, UIColors::button_active);

        ImGui::BeginChild("HierarchyTree", ImVec2(0, 0), ImGuiChildFlags_None);

        Node* root = scene->get_root();

        if (root && matches_filter(root))
            render_node(root);

        if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered())
            m_editor_state->temporary.selected_node = nullptr;

        ImGui::EndChild();

        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar(4);

        ImGui::End();
    }

    void HierarchyPanel::render_node(Node* node) {
        if (!node)
            return;

        const bool filtering = g_filter[0] != '\0';

        if (filtering && !matches_filter(node))
            return;

        ImGuiTreeNodeFlags flags =
            ImGuiTreeNodeFlags_OpenOnArrow |
            ImGuiTreeNodeFlags_SpanAvailWidth |
            ImGuiTreeNodeFlags_AllowOverlap |
            ImGuiTreeNodeFlags_FramePadding |
            ImGuiTreeNodeFlags_DefaultOpen;

        const auto& children = node->get_children();

        if (children.empty())
            flags |= ImGuiTreeNodeFlags_Leaf;

        const bool is_selected = m_editor_state->temporary.selected_node == node;

        if (is_selected)
            flags |= ImGuiTreeNodeFlags_Selected;

        if (filtering)
            ImGui::SetNextItemOpen(true, ImGuiCond_Always);

        const bool opened = ImGui::TreeNodeEx(static_cast<void*>(node), flags, "%s", "");

        if (ImGui::IsItemClicked(ImGuiMouseButton_Left) || ImGui::IsItemClicked(ImGuiMouseButton_Right))
            m_editor_state->temporary.selected_node = node;

        const NodeStyle style = style_for(node);

        ImGui::SameLine(0.0f, 2.0f);

        ImGui::PushStyleColor(ImGuiCol_Text, style.color);
        ImGui::TextUnformatted(style.icon);
        ImGui::PopStyleColor();

        ImGui::SameLine(0.0f, 8.0f);

        ImGui::PushStyleColor(ImGuiCol_Text, is_selected ? UIColors::accent : UIColors::text);

        ImGui::TextUnformatted(node->get_name().c_str());

        ImGui::PopStyleColor();

        if (!opened)
            return;

        for (const auto& child : children)
            render_node(child.get());

        ImGui::TreePop();
    }

}
