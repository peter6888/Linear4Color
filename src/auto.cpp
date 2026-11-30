#include "automatic_reduction.hpp"
#include "catalog_io.hpp"
#include <fstream>
#include <iostream>
#include <limits>
int main(int argc,char** argv){try{
    if(argc!=3&&argc!=5)throw std::invalid_argument("usage: l4c_auto <configuration> <closure-proof> OR --catalog <manifest> [--max-layers N] < graph.txt");
    std::size_t cap=64;
    if(argc==5){
        std::string option=argv[3],value=argv[4];
        if(option!="--max-layers"||value.empty()||value.find_first_not_of("0123456789")!=std::string::npos)
            throw std::invalid_argument("max layers must be a nonnegative integer");
        auto parsed=std::stoull(value);
        if(parsed>std::numeric_limits<std::size_t>::max())throw std::invalid_argument("max layers overflow");
        cap=static_cast<std::size_t>(parsed);
    }
    std::vector<l4c::CertifiedConfiguration> candidates;
    if(std::string(argv[1])=="--catalog")candidates=l4c::read_catalog(argv[2]);
    else{
        std::ifstream conf(argv[1]),proof_file(argv[2]);
        if(!conf||!proof_file)throw std::invalid_argument("cannot open configuration or proof");
        auto c=l4c::read_configuration(conf);auto proof=l4c::read_closure(c,proof_file);
        candidates.push_back({std::move(c),std::move(proof)});
    }
    int n,m;if(!(std::cin>>n>>m)||n<0||m<0)throw std::invalid_argument("invalid graph header");
    l4c::Edges edges;for(int i=0,u,v;i<m;++i){if(!(std::cin>>u>>v))throw std::invalid_argument("missing edge");edges.emplace_back(u,v);}
    std::string extra;if(std::cin>>extra)throw std::invalid_argument("trailing graph data");
    auto result=l4c::color_with_reductions(n,edges,candidates,cap);
    for(int v=0;v<n;++v)std::cout<<v<<' '<<result.colors[v]<<'\n';
    std::cerr<<"verified=true layers="<<result.layers<<" original="<<n<<" smallest="<<result.smallest
             <<" stop="<<(result.stop==l4c::ReductionStop::no_match?"no_match":"layer_limit")
             <<" fallback=baseline baseline_core="<<result.baseline_stats.core
             <<" baseline_search_nodes="<<result.baseline_stats.search_nodes<<'\n';
    std::cerr<<"candidates="<<candidates.size()<<" selected=";
    for(auto i:result.selected_candidates)std::cerr<<i<<',';
    std::cerr<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<"error: "<<e.what()<<'\n';return 1;}}
