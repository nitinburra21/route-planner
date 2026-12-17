#include "graph.h"
#include <algorithm>
#include "geo.h"

Graph build_graph(const RoadMap& map) {
    Graph g;
    g.lat = map.lat;
    g.lon = map.lon;

    auto for_each_edge = [&](auto&& visit) {
        for (const Road& road : map.roads)
            for (std::size_t i = 1; i < road.nodes.size(); ++i) {
                std::uint32_t a = road.nodes[i - 1], b = road.nodes[i];
                if (a == b) continue;  // a node listed twice in a row is a mapping slip, not a road
                visit(a, b);
                if (!road.oneway) visit(b, a);
            }
    };

    // Counting sort by start node: count, prefix-sum, then place each edge in its group.
    g.first.assign(g.node_count() + 1, 0);
    for_each_edge([&](std::uint32_t a, std::uint32_t) { ++g.first[a + 1]; });
    for (std::size_t v = 1; v < g.first.size(); ++v) g.first[v] += g.first[v - 1];
    g.edges.resize(g.first.back());
    std::vector<std::uint32_t> next(g.first.begin(), g.first.end() - 1);
    for_each_edge([&](std::uint32_t a, std::uint32_t b) {
        g.edges[next[a]++] = {b, static_cast<float>(haversine_m(g.lat[a], g.lon[a], g.lat[b], g.lon[b]))};
    });
    return g;
}

// Tarjan's algorithm with an explicit call stack: recursion would overflow on a million-node graph.
Graph largest_scc(const Graph& g) {
    const std::uint32_t n = g.node_count(), none = UINT32_MAX;
    std::vector<std::uint32_t> order(n, none), low(n), component(n, none), size;
    std::vector<std::uint32_t> next(g.first.begin(), g.first.end() - 1);
    std::vector<std::uint32_t> calls, open;  // open = visited, component not decided yet
    std::uint32_t visited = 0;

    for (std::uint32_t root = 0; root < n; ++root) {
        if (order[root] != none) continue;
        calls.push_back(root);
        while (!calls.empty()) {
            std::uint32_t v = calls.back();
            if (order[v] == none) {
                order[v] = low[v] = visited++;
                open.push_back(v);
            }
            if (next[v] < g.first[v + 1]) {
                std::uint32_t to = g.edges[next[v]++].to;
                if (order[to] == none) calls.push_back(to);
                else if (component[to] == none) low[v] = std::min(low[v], order[to]);
                continue;
            }
            calls.pop_back();
            if (!calls.empty()) low[calls.back()] = std::min(low[calls.back()], low[v]);
            if (low[v] != order[v]) continue;
            // v is the first-visited node of its component; everything above it on `open` belongs to it.
            std::uint32_t id = static_cast<std::uint32_t>(size.size()), member;
            size.push_back(0);
            do {
                member = open.back();
                open.pop_back();
                component[member] = id;
                ++size[id];
            } while (member != v);
        }
    }

    Graph out;
    if (n == 0) return out;
    const std::uint32_t best = static_cast<std::uint32_t>(std::max_element(size.begin(), size.end()) - size.begin());
    std::vector<std::uint32_t> new_id(n, none);
    for (std::uint32_t v = 0; v < n; ++v) {
        if (component[v] != best) continue;
        new_id[v] = out.node_count();
        out.lat.push_back(g.lat[v]);
        out.lon.push_back(g.lon[v]);
    }
    for (std::uint32_t v = 0; v < n; ++v) {
        if (component[v] != best) continue;
        for (std::uint32_t e = g.first[v]; e < g.first[v + 1]; ++e)
            if (new_id[g.edges[e].to] != none) out.edges.push_back({new_id[g.edges[e].to], g.edges[e].metres});
        out.first.push_back(static_cast<std::uint32_t>(out.edges.size()));
    }
    return out;
}
