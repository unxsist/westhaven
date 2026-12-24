// The castle: over the bridge, up the winding stair with nothing but "forward", down again, off the tower by the slide into the moat,
// and out of the water everywhere. The real camera looks along and has to stay calm.
#include "../Source/Eiland/IslandView.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandCastle.inl"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
using namespace island;
using namespace island::sight;
namespace
{
constexpr double Pi=3.14159265358979,Dt=1./120.;
int bad=0;
void Check(bool ok,const char* what) { if(!ok) { ++bad; std::printf("CASTLE FAIL %s\n",what); } }
// The walls that the game itself made round here (Tests/World.txt: the plan of the last dump) stand there too: what hangs in the gate shuts it.
const std::vector<Block>& Made()
{
    static const std::vector<Block> all=[] {
        std::vector<Block> v; std::ifstream in("Tests/World.txt"); std::string line;
        while(std::getline(in,line)) if(!line.empty() && line[0]=='W') {
            std::istringstream l(line.substr(1)); Block b{}; int deck=0,firm=0; double turn=0.;
            l>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck;
            if(l>>turn) b.turn=turn;
            if(l>>firm) b.firm=firm!=0;
            if(b.low<-98.) b.low=-1.e9;
            b.deck=deck!=0;
            if(std::hypot(b.x-CastleX,b.y-CastleY)<140.) v.push_back(b);
        }
        std::printf("CASTLE %d walls of the game stand round it\n",int(v.size()));
        return v;
    }();
    return all;
}
std::unique_ptr<Game> World() { auto g=std::make_unique<Game>(); g->Furnish(CastleInside); for(const Block& b:Made()) if(b.firm) g->walls.push_back(b); g->Settle(); return g; }
void Place(Game& g,int ride,double x,double y,double z,double yaw)
{
    g.SetActiveForTest(Vehicle(ride));
    Pose& p=g.fleet[size_t(ride)]; p=Pose{}; p.x=CastleX+x; p.y=CastleY+y; p.z=CastleZ+z; p.yaw=yaw;
}
struct Walk
{
    Game& g; Chase eye; double t=0.; std::vector<float> turn,kick,close; double was=0.,rate=0.; bool first=true;
    explicit Walk(Game& G):g(G) { eye.yaw=g.Player().yaw; }
    // One step with the keys as given; the camera is measured as it is drawn, sixty times a second.
    void Step(Control c)
    {
        Hand none{};
        if(int(t*120.+.5)%2==0) { eye.Look(g,c,none,Dt*2.); held=c; }
        else c.viewYaw=held.viewYaw;
        g.Step(c,Dt); t+=Dt;
        if(int(t*120.+.5)%2==0) {
            eye.given=held; Scene s; s.aspect=16./9.; s.cut=first;
            const Lens l=eye.Follow(g,s,Dt*2.);
            const double now=Wrap(l.yaw-was)/(Dt*2.);
            if(!first && t>1.) { turn.push_back(float(std::abs(now))); kick.push_back(float(std::abs(now-rate)/(Dt*2.))); close.push_back(float(std::hypot(l.eye.x-g.Player().x,l.eye.y-g.Player().y))); }
            rate=first?0.:now; was=l.yaw; first=false;
        }
    }
    Control held{};
    static double Part(std::vector<float> v,double k) { if(v.empty()) return 0.; std::sort(v.begin(),v.end()); return v[std::min(v.size()-1,size_t(k*double(v.size())))]; }
    void Say(const char* what) { std::printf("  %-26s %5.1f s  camera turns %.2f rad/s (half), %.2f (95%%), %.2f (most); jerk %.1f (99%%); distance %.1f to %.1f m\n",what,t,Part(turn,.5),Part(turn,.95),Part(turn,1.),Part(kick,.99),Part(close,.01),Part(close,.99)); }
};
double X(const Game& g) { return g.Player().x-CastleX; }
double Y(const Game& g) { return g.Player().y-CastleY; }
double Z(const Game& g) { return g.Player().z-CastleZ; }
}
int main()
{
    // ---- Up: from the foot of the stair, holding forward and nothing else, a little askew every time.
    double slowest=0.;
    for(int n=0;n<24;n++) {
        auto g=World();
        Place(*g,Foot,-13.4+(n%5-2)*.35,3.4,.06,Pi*.5+(n%7-3)*.05);
        Walk w(*g);
        Control c; c.go=1.; c.boost=n%3==2;
        double back=0.,low=0.,high=0.;
        while(w.t<40. && Z(*g)<29.98) { w.Step(c); high=std::max(high,Z(*g)); low=std::max(low,high-Z(*g)); if(g->Player().speed<.5 && w.t>1.) back+=Dt; }
        slowest=std::max(slowest,w.t);
        if(n<4 || Z(*g)<29.98) w.Say(c.boost?"up, running":"up, only forward");
        if(Z(*g)<29.98 || low>.3 || back>1.) { std::printf("  walk %d: at %.1f %.1f %.1f, fell back %.2f, stood still %.1f s\n",n,X(*g),Y(*g),Z(*g),low,back); Check(false,"up the tower with only forward"); }
        if(Walk::Part(w.turn,.95)>=1.35) w.Say("restless");
        Check(Walk::Part(w.turn,.95)<1.35,"the camera turns calmly on the way up");
        // On top he walks on: he may not fall off.
        for(int k=0;k<360;k++) { w.Step(c); if(false) std::printf("   %.2f %.2f %.2f r %.2f a %.0f air %d v %.1f\n",X(*g),Y(*g),Z(*g),std::hypot(X(*g)+20.,Y(*g)-16.),std::atan2(Y(*g)-16.,X(*g)+20.)*180./Pi,int(g->airborne),g->Player().speed); }
        if(Z(*g)<=29.9) std::printf("  top %d: at %.2f %.2f %.2f\n",n,X(*g),Y(*g),Z(*g));
        Check(Z(*g)>29.9,"on top he stays on top");
    }
    std::printf("CASTLE up: 24 walks, slowest %.1f s\n",slowest);
    // ---- And down again.
    for(int n=0;n<16;n++) {
        auto g=World();
        const double a=(598.-n%4)*Pi/180.,r=6.6+(n%5-2)*.3;
        Place(*g,Foot,-20.+std::cos(a)*r,16.+std::sin(a)*r,30.,a-Pi*.5+(n%7-3)*.06);
        Walk w(*g);
        Control c; c.go=1.; c.boost=n%3==2;
        while(w.t<40. && Z(*g)>.2) w.Step(c);
        if(n<3) w.Say(c.boost?"down, running":"down, only forward");
        if(Z(*g)>.2) { std::printf("  walk %d: at %.1f %.1f %.1f\n",n,X(*g),Y(*g),Z(*g)); Check(false,"down the tower with only forward"); }
    }
    // ---- Off at the landing: with the key to the side he gets out on the roof of the keep.
    int roofs=0;
    for(int n=0;n<12;n++) {
        auto g=World();
        Place(*g,Foot,-13.4,3.4,.06,Pi*.5);
        Walk w(*g);
        Control c; c.go=1.;
        while(w.t<30. && !(Z(*g)>19.9 && std::hypot(X(*g)+20.,Y(*g)-16.)>5. && Y(*g)>12.6+n*.3)) w.Step(c);
        c.steer=-1.;
        for(int k=0;k<240 && X(*g)<-10.2;k++) w.Step(c);
        roofs+=X(*g)>-10.4 && std::abs(Z(*g)-20.)<.1;
        if(X(*g)<=-10.4) std::printf("  off %d: at %.2f %.2f %.2f, turn %.0f, speed %.1f\n",n,X(*g),Y(*g),Z(*g),std::atan2(Y(*g)-16.,X(*g)+20.)*180./Pi,g->Player().speed);
    }
    std::printf("CASTLE roof: %d of 12 stepped off at the landing\n",roofs);
    Check(roofs>=9,"off the stair at the roof");
    // ---- The slide: from the top into the moat, and out again by just going on.
    {
        auto g=World();
        Place(*g,Foot,-19.,17.,30.,.6);
        Walk w(*g); Control c; c.go=1.;
        double from=0.,ride=0.;
        while(w.t<6. && g->riding<0) w.Step(c);
        Check(g->riding>=0 && g->Sliding(),"onto the slide"); from=w.t;
        while(w.t<40. && g->riding>=0) w.Step(c);
        ride=w.t-from;
        w.Say("the slide");
        std::printf("CASTLE slide: %.1f s, ends at %.1f %.1f %.1f, swimming %d\n",ride,X(*g),Y(*g),Z(*g),int(g->Swimming()));
        for(int k=0;k<60;k++) w.Step(c);
        Check(g->Swimming() || Z(*g)<-.7,"the slide ends in the water");
    }
    // ---- Into the water all round, and out by swimming away from the castle, with nothing but forward.
    double longest=0.; int out=0,all=0,turned=0;
    for(int side=0;side<4;side++) for(int k=-4;k<=4;k++) {
        auto g=World();
        const double u=k*9.,yaw=side*Pi*.5,cx=std::cos(yaw),sx=std::sin(yaw);
        Place(*g,Foot,cx*38.-sx*u,sx*38.+cx*u,.5,yaw);
        g->airborne=true;
        Walk w(*g); Control c; c.go=1.;
        double wet=0.;
        // The foot of the corner towers stands in the moat, with a rim above the water. Whoever has swum against that for twelve seconds turns to and fro, as a child does.
        while(w.t<40.) { if(w.t>12.) w.eye.yaw=Wrap(yaw+1.3*std::sin((w.t-12.)*.7)); w.Step(c); turned+=w.t>12. && w.t<=12.+Dt; wet=std::max(wet,double(g->Swimming())); if(std::max(std::abs(X(*g)),std::abs(Y(*g)))>50.5) break; }
        const bool dry=std::max(std::abs(X(*g)),std::abs(Y(*g)))>50.;
        all++; out+=dry; longest=std::max(longest,w.t);
        if(!dry || (wet<.5 && !(side==3 && k==0))) { std::printf("  side %d at %.0f: %.1f %.1f %.1f after %.1f s, swam %d\n",side,u,X(*g),Y(*g),Z(*g),w.t,int(wet)); Check(dry,"out of the moat"); }
    }
    std::printf("CASTLE moat: %d of %d out, slowest %.1f s, %d had to turn\n",out,all,longest,turned);
    Check(turned==0,"they all get out of the moat straight on");
    // ---- On foot over the bridge, under the portcullis, into the yard: nothing he cannot see may hang there.
    for(int n=0;n<6;n++) {
        auto g=World();
        Place(*g,Foot,(n%3-1)*1.4,-62.,0.,Pi*.5);
        Control c; c.go=1.; c.boost=n>2; c.viewYaw=Pi*.5; double t=0.;
        for(;t<14. && Y(*g)<-22.;t+=Dt) g->Step(c,Dt);
        if(Y(*g)<-22.) std::printf("  on foot %d: stands at %.1f %.1f %.1f\n",n,X(*g),Y(*g),Z(*g));
        Check(Y(*g)>=-22. && Z(*g)>-.2,"on foot in through the gate");
    }
    // ---- A car over the bridge into the yard, and one into the moat.
    for(int n=0;n<8;n++) {
        auto g=World();
        const int ride=n%2?int(Trail):int(Rally);
        if(n<4) Place(*g,ride,(n-1.5)*.7,-70.,0.,Pi*.5); else Place(*g,ride,20.+n*2.,-66.,0.,Pi*.5);
        Control c; double t=0.,deepest=9.;
        for(;t<14.;t+=Dt) { c.go=t<(n<4?6.:4.)?.6:0.; c.brake=n<4 && t>6.5 && g->Player().speed>.3?1.:0.; g->Step(c,Dt); deepest=std::min(deepest,Z(*g)); }
        if(n>=4) for(double e=0.;e<6.;e+=Dt) { Control r; r.brake=1.; g->Step(r,Dt); }
        const double q=std::max(std::abs(X(*g)),std::abs(Y(*g)));
        std::printf("  car %d ends at %.1f %.1f %.1f, lowest %.2f\n",n,X(*g),Y(*g),Z(*g),deepest);
        if(n<4) Check(q<33. && Z(*g)>-.2,"a car drives in over the bridge"); else Check(q>50. && Z(*g)>-.2,"a car does not stay in the moat");
    }
    // ---- On the throne and off again, three times over, with every key that gets him up.
    {
        auto g=World();
        Place(*g,Foot,.4,20.6,1.05,Pi*.4);
        Walk w(*g); Control c; w.Step(c);
        int sat=0;
        for(int n=0;n<4;n++) {
            for(int k=0;k<60;k++) w.Step(c);
            Check(g->nook>=0,"the throne asks to be sat on");
            Control u; u.use=true; g->Step(u,Dt);
            for(int k=0;k<300;k++) w.Step(c);
            sat+=g->throne>2. && std::abs(X(*g))<.05 && std::abs(Y(*g)-22.15)<.05 && std::abs(Wrap(g->Player().yaw+Pi*.5))<.05 && g->framing.hold;
            Control up; if(n==0) up.go=1.; else if(n==1) up.use=true; else if(n==2) up.jump=true; else up.steer=1.;
            for(int k=0;k<(n==1 || n==2?1:12);k++) g->Step(up,Dt);
            for(int k=0;k<120;k++) w.Step(c);
            if(g->throne>0. || Y(*g)>21.6) { std::printf("  up %d: %.2f %.2f, throne %.2f\n",n,X(*g),Y(*g),g->throne); Check(false,"up from the throne"); }
        }
        std::printf("CASTLE throne: sat %d of 4 times\n",sat); Check(sat==4,"on the throne");
    }
    std::printf(bad?"CASTLE FAILED %d\n":"CASTLE PASS\n",bad);
    return bad!=0;
}
