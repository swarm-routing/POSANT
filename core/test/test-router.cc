// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// One router's rules ([K07t] §§5.2-5.5), positions through the ports
// (its own, the destination's) and the headers (its neighbours'), then whole
// networks: delivery, a void greedy routing cannot cross, zone closing, link
// failure, determinism and the bounds.

#include "posant-check.h"
#include "posant-net.h"
#include "posant-router.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

using posant::core::Action;
using posant::core::Config;
using posant::core::Header;
using posant::core::NodeAddress;
using posant::core::PacketType;
using posant::core::Router;
using posant::core::Zone;
using posant::test::Net;
using posant::test::TestRng;
using swarm::core::GeoPose;
using swarm::core::Vec3;

namespace {

class FixedNeighbours : public swarm::core::INeighborProvider {
public:
    explicit FixedNeighbours(std::vector<NodeAddress> n) : n_(std::move(n)) {}
    std::vector<NodeAddress> neighbors() const override { return n_; }

private:
    std::vector<NodeAddress> n_;
};

// Node 0 at the origin; 1 east (zone 1 toward 9), 2 north (zone 2),
// 3 west (zone 3); the destination 9 far east, not a neighbour.
std::map<NodeAddress, Vec3> star() {
    return {{0, {0, 0, 0}}, {1, {1, 0, 0}}, {2, {0, 1, 0}}, {3, {-1, 0, 0}}, {9, {10, 0, 0}}};
}

// This node's position (ILocationProvider), or none.
class FixedPose : public swarm::core::ILocationProvider {
public:
    explicit FixedPose(std::optional<Vec3> p) : p_(p) {}
    std::optional<GeoPose> pose() const override {
        return p_ ? std::optional(GeoPose{*p_, std::nullopt}) : std::nullopt;
    }

private:
    std::optional<Vec3> p_;
};

// A location service (ILocationService) that knows the nodes of a map.
class MapService : public swarm::core::ILocationService {
public:
    explicit MapService(std::map<NodeAddress, Vec3> pos) : pos_(std::move(pos)) {}
    std::optional<GeoPose> lookup(NodeAddress n) const override {
        auto it = pos_.find(n);
        return it == pos_.end() ? std::nullopt : std::optional(GeoPose{it->second, std::nullopt});
    }

private:
    std::map<NodeAddress, Vec3> pos_;
};

Header hello(Vec3 p) {
    Header h;
    h.type = PacketType::Hello;
    h.hops = 1;
    h.position = p;
    return h;
}

// The ports of one node of a position map, and its neighbours' Hellos.
struct Place {
    explicit Place(std::map<NodeAddress, Vec3> p, NodeAddress self = 0)
        : pos(std::move(p)), me(pos.at(self)), service(pos) {}
    void teach(Router& r, const swarm::core::INeighborProvider& nb) const {
        for (NodeAddress n : nb.neighbors()) {
            POSANT_CHECK(r.receive(n, hello(pos.at(n)), 0.0).empty());
        }
    }
    std::map<NodeAddress, Vec3> pos;
    FixedPose me;
    MapService service;
};

Header forward(NodeAddress source, NodeAddress dest, std::uint32_t seq) {
    Header h;
    h.type = PacketType::Forward;
    h.source = source;
    h.destination = dest;
    h.seq = seq;
    h.hops = 1;
    return h;
}

}  // namespace

POSANT_TEST(pheromoneStartsByZone) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    r.receive(3, forward(3, 9, 0), 0.0);
    POSANT_CHECK(r.pheromone(9, 1) == 20.0);
    POSANT_CHECK(r.pheromone(9, 2) == 1.0);
    POSANT_CHECK(r.pheromone(9, 3) == 1.0);
}

