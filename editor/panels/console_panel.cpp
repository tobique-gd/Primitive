#include "editor/panels/console_panel.h"
#include "core/log/log.h"
#include "editor/ui/IconsFontAwesome6.h"
#include "editor/ui/ui_theme.h"
#include "imgui.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

namespace Primitive {

    namespace {
        constexpr float kSidebarWidth = 56.0f;
        constexpr float kButtonHeight = 28.0f;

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

        ImVec4 level_color(LogLevel level) {
            switch (level) {
                case LogLevel::Trace: return UIColors::text_disabled;
                case LogLevel::Info:  return UIColors::text;
                case LogLevel::Warn:  return ImVec4(1.0f, 0.80f, 0.30f, 1.0f);
                case LogLevel::Error: return ImVec4(1.0f, 0.40f, 0.40f, 1.0f);
            }
            return UIColors::text;
        }

        ImVec4 toggle_color(int level) {
            switch (level) {
                case 0: return ImVec4(0.95f, 0.95f, 0.95f, 1.0f);
                case 1: return ImVec4(0.45f, 0.70f, 1.00f, 1.0f);
                case 2: return ImVec4(1.0f, 0.80f, 0.30f, 1.0f);
                default: return ImVec4(1.0f, 0.40f, 0.40f, 1.0f);
            }
        }

        void format_time(std::time_t t, char* out, size_t size) {
            std::tm tm_local{};
            localtime_r(&t, &tm_local);
            std::strftime(out, size, "%H:%M:%S", &tm_local);
        }

        bool sidebar_button(const char* label, bool active, const ImVec4& active_color, const char* tooltip) {
            ImGui::PushStyleColor(ImGuiCol_Button, active ? UIColors::content : UIColors::transparent);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, UIColors::button_hover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, UIColors::button_active);
            ImGui::PushStyleColor(ImGuiCol_Text, active ? active_color : UIColors::text_disabled);

            const bool clicked = ImGui::Button(label, ImVec2(-FLT_MIN, kButtonHeight));

            ImGui::PopStyleColor(4);

            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", tooltip);

            return clicked;
        }

