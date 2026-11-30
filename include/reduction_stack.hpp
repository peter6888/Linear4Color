#pragma once
#include "disk_reduction.hpp"
namespace l4c {
// Owns snapshots. Maps passed to push use CURRENT graph IDs, not original IDs.
// Caller supplies a valid spherical planar rotation. No occurrence search.
class ReductionStack {
    struct Layer { Configuration configuration; Adj host; std::vector<int> map; ClosureCertificate proof; };
    Adj current_;
    std::vector<Layer> layers_;
public:
    explicit ReductionStack(Adj host):current_(std::move(host)){}
    const Adj& current_rotation() const {return current_;}
    std::size_t depth() const {return layers_.size();}
    DiskReduction push(const Configuration& c,const std::vector<int>& map,const ClosureCertificate& proof){
        auto reduced=reduce_disk(c,current_,map);
        // A stack accepts universal coverage, so later coloring cannot encounter
        // an uncertified boundary. Partial proofs remain usable via recover_disk.
        if(!verify_closure(c,proof)||closure_covered(proof)!=proof.rows.size())
            throw std::invalid_argument("stack requires a complete verified closure certificate");
        Adj next(reduced.new_to_old.size());
        for(std::size_t v=0;v<next.size();++v)for(int u:current_[reduced.new_to_old[v]])
            if(reduced.old_to_new[u]>=0)next[v].push_back(reduced.old_to_new[u]);
        layers_.push_back({c,current_,map,proof});
        current_=std::move(next);
        return reduced;
    }
    // Does not consume snapshots: repeatable recovery, no partial result on error.
    std::vector<int> recover(std::vector<int> colors) const {
        Edges edges;
        for(int v=0;v<static_cast<int>(current_.size());++v)for(int u:current_[v])if(v<u)edges.emplace_back(v,u);
        if(!valid(static_cast<int>(current_.size()),edges,colors))throw std::invalid_argument("invalid smallest-graph coloring");
        for(auto it=layers_.rbegin();it!=layers_.rend();++it)
            colors=recover_disk(it->configuration,it->host,it->map,colors,it->proof).final_colors;
        return colors;
    }
};
}
