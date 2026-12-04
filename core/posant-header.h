// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// POSANT's one control and data header (org rule 3): a POD, little-endian,
// with a leading version byte. The fields are the ones [K07t] ch. 5 names
// (type, source, destination, sequence number, path length) plus the source
// zone an ant or data packet left from and the sending hop's position, from
// which a neighbour learns it ([K07t] p. 9); the layout is a repo choice.

#ifndef POSANT_HEADER_H
#define POSANT_HEADER_H

#include "swarm-location.h"
#include "swarm-types.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace posant::core {

/// 2: the sending hop's position and the Hello type (#83).
inline constexpr std::uint8_t kWireVersion = 2;

enum class PacketType : std::uint8_t {
    Forward = 1,   ///< forward ant (FANT)
    Backward = 2,  ///< backward ant (BANT)
    Data = 3,
    NoRoute = 4,  ///< "no route to destination from me" ([K07t] §5.5)
    Hello = 5,    ///< the sender's position only, for its neighbours ([K07t] p. 9)
};

struct Header {
    PacketType type = PacketType::Forward;
    /// The source's zone (0..2) the packet left from.
    std::uint8_t zone = 0;
    swarm::core::NodeAddress source = swarm::core::kInvalidAddress;
    swarm::core::NodeAddress destination = swarm::core::kInvalidAddress;
    std::uint32_t seq = 0;
    /// Hops made on arrival at the receiver: forward ants and data count from
    /// the source, backward ants from the destination.
    std::uint16_t hops = 0;
    /// The position of the hop that sent this copy (rewritten at every hop),
    /// or empty when that node does not know it. Finite coordinates only.
    std::optional<swarm::core::Vec3> position;

    bool operator==(const Header& o) const;
};

/// Bytes on the wire: version, type, zone, source, destination, seq, hops,
/// then a position flag (0 or 1) and x, y, z (f64; all zero when the flag is 0).
inline constexpr std::size_t kHeaderSize = 1 + 1 + 1 + 4 + 4 + 4 + 2 + 1 + 3 * 8;

std::vector<std::uint8_t> encode(const Header& h);
/// The header, or nothing for a wrong version, an unknown type, a zone above
/// 2, a position flag other than 0 or 1, a non-finite coordinate, nonzero
/// coordinate bytes with the flag 0, too few bytes or trailing bytes.
std::optional<Header> decode(std::span<const std::uint8_t> bytes);

}  // namespace posant::core

#endif  // POSANT_HEADER_H
