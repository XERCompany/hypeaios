#include "kernel/bt/a2dp.h"

#include "kernel/audio/pullmix.h"
#include "kernel/bt/sbc.h"
#include "kernel/bt/sbcdec.h"
#include "kernel/serial.hpp"

namespace hype::bt::a2dp {
    namespace {
        // pcm ring between the hci receive context (producer) and the
        // pullmix fill callback (consumer). 16k stereo frames ≈ 370ms
        // at 44.1khz — deep enough for bt packet jitter.
        constexpr hcpp::u32 ring_frames = 16384;
        constexpr hcpp::u32 ring_mask = ring_frames - 1;

        struct Sink {
            SinkState state = SinkState::idle;
            SbcDecoder dec;
            hcpp::i16 ring[ring_frames * 2];
            volatile hcpp::u32 ring_write = 0;
            volatile hcpp::u32 ring_read = 0;
            hcpp::u32 rate = 44100;
            hcpp::u8 channels = 2;
            hcpp::u8 bitpool = 53;
            hcpp::u8 blocks = 16;
            hcpp::u8 subbands = 8;
            hcpp::u8 mode = 3;  // joint stereo default
            hcpp::u32 frames_decoded = 0;
            hcpp::u32 frames_dropped = 0;
            hcpp::u32 ring_underruns = 0;
            hcpp::u32 mixer_id = audio::pullmix_invalid_id;
        };

        Sink g_sink;

        // sbc frame length per a2dp spec §12.4 (appendix b of the a2dp
        // spec): header+scalefactors, then block data rounded up to
        // whole bytes.
        hcpp::size_t sbc_frame_len(hcpp::u8 b1, hcpp::u8 bitpool) noexcept {
            const int subbands = (b1 & 1) ? 8 : 4;
            const int blocks = 4 * (((b1 >> 4) & 3) + 1);
            const int mode = (b1 >> 2) & 3;
            const int channels = mode == 0 ? 1 : 2;
            const int joint_bits = mode == 3 ? subbands : 0;
            hcpp::size_t len = 4 + (4u * subbands * channels) / 8;
            if (mode == 0 || mode == 1) {
                // mono / dual channel: independent bitpools per channel
                len += (blocks * channels * bitpool) / 8;
            } else {
                len += static_cast<hcpp::size_t>(
                    (joint_bits + blocks * bitpool) / 8);
            }
            return len;
        }

        void ring_write_pcm(const hcpp::i16* pcm, hcpp::u32 frames) noexcept {
            Sink& s = g_sink;
            const hcpp::u32 avail =
                ring_frames - ((s.ring_write - s.ring_read) & ring_mask);
            if (frames > avail) {
                // overflow: drop oldest, bt audio tolerates gaps better
                // than latency buildup
                s.ring_read = s.ring_write - (ring_frames - frames);
            }
            for (hcpp::u32 i = 0; i < frames; ++i) {
                const hcpp::u32 idx = (s.ring_write + i) & ring_mask;
                s.ring[idx * 2] = pcm[i * 2];
                if (s.channels == 2) {
                    s.ring[idx * 2 + 1] = pcm[i * 2 + 1];
                } else {
                    s.ring[idx * 2 + 1] = pcm[i * 2];
                }
            }
            s.ring_write = s.ring_write + frames;
        }

        void a2dp_fill(hcpp::i16* dst, hcpp::u32 frames, void*) noexcept {
            Sink& s = g_sink;
            const hcpp::u32 depth = (s.ring_write - s.ring_read) & ring_mask;
            hcpp::u32 n = frames;
            if (n > depth) {
                ++s.ring_underruns;
                n = depth;
            }
            for (hcpp::u32 i = 0; i < frames; ++i) {
                if (i < n) {
                    const hcpp::u32 idx = (s.ring_read + i) & ring_mask;
                    dst[i * 2] = s.ring[idx * 2];
                    dst[i * 2 + 1] = s.ring[idx * 2 + 1];
                } else {
                    dst[i * 2] = 0;
                    dst[i * 2 + 1] = 0;
                }
            }
            s.ring_read = s.ring_read + n;
        }
    }

    void a2dp_init() noexcept {
        g_sink.state = SinkState::idle;
        g_sink.frames_decoded = 0;
        g_sink.frames_dropped = 0;
        g_sink.ring_underruns = 0;
        g_sink.ring_write = 0;
        g_sink.ring_read = 0;
    }

    bool a2dp_configure(const hcpp::u8 sbc_cap[4]) noexcept {
        // sbc media codec capability: byte0 = sampling freq<<4 | channel
        // mode<<2 | block len<<... — layout per a2dp spec §4.3.2:
        //   b0: [freq:4][chmode:4], b1: [blocks:4][subbands:2][alloc:2]
        //   (bit-packed msb-first), b2/b3: min/max bitpool.
        const hcpp::u8 freq_bits = sbc_cap[0] >> 4;
        hcpp::u32 rate = 44100;
        if (freq_bits & 0x08) rate = 48000;
        else if (freq_bits & 0x04) rate = 44100;
        else if (freq_bits & 0x02) rate = 32000;
        else if (freq_bits & 0x01) rate = 16000;
        const hcpp::u8 chmode = (sbc_cap[0] >> 0) & 0x0F;
        Sink& s = g_sink;
        s.channels = (chmode & 0x01) ? 1 : 2;  // mono bit = lsb
        s.rate = rate;
        s.blocks = 16;
        if (sbc_cap[1] & 0x80) s.blocks = 16;
        else if (sbc_cap[1] & 0x40) s.blocks = 12;
        else if (sbc_cap[1] & 0x20) s.blocks = 8;
        else if (sbc_cap[1] & 0x10) s.blocks = 4;
        s.subbands = (sbc_cap[1] & 0x04) ? 8 : 4;
        s.bitpool = sbc_cap[3];  // use max bitpool of the negotiated range
        if (s.subbands != 8) return false;  // v1 decoder scope
        sbcdec_init(s.dec);
        s.ring_write = 0;
        s.ring_read = 0;
        s.state = SinkState::configured;
        serial::write_line("[a2dp] configured");
        return true;
    }

