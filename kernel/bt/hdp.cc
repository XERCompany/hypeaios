#include "hdp.h"
#include "kernel/serial.hpp"

// bluetooth hdp (health device profile) — ieee 11073 medical devices.
// spec facts from the published hdp specification: mcap control/data
// channels over l2cap, 11073 protocol data units carry association
// requests and measurement data in the 11073 information model
// (objects: thermometer, pulse oximeter, glucose meter...). v1 scope:
// mcap primitive parse structural core — the 11073 object model is
// a documented depth iteration.

namespace hype::bt {
    bool hdp_parse_mcap(const hcpp::u8* data, hcpp::size_t len,
                        HdpMessage& out) noexcept {
        if (len < 2 || data == nullptr) return false;
        // mcap: opcode byte + parameters — spec facts
        out.opcode = data[0];
        out.valid = out.opcode >= 0x01 && out.opcode <= 0x08;
        out.payload = data + 1;
        out.len = len - 1;
        if (out.opcode == 0x01 && len >= 3) {
            // create mdl request carries mdl id — spec facts
            out.mdl_id = data[1];
        }
        return true;
    }
    bool hdp_selftest() noexcept {
        const hcpp::u8 msg[4] = {0x01, 0x42, 0, 0};
        HdpMessage m;
        const bool ok = hdp_parse_mcap(msg, sizeof msg, m) &&
                        m.valid && m.opcode == 1 && m.mdl_id == 0x42;
        serial::write(ok ? "hdp selftest=ok\r\n" : "hdp selftest=fail\r\n");
        return ok;
    }
}
