#pragma once
#include "planar_pairings.hpp"
namespace l4c {
inline constexpr int max_consistency_ring = 14;
static_assert(2*max_consistency_ring<=32,"packed consistency states require two bits per edge");
inline std::vector<std::vector<int>> edge_boundary_states(int ring){
    if(ring<3||ring>max_consistency_ring)throw std::invalid_argument("consistency pilot supports ring 3..14");
    std::vector<std::vector<int>> states;
    std::vector<int> state(ring,1);
    // Enumerate restricted-growth color labels in ascending order. The last
    // edge is determined by the XOR of the preceding edges.
    const auto visit=[&](const auto& self,int position,int highest,int parity)->void {
        const int limit=std::min(3,highest+1);
        if(position==ring-1){
            if(parity>0&&parity<=limit){state[position]=parity;states.push_back(state);}
            return;
        }
        for(int color=1;color<=limit;++color){
            state[position]=color;
            self(self,position+1,std::max(highest,color),parity^color);
        }
    };
    visit(visit,1,1,1);
    return states;
}
enum class ConsistencyStatus { complete, fixed_point, round_limit, budget_limit };
struct ConsistencyLimits { std::size_t rounds=64;std::uint64_t pairings=1000000; };
struct ConsistencyResult {
    ConsistencyStatus status=ConsistencyStatus::round_limit;
    std::vector<int> ranks; // -1 unresolved; 0 caller-supplied seed
    std::size_t rounds=0;
    std::uint64_t pairings=0;
};
namespace detail {
inline const std::vector<EndpointMatching>& consistency_matchings(int endpoints){
    static const auto table=[] {
        std::array<std::vector<EndpointMatching>,max_consistency_ring/2+1> matchings;
        for(std::size_t pairs=0;pairs<matchings.size();++pairs)
            matchings[pairs]=planar_endpoint_matchings(static_cast<int>(2*pairs));
        return matchings;
    }();
    return table.at(endpoints/2);
}

// The index contains every global relabeling of each canonical state. A
// packed swap can therefore look up its canonical state without allocating
// a vector or normalizing the colors on every target visit.
class ConsistencyTargetIndex {
    std::vector<std::uint32_t> states_;
    std::unordered_map<std::uint32_t,std::size_t> index_;
public:
    struct Endpoints {
        std::array<int,max_consistency_ring> offsets{};
        int count=0;
    };

    explicit ConsistencyTargetIndex(const std::vector<std::vector<int>>& states){
        constexpr int permutations[][4]={{0,1,2,3},{0,1,3,2},{0,2,1,3},
                                         {0,2,3,1},{0,3,1,2},{0,3,2,1}};
        states_.reserve(states.size());
        index_.reserve(states.size()*6);
        for(const auto& state:states){
            for(const auto& permutation:permutations){
                std::uint32_t code=0;
                for(std::size_t i=0;i<state.size();++i)
                    code|=static_cast<std::uint32_t>(permutation[state[i]])<<(2*i);
                index_.emplace(code,states_.size());
            }
            states_.push_back(ring_code(state));
        }
    }

    static Endpoints endpoints(const std::vector<int>& state,int fixed){
        Endpoints result;
        for(int i=0;i<static_cast<int>(state.size());++i)
            if(state[i]!=fixed)result.offsets[result.count++]=2*i;
        return result;
    }

    // Only one of each complementary pair of swap subsets is needed. Leave
    // the pair containing endpoint zero unswapped, as in pairing_targets.
    template<class Predicate>
    bool any_target(std::size_t source,int fixed,const Endpoints& endpoints,
                    const EndpointMatching& matching,Predicate&& predicate) const {
        std::array<std::uint32_t,1u<<(max_consistency_ring/2-1)> codes;
        codes[0]=states_[source];
        if(predicate(source))return true;
        std::size_t count=1;
        for(int i=1;i<endpoints.count;++i){
            int other=matching[i];
            if(i>=other)continue;
            const auto color=static_cast<std::uint32_t>(fixed);
            const auto change=(color<<endpoints.offsets[i])|(color<<endpoints.offsets[other]);
            for(std::size_t j=0;j<count;++j){
                const auto target=codes[j]^change;
                if(predicate(index_.at(target)))return true;
                codes[count+j]=target;
            }
            count*=2;
        }
        return false;
    }
};
}
// Pure finite closure: caller seeds are assumptions, NOT verified extensions.
// Rule: exists fixed color, forall planar matching, exists feasible target.
inline ConsistencyResult consistency_closure(int ring,const std::vector<bool>& seeds,ConsistencyLimits limits={}){
    auto states=edge_boundary_states(ring);
    if(seeds.size()!=states.size())throw std::invalid_argument("seed count mismatch");
    ConsistencyResult out;out.ranks.assign(states.size(),-1);
    for(std::size_t i=0;i<seeds.size();++i)if(seeds[i])out.ranks[i]=0;
    auto complete=[&](){return std::find(out.ranks.begin(),out.ranks.end(),-1)==out.ranks.end();};
    if(complete()){out.status=ConsistencyStatus::complete;return out;}
    const detail::ConsistencyTargetIndex targets(states);
    // A matching with a feasible target remains satisfied in later rounds.
    // The largest table has at most C_9 entries, which fit in a 16-bit count.
    std::vector<std::array<std::uint16_t,3>> satisfied(states.size());
    for(std::size_t round=1;round<=limits.rounds;++round){
        auto next=out.ranks;bool added=false;
        for(std::size_t i=0;i<states.size();++i)if(out.ranks[i]<0){
            for(int fixed=1;fixed<=3;++fixed){
                const auto endpoints=targets.endpoints(states[i],fixed);
                const auto& matchings=detail::consistency_matchings(endpoints.count);
                auto& prefix=satisfied[i][fixed-1];
                // Charge cached matches so existing budget cutoffs still
                // discard the same interrupted round.
                if(prefix>limits.pairings-out.pairings){
                    out.pairings=limits.pairings;out.status=ConsistencyStatus::budget_limit;return out;
                }
                out.pairings+=prefix;
                while(prefix<matchings.size()){
                    if(out.pairings==limits.pairings){out.status=ConsistencyStatus::budget_limit;return out;}
                    ++out.pairings;
                    const bool any=targets.any_target(i,fixed,endpoints,matchings[prefix],
                        [&](std::size_t target){return out.ranks[target]>=0;});
                    if(!any)break;
                    ++prefix;
                }
                if(prefix==matchings.size()){next[i]=static_cast<int>(round);added=true;break;}
            }
        }
        out.ranks=std::move(next);out.rounds=round;
        if(complete()){out.status=ConsistencyStatus::complete;return out;}
        if(!added){out.status=ConsistencyStatus::fixed_point;return out;}
    }
    return out;
}
}
