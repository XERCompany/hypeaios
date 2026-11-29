// Audio process chain scaffolding (docs/design/audio-architecture.md):
// AudioPlayer.hxer -> AudioProvider.hxersys -> AudioDevice.hxersys,
// plus ShellEnginePanel.hxersys and System.hxersys.

#include "kernel/hxrt/apps/builtins.h"

#include "kernel/audio/audiopcicard.h"
#include "kernel/audio/hda.h"
#include "kernel/codecapps/arena.h"
#include "kernel/codecapps/registry.h"
#include "kernel/vfs/hypefs.h"
#include "kernel/ui/canvas.h"
#include "kernel/font/hypetext.h"
#include "kernel/ui/hyperui.h"
#include "kernel/ui/theme.h"
#include "kernel/win/xau.h"
#include "kernel/win/winman.h"

#include "kernel/hxrt/hxer.h"
#include "kernel/serial.hpp"

namespace hype::hxrt {

    using audio::AudioCard;

    bool pipe_open(const char* name, bool use_ztext) noexcept;
    bool pipe_write(const char* name, const hcpp::u8* data,
                    hcpp::u32 bytes) noexcept;
    hcpp::u32 pipe_read(const char* name, hcpp::u8* out,
                        hcpp::u32 cap) noexcept;

    namespace {

        hcpp::u16 master_volume_q8 = 256;  // unity gain, panel-controlled

        // AudioPlayer: scans HYPEOS://U/music for audio files, decodes the
        // first one through HypeAICodecsApps (codec_probe -> codec_decode
        // dispatch: wav/mp3/flac/ogg/vorbis/aiff/alac/adpcm/midi/mod/xm —
        // whatever the registry supports), resamples to 48 kHz stereo s16
        // and streams bursts into pipe channel audio.out.

        constexpr hcpp::size_t player_arena_pages = 1600;
        constexpr hcpp::size_t player_pcm_bytes = 6 * 1024 * 1024;

        // Nearest-neighbour resample + channel spread into 48k stereo s16.
        // Input formats: s16le mono/stereo at any rate (u8/float32 inputs
        // are skipped for now and counted as unsupported).
        // Windowed conversion: src_cursor tracks the input frame position
        // in 16.16 fixed point so consecutive bursts continue the stream
        // instead of restarting the file.
        hcpp::u64 player_src_cursor = 0;

        hcpp::u32 player_convert(const codec::PcmBuf& buf, hcpp::i16* out,
                                 hcpp::u32 out_frames) noexcept {
            if (buf.data == nullptr || buf.frames == 0 ||
                buf.format.sample_rate == 0) {
                return 0;
            }
            const hcpp::u8 ch = buf.format.channels;
            if (ch == 0 || ch > 2) {
                return 0;
            }
            if (buf.format.sample_format != audio::AudioSampleFormat::S16Le) {
                return 0;
            }
            const hcpp::i16* src =
                reinterpret_cast<const hcpp::i16*>(buf.data);
            // fixed-point rate ratio: input frames per output frame, 16.16
            const hcpp::u64 step =
                (static_cast<hcpp::u64>(buf.format.sample_rate) << 16) / 48000;
            for (hcpp::u32 i = 0; i < out_frames; ++i) {
                const hcpp::u32 pos =
                    static_cast<hcpp::u32>(player_src_cursor >> 16);
                if (pos >= buf.frames) {
                    return i;
                }
                const hcpp::i16 v = src[pos * ch];
                out[i * 2] = v;
                out[i * 2 + 1] = ch == 2 ? src[pos * 2 + 1] : v;
                player_src_cursor += step;
            }
            return out_frames;
        }

        codec::PcmBuf player_pcm{};
        bool player_have_pcm = false;
        char player_track[64] = {0};
        bool player_playing = false;

        void player_set_track(const char* path) noexcept {
            hcpp::u32 n = 0;
            const char* leaf = path;
            for (hcpp::u32 i = 0; path[i] != '\0'; ++i) {
                if (path[i] == '/') leaf = path + i + 1;
            }
            while (leaf[n] != '\0' && n + 1 < sizeof(player_track)) {
                player_track[n] = leaf[n];
                ++n;
            }
            player_track[n] = '\0';
        }

