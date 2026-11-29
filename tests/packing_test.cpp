#include "configuration_packing.hpp"
#include <sstream>
#include <set>
using namespace l4c;
void require(bool ok){if(!ok) throw std::runtime_error("packing test failed");}
int main(){
    std::istringstream in("10 6\n7 5 4 5 10 8 3\n8 5 3 7 10 9 2\n9 5 2 8 10 6 1\n10 5 6 9 8 7 5\n");
    auto c=read_configuration(in);auto base=configuration_edges(c);
    for(bool bridge:{false,true}){
        Edges edges;
        for(int offset:{0,10,20}) for(auto [u,v]:base) edges.emplace_back(u+offset,v+offset);
        if(bridge) edges.emplace_back(0,10);
        auto host=planar_embedding(30,edges);
        ConfigurationPacking packing(host);
        std::vector<std::vector<int>> selected;
        while(true){
            auto m=packing.take(c);if(m.empty()) break;
            require(certifies_disk(c,host,m));
            for(const auto& prior:selected){
                std::set<int> used(prior.begin(),prior.end());
                for(int v:m){
                    require(!used.count(v));
                    for(int u:host[v]) require(!used.count(u));
                }
            }
            selected.push_back(m);
            require(selected.size()<=3);
        }
        require(selected.size()==(bridge?2:3));
        require(packing.take(c).empty());
        // Every remaining occurrence must touch or neighbor a selected disk.
        std::set<int> blocked;
        for(const auto& m:selected) for(int v:m){blocked.insert(v);for(int u:host[v])blocked.insert(u);}
        bool missed=false;
        match_configuration(c,host,[&](const auto& m){
            if(certifies_disk(c,host,m)){
                bool conflict=false;for(int v:m) conflict=conflict||blocked.count(v);
                if(!conflict) missed=true;
            }
            return false;
        });
        require(!missed);
    }
}
