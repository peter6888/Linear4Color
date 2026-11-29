#pragma once
#include "kempe_sequence.hpp"
#include <ostream>
namespace l4c {
inline KempeCase read_kempe_case(Configuration c,std::istream& in){
    int n,m;if(!(in>>n>>m)||n<0||m<0)throw std::invalid_argument("invalid host header");
    Edges edges;
    for(int i=0;i<m;++i){int u,v;if(!(in>>u>>v))throw std::invalid_argument("missing host edge");edges.emplace_back(u,v);}
    auto host=planar_embedding(n,edges);
    std::vector<int> map(c.rotation.size()),colors(n);
    for(int& v:map)if(!(in>>v))throw std::invalid_argument("missing configuration mapping");
    for(int& a:colors)if(!(in>>a))throw std::invalid_argument("missing host color");
    std::string extra;if(in>>extra)throw std::invalid_argument("trailing case data");
    KempeCase x{std::move(c),std::move(host),std::move(map),std::move(colors)};
    validate_kempe_case(x);return x;
}
inline void write_kempe_record(std::ostream& out,const KempeRecord& x){
    out<<"L4C_KEMPE_V1\n"<<x.a<<' '<<x.b<<' '<<x.seed<<'\n'<<x.component.size();
    for(int v:x.component)out<<' '<<v;
    out<<'\n'<<x.final_colors.size();for(int a:x.final_colors)out<<' '<<a;out<<'\n';
}
inline KempeRecord read_kempe_record(std::istream& in,std::size_t host_size){
    std::string version;KempeRecord x;long long count;
    if(!(in>>version)||version!="L4C_KEMPE_V1"||!(in>>x.a>>x.b>>x.seed))throw std::invalid_argument("invalid record header");
    if(!(in>>count)||count<0||static_cast<unsigned long long>(count)>host_size)throw std::invalid_argument("invalid component size");
    x.component.resize(static_cast<std::size_t>(count));
    for(int& v:x.component)if(!(in>>v))throw std::invalid_argument("truncated component");
    if(!(in>>count)||count<0||static_cast<unsigned long long>(count)!=host_size)throw std::invalid_argument("invalid final color count");
    x.final_colors.resize(host_size);
    for(int& a:x.final_colors)if(!(in>>a))throw std::invalid_argument("truncated final colors");
    std::string extra;if(in>>extra)throw std::invalid_argument("trailing record data");
    return x;
}
inline void write_kempe_sequence(std::ostream& out,const KempeSequence& x){
    out<<"L4C_KEMPE_V2\n"<<x.steps.size()<<'\n';
    for(const auto& step:x.steps){
        out<<step.a<<' '<<step.b<<' '<<step.seed<<' '<<step.component.size();
        for(int v:step.component)out<<' '<<v;
        out<<'\n';
    }
    out<<x.final_colors.size();for(int a:x.final_colors)out<<' '<<a;out<<'\n';
}
inline KempeSequence read_kempe_sequence(std::istream& in,std::size_t host_size){
    std::string version;long long count;
    if(!(in>>version>>count)||version!="L4C_KEMPE_V2"||count<0||count>1024)
        throw std::invalid_argument("invalid sequence header or step count");
    KempeSequence x;
    for(long long k=0;k<count;++k){
        KempeStep step;long long size;
        if(!(in>>step.a>>step.b>>step.seed>>size)||size<0||static_cast<unsigned long long>(size)>host_size)
            throw std::invalid_argument("invalid sequence step");
        step.component.resize(static_cast<std::size_t>(size));
        for(int& v:step.component)if(!(in>>v))throw std::invalid_argument("truncated sequence component");
        x.steps.push_back(std::move(step));
    }
    if(!(in>>count)||count<0||static_cast<unsigned long long>(count)!=host_size)
        throw std::invalid_argument("invalid sequence final color count");
    x.final_colors.resize(host_size);
    for(int& a:x.final_colors)if(!(in>>a))throw std::invalid_argument("truncated sequence final colors");
    std::string extra;if(in>>extra)throw std::invalid_argument("trailing sequence data");
    return x;
}

}
