#include "boundary_extension.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    try{
        const bool census=argc==3&&std::string(argv[1])=="--census";
        if(argc!=2&&!census) throw std::invalid_argument("usage: l4c_extend [--census] <configuration.conf>; fixed ring colors 0..3 on stdin");
        std::ifstream in(argv[census?2:1]);
        if(!in) throw std::invalid_argument("cannot open configuration");
        auto c=l4c::read_configuration(in);
        if(census){
            if(c.ring>l4c::default_enumerated_ring)throw std::invalid_argument("census CLI stays at ring <= 11; use the explicit closure trial for ring 12");
            auto x=l4c::boundary_census(c);
            std::cout<<"orbits="<<x.total<<" extended="<<x.extended<<" blocked="<<x.blocked<<" unknown="<<x.unknown<<" nodes="<<x.nodes<<'\n';
            return x.unknown?2:0;
        }
        std::vector<int> ring(c.ring);
        for(int& a:ring) if(!(std::cin>>a)) throw std::invalid_argument("expected one color per ring vertex");
        std::string extra;if(std::cin>>extra) throw std::invalid_argument("trailing ring data");
        auto x=l4c::extend_boundary(c,ring);
        const char* status=x.status==l4c::ExtensionStatus::extended?"extended":x.status==l4c::ExtensionStatus::blocked?"blocked":"unknown";
        std::cout<<"status="<<status<<" nodes="<<x.nodes<<'\n';
        for(std::size_t i=0;i<x.colors.size();++i) std::cout<<i<<' '<<x.colors[i]<<'\n';
        return x.status==l4c::ExtensionStatus::unknown?2:0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
