#include "planar_pairings.hpp"
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("pairing targets test failed");}
// Slow oracle: full subset enumeration and all six color permutations.
std::vector<int> normalize(const std::vector<int>& colors){
    std::vector<int> permutation{1,2,3},best;
    do{auto candidate=colors;for(int& a:candidate)a=permutation[a-1];
       if(best.empty()||candidate<best)best=candidate;
    }while(std::next_permutation(permutation.begin(),permutation.end()));return best;
}
int main(){
    std::size_t cases=0;
    for(int r=3;r<=10;++r)for(const auto& ring:boundary_orbits(r)){
        auto edges=boundary_edge_colors(ring);
        for(int fixed=1;fixed<=3;++fixed){
            std::vector<int> endpoints;for(int i=0;i<r;++i)if(edges[i]!=fixed)endpoints.push_back(i);
            for(const auto& partner:planar_endpoint_matchings(endpoints.size())){
                std::vector<std::pair<int,int>> pairs;for(int i=0;i<static_cast<int>(partner.size());++i)if(i<partner[i])pairs.emplace_back(i,partner[i]);
                std::set<std::vector<int>> expected;
                for(unsigned mask=0;mask<(1u<<pairs.size());++mask){
                    auto changed=edges;for(std::size_t k=0;k<pairs.size();++k)if(mask&(1u<<k)){
                        auto [a,b]=pairs[k];
                        for(int endpoint:{a,b})for(int color=1;color<=3;++color)
                            if(color!=fixed&&color!=edges[endpoints[endpoint]])changed[endpoints[endpoint]]=color;
                    }
                    expected.insert(normalize(changed));
                }
                auto actual=pairing_targets(edges,fixed,partner);
                check(std::set<std::vector<int>>(actual.begin(),actual.end())==expected);
                for(const auto& target:actual)check(boundary_edge_colors(boundary_vertex_colors(target)).size()==edges.size());
                ++cases;
            }
        }
    }
    for(auto bad:std::vector<EndpointMatching>{{1,0},{1,0,3,9},{2,3,0,1}}){
        bool rejected=false;try{pairing_targets({1,1,1,1},2,bad);}catch(const std::invalid_argument&){rejected=true;}check(rejected);
    }
    std::cout<<"pairing target oracle cases="<<cases<<" verified\n";
}