POSANT_TEST(nextHopFollowsEquationTwo) {
    // p_i = phi_i / sum phi: 20/22, 1/22, 1/22, the previous hop included.
    TestRng rng(7);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    std::map<NodeAddress, int> count;
    const int n = 22000;
    for (int i = 0; i < n; ++i) {
        const auto out = r.receive(3, forward(5, 9, static_cast<std::uint32_t>(i)), 0.0);
        POSANT_CHECK(out.size() == 1);
        if (!out.empty()) {
            ++count[out[0].to];
        }
    }
    POSANT_CHECK(std::abs(count[1] / double(n) - 20.0 / 22.0) < 0.01);
    POSANT_CHECK(std::abs(count[2] / double(n) - 1.0 / 22.0) < 0.01);
    POSANT_CHECK(std::abs(count[3] / double(n) - 1.0 / 22.0) < 0.01);
}

POSANT_TEST(repeatedForwardAntIsDestroyed) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    POSANT_CHECK(r.receive(3, forward(5, 9, 4), 0.0).size() == 1);
    POSANT_CHECK(r.receive(1, forward(5, 9, 4), 0.0).empty());
}

POSANT_TEST(destinationAnswersWithBackwardAnt) {
    TestRng rng(1);
    FixedNeighbours nb({1});
    Place place(star(), 9);
    Router d(9, Config{}, rng, nb, place.me, place.service);
    place.teach(d, nb);
    Header f = forward(0, 9, 11);
    f.zone = 2;
    f.hops = 4;
    const auto out = d.receive(1, f, 0.0);
    POSANT_CHECK(out.size() == 1);
    if (!out.empty()) {
        POSANT_CHECK(out[0].to == 1);
        POSANT_CHECK(out[0].header.type == PacketType::Backward);
        POSANT_CHECK(out[0].header.seq == 11 && out[0].header.zone == 2);
        POSANT_CHECK(out[0].header.hops == 1);
    }
}

POSANT_TEST(backwardAntDepositsEquationThree) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Config c;
    c.weight = {2.0, 1.0, 0.5};
    Place place(star());
    Router r(0, c, rng, nb, place.me, place.service);
    place.teach(r, nb);
    // Make the back route: the forward ant came from 3.
    r.receive(3, forward(5, 9, 1), 0.0);
    Header b = forward(5, 9, 1);
    b.type = PacketType::Backward;
    b.hops = 1;  // from the destination itself: d = 0, counted as 1
    const double before = r.pheromone(9, 1);
    const auto out = r.receive(1, b, 0.0);
    // w1 * 1000 / 1^2 on the link to 1 (zone 1).
    POSANT_CHECK(r.pheromone(9, 1) == before + 2.0 * 1000.0);
    POSANT_CHECK(out.size() == 1 && out[0].to == 3 && out[0].header.hops == 2);
    // Three hops from the destination at B: d = 2, g = 250, zone 2's w = 1.
    r.receive(3, forward(5, 9, 2), 0.0);
    Header b2 = b;
    b2.seq = 2;
    b2.hops = 3;
    const double before2 = r.pheromone(9, 2);
    r.receive(2, b2, 0.0);
    POSANT_CHECK(r.pheromone(9, 2) == before2 + 250.0);
}

// The default weights are [KO07] §4's (1.2, 1, 0.8), not the v0's (1, 1, 1):
// a backward ant from the destination itself (g = 1000) deposits 1200 on a
// zone-1 link and 800 on a zone-3 link.
POSANT_TEST(defaultBackwardWeightsAreTheConferencePapers) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    r.receive(3, forward(5, 9, 1), 0.0);
    r.receive(1, forward(5, 9, 2), 0.0);
    Header b = forward(5, 9, 1);
    b.type = PacketType::Backward;
    b.hops = 1;
    const double zone1 = r.pheromone(9, 1);
    r.receive(1, b, 0.0);
    POSANT_CHECK(std::abs(r.pheromone(9, 1) - (zone1 + 1.2 * 1000.0)) < 1e-9);
    b.seq = 2;
    const double zone3 = r.pheromone(9, 3);
    r.receive(3, b, 0.0);
    POSANT_CHECK(std::abs(r.pheromone(9, 3) - (zone3 + 0.8 * 1000.0)) < 1e-9);
}

POSANT_TEST(evaporationMultipliesByMu) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    r.receive(3, forward(5, 9, 0), 0.0);
    r.tick(0.1);
    POSANT_CHECK(std::abs(r.pheromone(9, 1) - 20.0 * 0.95) < 1e-12);
}

