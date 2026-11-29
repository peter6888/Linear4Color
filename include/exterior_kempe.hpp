#pragma once
#include "boundary_extension.hpp"
namespace l4c {
// Host must be a valid simple spherical planar rotation system (the CLI computes
// it with Boost). Exactly the mapped configuration interior is uncolored (-1).
struct KempeCase { Configuration configuration; Adj host; std::vector<int> map,colors; };
struct KempeRecord {
    int a=-1,b=-1,seed=-1; // all -1: direct extension, no exterior swap
    std::vector<int> component,final_colors;
};
enum class KempeStatus { extended, no_single_swap, unknown };
struct KempeSearch {
    KempeStatus status;
    KempeRecord record;
    std::uint64_t attempts=0,nodes=0;
};
inline std::vector<char> validate_kempe_case(const KempeCase& x){
    const auto& c=x.configuration;const auto& h=x.host;
    if(x.colors.size()!=h.size()||!certifies_disk(c,h,x.map))
        throw std::invalid_argument("case requires a disk-certified mapped occurrence and one color per host vertex");
    std::vector<char> interior(h.size(),0);
    for(int i=c.ring;i<static_cast<int>(x.map.size());++i)interior[x.map[i]]=1;
    for(int v=0;v<static_cast<int>(h.size());++v){
        if(interior[v]){if(x.colors[v]!=-1)throw std::invalid_argument("configuration interior must be uncolored");}
        else if(x.colors[v]<0||x.colors[v]>3)throw std::invalid_argument("exterior must be colored 0..3");
        for(int u:h[v])if(!interior[v]&&!interior[u]&&x.colors[v]==x.colors[u])
            throw std::invalid_argument("exterior coloring is improper");
    }
    return interior;
}
// Extract one actual exterior component, including ring edges and exterior
// vertices. Paths through the deleted configuration interior are forbidden.
inline std::vector<int> exterior_component(const KempeCase& x,const std::vector<char>& interior,
                                           int a,int b,int seed){
    if(a<0||a>=b||b>3||seed<0||seed>=static_cast<int>(x.host.size())||interior[seed]||
       (x.colors[seed]!=a&&x.colors[seed]!=b))throw std::invalid_argument("invalid exterior component seed/pair");
    std::vector<char> seen(x.host.size(),0);std::vector<int> queue{seed};seen[seed]=1;
    for(std::size_t k=0;k<queue.size();++k)for(int u:x.host[queue[k]])
        if(!interior[u]&&!seen[u]&&(x.colors[u]==a||x.colors[u]==b)){seen[u]=1;queue.push_back(u);}
    std::sort(queue.begin(),queue.end());return queue;
}
// Replay independently of the extension search: recompute the exterior
// component, check every preserved/swapped color and every final host edge.
inline bool verify_kempe_record(const KempeCase& x,const KempeRecord& record){
    try{
        auto interior=validate_kempe_case(x);
        auto expected=x.colors;
        if(record.a==-1&&record.b==-1&&record.seed==-1){if(!record.component.empty())return false;}
        else{
            auto actual=exterior_component(x,interior,record.a,record.b,record.seed);
            if(actual!=record.component)return false;
            for(int v:actual)expected[v]=(expected[v]==record.a?record.b:record.a);
        }
        if(record.final_colors.size()!=expected.size())return false;
        for(int v=0;v<static_cast<int>(expected.size());++v){
            int a=record.final_colors[v];if(a<0||a>3)return false;
            if(!interior[v]&&a!=expected[v])return false;
            for(int u:x.host[v])if(a==record.final_colors[u])return false;
        }
        return true;
    }catch(const std::invalid_argument&){return false;}
}
// Bounded diagnostic: direct extension, then ONE component swap in the initial
// exterior coloring. It does not enumerate swap sequences or possible exteriors.
inline KempeSearch search_single_kempe(const KempeCase& x,std::uint64_t budget=1000000){
    auto interior=validate_kempe_case(x);
    KempeSearch out{KempeStatus::no_single_swap,{}};
    bool unknown=false;
    auto attempt=[&](KempeRecord record){
        auto colors=x.colors;
        for(int v:record.component)colors[v]=(colors[v]==record.a?record.b:record.a);
        std::vector<int> ring;
        for(int i=0;i<x.configuration.ring;++i)ring.push_back(colors[x.map[i]]);
        auto result=extend_boundary(x.configuration,ring,budget-out.nodes);
        ++out.attempts;out.nodes+=result.nodes;
        if(result.status==ExtensionStatus::unknown){unknown=true;return false;}
        if(result.status==ExtensionStatus::blocked)return false;
        for(int i=x.configuration.ring;i<static_cast<int>(x.map.size());++i)colors[x.map[i]]=result.colors[i];
        record.final_colors=std::move(colors);
        if(!verify_kempe_record(x,record))throw std::logic_error("Kempe record replay failed");
        out.status=KempeStatus::extended;out.record=std::move(record);return true;
    };
    if(attempt({}))return out;
    if(out.nodes==budget){out.status=KempeStatus::unknown;return out;}
    for(int a=0;a<4;++a)for(int b=a+1;b<4;++b){
        std::vector<char> seen(x.host.size(),0);
        for(int i=0;i<x.configuration.ring;++i){
            int seed=x.map[i];
            if(seen[seed]||(x.colors[seed]!=a&&x.colors[seed]!=b))continue;
            auto component=exterior_component(x,interior,a,b,seed);
            for(int v:component)seen[v]=1;
            if(attempt({a,b,seed,std::move(component),{}}))return out;
            if(out.nodes==budget){out.status=KempeStatus::unknown;return out;}
        }
    }
    if(unknown)out.status=KempeStatus::unknown;
    return out;
}
}
