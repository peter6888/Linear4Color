#pragma once
#include "closure_kempe.hpp"
#include <ostream>
namespace l4c {
inline void write_closure(std::ostream& out,const Configuration& c,const ClosureCertificate& proof){
    out<<"L4C_CLOSURE_V1\n"<<c.ring<<' '<<c.rotation.size()<<' '<<proof.rows.size()<<'\n';
    for(const auto& row:proof.rows){
        out<<row.level;
        if(row.level==0){for(int a:row.colors)out<<' '<<a;out<<'\n';}
        else if(row.level>0){
            out<<' '<<row.b<<' '<<row.links.size()<<'\n';
            for(const auto& link:row.links)out<<(link.second?1:0)<<' '<<link.mask<<' '<<link.target<<'\n';
        }else out<<'\n';
    }
}
inline ClosureCertificate read_closure(const Configuration& c,std::istream& in){
    auto rings=boundary_orbits(c.ring);
    std::string version;long long r,n,count;
    if(c.rotation.size()>64||!(in>>version>>r>>n>>count)||version!="L4C_CLOSURE_V1"||r!=c.ring||
       n!=static_cast<long long>(c.rotation.size())||count!=static_cast<long long>(rings.size()))
        throw std::invalid_argument("invalid closure header");
    ClosureCertificate proof;proof.rows.resize(rings.size());
    for(std::size_t i=0;i<rings.size();++i){
        auto& row=proof.rows[i];
        if(!(in>>row.level)||row.level < -1||row.level>static_cast<int>(rings.size()))throw std::invalid_argument("invalid closure rank");
        if(row.level==0){
            row.colors.resize(c.rotation.size());for(int& a:row.colors)if(!(in>>a))throw std::invalid_argument("truncated closure base witness");
        }else if(row.level>0){
            long long size;
            if(!(in>>row.b>>size)||row.b<1||row.b>3||size<0)throw std::invalid_argument("invalid closure split/count");
            if(static_cast<unsigned long long>(size)!=complementary_partitions(rings[i],0,row.b).size())
                throw std::invalid_argument("incomplete closure state coverage");
            for(long long k=0;k<size;++k){
                int second;long long mask,target;
                if(!(in>>second>>mask>>target)||(second!=0&&second!=1)||mask<0||mask>=static_cast<long long>(1u<<c.ring)||target<0||target>=count)
                    throw std::invalid_argument("invalid closure link");
                row.links.push_back({second!=0,static_cast<unsigned>(mask),static_cast<std::size_t>(target)});
            }
        }
    }
    std::string extra;if(in>>extra)throw std::invalid_argument("trailing closure data");
    return proof;
}
}
