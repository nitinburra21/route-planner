#include "osm_parser.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <osmium/handler.hpp>
#include <osmium/io/opl_input.hpp>
#include <osmium/io/pbf_input.hpp>
#include <osmium/visitor.hpp>

namespace {

// shortcut: filters on highway only, ignores access=no/private, add when routes use closed roads
bool drivable(const char* highway) {
    static const std::unordered_set<std::string> kinds = {
        "motorway", "motorway_link", "trunk", "trunk_link", "primary", "primary_link",
        "secondary", "secondary_link", "tertiary", "tertiary_link",
        "unclassified", "residential", "living_street", "service"};
    return highway && kinds.count(highway);
}

enum class Direction { both, forward, backward };

Direction direction(const osmium::TagList& tags) {
    const std::string oneway = tags.get_value_by_key("oneway", "");
    if (oneway == "yes" || oneway == "true" || oneway == "1") return Direction::forward;
    if (oneway == "-1" || oneway == "reverse") return Direction::backward;
    if (oneway == "no" || oneway == "false" || oneway == "0") return Direction::both;
    // Roundabouts and motorways are one-way even without the tag.
    bool implied = tags.has_tag("junction", "roundabout") || tags.has_tag("highway", "motorway");
    return implied ? Direction::forward : Direction::both;
}

struct WayReader : osmium::handler::Handler {
    std::vector<std::vector<std::int64_t>> refs;
    std::vector<bool> oneway;

    void way(const osmium::Way& way) {
        if (!drivable(way.tags()["highway"]) || way.nodes().size() < 2) return;
        std::vector<std::int64_t> ids;
        for (const auto& n : way.nodes()) ids.push_back(n.ref());
        Direction d = direction(way.tags());
        if (d == Direction::backward) std::reverse(ids.begin(), ids.end());
        refs.push_back(std::move(ids));
        oneway.push_back(d != Direction::both);
    }
};

std::size_t index_of(const std::vector<std::int64_t>& sorted, std::int64_t id) {
    return std::lower_bound(sorted.begin(), sorted.end(), id) - sorted.begin();
}

struct NodeReader : osmium::handler::Handler {
    RoadMap& map;
    explicit NodeReader(RoadMap& m) : map(m) {}

    void node(const osmium::Node& node) {
        std::size_t i = index_of(map.osm_id, node.id());
        if (i == map.osm_id.size() || map.osm_id[i] != node.id() || !node.location().valid()) return;
        map.lat[i] = node.location().lat();
        map.lon[i] = node.location().lon();
    }
};

template <class Handler>
void read(const std::string& path, osmium::osm_entity_bits::type kind, Handler& handler) {
    osmium::io::Reader reader{path, kind};
    osmium::apply(reader, handler);
    reader.close();
}

}  // namespace

// Two passes, because OSM files list nodes before the ways that say which nodes we need.
RoadMap parse_osm(const std::string& path) {
    WayReader ways;
    read(path, osmium::osm_entity_bits::way, ways);

    RoadMap map;
    for (const auto& ids : ways.refs) map.osm_id.insert(map.osm_id.end(), ids.begin(), ids.end());
    std::sort(map.osm_id.begin(), map.osm_id.end());
    map.osm_id.erase(std::unique(map.osm_id.begin(), map.osm_id.end()), map.osm_id.end());

    const double missing = std::numeric_limits<double>::quiet_NaN();
    map.lat.assign(map.osm_id.size(), missing);
    map.lon.assign(map.osm_id.size(), missing);
    NodeReader nodes{map};
    read(path, osmium::osm_entity_bits::node, nodes);
    for (std::size_t i = 0; i < map.lat.size(); ++i)
        if (map.lat[i] != map.lat[i])
            throw std::runtime_error(path + ": no location for road node " + std::to_string(map.osm_id[i]));

    for (std::size_t w = 0; w < ways.refs.size(); ++w) {
        Road road{{}, ways.oneway[w]};
        for (auto id : ways.refs[w]) road.nodes.push_back(index_of(map.osm_id, id));
        map.roads.push_back(std::move(road));
    }
    return map;
}
