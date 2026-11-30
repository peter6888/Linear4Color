#include "automatic_reduction.hpp"
#include "closure_io.hpp"
#include <fstream>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("catalog test failed");}
int main(int argc,char** argv){
    if(argc!=2)return 1;std::string root=argv[1];
    std::ifstream f(root+"/D0000.conf");auto c=read_configuration(f);
    std::ifstream p(root+"/D0000.closure");auto proof=read_closure(c,p);
    Configuration triangle{3,Adj(4)};triangle.rotation[3]={0,1,2};
    auto triangle_proof=search_closure(triangle).certificate;check(verify_closure(triangle,triangle_proof));
    Edges edges=configuration_edges(c);for(auto [u,v]:configuration_edges(triangle))edges.emplace_back(u+10,v+10);
    std::vector<CertifiedConfiguration> catalog{{c,proof},{triangle,triangle_proof}};
    auto result=color_with_reductions(14,edges,catalog);
    check(valid(14,edges,result.colors)&&result.stop==ReductionStop::no_match);
    check(std::find(result.selected_candidates.begin(),result.selected_candidates.end(),0)!=result.selected_candidates.end());
    check(std::find(result.selected_candidates.begin(),result.selected_candidates.end(),1)!=result.selected_candidates.end());
    auto repeat=color_with_reductions(14,edges,catalog);check(repeat.colors==result.colors&&repeat.selected_candidates==result.selected_candidates);
    auto empty=color_with_reductions(14,edges,{});check(empty.layers==0&&valid(14,edges,empty.colors));
    auto capped=color_with_reductions(14,edges,catalog,1);check(capped.layers==1&&capped.selected_candidates==std::vector<std::size_t>{0});
    auto duplicate=color_with_reductions(14,edges,{{c,proof},{c,proof}});for(auto i:duplicate.selected_candidates)check(i==0);
    for(auto& row:catalog[1].certificate.rows)row={};bool rejected=false;
    try{color_with_reductions(14,edges,catalog,0);}catch(const std::invalid_argument&){rejected=true;}check(rejected);
    std::cout<<"ordered multi-configuration scheduling verified\n";
}
