#pragma once
#include "hcpp/types.hpp"
namespace hype::net {
    // caldav client core (rfc 4791 over tls): propfind/report/put/delete
    // xml bodies, multistatus response walking. security note: x.509
    // chain verification is not implemented yet — tls sessions are
    // encrypted but unauthenticated; documented honestly in the plan.
    struct CalDavEvent {
        char href[192];
        char etag[64];
        bool valid = false;
    };
    // build a propfind body asking for etag + calendar-data
    hcpp::size_t caldav_build_propfind(char* out, hcpp::size_t cap) noexcept;
    hcpp::size_t caldav_build_report_multiget(const char* const* hrefs,
                                              hcpp::size_t count,
                                              char* out, hcpp::size_t cap) noexcept;
    // walk a multistatus response collecting href+etag pairs
    hcpp::size_t caldav_parse_multistatus(const char* xml, hcpp::size_t len,
                                          CalDavEvent* out, hcpp::size_t cap) noexcept;
    bool caldav_selftest() noexcept;
}
