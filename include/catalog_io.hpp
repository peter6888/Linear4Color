#pragma once
#include "automatic_reduction.hpp"
#include "closure_io.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
namespace l4c {
// Relative paths resolve against the manifest parent, not the process cwd.
inline std::vector<CertifiedConfiguration> read_catalog(const std::filesystem::path& path){
    std::ifstream in(path);std::string version;long long count;
    if(!(in>>version>>count)||version!="L4C_CATALOG_V1"||count<0||count>10000)
        throw std::invalid_argument("invalid catalog header");
    std::vector<CertifiedConfiguration> result;
    for(long long i=0;i<count;++i){
        std::string conf_path,proof_path;
        if(!(in>>std::quoted(conf_path)>>std::quoted(proof_path))||conf_path.empty()||proof_path.empty())
            throw std::invalid_argument("invalid catalog entry");
        std::ifstream conf(path.parent_path()/conf_path),proof(path.parent_path()/proof_path);
        if(!conf||!proof)throw std::invalid_argument("cannot open catalog entry "+std::to_string(i));
        auto c=read_configuration(conf);auto certificate=read_closure(c,proof);
        if(!verify_closure(c,certificate)||closure_covered(certificate)!=certificate.rows.size())
            throw std::invalid_argument("catalog entry is not completely certified: "+std::to_string(i));
        result.push_back({std::move(c),std::move(certificate)});
    }
    std::string extra;if(in>>extra)throw std::invalid_argument("trailing catalog data");
    return result;
}
}
