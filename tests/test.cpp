#include "linear4color.hpp"
#include <iostream>
#include <stdexcept>
#include <algorithm>
using namespace l4c;
void check(bool v){if(!v)throw std::runtime_error("test failed");}
void test_graph(int n,const Edges& e){auto r=color(n,e);check(valid(n,e,r.colors));check(r.stats.peeled+r.stats.core==static_cast<unsigned>(n));}
int main(){
    test_graph(0,{});test_graph(10,{});test_graph(3,{{0,1},{1,2}});
    test_graph(4,stacked_triangulation(4,0));
    for(int s=0;s<40;++s)test_graph(1000,stacked_triangulation(1000,s));
    // Icosahedron: two poles and two pentagonal rings, minimum degree five.
    Edges ico;for(int i=0;i<5;++i){int u=1+i,v=6+i;ico.emplace_back(0,u);ico.emplace_back(11,v);ico.emplace_back(u,1+(i+1)%5);ico.emplace_back(v,6+(i+1)%5);ico.emplace_back(u,v);ico.emplace_back(u,6+(i+4)%5);}
    auto r=color(12,ico);check(valid(12,ico,r.colors));check(r.stats.core==12&&r.stats.search_nodes>0);
    // Four differently colored neighbors in cyclic order, with opposite pairs disconnected.
    Adj a{{1,2,3,4},{0,2,4},{0,1,3},{0,2,4},{0,3,1}};std::vector<int> c{-1,0,1,2,3};Stats st;
    restore_vertex(a,0,c,st);check(st.kempe_swaps==1);check(valid(5,{{0,1},{0,2},{0,3},{0,4},{1,2},{2,3},{3,4},{4,1}},c));
    // Force the first opposite pair to connect; second must be disconnected.
    Adj b{{1,2,3,4},{0,2,4,5},{0,1,3},{0,2,4,5},{0,3,1},{1,3}};c={-1,0,1,2,3,2}; // change path to alternating 0-2-0-2
    b[5]={1,6};b[3].back()=6;b.push_back({5,3});c.push_back(0);
    st={};restore_vertex(b,0,c,st);check(st.kempe_searches==2&&st.kempe_swaps==1);for(int v=0;v<7;++v)for(int u:b[v])check(c[v]!=c[u]);
    // Multiple seeds in same component are swapped once; disconnected component also selected.
    Adj path{{1},{0,2},{1},{4},{3},{}};c={0,1,0,1,0,2};kempe_batch(path,c,0,1,{0,2,4});check(c==std::vector<int>({1,0,1,0,1,2}));
    auto reject=[](int n,const Edges& e){try{color(n,e);}catch(const std::invalid_argument&){return;}throw std::runtime_error("invalid graph accepted");};
    Edges k5;for(int i=0;i<5;++i)for(int j=0;j<i;++j)k5.emplace_back(i,j);reject(5,k5);
    Edges k33;for(int i=0;i<3;++i)for(int j=3;j<6;++j)k33.emplace_back(i,j);reject(6,k33);reject(2,{{0,1},{1,0}});reject(2,{{0,0}});reject(2,{{0,2}});
    std::cout<<"all correctness checks passed\n";
}
