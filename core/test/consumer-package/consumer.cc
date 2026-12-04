// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// The scratch consumer of the installed posant-core package: the headers resolve
// from include/posant-core/ (and swarm-core's location port through them), and
// posant::core links.
#include "posant-header.h"
#include "posant-router.h"
#include "posant-version.h"

#include <cstdio>

int main() {
    posant::core::Header h;
    h.type = posant::core::PacketType::Hello;
    h.position = swarm::core::Vec3{1.0, 2.0, 3.0};
    if (posant::core::decode(posant::core::encode(h)) != h) {
        std::puts("consumer: header roundtrip failed");
        return 1;
    }
    std::printf("consumer: ok (posant-core %.*s)\n",
                static_cast<int>(posant::core::version().size()), posant::core::version().data());
    return 0;
}
