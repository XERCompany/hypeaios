#include "kernel/codecapps/audio/aaccodec.h"

#include "kernel/audio/audioapi.h"
#include "kernel/codecapps/arena.h"
#include "kernel/codecapps/audio/aac.h"
#include "kernel/codecapps/audio/aacenc.h"

namespace hype::codec {

    CodecStatus audio_aac_decode(const hcpp::u8* input,
                                 hcpp::size_t input_size, void* output,
                                 Arena& arena) noexcept {
        auto* buf = static_cast<PcmBuf*>(output);
        if (buf == nullptr || input == nullptr || input_size < 9)
            return CodecStatus::BadInput;
        // generous output sizing: aac frames carry 1024 samples/ch;
        // cap at 8m samples total like the mp3 path does through its
        // own constant.
        if (buf->data == nullptr) {
            buf->data = static_cast<hcpp::u8*>(
                arena_alloc(arena, 2 * 1024 * 2 * 256));  // 256 frames max
            if (buf->data == nullptr) return CodecStatus::NoSpace;
            buf->capacity = 2 * 1024 * 2 * 256;
        }
        audio::AacDecoder dec;
        audio::aac_init(dec);
        auto* out = reinterpret_cast<hcpp::i16*>(buf->data);
        hcpp::size_t offset = 0;
        hcpp::size_t samples_total = 0;
        hcpp::u32 rate = 0;
        hcpp::u8 channels = 0;
        bool any = false;
        hcpp::i16 frame_pcm[1024 * 2];
        while (offset + 9 <= input_size) {
            audio::AacFrameInfo info;
            audio::aac_parse_adts(input + offset, input_size - offset, info);
            if (!info.valid || info.frame_length < 9 ||
                offset + info.frame_length > input_size)
                break;
            const hcpp::size_t got = audio::aac_decode_frame(
                dec, input + offset, input_size - offset, frame_pcm,
                sizeof(frame_pcm) / sizeof(frame_pcm[0]));
            if (got == 0) {
                // undecodable frame (transition sequences in v1): skip
                // forward rather than desyncing the stream walk
                offset += info.frame_length;
                continue;
            }
            if (rate == 0) {
                rate = dec.sample_rate;
                channels = static_cast<hcpp::u8>(dec.channels);
            }
            if (dec.sample_rate != rate ||
                static_cast<hcpp::u8>(dec.channels) != channels) {
                offset += info.frame_length;
                continue;
            }
            const hcpp::size_t count = got * channels;
            if ((samples_total + count) * 2 > buf->capacity)
                return CodecStatus::NoSpace;
            for (hcpp::size_t i = 0; i < count; ++i) {
                out[samples_total + i] = frame_pcm[i];
                if (frame_pcm[i] != 0) any = true;
            }
            samples_total += count;
            offset += info.frame_length;
        }
        if (samples_total == 0 || rate == 0 || channels == 0 || !any)
            return CodecStatus::BadInput;
        buf->format.sample_rate = rate;
        buf->format.channels = channels;
        buf->format.sample_format = ::hype::audio::AudioSampleFormat::S16Le;
        buf->frames = samples_total / channels;
        return CodecStatus::Ok;
    }

    CodecStatus audio_aac_encode(const void* input, hcpp::u8* output,
                                 hcpp::size_t output_cap,
                                 hcpp::size_t& written, Arena&) noexcept {
        written = 0;
        const auto* buf = static_cast<const PcmBuf*>(input);
        if (buf == nullptr || output == nullptr || buf->data == nullptr ||
            buf->frames == 0)
            return CodecStatus::BadInput;
        if (buf->format.sample_format != ::hype::audio::AudioSampleFormat::S16Le ||
            buf->format.channels != 2)
            return CodecStatus::BadInput;
        audio::AacEncoder enc;
        audio::aacenc_init(enc);
        const auto* pcm = reinterpret_cast<const hcpp::i16*>(buf->data);
        hcpp::size_t frames_left = buf->frames;
        hcpp::size_t pos = 0;
        while (frames_left >= 1024) {
            const hcpp::size_t n = audio::aacenc_encode_frame(
                enc, pcm + pos * 2, 1024, output + written,
                output_cap - written);
            if (n == 0) break;
            written += n;
            pos += 1024;
            frames_left -= 1024;
            if (output_cap - written < 1024) break;  // adts frame headroom
        }
        if (written == 0) return CodecStatus::NoSpace;
        return CodecStatus::Ok;
    }

}
