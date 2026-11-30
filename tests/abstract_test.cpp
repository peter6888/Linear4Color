#include "abstract_io.hpp"
#include "kempe_io.hpp"
#include <fstream>
#include <set>
#include <sstream>
using namespace l4c;
void require(bool b){if(!b)throw std::runtime_error("abstract Kempe test failed");}
// Exhaust ordinary set partitions first; filter only at the end with an
// independent crossing/forced-edge predicate. No incremental pruning.
std::set<BoundaryPartition> oracle(const std::vector<int>& ring,int a,int b){
    int r=static_cast<int>(ring.size());BoundaryPartition p(r,-1);
    std::set<BoundaryPartition> out;
    std::function<void(int,int)> visit=[&](int i,int highest){
        if(i==r){
            for(int v=0;v<r;++v)if(p[v]>=0&&p[(v+1)%r]>=0&&p[v]!=p[(v+1)%r])return;
            for(int u=0;u<r;++u)for(int v=u+1;v<r;++v)if(p[u]>=0&&p[u]==p[v])
                for(int x=0;x<r;++x)for(int y=x+1;y<r;++y)if(p[x]>=0&&p[x]==p[y]&&p[u]!=p[x]){
                    if((u<x&&x<v&&v<y)||(x<u&&u<y&&y<v))return;
                }
            out.insert(p);return;
        }
        if(ring[i]!=a&&ring[i]!=b){visit(i+1,highest);return;}
        for(int label=0;label<=highest+1;++label){p[i]=label;visit(i+1,std::max(highest,label));}
        p[i]=-1;
    };
    visit(0,-1);return out;
}
BoundaryPartition project(const KempeCase& x,int a,int b){
    auto interior=validate_kempe_case(x);BoundaryPartition p(x.configuration.ring,-1);int label=0;
    for(int i=0;i<x.configuration.ring;++i)if(p[i]<0&&(x.colors[x.map[i]]==a||x.colors[x.map[i]]==b)){
        auto component=exterior_component(x,interior,a,b,x.map[i]);
        for(int j=0;j<x.configuration.ring;++j)if(std::binary_search(component.begin(),component.end(),x.map[j]))p[j]=label;
        ++label;
    }
    return p;
}
int main(int argc,char** argv){
    require(argc==2);std::string root=argv[1];
    require(noncrossing_partitions({0,1,0,1,0,1,0,1},0,2).size()==14);
    require(noncrossing_partitions({0,1,0,1,0,1,0,1,0,1},0,2).size()==42);
    require(noncrossing_partitions({0,1,0,1,0,1},0,1).size()==1);
    require(noncrossing_partitions({0,1,0,1,0,1},2,3).size()==1);
    // Exhaust every proper six-vertex boundary, modulo global color renaming.
    std::vector<int> ring(6);std::vector<std::vector<int>> rings;
    std::function<void(int,int)> visit=[&](int i,int highest){
        if(i==6){if(ring[5]!=ring[0])rings.push_back(ring);return;}
        for(int a=0;a<=std::min(3,highest+1);++a)if(a!=ring[i-1]){ring[i]=a;visit(i+1,std::max(a,highest));}
    };visit(1,0);require(rings.size()==31);
    for(const auto& r:rings)for(int a=0;a<4;++a)for(int b=a+1;b<4;++b){
        auto actual=noncrossing_partitions(r,a,b);
        require(std::set<BoundaryPartition>(actual.begin(),actual.end())==oracle(r,a,b));
    }
    for(const auto& r:rings)for(int b=1;b<4;++b){
        auto [a2,b2]=complementary_pair(0,b);std::set<JointPartition> expected;
        for(const auto& p:oracle(r,0,b))for(const auto& q:oracle(r,a2,b2)){
            std::vector<int> labels(6);for(int i=0;i<6;++i)labels[i]=p[i]>=0?p[i]:q[i]+6;
            bool crossing=false;
            for(int u=0;u<6;++u)for(int v=u+1;v<6;++v)if(labels[u]==labels[v])
                for(int x=0;x<6;++x)for(int y=x+1;y<6;++y)if(labels[x]==labels[y]&&labels[u]!=labels[x])
                    crossing=crossing||(u<x&&x<v&&v<y)||(x<u&&u<y&&y<v);
            if(!crossing)expected.insert({p,q});
        }
        auto actual=complementary_partitions(r,0,b);
        require(std::set<JointPartition>(actual.begin(),actual.end())==expected);
    }
    // Merging both alternating triples would force disjoint complementary
    // components to cross, even though each partition alone is noncrossing.
    require(!jointly_noncrossing({0,-1,0,-1,0,-1},{-1,0,-1,0,-1,0}));
    std::ifstream config(root+"/D0000.conf");auto c=read_configuration(config);
    std::vector<int> boundary{0,1,0,1,2,3};
    require(extend_boundary(c,boundary).status==ExtensionStatus::blocked);
    auto cert=certify_complementary(c,boundary,0,2);
    require(cert.status==AbstractStatus::certified&&cert.certificate.witnesses.size()==12);
    require(verify_complement_certificate(c,cert.certificate));
    // Neither color pair independently suffices: joint planarity is essential.
    require(certify_one_pair(c,boundary,0,2).status==AbstractStatus::unresolved);
    require(certify_one_pair(c,boundary,1,3).status==AbstractStatus::unresolved);
    std::stringstream serialized;write_complement_certificate(serialized,cert.certificate);
    auto record=read_complement_certificate(c,serialized);require(verify_complement_certificate(c,record));
    bool malformed=false;
    std::istringstream incomplete("L4C_COMPLEMENT_V1 6 0 1 0 1 2 3 0 2 11");
    try{read_complement_certificate(c,incomplete);}catch(const std::invalid_argument&){malformed=true;}require(malformed);
    auto bad=record;bad.witnesses.pop_back();require(!verify_complement_certificate(c,bad));
    bad=record;bad.witnesses[1]=bad.witnesses[0];require(!verify_complement_certificate(c,bad));
    bad=record;bad.witnesses[0].mask=1024;require(!verify_complement_certificate(c,bad));
    bad=record;bad.witnesses[0].colors[6]=-1;require(!verify_complement_certificate(c,bad));
    bad=record;bad.witnesses[0].partitions.first[0]=-1;require(!verify_complement_certificate(c,bad));
    require(certify_complementary(c,boundary,0,2,0).status==AbstractStatus::unknown);
    require(certify_complementary(c,{0,1,0,1,0,1},0,2).status==AbstractStatus::unresolved);
    // Every actual exterior projection must belong to the abstract joint set.
    for(const auto& files:std::vector<std::pair<std::string,std::string>>{{"D0000.conf","kempe_case.txt"},{"two_step.conf","two_step_case.txt"}}){
        std::ifstream f(root+"/"+files.first),g(root+"/"+files.second);
        auto x=read_kempe_case(read_configuration(f),g);std::vector<int> r;
        for(int i=0;i<x.configuration.ring;++i)r.push_back(x.colors[x.map[i]]);
        for(int b=1;b<4;++b){auto [u,v]=complementary_pair(0,b);auto states=complementary_partitions(r,0,b);
            JointPartition actual{project(x,0,b),project(x,u,v)};
            require(std::find(states.begin(),states.end(),actual)!=states.end());}
    }
    // Instantiate one abstract witness as real Kempe operations on a disk
    // with no extra exterior vertices, then independently replay the sequence.
    auto edges=configuration_edges(c);std::vector<int> map(10);std::iota(map.begin(),map.end(),0);
    auto colors=boundary;colors.resize(10,-1);
    KempeCase x{c,planar_embedding(10,edges),map,colors};
    JointPartition actual{project(x,0,2),project(x,1,3)};bool instantiated=false;
    for(const auto& w:record.witnesses)if(w.partitions==actual){
        auto current=x;auto interior=validate_kempe_case(x);KempeSequence sequence;
        const auto& p=w.second?actual.second:actual.first;int a=w.second?1:0,b=w.second?3:2;
        for(int block=0;block<partition_blocks(p);++block)if(w.mask&(1u<<block)){
            int seed=static_cast<int>(std::find(p.begin(),p.end(),block)-p.begin());
            auto component=exterior_component(current,interior,a,b,seed);
            sequence.steps.push_back({a,b,seed,component});
            for(int v:component)current.colors[v]=current.colors[v]==a?b:a;
        }
        sequence.final_colors=w.colors;require(verify_kempe_sequence(x,sequence));instantiated=true;
    }
    require(instantiated);
}
