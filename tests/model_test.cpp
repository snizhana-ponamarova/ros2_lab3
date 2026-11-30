#include <lab3_robot/regulator.hpp>
#include <lab3_robot/hotel.hpp>
#include <cassert>
#include <iostream>
int main(){
 for(int n=0;n<=4;n++){HotelRoom r; r.required_attempts=n;r.clean=n==0;for(int i=0;i<3&&!r.clean;i++)r.clean_once();assert(r.attempts==std::min(n,3));assert(r.clean==(n<=3));}
 Params p; for(int mode=0;mode<3;mode++){p.act=mode?0.1:0;p.feedback=mode?0.05:0;p.compensate=mode==2;auto s=simulate(p);assert(s.size()==241);double mx=0,lo=1,hi=-1;for(size_t i=0;i<s.size();i++){mx=std::max(mx,s[i].x);if(i)assert(std::abs(s[i].v-s[i-1].v)<=p.amax*p.dt+1e-10);if(i>=180){lo=std::min(lo,s[i].x);hi=std::max(hi,s[i].x);}}std::cout<<mode<<" max="<<mx<<" tail="<<hi-lo<<" final="<<s.back().x<<"\n";}
}
