// Bowling without an engine: do the pins stand still by themselves, does a good ball make a strike and a bad one not, is it over soon, and is it the same every time?
#include "IslandSpelPins.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace island::pins;
static int Bad=0; static void Check(bool good,const char* what,double a=0.,double b=0.) { if(!good) { ++Bad; std::printf("FAILED: %s  %.3f %.3f\n",what,a,b); } }
int main()
{
    struct Kind { const char* name; double high,run,half,r,m,slow,fast; } kinds[]={{"small",.38,11.,.53,.108,4.2,5.,9.},{"giant",3.,34.,4.2,1.1,3.4,9.,17.}};
    for(const Kind& k:kinds) {
        Alley a; a.high=k.high; a.run=k.run; a.half=k.half; a.ballR=k.r; a.ballM=k.m; a.Rack();
        // Woken without a touch they stay on their feet.
        for(auto& p:a.pin) p.still=false;
        for(int i=0;i<480;i++) a.Step(1./60.);
        Check(a.Down()==0,"they stand by themselves",a.Down()); Check(a.Calm(),"and come to rest"); double off=0.;
        for(int i=0;i<10;i++) off=std::max(off,std::hypot(a.pin[size_t(i)].at.x-a.Home(i).x,a.pin[size_t(i)].at.y-a.Home(i).y)); Check(off<.01*k.high,"where they were",off/k.high);
        int hist[11]={},all=0,strikes=0; double longest=0.,sum=0.; int knocks=0; double flies=0.;
        for(int s=0;s<3;s++) for(int y=-8;y<=8;y++) {
            a.Rack(); const double speed=k.slow+(k.fast-k.slow)*s*.5; a.Throw(y*.07*k.half,0.,speed,0.); a.knocks=0; double t=0.; for(;t<14. && !(a.first && a.Calm());t+=1./60.) { a.Step(1./60.); for(const auto& p:a.pin) { Check(std::isfinite(p.at.x+p.at.y+p.at.z+p.q.w),"nonsense"); flies=std::max(flies,p.at.z/k.high); } } if(!a.first) { Check(false,"it never got there"); continue; }
            const double fell=a.first/240.; int n=0; for(unsigned m=a.Down();m;m&=m-1u) n++; hist[n]++; all++; strikes+=n==10; sum+=n; longest=std::max(longest,fell); knocks+=a.knocks;
        }
        std::printf("%s: %d throws, on average %.1f pins, %d strikes, longest %.1f s after the first pin, %d clacks each, highest %.1f pin heights;",k.name,all,sum/all,strikes,longest,knocks/all,flies); for(int i=0;i<11;i++) std::printf(" %d",hist[i]); std::printf("\n");
        Check(sum/all>5.5 && sum/all<9.4,"neither too easy nor too hard",sum/all); Check(strikes>=4,"now and then a strike",strikes); Check(longest<8.,"over soon",longest);
        // The same throw, in pictures of another length: the same ending to the last digit.
        Alley b=a; a.Rack(); b.Rack(); a.Throw(.1*k.half,.004,k.fast,1.); b.Throw(.1*k.half,.004,k.fast,1.); for(int i=0;i<60*14;i++) a.Step(1./60.); for(int i=0;i<73*14;i++) b.Step(1./73.); while(b.ticks<a.ticks) b.Step(Alley::Tick); while(a.ticks<b.ticks) a.Step(Alley::Tick);
        for(int i=0;i<10;i++) Check(!std::memcmp(&a.pin[size_t(i)].at,&b.pin[size_t(i)].at,sizeof(V)),"the same on both screens",i);
        // Leaning over he steers it.
        a.Rack(); a.Throw(0.,0.,k.fast,0.); a.curve=1.; while(!a.first && a.ball.at.x<a.run+1.) a.Step(1./240.); std::printf("   leaning all the way: %.2f of half the lane aside\n",a.ball.at.y/k.half); Check(a.ball.at.y>.25*k.half,"he can steer it",a.ball.at.y);
    }
    if(Bad) { std::printf("%d FAILED\n",Bad); return 1; }
    std::printf("PASS pins\n"); return 0;
}
