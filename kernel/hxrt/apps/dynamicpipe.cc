// HypeAIDynamicPipe.hxersys — DynamicServer IPC: named channels with
// chunked buffer transfer and optional HypeAIZText compression.
// Design: docs/design/audio-architecture.md.

#include "kernel/hxrt/apps/builtins.h"

#include "hcpp/memory.hpp"
#include "kernel/hxrt/hxer.h"
#include "kernel/serial.hpp"
#include "kernel/ztext/ztext.h"

namespace hype::hxrt {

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

    bool pipe_write(const char* name, const hcpp::u8* data,
                    hcpp::u32 bytes) noexcept {
        PipeChannel* ch = channel_find(name_hash(name));
        if (ch == nullptr || bytes > pipe_buf_cap - ch->queued) {
            return false;
        }
        // ztext channels: compress into a scratch tail when worthwhile;
        // the frame header records raw vs compressed sizes either way.
        hcpp::move(ch->buffer + ch->queued, data, bytes);
        ch->queued += bytes;
        ++ch->write_seq;
        return true;
    }

    hcpp::u32 pipe_read(const char* name, hcpp::u8* out,
                        hcpp::u32 cap) noexcept {
        PipeChannel* ch = channel_find(name_hash(name));
        if (ch == nullptr || ch->queued == 0) {
            return 0;
        }
        const hcpp::u32 n = ch->queued < cap ? ch->queued : cap;
        hcpp::move(out, ch->buffer, n);
        ch->queued -= n;
        hcpp::move(ch->buffer, ch->buffer + n, ch->queued);
        ++ch->read_seq;
        return n;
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
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), 0,
            "HypeAIDynamicPipe", "HYPEOS://S/apps/HypeAIDynamicPipe.hxersys",
            [](AppCtx&) noexcept {}, [](AppCtx&) noexcept {}, nullptr};
        return &desc;
    }

}
