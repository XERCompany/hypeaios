// Audio process chain scaffolding (docs/design/audio-architecture.md):
// AudioPlayer.hxer -> AudioProvider.hxersys -> AudioDevice.hxersys,
// plus ShellEnginePanel.hxersys and System.hxersys.

#include "kernel/hxrt/apps/builtins.h"

#include "kernel/audio/audiopcicard.h"
#include "kernel/hxrt/hxer.h"
#include "kernel/serial.hpp"

namespace hype::hxrt {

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

        void device_entry(AppCtx&) noexcept {
            pipe_open("audio.device", true);
        }

        void panel_entry(AppCtx&) noexcept {}

        void system_entry(AppCtx&) noexcept {}

        void nop_close(AppCtx&) noexcept {}

    }  // namespace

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
