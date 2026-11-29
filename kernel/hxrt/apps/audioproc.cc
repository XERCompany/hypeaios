// Audio process chain scaffolding (docs/design/audio-architecture.md):
// AudioPlayer.hxer -> AudioProvider.hxersys -> AudioDevice.hxersys,
// plus ShellEnginePanel.hxersys and System.hxersys.

#include "kernel/hxrt/apps/builtins.h"

#include "kernel/audio/audiopcicard.h"
#include "kernel/audio/hda.h"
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

        void player_entry(AppCtx&) noexcept {
            // PCM source: decode via HypeAICodecsApps, push frames.
        }

        void provider_entry(AppCtx&) noexcept {
            pipe_open("audio.out", true);
            pipe_open("audio.device", true);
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

        void device_feed(hcpp::u32 frames) noexcept {
            hcpp::i16* ring = reinterpret_cast<hcpp::i16*>(
                static_cast<hcpp::size_t>(dev_playback.buffer_phys));
            const hcpp::u32 total = dev_playback.buffer_bytes / 2;
            for (hcpp::u32 i = 0; i < frames; ++i) {
                // 440 Hz at 48 kHz: phase step = 440/48000 of a full turn,
                // approximated in 16.16 fixed point (65536*440/48000 = 601).
                dev_phase = (dev_phase + 601) & 0xFFFF;
                const bool up = dev_phase < 0x8000;
                const hcpp::i16 sample = up ? 1600 : -1600;
                ring[(i * 2) % total] = sample;
                ring[(i * 2 + 1) % total] = sample;
            }
        }

        void device_entry(AppCtx&) noexcept {
            pipe_open("audio.device", true);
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
            if (!audio::hda::hda_playback_start(dev_controller, codecs[0].address,
                                         dev_playback)) {
                serial::write_line("audiodev=streamfail");
                return;
            }
            dev_ready = true;
            device_feed(dev_playback.buffer_bytes / 4);
            serial::write("audiodev=run pin=");
            serial::write_dec32(dev_playback.pin_node);
            serial::write("\r\n");
        }

        void panel_entry(AppCtx&) noexcept {}

        void system_entry(AppCtx&) noexcept {}

        void nop_close(AppCtx&) noexcept {}

    }  // namespace

    void audioproc_autostart() noexcept {
        AppCtx ctx{};
        provider_entry(ctx);
        device_entry(ctx);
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
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), 0,
            "AudioProvider", "HYPEOS://S/apps/AudioProvider.hxersys",
            provider_entry, nop_close, nullptr};
        return &desc;
    }

    const HxerHeader* audiodevice_app() noexcept {
        static const HxerHeader desc = {
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), 0,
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
            hxer_magic, 1, static_cast<hcpp::u8>(HxerKind::System), 0,
            "System", "HYPEOS://S/apps/System.hxersys",
            system_entry, nop_close, nullptr};
        return &desc;
    }

}
