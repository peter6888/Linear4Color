#include "closure_io.hpp"
#include "kempe_io.hpp"
#include <fstream>
#include <set>
#include <sstream>
using namespace l4c;
void require(bool b){if(!b)throw std::runtime_error("closure test failed");}
// Separate canonicalization and exhaustive partition oracle. The oracle first
// enumerates all ordinary partitions of six terminals, then filters globally.
std::vector<int> normalize(const std::vector<int>& r){
    std::map<int,int> labels;std::vector<int> out;
    for(int a:r){if(!labels.count(a))labels[a]=static_cast<int>(labels.size());out.push_back(labels[a]);}return out;
}
std::vector<JointPartition> oracle_states(const std::vector<int>& ring,int b){
    std::vector<JointPartition> out;std::vector<int> p(6,0);
    auto group=[&](int i){return ring[i]==0||ring[i]==b?0:1;};
    std::function<void(int,int)> visit=[&](int at,int highest){
        if(at==6){
            for(int i=0;i<6;++i){
                int j=(i+1)%6;if(group(i)==group(j)&&p[i]!=p[j])return;
                for(int k=0;k<6;++k)if(p[i]==p[k]&&group(i)!=group(k))return;
            }
            for(int i=0;i<6;++i)for(int j=i+1;j<6;++j)for(int k=j+1;k<6;++k)for(int l=k+1;l<6;++l)
                if(p[i]==p[k]&&p[j]==p[l]&&p[i]!=p[j])return;
            JointPartition q{BoundaryPartition(6,-1),BoundaryPartition(6,-1)};
            std::map<int,int> labels[2];
            for(int i=0;i<6;++i){int g=group(i);if(!labels[g].count(p[i]))labels[g][p[i]]=static_cast<int>(labels[g].size());
                (g?q.second:q.first)[i]=labels[g][p[i]];}
            out.push_back(q);return;
        }
        for(int label=0;label<=highest+1;++label){p[at]=label;visit(at+1,std::max(label,highest));}
    };visit(1,0);return out;
}
int main(int argc,char** argv){
    require(argc==2);std::string root=argv[1];std::ifstream input(root+"/D0000.conf");auto c=read_configuration(input);
    auto search=search_closure(c);auto proof=search.certificate;
    require(search.status==ClosureStatus::complete&&closure_covered(proof)==31&&search.rounds==5&&verify_closure(c,proof));
    auto rings=boundary_orbits(6);std::map<std::vector<int>,std::size_t> index;
    for(std::size_t i=0;i<rings.size();++i)index[rings[i]]=i;
    std::set<std::vector<int>> all;
    for(int code=0;code<4096;++code){int t=code;std::vector<int> r(6);for(int& a:r){a=t%4;t/=4;}
        bool proper=true;for(int i=0;i<6;++i)proper=proper&&r[i]!=r[(i+1)%6];
        require(canonical_ring(r)==normalize(r));if(proper)all.insert(normalize(r));}
    require(all==std::set<std::vector<int>>(rings.begin(),rings.end()));
    // Build every transition with oracle partitions and manual swaps.
    using StateTargets=std::vector<std::size_t>;
    using Split=std::vector<StateTargets>;
    std::vector<std::vector<Split>> rules(31);
    for(std::size_t id=0;id<31;++id)for(int b=1;b<4;++b){
        auto states=oracle_states(rings[id],b),production=complementary_partitions(rings[id],0,b);
        require(std::set<JointPartition>(states.begin(),states.end())==std::set<JointPartition>(production.begin(),production.end()));
        std::vector<int> other;for(int a=1;a<4;++a)if(a!=b)other.push_back(a);
        Split split;
        for(const auto& state:states){
            StateTargets targets;
            for(int second=0;second<2;++second){const auto& p=second?state.second:state.first;
                int blocks=*std::max_element(p.begin(),p.end())+1;
                int a=second?other[0]:0,d=second?other[1]:b;
                for(int mask=0;mask<(1<<blocks);++mask){auto r=rings[id];
                    for(int i=0;i<6;++i)if(p[i]>=0&&(mask&(1<<p[i])))r[i]=r[i]==a?d:a;
                    targets.push_back(index.at(normalize(r)));}
            }
            split.push_back(std::move(targets));
        }
        rules[id].push_back(std::move(split));
    }
    // Independently exhaust all 256 interior assignments for each base class.
    std::vector<int> levels(31,-1);auto edges=configuration_edges(c);
    for(std::size_t id=0;id<31;++id)for(int code=0;code<256;++code){
        auto colors=rings[id];int t=code;for(int j=0;j<4;++j){colors.push_back(t%4);t/=4;}
        bool okay=true;for(auto [u,v]:edges)if(colors[u]==colors[v]){okay=false;break;}
        if(okay){levels[id]=0;break;}
    }
    for(int round=1;round<=6;++round){auto previous=levels;
        for(std::size_t id=0;id<31;++id)if(previous[id]<0)for(const auto& split:rules[id]){
            bool all_states=true;
            for(const auto& targets:split){bool any=false;for(auto target:targets)any=any||previous[target]>=0;all_states=all_states&&any;}
            if(all_states){levels[id]=round;break;}
        }
    }
    std::vector<int> counts(6,0);
    for(std::size_t id=0;id<31;++id){require(levels[id]>=0&&levels[id]==proof.rows[id].level);++counts[levels[id]];}
    require(counts==std::vector<int>({16,4,3,4,3,1}));
    std::stringstream encoded;write_closure(encoded,c,proof);auto replay=read_closure(c,encoded);require(verify_closure(c,replay));
    std::ifstream bundled(root+"/D0000.closure");require(verify_closure(c,read_closure(c,bundled)));
    std::size_t derived=0,base=0;while(proof.rows[derived].level<=0)++derived;while(proof.rows[base].level!=0)++base;
    auto bad=proof;bad.rows[derived].links[0].target=derived;require(!verify_closure(c,bad)); // circular
    bad=proof;bad.rows[derived].links.pop_back();require(!verify_closure(c,bad));
    bad=proof;bad.rows[derived].links[0].mask=1024;require(!verify_closure(c,bad));
    bad=proof;bad.rows[base].colors[6]=-1;require(!verify_closure(c,bad));
    bad=proof;bad.rows.pop_back();require(!verify_closure(c,bad));
    auto partial=search_closure(c,{0,1000000,5000000});require(partial.status==ClosureStatus::round_limit&&closure_covered(partial.certificate)==16&&verify_closure(c,partial.certificate));
    auto limited=search_closure(c,{64,1000000,0});require(limited.status==ClosureStatus::unknown&&verify_closure(c,limited.certificate));
    auto empty=search_closure(c,{64,0,5000000});require(empty.status==ClosureStatus::unknown&&closure_covered(empty.certificate)==0&&verify_closure(c,empty.certificate));
    bool malformed=false;std::istringstream truncated("L4C_CLOSURE_V1 6 10 30");
    try{read_closure(c,truncated);}catch(const std::invalid_argument&){malformed=true;}require(malformed);
    std::istringstream triangle("4 3\n4 3 1 2 3\n");auto k4=read_configuration(triangle);
    auto direct=search_closure(k4);require(direct.status==ClosureStatus::complete&&direct.rounds==0&&verify_closure(k4,direct.certificate));
    // Instantiate all 31 classes with a ring-only exterior, plus permutations
    // of colors and host IDs, then verify actual swaps and final coloring.
    std::vector<int> map(10);std::iota(map.begin(),map.end(),0);
    auto host=planar_embedding(10,edges);
    for(const auto& r:rings){auto colors=r;colors.resize(10,-1);KempeCase x{c,host,map,colors};
        require(verify_kempe_sequence(x,instantiate_closure(x,proof)));
        auto relabeled=x;for(int v=0;v<10;++v){relabeled.host[9-v].clear();for(int u:x.host[v])relabeled.host[9-v].push_back(9-u);
            relabeled.colors[9-v]=x.colors[v]<0?-1:(x.colors[v]+2)%4;}
        for(int& v:relabeled.map)v=9-v;
        require(verify_kempe_sequence(relabeled,instantiate_closure(relabeled,proof)));
    }
    std::ifstream ci(root+"/D0000.conf"),hi(root+"/kempe_case.txt");auto x=read_kempe_case(read_configuration(ci),hi);
    require(verify_kempe_sequence(x,instantiate_closure(x,proof)));
}
