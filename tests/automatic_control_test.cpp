#include "automatic_reduction.hpp"
#include "closure_io.hpp"
#include <fstream>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("automatic control test failed");}
int main(int argc,char** argv){
    if(argc!=2)return 1;std::string root=argv[1];
    std::ifstream f(root+"/D0000.conf");auto c=read_configuration(f);
    std::ifstream p(root+"/D0000.closure");auto proof=read_closure(c,p);
    auto edges=configuration_edges(c);std::vector<CertifiedConfiguration> candidates{{c,proof}};
    auto complete=color_with_reductions_controlled(10,edges,candidates);
    check(complete.status==SolveStatus::success&&valid(10,edges,complete.result.colors));
    int checks=0;SolveLimits count;count.cancelled=[&](){++checks;return false;};
    check(color_with_reductions_controlled(10,edges,candidates,count).status==SolveStatus::success);
    for(int stop=1;stop<=checks;++stop){
        int calls=0;SolveLimits cancel;cancel.cancelled=[&](){return ++calls==stop;};
        auto result=color_with_reductions_controlled(10,edges,candidates,cancel);
        check(result.status==SolveStatus::cancelled&&result.result.colors.empty());
    }
    Edges ico;for(int i=0;i<5;++i){int u=1+i,v=6+i;ico.emplace_back(0,u);ico.emplace_back(11,v);ico.emplace_back(u,1+(i+1)%5);ico.emplace_back(v,6+(i+1)%5);ico.emplace_back(u,v);ico.emplace_back(u,6+(i+4)%5);}
    SolveLimits zero;zero.search_nodes=0;
    auto stopped=color_with_reductions_controlled(12,ico,{},zero);
    check(stopped.status==SolveStatus::node_limit&&stopped.result.colors.empty()&&stopped.result.baseline_stats.search_nodes==0);
    check(color_with_reductions_controlled(10,edges,candidates,zero).status==SolveStatus::success);
    auto legacy=color_with_reductions(10,edges,candidates);check(legacy.colors==complete.result.colors);
    std::cout<<"automatic cancellation checkpoints and budget propagation verified\n";
}
