#include "disk_reduction.hpp"
#include "closure_io.hpp"
#include "kempe_io.hpp"
#include <fstream>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("reduction test failed");}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    std::string root=argv[1];std::ifstream conf(root+"/D0000.conf");auto c=read_configuration(conf);
    std::ifstream host(root+"/kempe_case.txt");auto initial=read_kempe_case(c,host);
    std::ifstream input(root+"/D0000.closure");auto proof=read_closure(c,input);
    auto reduced=reduce_colored_disk(initial);
    check(reduced.new_to_old.size()==initial.host.size()-(c.rotation.size()-c.ring));
    for(std::size_t i=0;i<reduced.new_to_old.size();++i)check(reduced.old_to_new[reduced.new_to_old[i]]==static_cast<int>(i));
    auto colors=color(static_cast<int>(reduced.new_to_old.size()),reduced.edges).colors;
    auto record=recover_colored_disk(initial,colors,proof);
    for(std::size_t v=0;v<initial.host.size();++v)for(int u:initial.host[v])check(record.final_colors[v]!=record.final_colors[u]);
    auto bad=colors;bad.pop_back();bool rejected=false;
    try{recover_colored_disk(initial,bad,proof);}catch(const std::invalid_argument&){rejected=true;}check(rejected);
    for(auto& row:proof.rows)row={}; // default rows are uncertified
    rejected=false;try{recover_colored_disk(initial,colors,proof);}catch(const std::invalid_argument&){rejected=true;}check(rejected);
    std::cout<<"disk deletion and recovery verified\n";
}
