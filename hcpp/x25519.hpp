#pragma once

#include "hcpp/types.hpp"

namespace hcpp {

    // X25519 Diffie-Hellman (RFC 7748) — Curve25519 Montgomery ladder.
    // WireGuard key agreement.
    // STATUS: in progress — implementation present but NOT yet passing
    // the RFC 7748 vectors; do not use for real key agreement until
    // the selftest goes green.
    void x25519(u8 out[32], const u8 scalar[32], const u8 point[32]) noexcept;
    // Base-point multiplication: derive a public key from a secret.
    void x25519_base(u8 out[32], const u8 scalar[32]) noexcept;
}
