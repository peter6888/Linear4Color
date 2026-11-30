#pragma once
#include <cstdint>
#include <utility>
#include <vector>
#include <functional>
#include <limits>
namespace l4c {
using Edge=std::pair<int,int>;
using Edges=std::vector<Edge>;
using Adj=std::vector<std::vector<int>>;
struct Stats {
    std::uint64_t peeled=0, core=0, search_nodes=0, kempe_searches=0, kempe_swaps=0, kempe_edge_scans=0;
};
struct Result { std::vector<int> colors; Stats stats; };
// Requires a simple planar graph, vertices 0..n-1. Throws for invalid/nonplanar input.
Result color(int n, const Edges& edges);
enum class SolveStatus { success, node_limit, cancelled };
struct SolveLimits {
    std::uint64_t search_nodes=std::numeric_limits<std::uint64_t>::max();
    std::function<bool()> cancelled;
};
struct ControlledResult { SolveStatus status=SolveStatus::success; Result result; };
// Cooperative checkpoints; node budget counts DSATUR assignments only.
// On interruption colors is empty. Invalid input/callback exceptions propagate.
ControlledResult color_controlled(int n,const Edges& edges,const SolveLimits& limits={});
Adj planar_embedding(int n, const Edges& edges);
bool valid(int n, const Edges& edges, const std::vector<int>& colors);
// Restore an uncolored vertex with <=4 colored neighbors, in embedding order.
// -1 denotes an inactive vertex. Requires a proper partial coloring and planar rotation.
void restore_vertex(const Adj& rotation, int v, std::vector<int>& colors, Stats& stats);
// Apply a batch of simultaneous Kempe swaps for ONE fixed color pair.
// Each seed selects its entire component; duplicates select the same component once.
void kempe_batch(const Adj& adj, std::vector<int>& colors, int a, int b, const std::vector<int>& seeds);
Edges stacked_triangulation(int n, std::uint64_t seed);
}
