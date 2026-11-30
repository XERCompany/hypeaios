#pragma once

#include "hcpp/types.hpp"

namespace hype::bt {

    // A2DP sink — media plane. avdtp.cc is the signaling plane; this is
    // the path media packets actually take: RTP/AVDTP media transport
    // packet -> sbc frame extraction -> sbcdec -> pcm ring -> pullmix
    // (the system mixer). the phone is the source, we are the speaker.
    namespace a2dp {

        enum class SinkState : hcpp::u8 {
            idle = 0,
            configured,   // avdtp set-configuration accepted
            streaming,    // avdtp start accepted, media flowing
        };

        struct SinkInfo {
            SinkState state;
            hcpp::u32 sample_rate;
            hcpp::u8 channels;
            hcpp::u8 bitpool;
            hcpp::u8 blocks;
            hcpp::u8 subbands;
            hcpp::u32 frames_decoded;
            hcpp::u32 frames_dropped;   // crc / structural failures
            hcpp::u32 ring_underruns;
            bool registered_mixer;
        };

        void a2dp_init() noexcept;

        // configure from a negotiated sbc capability blob (the 4 bytes
        // after the media-codec capability header in set-configuration).
        // returns false for unsupported configs (4 subbands in v1).
        bool a2dp_configure(const hcpp::u8 sbc_cap[4]) noexcept;

        // avdtp start accepted — arm the decoder + mixer source.
        bool a2dp_start() noexcept;
        void a2dp_stop() noexcept;

        // feed one avdtp media transport packet (l2cap payload on the
        // media channel): 12+ byte rtp header, 1 byte sbc payload header,
        // concatenated sbc frames. safe to call from hci rx context.
        void a2dp_media_receive(const hcpp::u8* data, hcpp::size_t len) noexcept;

        // ---- source role: hypeai audio out to bt headphones ----
        // (the oobe "bluetooth audio output" path). pcm is pulled from
        // the system mixer render, encoded to sbc, wrapped in avdtp
        // media packets and handed to the l2cap media channel.

        using MediaSendFn = bool (*)(const hcpp::u8* pkt, hcpp::size_t len,
                                     void* ctx) noexcept;

        struct SourceInfo {
            bool streaming;
            hcpp::u32 sample_rate;
            hcpp::u32 frames_sent;
            hcpp::u32 pcm_samples_encoded;
            hcpp::u16 rtp_seq;
        };

        // media_send is the transport hook: l2cap media channel write.
        void a2dp_source_init(MediaSendFn send, void* ctx) noexcept;
        bool a2dp_source_start() noexcept;
        void a2dp_source_stop() noexcept;

        // encode interleaved stereo pcm (44.1khz) into media packets and
        // send. frames = samples per channel; any length — internal
        // buffering slices it into 128-sample sbc frames.
        void a2dp_source_send_pcm(const hcpp::i16* pcm, hcpp::u32 frames) noexcept;

        SourceInfo a2dp_source_info() noexcept;
        bool a2dp_source_selftest() noexcept;

        SinkInfo a2dp_info() noexcept;
        bool a2dp_selftest() noexcept;
    }
}
