#include "kernel/bt/avctl.h"

#include "kernel/audio/pullmix.h"
#include "kernel/bt/a2dp.h"
#include "kernel/bt/avrcp.h"
#include "kernel/serial.hpp"

namespace hype::bt::avctl {
    namespace {
        AvctlState g_st{Playback::stopped, 50, 0, 0};

        void apply_volume() noexcept {
            // master gain in q8: pct/100 * 256
            audio::pullmix_set_master_gain(static_cast<hcpp::u16>(
                (static_cast<hcpp::u32>(g_st.volume_pct) * 256u) / 100u));
        }

        void apply_playback() noexcept {
            const auto info = a2dp::a2dp_info();
            if (g_st.playback == Playback::playing) {
                if (info.state == a2dp::SinkState::configured)
                    a2dp::a2dp_start();
            } else {
                if (info.state == a2dp::SinkState::streaming)
                    a2dp::a2dp_stop();
            }
        }
    }

    void avctl_init() noexcept {
        g_st.playback = Playback::stopped;
        g_st.volume_pct = 50;
        g_st.ops_handled = 0;
        g_st.ops_unknown = 0;
        apply_volume();
    }

    hcpp::size_t avctl_handle(const hcpp::u8* data, hcpp::size_t len,
                              hcpp::u8* rsp, hcpp::size_t cap) noexcept {
        bool is_pt = false;
        hcpp::u8 op = 0;
        hcpp::u8 tmp[16];
        hcpp::u8* out = rsp != nullptr ? rsp : tmp;
        const hcpp::size_t outcap = rsp != nullptr ? cap : sizeof(tmp);
        const hcpp::size_t rn =
            avrcp_target_handle(data, len, out, outcap, &is_pt, &op);
        if (!is_pt) return rn;
        const bool release = len >= 4 && (data[3] & 0x80) != 0;
        if (!release) {
            // press edge is the action, release is ignored
            bool known = true;
            switch (op) {
                case avrcp_op::play:
                    g_st.playback = Playback::playing;
                    break;
                case avrcp_op::pause:
                    g_st.playback = Playback::paused;
                    break;
                case avrcp_op::stop:
                    g_st.playback = Playback::stopped;
                    break;
                case avrcp_op::vol_up:
                    if (g_st.volume_pct <= 90) g_st.volume_pct += 10;
                    else g_st.volume_pct = 100;
                    apply_volume();
                    break;
                case avrcp_op::vol_down:
                    if (g_st.volume_pct >= 10) g_st.volume_pct -= 10;
                    else g_st.volume_pct = 0;
                    apply_volume();
                    break;
                default:
                    known = false;
                    break;
            }
            if (known) {
                ++g_st.ops_handled;
                apply_playback();
            } else {
                ++g_st.ops_unknown;
            }
        }
        return rn;
    }

    void avctl_set_volume(hcpp::u8 avrcp_vol) noexcept {
        if (avrcp_vol > 127) avrcp_vol = 127;
        g_st.volume_pct = static_cast<hcpp::u8>(
            (static_cast<hcpp::u32>(avrcp_vol) * 100u) / 127u);
        apply_volume();
    }

    AvctlState avctl_state() noexcept {
        return g_st;
    }

    bool avctl_selftest() noexcept {
        avctl_init();
        // press play -> state playing, accepted response echoed
        hcpp::u8 cmd[16];
        const hcpp::size_t n =
            avrcp_build_passthrough(avrcp_op::play, false, cmd, sizeof(cmd));
        hcpp::u8 rsp[16];
        const hcpp::size_t rn = avctl_handle(cmd, n, rsp, sizeof(rsp));
        bool ok = rn >= 4 && g_st.playback == Playback::playing &&
                  g_st.ops_handled == 1;
        // release does not re-fire the action
        const hcpp::size_t nr =
            avrcp_build_passthrough(avrcp_op::play, true, cmd, sizeof(cmd));
        avctl_handle(cmd, nr, rsp, sizeof(rsp));
        ok = ok && g_st.ops_handled == 1;
        // pause then volume
        const hcpp::size_t np =
            avrcp_build_passthrough(avrcp_op::pause, false, cmd, sizeof(cmd));
        avctl_handle(cmd, np, rsp, sizeof(rsp));
        ok = ok && g_st.playback == Playback::paused;
        const hcpp::size_t nv =
            avrcp_build_passthrough(avrcp_op::vol_up, false, cmd, sizeof(cmd));
        avctl_handle(cmd, nv, rsp, sizeof(rsp));
        ok = ok && g_st.volume_pct == 60 &&
             audio::pullmix_master_gain() == (60u * 256u) / 100u;
        avctl_set_volume(127);
        ok = ok && g_st.volume_pct == 100;
        serial::write(ok ? "avctl selftest=ok\r\n" : "avctl selftest=fail\r\n");
        avctl_init();
        return ok;
    }
}
