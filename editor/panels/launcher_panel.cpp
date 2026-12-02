#include "editor/panels/launcher_panel.h"

#include "editor/import/resource_importer_scene.h"
#include "editor/ui/IconsFontAwesome6.h"
#include "editor/ui/ui_theme.h"

#include "imgui.h"

#include <nfd.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cfloat>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <cstdlib>
#include <fstream>
#include <numeric>
#include <vector>

namespace Primitive
{
    namespace
    {
        struct ProjectEntry
        {
            std::string name;
            std::string path;
            std::string modified = "—";
            std::string version = "—";
            bool missing = false;
            std::int64_t last_opened = 0;
        };

        struct Columns
        {
            float name_x;
            float name_right;
            float modified_x;
            float version_x;
        };

        enum class RowEvent
        {
            None,
            Selected,
            Opened
        };

        constexpr const char* project_file_name = "project.primitive";
        constexpr const char* project_file_extension = "primitive";

        std::string format_modified(const std::filesystem::path& file)
        {
            std::error_code ec;
            const auto file_time = std::filesystem::last_write_time(file, ec);

            if (ec)
                return "—";

            const auto system_time = std::chrono::time_point_cast<std::chrono::system_clock::duration>(file_time - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
            const std::time_t time = std::chrono::system_clock::to_time_t(system_time);

            char buffer[32];
            std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", std::localtime(&time));

            return buffer;
        }

        std::string read_engine_version(const std::filesystem::path& file)
        {
            ProjectFile project_file;

            if (!project_file.load(file))
                return "—";

            if (project_file.engine_version.empty())
                return "—";

            return project_file.engine_version;
        }

        void refresh_entry(ProjectEntry& project)
        {
            const auto file = std::filesystem::path(project.path) / project_file_name;

            project.missing = !std::filesystem::exists(file);
            project.modified = format_modified(file);
            project.version = read_engine_version(file);
        }


        std::filesystem::path get_projects_file()
        {
            const char* home = std::getenv("HOME");

            if (!home)
                return {};

            return std::filesystem::path(home)
                / "Library"
                / "Application Support"
                / "Primitive"
                / "projects.txt";
        }

        void save_projects(const std::vector<ProjectEntry>& projects)
        {
            const auto file = get_projects_file();

            if (file.empty())
                return;

            std::error_code ec;
            std::filesystem::create_directories(file.parent_path(), ec);

            if (ec)
                return;


            auto temp = file;
            temp += ".tmp";

            {
                std::ofstream output(temp, std::ios::trunc);

                if (!output)
                    return;

                for (const auto& project : projects)
                    output << project.last_opened << '\t' << project.path << '\n';

                output.flush();

                if (!output)
                {
                    std::filesystem::remove(temp, ec);
                    return;
                }
            }

            std::filesystem::rename(temp, file, ec);

            if (ec)
                std::filesystem::remove(temp, ec);
        }


        bool parse_project_line(std::string line, std::int64_t& last_opened, std::string& path)
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            if (line.empty())
                return false;

            last_opened = 0;
            path = line;

            const size_t tab = line.find('\t');

            if (tab != std::string::npos && tab > 0)
            {
                const std::string number = line.substr(0, tab);

                if (std::all_of(number.begin(), number.end(), [](unsigned char c) { return std::isdigit(c) != 0; }))
                {
                    last_opened = std::strtoll(number.c_str(), nullptr, 10);
                    path = line.substr(tab + 1);
                }
            }

            return !path.empty();
        }

        std::vector<ProjectEntry> load_projects()
        {
            std::vector<ProjectEntry> projects;

            const auto file = get_projects_file();

            if (file.empty())
                return projects;

            std::ifstream input(file);
            std::string line;

            while (std::getline(input, line))
            {
                std::int64_t last_opened = 0;
                std::string path_string;

                if (!parse_project_line(line, last_opened, path_string))
                    continue;

                const std::filesystem::path path(path_string);

                ProjectEntry project;
                project.name = path.filename().string();
                project.path = path.string();
                project.last_opened = last_opened;
                refresh_entry(project);

                projects.push_back(std::move(project));
            }

            return projects;
        }

