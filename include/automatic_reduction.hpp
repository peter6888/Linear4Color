#pragma once
#include "reduction_stack.hpp"
namespace l4c {
enum class ReductionStop { no_match, layer_limit };
struct AutomaticColoring {
    std::vector<int> colors;
    std::size_t layers=0,smallest=0;
    ReductionStop stop=ReductionStop::no_match;
    Stats baseline_stats;
};
// One certified configuration; deterministic first accepted occurrence each round.
// This is a finite reduction heuristic with an explicit exponential fallback.
inline AutomaticColoring color_with_reduction(int n,const Edges& edges,
        const Configuration& c,const ClosureCertificate& proof,std::size_t max_layers=64){
    auto host=planar_embedding(n,edges);
    if(!verify_closure(c,proof)||closure_covered(proof)!=proof.rows.size())
        throw std::invalid_argument("automatic reduction requires a complete verified certificate");
    ReductionStack stack(std::move(host));AutomaticColoring out;
    while(stack.depth()<max_layers){
        const auto& current=stack.current_rotation();
        auto map=match_configuration(c,current,[&](const auto& m){return certifies_disk(c,current,m);});
        if(map.empty())break;
        stack.push(c,map,proof);
    }
    out.layers=stack.depth();out.smallest=stack.current_rotation().size();
    // Cap takes precedence: no additional search is run to establish exhaustion.
    if(out.layers==max_layers)out.stop=ReductionStop::layer_limit;
    Edges core;const auto& current=stack.current_rotation();
    for(int v=0;v<static_cast<int>(current.size());++v)for(int u:current[v])if(v<u)core.emplace_back(v,u);
    auto baseline=color(static_cast<int>(current.size()),core);out.baseline_stats=baseline.stats;
    out.colors=stack.recover(std::move(baseline.colors));
    if(!valid(n,edges,out.colors))throw std::logic_error("automatic reduction final verification failed");
    return out;
}
}
