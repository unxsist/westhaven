// The other evenings of the stadium without the game: monster trucks take turns over the ramps, get out of his way, cars and a giant ball,
// the sled of the tractor pull, the drums that are always in time. And the numbers of Tools/stadion/avond.py against these.
#include "IslandAvond.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace island::avond;
namespace
{
int failed=0; constexpr double dt=1./120., Pi=3.14159265358979323846;
void Expect(bool good,const std::string& what) { if(!good) { ++failed; std::printf("FAIL %s\n",what.c_str()); } }
double Wrap(double a) { return std::remainder(a,2.*Pi); }
bool Sane(const Arena& a)
{
    for(int i=0;i<a.rigCount;i++) { const Rig& r=a.rigs[size_t(i)]; if(!(std::abs(r.x)<60. && std::abs(r.y)<40. && r.z>-.5 && r.z<12. && std::abs(r.speed)<40. && std::abs(r.pitch)<1.4)) return false; }
    return std::abs(a.ball.x)<60. && std::abs(a.ball.y)<40. && a.ball.z<40.;
}
// A child behind the wheel: to where it wants to be, steering late and too much.
struct Car
{
    double x=0.,y=0.,yaw=0.,v=0.,late=0.,want=0.,slow=.12,wander=0.,t=0.;
    void To(double tx,double ty,double pace,double most=1e9)
    {
        late-=dt; t+=dt; if(late<=0.) { late=slow; want=std::atan2(ty-y,tx-x)+wander*std::sin(t*1.7); }
        const double off=Wrap(want-yaw); v+=std::clamp(std::min(most,std::abs(off)>1.4?std::min(5.,pace):pace)-v,-14.*dt,9.*dt);
        yaw=Wrap(yaw+std::clamp(off*2.4,-1.1,1.1)*std::min(1.,v/5.)*dt); x=std::clamp(x+std::cos(yaw)*v*dt,-54.,54.); y=std::clamp(y+std::sin(yaw)*v*dt,-35.,35.);
    }
    void Into(Him& h) const { h.here=true; h.foot=false; h.x=x; h.y=y; h.yaw=yaw; h.speed=v; h.half=1.; h.nose=2.2; h.z=0.; }
};
}

