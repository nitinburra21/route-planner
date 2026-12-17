#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <random>
#include "geo.h"
#include "graph.h"

// Node i sits at longitude i/1000, so a kept node's old number can be read back from its position.
static RoadMap make_map(std::uint32_t nodes, std::vector<Road> roads) {
    RoadMap m;
    for (std::uint32_t i = 0; i < nodes; ++i) {
        m.osm_id.push_back(i);
        m.lat.push_back(25.0);
        m.lon.push_back(i / 1000.0);
    }
    m.roads = std::move(roads);
    return m;
}

static std::vector<std::uint32_t> neighbours(const Graph& g, std::uint32_t v) {
    std::vector<std::uint32_t> out;
    for (auto e = g.first[v]; e < g.first[v + 1]; ++e) out.push_back(g.edges[e].to);
    std::sort(out.begin(), out.end());
    return out;
}

using Nodes = std::vector<std::uint32_t>;

TEST(Graph, CsrEdgesFollowDrivingDirection) {
    // Two-way 0-1-2 (with 1 repeated), one-way 2->3.
    Graph g = build_graph(make_map(4, {{{0, 1, 1, 2}, false}, {{2, 3}, true}}));
    EXPECT_EQ(g.edges.size(), 5u);
    EXPECT_EQ(neighbours(g, 0), (Nodes{1}));
    EXPECT_EQ(neighbours(g, 1), (Nodes{0, 2}));
    EXPECT_EQ(neighbours(g, 2), (Nodes{1, 3}));
    EXPECT_EQ(neighbours(g, 3), (Nodes{}));
    EXPECT_NEAR(g.edges[g.first[0]].metres, haversine_m(25, 0, 25, 0.001), 1e-3);
}

TEST(Graph, SccDropsOnewayDeadEnd) {
    // One-way loop 1->2->3->1, with 0 leading in and 4 leading out.
    Graph g = largest_scc(build_graph(make_map(5, {{{0, 1, 2, 3, 1}, true}, {{3, 4}, true}})));
    EXPECT_EQ(g.lon, (std::vector<double>{0.001, 0.002, 0.003}));
    EXPECT_EQ(g.first, (Nodes{0, 1, 2, 3}));
    EXPECT_EQ(neighbours(g, 0), (Nodes{1}));
    EXPECT_EQ(neighbours(g, 2), (Nodes{0}));
}

TEST(Graph, SccMatchesBruteForceOnRandomGraphs) {
    std::mt19937 rng(1);
    for (int round = 0; round < 300; ++round) {
        constexpr std::uint32_t n = 12;
        std::vector<Road> roads;
        bool reach[n][n] = {};
        for (std::uint32_t i = 0; i < n; ++i) reach[i][i] = true;
        for (int i = 0; i < 14; ++i) {
            std::uint32_t a = rng() % n, b = rng() % n;
            roads.push_back({{a, b}, true});
            reach[a][b] = true;
        }
        for (auto k = 0u; k < n; ++k)
            for (auto i = 0u; i < n; ++i)
                for (auto j = 0u; j < n; ++j) reach[i][j] |= reach[i][k] && reach[k][j];
        std::size_t biggest = 0;
        for (auto i = 0u; i < n; ++i) {
            std::size_t mutual = 0;
            for (auto j = 0u; j < n; ++j) mutual += reach[i][j] && reach[j][i];
            biggest = std::max(biggest, mutual);
        }
        Graph g = largest_scc(build_graph(make_map(n, roads)));
        ASSERT_EQ(g.node_count(), biggest);
        for (double a : g.lon)
            for (double b : g.lon) ASSERT_TRUE(reach[std::lround(a * 1000)][std::lround(b * 1000)]);
    }
}

TEST(Graph, SccSurvivesVeryLongRoadAndEmptyMap) {
    Road road{{}, false};
    for (std::uint32_t i = 0; i < 1000000; ++i) road.nodes.push_back(i);
    EXPECT_EQ(largest_scc(build_graph(make_map(1000000, {road}))).node_count(), 1000000u);
    EXPECT_EQ(largest_scc(build_graph(RoadMap{})).node_count(), 0u);
}