        std::vector<ProjectEntry>& get_projects()
        {
            static std::vector<ProjectEntry> projects = load_projects();
            return projects;
        }

        void add_project(const std::filesystem::path& path)
        {
            std::error_code ec;
            const auto absolute = std::filesystem::absolute(path, ec).lexically_normal();

            if (ec)
                return;

            auto& projects = get_projects();
            const std::string project_path = absolute.string();

            for (auto& project : projects)
            {
                if (project.path != project_path)
                    continue;

                refresh_entry(project);
                save_projects(projects);
                return;
            }

            ProjectEntry project;
            project.name = absolute.filename().string();
            project.path = project_path;
            project.last_opened = static_cast<std::int64_t>(std::time(nullptr));
            refresh_entry(project);

            projects.push_back(std::move(project));
            save_projects(projects);
        }

        bool remove_project(int index)
        {
            auto& projects = get_projects();

            if (index < 0 || index >= static_cast<int>(projects.size()))
                return false;

            projects.erase(projects.begin() + index);
            save_projects(projects);
            return true;
        }

        constexpr float page_padding = 24.0f;
        constexpr float top_bar_height = 0.0f;
        constexpr float toolbar_height = 64.0f;
        constexpr float table_header_height = 32.0f;
        constexpr float status_height = 32.0f;
        constexpr float list_top = top_bar_height + toolbar_height + table_header_height;
        constexpr float control_height = 32.0f;
        constexpr float control_spacing = 8.0f;
        constexpr float control_padding_x = 16.0f;
        constexpr float control_rounding = 4.0f;
        constexpr float search_max_width = 360.0f;
        constexpr float row_height = 48.0f;
        constexpr float modified_column_width = 160.0f;
        constexpr float version_column_width = 96.0f;
        constexpr float dialog_label_column = 120.0f;
        constexpr float dialog_padding = 24.0f;
        constexpr float dialog_button_width = 96.0f;
        constexpr float column_gap = 16.0f;


        std::optional<std::filesystem::path> pick_folder()
        {
            NFD::UniquePath selected;

            if (NFD::PickFolder(selected) != NFD_OKAY)
                return std::nullopt;

            return std::filesystem::path(selected.get());
        }

        std::optional<std::filesystem::path> pick_project_file() {
            NFD::UniquePath selected;
            const nfdfilteritem_t filters[1] = { { "Primitive Project", project_file_extension } };

            if (NFD::OpenDialog(selected, filters, 1) != NFD_OKAY)
                return std::nullopt;

            return std::filesystem::path(selected.get());
        }

        std::filesystem::path project_file_of(const ProjectEntry& project)
        {
            return std::filesystem::path(project.path) / project_file_name;
        }

        Columns make_columns(float width)
        {
            const float version_x = width - page_padding - version_column_width;
            const float modified_x = version_x - modified_column_width;

            return { page_padding, modified_x - column_gap, modified_x, version_x };
        }

        float button_width(const char* label)
        {
            return ImGui::CalcTextSize(label).x + control_padding_x * 2.0f;
        }

        void begin_fullscreen_window(ImGuiWindowFlags window_flags)
        {
            const ImGuiViewport* viewport = ImGui::GetMainViewport();

            ImGui::SetNextWindowPos(viewport->WorkPos);
            ImGui::SetNextWindowSize(viewport->WorkSize);
            ImGui::SetNextWindowViewport(viewport->ID);

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, UIColors::background);

            ImGui::Begin("##launcher", nullptr, window_flags);

            ImGui::PopStyleColor();
            ImGui::PopStyleVar(3);
        }

