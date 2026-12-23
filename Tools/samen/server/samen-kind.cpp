// Children that are not there, for tests of the server and of the game: they get in by a real socket, walk or drive in circles and
// measure what they hear of each other.
//   samen-kind --port 47816 --count 3 --seconds 20 --at -600 100 12 --round 8 --speed 3        three of them, on foot
//   samen-kind ... --ride 5                                                                     in a ride (its number in the table)
// One line at the end: how long it took to get in, how many states a second they heard of each other, the longest silence.
#include "../../../Source/Eiland/IslandSamen.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib,"ws2_32.lib")
using Socket=SOCKET;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket=int;
#endif
using namespace island::samen;
static double Now() { static const auto start=std::chrono::steady_clock::now(); return std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()+1.; }

int main(int count,char** words)
{
    int port=Port,kids=1,ride=0,stamp=0; double seconds=20.,x=0.,y=0.,z=3.,round=8.,speed=3.; uint32_t to=0x7f000001u;
    for(int i=1;i<count;i++) {
        const char* w=words[i]; const auto n=[&] { return i+1<count?std::atof(words[++i]):0.; };
        if(!std::strcmp(w,"--port")) port=int(n()); else if(!std::strcmp(w,"--count")) kids=int(n()); else if(!std::strcmp(w,"--seconds")) seconds=n();
        else if(!std::strcmp(w,"--at")) { x=n(); y=n(); z=n(); } else if(!std::strcmp(w,"--round")) round=n(); else if(!std::strcmp(w,"--speed")) speed=n();
        else if(!std::strcmp(w,"--ride")) ride=int(n()); else if(!std::strcmp(w,"--stamp")) stamp=int(std::strtoul(words[++i],nullptr,10));
        else if(!std::strcmp(w,"--find")) to=0;
        else { std::printf("see the top of samen-kind.cpp\n"); return 2; }
    }
#ifdef _WIN32
    WSADATA data; WSAStartup(MAKEWORD(2,2),&data);
#endif
    struct Kid { Socket s; std::unique_ptr<Link> link; double in=-1.; long heard=0; double quiet=0.; std::array<uint32_t,Most> last{}; std::array<double,Most> at{}; };
    std::vector<Kid> all;
    for(int i=0;i<kids && i<Most;i++) {
        Kid k; k.s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
#ifdef _WIN32
        u_long on=1; ioctlsocket(k.s,FIONBIO,&on);
#else
        fcntl(k.s,F_SETFL,O_NONBLOCK);
#endif
        k.link=std::make_unique<Link>(uint32_t(i*7919+int(Now()*1.e6))|1u); k.link->stamp=uint32_t(stamp); k.link->fixed={to,uint16_t(port)}; k.link->seek=1.;
        if(!to) { k.link->fixed=Where(); const int yes=1; setsockopt(k.s,SOL_SOCKET,SO_BROADCAST,reinterpret_cast<const char*>(&yes),sizeof yes); }
        const Socket s=k.s; k.link->send=[s,port,to](const Where& who,const uint8_t* what,int size) {
            sockaddr_in there{}; there.sin_family=AF_INET; there.sin_port=htons(uint16_t(port)); there.sin_addr.s_addr=htonl(who.ip==AllOfThem && to?to:who.ip);
            sendto(s,reinterpret_cast<const char*>(what),size,0,reinterpret_cast<sockaddr*>(&there),sizeof there); };
        Face& f=k.link->face; f.head=uint8_t(1+i%8); f.outfit=uint8_t(1+i%7); f.hair=uint8_t(i%6); f.skin=uint8_t(i%4); f.hat=uint8_t(i%3==1?1+i:0);
        k.link->Join(Sky()); all.push_back(std::move(k));
    }
    const double from=Now(); double before=from;
    while(Now()-from<seconds) {
        const double t=Now(),dt=t-before; before=t;
        for(size_t i=0;i<all.size();i++) {
            Kid& k=all[i]; uint8_t box[2048]; sockaddr_in who{}; socklen_t size=sizeof who;
            for(int n;(n=int(recvfrom(k.s,reinterpret_cast<char*>(box),sizeof box,0,reinterpret_cast<sockaddr*>(&who),&size)))>=0;) k.link->Hear({ntohl(who.sin_addr.s_addr),ntohs(who.sin_port)},box,n,t);
            if(k.in<0. && k.link->In()) k.in=t-from;
            k.link->news.clear();
            State out; const double clock=k.link->Clock(t);
            for(int j=0;j<Most;j++) { auto& f=k.link->friends[size_t(j)]; if(!f.here || !f.track.Step(clock,dt,out)) continue; if(out.at!=k.last[size_t(j)]) { k.last[size_t(j)]=out.at; k.heard++; } k.quiet=std::max(k.quiet,f.track.Age(clock)); }
            const double turn=speed/round,a=t*turn+6.283185*double(i)/double(all.size()),yaw=a+1.570796;
            State s; s.x=x+round*std::cos(a); s.y=y+round*std::sin(a); s.z=z; s.vx=speed*std::cos(yaw); s.vy=speed*std::sin(yaw); s.q={0.,0.,std::sin(yaw*.5),std::cos(yaw*.5)};
            if(ride) { s.mode=Mode::Ride; s.model=uint8_t(ride); s.paint=Colours[i%Most]; s.gas=.5; s.revs=.5; s.steer=.3; } else { s.clip=speed<2.2?1:speed<4.2?2:3; }
            k.link->Tick(t,&s);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
    double worst=0.,slow=0.; long heard=0; int in=0; for(Kid& k:all) { in+=k.in>=0.; slow=std::max(slow,k.in); worst=std::max(worst,k.quiet); heard+=k.heard; k.link->Leave(); }
    std::printf("in %d of %d, the slowest after %.2f s; heard %.1f new pictures a second of each friend; the longest silence %.0f ms\n",in,int(all.size()),slow,all.size()>1?double(heard)/double(all.size()*(all.size()-1))/seconds:0.,worst);
    return in==int(all.size())?0:1;
}
