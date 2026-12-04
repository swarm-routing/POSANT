## v0.1.0 (2026-12-04)
### Release status

v0.1.0 is the first rung of `docs/roadmap.md`: `core/` (MIT OR GPL-2.0-only, with `core/LICENSE`), installable as the CMake package `posant-core` on swarm-core's vcpkg port, and `docs/` (the fidelity sheet and its references), as they stand on `main` at the release commit. It is cut ungated by the maintainer's decision of 2026-12-04 ([#24](https://github.com/swarm-routing/POSANT/issues/24#issuecomment-7413010880)).

- **v0 from secondary sources.** Neither POSANT paper (Kamali & Opatrny, ICWMC 2007, https://doi.org/10.1109/icwmc.2007.68; Journal of Networks 3(4), 2008, https://doi.org/10.4304/jnw.3.4.31-41) has been read. `docs/fidelity.md` and the `core/` built from it follow [K07t], the first author's open master's thesis (Kamali, Concordia University, 2007, https://spectrum.library.concordia.ca/id/eprint/975539/), cross-checked against [CIS19], an open review (https://doi.org/10.5539/cis.v12n1p82).
- **No paper fidelity is claimed.** Every row of the sheet is `secondary: [K07t]` or a `repo choice`; none is `paper`.
- **Not through org golden rule 6's gates**: no fidelity sheet from the papers, no per-PR delivery smoke, no anchor reproducing the papers' own trend; there is no ns-3 module yet.
- **No number from this release counts as a benchmark result.**
- **Rows still waiting on the papers** ([#24](https://github.com/swarm-routing/POSANT/issues/24)), listed at the end of `docs/fidelity.md`: every `secondary: [K07t]` row needs the `paper` basis; and these need a value or a rule from the papers: the backward-ant weights (w1, w2, w3); the route-length tolerance c; the trail idle timeout; the broken-mode hold; a neighbour that appears after trails exist; data before convergence; the d = 0 case; the header layout; how neighbours exchange positions and the Hello interval; whether a paper differs from [K07t] on any row; and the evaluation behind the anchor.


### Feat

- **core**: take positions through swarm-core's location ports (#92)
- **core**: the v0 posant router from the reviewed secondary-source sheet (#44)
- **core**: the empty posant-core skeleton on swarm-core's vcpkg port, with core ci (#40)
