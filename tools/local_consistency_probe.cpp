#include "configuration_consistency.hpp"
#include <fstream>
#include <set>
#include <iostream>
int main(int argc,char** argv){
    if(argc!=3)return 1;std::ifstream input(argv[1]);auto c=l4c::read_configuration(input);
    if(c.ring<4||c.ring>8)throw std::invalid_argument("probe supports ring 4..8");
    auto edges=l4c::configuration_edges(c);auto host=l4c::planar_embedding(c.rotation.size(),edges);
    std::set<std::pair<int,int>> visited;std::vector<std::vector<int>> faces;int outer=0;
    for(int v=0;v<static_cast<int>(host.size());++v)for(int u:host[v])if(!visited.count({v,u})){
        int a=v,b=u;std::vector<int> face;
        do{if(!visited.insert({a,b}).second)throw std::runtime_error("invalid face orbit");face.push_back(a);
            auto at=std::find(host[b].begin(),host[b].end(),a)-host[b].begin();int next=host[b][(at+1)%host[b].size()];a=b;b=next;
        }while(a!=v||b!=u);
        std::set<int> vertices(face.begin(),face.end());bool boundary=face.size()==static_cast<std::size_t>(c.ring);
        for(int i=0;i<c.ring;++i)boundary=boundary&&vertices.count(i);
        if(boundary){++outer;continue;}
        if(face.size()!=3)throw std::runtime_error("nontriangular bounded face");faces.push_back(face);
    }
    if(outer!=1||faces.size()!=2*c.rotation.size()-c.ring-2)throw std::runtime_error("unexpected face count");
    std::map<std::pair<int,int>,int> ids;
    auto edge_id=[&](int a,int b){if(a>b)std::swap(a,b);auto key=std::make_pair(a,b);if(!ids.count(key))ids[key]=ids.size();return ids.at(key);};
    for(int i=0;i<c.ring;++i)edge_id(i,(i+1)%c.ring);
    std::ofstream dual(argv[2]);dual<<faces.size()<<' '<<c.ring<<'\n';
    for(auto& face:faces)dual<<edge_id(face[0],face[1])<<' '<<edge_id(face[1],face[2])<<' '<<edge_id(face[2],face[0])<<'\n';
    auto result=l4c::check_configuration_consistency(c);if(result.unknown)throw std::runtime_error("incomplete extension census");auto states=l4c::edge_boundary_states(c.ring);
    for(std::size_t i=0;i<states.size();++i){for(int a:states[i])std::cout<<a;std::cout<<' '<<(result.extensions[i].status==l4c::ExtensionStatus::extended)<<' '<<(result.closure.ranks[i]>=0)<<'\n';}
}
