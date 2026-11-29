#include "kernel/hxrt/hxrt.h"

#include "kernel/hxrt/apps/builtins.h"
#include "kernel/serial.hpp"
#include "kernel/win/winman.h"
#include "kernel/ui/hyperui.h"

namespace hype::hxrt {

    namespace {

        const HxerHeader* table[hxrt_max_apps];
        hcpp::u32 table_count = 0;
        bool selftest_exec_flag = false;

        bool name_valid(const char* name) noexcept {
            return name != nullptr && name[0] != '\0';
        }

        bool name_equals(const char* a, const char* b) noexcept {
            hcpp::size_t i = 0;
            while (a[i] != '\0' && b[i] != '\0' && a[i] == b[i]) {
                ++i;
            }
            return a[i] == b[i];
        }

        void selftest_entry(AppCtx& ctx) noexcept {
            (void)ctx;
            selftest_exec_flag = true;
        }

        void selftest_close(AppCtx& ctx) noexcept { (void)ctx; }

        const HxerHeader selftest_app = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), 0,
            "hxrt_selftest", "HYPEOS://S/apps/hxrt_selftest.hxersys",
            selftest_entry, selftest_close, nullptr};

    }

    bool hxrt_register(const HxerHeader* header) noexcept {
        if (header == nullptr || header->magic != hxer_magic ||
            header->entry == nullptr || !name_valid(header->name) ||
            table_count >= hxrt_max_apps) {
            return false;
        }
        if (header->kind == static_cast<hcpp::u8>(HxerKind::System) &&
            hxrt_find(header->name) != nullptr) {
            return false;
        }
        table[table_count++] = header;
        return true;
    }

    const HxerHeader* hxrt_find(const char* name) noexcept {
        if (!name_valid(name)) {
            return nullptr;
        }
        for (hcpp::u32 i = 0; i < table_count; ++i) {
            if (name_equals(table[i]->name, name)) {
                return table[i];
            }
        }
        return nullptr;
    }

    const HxerHeader* const* hxrt_list() noexcept { return table; }

    hcpp::u32 hxrt_count() noexcept { return table_count; }

    bool hxrt_unregister(const char* name) noexcept {
        for (hcpp::u32 i = 0; i < table_count; ++i) {
            if (name_equals(table[i]->name, name)) {
                table[i] = table[--table_count];
                table[table_count] = nullptr;
                return true;
            }
        }
        return false;
    }

    bool hxrt_exec(const char* name, AppCtx& ctx) noexcept {
        const HxerHeader* app = hxrt_find(name);
        if (app == nullptr || app->entry == nullptr) {
            return false;
        }
        for (hcpp::u32 i = 0; i < table_count; ++i) {
            if (table[i] == app) {
                ctx.app_id = i + 1;
                break;
            }
        }
        app->entry(ctx);
        return true;
    }

    bool hxrt_is_system(hcpp::u32 index) noexcept {
        return index < table_count &&
               table[index]->kind == static_cast<hcpp::u8>(HxerKind::System);
    }

    bool hxrt_selftest() noexcept {
        selftest_exec_flag = false;
        const bool reg_ok = hxrt_register(&selftest_app);
        const bool found = hxrt_find("hxrt_selftest") == &selftest_app;
        AppCtx ctx{};
        const bool exec_ok = hxrt_exec("hxrt_selftest", ctx) && selftest_exec_flag;
        serial::write("hxrt exec=");
        serial::write_line(exec_ok ? "ok" : "fail");
        bool sys_ok = false;
        for (hcpp::u32 i = 0; i < table_count; ++i) {
            if (table[i] == &selftest_app) {
                sys_ok = hxrt_is_system(i);
            }
        }
        serial::write("hxrt sys=");
        serial::write_line(sys_ok ? "ok" : "fail");
        const bool dup_rejected = !hxrt_register(&selftest_app);
        serial::write("hxrt dup=");
        serial::write_line(dup_rejected ? "ok" : "fail");
        hxrt_unregister("hxrt_selftest");
        return reg_ok && found && exec_ok && sys_ok && dup_rejected;
    }

    void hxrt_boot() noexcept {
        hxrt_register_builtins();
        serial::write("hxrt apps=");
        serial::write_dec32(hxrt_count());
        serial::write("\r\n");
        const bool ok = hxrt_selftest();
        serial::write("hxrt selftest=");
        serial::write_line(ok ? "ok" : "fail");
    }

}

namespace hype::hxrt {

    namespace {

        bool ext_is(const char* name, const char* ext) noexcept {
            hcpp::u32 nl = 0;
            while (name[nl] != '\0') ++nl;
            hcpp::u32 el = 0;
            while (ext[el] != '\0') ++el;
            if (nl <= el) return false;
            const char* tail = name + nl - el;
            for (hcpp::u32 i = 0; i < el; ++i) {
                char a = tail[i];
                char b = ext[i];
                if (a >= 'A' && a <= 'Z') a = static_cast<char>(a + 32);
                if (b >= 'A' && b <= 'Z') b = static_cast<char>(b + 32);
                if (a != b) return false;
            }
            return tail[-1] == '.' || tail[0] == '.';
        }

    }

    void assoc_path(char* out, hcpp::u32 cap, const char* dir,
                    const char* name) noexcept {
        hcpp::u32 n = 0;
        for (hcpp::u32 i = 0; dir[i] != '\0' && n + 1 < cap; ++i) out[n++] = dir[i];
        if (n + 1 < cap && (n == 0 || out[n - 1] != '/')) out[n++] = '/';
        for (hcpp::u32 i = 0; name[i] != '\0' && n + 1 < cap; ++i) out[n++] = name[i];
        out[n] = '\0';
    }

    bool assoc_launch(const char* full_path, const char* name) noexcept {
        // Extension-based file association. The opener app receives the
        // path through its pending-open hook before wm_open runs.
        if (ext_is(name, "hxer")) {
            // Strip the extension and launch the app by its registry name.
            char appname[64];
            hcpp::u32 n = 0;
            while (name[n] != '\0' && name[n] != '.' && n + 1 < sizeof(appname)) {
                appname[n] = name[n];
                ++n;
            }
            appname[n] = '\0';
            if (hxrt_find(appname) != nullptr) {
                win::wm_open(appname, ui::Rect{});
                return true;
            }
            return false;
        }
        if (ext_is(name, "mp3") || ext_is(name, "wav") ||
            ext_is(name, "flac") || ext_is(name, "ogg")) {
            win::wm_open("AudioPlayer", ui::Rect{});
            return true;
        }
        if (ext_is(name, "png") || ext_is(name, "jpg") ||
            ext_is(name, "jpeg") || ext_is(name, "bmp") ||
            ext_is(name, "qoi") || ext_is(name, "gif") ||
            ext_is(name, "tga") || ext_is(name, "tiff") ||
            ext_is(name, "pnm") || ext_is(name, "ico")) {
            hxview_open_file(full_path);
            win::wm_open("HxView", ui::Rect{});
            return true;
        }
        // Text and everything unknown: the editor is the safe default.
        hxedit_open_file(full_path);
        win::wm_open("HxEdit", ui::Rect{});
        return true;
    }

}
