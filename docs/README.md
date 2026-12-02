# Documentation map

Where to find things in `docs/`, for anyone reading, building or changing
POSANT. One directory up: [`README.md`](../README.md) (what this is, its status
and where to install it), [`CONTEXT.md`](../CONTEXT.md) (orientation and the glossary),
[`AGENTS.md`](../AGENTS.md) (build, verify, the rules).

POSANT is **v0 from secondary sources** (AGENTS.md golden rule 11): `core/`
is written from the first author's thesis, not the papers, and claims no
paper fidelity ([fidelity.md](fidelity.md)).

## Understand

| Page | What it answers |
|---|---|
| [architecture.md](architecture.md) | The layers and ports, and which class in which file does what. |
| [configuration.md](configuration.md) | Every parameter: its default, unit and source. |
| [fidelity.md](fidelity.md) | What the sources specify, what `core/` does, and every repo choice and unknown. |
| [references.bib](references.bib) | The works the fidelity sheet relies on, each with its DOI, or its landing page where it has none. |
| [roadmap.md](roadmap.md) | The release ladder and each release's exit criteria. |
| [adr/](adr/README.md) | The decisions, one file each. |

## Build and extend

| Page | What it answers |
|---|---|
| [install.md](install.md) | Building and installing `core/` from source. |
| [development.md](development.md) | Building, testing and linting it; the CI map. |
| [Class documentation](https://swarm-routing.github.io/POSANT/api/) | Every public class, port and function of `core/` (built from [api/](api/mainpage.md)). |
| [rcapa/](rcapa/README.md) | Regressions: root cause, corrective and preventive actions. |