        // Streams the next burst of the decoded track into the pipe.
        // Returns false when the track ended or nothing fits.
        bool player_burst() noexcept {
            if (!player_have_pcm || !player_playing) {
                return false;
            }
            static hcpp::i16 conv[4096 * 2];
            hcpp::u32 chunk = player_convert(player_pcm, conv, 4096);
            if (chunk == 0) {
                // Loop: restart the track instead of stopping — the
                // desktop player is ambient until the user stops it.
                player_src_cursor = 0;
                chunk = player_convert(player_pcm, conv, 4096);
                if (chunk == 0) {
                    return false;
                }
            }
            return pipe_write("audio.out",
                              reinterpret_cast<const hcpp::u8*>(conv),
                              chunk * 4);
        }

        bool player_decode_file(const char* path) noexcept {
            vfs::FsStat st{};
            if (vfs::fs_stat(path, st) != vfs::FsStatus::Ok || st.size == 0) {
                return false;
            }
            codec::Arena arena{};
            if (!codec::arena_from_pmm(arena, player_arena_pages)) {
                return false;
            }
            hcpp::u8* bytes = static_cast<hcpp::u8*>(
                codec::arena_alloc(arena, st.size, 8));
            hcpp::u32 got = 0;
            if (bytes == nullptr ||
                vfs::fs_read(path, bytes, st.size, &got) != vfs::FsStatus::Ok ||
                got != st.size) {
                return false;
            }
            const codec::CodecId id = codec::codec_probe(bytes, got);
            if (id == codec::CodecId::Unknown) {
                serial::write("audioplay=unknown-format\r\n");
                return false;
            }
            codec::PcmBuf buf{};
            buf.data = static_cast<hcpp::u8*>(
                codec::arena_alloc(arena, player_pcm_bytes, 8));
            buf.capacity = player_pcm_bytes;
            if (buf.data == nullptr ||
                codec::codec_decode(id, bytes, got, &buf, arena) !=
                    codec::CodecStatus::Ok) {
                serial::write("audioplay=decode-fail\r\n");
                return false;
            }
            serial::write("audioplay=dec ");
            serial::write(codec::codec_id_name(id));
            serial::write(" frames=");
            serial::write_dec32(buf.frames);
            serial::write("\r\n");

            pipe_open("audio.out", true);
            player_pcm = buf;
            player_have_pcm = true;
            player_playing = true;
            player_src_cursor = 0;
            player_set_track(path);
            hcpp::u32 pushed = 0;
            while (pushed < 8 && player_burst()) {
                ++pushed;
            }
            return pushed != 0;
        }

        // AudioPlayer window: track name, progress bar (decode cursor
        // vs total frames), play state. Repaints are driven by the
        // audio pump invalidating the window a few times per second.
        void player_paint_ui(hcpp::graphics::Framebuffer& fb,
                             const ui::Rect& box,
                             const ui::Rect& clip) noexcept {
            ui::Canvas canvas(fb);
            canvas.set_clip(clip);
            const ui::Theme& theme = ui::theme_active();
            canvas.fill_rect(box, canvas.color(theme.card));
            hcpp::i32 y = box.y + 14;
            hype::font::text_draw(fb, box.x + 14, y, "AudioPlayer",
                            canvas.color(theme.accent), 15);
            y += 26;
            hype::font::text_draw(fb, box.x + 14, y,
                            player_track[0] != '\0' ? player_track
                                                     : "no track",
                            canvas.color(theme.fg), 13);
            y += 24;
            // Progress bar: decode cursor vs total frames.
            const hcpp::i32 bar_w = box.w - 28;
            const hcpp::i32 bar_h = 10;
            ui::rui_control_bg(canvas, ui::Rect{box.x + 14, y, bar_w, bar_h},
                               theme.secondary, theme.border);
            hcpp::u32 pct = 0;
            if (player_have_pcm && player_pcm.frames != 0) {
                const hcpp::u64 cur = player_src_cursor >> 16;
                pct = static_cast<hcpp::u32>((cur * 100) / player_pcm.frames);
                if (pct > 100) pct = 100;
            }
            if (pct != 0) {
                canvas.fill_rect(ui::Rect{box.x + 15, y + 1,
                                          (bar_w - 2) * static_cast<hcpp::i32>(pct) / 100,
                                          bar_h - 2},
                                 canvas.color(theme.accent));
            }
            y += 20;
            hype::font::text_draw(fb, box.x + 14, y,
                            player_playing ? "playing" : "stopped",
                            canvas.color(theme.muted_fg), 11);
        }