POSANT_TEST(idleDestinationIsForgotten) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    r.receive(3, forward(5, 9, 0), 0.0);
    POSANT_CHECK(r.backRoutingSize() == 1);
    r.tick(4.0);
    POSANT_CHECK(r.pheromone(9, 1) > 0.0);
    r.tick(5.5);
    POSANT_CHECK(r.pheromone(9, 1) == 0.0);
    POSANT_CHECK(r.backRoutingSize() == 0);
}

POSANT_TEST(backRoutingTableIsBounded) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Config c;
    c.backRoutingCapacity = 16;
    Place place(star());
    Router r(0, c, rng, nb, place.me, place.service);
    place.teach(r, nb);
    for (std::uint32_t s = 0; s < 1000; ++s) {
        r.receive(3, forward(5, 9, s), 0.0);
        POSANT_CHECK(r.backRoutingSize() <= 16);
    }
}

POSANT_TEST(sourceQueueIsBounded) {
    TestRng rng(1);
    FixedNeighbours nb({1});
    Config c;
    c.sourceQueue = 3;
    Place place(star());
    Router r(0, c, rng, nb, place.me, place.service);
    place.teach(r, nb);
    POSANT_CHECK(r.sendData(9, 0.0) && r.sendData(9, 0.0) && r.sendData(9, 0.0));
    POSANT_CHECK(!r.sendData(9, 0.0));
    POSANT_CHECK(!r.sendData(0, 0.0));
    POSANT_CHECK(r.queued(9) == 3);
}

namespace {

// A w x h grid, spacing 1, 4-neighbour links.
Net grid(int w, int h, std::uint64_t seed) {
    std::vector<Vec3> pos;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            pos.push_back({double(x), double(y), 0.0});
        }
    }
    Net net(pos, seed);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int i = y * w + x;
            if (x + 1 < w) net.link(i, i + 1);
            if (y + 1 < h) net.link(i, i + w);
        }
    }
    net.start();
    return net;
}

void sendAll(Net& net, NodeAddress s, NodeAddress d, int packets, int steps) {
    for (int k = 0; k < packets; ++k) {
        net.node(s).sendData(d, net.now());
    }
    for (int k = 0; k < steps; ++k) {
        net.step();
    }
}

}  // namespace

POSANT_TEST(deliversAcrossAGrid) {
    Net net = grid(5, 5, 3);
    sendAll(net, 0, 24, 40, 300);
    POSANT_CHECK(net.delivered() == 40);
    POSANT_CHECK(net.node(0).queued(24) == 0);
    // The last packets take short routes (the shortest is 8 hops).
    const auto& h = net.deliveredHops();
    if (h.size() >= 10) {
        double sum = 0;
        for (std::size_t i = h.size() - 10; i < h.size(); ++i)
            sum += h[i];
        POSANT_CHECK(sum / 10.0 <= 12.0);
    }
}

POSANT_TEST(crossesAVoidGreedyRoutingCannot) {
    // S=0 at (0,0) and D=1 at (10,0). S's only zone-1 neighbour, 2, is a dead
    // end. The way round goes north: 0-3-4-5-6-1.
    std::vector<Vec3> pos = {{0, 0, 0}, {10, 0, 0}, {1, 0, 0}, {0, 3, 0},
                             {3, 5, 0}, {7, 5, 0},  {10, 3, 0}};
    Net net(pos, 5);
    net.link(0, 2);
    net.link(0, 3);
    net.link(3, 4);
    net.link(4, 5);
    net.link(5, 6);
    net.link(6, 1);
    net.start();
    sendAll(net, 0, 1, 20, 300);
    POSANT_CHECK(net.delivered() == 20);
}

