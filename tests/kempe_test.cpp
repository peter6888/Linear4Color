#include "kempe_io.hpp"
#include <sstream>
#include <numeric>
using namespace l4c;
void require(bool b){if(!b)throw std::runtime_error("exterior Kempe test failed");}
int main(){
    std::istringstream in("10 6\n7 5 4 5 10 8 3\n8 5 3 7 10 9 2\n9 5 2 8 10 6 1\n10 5 6 9 8 7 5\n");
    auto c=read_configuration(in);auto edges=configuration_edges(c);
    for(int i=0;i<6;++i)edges.emplace_back(i,10);
    std::vector<int> map(10);std::iota(map.begin(),map.end(),0);
    KempeCase x{c,planar_embedding(11,edges),map,{0,1,0,1,0,1,-1,-1,-1,-1,2}};
    auto inside=validate_kempe_case(x);
    // The exterior hub joins three ring vertices that ring-only traversal
    // incorrectly reports as separate components. The interior is never crossed.
    require(exterior_component(x,inside,0,2,0)==std::vector<int>({0,2,4,10}));
    require(exterior_component(x,inside,1,3,1)==std::vector<int>({1}));
    // Independently compute connectivity by transitive closure for all pairs.
    for(int a=0;a<4;++a)for(int b=a+1;b<4;++b){
        bool reach[11][11]={};
        for(int v=0;v<11;++v)if(!inside[v]&&(x.colors[v]==a||x.colors[v]==b)){
            reach[v][v]=true;
            for(auto [u,w]:edges)if(u==v||w==v){
                int other=u==v?w:u;
                if(!inside[other]&&(x.colors[other]==a||x.colors[other]==b))reach[v][other]=true;
            }
        }
        for(int k=0;k<11;++k)for(int i=0;i<11;++i)for(int j=0;j<11;++j)reach[i][j]=reach[i][j]||(reach[i][k]&&reach[k][j]);
        for(int seed=0;seed<11;++seed)if(reach[seed][seed]){
            std::vector<int> expected;for(int v=0;v<11;++v)if(reach[seed][v])expected.push_back(v);
            require(exterior_component(x,inside,a,b,seed)==expected);
        }
    }
    require(extend_boundary(c,{0,1,0,1,0,1}).status==ExtensionStatus::blocked);
    auto result=search_single_kempe(x);
    require(result.status==KempeStatus::extended&&!result.record.component.empty());
    require(verify_kempe_record(x,result.record));
    require(valid(11,edges,result.record.final_colors));
    std::stringstream serialized;write_kempe_record(serialized,result.record);
    auto record=read_kempe_record(serialized,11);require(verify_kempe_record(x,record));
    std::istringstream truncated("L4C_KEMPE_V1 0 3 2 -1");
    bool malformed=false;try{read_kempe_record(truncated,11);}catch(const std::invalid_argument&){malformed=true;}require(malformed);
    auto bad=record;bad.component.pop_back();require(!verify_kempe_record(x,bad));
    bad=record;bad.final_colors[10]=(bad.final_colors[10]+1)%4;require(!verify_kempe_record(x,bad));
    bad=record;bad.final_colors[6]=-1;require(!verify_kempe_record(x,bad));
    bad=record;bad.a=-1;require(!verify_kempe_record(x,bad));
    // Relabel the entire host; configuration IDs need not equal host IDs.
    auto permuted=x;
    for(int v=0;v<11;++v){
        permuted.host[10-v].clear();
        for(int u:x.host[v])permuted.host[10-v].push_back(10-u);
        permuted.colors[10-v]=x.colors[v];
    }
    for(int& v:permuted.map)v=10-v;
    auto relabeled=search_single_kempe(permuted);
    require(relabeled.status==KempeStatus::extended&&verify_kempe_record(permuted,relabeled.record));
    auto limited=search_single_kempe(x,0);require(limited.status==KempeStatus::unknown&&limited.nodes==0);
    // Feed a known successful exterior back in: direct extension needs no swap.
    for(int v=0;v<11;++v)if(!inside[v])x.colors[v]=record.final_colors[v];
    auto direct=search_single_kempe(x);require(direct.status==KempeStatus::extended&&direct.record.a==-1&&direct.record.component.empty());
    require(verify_kempe_record(x,direct.record));
    x.colors[6]=0;bool rejected=false;
    try{search_single_kempe(x);}catch(const std::invalid_argument&){rejected=true;}require(rejected);
}
