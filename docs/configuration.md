# Configuration

Every parameter of POSANT: its default, its unit, where the default comes
from and how to change it. For someone reproducing a result or tuning a
scenario.

POSANT is **v0 from secondary sources** (AGENTS.md golden rule 11): the
defaults below come from the first author's master's thesis,
[K07t](https://spectrum.library.concordia.ca/id/eprint/975539/), or are repo
choices, except the backward-ant weights, which the ICWMC 2007 paper
[KO07](https://doi.org/10.1109/icwmc.2007.68) gives (§4, eq. 3) and #106
took. The journal version, [KO08](https://doi.org/10.4304/jnw.3.4.31-41), is
not read yet (#24), so no default claims paper fidelity: that claim waits on
the maintainer's review with the papers in hand. Each row names its row in
[`fidelity.md`](fidelity.md), which gives the page, table or equation and the
status.

## How to set a parameter

Every parameter is a field of `posant::core::Config`
([`core/posant-config.h`](../core/posant-config.h)), passed by `const&` to the
`posant::core::Router` constructor, which keeps its own copy ([architecture.md](architecture.md)).
There is no ns-3 module yet (#3), so no ns-3 attribute, CLI flag or
environment variable: a host sets the fields before it builds its routers.

```cpp
posant::core::Config config;          // the defaults below
config.evaporation = 0.90;            // mu
config.initialPheromone = {20.0, 20.0, 1.0};
posant::core::Router router(self, config, rng, neighbours, location, locationService);
```

`core/` checks none of the ranges below; a value outside one is undefined
behaviour of the algorithm, not an error.

## Parameters

| Name | Type | Default | Unit | Range | Source | Set by |
|---|---|---|---|---|---|---|
| `initialPheromone` ([`core/posant-config.h`](../core/posant-config.h)) | `std::array<double, 3>` | `{20.0, 1.0, 1.0}` | none | ν1 ≥ ν2 ≥ ν3 > 0 ([K07t] §5.2) | [K07t] Table 1, p. 42; `fidelity.md` Parameters "(ν1, ν2, ν3)" | `Config` field |
| `weight` ([`core/posant-config.h`](../core/posant-config.h)) | `std::array<double, 3>` | `{1.2, 1.0, 0.8}` | none | [K07t] eq. 4: w1 ≥ 1, w2 = 1, w3 ≤ 1; usable: w3 > 0 (a weight ≤ 0 can drive a trail to ≤ 0, and `Router` never picks such a neighbour again) | [KO07] §4, eq. 3; `fidelity.md` Parameters "(w1, w2, w3)" | `Config` field |
| `evaporation` ([`core/posant-config.h`](../core/posant-config.h)) | `double` | `0.95` | none | 0 < μ < 1 ([K07t] eq. 5) | [K07t] Table 1, p. 42, eq. 5; `fidelity.md` Parameters "μ" | `Config` field |
| `sigmaThreshold` ([`core/posant-config.h`](../core/posant-config.h)) | `double` | `1.0` | hops | > 0 | [K07t] Table 1, p. 42; `fidelity.md` Parameters "t" | `Config` field |
| `window` ([`core/posant-config.h`](../core/posant-config.h)) | `std::size_t` | `50` | packets (backward ants) | ≥ 1 (0 never converges) | [K07t] Table 1, p. 42; `fidelity.md` Parameters "window size" | `Config` field |
| `depositScale` ([`core/posant-config.h`](../core/posant-config.h)) | `double` | `1000.0` | none | > 0; g(d) = `depositScale` / d², d ≥ 1 hop | [K07t] Table 1, p. 42; `fidelity.md` Parameters "g(d)" | `Config` field |
| `antsPerZone` ([`core/posant-config.h`](../core/posant-config.h)) | `int` | `1` | packets (forward ants per zone per tick) | ≥ 1 | [K07t] §5.3, p. 35; `fidelity.md` Parameters "n" | `Config` field |
| `zoneTolerance` ([`core/posant-config.h`](../core/posant-config.h)) | `double` | `2.0` | hops | ≥ 0 | implementation choice: [K07t] §5.4 names c and gives no value; `fidelity.md` Parameters "c" | `Config` field |
| `trailTimeout` ([`core/posant-config.h`](../core/posant-config.h)) | `swarm::core::Time` | `5.0` | s | > 0 | implementation choice: [K07t] p. 33 says "in the order of seconds"; `fidelity.md` Parameters "Trail idle timeout" | `Config` field |
| `brokenHold` ([`core/posant-config.h`](../core/posant-config.h)) | `swarm::core::Time` | `0.05` | s | ≥ 0 | implementation choice: [K07t] pp. 40–41 says "in the order of milliseconds"; `fidelity.md` Parameters "Broken-mode hold" | `Config` field |
| `maxHops` ([`core/posant-config.h`](../core/posant-config.h)) | `std::uint16_t` | `64` | hops | 1–65535 | implementation choice: [K07t] gives no TTL and a stochastic next hop can loop; `fidelity.md` Mechanisms "Hop limit on forward ants and data" | `Config` field |
| `helloInterval` ([`core/posant-config.h`](../core/posant-config.h)) | `swarm::core::Time` | `1.0` | s | > 0 | implementation choice: [K07t] p. 9 has neighbours know each other's positions and gives no beacon period; `fidelity.md` Parameters "Hello interval" | `Config` field |
| `positionCapacity` ([`core/posant-config.h`](../core/posant-config.h)) | `std::size_t` | `256` | neighbours | ≥ 1 | implementation choice: org golden rule 7; `fidelity.md` Parameters "Neighbour position table size" | `Config` field |
| `pheromoneCapacity` ([`core/posant-config.h`](../core/posant-config.h)) | `std::size_t` | `4096` | entries (destination, neighbour) | ≥ 1 | implementation choice: org golden rule 7 keeps bounded structures bounded; `fidelity.md` Parameters "Pheromone table size" | `Config` field |
| `backRoutingCapacity` ([`core/posant-config.h`](../core/posant-config.h)) | `std::size_t` | `1024` | entries | ≥ 1 | implementation choice: org golden rule 7; `fidelity.md` Parameters "BR table and duplicate-history size" | `Config` field |
| `dataHistoryCapacity` ([`core/posant-config.h`](../core/posant-config.h)) | `std::size_t` | `1024` | entries | ≥ 1 | implementation choice: org golden rule 7; `fidelity.md` Parameters "BR table and duplicate-history size" | `Config` field |
| `sourceQueue` ([`core/posant-config.h`](../core/posant-config.h)) | `std::size_t` | `64` | packets | ≥ 1 | implementation choice: org golden rule 7; `fidelity.md` Parameters "Source data queue" | `Config` field |

The tick interval ([K07t] Alg. 1's regular interval) is not a `Config`
field: it is the period of the adapter's timer that calls `Router::tick`,
and gets its row here with the adapter (#3; `fidelity.md` Parameters
"Interval (tick)").

## Changing a default

A new default needs its source: a value from [KO08] or
[KO07](https://doi.org/10.1109/icwmc.2007.68) once #24 has
them (the row's status then becomes `paper`), or a stated repo choice. The
change goes into `core/posant-config.h`, this table and its `fidelity.md`
row in the same PR, with a benchmark run showing its effect (org golden
rule 6) once the ns-3 module and the anchor exist (#3).
