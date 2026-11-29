#include "kempe_io.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    try{
        bool verify=argc==5&&std::string(argv[1])=="--verify";
        if(argc!=3&&!verify)throw std::invalid_argument("usage: l4c_kempe <configuration.conf> <case.txt> OR l4c_kempe --verify <configuration.conf> <case.txt> <record.txt>");
        std::ifstream config(argv[verify?2:1]),input(argv[verify?3:2]);
        if(!config||!input)throw std::invalid_argument("cannot open configuration or case");
        auto x=l4c::read_kempe_case(l4c::read_configuration(config),input);
        if(verify){
            std::ifstream record(argv[4]);if(!record)throw std::invalid_argument("cannot open record");
            auto witness=l4c::read_kempe_record(record,x.host.size());
            if(!l4c::verify_kempe_record(x,witness))throw std::invalid_argument("record verification failed");
            std::cout<<"verified\n";return 0;
        }
        auto result=l4c::search_single_kempe(x);
        const char* status=result.status==l4c::KempeStatus::extended?"extended":result.status==l4c::KempeStatus::unknown?"unknown":"no_single_swap";
        std::cerr<<"status="<<status<<" attempts="<<result.attempts<<" nodes="<<result.nodes<<'\n';
        if(result.status==l4c::KempeStatus::extended){l4c::write_kempe_record(std::cout,result.record);return 0;}
        return result.status==l4c::KempeStatus::unknown?2:3;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
