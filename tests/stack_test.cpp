#include "reduction_stack.hpp"
#include "closure_io.hpp"
#include <fstream>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("stack test failed");}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    std::string root=argv[1];std::ifstream f(root+"/D0000.conf");auto c=read_configuration(f);
    std::ifstream p(root+"/D0000.closure");auto proof=read_closure(c,p);
    std::ifstream g(root+"/three_disks.txt");int n,m;g>>n>>m;Edges edges;
    for(int i=0,u,v;i<m;++i){g>>u>>v;edges.emplace_back(u,v);}
    auto host=planar_embedding(n,edges);
    for(auto order:std::vector<std::vector<int>>{{0,1,2},{2,0,1}}){
        ReductionStack stack(host);std::vector<int> original_to_current(n);std::iota(original_to_current.begin(),original_to_current.end(),0);
        for(int disk:order){
            std::vector<int> map;for(int i=0;i<10;++i)map.push_back(original_to_current[disk*10+i]);
            auto reduced=stack.push(c,map,proof);
            for(int& v:original_to_current)if(v>=0)v=reduced.old_to_new[v];
        }
        check(stack.depth()==3&&stack.current_rotation().size()==18);
        Edges small;auto& h=stack.current_rotation();for(int v=0;v<18;++v)for(int u:h[v])if(v<u)small.emplace_back(v,u);
        auto colors=color(18,small).colors;auto full=stack.recover(colors);
        check(valid(n,edges,full));check(stack.recover(colors)==full);
        bool rejected=false;try{stack.recover({});}catch(const std::invalid_argument&){rejected=true;}check(rejected);
    }
    ReductionStack stack(host);auto partial=proof;for(auto& row:partial.rows)row={};
    bool rejected=false;try{stack.push(c,{0,1,2,3,4,5,6,7,8,9},partial);}catch(const std::invalid_argument&){rejected=true;}
    check(rejected&&stack.depth()==0&&stack.current_rotation()==host);
    ReductionStack empty(host);auto colors=color(n,edges).colors;check(empty.recover(colors)==colors);
    std::cout<<"three-layer recovery verified in two orders\n";
}
