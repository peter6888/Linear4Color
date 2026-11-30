#include "consistency_io.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){try{
    l4c::ConsistencyLimits limits;
    bool has_budget=argc>=4&&std::string_view(argv[argc-2])=="--pairing-budget";
    if(has_budget){limits.pairings=l4c::parse_consistency_pairing_budget(argv[argc-1]);argc-=2;}
    bool certify=argc==3&&std::string(argv[1])=="--certify";
    bool verify=argc==4&&!has_budget&&std::string(argv[1])=="--verify";
    if(argc!=2&&!certify&&!verify)throw std::invalid_argument("usage: l4c_consistency [--certify] <conf> [--pairing-budget N] OR --verify <conf> <proof>");
    std::ifstream input(argv[certify||verify?2:1]);if(!input)throw std::invalid_argument("cannot open configuration");
    auto c=l4c::read_configuration(input);
    if(verify){
        std::ifstream in(argv[3]);if(!in)throw std::invalid_argument("cannot open consistency proof");
        auto proof=l4c::read_consistency_certificate(in,c);
        if(!l4c::verify_consistency_certificate(c,proof))throw std::invalid_argument("consistency verification failed");
        std::size_t covered=0;for(const auto& row:proof.rows)covered+=row.rank>=0;
        bool complete=covered==proof.rows.size();
        std::cout<<"experimental=true verified=true coverage="<<(complete?"complete":"partial")<<" states="<<proof.rows.size()<<" covered="<<covered<<'\n';
        return complete?0:2;
    }
    auto result=l4c::check_configuration_consistency(c,l4c::default_consistency_node_budget,limits);
    if(certify)l4c::write_consistency_certificate(std::cout,c,l4c::make_consistency_certificate(c,result));
    const auto& closure=result.closure;
    const char* status=closure.status==l4c::ConsistencyStatus::complete?"complete":
        closure.status==l4c::ConsistencyStatus::fixed_point?"fixed_point":
        closure.status==l4c::ConsistencyStatus::round_limit?"round_limit":"budget_limit";
    auto& summary=certify?std::cerr:std::cout;
    summary<<"experimental=true closure="<<status<<" states="<<closure.ranks.size()
             <<" base="<<result.base<<" blocked="<<result.blocked<<" unknown="<<result.unknown
             <<" rounds="<<closure.rounds<<" nodes="<<result.nodes<<" pairings="<<closure.pairings<<'\n';
    return closure.status==l4c::ConsistencyStatus::complete?0:result.unknown?2:3;
}catch(const std::exception& e){std::cerr<<"error: "<<e.what()<<'\n';return 1;}}
