#include "automatic_reduction.hpp"
#include "closure_io.hpp"
#include <fstream>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("automatic reduction test failed");}
int main(int argc,char** argv){
    if(argc!=2)return 1;std::string root=argv[1];
    std::ifstream f(root+"/D0000.conf");auto c=read_configuration(f);
    std::ifstream p(root+"/D0000.closure");auto proof=read_closure(c,p);
    for(auto name:{"three_disks.txt","connected_disks.txt"}){
        std::ifstream g(root+"/"+name);int n,m;g>>n>>m;Edges edges;
        for(int i=0,u,v;i<m;++i){g>>u>>v;edges.emplace_back(u,v);}
        auto result=color_with_reduction(n,edges,c,proof);
        check(valid(n,edges,result.colors));check(result.layers==(n==30?3u:2u));
        check(result.smallest==static_cast<std::size_t>(n)-4*result.layers&&result.stop==ReductionStop::no_match);
        auto capped=color_with_reduction(n,edges,c,proof,1);
        check(capped.layers==1&&capped.stop==ReductionStop::layer_limit&&valid(n,edges,capped.colors));
        auto zero=color_with_reduction(n,edges,c,proof,0);
        check(zero.layers==0&&zero.stop==ReductionStop::layer_limit&&valid(n,edges,zero.colors));
    }
    Edges k4{{0,1},{0,2},{0,3},{1,2},{1,3},{2,3}};
    auto no_match=color_with_reduction(4,k4,c,proof);check(no_match.layers==0&&no_match.stop==ReductionStop::no_match&&valid(4,k4,no_match.colors));
    for(auto& row:proof.rows)row={};bool rejected=false;
    try{color_with_reduction(4,k4,c,proof);}catch(const std::invalid_argument&){rejected=true;}check(rejected);
    std::cout<<"automatic discovery, caps and fallback verified\n";
}
