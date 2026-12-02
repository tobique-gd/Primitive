#include "editor/panels/inspector_panel.h"
#include "editor/ui/IconsFontAwesome6.h"
#include "imgui.h"
#include "scene/main/node.h"

namespace Primitive {
    void InspectorPanel::on_imgui_render() {

        ImGui::Begin("Node Inspector");

        if (m_editor_state->temporary.selected_node == nullptr) {
            ImGui::End();
            return;
        }

        auto scene = m_project_manager->get_scene_manager()->get_open_scene();

        Node* selected_node = m_editor_state->temporary.selected_node;

		// Laura engine https://github.com/jakubg05/Laura/blob/main/LauraEditor/src/Panels/InspectorPanel/InspectorPanel.cpp
		std::string name = selected_node->get_name();
		char buffer[256];
		memset(buffer, 0, sizeof(buffer));
		strcpy(buffer, name.c_str());
		ImGui::AlignTextToFramePadding();
		ImGui::Text(ICON_FA_TAG "  Name:"); ImGui::SameLine();

		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		if (ImGui::InputTextWithHint("##Name Component", "Node name", buffer, sizeof(buffer))) {
			name = std::string(buffer);
			selected_node->set_name(name);
		}

        ImGui::End();

    }


}
