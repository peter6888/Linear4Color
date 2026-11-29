#pragma once
#include "abstract_kempe.hpp"
#include <ostream>
namespace l4c {
inline void write_complement_certificate(std::ostream& out,const ComplementCertificate& x){
    out<<"L4C_COMPLEMENT_V1\n"<<x.ring.size();for(int a:x.ring)out<<' '<<a;
    out<<'\n'<<x.a<<' '<<x.b<<' '<<x.witnesses.size()<<'\n';
    for(const auto& w:x.witnesses){
        for(int block:w.partitions.first)out<<block<<' ';
        for(int block:w.partitions.second)out<<block<<' ';
        out<<(w.second?1:0)<<' ';
        out<<w.mask<<' '<<w.colors.size();for(int a:w.colors)out<<' '<<a;out<<'\n';
    }
}
inline ComplementCertificate read_complement_certificate(const Configuration& c,std::istream& in){
    if(c.rotation.size()>64)throw std::invalid_argument("certificate configuration too large");
    std::string version;int r;ComplementCertificate x;long long count;
    if(!(in>>version>>r)||version!="L4C_COMPLEMENT_V1"||r!=c.ring||r<3||r>max_enumerated_ring)
        throw std::invalid_argument("invalid pair certificate header");
    x.ring.resize(r);for(int& a:x.ring)if(!(in>>a))throw std::invalid_argument("missing ring color");
    if(!(in>>x.a>>x.b>>count)||count<0)throw std::invalid_argument("invalid pair/coverage count");
    auto partition_count=complementary_partition_count(x.ring,x.a,x.b);
    if(static_cast<unsigned long long>(count)!=partition_count)throw std::invalid_argument("incomplete partition coverage");
    for(long long k=0;k<count;++k){
        ComplementWitness w;w.partitions.first.resize(r);w.partitions.second.resize(r);
        for(auto* p:{&w.partitions.first,&w.partitions.second})for(int& block:*p)if(!(in>>block))throw std::invalid_argument("missing partition entry");
        int second;if(!(in>>second)||(second!=0&&second!=1))throw std::invalid_argument("invalid pair choice");
        w.second=second!=0;
        long long mask,n;
        if(!(in>>mask>>n)||mask<0||mask>=static_cast<long long>(1u<<r)||n!=static_cast<long long>(c.rotation.size()))throw std::invalid_argument("invalid mask/witness size");
        w.mask=static_cast<unsigned>(mask);w.colors.resize(c.rotation.size());
        for(int& a:w.colors)if(!(in>>a))throw std::invalid_argument("missing witness color");
        x.witnesses.push_back(std::move(w));
    }
    std::string extra;if(in>>extra)throw std::invalid_argument("trailing pair certificate data");
    return x;
}
}
