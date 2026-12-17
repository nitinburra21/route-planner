# Route planner

A route planner for Dubai's road network, written from scratch in C++17 on real OpenStreetMap data.

The goal is to find the shortest route between any two points in the city, starting with plain Dijkstra and working up to **Contraction Hierarchies**, a technique that prepares the map in advance so each query has far less to search. Every algorithm will be checked against Dijkstra and benchmarked on the same random trips.

> **Work in progress.** The map parser and road graph are done. Route search is next.

## How it works

```mermaid
flowchart LR
    A[OpenStreetMap file] --> B[Parser]
    B --> C[Road graph]
    C --> D[(Saved graph)]
    D -.-> E[Route search]
    E -.-> F[Web server]
    F -.-> G[Map page]
```

Solid arrows are built, dotted arrows are planned.

1. **Parser:** reads the map with libosmium, keeps only roads a car can use, and works out one-way streets, including roundabouts and motorways that have no `oneway` tag.
2. **Road graph:** turns each stretch of road into directed edges weighted by length in metres, stored as compressed sparse rows (CSR).
3. **Connected part:** uses Tarjan's algorithm to keep the largest strongly connected component, so every place left in the graph can reach every other.
4. **Saved graph:** writes the result to a binary file, so later runs skip the parsing. Damaged files are rejected on load.

## The Dubai graph

| | |
|---|---|
| Drivable roads | 171,122 (47% one-way) |
| Nodes in the final graph | 1,266,767 |
| Directed edges in the final graph | 2,003,956 |
| Build from the map and save | about 1 s |
| Load the saved graph | about 13 ms |

Times are from single runs on an Apple M4.

## Build and test

You need CMake 3.20 or newer, a C++17 compiler and zlib. CMake downloads libosmium, protozero and GoogleTest.

```sh
cmake -B build && cmake --build build -j && ctest --test-dir build
```

## Run

Map files are not in the repo. Download an extract from [Geofabrik](https://download.geofabrik.de/) into `data/`. Dubai is inside the [GCC states file](https://download.geofabrik.de/asia/gcc-states.html), and [osmium-tool](https://osmcode.org/osmium-tool/) can cut out just the city:

```sh
osmium extract -b LEFT,BOTTOM,RIGHT,TOP data/gcc-states-latest.osm.pbf -o data/dubai.osm.pbf
```

Then build the graph once, and load it from then on:

```sh
./build/route_planner data/dubai.osm.pbf data/dubai.bin   # build and save
./build/route_planner data/dubai.bin                      # load the saved graph
```

## Roadmap

**1. Map and graph**
- [x] Parse OpenStreetMap, keep drivable roads, handle one-way streets
- [x] CSR graph with haversine edge lengths
- [x] Largest strongly connected component
- [x] Binary save and load

**2. Dijkstra and A\***
- [ ] Dijkstra with a binary heap, tested against brute force
- [ ] Nearest road point to a latitude and longitude
- [ ] Full route with distance and travel time
- [ ] A\* with a straight-line distance heuristic
- [ ] Bidirectional Dijkstra
- [ ] Benchmark on 1,000 random trips (median and p95 time)

**3. Contraction Hierarchies**
- [ ] Node ordering, witness search and shortcut edges
- [ ] Bidirectional query, checked against Dijkstra on 10,000 random trips
- [ ] Unpack shortcuts into the full road path
- [ ] Compare query time, preprocessing time and memory with the other algorithms

**4. Web app**
- [ ] HTTP server that returns routes as GeoJSON
- [ ] Leaflet map page: click two points, see the route and query time
- [ ] Docker image or live deployment

## Project layout

| Path | What it does |
|---|---|
| `src/osm_parser.cpp` | Reads the map and extracts drivable roads |
| `src/graph.cpp` | Builds the CSR graph and finds the largest connected part |
| `src/graph_io.cpp` | Saves and loads the graph file |
| `src/geo.cpp` | Haversine distance |
| `src/main.cpp` | Command-line program |
| `tests/` | GoogleTest unit tests |

## Known limits

- Roads are filtered by the `highway` tag only, so private and closed roads are still included.
- Turn restrictions, such as "no left turn", are not read.

## References

- Geisberger, Sanders, Schultes and Delling, *Contraction Hierarchies: Faster and Simpler Hierarchical Routing in Road Networks* (2008)
- [RoutingKit](https://github.com/RoutingKit/RoutingKit), a C++ library for fast route planning

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), available under the ODbL.