        void level_label(char* out, size_t size, const char* icon, int count, const char* id) {
            if (count > 99)
                std::snprintf(out, size, "%s 99+###%s", icon, id);
            else
                std::snprintf(out, size, "%s %d###%s", icon, count, id);
        }
    }

    void ConsolePanel::on_imgui_render() {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 4.0f));
        ImGui::Begin("Output");
        ImGui::PopStyleVar(2);

        bool dirty = m_filters_changed;
        bool new_entries = false;

        const uint64_t version = Log::version();
        if (version != m_seen_version) {
            m_entries = Log::snapshot();
            m_seen_version = version;

            m_counts.fill(0);
            for (const LogEntry& e : m_entries)
                ++m_counts[static_cast<int>(e.level)];

            dirty = true;
            new_entries = true;
        }

        if (dirty) {
            m_filters_changed = false;
            m_rows.clear();

            for (size_t i = 0; i < m_entries.size(); ++i) {
                const LogEntry& e = m_entries[i];

                if (!m_show[static_cast<int>(e.level)])
                    continue;

                if (m_filter_text[0] && !contains_nocase(e.category + " " + e.message, m_filter_text))
                    continue;

                const std::string& msg = e.message;
                size_t begin = 0;
                bool first = true;

                while (true) {
                    const size_t end = msg.find('\n', begin);
                    size_t length = (end == std::string::npos ? msg.size() : end) - begin;

                    if (length > 0 && msg[begin + length - 1] == '\r')
                        --length;

                    if (first || length > 0)
                        m_rows.push_back({static_cast<uint32_t>(i),
                                          static_cast<uint32_t>(begin),
                                          static_cast<uint32_t>(length),
                                          first});
                    first = false;

                    if (end == std::string::npos)
                        break;
                    begin = end + 1;
                }
            }
        }

        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const float log_width = ImGui::GetContentRegionAvail().x - kSidebarWidth - spacing;

        ImGui::BeginGroup();

        ImGui::SetNextItemWidth(log_width);
        if (ImGui::InputTextWithHint("##log_filter", "Filter", m_filter_text, sizeof(m_filter_text)))
            m_filters_changed = true;

        ImGui::BeginChild("LogScroll", ImVec2(log_width, 0), ImGuiChildFlags_None,
                          ImGuiWindowFlags_HorizontalScrollbar);

        const bool at_bottom = ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 1.0f;

        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(m_rows.size()));

        while (clipper.Step()) {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                const Row& row = m_rows[i];
                const LogEntry& e = m_entries[row.entry];

                const char* text = e.message.c_str() + row.begin;
                const char* text_end = text + row.length;

                if (row.first) {
                    char stamp[16];
                    format_time(e.wall_time, stamp, sizeof(stamp));

                    ImGui::PushStyleColor(ImGuiCol_Text, UIColors::text_disabled);
                    ImGui::Text("%s  %s", stamp, e.category.c_str());
                    ImGui::PopStyleColor();
                    ImGui::SameLine();
                } else {
                    ImGui::Indent();
                }

                ImGui::PushStyleColor(ImGuiCol_Text, level_color(e.level));
                ImGui::TextUnformatted(text, text_end);
                ImGui::PopStyleColor();

                if (!row.first)
                    ImGui::Unindent();
            }
        }

        if (new_entries && m_auto_scroll && at_bottom)
            ImGui::SetScrollHereY(1.0f);

        ImGui::EndChild();
        ImGui::EndGroup();

        ImGui::SameLine();

        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 4.0f));
        ImGui::BeginChild("LogSidebar", ImVec2(kSidebarWidth, 0), ImGuiChildFlags_None,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (sidebar_button(ICON_FA_TRASH "###clear", false, UIColors::text, "Clear"))
            Log::clear();

        if (sidebar_button(ICON_FA_COPY "###copy", false, UIColors::text, "Copy visible lines")) {
            std::string text;
            for (const Row& row : m_rows) {
                const LogEntry& e = m_entries[row.entry];
                if (row.first) {
                    char stamp[16];
                    format_time(e.wall_time, stamp, sizeof(stamp));

                    char prefix[160];
                    std::snprintf(prefix, sizeof(prefix), "%s [%s] ", stamp, e.category.c_str());
                    text += prefix;
                }
                text.append(e.message, row.begin, row.length);
                text += '\n';
            }
            ImGui::SetClipboardText(text.c_str());
        }

        if (sidebar_button(ICON_FA_ARROW_DOWN "###autoscroll", m_auto_scroll, UIColors::accent, "Auto-scroll"))
            m_auto_scroll = !m_auto_scroll;

        ImGui::Dummy(ImVec2(0.0f, 8.0f));

        struct LevelButton { int level; const char* icon; const char* id; const char* name; };
        static const LevelButton buttons[] = {
            {3, ICON_FA_CIRCLE_XMARK, "show_error", "Errors"},
            {2, ICON_FA_TRIANGLE_EXCLAMATION, "show_warn",  "Warnings"},
            {1, ICON_FA_CIRCLE_INFO, "show_info",  "Info"},
            {0, ICON_FA_BUG, "show_trace", "Trace"},
        };

        for (const LevelButton& b : buttons) {
            char label[64];
            level_label(label, sizeof(label), b.icon, m_counts[b.level], b.id);

            char tooltip[64];
            std::snprintf(tooltip, sizeof(tooltip), "%s (%d)", b.name, m_counts[b.level]);

            if (sidebar_button(label, m_show[b.level], toggle_color(b.level), tooltip)) {
                m_show[b.level] = !m_show[b.level];
                m_filters_changed = true;
            }
        }

        ImGui::EndChild();
        ImGui::PopStyleVar(2);

        ImGui::End();
    }

}
