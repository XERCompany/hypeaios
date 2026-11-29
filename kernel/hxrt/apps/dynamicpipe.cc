// HypeAIDynamicPipe.hxersys — DynamicServer IPC: named channels with
// chunked buffer transfer and optional HypeAIZText compression.
// Design: docs/design/audio-architecture.md.

#include "kernel/hxrt/apps/builtins.h"

#include "hcpp/memory.hpp"
#include "kernel/hxrt/hxer.h"
#include "kernel/serial.hpp"
#include "kernel/ztext/ztext.h"

namespace hype::hxrt {

    namespace ztext = hype::ztext; 

    namespace {

        constexpr hcpp::u32 pipe_magic = 0x48594450;  // "HYDP"
        constexpr hcpp::u32 pipe_max_channels = 16;
        constexpr hcpp::u32 pipe_chunk = 64 * 1024;
        constexpr hcpp::u32 pipe_buf_cap = 256 * 1024;

        enum PipeOp : hcpp::u8 {
            op_open = 1, op_close = 2, op_write = 3,
            op_write_ztext = 4, op_read_ack = 5,
        };

        struct PipeFrame {
            hcpp::u32 magic;
            hcpp::u32 channel_hash;
            hcpp::u8 op;
            hcpp::u8 flags;
            hcpp::u16 reserved;
            hcpp::u32 seq;
            hcpp::u32 payload_bytes;
            hcpp::u32 raw_bytes;
        };

        struct PipeChannel {
            hcpp::u32 hash = 0;
            char name[24]{};
            bool open = false;
            bool ztext = false;
            hcpp::u32 write_seq = 0;
            hcpp::u32 read_seq = 0;
            hcpp::u32 queued = 0;
            hcpp::u8 buffer[pipe_buf_cap];
        };

        PipeChannel channels[pipe_max_channels];
        hcpp::u32 channel_count = 0;

        hcpp::u32 name_hash(const char* name) noexcept {
            hcpp::u32 h = 2166136261u;
            while (*name != '\0') {
                h = (h ^ static_cast<hcpp::u8>(*name++)) * 16777619u;
            }
            return h;
        }

        PipeChannel* channel_find(hcpp::u32 hash) noexcept {
            for (hcpp::u32 i = 0; i < pipe_max_channels; ++i) {
                if (channels[i].open && channels[i].hash == hash) {
                    return &channels[i];
                }
            }
            return nullptr;
        }

    }  // namespace

    // --- DynamicServer service API (kernel-resident) ----------------------

    bool pipe_open(const char* name, bool use_ztext) noexcept {
        const hcpp::u32 hash = name_hash(name);
        if (channel_find(hash) != nullptr) {
            return true;
        }
        for (hcpp::u32 i = 0; i < pipe_max_channels; ++i) {
            if (!channels[i].open) {
                channels[i] = PipeChannel{};
                channels[i].open = true;
                channels[i].hash = hash;
                channels[i].ztext = use_ztext;
                hcpp::u32 n = 0;
                while (name[n] != '\0' && n < 23) {
                    channels[i].name[n] = name[n];
                    ++n;
                }
                if (i >= channel_count) {
                    channel_count = i + 1;
                }
                serial::write("pipe open=");
                serial::write(name);
                serial::write(use_ztext ? " ztext\r\n" : " raw\r\n");
                return true;
            }
        }
        return false;
    }

    // Record layout inside the channel queue:
    //   [raw_len u32][stored_len u32][compressed u8][payload stored_len]
    // ztext channels deflate the payload when that saves space; readers
    // inflate back to exactly raw_len bytes.

    constexpr hcpp::u32 pipe_rec_hdr = 9;

    bool pipe_write(const char* name, const hcpp::u8* data,
                    hcpp::u32 bytes) noexcept {
        PipeChannel* ch = channel_find(name_hash(name));
        if (ch == nullptr) {
            return false;
        }
        static hcpp::u8 zbuf[pipe_buf_cap / 2];
        const hcpp::u8* payload = data;
        hcpp::u32 stored = bytes;
        hcpp::u8 compressed = 0;
        if (ch->ztext && bytes >= 64 && bytes <= sizeof(zbuf)) {
            hcpp::size_t out_len = 0;
            if (ztext::ztext_deflate(zbuf, sizeof(zbuf), data, bytes, out_len) &&
                out_len + 16 < bytes) {
                payload = zbuf;
                stored = static_cast<hcpp::u32>(out_len);
                compressed = 1;
            }
        }
        if (pipe_rec_hdr + stored > pipe_buf_cap - ch->queued) {
            return false;
        }
        hcpp::u8* w = ch->buffer + ch->queued;
        hcpp::copy(w, &bytes, 4);
        hcpp::copy(w + 4, &stored, 4);
        w[8] = compressed;
        hcpp::move(w + pipe_rec_hdr, payload, stored);
        ch->queued += pipe_rec_hdr + stored;
        ++ch->write_seq;
        return true;
    }

    // Reads one record: exactly the bytes of a single pipe_write, inflated
    // when stored compressed. Returns 0 when empty or cap too small.
    hcpp::u32 pipe_read(const char* name, hcpp::u8* out,
                        hcpp::u32 cap) noexcept {
        PipeChannel* ch = channel_find(name_hash(name));
        if (ch == nullptr || ch->queued < pipe_rec_hdr) {
            return 0;
        }
        hcpp::u32 raw_len = 0;
        hcpp::u32 stored = 0;
        hcpp::copy(&raw_len, ch->buffer, 4);
        hcpp::copy(&stored, ch->buffer + 4, 4);
        const hcpp::u8 compressed = ch->buffer[8];
        if (raw_len > cap || pipe_rec_hdr + stored > ch->queued) {
            return 0;
        }
        const hcpp::u8* payload = ch->buffer + pipe_rec_hdr;
        hcpp::u32 produced = raw_len;
        if (compressed != 0) {
            hcpp::size_t out_len = 0;
            if (!ztext::ztext_inflate(out, cap, payload, stored, out_len)) {
                return 0;
            }
            produced = static_cast<hcpp::u32>(out_len);
        } else {
            hcpp::move(out, payload, raw_len);
        }
        ch->queued -= pipe_rec_hdr + stored;
        hcpp::move(ch->buffer, ch->buffer + pipe_rec_hdr + stored, ch->queued);
        ++ch->read_seq;
        return produced;
    }

    void dynamicpipe_selftest() noexcept {
        if (!pipe_open("audio.out", true)) {
            serial::write_line("pipe selftest=open-fail");
            return;
        }
        const char* probe = "dynamicpipe pcm probe";
        if (!pipe_write("audio.out",
                        reinterpret_cast<const hcpp::u8*>(probe), 21)) {
            serial::write_line("pipe selftest=write-fail");
            return;
        }
        hcpp::u8 back[24]{};
        const hcpp::u32 got = pipe_read("audio.out", back, sizeof(back));
        serial::write_line(got == 21 ? "pipe selftest=ok"
                                     : "pipe selftest=mismatch");
    }

    const HxerHeader* dynamicpipe_app() noexcept {
        static const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), hxer_flag_hide_system,
            "HypeAIDynamicPipe", "HYPEOS://S/apps/HypeAIDynamicPipe.hxersys",
            [](AppCtx&) noexcept {}, [](AppCtx&) noexcept {}, nullptr};
        return &desc;
    }

}
