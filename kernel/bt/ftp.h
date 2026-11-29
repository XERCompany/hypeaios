#pragma once
#include "hcpp/types.hpp"
namespace hype::bt {
    // ftp profile — see ftp.cc for scope notes
    struct FtpEntry {
        char name[64] = {};
        hcpp::u8 name_len = 0;
        hcpp::u32 size = 0;
        bool is_dir = false;
    };
    bool ftp_parse_listing(const hcpp::u8* xml, hcpp::size_t len,
                           FtpEntry* entries, int max_entries,
                           int& count) noexcept;
    bool ftp_selftest() noexcept;
}
