# Install POSANT

POSANT's first release is [v0.1.0](https://github.com/swarm-routing/POSANT/releases/tag/v0.1.0) (2026-12-04, Zenodo [10.5281/zenodo.24834160](https://doi.org/10.5281/zenodo.24834160)), a v0 from secondary sources released ungated ([README](../README.md)). What it ships is `core/`, the simulator-free C++ library: from its vcpkg port `posant-core`, or built from source with CMake. There is no ns-3 module yet.

## Supported platforms

| Part | Platform | Compiler, C++ standard | CMake | Simulator |
|------|----------|------------------------|-------|-----------|
| `core/` | Linux x64 (Ubuntu 24.04, as CI) | GCC 13 / Clang 18, C++23 | 3.20 or newer | none |
| ns-3 module | not built yet (#3) | | | |

`core/` depends on [swarm-core](https://github.com/swarm-routing/swarm-core)'s `core/` (the imported target `swarm::core`), pinned in `vcpkg.json` and `swarm-core.lock`.

## Linux through vcpkg (manifest mode)

POSANT's vcpkg port, `posant-core`, is in [swarm-routing/vcpkg-registry](https://github.com/swarm-routing/vcpkg-registry) (`ports/posant-core/`, from v0.1.0 on; [swarm-routing/vcpkg-registry#131](https://github.com/swarm-routing/vcpkg-registry/pull/131)). Name that registry in your `vcpkg-configuration.json` for the `posant-core` and `swarm-core` packages (the registry's README shows the block), declare `posant-core` in your `vcpkg.json`, and `find_package(posant-core CONFIG REQUIRED)` gives `posant::core`. To build from source instead, use CMake, below.

## From source with CMake

`core/` is a CMake package: `find_package(posant-core CONFIG REQUIRED)` gives the imported static library `posant::core`, which links `swarm::core`. Both CMake commands below ran for this guide (GCC 13.3, CMake 3.28) and CI runs similar steps (`.github/workflows/core.yml`, job `core-test`): it takes swarm-core from its vcpkg port through the vcpkg toolchain, not from the source install below.

First install swarm-core (the tag `swarm-core.lock` names, `v2.3.0` today) to a prefix; its `core/` has `SWARM_CORE_INSTALL`:

```bash
export PREFIX="$HOME/posant-prefix"
git clone --branch v2.3.0 --depth 1 https://github.com/swarm-routing/swarm-core.git
# the tag must still name the commit swarm-core.lock pins (SWARM_CORE_COMMIT)
test "$(git -C swarm-core rev-parse HEAD)" = da601f31f88c42574b65530b8e6f8fed1f546351 &&
  cmake -S swarm-core/core -B swarm-core/build -DCMAKE_BUILD_TYPE=Release -DSWARM_CORE_TESTS=OFF -DSWARM_CORE_INSTALL=ON &&
  cmake --build swarm-core/build -j &&
  cmake --install swarm-core/build --prefix "$PREFIX"
```

Then build and install POSANT's `core/` against it:

```bash
git clone https://github.com/swarm-routing/POSANT.git
cmake -S POSANT/core -B POSANT/build/pkg -DCMAKE_BUILD_TYPE=Release \
  -DPOSANT_CORE_INSTALL=ON -DPOSANT_CORE_TESTS=OFF -DCMAKE_PREFIX_PATH="$PREFIX"
cmake --build POSANT/build/pkg -j
cmake --install POSANT/build/pkg --prefix "$PREFIX"
```

The install holds `lib/libposant_core.a`, the headers under `include/posant-core/` and the package under `lib/cmake/posant-core/`. Use it from your project:

```cmake
cmake_minimum_required(VERSION 3.20)
project(my-simulation CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(posant-core CONFIG REQUIRED)
add_executable(my-simulation main.cc)
target_link_libraries(my-simulation PRIVATE posant::core)
```

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$PREFIX"
cmake --build build
```

The repository's own scratch consumer, `core/test/consumer-package`, does this and prints the version. With the install above it prints `consumer: ok (posant-core 0.0.0)`:

```bash
cmake -S POSANT/core/test/consumer-package -B POSANT/build/consumer -DCMAKE_PREFIX_PATH="$PREFIX"
cmake --build POSANT/build/consumer && POSANT/build/consumer/consumer
```

## Build and test from a checkout

For development, `make core-test` fetches swarm-core at `swarm-core.lock`'s tag into `~/.cache/swarm-routing/swarm-core`, builds `core/` with strict warnings as errors and runs ctest (`1/1 posant-core Passed` today). With a vcpkg checkout, `make core-test VCPKG_ROOT=/path/to/vcpkg` takes swarm-core from its vcpkg port, as CI does (not run in this guide: the sandbox it was written in had no vcpkg).

## ns-3

No ns-3 module exists yet; it is planned in #3. This section gets one subsection per supported ns-3 release once it does.

## OMNeT++

Not supported yet: swarm-adapter-omnet adds it. This section gets one subsection per OMNeT++ release once a release of this repository supports it.

## Known simulator bugs

<!-- org-sync:begin known-bugs -->
<!-- Generated from swarm-routing/sim-tools docs/ns3-bugs.md by swarm-routing/.github
     cmd/ns3-bugs (swarm-routing/.github#884); never edit by hand: a change goes to the register. -->
Upstream ns-3 defects our repositories meet, from the org's [ns-3 bug register](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-bugs.md).
Each ID links its RCAPA (the reproduction, the root cause, the upstream report).

| ID | What breaks | ns-3 versions | Status | Our fix or workaround |
|----|-------------|---------------|--------|-----------------------|
| [NS3-001](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-icmp-livelock.md) | AODV livelocks in a zero-time ICMP "net unreachable" storm | 3.49 and ns-3-dev `master` `8ec9b4a1` (run); not 3.48 | open upstream; reported, fix proposed (not ours); worked around | AODV-family arms on `ns3-dev:3.48` (AntHocNet CI) until the harness guard reaches them: `routing-bench` wraps the `aodv` arm in a guard ([swarm-routing/sim-tools#322](https://github.com/swarm-routing/sim-tools/pull/322)) applying [nsnam/ns-3-dev!3101](https://gitlab.com/nsnam/ns-3-dev/-/merge_requests/3101)'s rules (maintainer decision 2026-11-23, swarm-routing/sim-tools#238); strict XFAIL `3.49 sparse-aodv` in swarm-routing/sim-containers `test/known-failures.txt`; the patch `ns3/patches/NS3-001/` ([nsnam/ns-3-dev!3101](https://gitlab.com/nsnam/ns-3-dev/-/merge_requests/3101) at `d3fbcacb`; `apply.sh` applies it only to a source with the bug, [swarm-routing/sim-tools#378](https://github.com/swarm-routing/sim-tools/issues/378)), which the vcpkg `ns3` port applies by the same rule (maintainer decision 2026-11-25, [swarm-routing/vcpkg-registry#81](https://github.com/swarm-routing/vcpkg-registry/pull/81); its own copy until it takes the released asset, [swarm-routing/sim-tools#380](https://github.com/swarm-routing/sim-tools/issues/380)) |
| [NS3-002](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-socket-map-heap-order.md) | AODV and DSDV order per-interface sockets by heap address | 3.42, 3.48, 3.49 and ns-3-dev `master` `8ec9b4a1`, `a150de8f` (run); 3.42, 3.48, 3.49 (read) | open upstream; reported; worked around | `--isolateArms` (default since v1.1.0); AntHocNet: its own maps ordered, stock `aodv` in its own process, the order gate on `anthocnet` rows only |
| [NS3-003](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-dsdv-null-route.md) | DSDV sends on a route with a null output device (assert, or a silent SIGSEGV when optimized) | 3.36–3.48 and ns-3-dev 2026-08 (run); 3.49 (read) | open upstream; reported, fix proposed; worked around | AntHocNet's `isl-grid` refuses `dsdv` on multi-interface topologies, checked by its satellite arm smoke |
| [NS3-004](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-hello-restart.md) | AODV never restarts its hello timer when an interface comes back up (a restarted node sends no HELLO for the rest of the run) | 3.49 and ns-3-dev `master` `8a06b457` (run); 3.49, `master` (read) | open upstream; draft ready | none: `--failures` is opt-in; `ns3/routing-bench/README.md` "Scripted failures" names the limit ([swarm-routing/sim-tools#361](https://github.com/swarm-routing/sim-tools/pull/361), open) |
| [NS3-005](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-lifetime-overflow.md) | AODV route lifetime overflows int64 when an interface comes up after t=0 (`GetMaximumSimulationTime() + Now()`: UBSan aborts; undefined behaviour otherwise) | 3.49 and ns-3-dev `master` `d07400ba` (run); 3.7–3.49, `master` (read) | open upstream; reported; patch kept here and in the patched images | the patch `ns3/patches/NS3-005/` (`apply.sh` applies it only to a source with the bug), applied in swarm-routing/sim-containers `ns3-dev:3.49-{debug,sanitized}-patched-5c58dfa` (publish run 45712453689, the patch at sim-tools `1b36c739`); `--failures` AODV restarts ([swarm-routing/sim-tools#361](https://github.com/swarm-routing/sim-tools/pull/361)) abort on sanitized stock builds: the suite leaves them out where the source has the bug and runs them on the patched sanitized image (`ns3.yml` `failures-patched`) |
| [NS3-006](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-wifi-energy-early-off.md) | WifiRadioEnergyModel switches itself OFF before its BasicEnergySource depletes (the battery stops draining; the PHY never turns off) | 3.49 (run, read) | upstream not checked; worked around | `routing-bench --energySource` drains its `BasicEnergySource` with its own device energy model, never `WifiRadioEnergyModel` ([swarm-routing/sim-tools#482](https://github.com/swarm-routing/sim-tools/pull/482)) |
| [NS3-007](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-wifi-off-mid-tx.md) | `WifiPhy::SetOffMode` during a no-ack (broadcast) transmission: the frame exchange's end-of-TX lambda dereferences a null MPDU | 3.49 (run, read) | upstream not checked; worked around | `routing-bench --energySource` turns a depleted radio off only outside a transmission ([swarm-routing/sim-tools#482](https://github.com/swarm-routing/sim-tools/pull/482)) |
| [NS3-008](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-icmp-flood.md) | No-route ICMP errors flood route discoveries under AODV: a relay's no-route drop of another host's data gets an RFC 1812 net unreachable on top of AODV's RERR, each needing a route back to the source (26 pp PDR, 3.4× NRL on a near-static cell) | 3.49 (run, read); not 3.48 (run); ns-3-dev `master` not checked | upstream not checked; draft in progress; worked around | `routing-bench`'s `aodv` arm vetoes every no-route ICMP error (`IcmpNoRouteMode::VetoAll`, named on `##CONFIG##` as `routing-bench::aodv::IcmpNoRoute=veto-all`; ns-3.48 and earlier unchanged); RFC 3561 6.11 (AODV reports by RERR); maintainer decision 2026-12-10 on [swarm-routing/sim-tools#510](https://github.com/swarm-routing/sim-tools/issues/510) |
| [NS3-009](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-queued-source.md) | AODV and DSDV rewrite a queued packet's source address when its route is found: on a node with several interfaces UDP loses the packet and TCP never connects when checksums are on, and FlowMonitor never counts the delivery | 3.42, 3.48, 3.49 and `master` `da109f02` (run); 3.19, 3.36, 3.42, 3.48, 3.49 and `master` `da109f02` (read); not 3.10 (read) | open upstream; worked around | `isl-grid` and `leo-walker` report the skipped deliveries to FlowMonitor (`CountRewrittenSources`); `routing-compare`'s nodes have one interface |
| [NS3-010](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-reply-seqno.md) | AODV's destination raises its sequence number only for a request exactly one ahead: suspected refused replies, which cannot occur in stock `aodv` | 3.49 and `master` `da109f02` (run); 3.42, 3.48, 3.49 and the same `master` (read) | **not a bug**: no request is ever ahead (0 of 26,495 on 3.49, 0 of 26,524 on `master`); RFC 3561 6.1 and 6.6.1 contradict each other, ns-3 follows 6.6.1 | none needed |
| [NS3-011](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-stale-route.md) | AODV does not raise a lost destination's sequence number when a route breaks (RFC 3561 6.11, step 1), so a node can accept a stale route and a loop can close | 3.49 and `master` `da109f02` (run); 3.20, 3.30, 3.42, 3.48, 3.49 and the same `master` (read) | open upstream | none; step 1 gives the `aodv` arm about 4 points more PDR at less than half the routing load (20 seeds, two cells) |
| [NS3-012](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-bound-queue.md) | AODV stops sending the packets queued for a destination at the first one bound to another interface than the route's; those behind it wait for the next route discovery or are lost | 3.49 and `master` `da109f02` (run); since 3.8 (`git tag --contains`) | open upstream | none needed: `routing-compare`'s nodes have one interface |

Fixed upstream, but present in an older ns-3 release you may still pin:

| What breaks | ns-3 versions | Fixed in | Our fix or workaround |
|-------------|---------------|----------|-----------------------|
| 802.11b HR/DSSS (5.5, 11 Mb/s) frames dropped as an unsupported modulation: `GetModulationClassForStandard(WIFI_STANDARD_80211b)` returns `WIFI_MOD_CLASS_DSSS`, and since 3.41 `WifiPhy::StartReceivePreamble` refuses any class above it | 3.42 (run); 3.41, 3.42 (read); not 3.40 or earlier (no gate, read) | 3.43 (`da9fcebe`) | strict XFAIL `3.41`/`3.42` `dsdv-manet`, `dense-{aodv,olsr,dsdv}` (`no-packets-delivered`) in swarm-routing/sim-containers `test/known-failures.txt` ([swarm-routing/sim-containers#250](https://github.com/swarm-routing/sim-containers/pull/250)); [swarm-routing/AntHocNet#923](https://github.com/swarm-routing/AntHocNet/issues/923) to check for 802.11b above 2 Mb/s on 3.42 |
| Four wifi unit suites (`wifi-txop`, `wifi-mlo`, `wifi-gcr`, `wifi-emlsr-basic-exchanges`) fail when `test-runner` is built without the `test` module: the tests match frames by packet UID, which needs packet metadata on, and 3.48 turns it on only through `src/test`'s `ns3tcp` suites (a test bug; `wifi-txop` then reads past its frame list) | 3.48 (run) | 3.49 (the tests use the MPDU's own UID) | strict XFAIL `3.48 unit:<suite>` in swarm-routing/sim-containers `test/known-failures.txt` |
<!-- org-sync:end known-bugs -->

## Troubleshooting

- **`Could not find a package configuration file provided by "swarm-core"`** when configuring `core/`: swarm-core is not installed where CMake looks. Install it as above and pass `-DCMAKE_PREFIX_PATH="$PREFIX"`, or configure with `-DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"` to take it from its vcpkg port, or `-DSWARM_CORE_DIR=<swarm-core>/core` for a checkout (development only).
- **`POSANT_CORE_INSTALL needs swarm-core from its package, not SWARM_CORE_DIR`**: the install rules link an installed swarm-core. Do not set `SWARM_CORE_DIR` with `-DPOSANT_CORE_INSTALL=ON`, or add `-DPOSANT_CORE_SWARM_CORE_FROM_PACKAGE=ON`.
- **`Could not find a package configuration file provided by "posant-core"`** in your project: the install prefix is not on `CMAKE_PREFIX_PATH`, or the install step was skipped (configure `core/` with `-DPOSANT_CORE_INSTALL=ON`).
- **The package version is not accepted**: before 1.0 a `0.y` release satisfies a request for `0.y` only, for `posant-core` and for the `swarm-core` it was built against.
- **A compile error about the C++ standard**: `core/` builds as C++23 (`CMAKE_CXX_STANDARD 23`); use GCC 13 or Clang 18 or newer.
- **`vcpkg install` cannot find `posant-core`**: your `vcpkg-configuration.json` does not name swarm-routing/vcpkg-registry for `posant-core` and `swarm-core`, or its `baseline` is a registry commit from before the port landed (see above).
