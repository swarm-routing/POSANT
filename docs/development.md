# Developer guide

`core/` holds POSANT's v0 router, simulator-free C++23 on swarm-core's
`core/` (plain CMake), built from secondary sources (AGENTS.md golden rule
11; [fidelity.md](fidelity.md)). There is no ns-3 module yet: `ns3/` is
planned in #3 and is to be built in an `ns3-dev` container. This guide says
what runs today; each section grows with the code.

## Prerequisites

GNU Make, git, Python 3.11 or newer (the org tooling `make check` fetches),
CMake 3.20 or newer and GCC 13 or Clang 18 for `core/`, and Docker for
`make shell`.

## Get the code

```bash
git clone https://github.com/swarm-routing/POSANT.git
cd POSANT
```

No submodules or sibling checkouts are needed.

## Dependencies

`core/` builds on swarm-core's `core/` at the release `swarm-core.lock`
names. `make core-test` fetches that tag into
`~/.cache/swarm-routing/swarm-core`; with `VCPKG_ROOT` set it takes
swarm-core's vcpkg port instead, as CI (AGENTS.md "How this repository gets
swarm-core"). `make check` fetches swarm-routing/.github's tooling into
`~/.cache/swarm-routing/dotgithub` (the licence-header gate and org-sync).

## Build

`make core-test` configures, builds and tests `core/` with CI's strict
warnings. `make build` says `no ns3/ module yet` until `ns3/` exists; `make
test` runs `core-test`, then says the same.

## Test

`make check` is the gate today: lint, test, licence headers and the
org-sync check, as CI runs them.

```bash
make check
```

## Run

Nothing runs yet.

## Docker and dev containers

`make shell` opens a shell in the `ghcr.io/swarm-routing/ns3-dev` image
with this repository at `/src`. There is no `.devcontainer/`.

## Lint and format

`make lint` (clang-format on any C++ files) and `make format`. Licence
headers: `make headers`, the org's `check-headers` gate.

## CI map

| Workflow | What it checks | Required |
| --- | --- | --- |
| `org-sync.yml` | the org-managed files match the pinned templates | yes (`check / org-sync`) |
| `licence.yml` | SPDX headers and the licence texts | yes (`headers / licence`) |
| `pr-title.yml` | the PR title is a lowercase Conventional Commit | yes (`title / title`) |
| `review-gate.yml` | CodeRabbit has reviewed the PR | yes (`review / coderabbit`) |
| `dco.yml` | an outside contributor signed off | no |
| `scorecard.yml`, `bestpractices-evidence.yml` | OpenSSF Scorecard; best-practices evidence | no |
| `settings-apply.yml`, `epics-changed.yml` | nudge the org's repo-settings and epic lists | no |

The required checks are the ones the `main` ruleset lists (`gh api
repos/swarm-routing/POSANT/rules/branches/main`), applied from
`.github/org-sync.toml` `[settings]`.

## Release

Nothing is released yet. A version is cut as
[CONTRIBUTING "Cutting a release"](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md#cutting-a-release)
says, once a `release.yml` and a ladder in `docs/roadmap.md` exist.

## Troubleshooting

- `make check` fails fetching the org tooling: it needs network access to
  github.com.
