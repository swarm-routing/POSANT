# Architecture

How POSANT is built: its layers, the ports between them, and which class
does what. For someone about to read or change the code. Where it sits in
the org: [the org's architecture](https://github.com/swarm-routing/.github/blob/main/docs/architecture.md).

POSANT is the position-based ant colony routing algorithm of Kamali &
Opatrny ([KO08](https://doi.org/10.4304/jnw.3.4.31-41)). `core/` is **v0
from secondary sources** (AGENTS.md golden rule 11): it is written from the
first author's master's thesis, [K07t](https://spectrum.library.concordia.ca/id/eprint/975539/)
ch. 5, not the papers, and claims no paper fidelity. Every mechanism below
has its row, source and status in [`fidelity.md`](fidelity.md).

## Layers

```mermaid
flowchart TB
    host["host: ns-3 module (not written yet, #3)"] -.-> adapter["adapter: converts headers, runs the tick timer,<br/>executes Actions, owns queues"]
    adapter -->|"receive / linkDown / tick / sendData"| router["core/: posant::core::Router"]
    router -->|"Actions: Send, Deliver"| adapter
    router -->|"IRng, INeighborProvider,<br/>ILocationProvider, ILocationService"| ports["swarm-core ports the adapter implements"]
    router --> sc["swarm-core core/ (vcpkg port): PheromoneTable,<br/>DedupHistory, rouletteSelect, WireWriter / WireReader"]
```

- **`core/`** (`MIT OR GPL-2.0-only`) is the whole algorithm for one node.
  It includes only the C++ standard library, its own files and swarm-core's
  dual-licensed `core/` (golden rules 2 and 10): no simulator header, no
  clock, no random source of its own. Time is an argument of every call,
  randomness comes through `IRng`, neighbours through `INeighborProvider`,
  its own position through `ILocationProvider`, a destination's through
  `ILocationService`, and its neighbours' from their headers.
- **The adapter** does not exist yet (#3). It is to hand the core received
  headers, link failures and a periodic tick, carry out the `Action`s it
  returns, and own timers and queues. Its tick period is the interval of
  [K07t] Alg. 1 (`fidelity.md`, Parameters, "Interval (tick)").
- **swarm-core** comes from its vcpkg port at the release `swarm-core.lock`
  names (AGENTS.md "How this repository gets swarm-core").

### Ports used from swarm-core

| Port or structure | swarm-core file | What POSANT uses it for |
|---|---|---|
| `swarm::core::IRng` | `core/swarm-ports.h` | Every next-hop draw ([K07t] eq. 2), seeded by the host (golden rule 5). |
| `swarm::core::INeighborProvider` | `core/swarm-ports.h` | The node's current neighbours, for zones, trail initialisation and no-route messages. |
| `swarm::core::ILocationProvider` (experimental) | `core/swarm-location.h` | This node's position, `pose()`: for every zone decision, and stamped on every header it sends. |
| `swarm::core::ILocationService` (experimental) | `core/swarm-location.h` | A destination's position, `lookup(dest)`, for every zone decision ([K07t] p. 9; swarm-routing/swarm-core#127, option (b)). |
| `swarm::core::Vec3`, `GeoPose` | `core/swarm-location.h` | Positions (metres, host frame; z = 0 on a 2D host); `zoneOf` takes `Vec3`. |
| `swarm::core::PheromoneTable` | `core/swarm-pheromone-table.h` | The pheromone table, keyed (destination, neighbour), capped by `Config::pheromoneCapacity`. |
| `swarm::core::DedupHistory` | `core/swarm-dedup-history.h` | Data packets seen, for the broken-mode loop guard, capped by `Config::dataHistoryCapacity`. |
| `swarm::core::rouletteSelect` | `core/swarm-selection.h` | The roulette of [K07t] eq. 2 over a zone's or all neighbours' trails. |
| `swarm::core::WireWriter`, `WireReader` | `core/swarm-wire.h` | The bounds-checked little-endian codec of `Header` (golden rule 3). |
| `swarm::core::NodeAddress`, `Time` | `core/swarm-types.h` | Addresses (`std::int32_t`) and time (`double`, seconds). |

Positions come from three places (`fidelity.md`, Mechanisms, "Each node
knows…" and "Neighbours learn each other's positions from messages"):
this node's from `ILocationProvider::pose()`, a destination's from
`ILocationService::lookup()`, and a neighbour's from the `position` field of
the headers that neighbour sends (any header, or a `Hello` each
`Config::helloInterval`). swarm-core gives no neighbour positions on purpose:
a protocol learns them from its own versioned messages (swarm-routing/swarm-core#127,
option (b)). Both location ports are experimental in swarm-core, and POSANT
is their first protocol user besides AntHocNet's kinematics. A position
missing from any of the three makes that neighbour zone 2 (`fidelity.md`,
"A neighbour or destination with no known position").

## Classes and ports

Class documentation: [swarm-routing.github.io/POSANT/api/](https://swarm-routing.github.io/POSANT/api/).

| Class or port | File | What it does | Concept |
|---|---|---|---|
| [`posant::core::Router`](https://swarm-routing.github.io/POSANT/api/classposant_1_1core_1_1Router.html) | [`core/posant-router.h`](../core/posant-router.h), [`.cc`](../core/posant-router.cc) | One node: `sendData` counts one more data packet queued at a source (the core keeps the count, not the packet: the adapter holds the payload and sends it with the next `Data` action for that destination); `receive` handles forward ants, backward ants, data, no-route messages and Hellos, and keeps the sender's position from every header; `linkDown` enters broken mode; `tick` sends the Hellos when due and the source's ants or data, evaporates, drops idle destinations and the positions of nodes no longer neighbours. Holds the pheromone table, the BR table, the per-destination source state (window, open zones, queue) and the mode. | [K07t] ch. 5, Alg. 1 |
| [`posant::core::Action`](https://swarm-routing.github.io/POSANT/api/structposant_1_1core_1_1Action.html) | [`core/posant-router.h`](../core/posant-router.h) | What the adapter does next: `Send` a `Header` to a neighbour, or `Deliver` a data packet to this node. | — |
| `posant::core::Mode` | [`core/posant-router.h`](../core/posant-router.h) | `Regular` or `Broken`; broken lasts `Config::brokenHold` after a link failure. | [K07t] §5.5 |
| [`posant::core::Config`](https://swarm-routing.github.io/POSANT/api/structposant_1_1core_1_1Config.html) | [`core/posant-config.h`](../core/posant-config.h) | Every parameter, with its default; see [configuration.md](configuration.md). | [K07t] Table 1 |
| [`posant::core::zoneOf`](https://swarm-routing.github.io/POSANT/api/posant-zone_8h.html), `Zone` | [`core/posant-zone.h`](../core/posant-zone.h), [`.cc`](../core/posant-zone.cc) | The zone (1, 2 or 3) of a neighbour from the angle between self→neighbour and self→destination (swarm-core's `Vec3`); in 3D the zones are cones (repo choice), with z = 0 the 2D rule. | [K07t] §5.1 |
| [`posant::core::Header`](https://swarm-routing.github.io/POSANT/api/structposant_1_1core_1_1Header.html), `PacketType`, [`encode`, `decode`](https://swarm-routing.github.io/POSANT/api/posant-header_8h.html) | [`core/posant-header.h`](../core/posant-header.h), [`.cc`](../core/posant-header.cc) | The one ant and data header and its codec ([Wire format](#wire-format)). | [K07t] ch. 5 (fields) |
| [`posant::core::version`](https://swarm-routing.github.io/POSANT/api/posant-version_8h.html) | [`core/posant-version.h`](../core/posant-version.h), [`.cc`](../core/posant-version.cc) | The `posant-core` package version it was built as. | — |

The tests are in [`core/test/`](../core/test/): `test-zone.cc`,
`test-header.cc` (roundtrip and malformed input) and `test-router.cc`, run by
`run-core-tests.cc` under ctest. `posant-net.h` is a tiny deterministic
network (fixed positions, explicit links, a seeded `TestRng`, each node's
position through an `ILocationProvider` and a destination's through an oracle
`ILocationService`) that sends every header through `encode` and `decode`, so
neighbours' positions travel on the wire; `Net::start()` runs the first
Hello interval; `consumer-package/` builds a
scratch consumer of the installed `posant-core` package.

## Data flow

One route, from the first data packet at source S to delivery at
destination D through a relay R. Each arrow from `Router` is an `Action`
the adapter carries out.

```mermaid
sequenceDiagram
    participant AS as adapter at S
    participant S as Router S
    participant R as Router R
    participant D as Router D
    AS->>S: sendData(D)
    AS->>S: tick()
    Note over S: no trail for D: initialise ν1, ν2, ν3 by zone
    S->>R: Send Forward (zone i, seq, hops 1), one per open zone
    Note over R: BR table: (S, seq) → previous hop; eq. 2 picks next
    R->>D: Send Forward
    D->>R: Send Backward (same seq, hops 1)
    Note over R: φ_RD += w(zone) · g(d); BR entry consumed
    R->>S: Send Backward
    Note over S: φ_SR += w · g(d); zone i window gets the hop count
    AS->>S: tick() (later)
    Note over S: σ_i < t: zone i converged, sends Data; a converged zone j with α_j > α_i + c closes
    S->>R: Send Data
    R->>D: Send Data
    Note over D: Deliver
```

Every `tick` also multiplies every trail by μ ([K07t] eq. 5) and drops the
trails and BR entries of a destination idle past `Config::trailTimeout`.
On `linkDown(B)` the node enters broken mode and erases B's trails; a node
left with no trail for a destination sends `NoRoute` for that destination
to its neighbours. A receiver erases its trail to the sender for that
destination only (no broken mode, no other destination touched) and, left
with no trail for it, repeats the rule; a source left with none restarts
route establishment ([K07t] §5.5).

## Wire format

One header for every packet: `posant::core::Header`
([`core/posant-header.h`](../core/posant-header.h)), a POD encoded
little-endian through swarm-core's `WireWriter` and `WireReader` (golden
rule 3). `kWireVersion` is `2` (1 had no position, #83); `kHeaderSize` is 42 bytes:

| Field | Bytes | Meaning |
|---|---|---|
| version | 1 | `kWireVersion` |
| type | 1 | `PacketType`: `Forward` 1, `Backward` 2, `Data` 3, `NoRoute` 4, `Hello` 5 |
| zone | 1 | The source's zone (0..2) the packet left from |
| source | 4 | `NodeAddress` |
| destination | 4 | `NodeAddress` |
| seq | 4 | The source's sequence number |
| hops | 2 | Hops made on arrival: forward ants and data from the source, backward ants from the destination |
| position flag | 1 | 1: the sending hop's position follows; 0: it does not know it |
| x, y, z | 3 × 8 | The sending hop's position (f64, metres, host frame), rewritten at each hop; all zero bytes when the flag is 0 |

`decode` returns nothing for a wrong version (version 1 included), an
unknown type, a zone above 2, a position flag other than 0 or 1, a
non-finite coordinate, nonzero coordinate bytes with the flag 0, too few or
trailing bytes. Type (the ant and data kinds), source, destination, seq and
hops are the fields [K07t] ch. 5 names. The zone, the position flag and
coordinates, and the `Hello` type are repo choices: [K07t] p. 9 says that
neighbours know each other's positions, not how they exchange them
(`fidelity.md`, "Neighbours learn each other's positions from messages").
The layout is a repo choice too (`fidelity.md`, "Ant and data headers"); it
waits on the papers (#24).

## Decisions

- [ADR-0001](adr/0001-record-architecture-decisions.md): record architecture
  decisions. No POSANT-specific ADR yet; the v0 basis is the maintainer's
  decision on #24, recorded in [`fidelity.md`](fidelity.md) and AGENTS.md
  golden rule 11.
