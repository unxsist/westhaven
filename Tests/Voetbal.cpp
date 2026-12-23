// A robot plays a hundred matches in the stadium, as a young child would: he runs at the ball, looks more or less at the goal and presses
// more or less in time. The match has to look like football, he has to have the ball often, his shots have to be good, and at the end
// there is always a cup. Nobody runs through anybody or in front of a car, and the ball is never lost.
#include "IslandVoetbal.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace island::voetbal;

namespace
{
int failed=0;
void Expect(bool good,const std::string& what) { if(!good) { ++failed; std::printf("FAIL %s\n",what.c_str()); } }
unsigned dice=20261223u;
double Roll(double a,double b) { dice=dice*1664525u+1013904223u; return a+(b-a)*double(dice>>8&0xffffff)/16777216.; }
double Around(double a) { return std::remainder(a,2.*3.14159265358979323846); }

// Somebody at the keys: where he looks to, and when he presses.
struct Robot
{
    int slot=0; double skill=.6; double wander=0.,late=0.,yaw=0.,aim=0.;
    void Play(Match& m,double dt)
    {
        Human& h=m.humans[size_t(slot)]; const double dir=h.team?-1.:1.;
        wander-=dt; if(wander<=0.) { wander=Roll(.3,1.1); aim=Roll(-1.,1.)*(1.-skill)*1.1; }
        double tx=m.ball.x,ty=m.ball.y,pace=5.;
        const bool has=m.ball.holder==Men+slot;
        if(m.phase==Phase::Cup) { tx=0.; ty=0.; }
        else if(m.phase==Phase::Goal) { tx=h.x+std::cos(m.clock)*3.; ty=h.y+std::sin(m.clock)*3.; }
        else if(h.keeper) { tx=-dir*(Long-1.); ty=std::clamp(m.ball.y*.2,-3.,3.); if(m.ball.shot && std::abs(m.ball.x-h.x)<14. && late<=0. && Roll(0.,1.)<skill*4.*dt) { h.press=true; late=1.; } }
        else if(has) { tx=dir*Long; ty=0.; pace=5.8; late-=dt; if(late<=0.) { const double far=std::hypot(dir*Long-h.x,h.y); if(far<Roll(12.,30.)) { h.press=true; } else if(Roll(0.,1.)<.35) h.press=true; late=Roll(.6,2.2); } }
        else { const Man* k=nullptr; (void)k; if(m.ball.holder>=0 && m.ball.holder<Men && m.men[size_t(m.ball.holder)].team==h.team) { tx=m.ball.x+dir*12.; ty=m.ball.y*.6; } late-=dt; if(late<=0.) { late=Roll(1.5,5.); if(Roll(0.,1.)<.6) h.press=true; } }
        const double dx=tx-h.x,dy=ty-h.y,d=std::hypot(dx,dy),want=std::atan2(dy,dx)+aim;
        h.yaw=h.aim=Around(h.yaw+std::clamp(Around(want-h.yaw),-9.*dt,9.*dt));
        const double goal=d<.4?0.:pace; h.speed+=std::clamp(goal-h.speed,-14.*dt,9.*dt);
        h.x=std::clamp(h.x+std::cos(h.yaw)*h.speed*dt,-58.,58.); h.y=std::clamp(h.y+std::sin(h.yaw)*h.speed*dt,-37.,37.);
    }
};
}