    bool a2dp_start() noexcept {
        Sink& s = g_sink;
        if (s.state != SinkState::configured) return false;
        if (s.mixer_id == audio::pullmix_invalid_id) {
            s.mixer_id = audio::pullmix_add_source(a2dp_fill, nullptr, 2,
                                                   s.rate);
            if (s.mixer_id == audio::pullmix_invalid_id) return false;
        }
        s.state = SinkState::streaming;
        serial::write_line("[a2dp] streaming");
        return true;
    }

    void a2dp_stop() noexcept {
        Sink& s = g_sink;
        if (s.mixer_id != audio::pullmix_invalid_id) {
            audio::pullmix_remove_source(s.mixer_id);
            s.mixer_id = audio::pullmix_invalid_id;
        }
        s.state = SinkState::configured;
    }

    void a2dp_media_receive(const hcpp::u8* data, hcpp::size_t len) noexcept {
        Sink& s = g_sink;
        if (s.state != SinkState::streaming) return;
        if (len < 13) return;  // rtp 12 + payload header 1
        // rtp header: b0 v/p/x/cc — skip csrc list
        const hcpp::u8 cc = data[0] & 0x0F;
        hcpp::size_t hdr = 12 + 4u * cc;
        if (data[0] & 0x10) {  // extension bit
            if (len < hdr + 4) return;
            const hcpp::u16 ext_words = static_cast<hcpp::u16>(
                (data[hdr + 2] << 8) | data[hdr + 3]);
            hdr += 4 + 4u * ext_words;
        }
        if (len < hdr + 1) return;
        // sbc media payload header: f/s/l bits then frame count nibble
        const hcpp::u8 num_frames = data[hdr] & 0x0F;
        hcpp::size_t pos = hdr + 1;
        hcpp::i16 pcmbuf[16 * 8 * 2];  // max blocks*subbands*ch per frame
        for (hcpp::u8 f = 0; f < num_frames; ++f) {
            if (pos + 4 > len) break;
            if (data[pos] != 0x9C) {
                ++s.frames_dropped;
                break;  // lost sync — drop remainder of packet
            }
            const hcpp::size_t flen = sbc_frame_len(data[pos + 1],
                                                    data[pos + 2]);
            if (flen == 4 || pos + flen > len + 1) {
                // conservative: hand the decoder what remains
            }
            const hcpp::size_t avail = len - pos;
            const hcpp::size_t got = sbcdec_decode(s.dec, data + pos, avail,
                                                   pcmbuf,
                                                   sizeof(pcmbuf) / 2);
            if (got == 0) {
                ++s.frames_dropped;
                break;
            }
            ring_write_pcm(pcmbuf, got);
            ++s.frames_decoded;
            pos += flen;
        }
    }

    SinkInfo a2dp_info() noexcept {
        const Sink& s = g_sink;
        SinkInfo out{};
        out.state = s.state;
        out.sample_rate = s.rate;
        out.channels = s.channels;
        out.bitpool = s.bitpool;
        out.blocks = s.blocks;
        out.subbands = s.subbands;
        out.frames_decoded = s.frames_decoded;
        out.frames_dropped = s.frames_dropped;
        out.ring_underruns = s.ring_underruns;
        out.registered_mixer = s.mixer_id != audio::pullmix_invalid_id;
        return out;
    }

    bool a2dp_selftest() noexcept {
        a2dp_init();
        // configure: 44.1k joint stereo, 16 blocks, 8 subbands, bitpool 53
        hcpp::u8 cap[4] = {0x29, 0xF4, 2, 53};
        if (!a2dp_configure(cap)) return false;
        if (!a2dp_start()) return false;
        // encode a real frame with our own encoder, wrap it in an avdtp
        // media packet, feed back through the sink path — roundtrip.
        hcpp::i16 pcm_in[128 * 2];
        for (int i = 0; i < 128; ++i) {
            // simple audible ramp instead of a sine — no math dep
            const hcpp::i16 v = static_cast<hcpp::i16>((i - 64) * 300);
            pcm_in[i * 2] = v;
            pcm_in[i * 2 + 1] = v;
        }
        SbcEncoder enc;
        sbc_init(enc, SbcConfig{});
        hcpp::u8 frame[256];
        const hcpp::size_t flen =
            sbc_encode(enc, pcm_in, frame, sizeof(frame));
        if (flen == 0) {
            a2dp_stop();
            return false;
        }
        hcpp::u8 pkt[13 + 256];
        pkt[0] = 0x80;  // rtp v2
        pkt[1] = 96;    // dynamic payload type
        pkt[12] = 1;    // one sbc frame in payload
        for (hcpp::size_t i = 0; i < flen; ++i) pkt[13 + i] = frame[i];
        a2dp_media_receive(pkt, 13 + flen);
        const SinkInfo info = a2dp_info();
        a2dp_stop();
        a2dp_init();
        return info.frames_decoded == 1 && info.frames_dropped == 0;
    }
}
