#include "kernel/lang/i18nparser.h"

#include "kernel/lang/i18nutils.h"

namespace hype::lang {
    namespace {
        constexpr hcpp::size_t overlay_cap = 64;
        constexpr hcpp::size_t overlay_text_cap = 4096;

        struct OverlayEntry {
            hcpp::u16 id;
            hcpp::u16 offset;
        };
        struct Overlay {
            OverlayEntry entries[overlay_cap];
            hcpp::u32 count = 0;
            char text[overlay_text_cap];
            hcpp::u32 text_used = 0;
        };
        Overlay overlays[static_cast<hcpp::size_t>(LangId::Count)];

        hcpp::u32 parse_u16(const char*& p) noexcept {
            hcpp::u32 v = 0;
            bool any = false;
            while (*p >= '0' && *p <= '9') {
                v = v * 10 + static_cast<hcpp::u32>(*p - '0');
                ++p;
                any = true;
            }
            return any ? v : 0xFFFF;
        }
    }

    hcpp::u32 i18n_parse_overlay(LangId lang, const char* text) noexcept {
        if (text == nullptr) return 0;
        Overlay& ov = overlays[static_cast<hcpp::size_t>(lang)];
        hcpp::u32 applied = 0;
        const char* p = text;
        while (*p != 0 && ov.count < overlay_cap) {
            while (*p == '\n' || *p == '\r') ++p;
            if (*p == '#' || *p == 0) {
                while (*p != 0 && *p != '\n') ++p;
                continue;
            }
            const hcpp::u32 id = parse_u16(p);
            if (id == 0xFFFF || *p != '=') {
                while (*p != 0 && *p != '\n') ++p;
                continue;
            }
            ++p;
            const char* val_start = p;
            while (*p != 0 && *p != '\n' && *p != '\r') ++p;
            const hcpp::size_t len = static_cast<hcpp::size_t>(p - val_start);
            if (len != 0 && ov.text_used + len + 1 < overlay_text_cap) {
                hcpp::size_t off = ov.text_used;
                for (hcpp::size_t i = 0; i < len; ++i)
                    ov.text[ov.text_used++] = val_start[i];
                ov.text[ov.text_used++] = 0;
                ov.entries[ov.count].id = static_cast<hcpp::u16>(id);
                ov.entries[ov.count].offset = static_cast<hcpp::u16>(off);
                ++ov.count;
                ++applied;
            }
        }
        return applied;
    }

    const char* i18n_overlay_get(LangId lang, Msg id) noexcept {
        const Overlay& ov = overlays[static_cast<hcpp::size_t>(lang)];
        for (hcpp::u32 i = 0; i < ov.count; ++i) {
            if (ov.entries[i].id == static_cast<hcpp::u16>(id))
                return ov.text + ov.entries[i].offset;
        }
        return nullptr;
    }
}
