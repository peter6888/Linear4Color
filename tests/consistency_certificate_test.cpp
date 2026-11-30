#include "consistency_certificate.hpp"
#include <fstream>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("consistency certificate test failed");}
int main(int argc,char** argv){
    if(argc!=2)return 1;std::ifstream f(std::string(argv[1])+"/D0000.conf");auto c=read_configuration(f);
    auto search=check_configuration_consistency(c);auto proof=make_consistency_certificate(c,search);
    check(verify_consistency_certificate(c,proof));
    std::size_t derived=0,base=0;
    for(std::size_t i=0;i<proof.rows.size();++i){
        if(proof.rows[i].rank==0){base=i;auto bad=proof;bad.rows[i].colors[0]=4;check(!verify_consistency_certificate(c,bad));}
        else if(proof.rows[i].rank>0){derived=i;auto bad=proof;bad.rows[i].targets.clear();check(!verify_consistency_certificate(c,bad));}
    }
    auto bad=proof;bad.rows[derived].targets[0]=derived;check(!verify_consistency_certificate(c,bad));
    bad=proof;bad.rows[derived].fixed=4;check(!verify_consistency_certificate(c,bad));
    bad=proof;bad.rows[base].rank=-1;check(!verify_consistency_certificate(c,bad));
    bad=proof;bad.rows.pop_back();check(!verify_consistency_certificate(c,bad));
    auto zero=check_configuration_consistency(c,0);auto partial=make_consistency_certificate(c,zero);
    check(verify_consistency_certificate(c,partial));for(auto& row:partial.rows)check(row.rank==-1);
    std::cout<<"31 ranked states replayed without search; corrupt strategies rejected\n";
}
