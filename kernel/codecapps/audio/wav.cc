#include "kernel/codecapps/audio/wav.h"

#include "hcpp/memory.hpp"
#include "kernel/audio/audioapi.h"
#include "kernel/audio/audioparse.h"
#include "kernel/codecapps/arena.h"

namespace hype::codec {

    CodecStatus audio_wav_decode(const hcpp::u8 *input, hcpp::size_t input_size, void *output,
                                 Arena &arena) noexcept {
        auto *buf = static_cast<PcmBuf *>(output);
        audio::WavInfo info{};
        if (buf == nullptr || input == nullptr || input_size > 0xFFFFFFFFu ||
            !audio::wav_parse(input, static_cast<hcpp::u32>(input_size), info))
            return CodecStatus::BadInput;
        if (info.audio_format_tag != 1 ||
            (info.bits_per_sample != 8 && info.bits_per_sample != 16))
            return CodecStatus::Unsupported;
        const hcpp::u32 frame_bytes = audio::audio_frame_bytes(info.format);
        if (frame_bytes == 0 || info.sample_bytes == 0)
            return CodecStatus::BadInput;
        if (buf->data == nullptr) {
            buf->data = static_cast<hcpp::u8 *>(arena_alloc(arena, info.sample_bytes));
            if (buf->data == nullptr) return CodecStatus::NoSpace;
            buf->capacity = info.sample_bytes;
        }
        if (info.sample_bytes > buf->capacity) return CodecStatus::NoSpace;
        hcpp::copy(buf->data, info.sample_data, info.sample_bytes);
        buf->format = info.format;
        buf->frames = info.sample_bytes / frame_bytes;
        return CodecStatus::Ok;
    }

    CodecStatus audio_wav_encode(const void *input, hcpp::u8 *output,
                                 hcpp::size_t output_cap,
                                 hcpp::size_t &written, Arena &) noexcept {
        written = 0;
        const auto *buf = static_cast<const PcmBuf *>(input);
        if (buf == nullptr || output == nullptr || buf->data == nullptr ||
            buf->frames == 0)
            return CodecStatus::BadInput;
        const auto fmt = buf->format.sample_format;
        // canonical pcm wave: 8-bit unsigned or 16-bit signed little endian
        hcpp::u8 bits;
        if (fmt == audio::AudioSampleFormat::S16Le) bits = 16;
        else if (fmt == audio::AudioSampleFormat::U8) bits = 8;
        else return CodecStatus::Unsupported;
        const hcpp::u32 ch = buf->format.channels;
        const hcpp::u32 rate = buf->format.sample_rate;
        const hcpp::u32 frame_bytes = audio::audio_frame_bytes(buf->format);
        const hcpp::u32 data_bytes = buf->frames * frame_bytes;
        if (frame_bytes == 0 || ch == 0 || rate == 0) return CodecStatus::BadInput;
        const hcpp::size_t total = 44 + data_bytes;
        if (output_cap < total) return CodecStatus::NoSpace;
        auto put16 = [&](hcpp::size_t at, hcpp::u16 v) {
            output[at] = static_cast<hcpp::u8>(v);
            output[at + 1] = static_cast<hcpp::u8>(v >> 8);
        };
        auto put32 = [&](hcpp::size_t at, hcpp::u32 v) {
            output[at] = static_cast<hcpp::u8>(v);
            output[at + 1] = static_cast<hcpp::u8>(v >> 8);
            output[at + 2] = static_cast<hcpp::u8>(v >> 16);
            output[at + 3] = static_cast<hcpp::u8>(v >> 24);
        };
        output[0] = 'R'; output[1] = 'I'; output[2] = 'F'; output[3] = 'F';
        put32(4, static_cast<hcpp::u32>(36 + data_bytes));
        output[8] = 'W'; output[9] = 'A'; output[10] = 'V'; output[11] = 'E';
        output[12] = 'f'; output[13] = 'm'; output[14] = 't'; output[15] = ' ';
        put32(16, 16);                    // fmt chunk size
        put16(20, 1);                     // pcm tag
        put16(22, static_cast<hcpp::u16>(ch));
        put32(24, rate);
        put32(28, rate * frame_bytes);    // byte rate
        put16(32, static_cast<hcpp::u16>(frame_bytes));
        put16(34, bits);
        output[36] = 'd'; output[37] = 'a'; output[38] = 't'; output[39] = 'a';
        put32(40, data_bytes);
        hcpp::copy(output + 44, buf->data, data_bytes);
        written = total;
        return CodecStatus::Ok;
    }

    bool audio_wav_query_tags(const hcpp::u8 *input, hcpp::size_t input_size,
                              audio::WavTags &tags) noexcept {
        audio::WavInfo info{};
        if (input == nullptr || input_size > 0xFFFFFFFFu ||
            !audio::wav_parse(input, static_cast<hcpp::u32>(input_size), info))
            return false;
        tags = info.tags;
        return true;
    }

}  // namespace hype::codec
