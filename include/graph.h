#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "osm_parser.h"

struct Edge {
    std::uint32_t to;
    float metres;
};

// Directed road graph in CSR form: the edges leaving v are edges[first[v]] .. edges[first[v + 1] - 1].
struct Graph {
    std::vector<std::uint32_t> first{0};
    std::vector<Edge> edges;
    std::vector<double> lat, lon;

    std::uint32_t node_count() const { return static_cast<std::uint32_t>(lat.size()); }
};

// One edge per driving direction between neighbouring nodes of each road, weighted by haversine length.
Graph build_graph(const RoadMap& map);

// Keeps only the biggest set of nodes that can all reach each other. Nodes are renumbered, order kept.
Graph largest_scc(const Graph& g);

// Binary graph file, so later runs skip parsing. Both throw on I/O errors; load also rejects damaged files.
void save_graph(const Graph& g, const std::string& path);
Graph load_graph(const std::string& path);
