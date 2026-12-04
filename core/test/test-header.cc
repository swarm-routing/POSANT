// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// The wire header (org rule 3): roundtrip, rejections, and deterministic
// fuzzes (random bytes, and mutated valid headers).

#include "posant-check.h"
#include "posant-header.h"
#include "posant-net.h"

#include <cstdint>
#include <limits>
#include <vector>

using posant::core::decode;
using posant::core::encode;
using posant::core::Header;
using posant::core::kHeaderSize;
using posant::core::kWireVersion;
using posant::core::PacketType;

POSANT_TEST(headerRoundtrip) {
    for (auto type : {PacketType::Forward, PacketType::Backward, PacketType::Data,
                      PacketType::NoRoute, PacketType::Hello}) {
        Header h;
        h.type = type;
        h.zone = 2;
        h.source = -7;
        h.destination = 123456;
        h.seq = 0xDEADBEEFu;
        h.hops = 65535;
        const auto bytes = encode(h);
        POSANT_CHECK(bytes.size() == kHeaderSize);
        POSANT_CHECK(bytes[0] == kWireVersion);
        const auto back = decode(bytes);
        POSANT_CHECK(back.has_value() && *back == h);
    }
}

POSANT_TEST(headerIsLittleEndian) {
    Header h;
    h.seq = 0x01020304u;
    const auto b = encode(h);
    POSANT_CHECK(b[11] == 0x04 && b[12] == 0x03 && b[13] == 0x02 && b[14] == 0x01);
}

POSANT_TEST(headerRejectsBadInput) {
    Header h;
    auto good = encode(h);
    auto wrongVersion = good;
    wrongVersion[0] = kWireVersion + 1;
    POSANT_CHECK(!decode(wrongVersion));
    auto badType = good;
    badType[1] = 9;
    POSANT_CHECK(!decode(badType));
    auto zeroType = good;
    zeroType[1] = 0;
    POSANT_CHECK(!decode(zeroType));
    auto badZone = good;
    badZone[2] = 3;
    POSANT_CHECK(!decode(badZone));
    auto trailing = good;
    trailing.push_back(0);
    POSANT_CHECK(!decode(trailing));
    for (std::size_t n = 0; n < good.size(); ++n) {
        POSANT_CHECK(!decode(std::span<const std::uint8_t>(good.data(), n)));
    }
}

POSANT_TEST(headerFuzzNeverMisreads) {
    // Random bytes either fail to decode or decode to a header that encodes
    // back to exactly those bytes.
    posant::test::TestRng rng(42);
    for (int i = 0; i < 20000; ++i) {
        const int len = rng.uniformInt(static_cast<int>(kHeaderSize) + 3);
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(len));
        for (auto& b : bytes) {
            b = static_cast<std::uint8_t>(rng.uniformInt(256));
        }
        if (len > 0 && rng.uniformInt(2) == 0) {
            bytes[0] = kWireVersion;
        }
        const auto h = decode(bytes);
        if (h) {
            POSANT_CHECK(encode(*h) == bytes);
        }
    }
}

POSANT_TEST(headerCarriesThePosition) {
    Header h;
    h.type = PacketType::Hello;
    h.source = 4;
    h.position = swarm::core::Vec3{-1.5, 2.25, 1e9};
    const auto bytes = encode(h);
    POSANT_CHECK(bytes.size() == kHeaderSize);
    POSANT_CHECK(bytes[17] == 1);
    const auto back = decode(bytes);
    POSANT_CHECK(back.has_value() && *back == h);
    POSANT_CHECK(back && back->position && back->position->z == 1e9);
    // Unknown: flag 0 and zero coordinates.
    h.position.reset();
    const auto none = encode(h);
    POSANT_CHECK(none[17] == 0);
    for (std::size_t i = 18; i < none.size(); ++i) {
        POSANT_CHECK(none[i] == 0);
    }
    POSANT_CHECK(decode(none) == h);
    // A header with and one without a position differ.
    Header a = h;
    a.position = swarm::core::Vec3{};
    POSANT_CHECK(!(a == h));
}

POSANT_TEST(headerRejectsBadPositions) {
    Header h;
    h.position = swarm::core::Vec3{1, 2, 3};
    const auto good = encode(h);
    auto badFlag = good;
    badFlag[17] = 2;
    POSANT_CHECK(!decode(badFlag));
    Header n;
    const auto none = encode(n);
    auto stray = none;
    stray[20] = 1;  // flag 0 but a nonzero coordinate byte
    POSANT_CHECK(!decode(stray));
    for (double bad :
         {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
        Header b;
        b.position = swarm::core::Vec3{0, bad, 0};
        POSANT_CHECK(!decode(encode(b)));
    }
    auto version1 = good;
    version1[0] = 1;  // the v1 layout is gone
    POSANT_CHECK(!decode(version1));
}

POSANT_TEST(headerMutationFuzzNeverMisreads) {
    // Valid headers with random bytes overwritten: each either fails or
    // decodes to a header that encodes back to exactly those bytes.
    posant::test::TestRng rng(43);
    int decoded = 0;
    for (int i = 0; i < 20000; ++i) {
        Header h;
        h.type = static_cast<PacketType>(1 + rng.uniformInt(5));
        h.zone = static_cast<std::uint8_t>(rng.uniformInt(3));
        h.source = rng.uniformInt(1000) - 500;
        h.destination = rng.uniformInt(1000);
        h.seq = static_cast<std::uint32_t>(rng.uniformInt(1 << 30));
        h.hops = static_cast<std::uint16_t>(rng.uniformInt(65536));
        if (rng.uniformInt(2) == 0) {
            h.position = swarm::core::Vec3{rng.uniform() * 1000 - 500, rng.uniform() * 1000,
                                           rng.uniform() * 100};
        }
        auto bytes = encode(h);
        POSANT_CHECK(decode(bytes) == h);
        const int flips = 1 + rng.uniformInt(3);
        for (int k = 0; k < flips; ++k) {
            bytes[static_cast<std::size_t>(rng.uniformInt(static_cast<int>(bytes.size())))] =
                static_cast<std::uint8_t>(rng.uniformInt(256));
        }
        const auto m = decode(bytes);
        if (m) {
            ++decoded;
            POSANT_CHECK(encode(*m) == bytes);
        }
    }
    POSANT_CHECK(decoded > 1000);  // the mutations reach the decoder's accept paths
}
