#pragma once
#include "closure_kempe.hpp"
namespace l4c {
using EndpointMatching=std::vector<int>; // endpoint index -> partner index
// Independent Catalan recursion on ordered boundary endpoints, not vertex blocks.
inline std::vector<EndpointMatching> planar_endpoint_matchings(int endpoints){
    if(endpoints<0||endpoints>18||endpoints%2)throw std::invalid_argument("endpoint count must be even in 0..18");
    EndpointMatching partner(endpoints,-1);std::vector<EndpointMatching> result;
    std::function<void(std::vector<std::pair<int,int>>)> visit=[&](auto pending){
        if(pending.empty()){result.push_back(partner);return;}
        auto [lo,hi]=pending.back();pending.pop_back();
        if(lo==hi){visit(std::move(pending));return;}
        for(int j=lo+1;j<hi;j+=2){
            partner[lo]=j;partner[j]=lo;
            auto next=pending;next.emplace_back(lo+1,j);next.emplace_back(j+1,hi);visit(std::move(next));
        }
    };
    visit({{0,endpoints}});return result;
}
inline std::vector<int> boundary_edge_colors(const std::vector<int>& vertices){
    if(vertices.size()<3||vertices.size()>18)throw std::invalid_argument("ring size must be 3..18");
    std::vector<int> edges;
    for(std::size_t i=0;i<vertices.size();++i){
        int a=vertices[i],b=vertices[(i+1)%vertices.size()];
        if(a<0||a>3||b<0||b>3||a==b)throw std::invalid_argument("invalid boundary vertex coloring");
        edges.push_back(a^b);
    }
    return edges;
}
inline std::vector<int> boundary_vertex_colors(const std::vector<int>& edges){
    if(edges.size()<3||edges.size()>18)throw std::invalid_argument("ring size must be 3..18");
    int value=0;std::vector<int> vertices;
    for(int a:edges){if(a<1||a>3)throw std::invalid_argument("invalid boundary edge color");vertices.push_back(value);value^=a;}
    if(value)throw std::invalid_argument("boundary edge XOR must vanish");
    return canonical_ring(vertices);
}
}
