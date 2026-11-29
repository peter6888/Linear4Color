#pragma once
#include "configuration.hpp"
#include <set>
namespace l4c {
// Host is a simple spherical planar rotation system. Certifies a triangulated disk
// in its connected component, NOT D-reducibility or obstructing-cycle hypotheses.
inline bool certifies_disk(const Configuration& c,const Adj& host,const std::vector<int>& map){
    const int n=static_cast<int>(c.rotation.size()),r=c.ring;
    if(r<3||r>=n||map.size()!=c.rotation.size()) return false;
    std::set<int> unique;
    for(int v:map) if(v<0||v>=static_cast<int>(host.size())||!unique.insert(v).second) return false;
    std::vector<std::set<int>> expected(r);
    long long degree_sum=0,spokes=0;
    for(int i=r;i<n;++i){
        const auto& row=c.rotation[i];
        if(row.size()!=host[map[i]].size()||row.size()<3) return false;
        std::set<int> neighbors;
        for(int j:row){
            if(j<0||j>=n||j==i||!neighbors.insert(j).second) return false;
            if(j<r){expected[j].insert(map[i]);++spokes;}
            else if(std::find(c.rotation[j].begin(),c.rotation[j].end(),i)==c.rotation[j].end()) return false;
        }
        degree_sum+=row.size();
    }
    // Euler's edge count for a simple triangulated disk with r boundary vertices.
    if((degree_sum+spokes)%2||r+(degree_sum+spokes)/2!=3LL*n-r-3) return false;
    // Ensure all interior vertices belong to one connected interior.
    std::set<int> reached{r}; std::vector<int> queue{r};
    for(std::size_t k=0;k<queue.size();++k) for(int j:c.rotation[queue[k]])
        if(j>=r&&reached.insert(j).second) queue.push_back(j);
    if(reached.size()!=static_cast<std::size_t>(n-r)) return false;
    for(int sign:{1,-1}){
        bool ok=true;
        // All interior rotations must agree with a single global orientation.
        for(int i=r;i<n&&ok;++i){
            const auto& a=c.rotation[i];const auto& b=host[map[i]];
            const int d=static_cast<int>(a.size());
            auto it=std::find(b.begin(),b.end(),map[a[0]]);
            if(it==b.end()){ok=false;break;}
            int start=static_cast<int>(it-b.begin());
            for(int k=0;k<d;++k) if(b[(start+sign*k+d)%d]!=map[a[k]]){ok=false;break;}
        }
        if(!ok) continue;
        // The ring's inside wedge must be exactly its incident pattern interior.
        // Use one consistent direction for every ring vertex. Opposite convention
        // is also checked: the serialized ring orientation need not define a face side.
        for(int side:{1,-1}){
            bool boundary_ok=true;
            for(int i=0;i<r&&boundary_ok;++i){
                const auto& row=host[map[i]];
                int prev=map[(i+r-1)%r],next=map[(i+1)%r],d=static_cast<int>(row.size());
                auto a=std::find(row.begin(),row.end(),prev),b=std::find(row.begin(),row.end(),next);
                if(a==row.end()||b==row.end()||expected[i].empty()){boundary_ok=false;break;}
                int k=static_cast<int>(a-row.begin()),end=static_cast<int>(b-row.begin());
                std::set<int> wedge;
                for(k=(k+side+d)%d;k!=end;k=(k+side+d)%d) wedge.insert(row[k]);
                boundary_ok=wedge==expected[i];
            }
            if(boundary_ok) return true;
        }
    }
    return false;
}
// Reconstruct the abstract disk graph for corpus self-tests. Does not assume that
// an arbitrary planar embedding will reproduce the serialized rotation.
inline Edges configuration_edges(const Configuration& c){
    Edges edges;
    for(int i=0;i<c.ring;++i) edges.emplace_back(i,(i+1)%c.ring);
    for(int i=c.ring;i<static_cast<int>(c.rotation.size());++i)
        for(int j:c.rotation[i]) if(j<i) edges.emplace_back(i,j);
    return edges;
}
}
