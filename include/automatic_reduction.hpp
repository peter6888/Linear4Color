#pragma once
#include "reduction_stack.hpp"
namespace l4c {
enum class ReductionStop { no_match, layer_limit };
struct AutomaticColoring {
    std::vector<int> colors;
    std::size_t layers=0,smallest=0;
    ReductionStop stop=ReductionStop::no_match;
    Stats baseline_stats;
    std::vector<std::size_t> selected_candidates;
};
struct CertifiedConfiguration { Configuration configuration; ClosureCertificate certificate; };
// Ordered candidates; restart scanning after each accepted occurrence.
// This is a finite reduction heuristic with an explicit exponential fallback.
inline AutomaticColoring color_with_reductions(int n,const Edges& edges,
        const std::vector<CertifiedConfiguration>& candidates,std::size_t max_layers=64){
    auto host=planar_embedding(n,edges);
    for(const auto& candidate:candidates)
        if(!verify_closure(candidate.configuration,candidate.certificate)||
           closure_covered(candidate.certificate)!=candidate.certificate.rows.size())
            throw std::invalid_argument("automatic reduction requires complete verified certificates");
    ReductionStack stack(std::move(host));AutomaticColoring out;
    while(stack.depth()<max_layers){
        const auto& current=stack.current_rotation();
        bool found=false;
        for(std::size_t i=0;i<candidates.size();++i){
            const auto& candidate=candidates[i];const auto& c=candidate.configuration;
            auto map=match_configuration(c,current,[&](const auto& m){return certifies_disk(c,current,m);});
            if(map.empty())continue;
            stack.push(c,map,candidate.certificate);out.selected_candidates.push_back(i);found=true;break;
        }
        if(!found)break;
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
inline AutomaticColoring color_with_reduction(int n,const Edges& edges,
        const Configuration& c,const ClosureCertificate& proof,std::size_t max_layers=64){
    return color_with_reductions(n,edges,{{c,proof}},max_layers);
}
}
