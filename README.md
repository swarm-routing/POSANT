# POSANT

<!-- org-sync:begin badges -->
| Group | Badges |
| --- | --- |
| Build | [![Built on: ns3-dev](https://img.shields.io/badge/built%20on-ns3--dev%20image-blue?logo=docker)](https://github.com/orgs/swarm-routing/packages/container/package/ns3-dev) |
| Quality | [![Quality Gate Status](https://sonarcloud.io/api/project_badges/measure?project=swarm-routing_POSANT&metric=alert_status)](https://sonarcloud.io/summary/new_code?id=swarm-routing_POSANT) [![Bugs](https://sonarcloud.io/api/project_badges/measure?project=swarm-routing_POSANT&metric=bugs)](https://sonarcloud.io/summary/new_code?id=swarm-routing_POSANT) [![Security Rating](https://sonarcloud.io/api/project_badges/measure?project=swarm-routing_POSANT&metric=security_rating)](https://sonarcloud.io/summary/new_code?id=swarm-routing_POSANT) [![Maintainability Rating](https://sonarcloud.io/api/project_badges/measure?project=swarm-routing_POSANT&metric=sqale_rating)](https://sonarcloud.io/summary/new_code?id=swarm-routing_POSANT) [![CodeRabbit Pull Request Reviews](https://img.shields.io/coderabbit/prs/github/swarm-routing/POSANT?utm_source=oss&utm_medium=github&utm_campaign=swarm-routing%2FPOSANT&labelColor=171717&color=FF570A&link=https%3A%2F%2Fcoderabbit.ai&label=CodeRabbit+Reviews)](https://coderabbit.ai) |
| Release | [![Release](https://img.shields.io/github/v/release/swarm-routing/POSANT?sort=semver&cacheSeconds=1800)](https://github.com/swarm-routing/POSANT/releases) [![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.24834159.svg)](https://doi.org/10.5281/zenodo.24834159) [![Cite](https://img.shields.io/badge/cite-CITATION.cff-blue)](CITATION.cff) [![Licence: GPL-2.0-only, core/ MIT OR GPL-2.0-only](https://img.shields.io/badge/licence-GPL--2.0--only%2C%20core%2F%20MIT%20OR%20GPL--2.0--only-blue)](LICENSING.md) |
| Trust | [![OpenSSF Scorecard](https://api.securityscorecards.dev/projects/github.com/swarm-routing/POSANT/badge)](https://scorecard.dev/viewer/?uri=github.com/swarm-routing/POSANT) [![OpenSSF Best Practices](https://www.bestpractices.dev/projects/17067/badge)](https://www.bestpractices.dev/projects/17067) |
| Stack | [![C++23](https://img.shields.io/badge/C%2B%2B-23-blue?logo=cplusplus)](AGENTS.md) [![Runs on ns-3](https://img.shields.io/badge/runs%20on-ns--3-informational)](https://www.nsnam.org) |
| Community & docs | [![Colony Arena: POSANT](https://img.shields.io/badge/Colony%20Arena-project%20page-orange)](https://swarm-routing.github.io/projects/POSANT/) [![Open RCAPA](https://img.shields.io/github/issues/swarm-routing/POSANT/rcapa?label=open%20RCAPA&color=blue)](https://github.com/swarm-routing/POSANT/blob/main/docs/rcapa/README.md) [![Conventional Commits](https://img.shields.io/badge/Conventional%20Commits-1.0.0-yellow)](https://www.conventionalcommits.org) |
<!-- org-sync:end badges -->

POSANT (position-based ant colony routing) is the reactive ant colony routing algorithm of Kamali & Opatrny ([ICWMC 2007](https://doi.org/10.1109/icwmc.2007.68); [Journal of Networks, 2008](https://doi.org/10.4304/jnw.3.4.31-41)), which steers its ants by the positions of nodes. This repository implements it as a simulator-free `core/` on [swarm-core](https://github.com/swarm-routing/swarm-core), with an ns-3 module to follow. It is for geographic and 3D networks: UAV swarms, FANETs and GPS-equipped outdoor meshes, with directional zoning in 2D and 3D.

## Status

**v0 from secondary sources; released ungated as v0.1.0.** Neither paper is openly available, so the fidelity sheet ([docs/fidelity.md](docs/fidelity.md)) is written from the first author's open master's thesis ([Kamali, Concordia University, 2007](https://spectrum.library.concordia.ca/id/eprint/975539/)) and an open review, by the maintainer's decision on [#24](https://github.com/swarm-routing/POSANT/issues/24#issuecomment-7147106974). It claims no fidelity to the papers, and the rows that wait on them are listed at its end. Its first release, v0.1.0, ships this v0 ungated, by the maintainer's decision of 2026-12-04 on [#24](https://github.com/swarm-routing/POSANT/issues/24#issuecomment-7413010880): no paper fidelity, not through org golden rule 6's gates, and no number from it counts as a benchmark result.

- Works: `core/` holds the v0 router built from the sheet (zones, ants, pheromone, source convergence, regular and broken modes, the versioned header), with positions through swarm-core's location ports and neighbours' positions from POSANT's own headers, in 2D and 3D, with its tests, and installs as the CMake package `posant-core`.
- Not yet: there is no ns-3 adapter (#3) and no benchmark, so no anchor gate (golden rule 6) is cleared.

The release ladder is [docs/roadmap.md](docs/roadmap.md); the plan is #3 and swarm-routing/.github#672.

## Quick start

`core/` alone, on swarm-core at the release `swarm-core.lock` names (fetched into `~/.cache`), with CI's strict warnings:

```bash
git clone https://github.com/swarm-routing/POSANT.git && cd POSANT
make core-test
```

ctest ends with `100% tests passed, 0 tests failed out of 1`: the one ctest case runs every zone, header and router test. Installing `core/` as a package: [docs/install.md](docs/install.md); the other targets: [docs/development.md](docs/development.md).

## How it works

```mermaid
sequenceDiagram
    participant S as Source
    participant R as Relay
    participant D as Destination
    Note over S: no trail for D: pheromone by zone (ν1 ≥ ν2 ≥ ν3)
    S->>R: forward ant, one per zone per tick
    R->>D: forward ant (next hop drawn by pheromone)
    D-->>R: backward ant on the reverse path
    R-->>S: backward ant, deposits pheromone
    Note over S: zone converged (σ < t): send data
    S->>R: data
    R->>D: data
```

A node splits its neighbours into three zones by the angle between the direction to the neighbour and the direction to the destination; in 3D the zones are cones about the destination's direction (a repo choice). A source with no trail starts every link at its zone's initial pheromone, so ants favour the destination's direction, then sends forward ants from each zone. Each hop draws the next by pheromone; the destination answers each forward ant with a backward ant that retraces the path and deposits pheromone by path length, and trails evaporate every tick.

The source keeps a window of each zone's path lengths: once a zone's deviation falls below a threshold it sends data there instead of ants, and closes a zone much longer than another converged one. A broken link puts a node in broken mode. A source with queued data that is left with no trail restarts route establishment and suspends its data; any other node left with no trail tells its neighbours there is no route. In full: [docs/architecture.md](docs/architecture.md).

## Configuration

The parameters a first user changes, fields of `posant::core::Config`:

- `initialPheromone` (default `{20, 1, 1}`): ν1, ν2, ν3, the initial pheromone of zones 1–3; how strongly ants favour the destination's direction.
- `evaporation` (default `0.95` per tick): μ, the pheromone kept each tick.
- `sigmaThreshold` (default `1` hop): t, the deviation under which a zone has converged and gets data.
- `window` (default `50` backward ants): the window σ and α are computed over.

```cpp
posant::core::Config config;
config.evaporation = 0.90;
```

Every parameter, its default and where it comes from: [docs/configuration.md](docs/configuration.md).

## Documentation

| Page | What it answers |
|---|---|
| [docs/README.md](docs/README.md) | The map of every page. |
| [docs/architecture.md](docs/architecture.md) | The layers and ports, each class with its file. |
| [docs/configuration.md](docs/configuration.md) | Every parameter: default, unit, source. |
| [docs/fidelity.md](docs/fidelity.md) | What matches the sources, and every repo choice and unknown. |
| [docs/install.md](docs/install.md) | Building and installing `core/`. |
| [Class documentation](https://swarm-routing.github.io/POSANT/api/) | Every public class, port and function. |
| [Project page](https://swarm-routing.github.io/projects/POSANT/) | The project on the org's site. |

<!-- org-sync:begin develop -->
## Develop

New here? [docs/development.md](docs/development.md) is the developer guide:
the tools to install, how to get the code and its dependencies, how to
build, test, run and lint it, the Docker images, what CI checks and how to
read a red run. How changes are proposed, reviewed and released is the org's
[CONTRIBUTING.md](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md).
Where this repository sits among the org's layers and hosts:
[the org's architecture](https://github.com/swarm-routing/.github/blob/main/docs/architecture.md).
Whether a regression here gets an RCAPA (root cause analysis with corrective
and preventive actions), and how: [docs/rcapa/README.md](docs/rcapa/README.md).
<!-- org-sync:end develop -->

<!-- org-sync:begin citing -->
## Releases & citing

Versions follow [SemVer](https://semver.org) ([CHANGELOG.md](CHANGELOG.md)). Each release is listed under [Releases](https://github.com/swarm-routing/POSANT/releases), built by the org's release workflow and archived on [Zenodo](https://zenodo.org) with its own DOI.

To cite this repository, use the “Cite this repository” button (from [CITATION.cff](CITATION.cff)):

| DOI | resolves to |
|---|---|
| [`10.5281/zenodo.24834159`](https://doi.org/10.5281/zenodo.24834159) | **concept DOI**: always the latest release. This is the badge above, and the right citation when you mean this project. |

Each release also has its own **version DOI**, listed on [its Zenodo record](https://doi.org/10.5281/zenodo.24834159): cite that one when you reproduce a number measured at that release.

Please also cite the work it builds on:

- S. Kamali, J. Opatrny, *A Position Based Ant Colony Routing Algorithm for Mobile Ad-hoc Networks*, Journal of Networks 3(4), 2008, [doi:10.4304/jnw.3.4.31-41](https://doi.org/10.4304/jnw.3.4.31-41). The journal version of POSANT, the primary source this repository implements (swarm-routing/.github#672, decision 18).

What this implementation reproduces from its sources, and every deliberate deviation, is in [docs/fidelity.md](docs/fidelity.md).

Using it in your work? Contributions are welcome, and citing the DOI helps just as much.
<!-- org-sync:end citing -->

## Epics

<!-- epics:begin -->
<!-- Generated by swarm-routing/.github tools/epics/epics.py from the issues labelled `epic`; edit the issues, then re-run it. -->

What is planned and in progress here: the issues labelled [`epic`](https://github.com/swarm-routing/POSANT/issues?q=label%3Aepic). An epic's open sub-issues carry a `priority:*` and a `model:*` label, so a contributor or an AI agent can pick one up ([how issues work](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md#issues)). The whole org's plan: the [roadmap](https://github.com/swarm-routing/.github/blob/main/ROADMAP.md#epics).

| Epic | Status | Sub-issues closed |
|------|--------|-------------------|
| [#37](https://github.com/swarm-routing/POSANT/issues/37) core/: POSANT's simulator-agnostic protocol on swarm-core, from the reviewed fidelity sheet | In progress | 2 / 2 |
| [#3](https://github.com/swarm-routing/POSANT/issues/3) Bootstrap POSANT protocol on swarm-core (DirectionalZoning 2D/3D, fidelity, 3D UAV benchmarks) | Planned | 0 / 2 |

<!-- epics:end -->

## Licence

GPL-2.0-only, with `core/` MIT OR GPL-2.0-only: see [LICENSING.md](LICENSING.md).