POSANT_TEST(closesTheLongerZone) {
    // S=0 at (0,0), D=1 at (10,0). Zone 1: 2 at (1,0) starts a 7-hop chain;
    // zone 3: 3 at (-1,0) reaches D in 2 hops (an irregular, long link).
    std::vector<Vec3> pos = {{0, 0, 0}, {10, 0, 0}, {1, 0, 0}, {-1, 0, 0}};
    for (int k = 0; k < 5; ++k) {
        pos.push_back({2.0 + k, 1.0, 0.0});
    }
    Net net(pos, 9);
    net.link(0, 2);
    net.link(2, 4);
    for (int k = 4; k < 8; ++k)
        net.link(k, k + 1);
    net.link(8, 1);
    net.link(0, 3);
    net.link(3, 1);
    net.start();
    // Checked while the source is still sending: once its queue is empty and
    // the trail timeout passes, the destination's state is forgotten.
    sendAll(net, 0, 1, 64, 20);
    POSANT_CHECK(!net.node(0).zoneOpen(1, Zone::One));
    POSANT_CHECK(net.node(0).zoneOpen(1, Zone::Three));
    POSANT_CHECK(net.node(0).converged(1, Zone::Three));
    sendAll(net, 0, 1, 0, 100);
    POSANT_CHECK(net.delivered() == 64);
}

POSANT_TEST(recoversFromALinkFailure) {
    // Two disjoint routes S=0 to D=1: 0-2-3-1 and 0-4-5-1.
    std::vector<Vec3> pos = {{0, 0, 0},   {3, 0, 0},    {1, 0.5, 0},
                             {2, 0.5, 0}, {1, -0.5, 0}, {2, -0.5, 0}};
    Net net(pos, 11);
    net.link(0, 2);
    net.link(2, 3);
    net.link(3, 1);
    net.link(0, 4);
    net.link(4, 5);
    net.link(5, 1);
    net.start();
    sendAll(net, 0, 1, 20, 100);
    POSANT_CHECK(net.delivered() == 20);
    net.cut(2, 3);
    POSANT_CHECK(net.node(2).pheromone(1, 3) == 0.0);
    sendAll(net, 0, 1, 20, 200);
    POSANT_CHECK(net.delivered() >= 39);
    POSANT_CHECK(net.node(0).queued(1) == 0);
}

POSANT_TEST(noRouteWhenTheLastTrailGoes) {
    // [K07t] §5.5: a node left with no trail for D tells every neighbour.
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    r.receive(3, forward(5, 9, 0), 0.0);
    Header no;
    no.type = PacketType::NoRoute;
    no.destination = 9;
    POSANT_CHECK(r.receive(1, no, 0.0).empty());
    POSANT_CHECK(r.receive(2, no, 0.0).empty());
    const auto out = r.receive(3, no, 0.0);
    POSANT_CHECK(out.size() == 3);
    for (const Action& a : out) {
        POSANT_CHECK(a.header.type == PacketType::NoRoute && a.header.destination == 9 &&
                     a.header.source == 0);
    }
}

POSANT_TEST(sourceRestartsWhenItsLastTrailGoes) {
    TestRng rng(1);
    FixedNeighbours nb({1});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    r.sendData(9, 0.0);
    r.tick(0.1);  // initialises and sends an ant
    POSANT_CHECK(r.pheromone(9, 1) > 0.0);
    const auto out = r.linkDown(1, 0.2);
    POSANT_CHECK(out.empty());  // a source restarts instead of answering no-route
    POSANT_CHECK(r.mode() == posant::core::Mode::Broken);
    POSANT_CHECK(r.queued(9) == 1);
    POSANT_CHECK(!r.converged(9, Zone::One));
}

POSANT_TEST(dataSeenTwiceInBrokenModeAnswersNoRoute) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    Header d;
    d.type = PacketType::Data;
    d.source = 5;
    d.destination = 9;
    d.seq = 3;
    d.hops = 1;
    POSANT_CHECK(r.receive(3, d, 0.0).size() == 1);
    // Regular mode: a repeat is still forwarded.
    POSANT_CHECK(r.receive(3, d, 0.0).size() == 1);
    r.linkDown(2, 0.0);
    const auto out = r.receive(1, d, 0.0);
    POSANT_CHECK(out.size() == 3);
    POSANT_CHECK(!out.empty() && out[0].header.type == PacketType::NoRoute);
}

