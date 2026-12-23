// The stadium in the whole game: he runs onto the pitch and plays at once, his button kicks and does not make him jump, he scores, a cup
// comes, he may drive over the pitch in anything he has, choose penalties, stand in goal himself, and play with somebody on another PC.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace island;
using voetbal::Phase;

namespace
{
int failed=0;
void Expect(bool good,const std::string& what) { if(!good) { ++failed; std::printf("FAIL %s\n",what.c_str()); } }
constexpr double dt=1./120., UpY=1.5707963267948966;
double Around(double a) { return std::remainder(a,2.*3.14159265358979323846); }
void Ready(Game& g,double x,double y)
{
    g.active=Foot; g.stadion.open=true;
    Pose& p=g.fleet[Foot]; p.x=PitchX+x; p.y=y; p.z=g.Floor(p.x,p.y,50.); p.speed=0.;
}
// Like a child: to the ball, with it to the goal, and there the button.
struct Child
{
    double late=1.; int jumps=0,presses=0;
    void Step(Game& g,int slot=0)
    {
        Stadion& s=g.stadion; voetbal::Match& m=s.match; const Pose& p=g.Player(); Control c;
        const double hx=p.x-PitchX,hy=p.y,dir=s.team?-1.:1.; double tx=m.ball.x,ty=m.ball.y; const bool has=m.ball.holder==voetbal::Men+slot;
        late-=dt;
        if(m.phase==Phase::Cup) { tx=m.cupX; ty=m.cupY; }
        else if(has) { tx=dir*52.; ty=0.; if(late<=0. && std::hypot(tx-hx,hy)<24.) { c.jump=true; late=1.5; ++presses; } }
        else if(m.phase==Phase::Penalties) { tx=41.5; ty=0.; if(std::hypot(tx-hx,hy)<1.3 && late<=0.) { c.jump=true; late=1.; ++presses; } }
        const double want=std::atan2(ty-hy,tx-hx); c.viewYaw=want; c.go=std::hypot(tx-hx,ty-hy)>.3?1.:0.;
        const bool was=g.airborne; g.Step(c,dt); if(c.jump && !was && g.airborne) ++jumps;
    }
};
}

