#pragma once
#include "closure_kempe.hpp"
namespace l4c {
// Low-level operation: requires the same valid spherical rotation as KempeCase.
// The configuration interior is deleted; all surviving IDs are compacted.
struct DiskReduction {
    Edges edges;
    std::vector<int> old_to_new,new_to_old;
};
inline DiskReduction reduce_disk(const Configuration& c,const Adj& host,const std::vector<int>& map){
    // Check indices/symmetry before the disk checker traverses caller data.
    for(int v=0;v<static_cast<int>(host.size());++v){
        std::vector<int> seen;
        for(int u:host[v]){
            if(u<0||u>=static_cast<int>(host.size())||u==v||
               std::find(seen.begin(),seen.end(),u)!=seen.end()||
               std::find(host[u].begin(),host[u].end(),v)==host[u].end())
                throw std::invalid_argument("invalid host adjacency");
            seen.push_back(u);
        }
    }
    if(!certifies_disk(c,host,map))throw std::invalid_argument("occurrence does not certify as a disk");
    std::vector<char> interior(host.size(),0);
    for(int i=c.ring;i<static_cast<int>(map.size());++i)interior[map[i]]=1;
    DiskReduction out;out.old_to_new.assign(host.size(),-1);
    for(int v=0;v<static_cast<int>(host.size());++v)if(!interior[v]){
        out.old_to_new[v]=static_cast<int>(out.new_to_old.size());out.new_to_old.push_back(v);
    }
    for(int v:out.new_to_old)for(int u:host[v])
        if(v<u&&!interior[u])out.edges.emplace_back(out.old_to_new[v],out.old_to_new[u]);
    return out;
}
inline DiskReduction reduce_colored_disk(const KempeCase& initial){
    validate_kempe_case(initial);
    return reduce_disk(initial.configuration,initial.host,initial.map);
}
inline KempeSequence recover_disk(const Configuration& c,const Adj& host,const std::vector<int>& map,
        const std::vector<int>& reduced_colors,const ClosureCertificate& proof){
    auto reduced=reduce_disk(c,host,map);
    if(!valid(static_cast<int>(reduced.new_to_old.size()),reduced.edges,reduced_colors))
        throw std::invalid_argument("invalid reduced coloring");
    KempeCase lifted{c,host,map,std::vector<int>(host.size(),-1)};
    for(std::size_t i=0;i<reduced.new_to_old.size();++i)lifted.colors[reduced.new_to_old[i]]=reduced_colors[i];
    auto record=instantiate_closure(lifted,proof);
    if(!verify_kempe_sequence(lifted,record))throw std::logic_error("disk recovery verification failed");
    return record;
}
// Recompute the reduction instead of trusting a supplied mapping. Colors may
// differ from initial.colors; that vector only establishes a valid input case.
inline KempeSequence recover_colored_disk(const KempeCase& initial,
        const std::vector<int>& reduced_colors,const ClosureCertificate& proof){
    auto reduced=reduce_colored_disk(initial);
    if(!valid(static_cast<int>(reduced.new_to_old.size()),reduced.edges,reduced_colors))
        throw std::invalid_argument("invalid reduced coloring");
    auto lifted=initial;lifted.colors.assign(initial.host.size(),-1);
    for(std::size_t i=0;i<reduced.new_to_old.size();++i)lifted.colors[reduced.new_to_old[i]]=reduced_colors[i];
    auto record=instantiate_closure(lifted,proof);
    if(!verify_kempe_sequence(lifted,record))throw std::logic_error("disk recovery verification failed");
    return record;
}
}
