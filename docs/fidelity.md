# POSANT: fidelity sheet

What the sources specify, what this implementation does, and where they
differ. Every row cites its source (`[KEY] §x`, `Fig. N`, `eq. N`, `p. N`),
or says `repo choice: <reason>`, or `unknown`. Checked by
`swarm-routing/.github` `tools/fidelity/fidelity.py check`.

> **v0 from secondary sources.** This sheet, and the `core/` built from it,
> follow the maintainer's decision of 2026-11-24 on
> [#24](https://github.com/swarm-routing/POSANT/issues/24#issuecomment-7147106974)
> (recorded org-wide on swarm-routing/.github#881): a protocol whose papers are
> not openly available is built first from public sources. The sheet was
> written from the first author's open master's thesis [K07t], whose ch. 5
> specifies POSANT and cites the conference paper as its own [19], cross-checked
> against the open review [CIS19] §2.3.1. It has since been checked row by row
> against the conference paper [KO07] (#102): where [KO07] states a row, the
> row's basis is `paper: [KO07]`. The journal paper [KO08], the intended
> primary, is still not read, so **no row claims fidelity to [KO08]**, and the
> maintainer's own review still gates the anchor and any claim of paper
> fidelity (golden rule 11). The anchor gate (org golden rule 6) stays open.
> v0.1.0 releases the v0 ungated, with notes that say so (maintainer decision
> of 2026-12-04 on
> [#24](https://github.com/swarm-routing/POSANT/issues/24#issuecomment-7413010880)).

Every row's **Status** names its basis: `paper: [KO07]` (read in the
conference paper; [KO08] not yet), `secondary: [KEY]` (read in an open source
only), or `repo choice`. A row [KO07] does not settle says so and waits on
[KO08]. Locators for [KO07] are its section, equation, figure and table
numbers, in arabic numerals (its §II–§IV and Table I are written §2–§4 and
Table 1 here); it prints no page numbers. Its equations 1–4 are [K07t]'s
2–5: eq. 1 the next hop, eq. 2 the backward-ant update, eq. 3 the weight ω,
eq. 4 evaporation, whose factor it calls α where this sheet says μ.
Locators for [K07t] are its printed page numbers (the PDF page is the
printed page + 12) and its section, equation, figure and algorithm numbers.
The thesis PDF is a scan with no text layer; every value below was read from
the page image.

## Sources

<!-- fidelity:sources:begin -->
| Key | Citation | Link |
|---|---|---|
| CIS19 | Habboush, *Ant Colony Optimization (ACO) Based MANET Routing Protocols: A Comprehensive Review*, Computer and Information Science 12(1), 2019, p. 82 | <https://doi.org/10.5539/cis.v12n1p82> |
| K07t | Kamali, *Position based ant colony optimization routing in mobile ad hoc networks*, Master's thesis, Concordia University, 2007 | <https://spectrum.library.concordia.ca/id/eprint/975539/> |
| KO07 | Kamali & Opatrny, *POSANT: A Position Based Ant Colony Routing Algorithm for Mobile Ad-hoc Networks*, 2007 Third International Conference on Wireless and Mobile Communications (ICWMC'07), 2007, pp. 21–21 | <https://doi.org/10.1109/icwmc.2007.68> |
| KO08 | Kamali & Opatrny, *A Position Based Ant Colony Routing Algorithm for Mobile Ad-hoc Networks*, Journal of Networks 3(4), 2008 | <https://doi.org/10.4304/jnw.3.4.31-41> |
<!-- fidelity:sources:end -->

The entries live in [`references.bib`](references.bib); the table is
generated from it (`fidelity.py bib sources`).

## Which version of POSANT

- **The thesis**, [K07t] ch. 5 (pp. 31–52): the algorithm, its parameters
  (Table 1) and its evaluation against AntNet, AntHocNet and GPSR. This sheet
  is written from it.
- **The conference paper**, [KO07]: read in full (#102). It agrees with
  [K07t] on every mechanism; it gives (w1, w2, w3) = (1.2, 1, 0.8), which
  [K07t] leaves open, and evaluates on transmission ranges of [25, 35] units
  per direction, where [K07t] uses [50, 70]. Where the two differ this sheet
  follows [KO07], the published version.
- **The journal paper**, [KO08]: the intended primary (swarm-routing/.github#672,
  decision 18), still not read (#24). Every row waits on it for its final
  basis, and any place where it differs from [KO07] gets a deviation and a
  stated choice of version.
- **The review**, [CIS19] §2.3.1: an independent summary. It agrees with
  [K07t] on the three zones, the forward and backward ants (FANT/BANT), the
  pheromone and back-routing (BR) tables, the stochastic next hop and the
  regular and broken modes; it adds nothing [K07t] does not state.

## Mechanisms

| Mechanism | Source | Implementation | Status |
|---|---|---|---|
| Each node knows its own position, its neighbours' positions and the destination's position | [K07t] p. 9; [CIS19] §2.3.1; [KO07] §2 | Its own from swarm-core's `ILocationProvider::pose()`; the destination's from swarm-core's `ILocationService::lookup()` (swarm-routing/swarm-core#127, option (b)); each neighbour's from that neighbour's own headers (next row). `core/` never reads a position from a simulator (AGENTS.md rule 10) | as written; paper: [KO07]; [K07t] agrees |
| Neighbours learn each other's positions from messages | [K07t] p. 9 | Every header carries the position of the hop that sends it (`Header::position`, rewritten at each hop; empty when that node does not know it); a `Hello` header, sent to every neighbour each `Config::helloInterval`, carries it when there is nothing else to send. The receiver keeps the latest position per current neighbour (bounded, `Config::positionCapacity`; a node no longer a neighbour is dropped each tick). The message, its period and the header field are repo choices: [K07t] p. 9 states the knowledge, not how it is exchanged | secondary: [K07t]; [KO07] is silent: waits on [KO08] (#102) |
| Reactive: a route is searched only when data are to be sent from S to D; data are sent only after a route is established, and before that only forward and backward ants are exchanged | [K07t] p. 31, p. 10; [KO07] §3 | Route establishment starts on the first data packet for a destination with no pheromone | as written; paper: [KO07]; [K07t] agrees |
| Zones: for node S and destination D, neighbour H is in zone 1 if θ_H ≤ π/4, zone 2 if π/4 < θ_H < 3π/4, zone 3 if 3π/4 ≤ θ_H ≤ π, θ_H the angle between SH and SD | [K07t] §5.1, p. 32, Fig. 11; [KO07] §3, Fig. 1 | `zoneOf()` from the angle between the two vectors (dot product, `acos`) | as written; paper: [KO07]; [K07t] agrees |
| The angle in 3D | repo choice: [K07t] p. 8 projects a 3D network on the ground when heights are similar; UAV swarms are not (#3) | The same angle between SH and SD as 3D vectors: the zones become cones about SD; with all z equal it is exactly the 2D rule | repo choice; [KO07] is silent: waits on [KO08] (#102) |
| A node with H at its own position, or D at its position (zero-length vector) | repo choice: the angle is undefined there | Such a neighbour is in zone 1 | repo choice; [KO07] is silent: waits on [KO08] (#102) |
| Pheromone table: a pheromone value per outgoing link and destination | [K07t] §5.2, p. 33; [KO07] §3 | Table keyed (destination, neighbour) | as written; paper: [KO07]; [K07t] agrees |
| Pheromone initialisation: when a node gets a packet for D and has no trail for D, every outgoing link AB gets ν_i, B in zone i, ν1 ≥ ν2 ≥ ν3 | [K07t] §5.2, p. 33; [KO07] §3 | `initialise()` on first use for D, from the node's current neighbours | as written; paper: [KO07]; [K07t] agrees |
| Trails for D (and their BR entries) are deleted when no packet for D arrives for a time "in the order of seconds" | [K07t] §5.2, p. 33; [KO07] §3 | Idle timeout per destination, `Config::trailTimeout` | as written; paper: [KO07]; [K07t] agrees (value: repo choice, below) |
| A neighbour that appears after a destination's trails exist | repo choice: [K07t] §5.2, p. 33 initialises trails only when a node has none for D, and gives no rule for a link added later; the narrowest reading is that nothing else adds one (accepted on #38, 2026-12-02; a v0 repo choice under #24's decision of 2026-12-04) | It gets no trail until the destination's trails are initialised again (all of them gone, or idle past the timeout), which under steady traffic for D may not happen, so the wait has no bound. A backward ant from B adds or reinforces B's trail (eq. 3), so a link erased by a no-route message comes back if a backward ant still in flight on it arrives; a new neighbour gets none that way, since a node sends forward ants only on links with a trail | repo choice: [K07t] ch. 5 does not say (HYBNET's §6.5 "Handling new links" is a different algorithm); [KO07] §3 is silent too: waits on [KO08] (#102) |
| Next hop of a forward ant or data packet: neighbour H_i with probability p_i = φ_i / Σ_{j=1..k} φ_j over the k neighbours | [K07t] §5.3, eq. 2, p. 35, Alg. 2, p. 35; [KO07] §3, eq. 1 | Roulette over the trails of the current neighbours through an injected RNG (org rule 5) | as written; paper: [KO07]; [K07t] agrees |
| The previous hop is a candidate too | [K07t] eq. 2, p. 35; [KO07] §3, eq. 1 | Not excluded (eq. 2 sums over all k neighbours); loops end at the duplicate rule | as written; paper: [KO07]; [K07t] agrees |
| The source launches n forward ants with unique sequence numbers from each of its three zones at regular intervals (3n per interval), n = 1 | [K07t] §5.3, p. 35, Alg. 1, p. 34; [KO07] §3 | Per tick, per zone with neighbours and not stopped: n forward ants whose first hop is drawn by eq. 2 among that zone's neighbours | as written; paper: [KO07]; [K07t] agrees. "From each zone" read as the first hop in that zone |
| Back Routing (BR) table: a forward ant entering a node stores (previous hop, sequence number, destination) | [K07t] §5.3, p. 36; [CIS19] §2.3.1; [KO07] §3 | BR table keyed (source, sequence number), bounded (org rule 7) | as written; paper: [KO07]; [K07t] agrees. The source in the key is a repo choice: sequence numbers are per source |
| Repeated forward ants are destroyed | [K07t] §5.3, p. 36; [KO07] §3 | A forward ant whose (source, seq) is already in the BR table is dropped | as written; paper: [KO07]; [K07t] agrees |
| A forward ant reaching D is destroyed and a backward ant with the same sequence number goes back on the same path, using the BR tables | [K07t] §5.3, p. 36, Alg. 1, p. 34; [KO07] §3 | The destination answers each forward ant (duplicates excepted) | as written; paper: [KO07]; [K07t] agrees |
| Backward ant update moving from B to A: φ_AB = φ_AB + ω(AB) · g(d), d the length of the path the backward ant travelled from D to B, g decreasing | [K07t] §5.3, eq. 3, p. 36; [KO07] §3, eq. 2 | Applied at A when the backward ant arrives from B | as written; paper: [KO07]; [K07t] agrees |
| d at B = D (the first hop back) is 0, where g(d) = 1000/d² is undefined | repo choice: eq. 3 and Table 1 leave d = 0 undefined | d counts hops from D to B, and g uses max(d, 1) | repo choice; [KO07] is silent: waits on [KO08] (#102) |
| ω(AB): w1 ≥ 1 if B is in zone 1 of A, w2 = 1 in zone 2, w3 ≤ 1 in zone 3 | [K07t] §5.3, eq. 4, p. 36; [KO07] §3, eq. 3 | `Config::weight` per zone | as written; paper: [KO07]; [K07t] agrees (values: [KO07] §4, below) |
| Evaporation: every trail is multiplied by μ < 1 at regular intervals | [K07t] §5.3, eq. 5, p. 37; [K07t] Alg. 1, p. 34; [KO07] §3, eq. 4 | Once per tick, every trail of every destination | as written; paper: [KO07]; [K07t] agrees |
| Each backward ant carries the length of the path from D to its current hop; at the source it updates that zone's average α_i and standard deviation σ_i of delays over a window of the latest backward ants, then is dropped | [K07t] §5.4, p. 38, Alg. 1, p. 34; [KO07] §3 | A fixed-size window per (destination, zone) at the source | as written; paper: [KO07]; [K07t] agrees |
| The delay of a packet is its hop count | [K07t] p. 9, §5.4, p. 38; [KO07] §2; [KO07] §4 | Hop counts throughout | as written; paper: [KO07]; [K07t] agrees |
| If σ_i < t, stop forward ants to zone i and send data packets instead | [K07t] §5.4, pp. 38–39; [KO07] §3 | Per zone: ants until converged, then data | as written; paper: [KO07]; [K07t] agrees |
| If σ_i, σ_j < t and α_j > α_i + c, stop ants and data to zone j and remove the source's trails for D in zone j | [K07t] §5.4, p. 39; [KO07] §3 | Zone j closed at the source until the route is re-established | as written; paper: [KO07]; [K07t] agrees (c: repo choice, below) |
| An empty window (no backward ant yet) | repo choice: σ is undefined | The zone is not converged | repo choice; [KO07] is silent: waits on [KO08] (#102) |
| Data packets follow the same process as forward ants; the source sends one data packet from each converged zone per tick | [K07t] §5.4, p. 39, Alg. 1, p. 34; [KO07] §3 | Data next hops by eq. 2; each tick the source sends data from each converged, open zone | as written; paper: [KO07]; [K07t] agrees. The one-packet-per-zone-per-tick schedule is [K07t]'s (Alg. 1); [KO07] does not give it: waits on [KO08] (#102) |
| Data buffered at the source before a route converges | repo choice: [K07t] pp. 10, 31 send data only once a route exists, so it waits at the source; org rule 7 bounds the queue (accepted on #38, 2026-12-02; a v0 repo choice under #24's decision of 2026-12-04) | Held in a bounded queue (org rule 7); a new packet is refused when it is full | repo choice: [K07t] does not say what happens to data before convergence; [KO07] §3 is silent too: waits on [KO08] (#102) |
| Modes: every node is in regular mode; a node whose link to a neighbour breaks enters broken mode | [K07t] §5.5, p. 40; [CIS19] §2.3.1; [KO07] §3 | `Mode` per node | as written; paper: [KO07]; [K07t] agrees |
| On a broken link AB with trails for D on other links: routing continues on them | [K07t] §5.5, p. 40; [KO07] §3 | The broken link's trails are removed for every destination | as written; paper: [KO07]; [K07t] agrees. Removing the broken link's trails is a repo choice the text implies |
| With no trail for D left: A tells its neighbours there is no route to D from A; they act as if their link to A were broken | [K07t] §5.5, p. 40; [KO07] §3 | A no-route message per destination; the receiver removes its trail to A for D and repeats the rule | as written; paper: [KO07]; [K07t] agrees |
| Loop guard: a node in broken mode that receives a packet for the second time sends the no-route message | [K07t] §5.5, p. 40; [KO07] §3 | A packet seen again (same source and sequence number) in broken mode triggers it | as written; paper: [KO07]; [K07t] agrees |
| The source losing its last trail for D (a break, or a no-route message) restarts route establishment and suspends data until a new route is found | [K07t] §5.5, p. 40; [KO07] §3 | The source's per-destination state is reset to establishing | as written; paper: [KO07]; [K07t] agrees |
| Broken mode returns to regular a time "in the order of milliseconds" after the failure is detected | [K07t] §5.5, pp. 40–41; [KO07] §3 | `Config::brokenHold` | as written; paper: [KO07]; [K07t] agrees (value: repo choice, below) |
| A neighbour or destination with no known position | repo choice: [K07t] p. 9 assumes every position is known | The neighbour counts as zone 2 (no direction): this node's pose unknown (`pose()` empty), the destination unknown to the location service (`lookup()` empty, or no service: `NullLocationService`), or a neighbour not heard from yet (a trail initialised before its first header keeps ν2) | repo choice; [KO07] is silent: waits on [KO08] (#102) |
| A data packet seen twice in regular mode | repo choice: [K07t] §5.5 acts on a repeat only in broken mode | Forwarded again; the hop limit ends a loop | repo choice; [KO07] is silent: waits on [KO08] (#102) |
| Hop limit on forward ants and data | repo choice: [K07t] gives no TTL; a stochastic next hop can loop | `Config::maxHops` = 64 | repo choice; [KO07] is silent: waits on [KO08] (#102) |
| The source's own forward ants in its BR table | repo choice: so an ant that loops back to its source is a repeated ant there too | Recorded at launch | repo choice; [KO07] is silent: waits on [KO08] (#102) |
| Ant and data headers | repo choice: [K07t] names the fields (type, source, destination, sequence number, path length) but no layout | One POD header, little-endian, leading version byte (org rule 3), version 2: version, type (`Hello` added), zone, source, destination, sequence number, hops, the sending hop's position (a flag and x, y, z as f64) | repo choice; [KO07] is silent: waits on [KO08] (#102) |
| A paper differing from [K07t] on any row | [KO07] §3; [KO07] §4 | [KO07] agrees with [K07t] on every mechanism above; it adds the (w1, w2, w3) values [K07t] leaves open, and its evaluation draws other transmission ranges (Parameters and Anchor candidate, below) | resolved for [KO07]; [KO08] still unread (#24, #102) |

## Parameters

| Parameter | Value | Source | Notes |
|---|---|---|---|
| (ν1, ν2, ν3), initial pheromone by zone | (20, 1, 1) | [K07t] Table 1, p. 42; [KO07] §4, Fig. 2 | paper: [KO07] runs the same four settings, (20,1,1), (20,20,1), (20,20,20), (24,18,12), and (20,1,1) delivers best, but names no default; [K07t] Table 1 makes it the default |
| μ, evaporation factor per interval | 0.95 | [K07t] Table 1, p. 42, §5.6.1, p. 44; [KO07] §4, eq. 4 | paper: [KO07] (its α); [K07t] agrees, Figs. 15–17 try 0.80–0.95 |
| t, standard-deviation threshold | 1 | [K07t] Table 1, p. 42 | secondary: [K07t]; Figs. 12–14 p. 43 try 0.5–2. [KO07] §3 names t, no value: waits on [KO08] |
| window size | 50 | [K07t] Table 1, p. 42 | secondary: [K07t]. [KO07] §3 says "fixed size", no value: waits on [KO08] |
| g(d) | 1000/d² | [K07t] Table 1, p. 42 | secondary: [K07t]. Table 1 says "used in equation 5"; it is eq. 3's g. [KO07] §3, eq. 2 says only that g decreases: waits on [KO08] |
| n, forward ants per zone per interval | 1 | [K07t] §5.3, p. 35; [KO07] §3 | paper: [KO07]; [K07t] agrees |
| (w1, w2, w3), backward-ant weight by zone | (1.2, 1, 0.8) | [KO07] §4, eq. 3 | paper: [KO07], chosen there "after trying several different values"; [K07t] eq. 4 bounds them (w1 ≥ 1, w2 = 1, w3 ≤ 1) and gives none. `core/` still uses (1, 1, 1), the v0's repo choice, until its own PR (#102); whether [KO08] keeps the values waits on it |
| c, route-length tolerance between zones | 2 hops | repo choice: [K07t] §5.4, p. 39 and [KO07] §3 name it and give no value | unknown in the sources read; waits on [KO08] |
| Trail idle timeout | 5 s | repo choice: [K07t] p. 33 and [KO07] §3 say "in the order of seconds" | waits on [KO08] |
| Broken-mode hold | 50 ms | repo choice: [K07t] pp. 40–41 and [KO07] §3 say "in the order of milliseconds" | waits on [KO08] |
| Interval (tick) | 100 ms | repo choice: [K07t] (Fig. 12, p. 43) and [KO07] (§4, Figs. 2–4) count "clock" steps with no duration | the adapter's timer period; waits on [KO08] |
| Hello interval | 1 s | repo choice: [K07t] p. 9 and [KO07] §2 have neighbours know each other's positions and give no beacon period | ten ticks; any other header refreshes a position in between; waits on [KO08] |
| Neighbour position table size | 256 neighbours | repo choice: org rule 7 | a new neighbour is refused when the table is full, and counts as zone 2 |
| Pheromone table size | 4096 (destination, neighbour) entries | repo choice: org rule 7 keeps bounded structures bounded; [K07t] §5.2, p. 33 gives the table no size | a new entry is refused when the table is full (swarm-core's `PheromoneTable`), so that link gets no trail |
| BR table and duplicate-history size | 1024 entries | repo choice: org rule 7 keeps bounded structures bounded | |
| Source data queue | 64 packets | repo choice: org rule 7 | |

## Anchor candidate

| Trend | Scenario | Metric | Comparators | Source |
|---|---|---|---|---|
| POSANT(20,1,1) reaches ~100 % delivery, and GPSR stays lower, with irregular transmission ranges | 80 static nodes uniform in a 500 × 500 square; each node's transmission range drawn per direction in **[25, 35] units** ([KO07]; [K07t] uses [50, 70]); a link only when each end is in the other's range; connected graphs only; one random source–destination pair per network; 200 networks averaged; about 300 clock steps | delivery rate over clock steps | AntNet (evaporation 0.95), AntHocNet (ant path limit 20 hops, longer-path discard α1 = 2 hops), GPSR | [KO07] §2; [KO07] §4, Fig. 2; [K07t] §5.6.2, p. 45, Fig. 18, p. 51 |
| POSANT(20,1,1)'s average packet delay reaches its minimum faster than AntNet's and the other POSANT settings | as above | average delay (hops) over clock steps | AntNet, AntHocNet, GPSR | [KO07] §4, Fig. 3; [K07t] §5.6.3, p. 46, Fig. 19, p. 51 |
| AntHocNet reaches 100 % delivery first (it broadcasts ants) | as above | delivery rate | AntHocNet | [KO07] §4, Fig. 2; [K07t] §5.6.2, p. 45 |
| POSANT(20,1,1) and AntHocNet have the smallest standard deviation of delay at the start | as above | standard deviation of delay (hops) over clock steps | AntNet, AntHocNet | [KO07] §4, Fig. 4 |
| POSANT generates ants at a steady rate, about 2.6 per clock, linear in time; AntNet 1 per clock; AntHocNet a burst at route set-up (about 125 000 ants by clock 10) | as above | ants generated by clock 0, 5, 10, 300 | AntNet, AntHocNet | [KO07] §4, Table 1, Fig. 5 |

**Which ranges.** [KO07] §4 draws each range in [25, 35] units, [K07t]
§5.6 in [50, 70], on the same 80 nodes in the same 500-unit square: [KO07]'s
graph is much sparser. The anchor reproduces the published version, so it
uses [KO07]'s [25, 35]; this is a recommendation awaiting the maintainer's
decision (#102), and [KO08]'s ranges, once read, may replace it.

Both simulators are the authors' own (VC++, static connected graphs, no MAC
model or mobility; [KO07] §4, [K07t] §5.6, p. 41), so these trends are the
anchor's shape, not its numbers.

## Rows that wait on #24

Every row above needs [KO08], the intended primary, for its final basis (and
a deviation wherever it differs from [KO07]).

- **Values only [K07t] gives**, which [KO07] names without a value and
  [KO08] has to confirm: g(d) = 1000/d², t = 1, the window of 50.
- **Values or rules neither [KO07] nor [K07t] gives** (repo choices until
  [KO08]): c; the trail idle timeout, the broken-mode hold and the tick; how
  neighbours exchange positions and the Hello interval; a neighbour that
  appears after trails exist; data before convergence and their schedule;
  the d = 0 case; an empty window; the hop limit, loops in regular mode and
  the source's own BR entries; the header layout; 3D and nodes with no known
  position.
- **[KO07]'s values [KO08] has to confirm**: whether (w1, w2, w3) =
  (1.2, 1, 0.8) and (ν1, ν2, ν3) = (20, 1, 1) stay, and the anchor's ranges.
