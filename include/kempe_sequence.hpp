#pragma once
#include "exterior_kempe.hpp"
#include <map>
namespace l4c {
struct KempeStep { int a,b,seed; std::vector<int> component; };
struct KempeSequence { std::vector<KempeStep> steps; std::vector<int> final_colors; };
enum class SequenceStatus { extended, depth_limit, exhausted, unknown };
struct SequenceLimits { std::size_t depth=3,states=1000; std::uint64_t nodes=1000000; };
struct SequenceSearch {
    SequenceStatus status=SequenceStatus::unknown;
    KempeSequence record;
    std::size_t states=0,attempts=0;
    std::uint64_t nodes=0;
};
inline bool verify_kempe_sequence(const KempeCase& initial,const KempeSequence& record){
    try{
        auto interior=validate_kempe_case(initial);auto current=initial;
        for(const auto& step:record.steps){
            auto actual=exterior_component(current,interior,step.a,step.b,step.seed);
            if(actual!=step.component)return false;
            for(int v:actual)current.colors[v]=current.colors[v]==step.a?step.b:step.a;
        }
        return verify_kempe_record(current,{-1,-1,-1,{},record.final_colors});
    }catch(const std::invalid_argument&){return false;}
}
// BFS of full labeled exterior colorings. Include components NOT meeting the
// ring: they can change later connectivity. Never deduplicate by ring alone.
// Exhausted applies only to the Kempe orbit of this supplied exterior graph.
inline SequenceSearch search_kempe_sequence(const KempeCase& initial,SequenceLimits limits={}){
    auto interior=validate_kempe_case(initial);
    if(initial.host.size()>256||limits.depth>1024)throw std::invalid_argument("sequence search supports at most 256 host vertices and depth 1024");
    SequenceSearch out;
    if(limits.states==0)return out;
    struct State { std::vector<int> colors; std::size_t parent,depth; KempeStep step; };
    std::vector<State> states{{initial.colors,0,0,{-1,-1,-1,{}}}};
    std::map<std::vector<int>,std::size_t> visited{{initial.colors,0}};
    bool depth_cut=false;
    for(std::size_t index=0;index<states.size();++index){
        // Copy before growing the state vector: push_back invalidates references.
        auto current=initial;current.colors=states[index].colors;
        std::size_t depth=states[index].depth;
        std::vector<int> ring;
        for(int i=0;i<initial.configuration.ring;++i)ring.push_back(current.colors[initial.map[i]]);
        auto extension=extend_boundary(initial.configuration,ring,limits.nodes-out.nodes);
        ++out.attempts;out.nodes+=extension.nodes;out.states=states.size();
        if(extension.status==ExtensionStatus::unknown)return out;
        if(extension.status==ExtensionStatus::extended){
            out.record.final_colors=current.colors;
            for(int i=initial.configuration.ring;i<static_cast<int>(initial.map.size());++i)
                out.record.final_colors[initial.map[i]]=extension.colors[i];
            for(std::size_t k=index;k!=0;k=states[k].parent)out.record.steps.push_back(states[k].step);
            std::reverse(out.record.steps.begin(),out.record.steps.end());
            if(!verify_kempe_sequence(initial,out.record))throw std::logic_error("sequence replay failed");
            out.status=SequenceStatus::extended;return out;
        }
        for(int a=0;a<4;++a)for(int b=a+1;b<4;++b){
            std::vector<char> seen(initial.host.size(),0);
            for(int seed=0;seed<static_cast<int>(initial.host.size());++seed){
                if(interior[seed]||seen[seed]||(current.colors[seed]!=a&&current.colors[seed]!=b))continue;
                auto component=exterior_component(current,interior,a,b,seed);
                auto next=current.colors;
                for(int v:component){seen[v]=1;next[v]=next[v]==a?b:a;}
                if(visited.count(next))continue;
                if(depth==limits.depth){depth_cut=true;continue;}
                if(states.size()==limits.states){out.states=states.size();return out;}
                visited.emplace(next,states.size());
                states.push_back({std::move(next),index,depth+1,{a,b,seed,std::move(component)}});
            }
        }
    }
    out.states=states.size();
    out.status=depth_cut?SequenceStatus::depth_limit:SequenceStatus::exhausted;
    return out;
}
}
