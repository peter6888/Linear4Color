#include "reduction_stack.hpp"
#include "closure_io.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){try{
    if(argc!=4)throw std::invalid_argument("usage: l4c_reduce <configuration> <closure-proof> <plan> < graph.txt");
    std::ifstream conf(argv[1]),proof_file(argv[2]),plan(argv[3]);
    if(!conf||!proof_file||!plan)throw std::invalid_argument("cannot open configuration, proof or plan");
    auto c=l4c::read_configuration(conf);auto proof=l4c::read_closure(c,proof_file);
    int n,m;if(!(std::cin>>n>>m)||n<0||m<0)throw std::invalid_argument("invalid graph header");
    l4c::Edges edges;for(int i=0,u,v;i<m;++i){if(!(std::cin>>u>>v))throw std::invalid_argument("missing edge");edges.emplace_back(u,v);}
    std::string extra;if(std::cin>>extra)throw std::invalid_argument("trailing graph data");
    l4c::ReductionStack stack(l4c::planar_embedding(n,edges));
    int count;if(!(plan>>count)||count<0||count>n)throw std::invalid_argument("invalid plan layer count");
    std::vector<int> ids(n);std::iota(ids.begin(),ids.end(),0);
    for(int layer=0;layer<count;++layer){
        std::vector<int> map(c.rotation.size());
        for(int& v:map){int original;if(!(plan>>original)||original<0||original>=n||ids[original]<0)throw std::invalid_argument("invalid or deleted original vertex in plan");v=ids[original];}
        auto reduced=stack.push(c,map,proof);
        for(int& v:ids)if(v>=0)v=reduced.old_to_new[v];
        std::cerr<<"layer="<<layer+1<<" vertices="<<reduced.new_to_old.size()<<'\n';
    }
    if(plan>>extra)throw std::invalid_argument("trailing plan data");
    const auto& h=stack.current_rotation();l4c::Edges small;
    for(int v=0;v<static_cast<int>(h.size());++v)for(int u:h[v])if(v<u)small.emplace_back(v,u);
    auto colors=stack.recover(l4c::color(static_cast<int>(h.size()),small).colors);
    if(!l4c::valid(n,edges,colors))throw std::logic_error("original graph verification failed");
    for(int v=0;v<n;++v)std::cout<<v<<' '<<colors[v]<<'\n';
    std::cerr<<"verified=true layers="<<stack.depth()<<" original="<<n<<" smallest="<<h.size()<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<"error: "<<e.what()<<'\n';return 1;}}
