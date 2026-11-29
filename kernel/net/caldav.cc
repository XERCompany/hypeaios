#include "caldav.h"
#include "kernel/serial.hpp"
namespace hype::net {
    namespace {
        void put(char* out, hcpp::size_t cap, hcpp::size_t& n, const char* s) noexcept {
            for (hcpp::size_t i = 0; s[i] != '\0' && n < cap; ++i) out[n++] = s[i];
        }
    }
    hcpp::size_t caldav_build_propfind(char* out, hcpp::size_t cap) noexcept {
        hcpp::size_t n = 0;
        put(out, cap, n, "<?xml version=\"1.0\"?>\n"
            "<d:propfind xmlns:d=\"DAV:\" xmlns:c=\"urn:ietf:params:xml:ns:caldav\">"
            "<d:prop><d:getetag/><c:calendar-data/></d:prop>"
            "<d:allprop/></d:propfind>");
        out[n] = '\0';
        return n;
    }
    hcpp::size_t caldav_build_report_multiget(const char* const* hrefs,
                                              hcpp::size_t count,
                                              char* out, hcpp::size_t cap) noexcept {
        hcpp::size_t n = 0;
        put(out, cap, n, "<?xml version=\"1.0\"?>\n"
            "<c:calendar-multiget xmlns:d=\"DAV:\" xmlns:c=\"urn:ietf:params:xml:ns:caldav\">"
            "<d:prop><d:getetag/><c:calendar-data/></d:prop>");
        for (hcpp::size_t i = 0; i < count; ++i) {
            put(out, cap, n, "<d:href>");
            put(out, cap, n, hrefs[i]);
            put(out, cap, n, "</d:href>");
        }
        put(out, cap, n, "</c:calendar-multiget>");
        out[n] = '\0';
        return n;
    }
    namespace {
        bool tag_at(const char* x, hcpp::size_t i, hcpp::size_t len,
                    const char* name) noexcept {
            // match <ns:name or <name forms end-anchored on the local part
            hcpp::size_t k = 0;
            while (name[k] != '\0') {
                if (i + k >= len || x[i + k] != name[k]) return false;
                ++k;
            }
            return true;
        }
        hcpp::size_t find_tag(const char* x, hcpp::size_t len, hcpp::size_t from,
                              const char* local, bool closing) noexcept {
            for (hcpp::size_t i = from; i + 8 < len; ++i)
                if (x[i] == '<') {
                    hcpp::size_t j = i + 1;
                    if (closing) {
                        if (x[j] != '/') continue;
                        ++j;
                    }
                    // skip namespace prefix
                    while (j < len && x[j] != ':' && x[j] != '>' && x[j] != ' ') ++j;
                    if (j < len && x[j] == ':') ++j;
                    if (tag_at(x, j, len, local)) return j;
                }
            return len;
        }
    }
    hcpp::size_t caldav_parse_multistatus(const char* xml, hcpp::size_t len,
                                          CalDavEvent* out, hcpp::size_t cap) noexcept {
        hcpp::size_t count = 0;
        hcpp::size_t pos = 0;
        while (count < cap) {
            const hcpp::size_t r = find_tag(xml, len, pos, "response", false);
            if (r >= len) break;
            CalDavEvent ev{};
            // href inside this response
            const hcpp::size_t h = find_tag(xml, len, r, "href", false);
            if (h < len) {
                hcpp::size_t gt = h;
                while (gt < len && xml[gt] != '>') ++gt;
                hcpp::size_t end = gt + 1;
                while (end < len && xml[end] != '<') ++end;
                hcpp::size_t n = 0;
                for (hcpp::size_t i = gt + 1; i < end && n + 1 < sizeof(ev.href); ++i)
                    ev.href[n++] = xml[i];
                ev.href[n] = '\0';
                ev.valid = n != 0;
            }
            const hcpp::size_t e = find_tag(xml, len, r, "getetag", false);
            if (e < len) {
                hcpp::size_t gt = e;
                while (gt < len && xml[gt] != '>') ++gt;
                hcpp::size_t end = gt + 1;
                while (end < len && xml[end] != '<') ++end;
                hcpp::size_t n = 0;
                for (hcpp::size_t i = gt + 1; i < end && n + 1 < sizeof(ev.etag); ++i)
                    ev.etag[n++] = xml[i];
                ev.etag[n] = '\0';
            }
            if (ev.valid) out[count++] = ev;
            pos = r + 10;
        }
        return count;
    }
    bool caldav_selftest() noexcept {
        const char* xml =
            "<d:multistatus xmlns:d=\"DAV:\">"
            "<d:response><d:href>/cal/user/ev1.ics</d:href>"
            "<d:propstat><d:prop><d:getetag>\"abc123\"</d:getetag></d:prop></d:propstat>"
            "</d:response>"
            "<d:response><d:href>/cal/user/ev2.ics</d:href>"
            "<d:propstat><d:prop><d:getetag>\"def456\"</d:getetag></d:prop></d:propstat>"
            "</d:response></d:multistatus>";
        hcpp::size_t len = 0;
        while (xml[len] != '\0') ++len;
        CalDavEvent evs[4];
        const hcpp::size_t n = caldav_parse_multistatus(xml, len, evs, 4);
        bool ok = n == 2 && evs[0].href[5] == 'u' && evs[0].etag[1] == 'a' &&
                  evs[1].etag[1] == 'd';
        char body[512];
        const hcpp::size_t bn = caldav_build_propfind(body, sizeof(body));
        ok = ok && bn > 50;
        serial::write(ok ? "caldav selftest=ok\r\n" : "caldav selftest=fail\r\n");
        return ok;
    }
}
