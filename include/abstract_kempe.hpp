#pragma once
#include "boundary_extension.hpp"
#include <numeric>
#include <array>
#include <mutex>
namespace l4c {
using BoundaryPartition=std::vector<int>; // canonical block IDs; -1 outside pair
// All noncrossing partitions for a color pair, forcing endpoints of every
// two-colored ring edge into the same block. This is a SUPERSET of realizable
// exterior connectivity states; no assertion of realizability is made.
inline void validate_pair_ring(const std::vector<int>& ring,int a,int b){
    int r=static_cast<int>(ring.size());
    if(r<3||r>max_enumerated_ring||a<0||a>=b||b>3)throw std::invalid_argument("abstract partitions require ring 3..12 and 0 <= a < b <= 3");
    for(int i=0;i<r;++i)if(ring[i]<0||ring[i]>3||ring[i]==ring[(i+1)%r])
        throw std::invalid_argument("invalid ring coloring");
}
inline std::vector<BoundaryPartition> noncrossing_partitions(const std::vector<int>& ring,int a,int b){
    validate_pair_ring(ring,a,b);
    int r=static_cast<int>(ring.size());
    std::vector<BoundaryPartition> result;
    BoundaryPartition p(r,-1);
    std::function<void(int,int)> visit=[&](int l,int highest){
        if(l==r){
            if(p[0]>=0&&p[r-1]>=0&&p[0]!=p[r-1])return;
            result.push_back(p);return;
        }
        if(ring[l]!=a&&ring[l]!=b){visit(l+1,highest);return;}
        int lo=0,hi=highest+1;
        if(l>0&&p[l-1]>=0)lo=hi=p[l-1];
        for(int label=lo;label<=hi;++label){
            p[l]=label;bool cross=false;
            // Reject interleaving disjoint blocks i<j<k<l as soon as l is set.
            for(int i=0;i<l&&!cross;++i)for(int j=i+1;j<l&&!cross;++j)for(int k=j+1;k<l;++k)
                if(p[i]>=0&&p[i]==p[k]&&p[j]==label&&p[i]!=label){cross=true;break;}
            if(!cross)visit(l+1,std::max(highest,label));
        }
        p[l]=-1;
    };
    visit(0,-1);return result;
}
// Configurations must have validated .conf neighbor indices (as read by
// read_configuration). Certify the abstract disk before making universal claims.
inline void validate_abstract_disk(const Configuration& c){
    if(c.ring<3||c.ring>=static_cast<int>(c.rotation.size())||c.rotation.size()>64)
        throw std::invalid_argument("abstract disk requires 3 <= ring < vertices <= 64");
    for(int i=c.ring;i<static_cast<int>(c.rotation.size());++i){
        const auto& row=c.rotation[i];
        if(row.size()<3||row.size()>=c.rotation.size())throw std::invalid_argument("invalid configuration row");
        std::vector<int> seen;
        for(int j:row){
            if(j<0||j>=static_cast<int>(c.rotation.size())||j==i||std::find(seen.begin(),seen.end(),j)!=seen.end())
                throw std::invalid_argument("invalid configuration neighbor");
            seen.push_back(j);
        }
    }
    auto host=planar_embedding(static_cast<int>(c.rotation.size()),configuration_edges(c));
    std::vector<int> identity(c.rotation.size());std::iota(identity.begin(),identity.end(),0);
    if(!certifies_disk(c,host,identity))throw std::invalid_argument("configuration does not certify as an abstract disk");
}
inline void validate_abstract_case(const Configuration& c,const std::vector<int>& ring){
    if(ring.size()!=static_cast<std::size_t>(c.ring))
        throw std::invalid_argument("abstract case requires matching ring size");
    validate_pair_ring(ring,0,1);
    validate_abstract_disk(c);
}
struct PartitionWitness { BoundaryPartition partition; unsigned mask=0; std::vector<int> colors; };
struct PairCertificate { std::vector<int> ring; int a,b; std::vector<PartitionWitness> witnesses; };
enum class AbstractStatus { certified, unresolved, unknown };
struct AbstractSearch {
    AbstractStatus status=AbstractStatus::unresolved;
    PairCertificate certificate;
    std::uint64_t nodes=0;
};
inline int partition_blocks(const BoundaryPartition& p){if(p.empty())throw std::invalid_argument("empty partition");return *std::max_element(p.begin(),p.end())+1;}
inline std::vector<int> swap_partition(const std::vector<int>& ring,const BoundaryPartition& p,int a,int b,unsigned mask){
    auto next=ring;
    for(std::size_t i=0;i<p.size();++i)if(p[i]>=0&&(mask&(1u<<p[i])))next[i]=next[i]==a?b:a;
    return next;
}
// For EVERY partition of ONE fixed pair, provide SOME block-union swap and a
// valid extension. Passing is a sufficient concrete-exterior guarantee; failure
// is inconclusive because the abstract states overapproximate real exteriors.
inline AbstractSearch certify_one_pair(const Configuration& c,const std::vector<int>& ring,int a,int b,
                                       std::uint64_t budget=1000000){
    validate_abstract_case(c,ring);
    auto partitions=noncrossing_partitions(ring,a,b);
    AbstractSearch out;out.certificate={ring,a,b,{}};
    for(const auto& p:partitions){
        bool found=false;
        for(unsigned mask=0;mask<(1u<<partition_blocks(p));++mask){
            auto result=extend_boundary(c,swap_partition(ring,p,a,b,mask),budget-out.nodes);
            out.nodes+=result.nodes;
            if(result.status==ExtensionStatus::unknown){out.status=AbstractStatus::unknown;return out;}
            if(result.status==ExtensionStatus::extended){
                out.certificate.witnesses.push_back({p,mask,std::move(result.colors)});found=true;break;
            }
        }
        if(!found)return out;
    }
    out.status=AbstractStatus::certified;return out;
}
// Independent of extension search: re-enumerate full partition coverage, verify
// every block mask, boundary equality and every edge of every supplied witness.
inline bool verify_pair_certificate(const Configuration& c,const PairCertificate& record){
    try{
        validate_abstract_case(c,record.ring);
        auto partitions=noncrossing_partitions(record.ring,record.a,record.b);
        if(record.witnesses.size()!=partitions.size())return false;
        auto edges=configuration_edges(c);int n=static_cast<int>(c.rotation.size());
        for(std::size_t k=0;k<partitions.size();++k){
            const auto& w=record.witnesses[k];const auto& p=partitions[k];
            if(w.partition!=p||w.mask>=(1u<<partition_blocks(p))||!valid(n,edges,w.colors))return false;
            auto ring=swap_partition(record.ring,p,record.a,record.b,w.mask);
            if(!std::equal(ring.begin(),ring.end(),w.colors.begin()))return false;
        }
        return true;
    }catch(const std::invalid_argument&){return false;}
}
inline std::pair<int,int> complementary_pair(int a,int b){
    if(a<0||a>=b||b>3)throw std::invalid_argument("invalid complementary pair");
    std::vector<int> other;for(int v=0;v<4;++v)if(v!=a&&v!=b)other.push_back(v);
    return {other[0],other[1]};
}
inline bool jointly_noncrossing(const BoundaryPartition& p,const BoundaryPartition& q){
    const int r=static_cast<int>(p.size());
    if(r<3||r>max_enumerated_ring||q.size()!=p.size())throw std::invalid_argument("incompatible joint partition sizes");
    for(int i=0;i<r;++i)if((p[i]>=0)==(q[i]>=0)||p[i]<-1||q[i]<-1||p[i]>=r||q[i]>=r)
        throw std::invalid_argument("joint partitions must cover each boundary vertex once");
    std::vector<int> combined(r);
    for(int i=0;i<r;++i)combined[i]=p[i]>=0?p[i]:q[i]+r;
    for(int i=0;i<r;++i)for(int j=i+1;j<r;++j)for(int k=j+1;k<r;++k)for(int l=k+1;l<r;++l)
        if(combined[i]==combined[k]&&combined[j]==combined[l]&&combined[i]!=combined[j])return false;
    return true;
}
using JointPartition=std::pair<BoundaryPartition,BoundaryPartition>;
struct ComplementaryRuns {
    std::vector<int> groups,position_to_run,run_groups;
};
inline ComplementaryRuns complementary_runs(const std::vector<int>& ring,int a,int b){
    validate_pair_ring(ring,a,b);
    const int r=static_cast<int>(ring.size());
    ComplementaryRuns out;
    for(int i=0;i<r;++i){
        int group=(ring[i]==a||ring[i]==b)?0:1;out.groups.push_back(group);
        if(i==0||group!=out.groups[i-1])out.run_groups.push_back(group);
        out.position_to_run.push_back(static_cast<int>(out.run_groups.size())-1);
    }
    // The first and last linear runs may be one cyclic run.
    if(out.run_groups.size()>1&&out.run_groups.front()==out.run_groups.back()){
        int last=static_cast<int>(out.run_groups.size())-1;
        for(int& id:out.position_to_run)if(id==last)id=0;
        out.run_groups.pop_back();
    }
    return out;
}
// Count without enumerating states. F[l][r] counts colored noncrossing
// partitions of [l,r); H[l][k] counts their first-block prefix ending at k.
inline std::size_t complementary_partition_count(const std::vector<int>& ring,int a,int b){
    auto runs=complementary_runs(ring,a,b);const auto& group=runs.run_groups;
    int m=static_cast<int>(group.size());
    std::size_t f[max_enumerated_ring+1][max_enumerated_ring+1]={};
    std::size_t h[max_enumerated_ring+1][max_enumerated_ring+1]={};
    for(int i=0;i<=m;++i)f[i][i]=1;
    for(int length=1;length<=m;++length)for(int l=0;l+length<=m;++l){
        int r=l+length,k=r-1;
        if(length==1)h[l][k]=1;
        else if(group[l]==group[k])for(int j=l;j<k;++j)h[l][k]+=h[l][j]*f[j+1][k];
        for(int j=l;j<r;++j)f[l][r]+=h[l][j]*f[j+1][r];
    }
    return f[0][m];
}
// Immutable, certificate-independent templates for alternating cyclic runs.
// Swapping the two group names does not change which runs may share a block.
inline std::vector<BoundaryPartition> build_complementary_run_templates(int m){
    std::vector<BoundaryPartition> out;
    std::vector<int> labels(m,-1),block_group(m,-1);
    std::function<void(int,int)> visit=[&](int l,int highest){
        if(l==m){out.push_back(labels);return;}
        for(int label=0;label<=highest+1;++label){
            if(label<=highest&&block_group[label]!=l%2)continue;
            labels[l]=label;bool crossing=false;
            for(int i=0;i<l&&!crossing;++i)for(int j=i+1;j<l&&!crossing;++j)for(int k=j+1;k<l;++k)
                if(labels[i]==labels[k]&&labels[j]==label&&labels[i]!=label){crossing=true;break;}
            if(crossing)continue;
            if(label>highest)block_group[label]=l%2;
            visit(l+1,std::max(highest,label));
        }
        labels[l]=-1;
    };
    visit(0,-1);return out;
}
inline const std::vector<BoundaryPartition>& complementary_run_templates(int count){
    if(count<1||count>max_enumerated_ring||(count>1&&count%2))throw std::invalid_argument("invalid cyclic run count");
    static std::array<std::once_flag,max_enumerated_ring+1> initialized;
    static std::array<std::vector<BoundaryPartition>,max_enumerated_ring+1> table;
    std::call_once(initialized[count],[count](){table[count]=build_complementary_run_templates(count);});
    return table[count];
}
// Expand all joint states after contracting forced same-pair runs. Sorting
// expanded vectors preserves the existing V1 canonical state order exactly.
inline std::vector<JointPartition> complementary_partitions(const std::vector<int>& ring,int a,int b){
    auto runs=complementary_runs(ring,a,b);
    const int r=static_cast<int>(ring.size()),m=static_cast<int>(runs.run_groups.size());
    std::vector<JointPartition> out;
    for(const auto& labels:complementary_run_templates(m)){
        JointPartition joint{BoundaryPartition(r,-1),BoundaryPartition(r,-1)};
        std::vector<int> names[2]={std::vector<int>(m,-1),std::vector<int>(m,-1)};int next[2]={0,0};
        for(int i=0;i<r;++i){
            int group=runs.groups[i],block=labels[runs.position_to_run[i]];
            if(names[group][block]<0)names[group][block]=next[group]++;
            (group?joint.second:joint.first)[i]=names[group][block];
        }
        out.push_back(std::move(joint));
    }
    std::sort(out.begin(),out.end());return out;
}
struct ComplementWitness { JointPartition partitions; bool second=false; unsigned mask=0; std::vector<int> colors; };
struct ComplementCertificate { std::vector<int> ring; int a,b; std::vector<ComplementWitness> witnesses; };
struct ComplementSearch { AbstractStatus status=AbstractStatus::unresolved; ComplementCertificate certificate; std::uint64_t nodes=0; };
// EVERY jointly noncrossing state of two complementary pairs must admit a
// swap of a block union for EITHER pair with a valid fixed-boundary extension.
inline ComplementSearch certify_complementary(const Configuration& c,const std::vector<int>& ring,int a,int b,
                                              std::uint64_t budget=1000000){
    validate_abstract_case(c,ring);auto [other_a,other_b]=complementary_pair(a,b);
    auto states=complementary_partitions(ring,a,b);
    ComplementSearch out;out.certificate={ring,a,b,{}};
    for(const auto& joint:states){
        bool found=false;
        for(int second=0;second<2&&!found;++second){
            const auto& p=second?joint.second:joint.first;
            int u=second?other_a:a,v=second?other_b:b;
            for(unsigned mask=0;mask<(1u<<partition_blocks(p));++mask){
                auto result=extend_boundary(c,swap_partition(ring,p,u,v,mask),budget-out.nodes);
                out.nodes+=result.nodes;
                if(result.status==ExtensionStatus::unknown){out.status=AbstractStatus::unknown;return out;}
                if(result.status==ExtensionStatus::extended){
                    out.certificate.witnesses.push_back({joint,second!=0,mask,std::move(result.colors)});found=true;break;
                }
            }
        }
        if(!found)return out;
    }
    out.status=AbstractStatus::certified;return out;
}
inline bool verify_complement_certificate(const Configuration& c,const ComplementCertificate& record){
    try{
        validate_abstract_case(c,record.ring);auto [other_a,other_b]=complementary_pair(record.a,record.b);
        auto states=complementary_partitions(record.ring,record.a,record.b);
        if(record.witnesses.size()!=states.size())return false;
        auto edges=configuration_edges(c);int n=static_cast<int>(c.rotation.size());
        for(std::size_t k=0;k<states.size();++k){
            const auto& w=record.witnesses[k];
            if(w.partitions!=states[k])return false;
            const auto& p=w.second?w.partitions.second:w.partitions.first;
            if(w.mask>=(1u<<partition_blocks(p))||!valid(n,edges,w.colors))return false;
            auto ring=swap_partition(record.ring,p,w.second?other_a:record.a,w.second?other_b:record.b,w.mask);
            if(!std::equal(ring.begin(),ring.end(),w.colors.begin()))return false;
        }
        return true;
    }catch(const std::invalid_argument&){return false;}
}

}
