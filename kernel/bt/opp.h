#pragma once

#include "hcpp/types.hpp"
#include "kernel/bt/obex.h"

namespace hype::bt {

    // OPP — Object Push Profile: send a file/card/image to a peer
    // (the "share via bluetooth" path) and receive objects pushed to
    // us. Client and server roles over OBEX on L2CAP.
    //
    // OPP service class uuid (128-bit form of the 16-bit short uuid
    // 0x1105 in the bluetooth base uuid) used as the obex TARGET
    // header on connect.
    namespace opp_uuid {
        constexpr hcpp::u8 object_push[16] = {
            0x00, 0x00, 0x11, 0x05, 0x00, 0x00, 0x10, 0x00,
            0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB,
        };
    }

    // client: push one object to a connected peer. transport is the
    // l2cap channel to the peer's opp server. returns true when the
    // peer accepted the object (success/created responses).
    bool opp_push(ObexTransport& t, const char* name_utf8,
                  const char* mime_ascii,
                  const hcpp::u8* body, hcpp::size_t body_len) noexcept;

    // server-side demux entry: feed a received obex packet; fills the
    // object assembly state and answers with the right response code
    // via the transport. returns true when a complete object landed.
    struct OppRxState {
        char name[96];
        hcpp::size_t name_len = 0;
        hcpp::u8 body[4096];
        hcpp::size_t body_len = 0;
        hcpp::u32 declared_len = 0;
        bool complete = false;
    };

    bool opp_server_handle(ObexTransport& t, OppRxState& st,
                           const hcpp::u8* packet, hcpp::size_t len) noexcept;

    void opp_selftest() noexcept;
}
