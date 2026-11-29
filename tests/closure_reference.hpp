#pragma once
#include "closure_kempe.hpp"
namespace l4c {
// Frozen vector/map reference search from commit 427a004, without packed keys
// or partition caching. Uses the current enumerator bounds for comparison.
inline ClosureSearch search_closure_reference(const Configuration& c,ClosureLimits limits={}){
    auto rings=boundary_orbits(c.ring);validate_abstract_case(c,rings.front());
    if(limits.rounds>64)throw std::invalid_argument("closure supports at most 64 rounds");
    std::map<std::vector<int>,std::size_t> index;
    for(std::size_t i=0;i<rings.size();++i)index.emplace(rings[i],i);
    ClosureSearch out;out.certificate.rows.resize(rings.size());bool base_unknown=false;
    for(std::size_t i=0;i<rings.size();++i){
        auto x=extend_boundary(c,rings[i],limits.nodes-out.nodes);out.nodes+=x.nodes;
        if(x.status==ExtensionStatus::extended){out.certificate.rows[i].level=0;out.certificate.rows[i].colors=std::move(x.colors);}
        if(x.status==ExtensionStatus::unknown)base_unknown=true;
    }
    if(closure_covered(out.certificate)==rings.size()){out.status=ClosureStatus::complete;return out;}
    for(std::size_t round=1;round<=limits.rounds;++round){
        // Synchronous rounds: targets may reference only the previous snapshot.
        auto previous=out.certificate.rows;std::size_t added=0;
        for(std::size_t i=0;i<rings.size();++i)if(previous[i].level<0){
            for(int b=1;b<4;++b){
                auto states=complementary_partitions(rings[i],0,b);auto [u,v]=complementary_pair(0,b);
                std::vector<ClosureLink> links;bool all=true;
                for(const auto& state:states){
                    bool found=false;
                    for(int second=0;second<2&&!found;++second){
                        const auto& p=second?state.second:state.first;
                        for(unsigned mask=0;mask<(1u<<partition_blocks(p));++mask){
                            if(out.moves==limits.moves)return out;
                            ++out.moves;
                            auto next=canonical_ring(swap_partition(rings[i],p,second?u:0,second?v:b,mask));
                            auto target=index.at(next);
                            if(previous[target].level>=0){links.push_back({second!=0,mask,target});found=true;break;}
                        }
                    }
                    if(!found){all=false;break;}
                }
                if(all){out.certificate.rows[i]={static_cast<int>(round),b,{},std::move(links)};++added;break;}
            }
        }
        out.rounds=round;
        if(closure_covered(out.certificate)==rings.size()){out.status=ClosureStatus::complete;return out;}
        if(added==0){out.status=base_unknown?ClosureStatus::unknown:ClosureStatus::fixed_point;return out;}
    }
    out.status=base_unknown?ClosureStatus::unknown:ClosureStatus::round_limit;return out;
}
}
