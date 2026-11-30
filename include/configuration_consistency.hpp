#pragma once
#include "consistency.hpp"
namespace l4c {
inline bool verifies_extension_seed(const Configuration& c,const std::vector<int>& edge_state,
        const std::vector<int>& colors){
    auto boundary=boundary_vertex_colors(edge_state);
    if(boundary.size()!=static_cast<std::size_t>(c.ring))return false;
    if(!valid(static_cast<int>(c.rotation.size()),configuration_edges(c),colors))return false;
    return std::equal(boundary.begin(),boundary.end(),colors.begin());
}
struct ConfigurationConsistency {
    std::vector<ExtensionResult> extensions; // same lexicographic edge-state order
    ConsistencyResult closure;
    std::size_t base=0,blocked=0,unknown=0;
    std::uint64_t nodes=0;
};
inline constexpr std::uint64_t default_consistency_node_budget = 1000000;
// Experimental configuration diagnostic. No serialized strategy certificate or
// claim of equivalence with the upstream checker is implied by complete closure.
inline ConfigurationConsistency check_configuration_consistency(const Configuration& c,
        std::uint64_t node_budget=default_consistency_node_budget,ConsistencyLimits limits={}){
    auto states=edge_boundary_states(c.ring);
    validate_abstract_case(c,boundary_vertex_colors(states.front()));
    ConfigurationConsistency out;std::vector<bool> seeds(states.size(),false);
    for(std::size_t i=0;i<states.size();++i){
        auto extension=extend_boundary(c,boundary_vertex_colors(states[i]),node_budget-out.nodes);
        out.nodes+=extension.nodes;
        if(extension.status==ExtensionStatus::extended){
            if(!verifies_extension_seed(c,states[i],extension.colors))throw std::logic_error("invalid consistency seed witness");
            seeds[i]=true;++out.base;
        }else if(extension.status==ExtensionStatus::blocked)++out.blocked;
        else ++out.unknown;
        out.extensions.push_back(std::move(extension));
    }
    out.closure=consistency_closure(c.ring,seeds,limits);
    return out;
}
}