int main(int count,char** words)
{
    constexpr double dt=1./120.;
    // For the pictures from above: a line for each tenth of a second.
    if(count>1 && !std::strcmp(words[1],"film")) {
        Match m; const int people=count>2?std::atoi(words[2]):1; const double from=count>3?std::atof(words[3]):0.,to=count>4?std::atof(words[4]):60.;
        m.Open(count>5?unsigned(std::atoi(words[5])):5u); Robot r[2]; r[1].slot=1;
        for(int k=0;k<people;k++) { m.humans[size_t(k)].here=true; m.humans[size_t(k)].x=-4.; m.humans[size_t(k)].y=-20.+k*40.; }
        int step=0;
        for(double t=0.;t<to;t+=dt,++step) {
            for(int k=0;k<people;k++) r[k].Play(m,dt);
            m.Step(dt); m.words.clear();
            if(t>=from && step%12==0) {
                std::printf("F %.2f %d %d %d %.2f %.2f %.2f %d %d",t,int(m.phase),m.score[0],m.score[1],m.ball.x,m.ball.y,m.ball.z,m.ball.holder,m.ball.to);
                for(int i=0;i<Men;i++) std::printf(" %.2f %.2f %.2f %d",m.men[size_t(i)].x,m.men[size_t(i)].y,m.men[size_t(i)].yaw,int(m.men[size_t(i)].doing));
                for(int k=0;k<people;k++) std::printf(" %.2f %.2f %.2f %d",m.humans[size_t(k)].x,m.humans[size_t(k)].y,m.humans[size_t(k)].yaw,int(m.humans[size_t(k)].does));
                std::printf("\n");
            }
        }
        return 0;
    }

    // ---- a hundred matches with him alone, the good ones and the bad ones
    int cups=0,his=0,ours=0,theirs=0,shots=0,behind=0,passes=0,arrived=0,lostBall=0; double longest=0.,shortest=1.e9,without=0.,has=0.,time=0.,crowd=0.,kickoffs=0.,stillest=0.;
    double worstNear=9.,jump=0.; int through=0; long samples=0; double spread=0.; int corners=0,saves=0,headers=0,tackles=0;
    for(int game=0;game<100;game++) {
        Match m; m.Open(unsigned(game)*77u+1u); Robot r; r.skill=.15+.8*double(game%10)/9.;
        Human& h=m.humans[0]; h.here=true; h.x=Roll(-30.,30.); h.y=-33.; double t=0.,none=0.,still=0.; double bx=m.ball.x,by=m.ball.y; int cup=m.cups; int to=-1;
        for(;t<1500. && m.cups==cup;t+=dt) {
            r.Play(m,dt); m.Step(dt);
            const double hop=std::hypot(m.ball.x-bx,m.ball.y-by); if(m.phase!=Phase::Restart) { if(hop>1. && hop>jump) std::printf("  a jump of %.1f m in match %d at %.1f s, phase %d, to %.1f %.1f %.1f holder %d to %d last %d\n",hop,game,t,int(m.phase),m.ball.x,m.ball.y,m.ball.z,m.ball.holder,m.ball.to,m.ball.last); jump=std::max(jump,hop); } bx=m.ball.x; by=m.ball.y;
            if(m.phase==Phase::Play) {
                time+=dt; if(m.ball.holder==Men) { has+=dt; none=0.; } else none+=dt; without=std::max(without,none);
                if(m.score[1]>m.score[0]) behind+=0;
            } else none=std::max(0.,none-dt);
            if(m.phase==Phase::Kickoff) kickoffs+=dt;
            if(std::hypot(m.ball.vx,m.ball.vy)<.05 && m.ball.holder<0 && m.phase==Phase::Play) { still+=dt; if(still>4. && still<4.+dt) std::printf("  lies still in match %d at %.1f s: %.1f %.1f, to %d last %d net %d shot %d, he %.1f %.1f shy %.1f\n",game,t,m.ball.x,m.ball.y,m.ball.to,m.ball.last,m.ball.net,m.ball.shot,h.x,h.y,h.shy); } else { stillest=std::max(stillest,still); still=0.; }
            for(const Word& w:m.words) {
                if(w.what==Says::Shot && w.who==Men) ++shots;
                if(w.what==Says::Goal && w.who>=Men) ++his; else if(w.what==Says::Goal) ++ours;
                if(w.what==Says::Theirs) ++theirs;
                if(w.what==Says::Pass) { ++passes; to=m.ball.to; }
                if(w.what==Says::Corner) ++corners;
                if(w.what==Says::Save) ++saves;
                if(w.what==Says::Header) ++headers;
                if(w.what==Says::Slide) ++tackles;
            }
            m.words.clear();
            if(to>=0 && m.ball.holder>=0) { arrived+=m.ball.holder==to; to=-1; }
            if(int(t*120.)%60==0) {
                ++samples; double cx=0.,cy=0.; for(int i=1;i<Eleven;i++) { cx+=m.men[size_t(i)].x; cy+=m.men[size_t(i)].y; } cx/=Eleven-1; cy/=Eleven-1;
                double s=0.; for(int i=1;i<Eleven;i++) s+=std::hypot(m.men[size_t(i)].x-cx,m.men[size_t(i)].y-cy); spread+=s/(Eleven-1); crowd+=m.heat;
                if(m.phase==Phase::Play) for(int i=0;i<Men;i++) for(int j=i+1;j<Men;j++) { const double d=std::hypot(m.men[size_t(i)].x-m.men[size_t(j)].x,m.men[size_t(i)].y-m.men[size_t(j)].y); worstNear=std::min(worstNear,d); through+=d<.35; }
            }
            if(!(std::abs(m.ball.x)<62.) || !(std::abs(m.ball.y)<40.) || m.ball.z<0.) { ++lostBall; std::printf("  the ball is at %.1f %.1f %.1f in match %d\n",m.ball.x,m.ball.y,m.ball.z,game); break; }
        }
        if(m.cups>cup) ++cups; else std::printf("  match %d: no cup after %.0f s, %d-%d, phase %d, ball %.1f %.1f holder %d\n",game,t,m.score[0],m.score[1],int(m.phase),m.ball.x,m.ball.y,m.ball.holder);
        if(m.score[1]>m.score[0]) ++behind;
        longest=std::max(longest,t); shortest=std::min(shortest,t);
    }
    std::printf("100 matches: %d cups, %.0f to %.0f s; a match: he %.1f goals, his team %.1f, the others %.1f; %.1f shots of his\n",cups,shortest,longest,his/100.,ours/100.,theirs/100.,shots/100.);
    std::printf("he has the ball %.0f%% of the time, at most %.0f s without; %.0f%% of the passes arrive (%d a match); %.1f corners, %.1f saves, %.1f headers, %.1f tackles a match; a team is %.1f m wide; %.0f%% waits for the kick-off; still for %.1f s; crowd %.2f\n",
        100.*has/time,without,100.*arrived/std::max(1,passes),passes/100,corners/100.,saves/100.,headers/100.,tackles/100.,spread/double(samples),100.*kickoffs/(time+kickoffs),stillest,crowd/double(samples));
    std::printf("nearest two %.2f m, %d times into each other of %ld; the ball never jumps more than %.2f m a step\n",worstNear,through,samples,jump);
    Expect(cups==100,"every match ends with a cup"); Expect(behind==0,"the others are never ahead at the end"); Expect(lostBall==0,"the ball stays where it can be played");
    Expect(longest<900.,"a match does not go on for ever"); Expect(his>=200,"he scores himself"); Expect(has/time>.22,"he has the ball often"); Expect(without<60.,"and never waits long for it");
    Expect(through<samples/50,"nobody runs through anybody"); Expect(jump<1.,"the ball does not jump");
    if(failed) { std::printf("%d FAILED\n",failed); return 1; }
    std::printf("VOETBAL PASS\n");
    return 0;
}