POSANT_TEST(brokenModeEndsAfterTheHold) {
    Net net = grid(3, 3, 1);
    net.cut(0, 1);
    POSANT_CHECK(net.node(0).mode() == posant::core::Mode::Broken);
    net.step();
    POSANT_CHECK(net.node(0).mode() == posant::core::Mode::Regular);
}

POSANT_TEST(sameSeedSameRun) {
    Net a = grid(4, 4, 77);
    Net b = grid(4, 4, 77);
    sendAll(a, 0, 15, 25, 150);
    sendAll(b, 0, 15, 25, 150);
    POSANT_CHECK(a.trace() == b.trace());
    POSANT_CHECK(a.delivered() == 25);
}

POSANT_TEST(threeDimensionalNetworkDelivers) {
    // A 3 x 3 x 3 lattice: the zones are cones (repo choice).
    std::vector<Vec3> pos;
    for (int z = 0; z < 3; ++z)
        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 3; ++x)
                pos.push_back({double(x), double(y), double(z)});
    Net net(pos, 13);
    auto id = [](int x, int y, int z) { return z * 9 + y * 3 + x; };
    for (int z = 0; z < 3; ++z)
        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 3; ++x) {
                if (x < 2) net.link(id(x, y, z), id(x + 1, y, z));
                if (y < 2) net.link(id(x, y, z), id(x, y + 1, z));
                if (z < 2) net.link(id(x, y, z), id(x, y, z + 1));
            }
    net.start();
    sendAll(net, id(0, 0, 0), id(2, 2, 2), 30, 300);
    POSANT_CHECK(net.delivered() == 30);
}

// Positions through the ports (#83): this node's from ILocationProvider, the
// destination's from ILocationService, a neighbour's from its own headers.

POSANT_TEST(zonesThroughThePortsIn2DAnd3D) {
    // 2D: the star. 3D: the destination straight up; 1 within pi/4 of it,
    // 2 level (zone 2), 3 below (zone 3): the zones are cones (repo choice).
    const std::map<NodeAddress, Vec3> flat = star();
    const std::map<NodeAddress, Vec3> tall = {
        {0, {0, 0, 0}}, {1, {0.1, 0, 1}}, {2, {1, 1, 0}}, {3, {0, 0.2, -1}}, {9, {0, 0, 10}}};
    for (const auto& pos : {flat, tall}) {
        TestRng rng(1);
        FixedNeighbours nb({1, 2, 3});
        Place place(pos);
        Router r(0, Config{}, rng, nb, place.me, place.service);
        place.teach(r, nb);
        POSANT_CHECK(r.knownPositions() == 3);
        POSANT_CHECK(r.neighbourPosition(1)->z == pos.at(1).z);
        r.receive(3, forward(3, 9, 0), 0.0);
        POSANT_CHECK(r.pheromone(9, 1) == 20.0);
        POSANT_CHECK(r.pheromone(9, 2) == 1.0);
        POSANT_CHECK(r.pheromone(9, 3) == 1.0);
    }
}

POSANT_TEST(anUnknownPositionCountsAsZoneTwo) {
    // Each of the three positions missing in turn: every neighbour gets nu2.
    for (int missing = 0; missing < 3; ++missing) {
        TestRng rng(1);
        FixedNeighbours nb({1, 2, 3});
        Place place(star());
        FixedPose nowhere(std::nullopt);
        swarm::core::NullLocationService noService;
        Router r(0, Config{}, rng, nb,
                 missing == 0 ? static_cast<const swarm::core::ILocationProvider&>(nowhere)
                              : place.me,
                 missing == 1 ? static_cast<const swarm::core::ILocationService&>(noService)
                              : place.service);
        if (missing != 2) {
            place.teach(r, nb);  // missing == 2: no neighbour heard from
        }
        r.receive(3, forward(3, 9, 0), 0.0);
        POSANT_CHECK(r.pheromone(9, 1) == 1.0);
        POSANT_CHECK(r.pheromone(9, 2) == 1.0);
        POSANT_CHECK(r.pheromone(9, 3) == 1.0);
    }
}

