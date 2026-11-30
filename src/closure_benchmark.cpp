#include "closure_reference.hpp"
#include "closure_io.hpp"
#include <fstream>
#include <iostream>
#include <chrono>
#include <sstream>
int main(int argc,char** argv){
    if(argc!=2){std::cerr<<"usage: l4c_closure_bench <configuration.conf>\n";return 1;}
    try{
        std::ifstream in(argv[1]);if(!in){std::cerr<<"cannot open configuration\n";return 1;}auto c=l4c::read_configuration(in);
        std::vector<double> reference,optimized;std::string expected;
        for(int trial=0;trial<3;++trial)for(int order=0;order<2;++order){
            bool fast=(trial+order)%2;
            auto start=std::chrono::steady_clock::now();
            auto x=fast?l4c::search_closure(c):l4c::search_closure_reference(c);
            double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
            if(x.status!=l4c::ClosureStatus::complete){std::cerr<<"benchmark search did not complete\n";return 2;}
            if(!l4c::verify_closure(c,x.certificate)){std::cerr<<"benchmark proof verification failed\n";return 1;}
            std::ostringstream out;l4c::write_closure(out,c,x.certificate);
            if(expected.empty())expected=out.str();else if(expected!=out.str()){std::cerr<<"benchmark proofs differ\n";return 1;}
            (fast?optimized:reference).push_back(seconds);
        }
        std::sort(reference.begin(),reference.end());std::sort(optimized.begin(),optimized.end());
        std::cout<<"{\"reference_search_median_seconds\":"<<reference[1]<<",\"packed_search_median_seconds\":"<<optimized[1]
                 <<",\"reference_trials\":["<<reference[0]<<","<<reference[1]<<","<<reference[2]<<"],\"packed_trials\":["<<optimized[0]<<","<<optimized[1]<<","<<optimized[2]
                 <<"],\"proof_bytes_identical\":true,\"trial_count\":3,\"trials_sorted\":true,\"search_only\":true}\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