        void push_primary_button_style()
        {
            ImGui::PushStyleColor(ImGuiCol_Button, UIColors::accent);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, UIColors::accent_hover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, UIColors::accent_active);
            ImGui::PushStyleColor(ImGuiCol_Text, UIColors::background);
        }

        void pop_primary_button_style()
        {
            ImGui::PopStyleColor(4);
        }

        void draw_divider(float y)
        {
            const ImVec2 origin = ImGui::GetWindowPos();
            const float width = ImGui::GetWindowWidth();

            ImGui::GetWindowDrawList()->AddLine(ImVec2(origin.x, origin.y + y), ImVec2(origin.x + width, origin.y + y), ImGui::GetColorU32(UIColors::border));
        }


        void draw_table_header()
        {
            const ImVec2 origin = ImGui::GetWindowPos();
            const Columns columns = make_columns(ImGui::GetWindowWidth());
            const float text_y = origin.y + top_bar_height + toolbar_height + (table_header_height - ImGui::GetTextLineHeight()) * 0.5f;
            const ImU32 color = ImGui::GetColorU32(UIColors::text_disabled);
            ImDrawList* draw_list = ImGui::GetWindowDrawList();

            draw_list->AddText(ImVec2(origin.x + columns.name_x, text_y), color, "Name");
            draw_list->AddText(ImVec2(origin.x + columns.modified_x, text_y), color, "Modified");
            draw_list->AddText(ImVec2(origin.x + columns.version_x, text_y), color, "Engine");

            draw_divider(list_top);
        }

        void draw_status_bar()
        {
            const ImVec2 origin = ImGui::GetWindowPos();
            const float top = ImGui::GetWindowHeight() - status_height;
            const float text_y = origin.y + top + (status_height - ImGui::GetTextLineHeight()) * 0.5f;
            const ImU32 color = ImGui::GetColorU32(UIColors::text_disabled);
            const size_t count = get_projects().size();
            const std::string summary = std::to_string(count) + (count == 1 ? " project" : " projects");
            const char* engine = "Primitive Engine";
            const float engine_width = ImGui::CalcTextSize(engine).x;
            ImDrawList* draw_list = ImGui::GetWindowDrawList();

            draw_divider(top);

            draw_list->AddText(ImVec2(origin.x + page_padding, text_y), color, summary.c_str());
            draw_list->AddText(ImVec2(origin.x + ImGui::GetWindowWidth() - page_padding - engine_width, text_y), color, engine);
        }

        void draw_empty_state(const char* title, const char* hint)
        {
            const float width = ImGui::GetContentRegionAvail().x;

            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 64.0f);

            ImGui::SetCursorPosX((width - ImGui::CalcTextSize(title).x) * 0.5f);
            ImGui::TextUnformatted(title);

            ImGui::SetCursorPosX((width - ImGui::CalcTextSize(hint).x) * 0.5f);
            ImGui::TextDisabled("%s", hint);
        }

        char project_initial(const ProjectEntry& project)
        {
            if (project.name.empty())
                return '?';

            return static_cast<char>(std::toupper(static_cast<unsigned char>(project.name[0])));
        }

        RowEvent draw_project_row(int index, const ProjectEntry& project, bool selected, const Columns& columns)
        {
            ImGui::PushID(index);

            const float width = ImGui::GetContentRegionAvail().x;
            const ImVec2 min = ImGui::GetCursorScreenPos();
            const ImVec2 max(min.x + width, min.y + row_height);

            ImGui::InvisibleButton("##row", ImVec2(width, row_height));

            const bool hovered = ImGui::IsItemHovered();
            const bool clicked = ImGui::IsItemClicked();
            const bool opened = hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

            ImDrawList* draw_list = ImGui::GetWindowDrawList();

            if (hovered || selected)
                draw_list->AddRectFilled(min, max, ImGui::GetColorU32(selected ? UIColors::panel_header : UIColors::panel));

            draw_list->AddLine(ImVec2(min.x, max.y - 1.0f), ImVec2(max.x, max.y - 1.0f), ImGui::GetColorU32(UIColors::border));

            const float line_height = ImGui::GetTextLineHeight();
            const float block_top = min.y + (row_height - line_height * 2.0f - 4.0f) * 0.5f;
            const float center_top = min.y + (row_height - line_height) * 0.5f;
            const ImU32 name_color = ImGui::GetColorU32(project.missing ? UIColors::text_disabled : UIColors::text);
            const ImU32 muted_color = ImGui::GetColorU32(UIColors::text_disabled);


            draw_list->PushClipRect(ImVec2(min.x + columns.name_x, min.y), ImVec2(min.x + columns.name_right, max.y), true);
            draw_list->AddText(ImVec2(min.x + columns.name_x, block_top), name_color, project.name.c_str());
            draw_list->AddText(ImVec2(min.x + columns.name_x, block_top + line_height + 4.0f), muted_color, project.path.c_str());
            draw_list->PopClipRect();

            draw_list->AddText(ImVec2(min.x + columns.modified_x, center_top), muted_color, project.missing ? "Folder not found" : project.modified.c_str());
            draw_list->AddText(ImVec2(min.x + columns.version_x, center_top), muted_color, project.version.c_str());

            ImGui::PopID();

            if (opened)
                return RowEvent::Opened;

            if (clicked)
                return RowEvent::Selected;

            return RowEvent::None;
        }



        void draw_dialog_label(const char* text)
        {
            ImGui::AlignTextToFramePadding();
            ImGui::PushStyleColor(ImGuiCol_Text, UIColors::text_disabled);
            ImGui::TextUnformatted(text);
            ImGui::PopStyleColor();
            ImGui::SameLine(dialog_label_column);
        }
    }

    void Launcher::on_imgui_render(ImGuiWindowFlags window_flags)
    {
        begin_fullscreen_window(window_flags);

        draw_toolbar();
        draw_table_header();
        draw_project_list();
        draw_status_bar();

        ImGui::End();

        if (m_create_project_window_open)
            draw_create_project_window();
    }

    void Launcher::import_project()
    {
        const auto picked = pick_project_file();

        if (!picked)
            return;

        add_project(picked->parent_path());
    }

    void Launcher::browse_location()
    {
        const auto picked = pick_folder();

        if (!picked)
            return;

        std::snprintf(m_new_project_location, sizeof(m_new_project_location), "%s", picked->string().c_str());
    }

    void Launcher::draw_toolbar()
    {
        const char* import_label = ICON_FA_FILE_IMPORT "  Import";
        const char* new_label = ICON_FA_FILE_CIRCLE_PLUS "  New Project";
        const char* remove_label = ICON_FA_TRASH "  Remove";
        const float remove_width = button_width(remove_label);
        const float import_width = button_width(import_label);
        const float new_width = button_width(new_label);
        const float new_x = ImGui::GetWindowWidth() - page_padding - new_width;
        const float import_x = new_x - control_spacing - import_width;
        const float remove_x = import_x - control_spacing - remove_width;
        const float search_width = std::min(search_max_width, remove_x - page_padding - control_spacing * 2.0f);
        const float y = top_bar_height + (toolbar_height - control_height) * 0.5f;

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(control_padding_x, (control_height - ImGui::GetFontSize()) * 0.5f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, control_rounding);

        ImGui::SetCursorPos(ImVec2(page_padding, y));
        ImGui::SetNextItemWidth(search_width);

        if (ImGui::InputTextWithHint("##search", "Search projects", m_filter.InputBuf, IM_ARRAYSIZE(m_filter.InputBuf)))
            m_filter.Build();

        const bool has_selection = m_selected_project >= 0 &&
            m_selected_project < static_cast<int>(get_projects().size());

        ImGui::SetCursorPos(ImVec2(remove_x, y));

        ImGui::BeginDisabled(!has_selection);
        const bool remove_clicked = ImGui::Button(remove_label, ImVec2(remove_width, control_height));
        ImGui::EndDisabled();

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("Remove the selected project from this list (files are not deleted)");

        ImGui::SetCursorPos(ImVec2(import_x, y));
        const bool import_clicked = ImGui::Button(import_label, ImVec2(import_width, control_height));

        ImGui::SetCursorPos(ImVec2(new_x, y));

        push_primary_button_style();
        const bool new_clicked = ImGui::Button(new_label, ImVec2(new_width, control_height));
        pop_primary_button_style();

        ImGui::PopStyleVar(2);

        if (new_clicked)
            m_create_project_window_open = true;

        if (remove_clicked && remove_project(m_selected_project))
            m_selected_project = -1;

        if (import_clicked)
            import_project();
    }

    void Launcher::draw_project_list()
    {
        const Columns columns = make_columns(ImGui::GetWindowWidth());
        const float height = ImGui::GetWindowHeight() - list_top - status_height;

        ImGui::SetCursorPos(ImVec2(0.0f, list_top));

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

        ImGui::BeginChild("##projects", ImVec2(0.0f, height), ImGuiChildFlags_None);

        ImGui::PopStyleColor();
        ImGui::PopStyleVar();

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

        int visible_count = 0;

        auto& projects = get_projects();

        std::vector<int> order(projects.size());
        std::iota(order.begin(), order.end(), 0);
        std::stable_sort(order.begin(), order.end(), [&projects](int a, int b)
        {
            return projects[a].last_opened > projects[b].last_opened;
        });

        for (const int index : order)
        {
            const ProjectEntry& project = projects[index];

            if (!m_filter.PassFilter(project.name.c_str()) &&
                !m_filter.PassFilter(project.path.c_str()))
                continue;

            ++visible_count;

            const RowEvent event = draw_project_row(
                index,
                project,
                index == m_selected_project,
                columns
            );

            if (event == RowEvent::None)
                continue;

            m_selected_project = index;

            if (event != RowEvent::Opened || project.missing)
                continue;

            projects[index].last_opened = static_cast<std::int64_t>(std::time(nullptr));
            save_projects(projects);

            m_project_manager->open_project(project_file_of(projects[index]));
        }

        ImGui::PopStyleVar();

        if (visible_count == 0 && m_filter.IsActive())
            draw_empty_state("No matching projects", "Try a different name or path.");

        if (visible_count == 0 && !m_filter.IsActive())
            draw_empty_state("No projects yet", "Create a new project or import an existing one.");

        ImGui::EndChild();
    }

    void Launcher::draw_create_project_window()
    {
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        const ImVec2 center(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f, viewport->WorkPos.y + viewport->WorkSize.y * 0.5f);

        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(480.0f, 200.0f), ImGuiCond_Appearing);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(dialog_padding, dialog_padding));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, UIColors::panel);

        ImGui::Begin("New Project", &m_create_project_window_open, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

        ImGui::PopStyleVar();

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12.0f, 8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, control_rounding);

        draw_dialog_label("Name");
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint("##project_name", "Project name", m_new_project_name, IM_ARRAYSIZE(m_new_project_name));

        draw_dialog_label("Location");
        ImGui::SetNextItemWidth(-(control_height + control_spacing));
        ImGui::InputTextWithHint("##project_location", "Folder path", m_new_project_location, IM_ARRAYSIZE(m_new_project_location));

        ImGui::SameLine();

        const bool browse_clicked = ImGui::Button(ICON_FA_FOLDER_OPEN "##browse", ImVec2(control_height, control_height));

        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Browse for a folder");

        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - dialog_padding - dialog_button_width * 2.0f - control_spacing);
        ImGui::SetCursorPosY(ImGui::GetWindowHeight() - dialog_padding - control_height);

        const bool can_create = m_new_project_name[0] != '\0' && m_new_project_location[0] != '\0';
        const bool cancel_clicked = ImGui::Button("Cancel", ImVec2(dialog_button_width, control_height));

        ImGui::SameLine();

        ImGui::BeginDisabled(!can_create);
        push_primary_button_style();
        const bool create_clicked = ImGui::Button("Create", ImVec2(dialog_button_width, control_height));
        pop_primary_button_style();
        ImGui::EndDisabled();

        ImGui::PopStyleVar(2);

        ImGui::End();
        ImGui::PopStyleColor();

        if (browse_clicked)
            browse_location();

        if (cancel_clicked)
            m_create_project_window_open = false;

        if (!create_clicked)
            return;

        const auto project_path =
            std::filesystem::path(m_new_project_location) / m_new_project_name;

        if (!m_project_manager->new_project(project_path))
            return;

        add_project(project_path);

        m_create_project_window_open = false;
        m_new_project_name[0] = '\0';
        m_new_project_location[0] = '\0';

    }
}
