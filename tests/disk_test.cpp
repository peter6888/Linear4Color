#include "disk_certificate.hpp"
#include <sstream>
#include <numeric>
using namespace l4c;
void require(bool ok){static int i=0;++i;if(!ok)throw std::runtime_error("disk test failed at "+std::to_string(i));}
int main(){
    std::istringstream in("10 6\n7 5 4 5 10 8 3\n8 5 3 7 10 9 2\n9 5 2 8 10 6 1\n10 5 6 9 8 7 5\n");
    auto c=read_configuration(in);auto e=configuration_edges(c);
    std::vector<int> id(10);std::iota(id.begin(),id.end(),0);
    auto h=planar_embedding(10,e);require(certifies_disk(c,h,id));
    for(auto& row:h) std::reverse(row.begin(),row.end());
    require(certifies_disk(c,h,id));
    // A pendant edge can lie on either side of the ring in a valid embedding.
    // Enumerate the wedges at vertex 0 and require both outcomes.
    bool inside_rejected=false,outside_accepted=false;
    for(std::size_t k=0;k<h[0].size();++k){
        auto extended=h;
        extended[0].insert(extended[0].begin()+k,10);
        extended.push_back({0});
        require(!match_configuration(c,extended).empty());
        auto match=match_configuration(c,extended,[&](const auto& m){return certifies_disk(c,extended,m);});
        if(!match.empty()) require(certifies_disk(c,extended,match));
        if(certifies_disk(c,extended,id)) {outside_accepted=true;require(!match.empty());}
        else inside_rejected=true;
    }
    require(inside_rejected&&outside_accepted);
    id[1]=id[0];require(!certifies_disk(c,h,id));
}
