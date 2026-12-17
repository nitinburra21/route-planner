#include <gtest/gtest.h>
#include <fstream>
#include "osm_parser.h"

// OPL is OSM as text: n<id> x<lon> y<lat>, w<id> T<tags> N<node refs>.
static RoadMap parse(const std::string& ways) {
    std::string path = testing::TempDir() + testing::UnitTest::GetInstance()->current_test_info()->name() + ".opl";
    std::ofstream(path) << "n10 x55.1 y25.1\nn20 x55.2 y25.2\nn30 x55.3 y25.3\nn40 x55.4 y25.4\n" << ways;
    return parse_osm(path);
}

using Nodes = std::vector<std::uint32_t>;

TEST(OsmParser, KeepsOnlyDrivableRoadsAndTheirNodes) {
    RoadMap m = parse("w1 Thighway=residential Nn30,n10\nw2 Thighway=footway Nn10,n20\nw3 Tbuilding=yes Nn20,n40\n");
    ASSERT_EQ(m.roads.size(), 1u);
    EXPECT_EQ(m.osm_id, (std::vector<std::int64_t>{10, 30}));
    EXPECT_EQ(m.roads[0].nodes, (Nodes{1, 0}));
    EXPECT_NEAR(m.lat[1], 25.3, 1e-9);
    EXPECT_NEAR(m.lon[1], 55.3, 1e-9);
}

TEST(OsmParser, OnewayRules) {
    struct Case { const char* tags; bool oneway; Nodes nodes; };
    const Nodes forward{0, 1, 2}, backward{2, 1, 0};
    for (const Case& c : {Case{"highway=primary", false, forward},
                          Case{"highway=primary,oneway=yes", true, forward},
                          Case{"highway=primary,oneway=-1", true, backward},
                          Case{"highway=motorway", true, forward},
                          Case{"highway=motorway,oneway=no", false, forward},
                          Case{"highway=tertiary,junction=roundabout", true, forward}}) {
        SCOPED_TRACE(c.tags);
        RoadMap m = parse(std::string("w1 T") + c.tags + " Nn10,n20,n30\n");
        ASSERT_EQ(m.roads.size(), 1u);
        EXPECT_EQ(m.roads[0].oneway, c.oneway);
        EXPECT_EQ(m.roads[0].nodes, c.nodes);
    }
}

TEST(OsmParser, ThrowsOnMissingNodeOrFile) {
    EXPECT_THROW(parse("w1 Thighway=primary Nn10,n99\n"), std::runtime_error);
    EXPECT_THROW(parse_osm("/no/such/map.osm.pbf"), std::exception);
}
