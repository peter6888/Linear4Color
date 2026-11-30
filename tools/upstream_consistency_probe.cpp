// Build separately against the pinned upstream checkout; never linked into l4c.
#include <spdlog/fmt/ranges.h>
#include "check_reducibility.hpp"
#include <filesystem>
int main(int argc,char** argv){
    if(argc!=2)return 1;spdlog::set_level(spdlog::level::off);
    std::ifstream in(argv[1]);if(!in)return 1;auto conf=CubicConf::fromFile(in);
    if(conf.ring_size<4||conf.ring_size>14)return 1;
    GenerateColors(conf.ring_size);
    std::filesystem::create_directories("kempes/plan");
    for(int k=1;k<=conf.ring_size/2;++k){auto pairs=GetPlanarKempes(k);std::ofstream out("kempes/plan/kempes_"+std::to_string(k)+".txt");out<<pairs.size()<<'\n';for(auto& p:pairs)out<<p<<'\n';}
    auto states=LoadColorFile(conf.ring_size);
    auto base=conf.CheckColorability(states,{},false);
    auto final=CheckDReducibility(conf,Planar,false);
    std::map<std::string,std::pair<bool,bool>> rows;
    for(std::size_t i=0;i<states.size();++i)rows.emplace(states[i].StringOf(),std::make_pair(base[i],final[i]));
    for(const auto& [s,bits]:rows)std::cout<<s<<' '<<bits.first<<' '<<bits.second<<'\n';
}
