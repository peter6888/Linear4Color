#include "boundary_extension.hpp"
#include <sstream>
using namespace l4c;
void require(bool b){if(!b)throw std::runtime_error("boundary extension test failed");}
int main(){
    std::istringstream in("5 4\n5 4 1 2 3 4\n");
    auto c=read_configuration(in);
    // Exhaust all 256 labeled boundaries, comparing against an independent
    // brute-force enumeration of the single interior vertex's four colors.
    for(int code=0;code<256;++code){
        std::vector<int> ring(4);int v=code;
        for(int& a:ring){a=v%4;v/=4;}
        bool proper=true;
        for(int i=0;i<4;++i) proper=proper&&ring[i]!=ring[(i+1)%4];
        if(!proper) continue;
        bool possible=false;
        for(int a=0;a<4;++a){bool ok=true;for(int b:ring) ok=ok&&a!=b;possible=possible||ok;}
        auto result=extend_boundary(c,ring);
        require(result.status==(possible?ExtensionStatus::extended:ExtensionStatus::blocked));
        if(possible){
            require(valid(5,configuration_edges(c),result.colors));
            require(std::equal(ring.begin(),ring.end(),result.colors.begin()));
        }else require(result.colors.empty());
    }
    auto census=boundary_census(c);
    require(census.total==4&&census.extended==3&&census.blocked==1&&census.unknown==0);
    auto limited=boundary_census(c,0);
    require(limited.total==4&&limited.unknown==4&&limited.extended==0&&limited.blocked==0&&limited.nodes==0);
    auto tiny=extend_boundary(c,{0,1,0,1},1);
    require(tiny.status==ExtensionStatus::unknown&&tiny.colors.empty()&&tiny.nodes==1);
    bool bad=false;try{extend_boundary(c,{0,0,1,2});}catch(const std::invalid_argument&){bad=true;}require(bad);
    std::istringstream triangle("4 3\n4 3 1 2 3\n");
    auto k4=read_configuration(triangle);auto x=boundary_census(k4);
    require(x.total==1&&x.extended==1&&x.blocked==0);
    // D0000: independently enumerate all 4^4 interior color assignments
    // for every proper labeled six-vertex boundary (4^6 raw assignments).
    std::istringstream d("10 6\n7 5 4 5 10 8 3\n8 5 3 7 10 9 2\n9 5 2 8 10 6 1\n10 5 6 9 8 7 5\n");
    auto pattern=read_configuration(d);auto edges=configuration_edges(pattern);
    auto full=boundary_census(pattern);
    require(full.total==31&&full.extended==16&&full.blocked==15&&full.unknown==0);
    auto partial=boundary_census(pattern,7);
    require(partial.nodes<=7&&partial.unknown>0&&partial.total==31);
    for(int code=0;code<4096;++code){
        std::vector<int> ring(6);int v=code;for(int& a:ring){a=v%4;v/=4;}
        bool proper=true;for(int i=0;i<6;++i)proper=proper&&ring[i]!=ring[(i+1)%6];
        if(!proper)continue;
        bool possible=false;
        for(int interior=0;interior<256&&!possible;++interior){
            auto colors=ring;int t=interior;
            for(int j=0;j<4;++j){colors.push_back(t%4);t/=4;}
            bool ok=true;for(auto [u,w]:edges)if(colors[u]==colors[w]){ok=false;break;}
            possible=ok;
        }
        auto result=extend_boundary(pattern,ring);
        require(result.status==(possible?ExtensionStatus::extended:ExtensionStatus::blocked));
        if(possible)require(valid(10,edges,result.colors)&&std::equal(ring.begin(),ring.end(),result.colors.begin()));
    }
}
