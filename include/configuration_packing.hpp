#pragma once
#include "disk_certificate.hpp"
namespace l4c {
// Conservative packing: entire disks, including rings, are vertex-disjoint
// and no host edge joins two selected disks. Host must be a valid embedding.
// Repeated matching is diagnostic and has no linear-time bound.
class ConfigurationPacking {
    const Adj& host_;
    std::vector<char> blocked_;
public:
    explicit ConfigurationPacking(const Adj& host):host_(host),blocked_(host.size(),0){}
    std::vector<int> take(const Configuration& c){
        auto map=match_configuration(c,host_,[&](const auto& m){
            for(int v:m) if(blocked_[v]) return false;
            return certifies_disk(c,host_,m);
        });
        for(int v:map){
            blocked_[v]=1;
            for(int u:host_[v]) blocked_[u]=1;
        }
        return map;
    }
};
}
