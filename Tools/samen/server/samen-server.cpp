// The small server of Westhaven: children on the home network play on the same island. One program, no installation, no
// accounts, no files, nothing to or from the internet. The work is done by Hub in Source/Eiland/IslandSamen.cpp, the same
// code that the game has; this is only the door: one UDP socket and a clock.
//
//   samen-server                     port 47716, answers private addresses only
//   samen-server --port 47800        another port (the game only looks at 47716)
//   samen-server --quiet             nothing in the log but start and stop
//   samen-server --seconds 60        stops by itself: for tests
//   samen-server --delay 120 --loss 5 --jitter 10      a bad line, for tests: milliseconds one way, percent, milliseconds
//   samen-server --local             listens to this machine only: for tests
//
// Linux: bouw.sh. Windows: bouw.ps1. The log says how many children play, and never who or from where.
#include "dienst.h"

static volatile std::sig_atomic_t Stop=0;
static void Enough(int) { Stop=1; }

static void Log(const char* line)
{
    char when[32]; const std::time_t t=std::time(nullptr); std::strftime(when,sizeof when,"%H:%M:%S",std::localtime(&t));
    std::printf("%s %s\n",when,line); std::fflush(stdout);
}

int main(int count,char** words)
{
    dienst::Wish wish;
    for(int i=1;i<count;i++) {
        const char* w=words[i];
        const auto number=[&] { return i+1<count?std::atof(words[++i]):0.; };
        if(!std::strcmp(w,"--port")) wish.port=int(number());
        else if(!std::strcmp(w,"--seconds")) wish.seconds=number();
        else if(!std::strcmp(w,"--delay")) wish.delay=number()*.001;
        else if(!std::strcmp(w,"--jitter")) wish.jitter=number()*.001;
        else if(!std::strcmp(w,"--loss")) wish.loss=number()*.01;
        else if(!std::strcmp(w,"--quiet")) wish.quiet=true;
        else if(!std::strcmp(w,"--local")) wish.local=true;
        else { std::printf("samen-server [--port n] [--quiet] [--local] [--seconds n] [--delay ms --jitter ms --loss percent]\n"); return 2; }
    }
    if(wish.port<1 || wish.port>65535) { std::printf("no such port\n"); return 2; }
    std::signal(SIGINT,Enough); std::signal(SIGTERM,Enough);
    return dienst::Serve(wish,Stop,Log);
}
