// The big drum: what he drums is what they clap back, in his own rhythm; nothing he does can go wrong.
#include "IslandTrom.h"
#include <cstdio>
#include <vector>
using namespace island;
static int failed=0;
#define SEES(x) do { if(!(x)) { std::printf("%s:%d: %s\n",__FILE__,__LINE__,#x); ++failed; } } while(0)
constexpr double dt=1./120.;
struct Heard { double t; Trom::Says what; int size; };
struct Play {
    Trom t; double now=0.; int read=0; std::vector<Heard> all; double hands=t.Hands(),leap=0.;
    void Run(double seconds) { for(int i=int(seconds/dt+.5);i>0;i--) { t.Step(dt); now+=dt; Read(); const double h=t.Hands(); leap=std::max(leap,std::abs(std::remainder(h-hands,1.))); hands=h; } }
    void Hit() { t.Hit(); Read(); hands=t.Hands(); }
    void Read() { SEES(t.said-read<=16); while(read<t.said) { all.push_back({now,t.words[size_t(read%16)].what,t.words[size_t(read%16)].size}); ++read; } }
    int Count(Trom::Says w) const { int n=0; for(auto& h:all) n+=h.what==w; return n; }
};
int main()
{
    using Says=Trom::Says;
    {   // boom, boom, boom-boom-boom: exactly that comes back, soon, and then a shout
        Play p; const double song[]={.5,.5,.25,.25}; double last=0.; std::vector<double> his; p.Run(1.); p.Hit(); his.push_back(p.now); for(double g:song) { p.Run(g); p.Hit(); his.push_back(p.now); } last=p.now; p.Run(5.);
        std::vector<double> theirs; for(auto& h:p.all) if(h.what==Says::Clap) theirs.push_back(h.t);
        SEES(p.Count(Says::Boom)==5); SEES(theirs.size()==5); SEES(p.Count(Says::Hoe)==1 && p.Count(Says::Wave)==0);
        for(size_t i=1;i<theirs.size() && i<his.size();i++) SEES(std::abs((theirs[i]-theirs[i-1])-(his[i]-his[i-1]))<.02);
        std::printf("their answer begins %.2f s after his last blow\n",theirs.empty()?99.:theirs[0]-last); SEES(!theirs.empty() && theirs[0]-last<1.3 && theirs[0]-last>.5);
        // the hands meet at each of the claps, and never jump
        SEES(p.leap<.12); SEES(!p.t.Busy());
    }
    {   // three times: the wave
        Play p; for(int k=0;k<6;k++) { for(int i=0;i<4;i++) { p.Hit(); p.Run(.3); } p.Run(4.); }
        SEES(p.Count(Says::Wave)==2 && p.Count(Says::Hoe)==4);
    }
    {   // on and on, for a minute: they clap along from the sixth, nothing overflows, and at the end an answer of at most sixteen
        Play p; for(int i=0;i<150;i++) { p.Hit(); p.Run(.4); } SEES(p.Count(Says::Clap)==145); const size_t before=p.all.size(); p.Run(12.); int after=0; for(size_t i=before;i<p.all.size();i++) after+=p.all[i].what==Says::Clap; SEES(after>0 && after<=16);
    }
    {   // hammering as fast as a child can, and faster; both buttons at once
        Play p; for(int i=0;i<200;i++) { p.Hit(); p.Hit(); p.Run(.09); } SEES(p.Count(Says::Boom)==200); p.Run(8.); SEES(!p.t.Busy());
    }
    {   // one single blow is answered too, without a feast; and he may begin again in the middle of their answer
        Play p; p.Hit(); p.Run(3.); SEES(p.Count(Says::Clap)==1 && p.Count(Says::Hoe)==0);
        for(int i=0;i<4;i++) { p.Hit(); p.Run(.4); } p.Run(.75); SEES(p.t.Answers()); p.Hit(); SEES(!p.t.Answers()); p.Run(6.); SEES(!p.t.Busy());
    }
    {   // as a child does it, without any beat, ten minutes long
        Play p; unsigned dice=7u; const auto roll=[&] { dice=dice*1664525u+1013904223u; return double(dice>>8)/16777216.; }; int hits=0;
        while(p.now<600.) { p.Hit(); ++hits; const double r=roll(); p.Run(r<.75?.12+.5*roll():r<.95?1.+2.*roll():6.); }
        std::printf("ten minutes: %d blows, %d claps, %d shouts, %d waves, hands at most %.2f a step\n",hits,p.Count(Says::Clap),p.Count(Says::Hoe),p.Count(Says::Wave),p.leap);
        SEES(p.Count(Says::Wave)>=3); SEES(p.Count(Says::Clap)>hits/2);
    }
    std::printf(failed?"%d wrong\n":"TROM PASS\n",failed); return failed?1:0;
}
