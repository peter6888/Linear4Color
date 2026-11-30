#include "consistency_certificate.hpp"
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("consistency test failed");}
int main(){
    // Independent lattice oracle: intersect ALL rule-closed supersets of seeds,
    // instead of running an iterative closure algorithm. Transitions separately
    // tested against full subset/color-permutation enumeration.
    for(int ring=3;ring<=5;++ring){
        auto states=edge_boundary_states(ring);unsigned n=states.size(),full=(1u<<n)-1;
        std::vector<unsigned> closed;
        for(unsigned mask=0;mask<=full;++mask){
            bool stable=true;
            for(unsigned i=0;i<n&&stable;++i)if(!(mask&(1u<<i)))for(int fixed=1;fixed<=3;++fixed){
                int endpoints=0;for(int a:states[i])endpoints+=a!=fixed;bool all=true;
                for(const auto& p:planar_endpoint_matchings(endpoints)){
                    bool hit=false;
                    for(const auto& target:pairing_targets(states[i],fixed,p)){
                        auto j=std::find(states.begin(),states.end(),target)-states.begin();
                        if(mask&(1u<<j))hit=true;
                    }
                    if(!hit){all=false;break;}
                }
                if(all){stable=false;break;}
            }
            if(stable)closed.push_back(mask);
        }
        for(unsigned seed=0;seed<=full;++seed){
            unsigned expected=full;for(auto mask:closed)if((mask&seed)==seed)expected&=mask;
            std::vector<bool> input(n);for(unsigned i=0;i<n;++i)input[i]=seed&(1u<<i);
            auto result=consistency_closure(ring,input);unsigned actual=0;
            for(unsigned i=0;i<n;++i)if(result.ranks[i]>=0)actual|=1u<<i;
            check(actual==expected);check(result.status==(actual==full?ConsistencyStatus::complete:ConsistencyStatus::fixed_point));
        }
    }
    for(int ring=3;ring<=max_enumerated_ring;++ring){
        std::set<std::vector<int>> legacy;
        for(const auto& state:boundary_orbits(ring))legacy.insert(canonical_edge_colors(boundary_edge_colors(state)));
        check(edge_boundary_states(ring)==std::vector<std::vector<int>>(legacy.begin(),legacy.end()));
    }
    check(edge_boundary_states(13).size()==66430);
    check(edge_boundary_states(14).size()==199291);
    check(edge_boundary_states(9).size()==820);
    check(edge_boundary_states(10).size()==2461);
    check(edge_boundary_states(11).size()==7381);
    const auto ring12=edge_boundary_states(12);
    check(ring12.size()==22144);
    const detail::ConsistencyTargetIndex targets(ring12);
    const std::vector<int> alternating{1,2,1,2,1,2,1,2,1,2,1,2};
    const auto source=std::lower_bound(ring12.begin(),ring12.end(),alternating);
    check(source!=ring12.end()&&*source==alternating);
    const auto endpoints=targets.endpoints(alternating,3);
    const std::vector<int> all_endpoints{0,1,2,3,4,5,6,7,8,9,10,11};
    for(const auto& matching:planar_endpoint_matchings(endpoints.count)){
        std::set<std::vector<int>> actual;
        targets.any_target(source-ring12.begin(),3,endpoints,matching,[&](std::size_t target){
            actual.insert(ring12[target]);return false;
        });
        const auto expected=pairing_targets(alternating,3,matching);
        check(actual==std::set<std::vector<int>>(expected.begin(),expected.end()));
        for(const auto& target:ring12)
            check(detail::verifies_pairing_target(alternating,target,3,all_endpoints,matching)==
                  std::binary_search(expected.begin(),expected.end(),target));
    }
    auto states=edge_boundary_states(6);std::vector<bool> seeds(states.size(),false);
    for(const auto& state:states)for(int fixed=1;fixed<=3;++fixed){
        std::vector<int> positions;
        for(std::size_t i=0;i<state.size();++i)if(state[i]!=fixed)positions.push_back(static_cast<int>(i));
        for(const auto& matching:planar_endpoint_matchings(positions.size())){
            const auto expected=pairing_targets(state,fixed,matching);
            for(const auto& target:states)
                check(detail::verifies_pairing_target(state,target,fixed,positions,matching)==
                      std::binary_search(expected.begin(),expected.end(),target));
        }
    }
    auto limited=consistency_closure(6,seeds,{64,0});check(limited.status==ConsistencyStatus::budget_limit&&limited.rounds==0&&limited.pairings==0);
    check(consistency_closure(6,seeds,{0,100}).status==ConsistencyStatus::round_limit);
    std::fill(seeds.begin(),seeds.end(),true);check(consistency_closure(6,seeds,{0,0}).status==ConsistencyStatus::complete);
    bool rejected=false;try{consistency_closure(6,{});}catch(const std::invalid_argument&){rejected=true;}check(rejected);
    std::cout<<"least fixed point matches all closed supersets for every seed set at rings 3..5\n";
}
