#include "configuration_consistency.hpp"
#include <fstream>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("configuration consistency test failed");}
int main(int argc,char** argv){
    if(argc!=2)return 1;std::ifstream input(std::string(argv[1])+"/D0000.conf");auto c=read_configuration(input);
    auto states=edge_boundary_states(c.ring);auto result=check_configuration_consistency(c);
    check(states.size()==31&&result.base==16&&result.blocked==15&&result.unknown==0);
    check(result.closure.status==ConsistencyStatus::complete);
    for(std::size_t i=0;i<states.size();++i){
        const auto& ext=result.extensions[i];
        if(ext.status==ExtensionStatus::extended){
            check(verifies_extension_seed(c,states[i],ext.colors));
            auto bad=ext.colors;bad.pop_back();check(!verifies_extension_seed(c,states[i],bad));
            bad=ext.colors;bad[0]=4;check(!verifies_extension_seed(c,states[i],bad));
        }else check(ext.colors.empty());
    }
    auto zero=check_configuration_consistency(c,0);
    check(zero.base==0&&zero.blocked==0&&zero.unknown==31&&zero.nodes==0);
    check(zero.closure.status==ConsistencyStatus::fixed_point);
    auto partial=check_configuration_consistency(c,1);
    check(partial.nodes<=1&&partial.unknown>0);
    auto limited=check_configuration_consistency(c,1000000,{0,1000});
    check(limited.base==16&&limited.closure.status==ConsistencyStatus::round_limit);
    std::cout<<"D0000 verified seeds=16 blocked=15 unknown=0 closure=complete; budget boundaries verified\n";
}
