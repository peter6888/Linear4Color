#include "disk_certificate.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numeric>
namespace fs=std::filesystem;
int main(int argc,char** argv){
    try{
        if(argc!=2) throw std::invalid_argument("usage: l4c_audit <configuration directory>");
        std::vector<fs::path> files;
        for(const auto& e:fs::directory_iterator(argv[1]))
            if(e.is_regular_file()&&e.path().extension()==".conf") files.push_back(e.path());
        std::sort(files.begin(),files.end());
        if(files.empty()) throw std::invalid_argument("no configuration files");
        std::size_t passed=0,failed=0;
        for(const auto& path:files){
            try{
                std::ifstream in(path);auto c=l4c::read_configuration(in);
                int n=static_cast<int>(c.rotation.size());
                auto host=l4c::planar_embedding(n,l4c::configuration_edges(c));
                std::vector<int> identity(n);std::iota(identity.begin(),identity.end(),0);
                if(!l4c::certifies_disk(c,host,identity)) throw std::runtime_error("disk certificate failed in reconstructed embedding");
                auto match=l4c::match_configuration(c,host);
                if(match.empty()) throw std::runtime_error("structural self-match failed");
                ++passed;
            }catch(const std::exception& e){++failed;std::cerr<<path.filename().string()<<": "<<e.what()<<'\n';}
        }
        std::cout<<"patterns="<<files.size()<<" passed="<<passed<<" failed="<<failed<<'\n';
        return failed?2:0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
