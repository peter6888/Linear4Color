#include "complementary_reference.hpp"
#include "closure_io.hpp"
#include <fstream>
#include <sstream>
using namespace l4c;
void require(bool b){if(!b)throw std::runtime_error("ring12 test failed");}
int main(int argc,char** argv){
    require(argc==2);require(default_enumerated_ring==11&&max_enumerated_ring==12);
    require(boundary_orbits(12).size()==22144);
    // Joint enumeration depends only on membership in the two color pairs.
    // Exhaust every binary cyclic membership profile of length 12, assigning
    // proper colors within each forced run, including wrap-around runs.
    for(unsigned profile=0;profile<4096;++profile){
        std::vector<int> group(12),ring(12,-1);
        for(int i=0;i<12;++i)group[i]=(profile>>i)&1;
        int start=0;
        for(int i=0;i<12;++i)if(group[i]!=group[(i+11)%12]){start=i;break;}
        int previous=-1,color=0;
        for(int step=0;step<12;++step){int i=(start+step)%12;
            color=group[i]==previous?1-color:0;ring[i]=2*group[i]+color;previous=group[i];}
        auto expected=complementary_partitions_cartesian(ring,0,1);
        require(complementary_partitions(ring,0,1)==expected);
        require(complementary_partition_count(ring,0,1)==expected.size());
    }
    auto alternating=std::vector<int>{0,2,0,2,0,2,0,2,0,2,0,2};
    require(complementary_partition_count(alternating,0,1)==1428);
    std::ifstream input(std::string(argv[1])+"/D0026.conf");auto c=read_configuration(input);
    auto stopped=search_closure(c,{64,1000000,0});
    require(stopped.status==ClosureStatus::unknown&&stopped.moves==0&&stopped.certificate.rows.size()==22144);
    require(closure_covered(stopped.certificate)>0&&closure_covered(stopped.certificate)<22144);
    require(verify_closure(c,stopped.certificate));
    std::stringstream encoded;write_closure(encoded,c,stopped.certificate);
    auto proof=read_closure(c,encoded);require(verify_closure(c,proof));
    std::size_t base=0;while(proof.rows[base].level!=0)++base;
    proof.rows[base].colors[c.ring]=-1;require(!verify_closure(c,proof));
}
