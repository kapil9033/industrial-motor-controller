#include "session_transport.hpp"
#include <iostream>
#include <iomanip>
#include <string>
using namespace app::simulation::wire;
template<class T> void print(const T& frame) {
    for(auto b:frame) std::cout<<std::hex<<std::setw(2)<<std::setfill('0')<<static_cast<unsigned>(b);
    std::cout<<'\n';
}
int main() {
    // Fixed offline reference fixture, no input dispatch.
    const Command c{{1,2,3},0x1234,0x0102030405060708ULL,0x1112131415161718ULL,
        0x2122232425262728ULL,true,400};
    const auto a=encode(c), b=encode_session(c);
    if(!a || !b) return 1;
    print(*a); print(*b);
    print(encode_reply({WireResult::Ok,1,c.sequence,0,true,false}));
    print(encode_session_reply({{WireResult::Ok,1,c.sequence,0,true,false},
        2,3,c.source,c.epoch,0,0,255,0}));
}
