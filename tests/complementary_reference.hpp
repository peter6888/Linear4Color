#pragma once
#include "abstract_kempe.hpp"
namespace l4c {
// Frozen Cartesian/filter reference from c40f07e.
inline std::vector<JointPartition> complementary_partitions_cartesian(const std::vector<int>& ring,int a,int b){
    auto [c,d]=complementary_pair(a,b);
    auto first=noncrossing_partitions(ring,a,b),second=noncrossing_partitions(ring,c,d);
    std::vector<JointPartition> out;
    for(const auto& p:first)for(const auto& q:second)if(jointly_noncrossing(p,q))out.push_back({p,q});
    return out;
}
}
