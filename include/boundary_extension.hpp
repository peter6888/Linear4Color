#pragma once
#include "disk_certificate.hpp"
#include <cstdint>
namespace l4c {
inline constexpr int default_enumerated_ring=11;
inline constexpr int max_enumerated_ring=12;
enum class ExtensionStatus { extended, blocked, unknown };
struct ExtensionResult {
    ExtensionStatus status;
    std::vector<int> colors;
    std::uint64_t nodes;
};
// Exact fixed-boundary search on the abstract graph. Unknown means the node
// budget was exhausted, never a proof of non-extension. Small configurations only.
inline ExtensionResult extend_boundary(const Configuration& c,const std::vector<int>& ring,
                                       std::uint64_t budget=1000000){
    const int n=static_cast<int>(c.rotation.size()),r=c.ring;
    if(r<3||r>=n||n>64||ring.size()!=static_cast<std::size_t>(r))
        throw std::invalid_argument("extension requires 3 <= ring < vertices <= 64 and one color per ring vertex");
    // Reuse structural validation before accessing configuration neighbors.
    for(int i=r;i<n;++i){
        if(c.rotation[i].size()<3) throw std::invalid_argument("invalid interior degree");
        std::vector<int> seen;
        for(int j:c.rotation[i]){
            if(j<0||j>=n||j==i||std::find(seen.begin(),seen.end(),j)!=seen.end())
                throw std::invalid_argument("invalid configuration neighbor");
            seen.push_back(j);
            if(j>=r&&std::find(c.rotation[j].begin(),c.rotation[j].end(),i)==c.rotation[j].end())
                throw std::invalid_argument("asymmetric interior edge");
        }
    }
    Adj adj(n);
    for(auto [u,v]:configuration_edges(c)){adj[u].push_back(v);adj[v].push_back(u);}
    std::vector<int> colors(n,-1);
    for(int i=0;i<r;++i){
        if(ring[i]<0||ring[i]>3||ring[i]==ring[(i+1)%r])
            throw std::invalid_argument("ring must be properly colored with colors 0..3");
        colors[i]=ring[i];
    }
    std::uint64_t nodes=0;
    std::function<ExtensionStatus()> search=[&](){
        if(nodes>=budget) return ExtensionStatus::unknown;
        ++nodes;
        int best=-1,choices=5,mask=0;
        for(int v=r;v<n;++v) if(colors[v]<0){
            int allowed=15;
            for(int u:adj[v]) if(colors[u]>=0) allowed&=~(1<<colors[u]);
            int count=0;for(int a=0;a<4;++a) count+=(allowed>>a)&1;
            if(count==0) return ExtensionStatus::blocked;
            if(count<choices){best=v;choices=count;mask=allowed;}
        }
        if(best<0) return ExtensionStatus::extended;
        for(int a=0;a<4;++a) if(mask&(1<<a)){
            colors[best]=a;
            auto status=search();
            if(status==ExtensionStatus::extended) return status;
            colors[best]=-1;
            if(status==ExtensionStatus::unknown) return status;
        }
        return ExtensionStatus::blocked;
    };
    auto status=search();
    if(status!=ExtensionStatus::extended) colors.clear();
    else if(!valid(n,configuration_edges(c),colors)) throw std::logic_error("invalid extension witness");
    return {status,std::move(colors),nodes};
}
struct BoundaryCensus {
    std::uint64_t total=0,extended=0,blocked=0,unknown=0,nodes=0;
};
// One restricted-growth representative per global color-permutation orbit.
// No quotient by rotations/reflections. Global search-node budget across cases.
inline BoundaryCensus boundary_census(const Configuration& c,std::uint64_t budget=1000000){
    if(c.ring<3||c.ring>max_enumerated_ring) throw std::invalid_argument("census supports ring sizes 3..12");
    BoundaryCensus out;
    std::vector<int> ring(c.ring,0);
    std::function<void(int,int)> visit=[&](int i,int highest){
        if(i==c.ring){
            if(ring.back()==ring.front()) return;
            auto result=extend_boundary(c,ring,budget-out.nodes);
            ++out.total;out.nodes+=result.nodes;
            if(result.status==ExtensionStatus::extended) ++out.extended;
            else if(result.status==ExtensionStatus::blocked) ++out.blocked;
            else ++out.unknown;
            return;
        }
        for(int a=0;a<=std::min(3,highest+1);++a) if(a!=ring[i-1]){
            ring[i]=a;visit(i+1,std::max(highest,a));
        }
    };
    visit(1,0);
    return out;
}
}