int main(int argc,char** argv)
{
    // For looking: the way of everything, as text.
    if(argc>1) {
        Arena a; a.Start(Kind(std::atoi(argv[1])),3u); Car he; he.x=-40.;
        for(int i=0;i<int(120.*(argc>2?std::atof(argv[2]):60.));i++) { if(argc>3) { he.To(a.ball.x,a.ball.y,13.); he.Into(a.him[0]); } a.Step(dt); if(i%6==0) { std::printf("%.2f",i*dt); for(int k=0;k<a.rigCount;k++) std::printf(" %.2f %.2f %.2f %.3f",a.rigs[size_t(k)].x,a.rigs[size_t(k)].y,a.rigs[size_t(k)].z,a.rigs[size_t(k)].pitch); std::printf(" %.2f %.2f %.2f\n",a.ball.x,a.ball.y,a.ball.z); } }
        return 0;
    }
    // Nobody there: the trucks do their tours, jump, crush what is there and come home.
    {
        Arena a; a.Start(Kind::Monster,5u); int tours=0,crunch=0,lands=0; double air=0.,longest=0.,high=0.,most=0.; bool sane=true; double landX=99.;
        for(double t=0.;t<300.;t+=dt) {
            a.Step(dt); sane&=Sane(a);
            for(const Word& w:a.words) { tours+=w.what==Says::Go; crunch+=w.what==Says::Crunch; if(w.what==Says::Land && w.hard>3.) { ++lands; landX=std::min(landX,w.x); } }
            a.words.clear();
            const Rig& r=a.rigs[0]; if(r.air) { air+=dt; longest=std::max(longest,air); high=std::max(high,r.z); } else air=0.;
            for(int i=0;i<a.rigCount;i++) most=std::max(most,std::abs(a.rigs[size_t(i)].speed));
        }
        int home=0; for(int i=0;i<a.rigCount;i++) { const Rig& r=a.rigs[size_t(i)]; home+=r.step>=0 || std::hypot(r.x-r.homeX,r.y-r.homeY)<2.5; }
        std::printf("monster trucks, 300 s: %d times off, %d wrecks crushed, %d landings (the first at x=%.1f), longest in the air %.2f s, %.1f m high, at most %.1f m/s\n",tours,crunch,lands,landX,longest,high,most);
        Expect(sane,"numbers that make sense"); Expect(tours>=9,"they take turns"); Expect(crunch>=12,"they crush wrecks"); Expect(longest>.7 && longest<1.8,"a real jump"); Expect(landX>6.,"over the wrecks and not into them"); Expect(home==a.rigCount,"and home again");
    }
    // Somebody on foot walks about between them, somebody stands in the lane, somebody drives straight at them: nobody is touched.
    {
        Arena a; a.Start(Kind::Monster,9u); double closest=99.; int waits=0; double wx=-30.,wy=0.,way=0.;
        for(double t=0.;t<400.;t+=dt) {
            Him& h=a.him[0]; h.here=true; h.foot=true; way+=std::sin(t*.7)*dt; const double v=std::fmod(t,40.)<20.?1.8:0.; wx=std::clamp(wx+std::cos(way)*v*dt,-46.,44.); wy=std::clamp(wy+std::sin(way)*v*dt,-30.,30.);
            if(std::abs(wx)>45. || std::abs(wy)>29.) way+=dt*3.;
            h.x=wx; h.y=wy; h.yaw=way; h.speed=v; a.Step(dt);
            for(int i=0;i<a.rigCount;i++) { const Rig& r=a.rigs[size_t(i)]; const double dx=wx-r.x,dy=wy-r.y,c=std::cos(r.yaw),s=std::sin(r.yaw),b=std::max(0.,std::abs(dx*c+dy*s)-2.2),q=std::max(0.,std::abs(-dx*s+dy*c)-1.2); if(std::abs(r.speed)>1.5) closest=std::min(closest,std::hypot(b,q)); }
            for(const Word& w:a.words) waits+=w.what==Says::Horn;
            a.words.clear();
        }
        std::printf("somebody on foot between them for 400 s: a truck that drives comes no nearer than %.2f m; %d times the horn\n",closest,waits);
        Expect(closest>.45,"they get out of the way of whoever walks");
    }
    // His own jumps: five and there is a cup.
    {
        Arena a; a.Start(Kind::Monster,2u); int cups=0; for(int k=0;k<5;k++) { for(double t=0.;t<4.;t+=dt) { Him& h=a.him[0]; h.here=true; h.foot=false; h.half=1.2; h.nose=2.8; h.speed=18.; h.x=-30.+18.*t; h.air=t>1.&&t<1.9; h.z=h.air?2.5:0.; a.Step(dt); for(const Word& w:a.words) cups+=w.what==Says::Cup; a.words.clear(); } }
        std::printf("five jumps of his: %d cup, the best %.1f m\n",cups,a.best); Expect(cups==1,"a cup after five jumps"); Expect(a.best>14.,"measured");
    }
    // Football with cars: he always gets his cup, others score too, nobody drives through him.
    {
        double worst=0.,sum=0.; int theirs=0,mine=0,touches=0; bool sane=true; double inside=0.; int stops=0;
        for(uint32_t k=0;k<24;k++) {
            Arena a; a.Start(Kind::CarBall,k*77u+1u); Car he; he.x=-30.; double t=0.; const bool lazy=k%4==3; he.slow=.12+.12*(k%3); he.wander=.15*(k%4); const double pace=k%2?14.:9.;
            for(;t<900. && a.cups<1;t+=dt) {
                // Around behind the ball and through it; the lazy one just drives at it.
                double tx=a.ball.x,ty=a.ball.y; if(!lazy && he.x>a.ball.x-1.) { tx=a.ball.x-9.; ty=a.ball.y+(he.y>a.ball.y?4.:-4.); }
                const Car before=he; he.To(tx,ty,pace); he.x=std::clamp(he.x,-52.4,52.4); he.y=std::clamp(he.y,-33.4,33.4);
                // As the game does it: where something firm stands he does not go.
                for(double q:{-1.3,0.,1.3}) if(a.Solid(he.x+q*std::cos(he.yaw),he.y+q*std::sin(he.yaw),0.,1.,before.x+q*std::cos(before.yaw),before.y+q*std::sin(before.yaw))) { he.x=before.x; he.y=before.y; he.yaw=before.yaw; he.v*=.9; ++stops; break; }
                he.Into(a.him[0]); a.Step(dt); sane&=Sane(a);
                for(const Word& w:a.words) { theirs+=w.what==Says::Theirs; mine+=w.what==Says::Goal; touches+=w.what==Says::Boing && w.who>=MostRigs; }
            a.words.clear();
                for(int i=0;i<a.rigCount;i++) { const Rig& r=a.rigs[size_t(i)]; const double dx=r.x-he.x,dy=r.y-he.y,c=std::cos(he.yaw),s=std::sin(he.yaw),p=std::max(0.,std::abs(dx*c+dy*s)-2.2),q=std::max(0.,std::abs(-dx*s+dy*c)-1.); inside=std::max(inside,1.1-std::hypot(p,q)); }
            }
            worst=std::max(worst,t); sum+=t; Expect(a.cups==1,"a cup in the end");
        }
        std::printf("car football, 24 times: a cup after %.0f s on average and at most %.0f s; %d goals for him, %d against; he touches the ball %d times\n",sum/24.,worst,mine,theirs,touches);
        Expect(sane,"numbers that make sense"); Expect(worst<600.,"not endless"); Expect(theirs>6,"the others score too"); std::printf("  deepest into him: %.2f m; held by a car against the boards for %.1f s of %.0f\n",inside,stops*dt,sum); Expect(inside<.8,"they bounce off him");
        Arena b; b.Start(Kind::CarBall,4u); int goals=0; for(double t=0.;t<240.;t+=dt) { b.Step(dt); for(const Word& w:b.words) goals+=w.what==Says::Goal || w.what==Says::Theirs; b.words.clear(); }
        std::printf("and without him, 240 s: %d goals\n",goals); Expect(goals>=2,"they play without him as well");
        // On foot he can give it a kick too.
        Arena c; c.Start(Kind::CarBall,8u); for(double t=0.;t<2.;t+=dt) c.Step(dt); Him& h=c.him[0]; h.here=true; h.foot=true; h.x=c.ball.x-2.2; h.y=c.ball.y; h.aim=0.; h.press=true; c.ball.vx=c.ball.vy=0.; c.Step(dt); Expect(c.ball.vx>8.,"a kick on foot");
    }
    // Tractor pulling: further every time, the third is all the way; without him they pull themselves.
    {
        Arena a; a.Start(Kind::Pull,3u); Car he; double got[4]={}; int n=0; bool sane=true; double t=0.; int state=0; bool full=false;
        for(;t<420. && n<4;t+=dt) {
            const double most=a.Hold(MostRigs,he.v);
            if(state==0) { he.x=-28.; he.y=.5; he.yaw=0.; he.v=0.; if(a.sled.by==MostRigs) state=1; }
            else he.To(52.,0.,14.,most);
            he.v=std::min(he.v,std::max(0.,most)); he.Into(a.him[0]); a.Step(dt); sane&=Sane(a);
            for(const Word& w:a.words) if((w.what==Says::Off || w.what==Says::Full) && w.who>=MostRigs) { got[n++]=w.hard; full|=w.what==Says::Full; state=0; he.x=-20.; he.y=25.; }
            a.words.clear();
        }
        std::printf("tractor pulling: %.1f m, %.1f m, %.1f m, %.1f m; %d cups after %.0f s\n",got[0],got[1],got[2],got[3],a.cups,t);
        Expect(sane,"numbers that make sense"); Expect(got[0]>40. && got[1]>got[0]+3. && got[2]>=FullPull,"further every time, and then all the way"); Expect(full && a.cups>=1,"with a cup");
        Arena b; b.Start(Kind::Pull,6u); int pulls=0; double far=0.; for(double s=0.;s<240.;s+=dt) { b.Step(dt); sane&=Sane(b); for(const Word& w:b.words) if(w.what==Says::Off || w.what==Says::Full) { ++pulls; far=std::max(far,w.hard); } b.words.clear(); }
        std::printf("without him, 240 s: %d pulls, at most %.1f m\n",pulls,far); Expect(pulls>=2 && far>40. && sane,"they pull themselves as well");
    }
    // The drums: every blow sounds in time and within a tenth of a second, also when he just hammers away.
    {
        Arena a; a.Start(Kind::Concert,3u); double late=0.,off=0.; int blows=0,sounds=0,which=0,cups=0; double next=0.;
        for(double t=0.;t<80.;t+=dt) {
            a.Step(dt);
            if(t>=next) { next=t+.11+.31*std::fmod(t*7.77,1.); const double w=a.Drum(0,blows%5); if(w>=0.) { ++blows; late=std::max(late,w); const double slot=60./Bpm/4.,at=std::fmod(a.clock+w,slot); off=std::max(off,std::min(at,slot-at)); } }
            while(a.Strike(which)) ++sounds;
            for(const Word& w:a.words) cups+=w.what==Says::Cup;
            a.words.clear();
        }
        std::printf("drums: %d blows, %d heard, at most %.3f s later and %.3f s beside the beat; %d cup\n",blows,sounds,late,off,cups);
        Expect(late<.105 && off<.05,"in time and at once"); Expect(sounds>=blows-1,"all are heard"); Expect(cups>=1,"and a cup for a great concert");
    }
    // To the other PC and back.
    for(Kind k:{Kind::Monster,Kind::CarBall,Kind::Concert,Kind::Pull}) {
        Arena a,b; a.Start(k,3u); b.Start(k,3u); b.guest=true; double far=0.; int size=0; uint8_t wire[400];
        for(double t=0.;t<60.;t+=dt) { a.Step(dt); b.Step(dt); if(int(t/dt)%8==0) { size=a.Pack(wire,400); Expect(size>0,"fits"); Expect(b.Unpack(wire,size),"understood"); for(int i=0;i<a.rigCount;i++) far=std::max(far,std::hypot(a.rigs[size_t(i)].x-b.rigs[size_t(i)].x,a.rigs[size_t(i)].y-b.rigs[size_t(i)].y)); } a.words.clear(); b.words.clear(); }
        for(int cut=0;cut<size;cut+=5) { Arena c; c.Unpack(wire,cut); }
        std::printf("over the line, evening %d: %d bytes, the same to %.3f m\n",int(k),size,far); Expect(far<.02 && size<200,"the same on both");
    }
    std::printf(failed?"%d FAILED\n":"PASS\n",failed); return failed?1:0;
}