POSANT_TEST(everySentHeaderCarriesThisNodesPosition) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    // A forward ant from 3 carries 3's position; the copy 0 sends carries 0's.
    Header f = forward(5, 9, 0);
    f.position = Vec3{-1, 0, 0};
    const auto out = r.receive(3, f, 0.0);
    POSANT_CHECK(out.size() == 1);
    for (const Action& a : out) {
        POSANT_CHECK(a.header.position.has_value() && a.header.position->x == 0.0 &&
                     a.header.position->y == 0.0);
    }
    // No position known: the header says so.
    FixedPose nowhere(std::nullopt);
    Router lost(0, Config{}, rng, nb, nowhere, place.service);
    const auto out2 = lost.receive(3, forward(5, 9, 0), 0.0);
    POSANT_CHECK(out2.size() == 1 && !out2[0].header.position.has_value());
}

POSANT_TEST(aNeighboursPositionFollowsItsLatestHeader) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    place.teach(r, nb);
    // 3 moves east of 0 (zone 1 for 9) and says so in a data packet.
    Header d;
    d.type = PacketType::Data;
    d.source = 3;
    d.destination = 8;
    d.hops = 1;
    d.position = Vec3{2, 0, 0};
    r.receive(3, d, 0.0);
    POSANT_CHECK(r.neighbourPosition(3)->x == 2.0);
    // A header with no position leaves the last one.
    d.seq = 1;
    d.position.reset();
    r.receive(3, d, 0.0);
    POSANT_CHECK(r.neighbourPosition(3)->x == 2.0);
    r.receive(2, forward(2, 9, 0), 0.0);
    POSANT_CHECK(r.pheromone(9, 3) == 20.0);
}

POSANT_TEST(hellosGoOutOncePerInterval) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Place place(star());
    Router r(0, Config{}, rng, nb, place.me, place.service);
    auto hellos = [](const std::vector<Action>& out) {
        return std::count_if(out.begin(), out.end(), [](const Action& a) {
            return a.header.type == PacketType::Hello && a.header.position.has_value();
        });
    };
    POSANT_CHECK(hellos(r.tick(0.0)) == 3);
    POSANT_CHECK(hellos(r.tick(0.5)) == 0);
    POSANT_CHECK(hellos(r.tick(1.0)) == 3);
    // A node that does not know where it is has nothing to announce.
    FixedPose nowhere(std::nullopt);
    Router lost(0, Config{}, rng, nb, nowhere, place.service);
    POSANT_CHECK(lost.tick(0.0).empty());
}

POSANT_TEST(positionTableIsBounded) {
    TestRng rng(1);
    FixedNeighbours nb({1, 2, 3});
    Config c;
    c.positionCapacity = 2;
    Place place(star());
    Router r(0, c, rng, nb, place.me, place.service);
    place.teach(r, nb);
    POSANT_CHECK(r.knownPositions() == 2);
    POSANT_CHECK(!r.neighbourPosition(3).has_value());
    // A node that is no longer a neighbour is forgotten at the next tick.
    FixedNeighbours one({1});
    Router s(0, Config{}, rng, one, place.me, place.service);
    s.receive(1, hello({1, 0, 0}), 0.0);
    s.receive(7, hello({5, 5, 0}), 0.0);
    POSANT_CHECK(s.knownPositions() == 2);
    s.tick(0.0);
    POSANT_CHECK(s.knownPositions() == 1 && s.neighbourPosition(1).has_value());
}

POSANT_TEST(aNetLearnsPositionsFromHellos) {
    // Before the first interval no node knows a neighbour's position; after
    // it, each knows exactly its neighbours', from the wire.
    std::vector<Vec3> pos = {{0, 0, 0}, {1, 0, 2}, {0, 1, -3}};
    Net net(pos, 1);
    net.link(0, 1);
    net.link(0, 2);
    POSANT_CHECK(net.node(0).knownPositions() == 0);
    net.start();
    POSANT_CHECK(net.node(0).knownPositions() == 2);
    POSANT_CHECK(net.node(0).neighbourPosition(1)->z == 2.0);
    POSANT_CHECK(net.node(0).neighbourPosition(2)->z == -3.0);
    POSANT_CHECK(net.node(1).knownPositions() == 1);
}
