#pragma once
#include "disk_reduction.hpp"
namespace l4c {
// Owns snapshots. Maps passed to push use CURRENT graph IDs, not original IDs.
// Caller supplies a valid spherical planar rotation. No occurrence search.
struct StackRecovery { std::vector<int> colors; std::vector<KempeSequence> layers; bool cancelled=false; };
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
private:
    StackRecovery recover_impl(std::vector<int> colors,bool keep_trace,const std::function<bool()>& cancelled={}) const {
        StackRecovery result;
        auto stop=[&](){if(cancelled&&cancelled()){result={};result.cancelled=true;return true;}return false;};
        if(stop())return result;
        Edges edges;
        for(int v=0;v<static_cast<int>(current_.size());++v)for(int u:current_[v])if(v<u)edges.emplace_back(v,u);
        if(!valid(static_cast<int>(current_.size()),edges,colors))throw std::invalid_argument("invalid smallest-graph coloring");
        for(auto it=layers_.rbegin();it!=layers_.rend();++it){
            if(stop())return result;
            auto record=recover_disk(it->configuration,it->host,it->map,colors,it->proof);
            if(keep_trace){
                colors=record.final_colors;result.layers.push_back(std::move(record));
            }else colors=std::move(record.final_colors);
        }
        if(stop())return result;
        result.colors=std::move(colors);return result;
    }
    // Does not consume snapshots: repeatable recovery, no partial result on error.
public:
    StackRecovery recover_with_control(std::vector<int> colors,const std::function<bool()>& cancelled) const {
        return recover_impl(std::move(colors),false,cancelled);
    }
    StackRecovery recover_with_trace(std::vector<int> colors) const {
        return recover_impl(std::move(colors),true);
    }
    std::vector<int> recover(std::vector<int> colors) const {
        return recover_impl(std::move(colors),false).colors;
    }
};
}
