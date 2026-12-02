#pragma once

#include "core/events/ievent.h"
#include "editor/panels/ieditorpanel.h"
#include <memory>
#include "core/log/log.h"

#include <array>
#include <cstdint>
#include <vector>


namespace Primitive {
    class ConsolePanel : public IEditorPanel {
        public:
            ConsolePanel() = default;
            ~ConsolePanel() = default;
            void on_imgui_render() override;

            void on_event(std::shared_ptr<IEvent> event) override {} ;

        private:
            struct Row {
                uint32_t entry;
                uint32_t begin;
                uint32_t length;
                bool first;
            };

            std::vector<LogEntry> m_entries;
            std::vector<Row> m_rows;
            std::array<int, 4> m_counts{};
            uint64_t m_seen_version = ~0ull;

            bool m_show[4] = {true, true, true, true};
            bool m_filters_changed = true;
            bool m_auto_scroll = true;
            char m_filter_text[128] = {};

    };
}
