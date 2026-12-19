// Solve a capacitated single-commodity transportation problem in integer units.
#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Amount = long long;
struct Edge {
    int to, reverse;
    Amount capacity, cost;
};

class Network {
    std::vector<std::vector<Edge>> adj;
public:
    explicit Network(int nodes) : adj(nodes) {}

    int add(int u, int v, Amount capacity, Amount cost) {
        int a = static_cast<int>(adj[u].size());
        int b = static_cast<int>(adj[v].size());
        adj[u].push_back({v, b, capacity, cost});
        adj[v].push_back({u, a, 0, -cost});
        return a;
    }

    Amount remaining(int u, int index) const { return adj[u][index].capacity; }

    std::pair<Amount, Amount> solve(int source, int sink) {
        const Amount inf = std::numeric_limits<Amount>::max() / 4;
        const int n = static_cast<int>(adj.size());
        Amount total = 0, cost = 0;
        for (;;) {
            std::vector<Amount> dist(n, inf);
            std::vector<int> parent(n, -1), arc(n, -1);
            dist[source] = 0;
            // Reverse arcs can have negative cost, so use Bellman-Ford.
            for (int pass = 1; pass < n; ++pass) {
                bool changed = false;
                for (int u = 0; u < n; ++u) {
                    if (dist[u] == inf) continue;
                    for (int j = 0; j < static_cast<int>(adj[u].size()); ++j) {
                        const Edge& e = adj[u][j];
                        if (e.capacity && dist[u] + e.cost < dist[e.to]) {
                            dist[e.to] = dist[u] + e.cost;
                            parent[e.to] = u;
                            arc[e.to] = j;
                            changed = true;
                        }
                    }
                }
                if (!changed) break;
            }
            if (parent[sink] == -1) return {total, cost};
            Amount push = inf;
            for (int v = sink; v != source; v = parent[v])
                push = std::min(push, adj[parent[v]][arc[v]].capacity);
            for (int v = sink; v != source; v = parent[v]) {
                Edge& e = adj[parent[v]][arc[v]];
                e.capacity -= push;
                adj[v][e.reverse].capacity += push;
            }
            total += push;
            cost += push * dist[sink];
        }
    }
};

struct Lane {
    std::string warehouse, city;
    Amount capacity, cost;
    int index = -1;
};

struct Site { int id; Amount units; };
int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("usage: meridian scenario.txt");
    std::ifstream file(argv[1]);
    if (!file) throw std::runtime_error("cannot read scenario");
    std::map<std::string, Site> supply, demand;
    std::vector<Lane> lanes;
    std::set<std::pair<std::string, std::string>> seen;
    std::string line;
    int nodes = 2, number = 0;
    constexpr int source = 0, sink = 1;
    constexpr Amount limit = 1000000;
    while (std::getline(file, line)) {
        ++number;
        std::istringstream row(line.substr(0, line.find('#')));
        std::string kind, name, extra;
        if (!(row >> kind)) continue;
        auto invalid = [number]() { throw std::runtime_error("invalid line " + std::to_string(number)); };
        if (kind == "supply" || kind == "demand") {
            Amount units;
            auto& sites = kind == "supply" ? supply : demand;
            if (!(row >> name >> units) || units < 0 || units > limit ||
                sites.count(name) || nodes >= 202) invalid();
            sites[name] = {nodes++, units};
        } else if (kind == "lane") {
            Lane lane;
            if (!(row >> lane.warehouse >> lane.city >> lane.capacity >> lane.cost)
                || lane.capacity < 0 || lane.cost < 0 || lane.capacity > limit || lane.cost > limit
                || !seen.emplace(lane.warehouse, lane.city).second) invalid();
            lanes.push_back(lane);
        } else invalid();
        if (row >> extra) invalid();
    }
    if (supply.empty() || demand.empty()) throw std::runtime_error("missing supply or demand");
    Network graph(nodes);
    Amount requested = 0;
    for (const auto& [name, s] : supply) graph.add(source, s.id, s.units, 0);
    for (const auto& [name, d] : demand) {
        graph.add(d.id, sink, d.units, 0);
        requested += d.units;
    }
    for (auto& l : lanes) {
        if (!supply.count(l.warehouse) || !demand.count(l.city))
            throw std::runtime_error("unknown lane endpoint");
        l.index = graph.add(supply.at(l.warehouse).id, demand.at(l.city).id, l.capacity, l.cost);
    }
    auto [shipped, cost] = graph.solve(source, sink);
    std::cout << "shipped " << shipped << "\nunmet " << requested - shipped
              << "\ncost_inr " << cost << "\n";
    for (const auto& l : lanes) {
        auto used = l.capacity - graph.remaining(supply.at(l.warehouse).id, l.index);
        if (used) std::cout << "send " << l.warehouse << " " << l.city << " " << used << "\n";
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
