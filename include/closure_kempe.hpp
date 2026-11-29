#pragma once
#include "abstract_kempe.hpp"
#include "kempe_sequence.hpp"
#include <map>
namespace l4c {
inline std::vector<int> canonical_ring(const std::vector<int>& ring){
    std::vector<int> names(4,-1),out;int next=0;
    for(int a:ring){if(a<0||a>3)throw std::invalid_argument("invalid ring color");if(names[a]<0)names[a]=next++;out.push_back(names[a]);}
    return out;
}
inline std::vector<std::vector<int>> boundary_orbits(int r){
    if(r<3||r>10)throw std::invalid_argument("closure supports ring 3..10");
    std::vector<std::vector<int>> out;std::vector<int> ring(r,0);
    std::function<void(int,int)> visit=[&](int i,int highest){
        if(i==r){if(ring.back()!=ring.front())out.push_back(ring);return;}
        for(int a=0;a<=std::min(3,highest+1);++a)if(a!=ring[i-1]){ring[i]=a;visit(i+1,std::max(a,highest));}
    };visit(1,0);return out;
}
struct ClosureLink { bool second=false; unsigned mask=0; std::size_t target=0; };
struct ClosureRow {
    int level=-1,b=0; // 0: explicit extension; positive: strictly lower-rank targets
    std::vector<int> colors;
    std::vector<ClosureLink> links;
};
struct ClosureCertificate { std::vector<ClosureRow> rows; };
struct ClosureLimits { std::size_t rounds=64; std::uint64_t nodes=1000000,moves=5000000; };
enum class ClosureStatus { complete, fixed_point, round_limit, unknown };
struct ClosureSearch {
    ClosureStatus status=ClosureStatus::unknown;
    ClosureCertificate certificate;
    std::uint64_t nodes=0,moves=0;
    std::size_t rounds=0;
};
inline std::size_t closure_covered(const ClosureCertificate& x){
    return std::count_if(x.rows.begin(),x.rows.end(),[](const auto& row){return row.level>=0;});
}
inline ClosureSearch search_closure(const Configuration& c,ClosureLimits limits={}){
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
// A certificate is valid even if partial: only its nonnegative-rank rows make
// claims. Recompute all states and all targets; never call extension search.
inline bool verify_closure(const Configuration& c,const ClosureCertificate& proof){
    try{
        auto rings=boundary_orbits(c.ring);validate_abstract_case(c,rings.front());
        if(proof.rows.size()!=rings.size())return false;
        auto edges=configuration_edges(c);int n=static_cast<int>(c.rotation.size());
        for(std::size_t i=0;i<rings.size();++i){
            const auto& row=proof.rows[i];
            if(row.level < -1||row.level>static_cast<int>(rings.size()))return false;
            if(row.level==-1){if(!row.colors.empty()||!row.links.empty())return false;continue;}
            if(row.level==0){
                if(!row.links.empty()||!valid(n,edges,row.colors)||!std::equal(rings[i].begin(),rings[i].end(),row.colors.begin()))return false;
                continue;
            }
            if(row.b<1||row.b>3||!row.colors.empty())return false;
            auto states=complementary_partitions(rings[i],0,row.b);auto [u,v]=complementary_pair(0,row.b);
            if(row.links.size()!=states.size())return false;
            for(std::size_t k=0;k<states.size();++k){
                const auto& link=row.links[k];const auto& p=link.second?states[k].second:states[k].first;
                if(link.mask>=(1u<<partition_blocks(p))||link.target>=rings.size())return false;
                if(proof.rows[link.target].level<0||proof.rows[link.target].level>=row.level)return false;
                auto next=canonical_ring(swap_partition(rings[i],p,link.second?u:0,link.second?v:row.b,link.mask));
                if(next!=rings[link.target])return false;
            }
        }
        return true;
    }catch(const std::invalid_argument&){return false;}
}
// Convert the rank strategy into actual component swaps for a supplied host.
// Color normalization is bookkeeping only; no global recoloring is performed.
inline KempeSequence instantiate_closure(const KempeCase& initial,const ClosureCertificate& proof){
    if(!verify_closure(initial.configuration,proof))throw std::invalid_argument("invalid closure certificate");
    auto interior=validate_kempe_case(initial);auto current=initial;
    auto rings=boundary_orbits(initial.configuration.ring);KempeSequence record;
    while(true){
        std::vector<int> ring,actual_for_name;
        for(int i=0;i<initial.configuration.ring;++i){
            int a=current.colors[initial.map[i]];ring.push_back(a);
            if(std::find(actual_for_name.begin(),actual_for_name.end(),a)==actual_for_name.end())actual_for_name.push_back(a);
        }
        auto normalized=canonical_ring(ring);
        for(int a=0;a<4;++a)if(std::find(actual_for_name.begin(),actual_for_name.end(),a)==actual_for_name.end())actual_for_name.push_back(a);
        auto it=std::find(rings.begin(),rings.end(),normalized);
        if(it==rings.end())throw std::logic_error("boundary orbit missing");
        std::size_t id=static_cast<std::size_t>(it-rings.begin());const auto& row=proof.rows[id];
        if(row.level<0)throw std::invalid_argument("current boundary is not certified");
        if(row.level==0){
            record.final_colors=current.colors;
            for(int i=initial.configuration.ring;i<static_cast<int>(initial.map.size());++i)
                record.final_colors[initial.map[i]]=actual_for_name[row.colors[i]];
            if(!verify_kempe_sequence(initial,record))throw std::logic_error("closure instantiation replay failed");
            return record;
        }
        auto [u,v]=complementary_pair(0,row.b);
        auto project=[&](int a,int b){
            BoundaryPartition p(initial.configuration.ring,-1);int label=0;
            int aa=actual_for_name[a],bb=actual_for_name[b];if(aa>bb)std::swap(aa,bb);
            for(int i=0;i<initial.configuration.ring;++i)if(p[i]<0&&(normalized[i]==a||normalized[i]==b)){
                auto comp=exterior_component(current,interior,aa,bb,initial.map[i]);
                for(int j=0;j<initial.configuration.ring;++j)if(std::binary_search(comp.begin(),comp.end(),initial.map[j]))p[j]=label;
                ++label;
            }
            return p;
        };
        JointPartition actual{project(0,row.b),project(u,v)};
        auto states=complementary_partitions(normalized,0,row.b);auto state=std::find(states.begin(),states.end(),actual);
        if(state==states.end())throw std::logic_error("actual exterior missing from abstraction");
        const auto& link=row.links[static_cast<std::size_t>(state-states.begin())];
        const auto& p=link.second?actual.second:actual.first;
        int a=actual_for_name[link.second?u:0],b=actual_for_name[link.second?v:row.b];if(a>b)std::swap(a,b);
        for(int block=0;block<partition_blocks(p);++block)if(link.mask&(1u<<block)){
            int position=static_cast<int>(std::find(p.begin(),p.end(),block)-p.begin());int seed=initial.map[position];
            auto comp=exterior_component(current,interior,a,b,seed);
            record.steps.push_back({a,b,seed,comp});
            if(record.steps.size()>1024)throw std::invalid_argument("instantiated sequence exceeds 1024 steps");
            for(int x:comp)current.colors[x]=current.colors[x]==a?b:a;
        }
        std::vector<int> next;for(int i=0;i<initial.configuration.ring;++i)next.push_back(current.colors[initial.map[i]]);
        if(canonical_ring(next)!=rings[link.target]||proof.rows[link.target].level>=row.level)
            throw std::logic_error("closure rank did not decrease");
    }
}
}
