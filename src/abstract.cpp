#include "abstract_io.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    try{
        bool certify=argc==3&&std::string(argv[1])=="--certify";
        bool verify=argc==4&&std::string(argv[1])=="--verify";
        if(argc!=2&&!certify&&!verify)throw std::invalid_argument("usage: l4c_abstract <conf> OR --certify <conf> (ring colors, then a b on stdin) OR --verify <conf> <record>");
        std::ifstream in(argv[(certify||verify)?2:1]);
        if(!in)throw std::invalid_argument("cannot open configuration");
        auto c=l4c::read_configuration(in);
        if(c.ring>l4c::default_enumerated_ring)throw std::invalid_argument("abstract CLI stays at ring <= 11; use the explicit closure trial for ring 12");
        if(verify){
            std::ifstream record(argv[3]);if(!record)throw std::invalid_argument("cannot open certificate");
            auto x=l4c::read_complement_certificate(c,record);
            if(!l4c::verify_complement_certificate(c,x))throw std::invalid_argument("pair certificate verification failed");
            std::cout<<"verified partitions="<<x.witnesses.size()<<'\n';return 0;
        }
        if(certify){
            std::vector<int> ring(c.ring);for(int& a:ring)if(!(std::cin>>a))throw std::invalid_argument("missing ring color");
            int a,b;if(!(std::cin>>a>>b))throw std::invalid_argument("missing color pair");
            std::string extra;if(std::cin>>extra)throw std::invalid_argument("trailing ring input");
            auto x=l4c::certify_complementary(c,ring,a,b);
            const char* status=x.status==l4c::AbstractStatus::certified?"certified":x.status==l4c::AbstractStatus::unknown?"unknown":"unresolved";
            std::cerr<<"status="<<status<<" partitions="<<x.certificate.witnesses.size()<<" nodes="<<x.nodes<<'\n';
            if(x.status==l4c::AbstractStatus::certified){
                if(!l4c::verify_complement_certificate(c,x.certificate))throw std::logic_error("pair certificate replay failed");
                l4c::write_complement_certificate(std::cout,x.certificate);return 0;
            }
            return x.status==l4c::AbstractStatus::unknown?2:3;
        }
        if(c.ring>l4c::default_enumerated_ring)throw std::invalid_argument("abstract census supports ring sizes 3..11");
        std::vector<int> ring(c.ring,0);std::uint64_t total=0,fixed=0,certified_count=0,unresolved=0,unknown=0,nodes=0;
        const std::uint64_t budget=1000000;
        l4c::validate_abstract_case(c,[&](){auto colors=ring;for(int i=0;i<c.ring;++i)colors[i]=i%2;if(c.ring%2)colors.back()=2;return colors;}());
        std::function<void(int,int)> visit=[&](int i,int highest){
            if(i==c.ring){
                if(ring.back()==ring.front())return;
                ++total;
                auto direct=l4c::extend_boundary(c,ring,budget-nodes);nodes+=direct.nodes;
                if(direct.status==l4c::ExtensionStatus::extended){++fixed;return;}
                if(direct.status==l4c::ExtensionStatus::unknown){++unknown;return;}
                for(int b=1;b<4;++b){
                    auto x=l4c::certify_complementary(c,ring,0,b,budget-nodes);nodes+=x.nodes;
                    if(x.status==l4c::AbstractStatus::certified){++certified_count;return;}
                    if(x.status==l4c::AbstractStatus::unknown){++unknown;return;}
                }
                ++unresolved;return;
            }
            for(int a=0;a<=std::min(3,highest+1);++a)if(a!=ring[i-1]){ring[i]=a;visit(i+1,std::max(a,highest));}
        };
        visit(1,0);
        std::cout<<"orbits="<<total<<" fixed="<<fixed<<" complementary="<<certified_count<<" unresolved="<<unresolved<<" unknown="<<unknown<<" nodes="<<nodes<<'\n';
        return unknown?2:0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
