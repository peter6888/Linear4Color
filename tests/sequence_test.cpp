#include "kempe_io.hpp"
#include <fstream>
#include <sstream>
#include <set>
using namespace l4c;
void require(bool b){if(!b)throw std::runtime_error("Kempe sequence test failed");}
int main(int argc,char** argv){
    require(argc==2);std::string root=argv[1];
    std::ifstream config(root+"/two_step.conf"),input(root+"/two_step_case.txt");
    auto x=read_kempe_case(read_configuration(config),input);
    require(extend_boundary(x.configuration,{3,1,2,3,0,2}).status==ExtensionStatus::blocked);
    require(search_single_kempe(x).status==KempeStatus::no_single_swap);
    auto found=search_kempe_sequence(x);
    require(found.status==SequenceStatus::extended&&found.record.steps.size()==2);
    require(verify_kempe_sequence(x,found.record));
    // Independent BFS oracle for the six exterior vertices. Use transitive
    // closure rather than the production component traversal; a wheel center
    // extends iff at least one of four colors is absent from its boundary.
    std::vector<std::pair<std::vector<int>,int>> queue{{std::vector<int>(x.colors.begin(),x.colors.begin()+6),0}};
    std::set<std::vector<int>> visited{queue[0].first};int shortest=-1;
    for(std::size_t k=0;k<queue.size();++k){
        auto colors=queue[k].first;int depth=queue[k].second;
        if(std::set<int>(colors.begin(),colors.end()).size()<4){shortest=depth;break;}
        for(int a=0;a<4;++a)for(int b=a+1;b<4;++b){
            bool reach[6][6]={};
            for(int v=0;v<6;++v)if(colors[v]==a||colors[v]==b){
                reach[v][v]=true;
                for(int u:x.host[v])if(u<6&&(colors[u]==a||colors[u]==b))reach[v][u]=true;
            }
            for(int t=0;t<6;++t)for(int i=0;i<6;++i)for(int j=0;j<6;++j)
                reach[i][j]=reach[i][j]||(reach[i][t]&&reach[t][j]);
            for(int seed=0;seed<6;++seed)if(reach[seed][seed]){
                auto next=colors;
                for(int v=0;v<6;++v)if(reach[seed][v])next[v]=colors[v]==a?b:a;
                if(visited.insert(next).second)queue.push_back({next,depth+1});
            }
        }
    }
    require(shortest==2&&found.record.steps.size()==static_cast<std::size_t>(shortest));
    require(search_kempe_sequence(x,{0,1000,1000000}).status==SequenceStatus::depth_limit);
    require(search_kempe_sequence(x,{1,1000,1000000}).status==SequenceStatus::depth_limit);
    require(search_kempe_sequence(x,{3,1,1000000}).status==SequenceStatus::unknown);
    require(search_kempe_sequence(x,{3,1000,0}).status==SequenceStatus::unknown);
    std::stringstream serialized;write_kempe_sequence(serialized,found.record);
    auto record=read_kempe_sequence(serialized,x.host.size());require(verify_kempe_sequence(x,record));
    auto bad=record;std::reverse(bad.steps.begin(),bad.steps.end());require(!verify_kempe_sequence(x,bad));
    bad=record;bad.steps[1].component.push_back(0);require(!verify_kempe_sequence(x,bad));
    bad=record;bad.final_colors[6]=-1;require(!verify_kempe_sequence(x,bad));
    bad=record;bad.steps.erase(bad.steps.begin());require(!verify_kempe_sequence(x,bad));
    bool malformed=false;std::istringstream broken("L4C_KEMPE_V2 1025");
    try{read_kempe_sequence(broken,7);}catch(const std::invalid_argument&){malformed=true;}require(malformed);
    // The existing example continues to accept V1 and also supports V2.
    std::ifstream c2(root+"/D0000.conf"),i2(root+"/kempe_case.txt");
    auto old=read_kempe_case(read_configuration(c2),i2);
    auto single=search_single_kempe(old);require(verify_kempe_record(old,single.record));
    auto sequence=search_kempe_sequence(old);require(sequence.status==SequenceStatus::extended&&verify_kempe_sequence(old,sequence.record));
}
