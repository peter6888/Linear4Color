#include "closure_reference.hpp"
#include "closure_io.hpp"
#include <fstream>
#include <sstream>
using namespace l4c;
void require(bool b){if(!b)throw std::runtime_error("packed closure test failed");}
std::string encoded(const Configuration& c,const ClosureCertificate& p){std::ostringstream out;write_closure(out,c,p);return out.str();}
int main(int argc,char** argv){
    require(argc==2);std::string root=argv[1];
    require(boundary_orbits(11).size()==7381);
    bool bounded=false;try{boundary_orbits(12);}catch(const std::invalid_argument&){bounded=true;}require(bounded);
    // Every canonical boundary through ring 8, every pair, every enumerated
    // partition and every mask: packed results match the vector path.
    for(int r=3;r<=8;++r)for(const auto& ring:boundary_orbits(r)){
        for(int a=0;a<4;++a)for(int b=a+1;b<4;++b)for(const auto& p:noncrossing_partitions(ring,a,b)){
            auto packed=pack_partition(p);require(packed_blocks(packed,r)==partition_blocks(p));
            for(unsigned mask=0;mask<(1u<<partition_blocks(p));++mask){
                auto expected=canonical_ring(swap_partition(ring,p,a,b,mask));
                require(swapped_ring_code(ring,packed,a,b,mask)==ring_code(expected));
            }
        }
    }
    std::ifstream in(root+"/D0000.conf");auto small=read_configuration(in);
    auto reference=search_closure_reference(small);auto stable=encoded(small,reference.certificate);
    for(std::size_t cap:{std::size_t(0),std::size_t(1024),std::size_t(64*1024*1024)}){
        auto result=search_closure(small,{64,1000000,5000000,cap});
        require(result.status==reference.status&&result.nodes==reference.nodes&&result.moves==reference.moves);
        require(result.cache_peak_bytes<=cap&&encoded(small,result.certificate)==stable);
        require(verify_closure(small,result.certificate));
    }
    // Old V1 fixture remains accepted after widening ring support.
    std::ifstream old(root+"/D0000.closure");require(verify_closure(small,read_closure(small,old)));
    std::ifstream big(root+"/D0017.conf");auto c=read_configuration(big);
    auto result=search_closure(c);
    ClosureLimits prefix{2,1000000,5000000};
    auto limited=search_closure(c,prefix),oracle=search_closure_reference(c,prefix);
    require(result.status==ClosureStatus::complete&&closure_covered(result.certificate)==7381);
    require(limited.status==oracle.status&&limited.rounds==oracle.rounds&&limited.nodes==oracle.nodes&&limited.moves==oracle.moves);
    require(encoded(c,limited.certificate)==encoded(c,oracle.certificate));
    require(result.cache_hits>0&&result.cache_peak_bytes<=64u*1024u*1024u);
    std::stringstream serialized;write_closure(serialized,c,result.certificate);
    auto proof=read_closure(c,serialized);require(verify_closure(c,proof));
    std::size_t row=0;while(proof.rows[row].level<=0)++row;
    auto ring=boundary_orbits(c.ring)[row];ring.resize(c.rotation.size(),-1);
    std::vector<int> map(c.rotation.size());std::iota(map.begin(),map.end(),0);
    KempeCase host{c,planar_embedding(static_cast<int>(c.rotation.size()),configuration_edges(c)),map,ring};
    auto sequence=instantiate_closure(host,proof);
    require(!sequence.steps.empty()&&verify_kempe_sequence(host,sequence));
    proof.rows[row].links[0].target=row;require(!verify_closure(c,proof));
}
