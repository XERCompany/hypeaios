#include "ldac.h"

namespace hype::codec::audio {

    bool ldac_parse_frame_header(const hcpp::u8* data, hcpp::size_t len,
                                 LdacFrameInfo& info) noexcept {
        if (len < 2 || data == nullptr) return false;
        // vendor-specific a2dp payload: first byte carries the frame
        // control bits per the a2dp ldac vendor codec spec facts
        info.sample_rate_index = static_cast<hcpp::u8>((data[0] >> 3) & 3);
        info.channel_config = static_cast<hcpp::u8>(data[1] & 3);
        info.valid = true;
        return true;
    }
}
