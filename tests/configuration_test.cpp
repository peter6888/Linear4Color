#include "configuration.hpp"
#include <sstream>
#include <iostream>
using namespace l4c;
void require(bool b){if(!b)throw std::runtime_error("configuration test failed");}
int main(){
    // D0000 from near-linear-4ct/reducible-configurations, MIT, copyright 2026 Yuta Inoue.
    std::istringstream in("10 6\n7 5 4 5 10 8 3\n8 5 3 7 10 9 2\n9 5 2 8 10 6 1\n10 5 6 9 8 7 5\n");
    auto c=read_configuration(in);
    Edges e;
    for(int i=0;i<c.ring;++i)e.emplace_back(i,(i+1)%c.ring);
    for(int i=c.ring;i<10;++i)for(int j:c.rotation[i])if(j<i)e.emplace_back(i,j);
    auto host=planar_embedding(10,e);
    auto m=match_configuration(c,host);require(m.size()==10);
    // Vertex permutation and mirrored rotation.
    for(auto& edge:e){edge.first=9-edge.first;edge.second=9-edge.second;}
    host=planar_embedding(10,e);for(auto& row:host)std::reverse(row.begin(),row.end());
    require(match_configuration(c,host).size()==10);
    // Remove a required edge: no occurrence with 10 vertices remains.
    e.pop_back();require(match_configuration(c,planar_embedding(10,e)).empty());
    require(match_configuration(c,planar_embedding(4,stacked_triangulation(4,0))).empty());
    std::istringstream bad("4 3\n4 3 1 1 2\n");
    bool rejected=false;try{read_configuration(bad);}catch(const std::invalid_argument&){rejected=true;}require(rejected);
    std::cout<<"configuration checks passed\n";
}
