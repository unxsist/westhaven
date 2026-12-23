// The clock of the picture and the curtain of a jump.
#include "IslandRhythm.h"
#include <cstdio>
#include <random>
#include <vector>

using namespace island;
static int bad=0;
static void Check(bool ok,const char* what,double value) { std::printf("%s %s (%.3f)\n",ok?"ok  ":"FAIL",what,value); bad+=!ok; }

// How unevenly the world moves on, in thousandths of a second, when every picture stays for `shown`.
static double Tremble(const std::vector<double>& step,const std::vector<double>& shown,size_t from)
{
    double sum=0.; size_t n=0;
    for(size_t i=from;i<step.size();i++,n++) sum+=std::pow(step[i]-shown[i],2);
    return std::sqrt(sum/double(n))*1000.;
}

int main()
{
    std::mt19937 luck(7);
    std::normal_distribution<double> shake(0.,.0011);
    for(double rate:{60.,59.94,99.98}) {
        // The screen really runs at `rate`, Windows says a whole number.
        Metronome m; m.beat=1./std::round(rate);
        const double real=1./rate;
        std::vector<double> step,raws,shown; double last=0.,world=0.,clock=0.;
        for(int i=0;i<6000;i++) {
            const int beats=i%997==996?2:1;                  // now and then one is missed
            const double now=shake(luck);
            const double raw=std::max(.0005,real*beats+now-last); last=now;
            const double s=m.Tick(raw);
            world+=s; clock+=raw;
            step.push_back(s); raws.push_back(raw); shown.push_back(real*beats);
        }
        Check(Tremble(step,shown,200)<.2*Tremble(raws,shown,200),"the world moves on five times as evenly",Tremble(step,shown,200));
        Check(std::abs(world-clock)<.01,"and keeps the right time",world-clock);
    }
    {
        // A screen that follows the game: the clock is right, so nothing is changed.
        Metronome m; m.beat=.01; double most=0.;
        for(int i=0;i<3000;i++) { const double raw=.0125+.0015*std::sin(i*.07)+shake(luck)*.3; const double s=m.Tick(raw); if(i>100) most=std::max(most,std::abs(s-raw)); }
        Check(most==0.,"times between the beats are left alone",most);
    }
    {
        // Faster than the screen.
        Metronome m; m.beat=1./60.; double most=0.;
        for(int i=0;i<3000;i++) { const double raw=.009+shake(luck)*.2; const double s=m.Tick(raw); if(i>100) most=std::max(most,std::abs(s-raw)); }
        Check(most==0.,"and so is a game without a screen to wait for",most);
    }
    {
        Metronome m; m.beat=1./60.; double least=1.;
        for(int i=0;i<3000;i++) least=std::min(least,m.Tick(i%50==0?.2:i%50==1?.001:1./60.));
        Check(least>0.,"time never stands still or runs back",least*1000.);
    }
    // The curtain.
    const auto Shut=[](double least,double most,double readyAt,double step) {
        Curtain c; c.Fall(least,most); double t=0.;
        while(c.shut) { t+=step; c.Step(step,t>=readyAt); }
        return t;
    };
    Check(std::abs(Shut(.3,.9,0.,1./60.)-.3)<.02,"a place that is ready opens after the least",Shut(.3,.9,0.,1./60.));
    Check(std::abs(Shut(.3,.9,.5,1./60.)-.5)<.06,"one that is not, as soon as it is",Shut(.3,.9,.5,1./60.));
    Check(Shut(.3,.9,99.,1./60.)<.92,"and never later than agreed",Shut(.3,.9,99.,1./60.));
    {
        Curtain c; c.Fall(.1,.2); double before=1.,jump=0.; int n=0;
        while(c.cover>0.) { c.Step(n==9?.3:1./60.,true); jump=std::max(jump,before-c.Dark()); before=c.Dark(); n++; }
        Check(jump<.14,"a slow picture does not tear it open",jump);
        Check(c.Dark()==0.,"it goes away altogether",c.Dark());
    }
    std::printf(bad?"%d FAILED\n":"rhythm ok\n",bad);
    return bad!=0;
}
