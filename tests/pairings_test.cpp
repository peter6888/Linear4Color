#include "planar_pairings.hpp"
#include <set>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("pairings test failed");}
int main(){
    const int catalan[]{1,1,2,5,14,42,132,429,1430,4862};
    for(int k=0;k<=9;++k){
        auto matches=planar_endpoint_matchings(2*k);check(matches.size()==static_cast<std::size_t>(catalan[k]));
        check(std::set<EndpointMatching>(matches.begin(),matches.end()).size()==matches.size());
        for(const auto& p:matches)for(int i=0;i<2*k;++i){
            check(p[i]>=0&&p[i]<2*k&&p[i]!=i&&p[p[i]]==i);
            for(int j=i+1;j<2*k;++j)check(!(i<j&&j<p[i]&&p[i]<p[j]));
        }
    }
    for(int r=3;r<=10;++r)for(const auto& ring:boundary_orbits(r))
        check(boundary_vertex_colors(boundary_edge_colors(ring))==ring);
    bool rejected=false;try{planar_endpoint_matchings(3);}catch(const std::invalid_argument&){rejected=true;}check(rejected);
    rejected=false;try{boundary_vertex_colors({1,1,1});}catch(const std::invalid_argument&){rejected=true;}check(rejected);
    std::cout<<"Catalan matchings through 18 endpoints and boundary bijection through ring 10 verified\n";
}
