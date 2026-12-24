#pragma once
// The door of the server: one UDP socket and a clock round Hub (Source/Eiland/IslandSamen.cpp). The server is this and a command
// line (samen-server.cpp); the starter of the game for two on one sofa runs the same thing inside itself, for its own PC only.
#include "../../../Source/Eiland/IslandSamen.h"
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <random>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib,"ws2_32.lib")
using Socket=SOCKET;
static void Close(Socket s) { closesocket(s); }
static bool Bad(Socket s) { return s==INVALID_SOCKET; }
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket=int;
static void Close(Socket s) { close(s); }
static bool Bad(Socket s) { return s<0; }
#endif

#include <deque>
namespace dienst
{
using namespace island::samen;
struct Wish { int port=Port; double seconds=0.,delay=0.,jitter=0.,loss=0.; bool quiet=false,local=false; };
inline double Now()
{
    static const auto start=std::chrono::steady_clock::now();
    return std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()+1.;
}

// Goes on until `stop`, or for so many seconds. 0: as it should be; 1: no network, or the port is in use.
inline int Serve(const Wish& wish,const volatile std::sig_atomic_t& stop,const std::function<void(const char*)>& say)
{
#ifdef _WIN32
    WSADATA data; if(WSAStartup(MAKEWORD(2,2),&data)) { say("no network"); return 1; }
#endif
    const Socket s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    if(Bad(s)) { say("no network"); return 1; }
    sockaddr_in here{}; here.sin_family=AF_INET; here.sin_port=htons(uint16_t(wish.port)); here.sin_addr.s_addr=htonl(wish.local?INADDR_LOOPBACK:INADDR_ANY);
    if(bind(s,reinterpret_cast<sockaddr*>(&here),sizeof here)) { say("the port is in use: is the server running already?"); Close(s); return 1; }
    const int room=1<<20; setsockopt(s,SOL_SOCKET,SO_RCVBUF,reinterpret_cast<const char*>(&room),sizeof room);
#ifdef _WIN32
    // It never waits in a read: a word of no letters at all would otherwise stand at the door for good, with everybody behind it.
    u_long yes=1; ioctlsocket(s,FIONBIO,&yes);
    // Otherwise a game that has gone makes the next read fail.
    DWORD off=0,got=0; WSAIoctl(s,_WSAIOW(IOC_VENDOR,12),&off,sizeof off,nullptr,0,&got,nullptr,nullptr);
#endif

    std::random_device luck;
    auto hub=std::make_unique<Hub>((uint64_t(luck())<<32)^luck());
    std::mt19937 dice(luck()); std::uniform_real_distribution<double> part(0.,1.);
    struct Late { double at; Where who; std::vector<uint8_t> what; bool out; };
    std::deque<Late> line;                         // the bad line of the tests
    const bool poor=wish.delay>0. || wish.jitter>0. || wish.loss>0.;
    const auto post=[&](const Where& to,const uint8_t* what,int size) {
        sockaddr_in there{}; there.sin_family=AF_INET; there.sin_port=htons(to.port); there.sin_addr.s_addr=htonl(to.ip);
        sendto(s,reinterpret_cast<const char*>(what),size,0,reinterpret_cast<sockaddr*>(&there),sizeof there);
    };
    const auto queue=[&](const Where& who,const uint8_t* what,int size,bool out) {
        if(part(dice)<wish.loss) return;
        line.push_back({Now()+wish.delay+wish.jitter*part(dice),who,std::vector<uint8_t>(what,what+size),out});
    };
    hub->send=[&](const Where& to,const uint8_t* what,int size) { if(poor) queue(to,what,size,true); else post(to,what,size); };
    if(!wish.quiet) hub->tell=say;
    char said[96]; std::snprintf(said,sizeof said,"Westhaven samen: ready on port %d, packets %d%s",wish.port,int(Version),wish.local?", this machine only":", home network only"); say(said);

    const double until=wish.seconds>0.?Now()+wish.seconds:1.e18;
    double next=Now(); bool heard=false;
    while(!stop && Now()<until) {
        // Asleep until something comes, or until it is time for the next round.
        const bool busy=hub->Count()>0 || !line.empty();
        const double wait=busy?std::max(0.,next-Now()):.5;
#ifdef _WIN32
        WSAPOLLFD look{s,POLLRDNORM,0}; WSAPoll(&look,1,int(wait*1000.));
#else
        pollfd look{s,POLLIN,0}; poll(&look,1,int(wait*1000.));
#endif
        for(int k=0;k<400;k++) {
            uint8_t box[2048]; sockaddr_in from{}; socklen_t size=sizeof from;
#ifdef _WIN32
            const int n=recvfrom(s,reinterpret_cast<char*>(box),sizeof box,0,reinterpret_cast<sockaddr*>(&from),&size);
#else
            const int n=int(recvfrom(s,box,sizeof box,MSG_DONTWAIT,reinterpret_cast<sockaddr*>(&from),&size));
#endif
            if(n<0) break;
            const Where who{ntohl(from.sin_addr.s_addr),ntohs(from.sin_port)};
            if(!heard) { heard=true; if(!wish.quiet) say("somebody on the network says something for the first time"); }
            if(poor) queue(who,box,n,false); else hub->Hear(who,box,n,Now());
        }
        const double now=Now();
        for(size_t i=0;i<line.size();) if(line[i].at<=now) {
            const Late l=std::move(line[i]); line.erase(line.begin()+long(i));
            if(l.out) post(l.who,l.what.data(),int(l.what.size())); else hub->Hear(l.who,l.what.data(),int(l.what.size()),now);
        } else i++;
        if(now>=next) { hub->Tick(now); next=std::max(next+.004,now); }
    }
    say("Westhaven samen: stopped");
    Close(s);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
}
