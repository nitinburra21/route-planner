#pragma once
#include <cstdint>
#include <string>
#include <vector>

// One drivable OSM way. `nodes` are indices into RoadMap's node arrays, in driving order.
struct Road {
    std::vector<std::uint32_t> nodes;
    bool oneway;
};

// Only the nodes that lie on a drivable road, numbered 0..n-1 in OSM id order.
struct RoadMap {
    std::vector<std::int64_t> osm_id;
    std::vector<double> lat, lon;
    std::vector<Road> roads;
};

// Reads .osm.pbf (or .opl text). Throws if the file is unreadable or a road node has no location.
RoadMap parse_osm(const std::string& path);
