#include "complementary_reference.hpp"
#include "closure_io.hpp"
#include <fstream>
#include <sstream>
using namespace l4c;
void require(bool b){if(!b)throw std::runtime_error("direct partition test failed");}
int main(int argc,char** argv){
    require(argc==2);
    // Every color pair for every proper canonical ring through size 11,
    // including both complementary orientations and exact serialized order.
    for(int r=3;r<=max_enumerated_ring;++r)for(const auto& ring:boundary_orbits(r)){
        for(int a=0;a<4;++a)for(int b=a+1;b<4;++b){
            auto old=complementary_partitions_cartesian(ring,a,b);
            auto direct=complementary_partitions(ring,a,b);
            require(direct==old); // exact order, not merely set equality
            require(complementary_partition_count(ring,a,b)==old.size());
            require(std::adjacent_find(direct.begin(),direct.end())==direct.end());
        }
    }
    require(complementary_partition_count({0,1,0,1,0,1,0,1,0,1,2},0,2)==273);
    require(complementary_partition_count({0,1,0,1,0,1},0,1)==1);
    // Explicit wrap-around run; first/last same group must be contracted.
    auto wrap=std::vector<int>{0,1,2};
    require(complementary_partitions(wrap,0,2)==complementary_partitions_cartesian(wrap,0,2));
    require(complementary_partition_count(wrap,0,2)==1);
    std::ifstream in(std::string(argv[1])+"/D0000.conf");auto c=read_configuration(in);
    std::ifstream saved(std::string(argv[1])+"/D0000.closure");auto proof=read_closure(c,saved);
    require(verify_closure(c,proof));
    std::ostringstream out;write_closure(out,c,proof);
    // A wrong state count is still rejected before allocating witness arrays.
    std::size_t row=0;while(proof.rows[row].level<=0)++row;
    const auto& derived=proof.rows[row];
    std::string needle="\n"+std::to_string(derived.level)+" "+std::to_string(derived.b)+" "+std::to_string(derived.links.size())+"\n";
    std::string bad=out.str();auto at=bad.find(needle);require(at!=std::string::npos);
    std::string replacement="\n"+std::to_string(derived.level)+" "+std::to_string(derived.b)+" "+std::to_string(derived.links.size()-1)+"\n";
    bad.replace(at,needle.size(),replacement);std::istringstream malformed(bad);
    bool rejected=false;try{read_closure(c,malformed);}catch(const std::invalid_argument&){rejected=true;}require(rejected);
}
