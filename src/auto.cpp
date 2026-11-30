#include "automatic_reduction.hpp"
#include "catalog_io.hpp"
#include <fstream>
#include <iostream>
#include <limits>
#include <csignal>
namespace { volatile std::sig_atomic_t interrupted=0; void interrupt_handler(int){interrupted=1;} }
int main(int argc,char** argv){try{
    if(argc<3||(argc-3)%2)throw std::invalid_argument("usage: l4c_auto <configuration> <proof> OR --catalog <manifest> [--max-layers N] [--node-budget N] < graph.txt");
    std::size_t cap=64;l4c::SolveLimits limits;
    bool seen_cap=false,seen_budget=false;
    for(int i=3;i<argc;i+=2){
        std::string option=argv[i],value=argv[i+1];
        if(value.empty()||value.find_first_not_of("0123456789")!=std::string::npos)
            throw std::invalid_argument("limits must be nonnegative integers");
        auto parsed=std::stoull(value);
        if(option=="--max-layers"&&!seen_cap){
            if(parsed>std::numeric_limits<std::size_t>::max())throw std::invalid_argument("max layers overflow");
            cap=static_cast<std::size_t>(parsed);seen_cap=true;
        }else if(option=="--node-budget"&&!seen_budget){
            if(parsed>std::numeric_limits<std::uint64_t>::max())throw std::invalid_argument("node budget overflow");
            limits.search_nodes=static_cast<std::uint64_t>(parsed);seen_budget=true;
        }else throw std::invalid_argument("unknown or duplicate option");
    }
    if(std::signal(SIGINT,interrupt_handler)==SIG_ERR)throw std::runtime_error("cannot install SIGINT handler");
    limits.cancelled=[](){return interrupted!=0;};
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
    auto controlled=l4c::color_with_reductions_controlled(n,edges,candidates,limits,cap);
    const auto& result=controlled.result;
    if(controlled.status!=l4c::SolveStatus::success){
        bool cancelled=controlled.status==l4c::SolveStatus::cancelled;
        std::cerr<<"status="<<(cancelled?"cancelled":"node_limit")<<" verified=false layers="<<result.layers
                 <<" baseline_search_nodes="<<result.baseline_stats.search_nodes<<'\n';
        return cancelled?130:2;
    }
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
