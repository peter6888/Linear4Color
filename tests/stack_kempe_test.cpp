#include "reduction_stack.hpp"
#include "closure_io.hpp"
#include "kempe_io.hpp"
#include <fstream>
#include <iostream>
using namespace l4c;
void check(bool b){if(!b)throw std::runtime_error("stack Kempe test failed");}
int main(int argc,char** argv){
    if(argc!=2)return 1;std::string root=argv[1];
    std::ifstream f(root+"/D0000.conf");auto c=read_configuration(f);
    std::ifstream k(root+"/kempe_case.txt");auto x=read_kempe_case(c,k);
    std::ifstream p(root+"/D0000.closure");auto proof=read_closure(c,p);
    Edges edges;
    for(int offset:{0,11})for(int v=0;v<11;++v)for(int u:x.host[v])if(v<u)edges.emplace_back(v+offset,u+offset);
    edges.emplace_back(10,21);auto host=planar_embedding(22,edges);
    ReductionStack stack(host);std::vector<int> first{0,1,2,3,4,5,6,7,8,9};auto r1=stack.push(c,first,proof);
    std::vector<int> second;for(int i=11;i<21;++i)second.push_back(r1.old_to_new[i]);auto r2=stack.push(c,second,proof);
    std::vector<int> colors;
    for(int old:r2.new_to_old){int original=r1.new_to_old[old];int a=x.colors[original%11];
        // Distinct hub colors satisfy the joining edge, preserving blocked rings.
        colors.push_back(original==21?3:a);
    }
    auto trace=stack.recover_with_trace(colors);
    check(trace.layers.size()==2&&valid(22,edges,trace.colors));
    check(!trace.layers[0].steps.empty()&&!trace.layers[1].steps.empty());
    Adj middle(r1.new_to_old.size());
    for(std::size_t v=0;v<middle.size();++v)for(int u:host[r1.new_to_old[v]])
        if(r1.old_to_new[u]>=0)middle[v].push_back(r1.old_to_new[u]);
    KempeCase last{c,middle,second,std::vector<int>(middle.size(),-1)};
    for(std::size_t i=0;i<r2.new_to_old.size();++i)last.colors[r2.new_to_old[i]]=colors[i];
    check(verify_kempe_sequence(last,trace.layers[0]));
    KempeCase initial{c,host,first,std::vector<int>(22,-1)};
    for(std::size_t i=0;i<r1.new_to_old.size();++i)initial.colors[r1.new_to_old[i]]=trace.layers[0].final_colors[i];
    check(verify_kempe_sequence(initial,trace.layers[1]));
    auto corrupted=trace.layers[1];corrupted.steps[0].component.clear();
    check(!verify_kempe_sequence(initial,corrupted));
    check(stack.recover(colors)==trace.colors);
    std::cout<<"steps="<<trace.layers[0].steps.size()<<","<<trace.layers[1].steps.size()<<" verified=true\n";
}
