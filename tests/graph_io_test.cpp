#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include "graph.h"

static std::string temp_file(const std::string& name) { return testing::TempDir() + name; }

// Hand-made map, all the way through: OSM text -> roads -> graph -> file -> graph.
// Two-way street 10-20-30, plus a one-way 30->40 that nobody can drive back from.
static Graph tiny_graph(const std::string& name) {
    std::string path = temp_file(name + ".opl");
    std::ofstream(path) << "n10 x55.1 y25.1\nn20 x55.2 y25.2\nn30 x55.3 y25.3\nn40 x55.4 y25.4\n"
                           "w1 Thighway=residential Nn10,n20,n30\nw2 Thighway=primary,oneway=yes Nn30,n40\n";
    return largest_scc(build_graph(parse_osm(path)));
}

TEST(GraphIo, LoadGivesBackWhatWasSaved) {
    Graph g = tiny_graph("roundtrip");
    ASSERT_EQ(g.node_count(), 3u);
    ASSERT_EQ(g.edges.size(), 4u);
    std::string path = temp_file("roundtrip.bin");
    save_graph(g, path);
    Graph back = load_graph(path);
    EXPECT_EQ(back.first, g.first);
    EXPECT_EQ(back.lat, g.lat);
    EXPECT_EQ(back.lon, g.lon);
    ASSERT_EQ(back.edges.size(), g.edges.size());
    for (std::size_t i = 0; i < g.edges.size(); ++i) {
        EXPECT_EQ(back.edges[i].to, g.edges[i].to);
        EXPECT_EQ(back.edges[i].metres, g.edges[i].metres);
    }
}

TEST(GraphIo, RejectsDamagedFiles) {
    Graph g = tiny_graph("damaged");
    std::string path = temp_file("damaged.bin");
    EXPECT_THROW(load_graph(temp_file("does_not_exist.bin")), std::runtime_error);
    EXPECT_THROW(save_graph(g, "/no/such/folder/x.bin"), std::runtime_error);

    save_graph(g, path);
    std::filesystem::resize_file(path, std::filesystem::file_size(path) - 1);
    EXPECT_THROW(load_graph(path), std::runtime_error);

    std::ofstream(path) << "this is not a graph file";
    EXPECT_THROW(load_graph(path), std::runtime_error);

    g.edges[0].to = 99;  // points at a node that does not exist
    save_graph(g, path);
    EXPECT_THROW(load_graph(path), std::runtime_error);
}
