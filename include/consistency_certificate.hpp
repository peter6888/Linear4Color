#pragma once
#include "configuration_consistency.hpp"
namespace l4c {
struct ConsistencyRow {
    int rank=-1,fixed=0;
    std::vector<int> colors;
    std::vector<std::size_t> targets; // one target per ordered planar matching
};
struct ConsistencyCertificate { std::vector<ConsistencyRow> rows; };
namespace detail {
// Try each inverse global relabeling, then check the claimed swap directly.
// Every fixed edge stays the same and both endpoints of a pair must agree.
inline bool verifies_pairing_target(const std::vector<int>& source,const std::vector<int>& target,
        int fixed,const std::vector<int>& endpoints,const EndpointMatching& matching){
    std::array<int,3> labels{1,2,3};
    do{
        bool valid=true;
        for(std::size_t i=0;i<source.size()&&valid;++i)
            if(source[i]==fixed)valid=labels[target[i]-1]==fixed;
        for(std::size_t i=0;i<endpoints.size()&&valid;++i){
            const auto partner=static_cast<std::size_t>(matching[i]);
            if(i>=partner)continue;
            const int a=endpoints[i],b=endpoints[partner];
            const int left=source[a]^labels[target[a]-1];
            const int right=source[b]^labels[target[b]-1];
            valid=(left==0||left==fixed)&&left==right;
        }
        if(valid)return true;
    }while(std::next_permutation(labels.begin(),labels.end()));
    return false;
}
}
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
            std::vector<int> endpoints;
            for(int edge=0;edge<c.ring;++edge)if(states[i][edge]!=row.fixed)endpoints.push_back(edge);
            const auto& matchings=detail::consistency_matchings(static_cast<int>(endpoints.size()));
            if(row.targets.size()!=matchings.size())return false;
            for(std::size_t k=0;k<matchings.size();++k){
                auto target=row.targets[k];if(target>=states.size())return false;
                int rank=proof.rows[target].rank;if(rank<0||rank>=row.rank)return false;
                if(!detail::verifies_pairing_target(states[i],states[target],row.fixed,endpoints,matchings[k]))return false;
            }
        }
        return true;
    }catch(const std::invalid_argument&){return false;}
}
inline ConsistencyCertificate make_consistency_certificate(const Configuration& c,const ConfigurationConsistency& search){
    auto states=edge_boundary_states(c.ring);
    if(search.closure.ranks.size()!=states.size()||search.extensions.size()!=states.size())
        throw std::invalid_argument("consistency search size mismatch");
    const detail::ConsistencyTargetIndex targets(states);
    ConsistencyCertificate proof;proof.rows.resize(states.size());
    for(std::size_t i=0;i<states.size();++i){
        auto& row=proof.rows[i];row.rank=search.closure.ranks[i];
        if(row.rank<0)continue;
        if(row.rank==0){row.colors=search.extensions[i].colors;continue;}
        bool found=false;
        for(int fixed=1;fixed<=3&&!found;++fixed){
            const auto endpoints=targets.endpoints(states[i],fixed);
            std::vector<std::size_t> links;bool all=true;
            for(const auto& matching:detail::consistency_matchings(endpoints.count)){
                auto first=states.size();
                targets.any_target(i,fixed,endpoints,matching,[&](std::size_t target){
                    const int rank=search.closure.ranks[target];
                    if(rank>=0&&rank<row.rank)first=std::min(first,target);
                    return false;
                });
                if(first==states.size()){all=false;break;}
                links.push_back(first);
            }
            if(all){row.fixed=fixed;row.targets=std::move(links);found=true;}
        }
        if(!found)throw std::invalid_argument("rank has no lower-rank strategy");
    }
    if(!verify_consistency_certificate(c,proof))throw std::invalid_argument("invalid generated consistency certificate");
    return proof;
}
}