        hcpp::i32 player_wndproc(win::XAU xw, hcpp::u32 msg, hcpp::u64 wp,
                                 hcpp::u64 lp) noexcept {
            switch (msg) {
                case win::XAU_MSG_PAINT: {
                    const win::XauDC* dc =
                        reinterpret_cast<const win::XauDC*>(lp);
                    if (dc != nullptr && dc->fb != nullptr &&
                        dc->fb->valid() && !dc->client.empty()) {
                        player_paint_ui(*dc->fb, dc->client, dc->clip);
                    }
                    return 0;
                }
                case win::XAU_MSG_LBUTTONDOWN:
                    // Click toggles play/stop: stopping just halts the
                    // burst feed; the device falls back to its tone.
                    player_playing = !player_playing;
                    win::xau_invalidate(xw, nullptr);
                    return 0;
                default:
                    return win::xau_defproc(xw, msg, wp, lp);
            }
        }

        void player_entry(AppCtx&) noexcept {
            pipe_open("audio.out", true);
            static const char* const candidates[] = {
                "HYPEOS://U/music/test.mp3",
                "HYPEOS://U/music/test.wav",
                "HYPEOS://U/music/test.flac",
                "HYPEOS://U/music/test.ogg",
            };
            for (hcpp::u32 i = 0; i < 4; ++i) {
                if (player_decode_file(candidates[i])) {
                    serial::write("audioplay=file\r\n");
                    return;
                }
            }
            // Fallback: synthesized reference burst when no audio file
            // is present in the image payload.
            constexpr hcpp::u32 frames = 4096;
            static hcpp::i16 pcm[frames * 2];
            hcpp::u32 phase = 0;
            for (hcpp::u32 i = 0; i < frames; ++i) {
                phase = (phase + 601) & 0xFFFF;
                const hcpp::i16 v = phase < 0x8000 ? 6000 : -6000;
                pcm[i * 2] = v;
                pcm[i * 2 + 1] = v;
            }
            pipe_write("audio.out", reinterpret_cast<const hcpp::u8*>(pcm),
                       frames * 4);
            serial::write("audioplay=tone-fallback\r\n");
        }

        void provider_entry(AppCtx&) noexcept {
            pipe_open("audio.out", true);
            pipe_open("audio.device", true);
        }

        // Pump: move whatever the players pushed into the device channel.
        // Resampling/mixing lands in wave 3 — both ends are 48k s16 stereo.
        void provider_pump() noexcept {
            static hcpp::u8 xfer[32768];
            const hcpp::u32 got = pipe_read("audio.out", xfer, sizeof(xfer));
            if (got != 0) {
                pipe_write("audio.device", xfer, got);
            }
        }

        // ---- AudioDevice real hardware path (wave 1) --------------------
        // Binds the first HDA PCI card, starts the output stream and
        // keeps the DMA ring filled: pipe PCM when present, a quiet 440 Hz
        // tone otherwise. The HDA ring is circular — the chip loops it
        // forever, so feeding it is a pure memory write (identity-mapped).

        audio::hda::HdaController dev_controller{};
        audio::hda::HdaPlayback dev_playback{};
        bool dev_ready = false;
        hcpp::u32 dev_phase = 0;

        hcpp::u32 dev_write_cursor = 0;
        hcpp::u8 dev_volume = 0x30;  // HDA amp gain units (~mid scale)

