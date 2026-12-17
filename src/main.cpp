#include <algorithm>
#include <exception>
#include <iostream>
#include "graph.h"

int main(int argc, char** argv) {
    if (argc != 2 && argc != 3) {
        std::cerr << "usage: route_planner <map.osm.pbf> <graph.bin>   build the graph and save it\n"
                     "       route_planner <graph.bin>                 load a saved graph\n";
        return 2;
    }
    try {
        Graph g;
        if (argc == 3) {
            RoadMap map = parse_osm(argv[1]);
            auto oneway = std::count_if(map.roads.begin(), map.roads.end(), [](const Road& r) { return r.oneway; });
            std::cout << map.roads.size() << " roads (" << oneway << " one-way), "
                      << map.osm_id.size() << " road nodes\n";
            g = largest_scc(build_graph(map));
            save_graph(g, argv[2]);
        } else {
            g = load_graph(argv[1]);
        }
        std::cout << "graph: " << g.node_count() << " nodes, " << g.edges.size() << " edges\n";
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}
