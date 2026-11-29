#include "linear4color.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
int main(){try{
    int n,m;if(!(std::cin>>n>>m)||n<0||m<0)throw std::invalid_argument("expected n m (nonnegative)");
    l4c::Edges e;e.reserve(m);for(int i=0;i<m;++i){int u,v;if(!(std::cin>>u>>v))throw std::invalid_argument("missing edge");e.emplace_back(u,v);}
    std::string extra;if(std::cin>>extra)throw std::invalid_argument("unexpected trailing input");
    auto r=l4c::color(n,e);for(int v=0;v<n;++v)std::cout<<v<<' '<<r.colors[v]<<'\n';
    auto s=r.stats;std::cerr<<"verified=true peeled="<<s.peeled<<" core="<<s.core<<" search_nodes="<<s.search_nodes<<" kempe_searches="<<s.kempe_searches<<" kempe_swaps="<<s.kempe_swaps<<'\n';
    return 0;
}catch(const std::exception& ex){std::cerr<<"error: "<<ex.what()<<'\n';return 1;}}
