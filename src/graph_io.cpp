#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <type_traits>
#include "graph.h"

// File layout: header, then first[nodes + 1], edges[edges], lat[nodes], lon[nodes].
// shortcut: raw little-endian memory dump, add byte swapping if a big-endian machine must read it

namespace {

struct Header {
    char magic[4];  // last character is the format version
    std::uint32_t nodes, edges;
};
constexpr char kMagic[4] = {'R', 'P', 'G', '1'};
static_assert(sizeof(Header) == 12 && sizeof(Edge) == 8, "file layout must not contain padding");

template <class T>
void write_array(std::ofstream& out, const std::vector<T>& v) {
    static_assert(std::is_trivially_copyable_v<T>);
    out.write(reinterpret_cast<const char*>(v.data()), v.size() * sizeof(T));
}

template <class T>
void read_array(std::ifstream& in, std::vector<T>& v, std::size_t count) {
    v.resize(count);
    in.read(reinterpret_cast<char*>(v.data()), count * sizeof(T));
}

}  // namespace

void save_graph(const Graph& g, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    Header h{{}, g.node_count(), static_cast<std::uint32_t>(g.edges.size())};
    std::memcpy(h.magic, kMagic, sizeof kMagic);
    out.write(reinterpret_cast<const char*>(&h), sizeof h);
    write_array(out, g.first);
    write_array(out, g.edges);
    write_array(out, g.lat);
    write_array(out, g.lon);
    out.close();
    if (!out) throw std::runtime_error(path + ": cannot write graph file");
}

Graph load_graph(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    Header h;
    if (!in.read(reinterpret_cast<char*>(&h), sizeof h) || std::memcmp(h.magic, kMagic, sizeof kMagic) != 0)
        throw std::runtime_error(path + ": not a readable graph file");

    // Check the size before allocating, so a damaged count cannot ask for gigabytes.
    const std::uint64_t n = h.nodes, m = h.edges;
    const std::uint64_t expected = sizeof h + (n + 1) * sizeof(std::uint32_t) + m * sizeof(Edge) + 2 * n * sizeof(double);
    if (std::filesystem::file_size(path) != expected)
        throw std::runtime_error(path + ": graph file is cut short or damaged");

    Graph g;
    read_array(in, g.first, n + 1);
    read_array(in, g.edges, m);
    read_array(in, g.lat, n);
    read_array(in, g.lon, n);
    // Later searches index arrays with these numbers unchecked, so bad ones must not get through.
    if (!in || g.first.front() != 0 || g.first.back() != m || !std::is_sorted(g.first.begin(), g.first.end()) ||
        std::any_of(g.edges.begin(), g.edges.end(), [&](const Edge& e) { return e.to >= n || !(e.metres >= 0); }))
        throw std::runtime_error(path + ": graph file is damaged");
    return g;
}
