#include "closure_io.hpp"
#include "kempe_io.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    try{
        if(argc==2&&std::string(argv[1])=="--limits"){
            std::cout<<"ring_min=3 ring_max="<<l4c::max_enumerated_ring<<" vertices_max=64 rounds_max=64\n";return 0;
        }
        bool verify=argc==4&&std::string(argv[1])=="--verify";
        bool instantiate=argc==5&&std::string(argv[1])=="--instantiate";
        if(argc!=2&&!verify&&!instantiate)throw std::invalid_argument("usage: l4c_closure <conf> OR --verify <conf> <proof> OR --instantiate <conf> <case> <proof>");
        std::ifstream config(argv[(verify||instantiate)?2:1]);if(!config)throw std::invalid_argument("cannot open configuration");
        auto c=l4c::read_configuration(config);
        if(verify||instantiate){
            std::ifstream input(argv[instantiate?4:3]);if(!input)throw std::invalid_argument("cannot open closure proof");
            auto proof=l4c::read_closure(c,input);
            if(!l4c::verify_closure(c,proof))throw std::invalid_argument("closure verification failed");
            if(verify){std::cout<<"verified orbits="<<proof.rows.size()<<" certified="<<l4c::closure_covered(proof)<<'\n';return 0;}
            std::ifstream host(argv[3]);if(!host)throw std::invalid_argument("cannot open host case");
            auto x=l4c::read_kempe_case(c,host);auto record=l4c::instantiate_closure(x,proof);
            std::cerr<<"status=extended steps="<<record.steps.size()<<'\n';l4c::write_kempe_sequence(std::cout,record);return 0;
        }
        auto result=l4c::search_closure(c);
        if(!l4c::verify_closure(c,result.certificate))throw std::logic_error("generated closure proof failed replay");
        const char* status=result.status==l4c::ClosureStatus::complete?"complete":result.status==l4c::ClosureStatus::fixed_point?"fixed_point":result.status==l4c::ClosureStatus::round_limit?"round_limit":"unknown";
        std::size_t base=0;for(const auto& row:result.certificate.rows)base+=row.level==0;
        auto covered=l4c::closure_covered(result.certificate);
        std::cerr<<"status="<<status<<" orbits="<<result.certificate.rows.size()<<" base="<<base<<" certified="<<covered<<" unresolved="<<result.certificate.rows.size()-covered<<" rounds="<<result.rounds<<" nodes="<<result.nodes<<" moves="<<result.moves<<" partition_builds="<<result.partition_builds<<" cache_hits="<<result.cache_hits<<" cache_bytes="<<result.cache_peak_bytes<<'\n';
        l4c::write_closure(std::cout,c,result.certificate);
        return result.status==l4c::ClosureStatus::complete?0:result.status==l4c::ClosureStatus::unknown?2:3;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
