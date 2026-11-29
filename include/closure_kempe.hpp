#pragma once
#include "abstract_kempe.hpp"
#include "kempe_sequence.hpp"
#include <map>
#include <unordered_map>
#include <array>
namespace l4c {
inline std::vector<int> canonical_ring(const std::vector<int>& ring){
    std::vector<int> names(4,-1),out;int next=0;
    for(int a:ring){if(a<0||a>3)throw std::invalid_argument("invalid ring color");if(names[a]<0)names[a]=next++;out.push_back(names[a]);}
    return out;
}
inline std::vector<std::vector<int>> boundary_orbits(int r){
    if(r<3||r>max_enumerated_ring)throw std::invalid_argument("closure supports ring 3..11");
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
struct ClosureLimits { std::size_t rounds=64; std::uint64_t nodes=1000000,moves=50000000; std::size_t cache_bytes=64u*1024u*1024u; };
enum class ClosureStatus { complete, fixed_point, round_limit, unknown };
struct ClosureSearch {
    ClosureStatus status=ClosureStatus::unknown;
    ClosureCertificate certificate;
    std::uint64_t nodes=0,moves=0;
    std::size_t rounds=0,partition_builds=0,cache_hits=0,cache_peak_bytes=0;
};
inline std::size_t closure_covered(const ClosureCertificate& x){
    return std::count_if(x.rows.begin(),x.rows.end(),[](const auto& row){return row.level>=0;});
}
// Two bits per canonical color; four bits per block (15 denotes absent).
// Changing the supported ring bound requires revisiting both encodings.
static_assert(max_enumerated_ring<=15,"packed closure encodings require ring <= 15");
inline std::uint32_t ring_code(const std::vector<int>& ring){
    std::uint32_t code=0;
    for(std::size_t i=0;i<ring.size();++i)code|=static_cast<std::uint32_t>(ring[i])<<(2*i);
    return code;
}
inline std::uint64_t pack_partition(const BoundaryPartition& p){
    std::uint64_t code=0;
    for(std::size_t i=0;i<p.size();++i)code|=static_cast<std::uint64_t>(p[i]<0?15:p[i])<<(4*i);
    return code;
}
inline int packed_blocks(std::uint64_t p,int r){
    int highest=-1;for(int i=0;i<r;++i){int label=static_cast<int>((p>>(4*i))&15);if(label!=15)highest=std::max(highest,label);}return highest+1;
}
inline std::uint32_t swapped_ring_code(const std::vector<int>& ring,std::uint64_t p,int a,int b,unsigned mask){
    std::array<int,4> names{{-1,-1,-1,-1}};int next=0;std::uint32_t code=0;
    for(std::size_t i=0;i<ring.size();++i){
        int color=ring[i],block=static_cast<int>((p>>(4*i))&15);
        if(block!=15&&(mask&(1u<<block)))color=color==a?b:a;
        if(names[color]<0)names[color]=next++;
        code|=static_cast<std::uint32_t>(names[color])<<(2*i);
    }
    return code;
}
struct PackedJoint { std::uint64_t first,second; };
// Cache only affects search speed. Verification retains vector-based states,
// swaps and canonicalization. The limit counts packed payload, not process RSS.
class ClosurePartitionCache {
    const std::vector<std::vector<int>>& rings_;
    std::vector<std::vector<PackedJoint>> table_;
    std::vector<PackedJoint> scratch_;
    std::size_t limit_,bytes_=0;
public:
    std::size_t builds=0,hits=0,peak_bytes=0;
    ClosurePartitionCache(const std::vector<std::vector<int>>& rings,std::size_t limit):rings_(rings),table_(rings.size()*3),limit_(limit){}
    const std::vector<PackedJoint>& get(std::size_t id,int b){
        auto& entry=table_[id*3+static_cast<std::size_t>(b-1)];
        if(!entry.empty()){++hits;return entry;}
        auto states=complementary_partitions(rings_[id],0,b);++builds;
        std::vector<PackedJoint> packed;packed.reserve(states.size());
        for(const auto& state:states)packed.push_back({pack_partition(state.first),pack_partition(state.second)});
        std::size_t needed=packed.size()*sizeof(PackedJoint);
        if(needed>limit_){scratch_=std::move(packed);return scratch_;}
        if(needed>limit_-bytes_){for(auto& old:table_)std::vector<PackedJoint>().swap(old);bytes_=0;}
        entry=std::move(packed);bytes_+=needed;peak_bytes=std::max(peak_bytes,bytes_);return entry;
    }
};
inline ClosureSearch search_closure(const Configuration& c,ClosureLimits limits={}){
    auto rings=boundary_orbits(c.ring);validate_abstract_case(c,rings.front());
    if(limits.rounds>64)throw std::invalid_argument("closure supports at most 64 rounds");
    std::unordered_map<std::uint32_t,std::size_t> index;index.reserve(rings.size()*2);
    for(std::size_t i=0;i<rings.size();++i)index.emplace(ring_code(rings[i]),i);
    ClosurePartitionCache cache(rings,limits.cache_bytes);
    ClosureSearch out;out.certificate.rows.resize(rings.size());bool base_unknown=false;
    for(std::size_t i=0;i<rings.size();++i){
        auto x=extend_boundary(c,rings[i],limits.nodes-out.nodes);out.nodes+=x.nodes;
        if(x.status==ExtensionStatus::extended){out.certificate.rows[i].level=0;out.certificate.rows[i].colors=std::move(x.colors);}
        if(x.status==ExtensionStatus::unknown)base_unknown=true;
    }
    if(closure_covered(out.certificate)==rings.size()){out.status=ClosureStatus::complete;return out;}
    for(std::size_t round=1;round<=limits.rounds;++round){
        // Synchronous rounds: targets may reference only the previous snapshot.
        std::vector<int> previous;previous.reserve(rings.size());
        for(const auto& row:out.certificate.rows)previous.push_back(row.level);
        std::size_t added=0;
        for(std::size_t i=0;i<rings.size();++i)if(previous[i]<0){
            for(int b=1;b<4;++b){
                const auto& states=cache.get(i,b);
                out.partition_builds=cache.builds;out.cache_hits=cache.hits;out.cache_peak_bytes=cache.peak_bytes;
                auto [u,v]=complementary_pair(0,b);
                std::vector<ClosureLink> links;bool all=true;
                for(const auto& state:states){
                    bool found=false;
                    for(int second=0;second<2&&!found;++second){
                        const auto& p=second?state.second:state.first;
                        const unsigned masks=1u<<packed_blocks(p,c.ring);
                        for(unsigned mask=0;mask<masks;++mask){
                            if(out.moves==limits.moves)return out;
                            ++out.moves;
                            auto next=swapped_ring_code(rings[i],p,second?u:0,second?v:b,mask);
                            auto target=index.at(next);
                            if(previous[target]>=0){links.push_back({second!=0,mask,target});found=true;break;}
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