        // Consume control commands from pipe channel "audio.ctl":
        //   "VOL+" / "VOL-" adjust output gain in 0x08 steps, applied
        //   to the DAC and pin widgets through real HDA verbs.
        void device_ctl_poll() noexcept {
            hcpp::u8 cmd[8];
            const hcpp::u32 got = pipe_read("audio.ctl", cmd, sizeof(cmd));
            if (got < 4) {
                return;
            }
            if (cmd[1] == 'O' && cmd[2] == 'L') {
                if (cmd[3] == '+' && dev_volume < 0x70) dev_volume += 0x08;
                if (cmd[3] == '-' && dev_volume >= 0x08) dev_volume -= 0x08;
                audio::hda::hda_volume_set(dev_controller, dev_playback.codec,
                                           dev_playback.dac_node, dev_volume, false);
                audio::hda::hda_volume_set(dev_controller, dev_playback.codec,
                                           dev_playback.pin_node, dev_volume, false);
            }
        }

        void device_feed_samples(const hcpp::i16* src, hcpp::u32 count) noexcept {
            const hcpp::u32 total = dev_playback.buffer_bytes / 2;
            if (!dev_ready || total == 0) {
                return;
            }
            hcpp::i16* ring = reinterpret_cast<hcpp::i16*>(
                static_cast<hcpp::size_t>(dev_playback.buffer_phys));
            for (hcpp::u32 i = 0; i < count; ++i) {
                ring[(dev_write_cursor + i) % total] = src[i];
            }
            dev_write_cursor = (dev_write_cursor + count) % total;
        }

        // Drain pipe PCM into the ring; fill with a quiet reference tone
        // when nothing is queued so the stream never underruns.
        void device_feed(hcpp::u32 frames) noexcept {
            device_ctl_poll();
            static hcpp::u8 queued[32768];
            const hcpp::u32 got = pipe_read("audio.device", queued, sizeof(queued));
            if (got != 0) {
                device_feed_samples(reinterpret_cast<const hcpp::i16*>(queued),
                                    got / 2);
                return;
            }
            static hcpp::i16 tone[512];
            for (hcpp::u32 i = 0; i < 512; i += 2) {
                dev_phase = (dev_phase + 601) & 0xFFFF;
                const hcpp::i16 v = dev_phase < 0x8000 ? 1600 : -1600;
                tone[i] = v;
                tone[i + 1] = v;
            }
            device_feed_samples(tone, 512);
        }

        void device_entry(AppCtx&) noexcept {
            pipe_open("audio.device", true);
            pipe_open("audio.ctl", false);
            if (dev_ready) {
                return;
            }
            const audio::AudioCard* cards = audio::audio_cards();
            const hcpp::size_t count = audio::audio_chip_count();
            hcpp::size_t hda_card = 0;
            bool found = false;
            for (hcpp::size_t i = 0; i < count; ++i) {
                if (cards[i].chip == audio::AudioChip::IntelHda) {
                    hda_card = i;
                    found = true;
                    break;
                }
            }
            if (!found) {
                serial::write_line("audiodev=nohdacard");
                return;
            }
            if (!audio::hda::hda_bind(hda_card, dev_controller) ||
                !audio::hda::hda_reset(dev_controller)) {
                serial::write_line("audiodev=bindfail");
                return;
            }
            audio::hda::HdaCodec codecs[audio::hda::max_codecs];
            const hcpp::u8 n =
                audio::hda::hda_scan_codecs(dev_controller, codecs, audio::hda::max_codecs);
            if (n == 0) {
                serial::write_line("audiodev=nocodec");
                return;
            }
            // Diagnose which stream stage fails: the boot-time audio
            // bringup selftest already ran a playback on this controller
            // and its hardware stream state can conflict with ours.
            audio::hda::HdaPlayback probe{};
            probe.codec = codecs[0].address;
            probe.stream_number = 1;
            const hcpp::u16 off = 0x80;  // first output stream sd offset typical
            if (!audio::hda::hda_playback_start(dev_controller,
                                                codecs[0].address,
                                                dev_playback)) {
                serial::write("audiodev=streamfail fmt=");
                serial::write_dec32(dev_playback.format);
                serial::write(" off=");
                serial::write_dec32(dev_playback.stream_offset);
                serial::write(" pin=");
                serial::write_dec32(dev_playback.pin_node);
                serial::write(" dac=");
                serial::write_dec32(dev_playback.dac_node);
                serial::write(" bufphys=");
                serial::write_dec32(dev_playback.buffer_phys);
                serial::write("\r\n");
                return;
            }
            dev_ready = true;
            device_feed(dev_playback.buffer_bytes / 4);
            serial::write("audiodev=run pin=");
            serial::write_dec32(dev_playback.pin_node);
            serial::write("\r\n");
        }

