#pragma once
#include "boundary_extension.hpp"
#include <numeric>
namespace l4c {
using BoundaryPartition=std::vector<int>; // canonical block IDs; -1 outside pair
// All noncrossing partitions for a color pair, forcing endpoints of every
// two-colored ring edge into the same block. This is a SUPERSET of realizable
// exterior connectivity states; no assertion of realizability is made.
inline std::vector<BoundaryPartition> noncrossing_partitions(const std::vector<int>& ring,int a,int b){
    int r=static_cast<int>(ring.size());
    if(r<3||r>max_enumerated_ring||a<0||a>=b||b>3)throw std::invalid_argument("abstract partitions require ring 3..11 and 0 <= a < b <= 3");
    for(int i=0;i<r;++i)if(ring[i]<0||ring[i]>3||ring[i]==ring[(i+1)%r])
        throw std::invalid_argument("invalid ring coloring");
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
inline void validate_abstract_case(const Configuration& c,const std::vector<int>& ring){
    if(c.ring<3||c.ring>=static_cast<int>(c.rotation.size())||c.rotation.size()>64||ring.size()!=static_cast<std::size_t>(c.ring))
        throw std::invalid_argument("abstract case requires matching ring size and at most 64 vertices");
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
    noncrossing_partitions(ring,0,1); // validates all ring colors and size
    auto host=planar_embedding(static_cast<int>(c.rotation.size()),configuration_edges(c));
    std::vector<int> identity(c.rotation.size());std::iota(identity.begin(),identity.end(),0);
    if(!certifies_disk(c,host,identity))throw std::invalid_argument("configuration does not certify as an abstract disk");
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
inline std::vector<JointPartition> complementary_partitions(const std::vector<int>& ring,int a,int b){
    auto [c,d]=complementary_pair(a,b);
    auto first=noncrossing_partitions(ring,a,b),second=noncrossing_partitions(ring,c,d);
    std::vector<JointPartition> out;
    for(const auto& p:first)for(const auto& q:second)if(jointly_noncrossing(p,q))out.push_back({p,q});
    return out;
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