int main()
{
    // Out of the tunnel: the noise swells with every step, never in a jump; in the rooms and beside the stand there is no tunnel.
    { double was=0.,most=0.; for(double y=-60.;y<=-38.;y+=.1) { const double m=Stadion::Mouth(PitchX,y); Expect(m>=was,"the noise only grows on the way out"); most=std::max(most,m-was); was=m; }
      Expect(was==1. && most<.02 && Stadion::Mouth(PitchX,-54.5)==0. && Stadion::Mouth(PitchX+6.,-50.)==0.,"the mouth of the tunnel"); }
    // Nothing at all while it is not there, and nothing from far away.
    { Game g; g.active=Foot; Control c; for(int i=0;i<240;i++) g.Step(c,dt); Expect(!g.stadion.here && g.stadion.match.phase==Phase::Empty,"no stadium, no match"); }
    {
        Game g; g.active=Foot; g.stadion.open=true; Pose& p=g.fleet[Foot]; p.x=PitchX-320.; p.y=0.; p.z=g.Floor(p.x,p.y,50.); Control c;
        for(int i=0;i<240;i++) g.Step(c,dt);
        Expect(!g.stadion.here,"nobody plays when he is far away");
    }
    // He runs on, and has the ball within some seconds; three cups; the button never makes him jump with the ball.
    {
        double first=0.,worst=0.; int cups=0,goals=0,jumps=0; double longest=0.;
        for(int k=0;k<4;k++) {
            Game g; Ready(g,-8.+k*5.,-37.); g.time=20.+k*77.; Child he; double t=0.,had=-1.,without=0.;
            Expect(!g.stadion.plays,"beside the pitch he does not play yet");
            for(;t<700. && g.stadion.cups<1;t+=dt) {
                he.Step(g); if(g.stadion.Has()) { if(had<0.) had=t; without=0.; } else if(g.stadion.match.phase==Phase::Play) without+=dt; longest=std::max(longest,without);
                g.stadion.match.words.clear();
            }
            Expect(g.stadion.plays,"he plays"); Expect(had>=0.,"he had the ball"); first=std::max(first,had); worst=std::max(worst,t); cups+=g.stadion.cups; goals+=g.stadion.goals; jumps+=he.jumps;
            Expect(g.goals>=g.stadion.goals && g.stadion.goals>0,"his goals count on the island as well");
        }
        std::printf("4 matches: %d cups, %d goals of his; the ball after at most %.1f s, a cup after at most %.0f s; at most %.0f s without the ball; %d jumps instead of kicks\n",cups,goals,first,worst,longest,jumps);
        Expect(cups==4,"always a cup"); Expect(first<16.,"the ball comes to him soon"); Expect(worst<520.,"and the cup before he has enough of it"); Expect(jumps==0,"the button kicks, he does not jump");
    }
    // Without the ball the button is a jump, as everywhere.
    {
        Game g; Ready(g,-40.,-30.); Control c; for(int i=0;i<60;i++) g.Step(c,dt);
        bool up=false; g.stadion.match.ball.holder=voetbal::Eleven+3; g.stadion.match.ball.x=30.; c.jump=true; g.Step(c,dt); c.jump=false; for(int i=0;i<20;i++) { g.Step(c,dt); up|=g.airborne; }
        Expect(up,"far from the ball he jumps");
    }
    // Everything on wheels over the pitch, straight at the ball and through the middle: nobody is touched, they come back when it is gone.
    {
        int rides=0,hits=0; double closest=99.,back=0.;
        for(int model=0;model<ModelCount();model++) {
            const Model& type=ModelAt(model); if(type.kind!=Kind::Car) continue;
            ++rides;
            Game g; Ready(g,0.,-20.); Control none; Child he; for(double t=0.;t<9.;t+=dt) he.Step(g);
            g.model[Garage]=model; g.SetActiveForTest(Garage); Pose& p=g.fleet[Garage];
            const double v=std::min(28.,type.drive.top*.85),way=model%2?.3:-2.6; double x=PitchX-std::cos(way)*80.,y=-std::sin(way)*80.;
            for(double t=0.;t<190./v;t+=dt) {
                x+=std::cos(way)*v*dt; y+=std::sin(way)*v*dt; p.x=x; p.y=y; p.z=Ground+.16; p.speed=v; p.yaw=way; g.stadion.Step(g,none,dt);
                for(const voetbal::Man& m:g.stadion.match.men) {
                    const double ox=m.x+PitchX-x,oy=m.y-y,a=ox*std::cos(way)+oy*std::sin(way),s=-ox*std::sin(way)+oy*std::cos(way);
                    if(std::abs(a)<type.length*.5+.2) { closest=std::min(closest,std::abs(s)-type.width*.5); if(std::abs(s)<type.width*.5+.15) ++hits; }
                }
            }
            Expect(g.stadion.match.phase==Phase::Aside,"they stand aside for "+std::to_string(model));
            p.x=PitchX+300.; g.SetActiveForTest(Foot); Pose& f=g.fleet[Foot]; f.x=PitchX+20.; f.y=-44.; f.z=g.Floor(f.x,f.y,50.); double t=0.;
            for(;t<25. && g.stadion.match.phase!=Phase::Play;t+=dt) g.stadion.Step(g,none,dt);
            back=std::max(back,t); if(rides>=14) break;
        }
        std::printf("%d rides over the pitch at speed: %d times into a child, the nearest at %.2f m; they play again after at most %.1f s\n",rides,hits,closest,back);
        Expect(hits==0,"nobody is hit"); Expect(rides>5,"there are rides"); Expect(back<16.,"and they play on");
    }
    // Penalties: always again, nearly always a goal; and he as the keeper.
    for(bool gloves:{false,true}) {
        Game g; Ready(g,gloves?51.:36.,0.); g.stadion.Choose(Stadion::Show::Penalties); g.stadion.keeper=gloves; Child he; Control c; int saves=0,theirs=0;
        for(double t=0.;t<150.;t+=dt) {
            if(!gloves || t<4.) he.Step(g);
            if(gloves && t>=4.) { Pose& p=g.fleet[Foot]; const auto& b=g.stadion.match.ball; c=Control(); c.viewYaw=3.14159; p.x=PitchX+51.6; const double to=b.shot?std::clamp(b.aimY,-2.6,2.6):0.; p.y+=std::clamp(to-p.y,-3.*dt,3.*dt); if(b.shot && b.fly<.35) c.jump=true; g.Step(c,dt); }
            for(const auto& w:g.stadion.match.words) { saves+=w.what==voetbal::Says::Save && w.who==voetbal::Men; theirs+=w.what==voetbal::Says::Goal; }
            g.stadion.match.words.clear();
        }
        std::printf("penalties %s: %d goals, %d kicks of his, %d saves of his\n",gloves?"with the gloves":"at the goal",theirs,g.stadion.Him().kicks,saves);
        if(gloves) Expect(saves>=4,"he saves some of them"); else { Expect(theirs>=8,"goal after goal"); Expect(g.stadion.match.phase==Phase::Penalties || g.stadion.match.phase==Phase::Goal || g.stadion.match.phase==Phase::Cup,"still penalties"); }
    }
    // The cage on the square: he shoots the small ball into the little goal, it counts once, and the ball lies in the middle again.
    {
        Game g; g.active=Foot; g.stadion.open=g.stadion.caged=true; const int ball=g.AddProp(Toy::Football,Stadion::CageX,Stadion::CageY,0.,Keeper::Size); Pose& p=g.fleet[Foot];
        const double G0=Ground; const auto Side=[&](double x,double y,double hx,double hy,double tall) { g.walls.push_back({x,y,hx,hy,G0+tall}); };
        for(double s:{-1.,1.}) { Side(Stadion::CageX,Stadion::CageY+s*5.18,.8,.05,1.3); for(double t:{-1.,1.}) Side(Stadion::CageX+t*1.875,Stadion::CageY+s*4.5,1.125,.06,2.4); }
        p.x=Stadion::CageX; p.y=Stadion::CageY-2.6; p.z=g.Floor(p.x,p.y,50.); p.yaw=UpY; Control none; for(int i=0;i<30;i++) g.Step(none,dt);
        double most=0.; for(double t=0.;t<40.;t+=dt) { Control c; const Prop& toy=g.props[size_t(ball)]; const double side=toy.y>p.y-.2?1.:-1.; const double tx=toy.x,ty=toy.y; c.go=g.stadion.cageWait>0.?0.:1.; c.viewYaw=std::atan2(ty+(side<0.?-1.:0.)-p.y,tx-p.x); g.Step(c,dt); most=std::max(most,std::hypot(toy.x-Stadion::CageX,toy.y-Stadion::CageY)); }
        const Prop& toy=g.props[size_t(ball)]; std::printf("the cage: %d goals in 40 s, the ball at most %.1f m from the middle, now at %.1f, %.1f\n",g.stadion.cageGoals,most,toy.x-Stadion::CageX,toy.y-Stadion::CageY);
        Expect(g.stadion.cageGoals>=2,"goals in the cage");
    }
    // The other evenings, in the game itself: he drives over the ramps, pushes the ball, pulls the sled, sits at the drums.
    {
        using Show=Stadion::Show;
        const auto Evening=[&](Game& g,Show show,double x,double y) { Ready(g,x,y); g.stadion.evenings=255u; Control none; for(int i=0;i<12;i++) g.Step(none,dt); g.stadion.Choose(show); for(double t=0.;t<6.;t+=dt) g.Step(none,dt); Expect(g.stadion.show==show,"another evening"); };
        const auto Climb=[&](Game& g,const char* ride,double x,double y,double yaw) { g.model[Garage]=FindModel(ride); g.present[Garage]=true; g.SetActiveForTest(Garage); Pose& p=g.fleet[Garage]; p=Pose(); p.x=PitchX+x; p.y=y; p.yaw=yaw; p.z=g.Floor(p.x,p.y,Ground+3.); };
        {
            Game g; Evening(g,Show::Monster,-10.,-39.); int jumps=0,crunch=0; double air=0.,high=0.; bool sane=true; double worst=0.;
            for(int k=0;k<4;k++) {
                Climb(g,k%2?"Buggy":"MonsterTruck",-48.,k<2?0.:-19.,0.); double lane=k<2?0.:-19.;
                for(double t=0.;t<7. && g.Player().x<PitchX+44.;t+=dt) {
                    Control c; const Pose& p=g.Player(); c.go=1.; c.viewYaw=p.yaw; c.steer=std::clamp(1.6*(std::atan2(lane-p.y,14.)-p.yaw),-1.,1.); const double was=g.motion.chassis.z; g.Step(c,dt); if(t>.1) worst=std::max(worst,std::abs(g.motion.chassis.z-was)/dt); // the body he sees
                    if(g.airborne) air=std::max(air,g.airTime); high=std::max(high,p.z-Ground-.16); sane&=std::isfinite(p.x) && std::isfinite(p.z) && p.z<Ground+12.;
                    for(const auto& w:g.stadion.arena.words) { jumps+=w.what==avond::Says::Big; crunch+=w.what==avond::Says::Crunch && w.who>=avond::MostRigs; } g.stadion.arena.words.clear();
                }
                std::printf("  ride %d over the lane at y=%.0f: ends at x=%.1f y=%.1f\n",k,lane,g.Player().x-PitchX,g.Player().y);
            }
            std::printf("monster evening: %d jumps, %.2f s in the air, %.1f m high, %d wrecks flat, at most %.1f m/s up or down\n",jumps,air,high,crunch,worst);
            Expect(sane,"numbers that make sense"); Expect(jumps>=2,"he jumps"); Expect(crunch>=4,"he crushes wrecks"); Expect(high>1.8,"high"); Expect(worst<15.,"and leaves the ramp cleanly");
        }
        {
            Game g; Evening(g,Show::CarBall,-20.,-39.); Climb(g,"Buggy",-30.,0.,0.); int cups=0; double t=0.;
            for(;t<600. && g.stadion.cups<1;t+=dt) {
                const Pose& p=g.Player(); const auto& b=g.stadion.arena.ball; Control c; double tx=b.x,ty=b.y; const double x=p.x-PitchX; if(x>b.x-1.) { tx=b.x-9.; ty=b.y+(p.y>b.y?5.:-5.); }
                const double off=std::remainder(std::atan2(ty-p.y,tx-x)-p.yaw,6.283185307); c.viewYaw=p.yaw; c.steer=std::clamp(off*2.,-1.,1.); c.go=p.speed<(std::abs(off)>1.?5.:13.)?1.:0.; if(p.speed>16.) c.brake=.5;
                g.Step(c,dt); g.stadion.arena.words.clear();
            }
            cups=g.stadion.cups; std::printf("car football in the game: %d cup after %.0f s, %d goals\n",cups,t,g.stadion.goals); Expect(cups==1,"a cup");
        }
        {
            Game g; Evening(g,Show::Pull,-20.,-39.); double got=0.; int hooks=0;
            for(int k=0;k<3;k++) {
                Climb(g,"Tractor",-26.5,.4,0.); double t=0.; bool off=false;
                for(;t<60. && !off;t+=dt) { Control c; const Pose& p=g.Player(); c.go=1.; c.viewYaw=p.yaw; c.steer=std::clamp(1.6*(std::atan2(-p.y,14.)-p.yaw),-1.,1.); g.Step(c,dt); for(const auto& w:g.stadion.arena.words) { hooks+=w.what==avond::Says::Hook; if(w.what==avond::Says::Off || w.what==avond::Says::Full) { got=w.hard; off=true; } } g.stadion.arena.words.clear(); }
                std::printf("  pull %d: %.1f m in %.0f s\n",k,got,t); g.SetActiveForTest(Foot); Pose& f=g.fleet[Foot]; f.x=PitchX+10.; f.y=-39.; f.z=g.Floor(f.x,f.y,50.); g.fleet[Garage].x=PitchX+200.; Control none; for(double s=0.;s<20.;s+=dt) g.Step(none,dt);
            }
            Expect(hooks>=3,"the sled hooks on"); Expect(got>=avond::FullPull-1.,"the third is all the way"); Expect(g.stadion.cups>=1,"with a cup");
        }
        {
            Game g; g.spots.push_back({"stadion_drums",PitchX+avond::DrumX+.6,0.,Ground+.16+avond::StageH,3.14,0.}); Evening(g,Show::Concert,45.,-20.);
            // Up over the slope at the side of the stage, and to the stool.
            double t=0.; for(;t<14. && g.nook<0;t+=dt) { const Pose& p=g.Player(); Control c; const double tx=PitchX+(p.y<-11.?40.:avond::DrumX+1.),ty=p.y<-11.?-9.:0.; c.viewYaw=std::atan2(ty-p.y,tx-p.x); c.go=1.; g.Step(c,dt); }
            std::printf("concert: on the stage after %.1f s, %.2f m up\n",t,g.Player().z-Ground-.16); Expect(g.nook>=0,"he can walk to the drums");
            Control e; e.use=true; g.Step(e,dt); Expect(g.stadion.drums,"and sits down");
            int blows=0,which=0; bool moved=false; const double sx=g.Player().x; for(double s=0.;s<12.;s+=dt) { Control c; c.jump=std::fmod(s,.37)<.05; c.go=std::fmod(s,1.1)<.1?1.:0.; g.Step(c,dt); while(g.stadion.arena.Strike(which)) ++blows; moved|=std::abs(g.Player().x-sx)>.8 || g.airborne; }
            std::printf("%d blows in 12 s\n",blows); Expect(blows>25,"he drums"); Expect(!moved,"and stays there"); g.Step(e,dt); Expect(!g.stadion.drums,"and gets up");
            Control c; c.go=1.; c.viewYaw=1.57; for(double s=0.;s<5.;s+=dt) g.Step(c,dt); Expect(g.Player().z<Ground+.4,"and walks off again");
        }
        // Dinosaurs and the ice: the same match.
        for(Show s:{Show::Dinos,Show::Ice}) { Game g; Evening(g,s,-10.,-20.); Child he; for(double t=0.;t<120.;t+=dt) he.Step(g); std::printf("evening %d: %d goals of his in 120 s\n",int(s),g.stadion.goals); Expect(g.stadion.goals>0,"he scores there as well"); }
        // And back to football: the ground is flat again.
        { Game g; Evening(g,Show::Monster,0.,-39.); Expect(g.Floor(PitchX-11.,0.,Ground+5.)>Ground+1.8,"a ramp"); g.stadion.Choose(Show::Match); Control none; for(double t=0.;t<6.;t+=dt) g.Step(none,dt); Expect(g.Floor(PitchX-11.,0.,Ground+5.)<Ground+.3,"gone again"); }
    }
    // Another place on the map, and away and back.
    {
        Game g; Ready(g,-10.,0.); Child he; for(double t=0.;t<40.;t+=dt) he.Step(g);
        g.stadion.cups=3; g.stadion.number=7; g.stadion.team=1; g.Restart();
        Expect(g.stadion.open && g.stadion.cups==3 && g.stadion.number==7 && g.stadion.team==1,"what is his stays his");
        g.active=Foot; Pose& p=g.fleet[Foot]; p.x=PitchX; p.y=300.; Control c; for(int i=0;i<30;i++) g.Step(c,dt); Expect(!g.stadion.here,"gone home");
        p.x=PitchX; p.y=-20.; p.z=g.Floor(p.x,p.y,50.); for(int i=0;i<30;i++) g.Step(c,dt); Expect(g.stadion.here && g.stadion.plays,"and there again");
    }
    // Two PCs: the first plays the match, the second hears of it fifteen times a second and sees the same.
    {
        Game a,b; Ready(a,-6.,-10.); Ready(b,-6.,10.); a.stadion.me=0; b.stadion.me=1; b.stadion.leads=false; a.time=b.time=33.;
        Child one,two; double far=0.,ball=0.,sum=0.; int count=0,apart=0,looks=0,kicks=0; uint8_t wire[600]; int size=0; double tell=0.; int bGoals=0;
        for(double t=0.;t<240.;t+=dt) {
            const auto mirror=[](Game& to,const Game& from,int slot) { auto& f=to.stadion.friends[size_t(slot)]; const Pose& p=from.Player(); f.here=true; f.x=p.x; f.y=p.y; f.z=p.z; f.yaw=p.yaw; f.speed=p.speed; f.team=from.stadion.team; f.keeper=from.stadion.keeper; };
            mirror(a,b,1); mirror(b,a,0);
            one.Step(a,0); two.Step(b,1);
            a.stadion.friends[1].presses=b.stadion.presses; kicks=b.stadion.presses;
            tell-=dt; if(tell<=0.) { tell+=1./15.; size=a.stadion.match.Pack(wire,int(sizeof wire)); Expect(size>0 && size<260,"it fits: "+std::to_string(size)); Expect(b.stadion.match.Unpack(wire,size),"and is understood"); }
            for(const auto& w:b.stadion.match.words) bGoals+=w.what==voetbal::Says::Goal;
            b.stadion.match.words.clear(); a.stadion.match.words.clear();
            if(t>3. && a.stadion.match.phase==b.stadion.match.phase) for(int i=0;i<voetbal::Men;i++) { const auto &m=a.stadion.match.men[size_t(i)],&n=b.stadion.match.men[size_t(i)]; const double d=std::hypot(m.x-n.x,m.y-n.y); far=std::max(far,d); sum+=d; ++count; }
            if(t>3.) { const double d=std::hypot(a.stadion.match.ball.x-b.stadion.match.ball.x,a.stadion.match.ball.y-b.stadion.match.ball.y); ball=std::max(ball,d); ++looks; apart+=d>2.5; }
        }
        std::printf("two PCs, 240 s, %d bytes: a child is at most %.2f m and on average %.2f m elsewhere, the ball %.1f m (more than 2.5 m in %.1f%% of the time); the second kicked %d times, he saw %d goals of %d\n",size,far,sum/std::max(1,count),ball,100.*apart/std::max(1,looks),kicks,bGoals,a.goals);
        Expect(far<2.2,"the same children"); Expect(sum/std::max(1,count)<.4,"close enough"); Expect(kicks>2,"and he kicks too"); Expect(apart<looks/50,"the same ball"); Expect(bGoals>0,"goals are seen there as well"); Expect(b.stadion.goals>0 || a.stadion.goals>0,"somebody scored");
        (void)Around(0.);
    }
    // His dog plays along: now and then it noses a loose ball back to him, and never holds the match up.
    {
        Game g; Ready(g,-6.,-12.); g.time=44.; g.pet.on=true; g.pet.met=true; g.pet.Place(g,PitchX-8.,-13.,Ground+.16,0.); Child he; double off=0.,inside=0.; int runs=0; double fast=0.;
        for(double t=0.;t<300.;t+=dt) { he.Step(g); g.stadion.match.words.clear(); const double d=std::hypot(g.pet.x-g.Player().x,g.pet.y-g.Player().y); off=std::max(off,d); inside+=dt*(d<.3); fast=std::max(fast,g.pet.speed); runs=g.stadion.match.hound.nosed; }
        std::printf("his dog, 300 s: noses the ball back %d times, at most %.0f m from him, %.1f s in him, %.1f m/s, %d goals\n",runs,off,inside,fast,g.stadion.goals);
        Expect(runs>=2 && runs<=15,"the dog plays along"); Expect(g.stadion.goals>2,"and he scores all the same"); Expect(off<45.,"and it stays with him");
    }
    // The same over the line of samen (Game.words): late, with one message in twenty lost, a lever, two sides, and the first one drives off.
    for(bool against:{false,true}) {
        Game g[2]; Ready(g[0],-6.,-10.); Ready(g[1],-6.,10.); g[1].stadion.team=against?1:0; g[0].time=g[1].time=71.;
        struct Letter { double at; int to; bool shows; Topic t; std::string bytes; double sent; }; std::vector<Letter> post; uint32_t luck=77u;
        const auto Dice=[&]() { luck=luck*1664525u+1013904223u; return double(luck>>8&0xffffff)/16777216.; };
        Child child[2]; double leap=0.,apart=0.,sum=0.,late=0.,asked=-1.,silent=0.; int looks=0,goals[2]={},kicks[2]={},answers=0,wasPress=0; double lx=0.,ly=0.; bool once=false; int drummed=0,read[2]={},booms[2]={},claps[2]={};
        const double Ends=against?150.:260.;
        for(double t=0.;t<Ends;t+=dt) {
            for(int i=0;i<2;i++) {
                Words& w=g[i].words; w.on=true; w.me=i?3:1; w.who=uint8_t(i?1u<<1:1u<<3); w.clock=t;
                for(Words::Word& o:w.out) post.push_back({t+.05,1-i,false,o.topic,o.bytes,t}); w.out.clear();
                for(int k=1;k<int(Topic::Count);k++) if(w.fresh>>k&1u) { if(Dice()>.05) post.push_back({t+.02+.05*Dice(),1-i,true,Topic(k),w.shows[size_t(k)],t}); } w.fresh=0;
            }
            for(size_t k=0;k<post.size();) if(post[k].at<=t) { Letter l=post[k]; post.erase(post.begin()+long(k)); Words& w=g[l.to].words; if(l.shows) w.Saw(l.t,l.to?1:3,l.sent,l.bytes); else w.Heard(l.t,l.to?1:3,l.bytes); } else ++k;
            if(!against && t>150. && !once) { once=true; Expect(g[0].stadion.leads && !g[1].stadion.leads,"the lowest number plays the match"); Pose& p=g[0].fleet[Foot]; p.x=PitchX; p.y=420.; }
            if(!once) child[0].Step(g[0],0); else { Control none; g[0].Step(none,dt); }
            const bool had=g[1].stadion.Has(); child[1].Step(g[1],g[1].stadion.me);
            // His own kick must show at once: the ball leaves his feet in the same moment.
            const auto& b=g[1].stadion.match.ball; const Pose& q=g[1].Player();
            if(!g[1].stadion.leads && had && g[1].stadion.presses!=wasPress) { asked=t; ++answers; } wasPress=g[1].stadion.presses;
            if(asked>=0. && std::hypot(b.x+PitchX-q.x,b.y-q.y)>1.4) { late=std::max(late,t-asked); asked=-1.; } if(asked>=0. && t-asked>.6) { ++silent; asked=-1.; }
            if(t>4. && g[1].stadion.match.phase==voetbal::Phase::Play) { leap=std::max(leap,std::hypot(b.x-lx,b.y-ly)); } lx=b.x; ly=b.y;
            if(t>4. && !once && g[0].stadion.match.phase==g[1].stadion.match.phase) { const auto& a=g[0].stadion.match.ball; const double d=std::hypot(a.x-b.x,a.y-b.y); sum+=d; ++looks; apart+=d>2.+.13*std::hypot(a.vx,a.vy); }        // a hard shot is three metres on in the time a message takes
            for(int i=0;i<2;i++) { for(const auto& w:g[i].stadion.match.words) goals[i]+=w.what==voetbal::Says::Goal; g[i].stadion.match.words.clear(); kicks[i]=g[i].stadion.presses; }
            if(against && std::abs(t-100.)<dt*.5) g[1].stadion.Choose(Stadion::Show::Penalties);
            // The second one beats the big drum: both stands hear it and both clap it back.
            if(!against && t>60. && t<62.) { const int k=int((t-60.)/.4); if(k>=drummed && drummed<5) { g[1].stadion.Drum(); ++drummed; } }
            for(int i=0;i<2;i++) { auto& d=g[i].stadion.trom; for(;read[i]<d.said;++read[i]) { const auto& w=d.words[size_t(read[i])%d.words.size()]; booms[i]+=w.what==Trom::Says::Boom; claps[i]+=w.what==Trom::Says::Clap; } }
            if(against && t>108. && t<108.+dt) Expect(g[0].stadion.show==Stadion::Show::Penalties && g[1].stadion.show==Stadion::Show::Penalties,"the lever is there for both");
        }
        std::printf("over the line, %s: goals %d and %d, kicks %d and %d, places %d and %d; the ball on average %.2f m elsewhere (more than the line can help in %.1f%%), at most %.2f m in one step; of %d kicks with the ball %.0f showed nothing, the slowest after %.2f s\n",against?"against each other":"together, the first leaves after 150 s",goals[0],goals[1],kicks[0],kicks[1],g[0].stadion.me,g[1].stadion.me,sum/std::max(1,looks),100.*apart/std::max(1,looks),leap,answers,silent,late);
        Expect(g[0].stadion.me==0 && g[1].stadion.me==1,"everybody his own number"); Expect(goals[1]>0,"goals on both"); Expect(apart<looks*.03,"one ball");
        if(!against) { std::printf("the big drum: %d and %d blows, %d and %d claps\n",booms[0],booms[1],claps[0],claps[1]); Expect(booms[1]==5 && claps[1]==5,"he drums and they answer"); Expect(booms[0]==5 && claps[0]==5,"and on the other side as well"); }
        Expect(leap<2.,"the ball flies and does not vanish"); Expect(late<.12,"his kick shows at once"); Expect(silent<=answers*.1,"and nearly every one");
        if(!against) { Expect(g[1].stadion.leads,"he plays on alone"); Expect(g[1].stadion.match.score[0]+g[1].stadion.match.score[1]+g[1].stadion.cups>0,"with the same score"); }
        // And alone again.
        g[1].words.Alone(); Control c; for(int k=0;k<60;k++) g[1].Step(c,dt); Expect(g[1].stadion.leads && g[1].stadion.me==0 && g[1].stadion.plays,"alone it is all his");
    }
    if(failed) { std::printf("%d FAILED\n",failed); return 1; }
    std::printf("STADION PASS\n");
    return 0;
}