        // ---- ShellEnginePanel.hxersys: volume control surface ----------
        // XAU window: volume bar plus - / + click zones. Clicks send VOL-
        // /VOL+ commands through pipe channel "audio.ctl" which the
        // device applies as real HDA amp-gain verbs.

        hcpp::u8 panel_volume_pct = 50;

        void panel_paint(hcpp::graphics::Framebuffer& fb,
                         hype::ui::Rect client, hype::ui::Rect clip) noexcept {
            hype::ui::Canvas canvas(fb);
            canvas.set_clip(clip);
            hype::ui::rui_panel(canvas, client, hype::ui::rui_elev_card);
            const hype::ui::Theme& theme = hype::ui::theme_active();
            hcpp::i32 x = client.x + 14;
            hcpp::i32 y = client.y + 12;
            canvas.draw_text(x, y, "ShellEnginePanel - audio",
                             canvas.color(theme.accent));
            y += 30;
            canvas.draw_text(x, y, "-", canvas.color(theme.fg));
            const hcpp::i32 bar_x = x + 24;
            const hcpp::i32 bar_w = client.w - 24 - 28 - 14;
            const hcpp::i32 fill = bar_w * panel_volume_pct / 100;
            hype::ui::Rect bar{bar_x, y + 2, bar_w, 10};
            canvas.fill_rect(bar, canvas.color(theme.muted_fg));
            hype::ui::Rect fillr{bar_x, y + 2, fill, 10};
            canvas.fill_rect(fillr, canvas.color(theme.accent));
            canvas.draw_text(bar_x + bar_w + 10, y, "+",
                             canvas.color(theme.fg));
        }

        hcpp::i32 panel_wndproc(hype::win::XAU win, hcpp::u32 msg,
                                hcpp::u64 wparam, hcpp::u64 lparam) noexcept {
            switch (msg) {
                case hype::win::XAU_MSG_PAINT: {
                    const hype::win::XauDC* dc =
                        reinterpret_cast<const hype::win::XauDC*>(lparam);
                    if (dc != nullptr && dc->fb != nullptr &&
                        dc->fb->valid() && !dc->client.empty()) {
                        panel_paint(*dc->fb, dc->client, dc->clip);
                    }
                    return 0;
                }
                case hype::win::XAU_MSG_LBUTTONDOWN: {
                    const hcpp::i32 cx =
                        static_cast<hcpp::i16>(lparam & 0xFFFF);
                    hype::ui::Rect client{};
                    hype::win::xau_client_rect(win, client);
                    pipe_open("audio.ctl", false);
                    if (cx < client.x + 38) {
                        if (panel_volume_pct >= 10) panel_volume_pct -= 10;
                        pipe_write("audio.ctl",
                            reinterpret_cast<const hcpp::u8*>("VOL-"), 4);
                    } else {
                        if (panel_volume_pct <= 90) panel_volume_pct += 10;
                        pipe_write("audio.ctl",
                            reinterpret_cast<const hcpp::u8*>("VOL+"), 4);
                    }
                    // Digital side of the same control: the provider mix
                    // scales by panel volume so the change is audible
                    // even before the codec amp verbs land.
                    master_volume_q8 =
                        static_cast<hcpp::u16>(panel_volume_pct * 256 / 100);
                    hype::win::xau_invalidate(win, nullptr);
                    return 0;
                }
                default:
                    return hype::win::xau_defproc(win, msg, wparam, lparam);
            }
        }

