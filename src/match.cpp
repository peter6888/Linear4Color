#include "configuration_packing.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
int main(int argc,char** argv){
    try{
        const bool pack=argc==3&&std::string(argv[1])=="--pack";
        const bool disk=pack||(argc==3&&std::string(argv[1])=="--disk");
        if(argc!=2&&!disk) throw std::invalid_argument("usage: l4c_match [--disk|--pack] <.conf file or directory> < graph.txt");
        const char* input=argv[disk?2:1];
        int n,m;
        if(!(std::cin>>n>>m)||n<0||m<0) throw std::invalid_argument("invalid graph header");
        l4c::Edges edges;
        for(int i=0;i<m;++i){int u,v;if(!(std::cin>>u>>v)) throw std::invalid_argument("invalid edge row");edges.emplace_back(u,v);}
        auto host=l4c::planar_embedding(n,edges);
        std::vector<fs::path> files;
        if(fs::is_directory(input)){
            for(const auto& e:fs::directory_iterator(input)) if(e.is_regular_file()&&e.path().extension()==".conf") files.push_back(e.path());
        }else files.emplace_back(input);
        std::sort(files.begin(),files.end());
        if(files.empty()) throw std::invalid_argument("no configuration files");
        l4c::ConfigurationPacking packing(host);
        std::size_t matched=0,skipped=0;
        for(const auto& p:files){
            std::ifstream f(p);
            l4c::Configuration c;
            try{if(!f) throw std::invalid_argument("cannot open file"); c=l4c::read_configuration(f);}
            catch(const std::invalid_argument& e){++skipped;std::cerr<<p<<": "<<e.what()<<'\n';continue;}
            do{
                auto map=pack?packing.take(c):l4c::match_configuration(c,host,[&](const auto& m){return !disk||l4c::certifies_disk(c,host,m);});
                if(map.empty()) break;
                ++matched;std::cout<<p.filename().string();for(int v:map)std::cout<<' '<<v;std::cout<<'\n';
            }while(pack);
        }
        std::cerr<<"patterns="<<files.size()<<" matched="<<matched<<" skipped="<<skipped<<'\n';
        return skipped?2:0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
