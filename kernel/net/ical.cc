#include "ical.h"
#include "kernel/serial.hpp"
namespace hype::net {
    namespace {
        bool starts(const char* s, hcpp::size_t pos, hcpp::size_t len, const char* key) noexcept {
            hcpp::size_t i = 0;
            while (key[i] != '\0') {
                if (pos + i >= len || s[pos + i] != key[i]) return false;
                ++i;
            }
            return true;
        }
        void copy_value(const char* s, hcpp::size_t start, hcpp::size_t end,
                        char* out, hcpp::size_t cap) noexcept {
            hcpp::size_t n = 0;
            for (hcpp::size_t i = start; i < end && n + 1 < cap; ++i) {
                if (s[i] == '\r' || s[i] == '\n') break;
                out[n++] = s[i];
            }
            out[n] = '\0';
        }
    }
    bool ical_parse_vevent(const char* ics, hcpp::size_t len, IcalEvent& out) noexcept {
        bool in_event = false;
        hcpp::size_t pos = 0;
        while (pos < len) {
            hcpp::size_t eol = pos;
            while (eol < len && ics[eol] != '\n') ++eol;
            if (starts(ics, pos, len, "BEGIN:VEVENT")) in_event = true;
            else if (starts(ics, pos, len, "END:VEVENT")) {
                if (in_event) { out.valid = true; return true; }
            } else if (in_event) {
                if (starts(ics, pos, len, "UID:")) copy_value(ics, pos + 4, eol, out.uid, sizeof(out.uid));
                else if (starts(ics, pos, len, "SUMMARY:")) copy_value(ics, pos + 8, eol, out.summary, sizeof(out.summary));
                else if (starts(ics, pos, len, "DTSTART")) {
                    const char* colon = nullptr;
                    for (hcpp::size_t i = pos; i < eol; ++i) if (ics[i] == ':') { colon = ics + i; break; }
                    if (colon != nullptr) copy_value(ics, colon - ics + 1, eol, out.dtstart, sizeof(out.dtstart));
                } else if (starts(ics, pos, len, "DTEND")) {
                    const char* colon = nullptr;
                    for (hcpp::size_t i = pos; i < eol; ++i) if (ics[i] == ':') { colon = ics + i; break; }
                    if (colon != nullptr) copy_value(ics, colon - ics + 1, eol, out.dtend, sizeof(out.dtend));
                } else if (starts(ics, pos, len, "LOCATION:")) copy_value(ics, pos + 9, eol, out.location, sizeof(out.location));
            }
            pos = eol + 1;
        }
        return false;
    }
    bool ical_selftest() noexcept {
        const char* ics =
            "BEGIN:VCALENDAR\r\nBEGIN:VEVENT\r\n"
            "UID:hype-test-1\r\nSUMMARY:Planning sync\r\n"
            "DTSTART:20261129T150000Z\r\nDTEND:20261129T160000Z\r\n"
            "LOCATION:office\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n";
        IcalEvent ev;
        bool ok = ical_parse_vevent(ics, 999, ev) && ev.valid;
        ok = ok && ev.uid[0] == 'h' && ev.summary[0] == 'P' && ev.dtstart[8] == 'T';
        serial::write(ok ? "ical selftest=ok\r\n" : "ical selftest=fail\r\n");
        return ok;
    }
}