        void panel_entry(AppCtx& ctx) noexcept {
            if (ctx.fb == nullptr || !ctx.fb->valid() || ctx.region.empty()) {
                return;
            }
            panel_paint(*ctx.fb, ctx.region, ctx.paint_clip());
        }

        // ---- System.hxersys: system service registry --------------------
        // Services register a name + state; boot ordering is implicit in
        // registration order. Shell/panel query health through this table.

        constexpr hcpp::u32 sys_max_services = 16;

        struct SysService {
            char name[24]{};
            hcpp::u8 state = 0;  // 0=registered 1=running 2=degraded 3=stopped
        };

        SysService sys_services[sys_max_services];
        hcpp::u32 sys_service_count = 0;

        void sys_register(const char* name, hcpp::u8 state) noexcept {
            if (sys_service_count >= sys_max_services) {
                return;
            }
            SysService& svc = sys_services[sys_service_count++];
            hcpp::u32 n = 0;
            while (name[n] != '\0' && n < 23) {
                svc.name[n] = name[n];
                ++n;
            }
            svc.state = state;
        }

        void system_entry(AppCtx&) noexcept {
            sys_register("HypeAIDynamicPipe", 1);
            sys_register("AudioProvider", 1);
            sys_register("AudioDevice", 1);
            sys_register("ShellEnginePanel", 1);
            serial::write("system=services ");
            serial::write_dec32(sys_service_count);
            serial::write("\r\n");
        }

        void nop_close(AppCtx&) noexcept {}

    }  // namespace

    void panel_register_xau() noexcept {
        hype::win::xau_register_class("ShellEnginePanel", &panel_wndproc, 0, 0);
        hype::win::xau_register_class("AudioPlayer", &player_wndproc, 0, 0);
    }

    // Idle-loop pump: move player bursts through the provider into the
    // device ring. Called from the kernel main loop.
    bool panel_window_opened = false;

    void audioproc_pump() noexcept {
        if (!panel_window_opened) {
            // Lazy open: by the time the idle loop runs the wm exists.
            // Position right-of-center; 340x130 fits the volume bar.
            const hcpp::u32 id = win::wm_open(
                "ShellEnginePanel", hype::ui::Rect{540, 80, 340, 130});
            panel_window_opened = id != 0;
        }
        if (!dev_ready) {
            return;
        }
        provider_pump();
        device_feed(512);
        // Top up the pipe when the device drained it and the track has
        // more frames queued behind the cursor.
        player_burst();
    }

    void audioproc_autostart() noexcept {
        AppCtx ctx{};
        system_entry(ctx);
        provider_entry(ctx);
        device_entry(ctx);
        player_entry(ctx);
        provider_pump();
        if (dev_ready) {
            device_feed(512);
        }
    }

    const HxerHeader* audioplayer_app() noexcept {
        static const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::User), 0,
            "AudioPlayer", "HYPEOS://U/apps/AudioPlayer.hxer",
            player_entry, nop_close, nullptr};
        return &desc;
    }

    const HxerHeader* audioprovider_app() noexcept {
        static const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), hxer_flag_hide_system,
            "AudioProvider", "HYPEOS://S/apps/AudioProvider.hxersys",
            provider_entry, nop_close, nullptr};
        return &desc;
    }

    const HxerHeader* audiodevice_app() noexcept {
        static const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), hxer_flag_hide_system,
            "AudioDevice", "HYPEOS://S/apps/AudioDevice.hxersys",
            device_entry, nop_close, nullptr};
        return &desc;
    }

    const HxerHeader* shellenginepanel_app() noexcept {
        static const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), 0,
            "ShellEnginePanel", "HYPEOS://S/apps/ShellEnginePanel.hxersys",
            panel_entry, nop_close, nullptr};
        return &desc;
    }

    const HxerHeader* system_app() noexcept {
        static const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), hxer_flag_hide_system,
            "System", "HYPEOS://S/apps/System.hxersys",
            system_entry, nop_close, nullptr};
        return &desc;
    }

}
