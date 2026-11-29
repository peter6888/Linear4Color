#pragma once
#include "linear4color.hpp"
#include <algorithm>
#include <istream>
#include <functional>
#include <stdexcept>
#include <string>
namespace l4c {
// Official .conf format: 1-based IDs, ring first, full cyclic rotations of interior vertices.
struct Configuration {
    int ring=0;
    Adj rotation;
};
inline Configuration read_configuration(std::istream& in) {
    int n,r;
    if(!(in>>n>>r)||r<3||n<=r||n>10000) throw std::invalid_argument("invalid configuration header");
    Configuration c{r,Adj(n)};
    for(int i=r;i<n;++i){
        int id,d;
        if(!(in>>id>>d)||id!=i+1||d<3||d>=n) throw std::invalid_argument("invalid interior row");
        for(int j=0;j<d;++j){
            int u;
            if(!(in>>u)||u<1||u>n||u==id||std::find(c.rotation[i].begin(),c.rotation[i].end(),u-1)!=c.rotation[i].end())
                throw std::invalid_argument("invalid configuration neighbor");
            c.rotation[i].push_back(u-1);
        }
    }
    std::string extra;
    if(in>>extra) throw std::invalid_argument("trailing configuration data");
    std::vector<char> seen(n,0);
    std::vector<int> queue{r}; seen[r]=1;
    for(std::size_t j=0;j<queue.size();++j){
        int v=queue[j];
        for(int u:c.rotation[v]){
            if(u>=r){
                if(std::find(c.rotation[u].begin(),c.rotation[u].end(),v)==c.rotation[u].end())
                    throw std::invalid_argument("asymmetric interior edge");
                if(!seen[u]) queue.push_back(u);
            }
            seen[u]=1;
        }
    }
    if(std::find(seen.begin(),seen.end(),0)!=seen.end()) throw std::invalid_argument("unsupported disconnected interior or unused ring vertex");
    return c;
}
// Diagnostic structural match only. Host must be a valid simple planar rotation system.
// Checks injection, exact interior degrees/rotations and all ring edges, allowing exterior ring chords.
// Does NOT certify the disk side, short-cycle hypotheses, or reducibility of a host occurrence.
// Returns configuration-ID -> host-ID mapping, or empty. Both global orientations are tried.
inline std::vector<int> match_configuration(const Configuration& c,const Adj& host,
        const std::function<bool(const std::vector<int>&)>& accept={}){
    const int r=c.ring,n=static_cast<int>(c.rotation.size());
    if(r<3||r>=n) throw std::invalid_argument("invalid configuration");
    const int root=r;
    const int d=static_cast<int>(c.rotation[root].size());
    if(d<3) throw std::invalid_argument("invalid root");
    for(int v=0;v<static_cast<int>(host.size());++v){
        if(host[v].size()!=static_cast<std::size_t>(d)) continue;
        for(int sign:{1,-1}) for(int shift=0;shift<d;++shift){
            std::vector<int> map(n,-1),queue{root}; map[root]=v;
            auto bind=[&](int p,int h){
                if(h<0||h>=static_cast<int>(host.size())||p<0||p>=n) return false;
                if(map[p]>=0) return map[p]==h;
                if(std::find(map.begin(),map.end(),h)!=map.end()) return false;
                map[p]=h; if(p>=r) queue.push_back(p); return true;
            };
            bool ok=true;
            for(std::size_t i=0;i<queue.size()&&ok;++i){
                int p=queue[i],h=map[p],k=static_cast<int>(c.rotation[p].size());
                if(k<3||host[h].size()!=static_cast<std::size_t>(k)){ok=false;break;}
                int start=shift;
                if(p!=root){
                    start=-1;
                    for(int j=0;j<k;++j){
                        int a=c.rotation[p][j];
                        if(a<r||a>=n||map[a]<0) continue;
                        auto it=std::find(host[h].begin(),host[h].end(),map[a]);
                        if(it==host[h].end()) {ok=false;break;}
                        start=(static_cast<int>(it-host[h].begin())-sign*j+k)%k; break;
                    }
                    if(start<0) ok=false;
                }
                for(int j=0;j<k&&ok;++j) ok=bind(c.rotation[p][j],host[h][(start+sign*j+k)%k]);
            }
            if(!ok||std::find(map.begin(),map.end(),-1)!=map.end()) continue;
            for(int j=0;j<r&&ok;++j){
                const auto& row=host[map[j]];
                ok=std::find(row.begin(),row.end(),map[(j+1)%r])!=row.end();
            }
            if(ok&&(!accept||accept(map))) return map;
        }
    }
    return {};
}
}
