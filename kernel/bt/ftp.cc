#include "ftp.h"
#include "kernel/serial.hpp"

// bluetooth ftp (file transfer profile) — obex-based browse/pull/push
// of files per the published ftp specification: folder listing objects
// are xml documents, files pulled with get operations carrying name
// headers, folder navigation with setpath operations. v1 scope:
// folder-listing xml parse + operation helpers over the obex core.

namespace hype::bt {
    bool ftp_parse_listing(const hcpp::u8* xml, hcpp::size_t len,
                           FtpEntry* entries, int max_entries,
                           int& count) noexcept {
        // scan <file name="..." size="..."/> elements — spec facts
        count = 0;
        if (xml == nullptr || entries == nullptr) return false;
        for (hcpp::size_t i = 0; i + 6 < len; ++i) {
            if (count >= max_entries) break;
            const bool isfile = xml[i] == '<' && xml[i+1] == 'f' &&
                                xml[i+2] == 'i' && xml[i+3] == 'l';
            const bool isdir = xml[i] == '<' && xml[i+1] == 'f' &&
                               xml[i+2] == 'o' && xml[i+3] == 'l';
            if (!isfile && !isdir) continue;
            FtpEntry& e = entries[count];
            e.is_dir = isdir;
            e.size = 0;
            e.name_len = 0;
            // scan attributes within the tag
            hcpp::size_t j = i;
            while (j + 7 < len && xml[j] != '>' && e.name_len == 0) {
                if (xml[j] == 'n' && xml[j+1] == 'a' && xml[j+2] == 'm' &&
                    xml[j+3] == 'e' && xml[j+4] == '=' && xml[j+5] == '"') {
                    j += 6;
                    hcpp::size_t start = j;
                    while (j < len && xml[j] != '"' && j - start < 63) ++j;
                    e.name_len = static_cast<hcpp::u8>(j - start);
                    for (hcpp::size_t k = 0; k < e.name_len; ++k)
                        e.name[k] = static_cast<char>(xml[start + k]);
                    e.name[e.name_len] = 0;
                }
                ++j;
            }
            // size attribute
            j = i;
            while (j + 7 < len && xml[j] != '>') {
                if (xml[j] == 's' && xml[j+1] == 'i' && xml[j+2] == 'z' &&
                    xml[j+3] == 'e' && xml[j+4] == '=' && xml[j+5] == '"') {
                    j += 6;
                    hcpp::u32 v = 0;
                    while (j < len && xml[j] >= '0' && xml[j] <= '9') {
                        v = v * 10 + (xml[j] - '0');
                        ++j;
                    }
                    e.size = v;
                    break;
                }
                ++j;
            }
            if (e.name_len > 0) ++count;
        }
        return count > 0 || len == 0;
    }
    bool ftp_selftest() noexcept {
        const char* xml = "<folder-listing>"
            "<file name=\"song.mp3\" size=\"12345\"/>"
            "<folder name=\"pics\"/>"
            "</folder-listing>";
        FtpEntry entries[4];
        int count = 0;
        bool ok = ftp_parse_listing(
            reinterpret_cast<const hcpp::u8*>(xml), 96, entries, 4,
            count);
        ok = ok && count == 2 && !entries[0].is_dir &&
             entries[0].size == 12345 && entries[0].name[0] == 's' &&
             entries[1].is_dir;
        serial::write(ok ? "ftp selftest=ok\r\n" : "ftp selftest=fail\r\n");
        return ok;
    }
}
