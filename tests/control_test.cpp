#include "linear4color.hpp"
#include <stdexcept>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("control test failed");}
int main(){
    Edges ico;for(int i=0;i<5;++i){int u=1+i,v=6+i;ico.emplace_back(0,u);ico.emplace_back(11,v);ico.emplace_back(u,1+(i+1)%5);ico.emplace_back(v,6+(i+1)%5);ico.emplace_back(u,v);ico.emplace_back(u,6+(i+4)%5);}
    auto success=color_controlled(12,ico);check(success.status==SolveStatus::success&&valid(12,ico,success.result.colors));
    SolveLimits zero;zero.search_nodes=0;
    auto stopped=color_controlled(12,ico,zero);check(stopped.status==SolveStatus::node_limit&&stopped.result.colors.empty()&&stopped.result.stats.search_nodes==0);
    SolveLimits one;one.search_nodes=1;stopped=color_controlled(12,ico,one);
    check(stopped.status==SolveStatus::node_limit&&stopped.result.colors.empty()&&stopped.result.stats.search_nodes==1);
    SolveLimits exact;exact.search_nodes=success.result.stats.search_nodes;
    check(color_controlled(12,ico,exact).result.colors==success.result.colors);
    auto easy=stacked_triangulation(100,0);check(color_controlled(100,easy,zero).status==SolveStatus::success);
    SolveLimits cancel;cancel.cancelled=[](){return true;};
    stopped=color_controlled(12,ico,cancel);check(stopped.status==SolveStatus::cancelled&&stopped.result.colors.empty());
    int calls=0;cancel.cancelled=[&](){return ++calls==10;};
    stopped=color_controlled(100,easy,cancel);check(stopped.status==SolveStatus::cancelled&&stopped.result.colors.empty());
    cancel.cancelled=[]()->bool{throw std::runtime_error("callback");};bool propagated=false;
    try{color_controlled(0,{},cancel);}catch(const std::runtime_error&){propagated=true;}check(propagated);
    bool invalid=false;try{color_controlled(2,{{0,2}});}catch(const std::invalid_argument&){invalid=true;}check(invalid);
    check(color(12,ico).colors==success.result.colors);
    std::cout<<"node boundaries, cancellation and compatibility verified\n";
}
