# POSANT class documentation

POSANT (position-based ant colony routing) is a standalone swarm routing protocol for geographic and 3D networks: UAV swarms, FANETs and GPS-equipped outdoor meshes. It is the algorithm of Kamali & Opatrny ([ICWMC 2007](https://doi.org/10.1109/icwmc.2007.68); [Journal of Networks, 2008](https://doi.org/10.4304/jnw.3.4.31-41)), a reactive ant colony routing algorithm that uses the positions of nodes.

This is the class documentation of `core/`, the simulator-free C++23 library (the CMake package `posant-core`, imported target `posant::core`) built on swarm-core. There is no ns-3 module yet.

**Status: v0 from secondary sources.** It claims no fidelity to the papers; see the [fidelity sheet](https://github.com/swarm-routing/POSANT/blob/main/docs/fidelity.md).

- [Install guide](https://github.com/swarm-routing/POSANT/blob/main/docs/install.md)
- [Developer guide](https://github.com/swarm-routing/POSANT/blob/main/docs/development.md)
- [Release ladder](https://github.com/swarm-routing/POSANT/blob/main/docs/roadmap.md)
- [Licensing](https://github.com/swarm-routing/POSANT/blob/main/LICENSING.md): `core/` is `MIT OR GPL-2.0-only`
- [Repository](https://github.com/swarm-routing/POSANT)
