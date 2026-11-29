#include "hdmi.h"
#include "kernel/serial.hpp"

namespace hype::display {

    bool hdmi_parse_edid_audio(const hcpp::u8* edid, hcpp::size_t len,
                               HdmiAudioCaps& out) noexcept {
        if (len < 128 || edid == nullptr) return false;
        // extension count at byte 126 of base block
        const hcpp::u8 ext_count = edid[126];
        for (hcpp::u8 e = 0; e < ext_count; ++e) {
            const hcpp::size_t off = 128 * (e + 1);
            if (off + 128 > len) break;
            const hcpp::u8* ext = edid + off;
            if (ext[0] != 0x02) continue;  // cea-861 tag
            // speaker allocation lives in the second byte region of
            // the cea block for revision >= 3 — read crudely from the
            // feature support byte region when present
            if (ext[1] >= 3) {
                // dtd offset tells where detailed timings begin; data
                // blocks span bytes 4..dtd_offset-1
                const hcpp::u8 dtd_off = ext[2];
                const hcpp::size_t end = dtd_off != 0 ? dtd_off : 127;
                hcpp::size_t p = 4;
                while (p < end && p < 127) {
                    const hcpp::u8 tag = ext[p] >> 5;
                    const hcpp::u8 count = ext[p] & 0x1F;
                    if (tag == 1) {  // audio data block: sads
                        for (hcpp::u8 i = 0; i + 2 < count &&
                                           out.sad_count < 10; i += 3) {
                            HdmiSad s;
                            s.format = static_cast<hcpp::u8>(
                                (ext[p + 1 + i] >> 3) & 0xF);
                            s.max_channels = static_cast<hcpp::u8>(
                                ext[p + 1 + i] & 7);
                            s.rates_mask = ext[p + 2 + i];
                            s.extra = ext[p + 3 + i];
                            out.sad[out.sad_count++] = s;
                        }
                    } else if (tag == 3 && count >= 3) {
                        // hdmi vendor-specific: speaker allocation byte
                        if (p + 8 < end)
                            out.speaker_mask = ext[p + 8];
                    }
                    p += 1 + count;
                    if (count == 0 && tag == 0) break;
                }
                out.valid = true;
            }
        }
        return out.valid;
    }

    bool hdmi_supports_format(const HdmiAudioCaps& caps, hcpp::u8 format,
                              hcpp::u8 channels) noexcept {
        for (hcpp::size_t i = 0; i < caps.sad_count; ++i)
            if (caps.sad[i].format == format &&
                caps.sad[i].max_channels + 1 >= channels)
                return true;
        return false;
    }

    bool hdmi_supports_rate(const HdmiAudioCaps& caps, hcpp::u8 format,
                            hcpp::u32 rate) noexcept {
        hcpp::u8 bit = 0;
        switch (rate) {
            case 32000: bit = 0; break;
            case 44100: bit = 1; break;
            case 48000: bit = 2; break;
            case 88200: bit = 3; break;
            case 96000: bit = 4; break;
            case 176400: bit = 5; break;
            case 192000: bit = 6; break;
            default: return false;
        }
        for (hcpp::size_t i = 0; i < caps.sad_count; ++i)
            if (caps.sad[i].format == format &&
                (caps.sad[i].rates_mask & (1 << bit)) != 0)
                return true;
        return false;
    }

    bool hdmi_selftest() noexcept {
        // synthetic edid: base block + cea ext with one audio data
        // block carrying pcm 2ch + ac3 6ch sads
        hcpp::u8 edid[256] = {};
        edid[126] = 1;  // one extension
        hcpp::u8* ext = edid + 128;
        ext[0] = 0x02;   // cea tag
        ext[1] = 0x03;   // revision 3
        ext[2] = 20;     // dtd offset
        // audio data block: tag1 len 6 = two sads
        ext[4] = static_cast<hcpp::u8>((1 << 5) | 6);
        // sad1: pcm(fmt1) 1ch+1=2ch, rates 32+44.1+48, 16/20/24bit
        ext[5] = static_cast<hcpp::u8>((1 << 3) | 1);
        ext[6] = 0x07;
        ext[7] = 0x07;
        // sad2: ac3(fmt2) 5+1=6ch
        ext[8] = static_cast<hcpp::u8>((2 << 3) | 5);
        ext[9] = 0x07;
        ext[10] = 0x00;
        HdmiAudioCaps caps;
        const bool parsed = hdmi_parse_edid_audio(edid, sizeof(edid), caps);
        const bool ok = parsed && caps.sad_count == 2 &&
                        hdmi_supports_format(caps, hdmi_audio_fmt::pcm, 2) &&
                        hdmi_supports_format(caps, hdmi_audio_fmt::ac3, 6) &&
                        hdmi_supports_rate(caps, hdmi_audio_fmt::pcm, 48000) &&
                        !hdmi_supports_format(caps, hdmi_audio_fmt::dts, 2);
        serial::write(ok ? "hdmi selftest=ok\r\n" : "hdmi selftest=fail\r\n");
        return ok;
    }
}
