#include "configuration_consistency.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){try{
    if(argc!=2)throw std::invalid_argument("usage: l4c_consistency <configuration> (experimental ring 3..8 diagnostic)");
    std::ifstream input(argv[1]);if(!input)throw std::invalid_argument("cannot open configuration");
    auto c=l4c::read_configuration(input);auto result=l4c::check_configuration_consistency(c);
    const auto& closure=result.closure;
    const char* status=closure.status==l4c::ConsistencyStatus::complete?"complete":
        closure.status==l4c::ConsistencyStatus::fixed_point?"fixed_point":
        closure.status==l4c::ConsistencyStatus::round_limit?"round_limit":"budget_limit";
    std::cout<<"experimental=true closure="<<status<<" states="<<closure.ranks.size()
             <<" base="<<result.base<<" blocked="<<result.blocked<<" unknown="<<result.unknown
             <<" rounds="<<closure.rounds<<" nodes="<<result.nodes<<" pairings="<<closure.pairings<<'\n';
    return closure.status==l4c::ConsistencyStatus::complete?0:result.unknown?2:3;
}catch(const std::exception& e){std::cerr<<"error: "<<e.what()<<'\n';return 1;}}
