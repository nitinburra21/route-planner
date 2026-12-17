# Route planner

Road-network shortest paths in C++17 on OpenStreetMap data: Dijkstra, A*, bidirectional Dijkstra, Contraction Hierarchies.

## Build and test

```sh
cmake -B build && cmake --build build -j && ctest --test-dir build
```

## Run

Put your city's `.osm.pbf` extract in `data/` (not committed), then:

```sh
./build/route_planner data/dubai.osm.pbf data/dubai.bin   # build the graph once and save it
./build/route_planner data/dubai.bin                      # load the saved graph
```

## Status

- [x] Parse OpenStreetMap, keep drivable roads, handle one-way streets
- [x] CSR graph, largest strongly connected component, binary save/load
- [ ] Dijkstra, A*, bidirectional Dijkstra
- [ ] Contraction Hierarchies
- [ ] Web server and map page
- [ ] Benchmarks

Map data © OpenStreetMap contributors (ODbL).
