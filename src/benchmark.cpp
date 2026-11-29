#include "linear4color.hpp"
#include <chrono>
#include <iostream>
#include <cstdlib>
#include <algorithm>
int main(int argc,char** argv){
    int max_n=argc>1?std::atoi(argv[1]):10000;
    std::cout<<"n,m,median_ms,peeled,core,search_nodes,kempe_swaps\n";
    for(int n=1000;n<=max_n;){
        auto e=l4c::stacked_triangulation(n,42);std::vector<double> ms;l4c::Result r;
        for(int i=0;i<3;++i){auto start=std::chrono::steady_clock::now();r=l4c::color(n,e);auto end=std::chrono::steady_clock::now();ms.push_back(std::chrono::duration<double,std::milli>(end-start).count());if(!l4c::valid(n,e,r.colors))return 1;}
        std::sort(ms.begin(),ms.end());auto s=r.stats;std::cout<<n<<','<<e.size()<<','<<ms[1]<<','<<s.peeled<<','<<s.core<<','<<s.search_nodes<<','<<s.kempe_swaps<<'\n';
        if(n>max_n/10)break;n*=10;
    }
}
