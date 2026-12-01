#pragma once
#include "consistency_certificate.hpp"
#include <charconv>
#include <ostream>
#include <string_view>
namespace l4c {
inline std::uint64_t parse_consistency_budget(std::string_view value,const char* error){
    if(value.empty())throw std::invalid_argument(error);
    std::uint64_t budget=0;
    const auto end=value.data()+value.size();
    const auto parsed=std::from_chars(value.data(),end,budget);
    if(parsed.ec!=std::errc{}||parsed.ptr!=end)throw std::invalid_argument(error);
    return budget;
}
struct ConsistencySearchBudgets {
    std::uint64_t nodes=default_consistency_node_budget;
    ConsistencyLimits closure;
};
inline ConsistencySearchBudgets parse_consistency_search_budgets(int count,char* const options[]){
    if(count%2!=0)throw std::invalid_argument("missing consistency budget value");
    ConsistencySearchBudgets budgets;
    bool seen_nodes=false,seen_pairings=false;
    for(int i=0;i<count;i+=2){
        const std::string_view option=options[i];
        if(option=="--node-budget"&&!seen_nodes){
            budgets.nodes=parse_consistency_budget(options[i+1],"invalid node budget");
            seen_nodes=true;
        }else if(option=="--pairing-budget"&&!seen_pairings){
            budgets.closure.pairings=parse_consistency_budget(options[i+1],"invalid pairing budget");
            seen_pairings=true;
        }else throw std::invalid_argument("unknown or duplicate consistency budget option");
    }
    return budgets;
}
inline void write_consistency_certificate(std::ostream& out,const Configuration& c,const ConsistencyCertificate& proof){
    if(!verify_consistency_certificate(c,proof))throw std::invalid_argument("cannot serialize invalid consistency proof");
    out<<"L4C_CONSISTENCY_V1\n"<<c.ring<<' '<<c.rotation.size()<<' '<<proof.rows.size()<<'\n';
    for(const auto& row:proof.rows){
        out<<row.rank;
        if(row.rank==0)for(int a:row.colors)out<<' '<<a;
        else if(row.rank>0){out<<' '<<row.fixed<<' '<<row.targets.size();for(auto target:row.targets)out<<' '<<target;}
        out<<'\n';
    }
    if(!out)throw std::runtime_error("cannot write consistency proof");
}
inline ConsistencyCertificate read_consistency_certificate(std::istream& in,const Configuration& c){
    auto states=edge_boundary_states(c.ring);
    validate_abstract_disk(c);
    std::string version;long long ring,n,count;
    if(!(in>>version>>ring>>n>>count)||version!="L4C_CONSISTENCY_V1"||ring!=c.ring||
       n!=static_cast<long long>(c.rotation.size())||count!=static_cast<long long>(states.size()))
        throw std::invalid_argument("invalid consistency header");
    ConsistencyCertificate proof;proof.rows.resize(states.size());
    for(std::size_t i=0;i<states.size();++i){
        auto& row=proof.rows[i];
        if(!(in>>row.rank)||row.rank < -1||row.rank>static_cast<int>(states.size()))throw std::invalid_argument("invalid consistency rank");
        if(row.rank==0){
            row.colors.resize(c.rotation.size());for(int& a:row.colors)
                if(!(in>>a)||a<0||a>3)throw std::invalid_argument("invalid seed colors");
        }else if(row.rank>0){
            long long links;
            if(!(in>>row.fixed>>links)||row.fixed<1||row.fixed>3||links<0)throw std::invalid_argument("invalid consistency links");
            int endpoints=0;for(int a:states[i])endpoints+=a!=row.fixed;
            if(static_cast<unsigned long long>(links)!=detail::consistency_matchings(endpoints).size())throw std::invalid_argument("incomplete pairing coverage");
            for(long long k=0;k<links;++k){
                long long target;if(!(in>>target)||target<0||target>=count)throw std::invalid_argument("invalid consistency target");
                row.targets.push_back(static_cast<std::size_t>(target));
            }
        }
    }
    std::string extra;if(in>>extra)throw std::invalid_argument("trailing consistency data");
    return proof;
}
}
