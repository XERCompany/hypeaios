#include "kernel/wifi/mac80211.h"

namespace hype::wifi::frame {
    namespace {
        void put16(hcpp::u8* p, hcpp::u16 v) noexcept {
            p[0] = static_cast<hcpp::u8>(v & 0xFF);
            p[1] = static_cast<hcpp::u8>((v >> 8) & 0xFF);
        }
        hcpp::u16 get16(const hcpp::u8* p) noexcept {
            return static_cast<hcpp::u16>(p[0] | (p[1] << 8));
        }
        void copy6(hcpp::u8* dst, const hcpp::u8* src) noexcept {
            for (int i = 0; i < 6; ++i) dst[i] = src[i];
        }
        // Frame-control byte pair for a management subtype.
        void put_fc_mgmt(hcpp::u8* out, hcpp::u8 subtype) noexcept {
            out[0] = static_cast<hcpp::u8>((subtype << 4) | type_mgmt);
            out[1] = 0;
        }
        constexpr hcpp::u8 broadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

        hcpp::size_t hdr24(hcpp::u8* out, hcpp::u8 subtype,
                           const hcpp::u8* a1, const hcpp::u8* a2,
                           const hcpp::u8* a3) noexcept {
            put_fc_mgmt(out, subtype);
            put16(out + 2, 0);  // duration
            copy6(out + 4, a1);
            copy6(out + 10, a2);
            copy6(out + 16, a3);
            put16(out + 22, 0);  // seq ctrl
            return 24;
        }
    }

    bool parse(const hcpp::u8* data, hcpp::size_t len, Parsed& out) noexcept {
        if (len < 24) return false;
        const hcpp::u8 fc0 = data[0];
        out.type = static_cast<hcpp::u8>((fc0 >> 2) & 0x3);
        out.subtype = static_cast<hcpp::u8>((fc0 >> 4) & 0xF);
        copy6(out.addr1, data + 4);
        copy6(out.addr2, data + 10);
        copy6(out.addr3, data + 16);
        out.body = data + 24;
        out.body_len = len - 24;
        (void)get16;
        return true;
    }

    hcpp::u8 find_tag(const hcpp::u8* body, hcpp::size_t len,
                      hcpp::u8 tag, hcpp::size_t& cursor,
                      const hcpp::u8*& payload) noexcept {
        hcpp::size_t i = cursor;
        while (i + 2 <= len) {
            const hcpp::u8 id = body[i];
            const hcpp::u8 size = body[i + 1];
            if (i + 2 + size > len) break;
            if (id == tag) {
                payload = body + i + 2;
                cursor = i + 2 + size;
                return size;
            }
            i += 2 + size;
        }
        payload = nullptr;
        return 0;
    }

    hcpp::size_t build_probe_request(hcpp::u8* out, hcpp::size_t cap,
                                     const hcpp::u8* src_mac,
                                     const char* ssid) noexcept {
        if (cap < 64) return 0;
        hcpp::size_t n = hdr24(out, mgmt_probe_req, broadcast, src_mac, broadcast);
        // SSID tag
        hcpp::size_t sl = 0;
        while (ssid != nullptr && ssid[sl] != '\0' && sl < 32) ++sl;
        out[n++] = tag_ssid;
        out[n++] = static_cast<hcpp::u8>(sl);
        for (hcpp::size_t i = 0; i < sl; ++i) out[n++] = static_cast<hcpp::u8>(ssid[i]);
        // supported rates: 1,2,5.5,11 Mbps (802.11b baseline)
        out[n++] = tag_rates;
        out[n++] = 4;
        out[n++] = 0x82; out[n++] = 0x84; out[n++] = 0x8B; out[n++] = 0x96;
        return n;
    }

    hcpp::size_t build_auth(hcpp::u8* out, hcpp::size_t cap,
                            const hcpp::u8* src_mac,
                            const hcpp::u8* bssid) noexcept {
        if (cap < 30) return 0;
        hcpp::size_t n = hdr24(out, mgmt_auth, bssid, src_mac, bssid);
        put16(out + n, 0); n += 2;  // algorithm: open system
        put16(out + n, 1); n += 2;  // sequence 1
        put16(out + n, 0); n += 2;  // status (reserved)
        return n;
    }

    hcpp::size_t build_assoc_request(hcpp::u8* out, hcpp::size_t cap,
                                     const hcpp::u8* src_mac,
                                     const hcpp::u8* bssid,
                                     const char* ssid) noexcept {
        if (cap < 80) return 0;
        hcpp::size_t n = hdr24(out, mgmt_assoc_req, bssid, src_mac, bssid);
        put16(out + n, 0x0431); n += 2;  // capability: ESS, short preamble
        put16(out + n, 10); n += 2;      // listen interval
        hcpp::size_t sl = 0;
        while (ssid != nullptr && ssid[sl] != '\0' && sl < 32) ++sl;
        out[n++] = tag_ssid;
        out[n++] = static_cast<hcpp::u8>(sl);
        for (hcpp::size_t i = 0; i < sl; ++i) out[n++] = static_cast<hcpp::u8>(ssid[i]);
        out[n++] = tag_rates;
        out[n++] = 4;
        out[n++] = 0x82; out[n++] = 0x84; out[n++] = 0x8B; out[n++] = 0x96;
        return n;
    }
}
