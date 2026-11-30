#include "linear4color.hpp"
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/boyer_myrvold_planar_test.hpp>
#include <algorithm>
#include <array>
#include <deque>
#include <numeric>
#include <random>
#include <stdexcept>
namespace l4c {
namespace {
using Graph=boost::adjacency_list<boost::vecS,boost::vecS,boost::undirectedS>;
using ED=boost::graph_traits<Graph>::edge_descriptor;
Adj embed(int n, const Edges& edges) {
    if(n<0) throw std::invalid_argument("negative vertex count");
    Edges e=edges;
    for(auto& [u,v]:e) {
        if(u<0||v<0||u>=n||v>=n||u==v) throw std::invalid_argument("invalid edge or self-loop");
        if(u>v) std::swap(u,v);
    }
    std::sort(e.begin(),e.end());
    if(std::adjacent_find(e.begin(),e.end())!=e.end()) throw std::invalid_argument("duplicate edge");
    Adj adj(n); if(n==0) return adj;
    Graph g(n); for(auto [u,v]:e) boost::add_edge(u,v,g);
    std::vector<std::vector<ED>> rot(n);
    auto map=boost::make_iterator_property_map(rot.begin(),get(boost::vertex_index,g));
    if(!boost::boyer_myrvold_planarity_test(boost::boyer_myrvold_params::graph=g,boost::boyer_myrvold_params::embedding=map))
        throw std::invalid_argument("graph is nonplanar");
    for(int u=0;u<n;++u) for(auto edge:rot[u]) {
        int s=static_cast<int>(boost::source(edge,g)),t=static_cast<int>(boost::target(edge,g));
        adj[u].push_back(s==u?t:s);
    }
    return adj;
}
int bits(unsigned m) { int k=0; for(;m;m&=m-1) ++k; return k; }
// Complete exact search on the unpeeled core; deliberately NOT a linear-time algorithm.
// Explicit stack avoids recursive call stack overflow. Neighbor masks use counts for undo.
struct Stop { SolveStatus status; };
void checkpoint(const SolveLimits& limits){if(limits.cancelled&&limits.cancelled())throw Stop{SolveStatus::cancelled};}
bool core_dsatur(const Adj& adj,const std::vector<int>& core,std::vector<int>& c,Stats& st,const SolveLimits& limits) {
    if(core.empty()) return true;
    std::vector<std::array<int,4>> counts(adj.size(),{0,0,0,0});
    std::vector<unsigned> masks(adj.size(),0);
    std::vector<char> in_core(adj.size(),0);
    std::vector<int> degree(adj.size(),0);
    for(int v:core) in_core[v]=1;
    for(int v:core) for(int u:adj[v]) degree[v]+=in_core[u];
    auto assign=[&](int v,int k) { c[v]=k; for(int u:adj[v]) if(in_core[u]) if(++counts[u][k]==1) masks[u]|=1u<<k; };
    auto undo=[&](int v) { int k=c[v]; for(int u:adj[v]) if(in_core[u]) if(--counts[u][k]==0) masks[u]&=~(1u<<k); c[v]=-1; };
    auto choose=[&]() { int best=-1, sat=-1; for(int v:core) if(c[v]<0) { int s=bits(masks[v]); if(best<0||s>sat||(s==sat&&degree[v]>degree[best])) {best=v;sat=s;} } return best; };
    struct Frame {int v; int next;};
    std::vector<Frame> stack; stack.reserve(core.size()); stack.push_back({choose(),0});
    while(!stack.empty()) {
        checkpoint(limits);
        auto& f=stack.back(); int v=f.v;
        if(c[v]>=0) undo(v);
        int k=f.next; while(k<4&&(masks[v]&(1u<<k))) ++k;
        if(k==4) {stack.pop_back();continue;}
        if(st.search_nodes>=limits.search_nodes)throw Stop{SolveStatus::node_limit};
        f.next=k+1; assign(v,k); ++st.search_nodes;
        int next=choose(); if(next<0) return true;
        stack.push_back({next,0});
    }
    return false;
}
std::vector<int> component(const Adj& adj,const std::vector<int>& c,int seed,int a,int b,Stats* st) {
    std::vector<char> seen(adj.size(),0); std::vector<int> q{seed}; seen[seed]=1;
    if(st) ++st->kempe_searches;
    for(std::size_t i=0;i<q.size();++i) for(int u:adj[q[i]]) {
        if(st) ++st->kempe_edge_scans;
        if(!seen[u]&&(c[u]==a||c[u]==b)){seen[u]=1;q.push_back(u);}
    }
    return q;
}
}
Adj planar_embedding(int n,const Edges& e) { return embed(n,e); }
bool valid(int n,const Edges& e,const std::vector<int>& c) {
    if(n<0||c.size()!=static_cast<std::size_t>(n))return false;
    for(int k:c)if(k<0||k>3)return false;
    for(auto [u,v]:e)if(u<0||v<0||u>=n||v>=n||c[u]==c[v])return false;
    return true;
}
void restore_vertex(const Adj& adj,int v,std::vector<int>& c,Stats& st) {
    if(v<0||v>=static_cast<int>(adj.size())||c.size()!=adj.size()||c[v]!=-1) throw std::invalid_argument("invalid restoration vertex");
    std::vector<int> neighbors; unsigned used=0;
    for(int u:adj[v])if(c[u]>=0){neighbors.push_back(u);used|=1u<<c[u];}
    if(neighbors.size()>4)throw std::logic_error("restoration degree >4");
    for(int k=0;k<4;++k)if(!(used&(1u<<k))){c[v]=k;return;}
    // Four distinct neighbor colors. Opposite pairs in the planar cyclic order
    // cannot both have connecting Kempe paths in the remaining graph.
    for(int i=0;i<2;++i){
        int u=neighbors[i],w=neighbors[i+2],a=c[u],b=c[w];
        auto comp=component(adj,c,u,a,b,&st);
        if(std::find(comp.begin(),comp.end(),w)!=comp.end())continue;
        for(int x:comp)c[x]=(c[x]==a?b:a);
        ++st.kempe_swaps; c[v]=a; return;
    }
    throw std::logic_error("opposite Kempe paths both connect: invalid embedding or coloring");
}
void kempe_batch(const Adj& adj,std::vector<int>& c,int a,int b,const std::vector<int>& seeds){
    if(a<0||a>3||b<0||b>3||a==b||adj.size()!=c.size())throw std::invalid_argument("invalid color pair");
    for(int v:seeds)if(v<0||v>=static_cast<int>(c.size())||(c[v]!=a&&c[v]!=b))throw std::invalid_argument("seed outside color pair");
    std::vector<char> seen(c.size(),0); std::vector<int> q;
    for(int v:seeds)if(!seen[v]){seen[v]=1;q.push_back(v);}
    for(std::size_t i=0;i<q.size();++i)for(int u:adj[q[i]])if(!seen[u]&&(c[u]==a||c[u]==b)){seen[u]=1;q.push_back(u);}
    for(int v:q)c[v]=(c[v]==a?b:a);
}
ControlledResult color_controlled(int n,const Edges& e,const SolveLimits& limits) {
    ControlledResult controlled;auto& out=controlled.result;
    try{
    checkpoint(limits);
    auto adj=embed(n,e); checkpoint(limits); auto& c=out.colors; auto& st=out.stats; c.assign(n,-1);
    std::vector<int> degree(n); std::vector<char> active(n,1); std::deque<int> queue; std::vector<int> order,core;
    for(int v=0;v<n;++v){degree[v]=static_cast<int>(adj[v].size());if(degree[v]<=4)queue.push_back(v);}
    while(!queue.empty()){
        checkpoint(limits);
        int v=queue.front();queue.pop_front();if(!active[v])continue;
        active[v]=0;order.push_back(v);
        for(int u:adj[v])if(active[u]&&--degree[u]==4)queue.push_back(u);
    }
    for(int v=0;v<n;++v)if(active[v])core.push_back(v);
    st.peeled=order.size(); st.core=core.size();
    if(!core_dsatur(adj,core,c,st,limits))throw std::runtime_error("no 4-coloring found");
    for(auto it=order.rbegin();it!=order.rend();++it){checkpoint(limits);restore_vertex(adj,*it,c,st);}
    checkpoint(limits);
    if(!valid(n,e,c))throw std::logic_error("internal coloring validation failed");
    }catch(const Stop& stop){controlled.status=stop.status;out.colors.clear();}
    return controlled;
}
Result color(int n,const Edges& e) {
    return color_controlled(n,e).result;
}
Edges stacked_triangulation(int n,std::uint64_t seed){
    if(n<0)throw std::invalid_argument("negative n"); Edges e;
    for(int i=0;i<std::min(n,4);++i)for(int j=0;j<i;++j)e.emplace_back(j,i);
    if(n<=4)return e;
    std::vector<std::array<int,3>> faces{{0,1,2},{0,1,3},{0,2,3},{1,2,3}};
    std::mt19937_64 rng(seed);
    for(int v=4;v<n;++v){
        auto i=std::uniform_int_distribution<std::size_t>(0,faces.size()-1)(rng);
        auto [a,b,c]=faces[i]; e.emplace_back(a,v);e.emplace_back(b,v);e.emplace_back(c,v);
        faces[i]={a,b,v};faces.push_back({b,c,v});faces.push_back({c,a,v});
    }return e;
}
}
