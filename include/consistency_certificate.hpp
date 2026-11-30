#pragma once
#include "configuration_consistency.hpp"
namespace l4c {
struct ConsistencyRow {
    int rank=-1,fixed=0;
    std::vector<int> colors;
    std::vector<std::size_t> targets; // one target per ordered planar matching
};
struct ConsistencyCertificate { std::vector<ConsistencyRow> rows; };
// Search-free replay. Rebuild state/matching coverage; validate every target and
// strictly decreasing rank. Partial records make claims only for rank >= 0.
inline bool verify_consistency_certificate(const Configuration& c,const ConsistencyCertificate& proof){
    try{
        auto states=edge_boundary_states(c.ring);
        validate_abstract_case(c,boundary_vertex_colors(states.front()));
        if(proof.rows.size()!=states.size())return false;
        for(std::size_t i=0;i<states.size();++i){
            const auto& row=proof.rows[i];
            if(row.rank < -1||row.rank>static_cast<int>(states.size()))return false;
            if(row.rank<0){if(row.fixed||!row.colors.empty()||!row.targets.empty())return false;continue;}
            if(row.rank==0){
                if(row.fixed||!row.targets.empty()||!verifies_extension_seed(c,states[i],row.colors))return false;
                continue;
            }
            if(row.fixed<1||row.fixed>3||!row.colors.empty())return false;
            int endpoints=0;for(int a:states[i])endpoints+=a!=row.fixed;
            auto matchings=planar_endpoint_matchings(endpoints);
            if(row.targets.size()!=matchings.size())return false;
            for(std::size_t k=0;k<matchings.size();++k){
                auto target=row.targets[k];if(target>=states.size())return false;
                int rank=proof.rows[target].rank;if(rank<0||rank>=row.rank)return false;
                auto reachable=pairing_targets(states[i],row.fixed,matchings[k]);
                if(!std::binary_search(reachable.begin(),reachable.end(),states[target]))return false;
            }
        }
        return true;
    }catch(const std::invalid_argument&){return false;}
}
inline ConsistencyCertificate make_consistency_certificate(const Configuration& c,const ConfigurationConsistency& search){
    auto states=edge_boundary_states(c.ring);
    if(search.closure.ranks.size()!=states.size()||search.extensions.size()!=states.size())
        throw std::invalid_argument("consistency search size mismatch");
    ConsistencyCertificate proof;proof.rows.resize(states.size());
    for(std::size_t i=0;i<states.size();++i){
        auto& row=proof.rows[i];row.rank=search.closure.ranks[i];
        if(row.rank<0)continue;
        if(row.rank==0){row.colors=search.extensions[i].colors;continue;}
        bool found=false;
        for(int fixed=1;fixed<=3&&!found;++fixed){
            int endpoints=0;for(int a:states[i])endpoints+=a!=fixed;
            std::vector<std::size_t> links;bool all=true;
            for(const auto& matching:planar_endpoint_matchings(endpoints)){
                bool hit=false;
                for(const auto& target:pairing_targets(states[i],fixed,matching)){
                    auto j=static_cast<std::size_t>(std::lower_bound(states.begin(),states.end(),target)-states.begin());
                    if(j<states.size()&&states[j]==target&&search.closure.ranks[j]>=0&&search.closure.ranks[j]<row.rank){links.push_back(j);hit=true;break;}
                }
                if(!hit){all=false;break;}
            }
            if(all){row.fixed=fixed;row.targets=std::move(links);found=true;}
        }
        if(!found)throw std::invalid_argument("rank has no lower-rank strategy");
    }
    if(!verify_consistency_certificate(c,proof))throw std::invalid_argument("invalid generated consistency certificate");
    return proof;
}
}
