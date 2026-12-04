// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only

#include "posant-header.h"

#include "swarm-wire.h"

#include <bit>
#include <cmath>

namespace posant::core {

namespace {

bool samePosition(const std::optional<swarm::core::Vec3>& a,
                  const std::optional<swarm::core::Vec3>& b) {
    if (a.has_value() != b.has_value()) {
        return false;
    }
    return !a || (a->x == b->x && a->y == b->y && a->z == b->z);
}

}  // namespace

bool Header::operator==(const Header& o) const {
    return type == o.type && zone == o.zone && source == o.source && destination == o.destination &&
           seq == o.seq && hops == o.hops && samePosition(position, o.position);
}

std::vector<std::uint8_t> encode(const Header& h) {
    std::vector<std::uint8_t> out;
    swarm::core::WireWriter w(out);
    w.reserve(kHeaderSize);
    w.version(kWireVersion);
    w.u8(static_cast<std::uint8_t>(h.type));
    w.u8(h.zone);
    w.i32(h.source);
    w.i32(h.destination);
    w.u32(h.seq);
    w.u16(h.hops);
    w.boolean(h.position.has_value());
    const swarm::core::Vec3 p = h.position.value_or(swarm::core::Vec3{});
    w.f64(p.x);
    w.f64(p.y);
    w.f64(p.z);
    return out;
}

std::optional<Header> decode(std::span<const std::uint8_t> bytes) {
    swarm::core::WireReader r(bytes);
    if (!r.expectVersion(kWireVersion)) {
        return std::nullopt;
    }
    Header h;
    const std::uint8_t type = r.u8();
    if (type < static_cast<std::uint8_t>(PacketType::Forward) ||
        type > static_cast<std::uint8_t>(PacketType::Hello)) {
        r.fail();
    }
    h.type = static_cast<PacketType>(type);
    h.zone = r.u8();
    if (h.zone > 2) {
        r.fail();
    }
    h.source = r.i32();
    h.destination = r.i32();
    h.seq = r.u32();
    h.hops = r.u16();
    const bool known = r.boolean();
    const std::uint64_t bx = r.u64();
    const std::uint64_t by = r.u64();
    const std::uint64_t bz = r.u64();
    if (!r.atEnd()) {
        return std::nullopt;
    }
    if (!known) {
        // One encoding per header: an unknown position is all-zero bytes.
        if (bx != 0 || by != 0 || bz != 0) {
            return std::nullopt;
        }
        return h;
    }
    const swarm::core::Vec3 p{std::bit_cast<double>(bx), std::bit_cast<double>(by),
                              std::bit_cast<double>(bz)};
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
        return std::nullopt;
    }
    h.position = p;
    return h;
}

}  // namespace posant::core
