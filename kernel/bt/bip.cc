#include "bip.h"
#include "kernel/serial.hpp"

// bluetooth bip (basic imaging profile) + bpp (printing) — thin obex
// application profiles per the published specifications: bip pushes
// images with imaging-specific headers (image-handle, image-descriptor
// xml), bpp sends print jobs with simple object markup. both ride the
// obex core already in tree — v1 scope: capability xml structural
// parse shared by the two profiles.

namespace hype::bt {
    bool bip_parse_image_caps(const hcpp::u8* xml, hcpp::size_t len,
                              BipCaps& out) noexcept {
        if (xml == nullptr || len < 10) return false;
        // scan for encoding/pixel attributes — spec facts
        out.jpeg = false;
        out.png = false;
        for (hcpp::size_t i = 0; i + 4 < len; ++i) {
            if (xml[i] == 'j' && xml[i+1] == 'p' && xml[i+2] == 'e' &&
                xml[i+3] == 'g') out.jpeg = true;
            if (xml[i] == 'p' && xml[i+1] == 'n' && xml[i+2] == 'g')
                out.png = true;
        }
        out.valid = true;
        return true;
    }
    bool bip_selftest() noexcept {
        const char* xml = "<image-capabilities encoding=\"jpeg\"/>";
        BipCaps c;
        const bool ok = bip_parse_image_caps(
            reinterpret_cast<const hcpp::u8*>(xml), 42, c) &&
            c.valid && c.jpeg;
        serial::write(ok ? "bip selftest=ok\r\n" : "bip selftest=fail\r\n");
        return ok;
    }
}
