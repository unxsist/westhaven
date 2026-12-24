// The working places: the plane goes round and comes back, whatever drives keeps to its way and stops for him, he can ride along, and the crane does what he asks.
#include "IslandSim.h"
#include "IslandKade.inl"
#include "IslandSchip.inl"
#include "Vingers.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
using namespace island;
namespace
{
int poor=0;
void Must(bool good,const std::string& what) { if(!good) { ++poor; std::printf("FAIL %s\n",what.c_str()); } }
constexpr double Frame=1./60.;
const char* Name(Werf::Jet::Leg l) { static const char* n[]={"stand","push","out","up","round","down","in"}; return n[int(l)]; }
void Put(Game& g,double x,double y,double z,double yaw=0.) { g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.airborne=false; }
}

int main(int count,char** word)
{
    const auto Want=[&](const char* what) { for(int i=1;i<count;i++) if(!std::strcmp(word[i],what)) return true; return count<2; };
    // ---- On foot over the container ship and up the stack of containers: every floor he sees carries him, the narrow ones too.
    if(Want("aanboord")) {
        struct Goal { double x,y,z; };
        const auto Walk=[&](const char* what,const Inside& place,const std::vector<Goal>& way) {
            Game g; g.Furnish(place); g.Settle(); const Goal& a=way[0]; Put(g,place.x+a.x,place.y+a.y,g.Floor(place.x+a.x,place.y+a.y,place.z+a.z+.5)); int good=0;
            for(size_t k=1;k<way.size();k++) {
                const double x=place.x+way[k].x,y=place.y+way[k].y; bool there=false; double t=0.;
                for(;t<60. && !there;t+=Frame) { const Pose& me=g.fleet[Foot]; Control c; c.go=1.; c.viewYaw=std::atan2(y-me.y,x-me.x); g.Step(c,Frame); there=std::hypot(x-me.x,y-me.y)<.35; }
                const Pose& me=g.fleet[Foot]; const bool high=std::abs(me.z-place.z-way[k].z)<.35;
                Must(there && high,std::string(what)+": on his way to "+std::to_string(way[k].x)+" "+std::to_string(way[k].y)+" at height "+std::to_string(way[k].z)+" he is at "+std::to_string(me.x-place.x)+" "+std::to_string(me.y-place.y)+" "+std::to_string(me.z-place.z));
                if(!there || !high) return; ++good;
            }
            std::printf("PASS %s: %d goals reached on foot\n",what,good);
        };
        Walk("the ship, bow",SchipInside,{{15.,9.,3.09},{13.4,9.,3.09},{10.3,9.,3.6},{9.7,0.,3.6},{9.7,-62.,3.6},{9.7,-71.5,6.2},{0.,-80.,6.2},{0.,-90.5,6.2},{0.,-80.,6.2},{-9.7,-71.5,6.2},{-9.7,-62.,3.6},{-9.7,0.,3.6},{-9.7,60.,3.6}});
        Walk("the ship, up to the bridge and down again",SchipInside,{{15.,9.,3.09},{13.4,9.,3.09},{10.3,9.,3.6},{10.2,60.,3.6},{10.2,77.6,3.6},{10.2,83.9,6.3},{9.16,83.9,6.3},{9.16,77.4,9.},{10.2,77.4,9.},{10.2,83.9,11.7},{9.16,83.9,11.7},{9.16,77.4,14.4},{8.4,76.7,14.4},{6.,76.7,14.4},{0.,77.3,14.4},{-6.,76.7,14.4},{-10.2,76.7,14.4},{-10.2,82.8,14.4},{-10.2,76.7,14.4},{0.,77.3,14.4},{6.,76.7,14.4},{8.4,76.7,14.4},{9.16,77.4,14.4},{9.16,83.9,11.7},{10.2,83.9,11.7},{10.2,77.4,9.},{9.16,77.4,9.},{9.16,83.9,6.3},{10.2,83.9,6.3},{10.2,77.6,3.6},{10.2,60.,3.6},{10.3,9.,3.6},{13.4,9.,3.09}});
        Walk("the ship, hatch and hold",SchipInside,{{15.,9.,3.09},{13.4,9.,3.09},{10.4,9.,3.6},{10.4,13.6,3.6},{7.6,13.6,4.5},{0.,13.6,4.5},{-7.65,3.,4.5},{-7.65,-.9,4.5},{-7.65,-12.3,.2},{0.,-6.,.2}});
        Walk("the stack of containers",KadeInside,{{76.14,126.,0.},{76.14,123.6,0.},{76.14,119.1,2.59},{77.5,118.9,2.59},{77.5,116.6,2.59},{77.5,111.8,5.18},{77.5,104.4,5.18},{77.5,99.6,7.77},{78.2,93.1,7.77},{77.5,99.6,7.77},{77.5,104.4,5.18},{77.5,111.8,5.18},{77.5,116.6,2.59}});
    }
    // ---- The same ways for children who steer with the keys. On 24 December two of six came up to the bridge, and two of six up the stack: past the foot of the steps, in under them, off the side.
    if(Want("vingers")) {
        struct Goal { double x,y,z,close; };
        const auto Kids=[&](const char* what,const Inside& place,const std::vector<Goal>& way,double most) {
            int there=0,falls=0,wet=0; double long_=0.;
            for(int k=0;k<12;k++) {
                Game g; g.Furnish(place); Block quay{PortEdge+100.,PortY,100.,190.,3.09,1.}; quay.deck=true; g.walls.push_back(quay); g.Settle(); Put(g,place.x+way[0].x+.3*std::cos(k*.7),place.y+way[0].y+.3*std::sin(k*.7),g.Floor(place.x+way[0].x,place.y+way[0].y,place.z+way[0].z+.5),k*.52); const Pose& me=g.fleet[Foot];
                Vingers keys; const double dt=k%3?Frame:1./30.; size_t goal=1; double t=0.,since=0.,best=1e9,high=me.z,leg=0.;
                for(;t<most*2.5 && goal<way.size();t+=dt) {
                    const Goal& a=way[goal]; const double x=place.x+a.x,y=place.y+a.y,far=std::hypot(x-me.x,y-me.y); if(far<a.close && std::abs(me.z-place.z-a.z)<.5) { if(t-leg>9.) std::printf("    child %d takes %.0f s to corner %zu\n",k,t-leg,goal); leg=t; ++goal; since=t; best=1e9; continue; }
                    if(far<best-.2) { best=far; since=t; } else if(t-since>3.) { if(goal>1) --goal; since=t; best=1e9; }           // it does not go that way: back to the last corner
                    Control c; c.go=1.; c.viewYaw=std::atan2(y-me.y,x-me.x); keys.Press(g,c,dt); g.Step(c,dt); if(!g.airborne) { if(high-me.z>1.4 && me.z<place.z+way[goal].z-1.4) { ++(high<place.z+3.3 && me.z<0. && way[1].z>3.?wet:falls); std::printf("    child %d falls from %.1f to %.1f %.1f %.1f\n",k,high-place.z,me.x-place.x,me.y-place.y,me.z-place.z); } high=me.z; }
                }
                if(goal==way.size()) ++there; else std::printf("  child %d stops at %.1f %.1f %.1f, on his way to corner %zu\n",k,me.x-place.x,me.y-place.y,me.z-place.z,goal);
                long_=std::max(long_,t);
            }
            std::printf("%s with keys: %d of 12 there, %d falls, %d times off the open quay into the water, %.0f s at most\n",what,there,falls,wet,long_); Must(there==12 && falls<1 && wet<3 && long_<most,std::string(what)+": too hard with keys");
        };
        // From landing to landing, over the way he sees before him: the steps lie side by side.
        Kids("up to the bridge of the ship",SchipInside,{{15.,9.,3.09,1.},{10.,9.,3.6,1.},{10.,68.,3.6,1.5},{10.2,77.2,3.6,.9},{10.2,83.7,6.3,.7},{9.2,83.7,6.3,.6},{9.2,77.5,9.,.7},{10.1,77.5,9.,.6},{10.2,83.7,11.7,.7},{9.2,83.7,11.7,.6},{9.,76.8,14.4,.9},{0.,77.3,14.4,1.}},45.);
        Kids("up the stack of containers",KadeInside,{{76.14,128.,0.,1.},{76.14,124.4,0.,.9},{77.2,119.1,2.59,.8},{77.5,117.,2.59,.8},{77.5,111.4,5.18,.9},{77.5,104.7,5.18,.8},{77.5,99.4,7.77,.9},{78.2,93.1,7.77,1.2}},30.);
        Kids("down from the bridge again",SchipInside,{{9.,76.8,14.4,1.},{9.16,77.6,14.4,.7},{9.2,83.7,11.7,.7},{10.1,83.7,11.7,.6},{10.2,77.5,9.,.7},{9.2,77.5,9.,.6},{9.2,83.7,6.3,.7},{10.1,83.7,6.3,.6},{10.2,77.,3.6,1.},{10.,60.,3.6,2.}},25.);
    }
    // ---- The plane, twice round, with nobody near.
    if(Want("vlucht")) {
        Game g; g.Settle(); Put(g,440.,-45.,3.); g.werf.jet.shift=60.;
        auto& j=g.werf.jet; std::printf("plane: stands %.0f s, pushed %.0f s, away %.0f s; leaves the ground at %.0f, down at %.0f, stops at %.0f m\n",j.standFor,j.pushFor,j.when.round,j.lift,j.touch,j.stop);
        int last=-1; double jump=0.,top=0.,low=1e9,rollMost=0.,turnMost=0.,pitchMost=0.; auto was=j.at; bool first=true; double begun=0.; double wingLow=1e9;
        for(int i=0;i<60*620;i++) {
            g.Step({},Frame); const auto a=j.at;
            if(int(j.leg)!=last) { std::printf("  %6.1f s %-6s at %7.1f %7.1f %6.1f  %4.0f deg  %5.1f m/s  bridge %.1f door %.1f\n",i*Frame,Name(j.leg),a.x,a.y,a.z,a.yaw*57.3,j.v,j.bridge,j.door); last=int(j.leg); begun=i*Frame; }
            if(!first) {
                const double d=std::hypot(a.x-was.x,a.y-was.y); jump=std::max(jump,d); top=std::max(top,a.z); rollMost=std::max(rollMost,std::abs(a.roll)); pitchMost=std::max(pitchMost,std::abs(a.pitch));
                turnMost=std::max(turnMost,std::abs(werf::Turned(a.yaw-was.yaw))/Frame);
                if(d>1.7) std::printf("  LEAP %.2f m at %.1f s (%s) %.1f %.1f -> %.1f %.1f\n",d,i*Frame,Name(j.leg),was.x,was.y,a.x,a.y);
                if(a.z>60.) low=std::min(low,a.z-std::max(0.,Terrain(a.x,a.y)));
                if(j.leg==Werf::Jet::Stand && std::hypot(a.x-Werf::StandX,a.y-Werf::StandY)>.05) Must(false,"it stands beside its place");
            }
            was=a; first=false;
        }
        (void)begun; (void)wingLow;
        std::printf("  highest %.0f m, nearest to the land %.0f m, roll %.0f deg, nose %.0f deg, turns %.0f deg/s, fastest frame %.2f m\n",top,low,rollMost*57.3,pitchMost*57.3,turnMost*57.3,jump);
        Must(jump<1.7,"the plane leaps"); Must(top>120.,"the plane stays low"); Must(low>45.,"the plane comes too near the hills"); Must(turnMost<1.6,"the plane turns on the spot");
    }
    // ---- What drives: no two in the same place, on time, and nobody touched who stands in the way.
    if(Want("wakker")) {            // the harbour wakes up in the first half minute of a game: nobody races along, and it takes no long moment
        Game g; g.Settle(); double fast=0.; for(int k=0;k<70;k++) { for(int i=0;i<30;i++) g.Step({},Frame); for(const werf::Rider& r:g.werf.riders) fast=std::max(fast,std::abs(r.v)); }
        std::printf("the fastest of %zu riders far away: %.1f m/s\n",g.werf.riders.size(),fast); Must(!g.werf.riders.empty() && fast<45.,"a sleeping rider has a speed that no rider has");
    }
    if(Want("rijden")) {
        Game g; g.Settle(); Put(g,440.,-45.,3.);
        double near=99.,late=0.; int a_=-1,b_=-1;
        for(int place=0;place<2;place++) {
            Put(g,place?PortEdge+90.:440.,place?PortY:-46.,3.1);
            for(int i=0;i<60*300;i++) {
                g.Step({},Frame);
                if(i%20) continue;
                for(size_t a=0;a<g.werf.riders.size();a++) { const auto& r=g.werf.riders[a]; const auto p=r.Pose();
                    double off=r.when.S(g.werf.clock+r.phase)-r.s; off-=r.way.Long()*std::round(off/r.way.Long()); if((r.what==werf::What::Train || r.what==werf::What::Tank)==(place==0)) late=std::max(late,std::abs(off));
                    for(size_t b=a+1;b<g.werf.riders.size();b++) for(int w=0;w<=r.wagons;w++) {
                        const auto q=g.werf.riders[b].Pose(),pw=r.Pose(w); const double d=std::hypot(pw.x-q.x,pw.y-q.y); if(d<near) { near=d; a_=int(a); b_=int(b); } }
                    (void)p; }
            }
        }
        std::printf("drivers: nearest pair %d and %d at %.1f m, never more than %.1f m behind the clock\n",a_,b_,near,late);
        for(const auto& r:g.werf.riders) std::printf("  kind %d: way %.0f m, round %.0f s\n",int(r.what),r.way.Long(),r.when.round);
        Must(near>3.2,"two of them drive through each other");
    }
    // ---- He stands on the way of every one of them: it stops before him, waits, and goes on when he is gone.
    if(Want("stoppen")) {
        int which=0;
        for(size_t k=0;;k++) {
            Game g; g.Settle(); if(k>=g.werf.riders.size()) break;
            auto& r=g.werf.riders[k]; Put(g,r.Pose().x,r.Pose().y+30.,3.1); for(int i=0;i<60;i++) g.Step({},Frame);
            const double ahead=r.s+26.; const auto spot=r.way.On(ahead); Put(g,spot.x,spot.y,3.1); double least=99.; double held=0.;
            for(int i=0;i<60*70;i++) { g.Step({},Frame); const Pose& h=g.fleet[Foot]; const auto p=r.Pose(); const double c=std::cos(p.yaw),s=std::sin(p.yaw),x=(h.x-p.x)*c+(h.y-p.y)*s-werf::Of(r.what).front,y=std::abs((h.y-p.y)*c-(h.x-p.x)*s); if(y<werf::Of(r.what).half && x>-1.) least=std::min(least,x); if(r.v<.05) held+=Frame; if(std::hypot(h.x-spot.x,h.y-spot.y)>.6) { Must(false,"he was pushed by rider "+std::to_string(k)); break; } }
            const double at=r.s; Put(g,spot.x+60.,spot.y+60.,3.1); for(int i=0;i<60*45;i++) g.Step({},Frame); double gone=r.s-at; gone-=r.way.Long()*std::floor(gone/r.way.Long());
            std::printf("  rider %zu: stops %.1f m before him, held %.0f s, went on %.0f m\n",k,least,held,gone); Must(least>.3 && held>30.,"rider "+std::to_string(k)+" does not stop well"); Must(gone>1.,"rider "+std::to_string(k)+" does not go on"); ++which;
        }
        Must(which>8,"there are too few of them");
    }
    // ---- He stands on the floor of the last cart and goes along; and on the box that hangs in the crane.
    if(Want("mee")) {
        Game g; g.Settle(); auto& r=g.werf.riders[0]; Put(g,440.,-45.,3.1);
        for(int i=0;i<60*200 && !(r.v>1. && std::abs(r.Pose(3).y+41.4)<1.);i++) g.Step({},Frame);
        const auto w=r.Pose(3); Put(g,w.x,w.y,w.z+.575); double far=0.,slip=0.; const Pose from=g.fleet[Foot];
        for(int i=0;i<60*14;i++) { g.Step({},Frame); const Pose& h=g.fleet[Foot]; const auto q=r.Pose(3); slip=std::max(slip,std::hypot(h.x-q.x,h.y-q.y)); far=std::hypot(h.x-from.x,h.y-from.y); }
        std::printf("on the cart: %.0f m along, %.2f m from where he stood on it\n",far,slip); Must(far>8. && slip<.4,"the cart does not take him along");
    }
    // ---- In the plane: he sits down, it leaves, he looks out, flies in front, jumps; and the next time he stays until it stands again.
    if(Want("mee")) for(int stay=0;stay<2;stay++) {
        Game g; g.Settle(); auto& f=g.werf; Put(g,761.,60.,3.1); f.jet.shift=20.; for(int i=0;i<60*10;i++) g.Step({},Frame);
        Put(g,Werf::StandX-.2,Werf::StandY-6.,3.012+Werf::CabinFloor); for(int i=0;i<30;i++) g.Step({},Frame);
        const Pose in=g.fleet[Foot]; Must(std::abs(in.z-5.41)<.1,"he does not stand on the floor of the cabin but at "+std::to_string(in.z));
        Must(f.Near(g)==Werf::Offer::Board,"he is not asked to sit down"); Control e; e.use=true; g.Step(e,Frame); Must(f.Busy(),"he does not sit");
        double t=0.; bool up=false; double top=0.;
        for(;t<330.;t+=Frame) { Control c; if(t>70. && t<90.) { c.go=1.; c.steer=t<80.?1.:-1.; } if(t>84. && t<84.02) c.jump=true; g.Step(c,Frame); top=std::max(top,f.jet.at.z); up|=f.jet.at.z>60.; if(!stay && t>95.) break; if(up && f.Near(g)==Werf::Offer::Off) break; }
        std::printf("in the plane: %.0f s, highest %.0f m, in front %d\n",t,top,int(f.on==Werf::Cockpit)); Must(up,"it does not leave with him"); g.Step(e,Frame);
        if(stay) { for(int i=0;i<60;i++) g.Step({},Frame); Must(!f.Busy() && std::abs(g.fleet[Foot].z-5.41)<.1 && !g.airborne,"he does not get out at the stand"); }
        else { Must(!f.Busy() && g.airborne && g.skydive,"he does not jump"); for(int i=0;i<60*200 && g.airborne;i++) { Control c; if(i==120) c.use=true; g.Step(c,Frame); } Must(!g.airborne,"he does not come down"); }
    }
    // ---- He plays on the runway when it wants to land: it goes round again, and lands when he is gone.
    if(Want("baan")) {
        Game g; g.Settle(); auto& j=g.werf.jet; Put(g,470.,0.,3.1); int rounds=0; bool low=true; double under=99.; auto was=j.at; double jump=0.; bool was_=false;
        for(int i=0;i<60*760;i++) { g.Step({},Frame); if(i*Frame>420.) { if(g.fleet[Foot].y<30.) Put(g,470.,40.,3.1); } else if(std::hypot(g.fleet[Foot].x-470.,g.fleet[Foot].y)>1.) Put(g,470.,0.,3.1);
            const bool over=j.over>0.; if(over && !was_) ++rounds; was_=over; if(over) under=std::min(under,j.at.z); if(i>5) { const double d=std::hypot(j.at.x-was.x,j.at.y-was.y); if(d>1.8) std::printf("  LEAP %.1f m at %.1f s leg %s %.0f,%.0f -> %.0f,%.0f\n",d,i*Frame,Name(j.leg),was.x,was.y,j.at.x,j.at.y); jump=std::max(jump,d); } was=j.at; if(j.leg==Werf::Jet::Stand && i*Frame>430.) low=false; }
        std::printf("on the runway: went round %d times, %.0f m over him, stood again: %d, fastest frame %.2f\n",rounds,under,int(!low),jump); Must(rounds>=1 && under>14. && !low,"it does not go round well"); Must(jump<1.8,"it leaps");
    }
    // ---- The crane in his hands: take a box, put it on another one, put one in the water, lift him.
    if(Want("kraan")) {
        Game g; g.Settle(); auto& f=g.werf; Put(g,PortEdge+Werf::CraneDoorX,PortY+46.+Werf::CraneDoorY,3.1); for(int i=0;i<60;i++) g.Step({},Frame);
        Must(f.Near(g)==Werf::Offer::Crane,"no crane for him"); Control e; e.use=true; g.Step(e,Frame); Must(f.on==Werf::Crane,"he does not sit in the crane");
        const auto To=[&](double x,double y) { for(int i=0;i<60*40;i++) { const double dx=PortEdge-f.hoist.out-x,dy=PortY+46.+f.hoist.along-y; if(std::abs(dx)<.12 && std::abs(dy)<.12 && std::abs(f.hoist.vo)+std::abs(f.hoist.va)<.1) return true; Control c; c.go=std::clamp(dx*.5-f.hoist.vo*.15,-1.,1.); if(c.go<0.) { c.brake=-c.go; c.go=0.; } c.steer=std::clamp(dy*.5+f.hoist.va*.15,-1.,1.); g.Step(c,Frame); } return false; };
        const auto Press=[&] { Control c; c.jump=true; g.Step(c,Frame); int i=0; for(;i<60*30 && f.hoist.work;i++) g.Step({},Frame); return i*Frame; };
        const auto b=f.boxes[2]; Must(To(b.x,b.y),"the crane does not reach the box"); const double took=Press(); Must(f.hoist.holds==2,"it takes nothing: "+std::to_string(f.hoist.holds)); Must(To(PortEdge-13.,PortY+30.),"it does not reach the ship"); Press(); for(int i=0;i<120;i++) g.Step({},Frame); Must(std::abs(f.boxes[2].z-Werf::ShipDeck)<.1,"the box does not lie on the hatch: "+std::to_string(f.boxes[2].z)); Must(f.hoist.holds<0,"it does not let go"); Press(); Must(f.hoist.holds==2,"it does not take it from the ship"); Must(To(PortEdge-33.,PortY+30.),"it does not reach the water"); Press(); for(int i=0;i<120;i++) g.Step({},Frame);
        std::printf("crane: took a box in %.1f s; in the water it lies at %.2f m\n",took,f.boxes[2].z); Must(f.hoist.holds<0 && f.boxes[2].z<-1. && f.boxes[2].z>-2.2,"the box does not float");
        const auto d=f.boxes[1]; Must(To(d.x,d.y),"no way to the second"); const int over_=[&] { int best=1; for(int i=0;i<7;i++) if(std::hypot(f.boxes[size_t(i)].x-d.x,f.boxes[size_t(i)].y-d.y)<1. && f.boxes[size_t(i)].z>f.boxes[size_t(best)].z) best=i; return best; }(); Press(); Must(f.hoist.holds==over_,"it does not take the highest");
        // On the edge of the quay and above its own feet it finds a place by itself.
        for(double x:{.2,3.4,17.4}) { Must(f.hoist.holds>=0,"nothing in it"); const int k=f.hoist.holds; Must(To(PortEdge+x,PortY+58.),"no way there"); Press(); for(int i=0;i<200;i++) g.Step({},Frame); const auto& q=f.boxes[size_t(k)]; std::printf("let go above %.1f: it stands at %.1f, %.2f high\n",x,q.x-PortEdge,q.z); Must(!q.held && std::abs(f.Beside(q.x-PortEdge)-(q.x-PortEdge))<.4,"a box on the edge or on a foot"); To(q.x,q.y); Press(); }
        Must(To(PortEdge+25.5,PortY+34.),"not back"); Press();
        // Somebody stands on top: he goes up with it.
        g.Step(e,Frame); for(int i=0;i<60;i++) g.Step({},Frame); Must(!f.Busy(),"he cannot leave the crane");
    }
    // ---- With two: one works the crane, the other stands on the box in it (each on his own PC, a tenth of a second apart) and rides it like a lift.
    if(Want("getwee")) {
        auto one=std::make_unique<Game>(),two=std::make_unique<Game>(); one->Settle(); two->Settle(); auto &f=one->werf,&w=two->werf; std::vector<std::pair<double,Werf::Note>> post; double clock=0.;
        const auto box=w.boxes[2]; Put(*one,PortEdge+Werf::CraneDoorX,PortY+46.+Werf::CraneDoorY,3.1); Put(*two,box.x,box.y+1.5,box.z+2.62);
        double step=0.,shock=0.,bump=0.,off=0.,top=0.; Pose was=two->fleet[Foot]; double vx=0.,vy=0.,vz=0.; bool count_=false; int hums=0,heard_=0;
        const auto Both=[&](const Control& c) {
            clock+=Frame; f.others={{two->fleet[Foot].x,two->fleet[Foot].y,two->fleet[Foot].z}}; w.others={{one->fleet[Foot].x,one->fleet[Foot].y,one->fleet[Foot].z}}; one->Step(c,Frame); for(const auto& n:f.told) post.push_back({clock+.09,n}); f.told.clear(); w.told.clear();
            while(!post.empty() && post.front().first<=clock) { w.Hear(post.front().second); post.erase(post.begin()); }
            two->Step({},Frame); const Pose& h=two->fleet[Foot]; const double x=h.x-was.x,y=h.y-was.y,z=h.z-was.z; for(;heard_<int(w.events);++heard_) if(w.ring[size_t(heard_&31)].what==Werf::Say::Cheer) ++hums;
            if(count_) { step=std::max(step,std::hypot(x,y,z)); const double jolt=std::hypot(x-vx,y-vy,z-vz); (w.hoist.holds==2?shock:bump)=std::max(w.hoist.holds==2?shock:bump,jolt);  top=std::max(top,h.z); const auto& b=w.boxes[2]; if(w.hoist.holds==2) off=std::max(off,std::hypot(h.x-b.x,h.y-b.y-1.5,h.z-b.z-2.6)); } vx=x; vy=y; vz=z; was=h; };
        for(int i=0;i<60;i++) Both({});
        Control e; e.use=true; Both(e); Must(f.on==Werf::Crane,"he does not sit in the crane"); count_=true;
        const auto To=[&](double x,double y) { for(int i=0;i<60*40;i++) { const double dx=PortEdge-f.hoist.out-x,dy=PortY+46.+f.hoist.along-y; if(std::abs(dx)<.12 && std::abs(dy)<.12 && std::abs(f.hoist.vo)+std::abs(f.hoist.va)<.1) return true; Control c; c.go=std::clamp(dx*.5-f.hoist.vo*.15,-1.,1.); if(c.go<0.) { c.brake=-c.go; c.go=0.; } c.steer=std::clamp(dy*.5+f.hoist.va*.15,-1.,1.); Both(c); } return false; };
        const auto Press=[&] { Control c; c.jump=true; Both(c); for(int i=0;i<60*30 && f.hoist.work;i++) Both({}); };
        Must(To(box.x,box.y),"the crane does not reach the box"); Press(); Must(f.hoist.holds==2,"it does not take his box but "+std::to_string(f.hoist.holds)); Must(To(PortEdge-13.,PortY+30.),"not to the ship"); const Pose up=two->fleet[Foot]; Press(); for(int i=0;i<90;i++) Both({});
        const Pose& h=two->fleet[Foot]; std::printf("on the box: %.1f m up, over the ship at %.1f; down at %.1f %.1f %.1f (box %.2f); most a frame %.3f m, most jolt %.3f m (%.3f when it is put down), at most %.2f m from his place on it; hums %d\n",top,up.z,h.x-PortEdge,h.y-PortY,h.z,w.boxes[2].z,step,shock,bump,off,hums);
        Must(top>18.,"he does not go up"); Must(std::abs(h.z-w.boxes[2].z-2.6)<.2 && std::abs(h.x-w.boxes[2].x)<1.4,"he does not stand on it any more"); Must(step<.30,"it goes too fast for him"); Must(shock<.05 && bump<.08,"it jolts"); Must(off<.8,"he slides about on it"); Must(std::hypot(w.boxes[2].x-f.boxes[2].x,w.boxes[2].y-f.boxes[2].y,w.boxes[2].z-f.boxes[2].z)<.5,"the box is somewhere else with the other");
    }
    // ---- The carrier on high legs: its box never jumps.
    if(Want("dozen")) {
        Game g; g.Settle(); Put(g,PortEdge+90.,PortY,3.1); auto& f=g.werf; for(int i=0;i<60;i++) g.Step({},Frame);
        std::vector<werf::At> was(f.riders.size()); std::vector<int> moved(f.riders.size(),0); double jump=0.; bool begun=false,held=false; int shows=0,seen=-1;
        for(int i=0;i<60*420;i++) {
            g.Step({},Frame);
            for(size_t k=0;k<f.riders.size();k++) if(f.riders[k].what==werf::What::Straddle) { werf::At b; const bool has=f.Carries(f.riders[k],b); if(begun) { const double d=std::hypot(std::hypot(b.x-was[k].x,b.y-was[k].y),b.z-was[k].z); if(d>jump) { jump=d; } if(has) moved[k]+=1; } was[k]=b; held|=has; }
            begun=true; if(f.inside!=seen) { seen=f.inside; if(seen>=0) ++shows; }
        }
        std::printf("carriers: largest step of a box %.2f m, carried %d and %d pictures; the great scanner showed %d things\n",jump,moved[f.riders.size()-4],moved[f.riders.size()-3],shows);
        Must(jump<.4,"a box jumps"); Must(held,"nothing is carried"); Must(shows>6,"the scanner shows nothing");
    }
    std::printf(poor?"%d THINGS WRONG\n":"ALL GOOD\n",poor); return poor?1:0;
}
