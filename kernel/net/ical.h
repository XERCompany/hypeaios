#pragma once
#include "hcpp/types.hpp"
namespace hype::net {
    // icalendar (rfc 5545) vevent/vtodo pull-parser — property lines
    // unfold (continuation = leading space), key[;params]:value.
    struct IcalEvent {
        char uid[128];
        char summary[192];
        char dtstart[32];
        char dtend[32];
        char location[128];
        bool valid = false;
    };
    // parse first vevent in the ics text
    bool ical_parse_vevent(const char* ics, hcpp::size_t len, IcalEvent& out) noexcept;
    bool ical_selftest() noexcept;
}
