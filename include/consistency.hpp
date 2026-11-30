#pragma once
#include "planar_pairings.hpp"
namespace l4c {
inline constexpr int max_consistency_ring = 12;
inline std::vector<std::vector<int>> edge_boundary_states(int ring){
    if(ring<3||ring>max_consistency_ring)throw std::invalid_argument("consistency pilot supports ring 3..12");
    std::set<std::vector<int>> states;
    for(const auto& colors:boundary_orbits(ring))states.insert(canonical_edge_colors(boundary_edge_colors(colors)));
    return {states.begin(),states.end()};
}
enum class ConsistencyStatus { complete, fixed_point, round_limit, budget_limit };
struct ConsistencyLimits { std::size_t rounds=64;std::uint64_t pairings=1000000; };
struct ConsistencyResult {
    ConsistencyStatus status=ConsistencyStatus::round_limit;
    std::vector<int> ranks; // -1 unresolved; 0 caller-supplied seed
    std::size_t rounds=0;
    std::uint64_t pairings=0;
};
// Pure finite closure: caller seeds are assumptions, NOT verified extensions.
// Rule: exists fixed color, forall planar matching, exists feasible target.
inline ConsistencyResult consistency_closure(int ring,const std::vector<bool>& seeds,ConsistencyLimits limits={}){
    auto states=edge_boundary_states(ring);
    if(seeds.size()!=states.size())throw std::invalid_argument("seed count mismatch");
    std::map<std::vector<int>,std::size_t> index;
    for(std::size_t i=0;i<states.size();++i)index.emplace(states[i],i);
    ConsistencyResult out;out.ranks.assign(states.size(),-1);
    for(std::size_t i=0;i<seeds.size();++i)if(seeds[i])out.ranks[i]=0;
    auto complete=[&](){return std::find(out.ranks.begin(),out.ranks.end(),-1)==out.ranks.end();};
    if(complete()){out.status=ConsistencyStatus::complete;return out;}
    for(std::size_t round=1;round<=limits.rounds;++round){
        auto next=out.ranks;bool added=false;
        for(std::size_t i=0;i<states.size();++i)if(out.ranks[i]<0){
            for(int fixed=1;fixed<=3;++fixed){
                int endpoints=0;for(int color:states[i])endpoints+=color!=fixed;
                bool all=true;
                for(const auto& matching:planar_endpoint_matchings(endpoints)){
                    if(out.pairings==limits.pairings){out.status=ConsistencyStatus::budget_limit;return out;}
                    ++out.pairings;bool any=false;
                    for(const auto& target:pairing_targets(states[i],fixed,matching))
                        if(out.ranks[index.at(target)]>=0){any=true;break;}
                    if(!any){all=false;break;}
                }
                if(all){next[i]=static_cast<int>(round);added=true;break;}
            }
        }
        out.ranks=std::move(next);out.rounds=round;
        if(complete()){out.status=ConsistencyStatus::complete;return out;}
        if(!added){out.status=ConsistencyStatus::fixed_point;return out;}
    }
    return out;
}
}
