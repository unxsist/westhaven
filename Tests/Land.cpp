#include <cstring>
// The new land: caves, tunnels, lakes that lie high, the rope bridge. Can he get in and out everywhere, and does nothing swallow him?
#include "IslandSim.h"
#include "IslandAtlas.h"
#include "IslandHavens.h"
#include "IslandShape.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace island;
#define CHECK(ok,...) do { if(!(ok)) { std::printf("FAIL  " __VA_ARGS__); std::printf("\n"); std::exit(1); } } while(0)
namespace {
double Turn(double from,double to) { return std::remainder(to-from,2.*3.14159265358979); }
std::unique_ptr<Game> World(double x,double y,double z,double yaw,int who=Foot)
{
    auto g=std::make_unique<Game>(); g->SetActiveForTest(Vehicle(who)); Pose p; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g->fleet[size_t(g->active)]=p; return g;
}
// Walks towards a place with the stick, as he does: true when he gets there.
bool Walk(Game& g,double x,double y,double near,double seconds,double* highest=nullptr)
{
    for(int k=0;k<int(seconds*60);k++) {
        const Pose& p=g.Player(); if(std::hypot(x-p.x,y-p.y)<near) return true;
        Control c; c.viewYaw=std::atan2(y-p.y,x-p.x); c.go=1.; c.boost=true; g.Step(c,1./60.); if(highest) *highest=std::max(*highest,g.Player().z);
    }
    return false;
}
void Cave()
{
    for(const auto& h:shape::Halls()) if(h.cave && !std::strcmp(h.name,"grot")) {      // the halls of the volcano and of the treasure have a train, doors and a floor of their own: Tests/Tocht walks there beside the rails
        const auto& l=h.line; const Waypoint in=l.front(),deep=l[l.size()-4];
        // From in front of its mouth. A river runs through one of them: that takes him along, in at the one end and out at the other.
        const double ux=in.x-l[4].x,uy=in.y-l[4].y,ul=std::hypot(ux,uy),sx=in.x+ux/ul*12.,sy=in.y+uy/ul*12.; const bool through=shape::Stream(in.x,in.y)<1.; shape::Flow flow{}; if(through) shape::Current(sx,sy,flow);
        auto g=World(sx,sy,through?flow.z-.6:Surface(sx,sy),std::atan2(-uy,-ux)); if(through) g->airborne=true;
        double high=0.;
        size_t n=0; for(;n+6<l.size();n+=5) { const bool there=Walk(*g,l[n].x,l[n].y,2.5,25.,&high); const Pose& p=g->Player(); CHECK(there,"cave: he does not get to %.0f,%.0f but stays at %.1f,%.1f,%.1f",l[n].x,l[n].y,p.x,p.y,p.z); }
        CHECK(high<in.z+9.,"cave: he walks inside, not over the hill (%.1f)",high);
        CHECK(InTunnel(g->Player().x,g->Player().y,g->Player().z+1.),"cave: he is inside");
        bool swam=through;
        for(const Basin& b:shape::Tarns()) if(std::hypot(b.x-deep.x,b.y-deep.y)<60.) { for(int k=0;k<60*14 && !swam;k++) { Control c; const Pose& p=g->Player(); c.viewYaw=std::atan2(b.y-p.y,b.x-p.x); c.go=1.; g->Step(c,1./60.); swam|=g->swim; } }
        CHECK(swam,"cave: he swims in the lake");
        // Out of it again on every side, and never through the rock.
        for(int way=0;way<16;way++) {
            Game t=*g; double z=0.; const double a=way*.3927;
            for(int k=0;k<60*22;k++) { Control c; c.viewYaw=a; c.go=1.; c.boost=true; t.Step(c,1./60.); z=std::max(z,t.Player().z); }
            const Pose& p=t.Player(); CHECK((through || z<in.z+12.) && !(p.z<Terrain(p.x,p.y)-3. && !InTunnel(p.x,p.y,p.z+1.)),"cave: heading %.1f he ends in the rock at %.1f,%.1f,%.1f",a,p.x,p.y,p.z);
            bool out=false; if(through) for(size_t n2=8;n2<l.size();n2+=4) out=Walk(t,l[n2].x,l[n2].y,4.,40.) || std::hypot(t.Player().x-in.x,t.Player().y-in.y)>std::hypot(l[n2].x-in.x,l[n2].y-in.y); else for(int n2=int(l.size())-8;n2>=0;n2-=4) out=Walk(t,l[size_t(n2)].x,l[size_t(n2)].y,3.,30.);
            CHECK(out,"cave: from the side %.1f he finds the way out, but stops at %.1f,%.1f,%.1f",a,t.Player().x,t.Player().y,t.Player().z);
        }
        std::printf("PASS  land: into the cave, a swim in its lake, and out again from every side\n");
    }
}
void Tunnels()
{
    int count=0;
    for(const RoadSpan& s:RoadSpans()) if(s.look==2) {
        const CountryRoad& w=CountryRoads()[size_t(s.way)];
        for(double hand:{1.,-1.}) for(double pace:{9.,22.,38.}) for(double side:{0.,3.}) {
            double yaw=0.; const double from=hand>0.?std::max(2.,s.from-70.):std::min(RoadLength(w)-2.,s.to+70.),to=hand>0.?std::min(RoadLength(w)-6.,s.to+40.):std::max(6.,s.from-40.); double at=from; const Waypoint a=RoadAt(w,at,&yaw); if(hand<0.) yaw+=3.14159265;
            auto g=World(a.x-std::sin(yaw)*side,a.y+std::cos(yaw)*side,a.z+.1,yaw,Rally); double off=0.;
            for(int k=0;k<int(60.*(30.+1.5*std::abs(to-from)/pace)) && (to-at)*hand>0.;k++) {      // the longest is eight hundred metres
                const Pose& p=g->Player(); double away,z,along; int which; if(!RoadNear(p.x,p.y,40.,away,z,which,along)) break; if(which==s.way) at=along;
                double ty; const Waypoint q=RoadAt(w,at+hand*(8.+std::abs(p.speed)*.55),&ty); if(hand<0.) ty+=3.14159265; const double tx=q.x-std::sin(ty)*side,tq=q.y+std::cos(ty)*side;
                Control c; c.steer=std::clamp(Turn(p.yaw,std::atan2(tq-p.y,tx-p.x))*2.4,-1.,1.); const double err=std::abs(Turn(p.yaw,std::atan2(tq-p.y,tx-p.x))); c.go=p.speed<pace && (err<.2 || p.speed<8.)?1.:0.; c.brake=err>.12 && p.speed>17.?1.:0.; g->Step(c,1./60.);
                const Pose& n=g->Player(); off=std::max(off,std::abs(n.z-RoadAt(w,at).z)); if(off>3. && off<900.) { std::printf("   %s hand %.0f pace %.0f side %.0f at %.0f of %.0f..%.0f: from %.1f,%.1f,%.1f v %.1f to %.1f,%.1f,%.1f road %.1f away %.1f\n",s.name,hand,pace,side,at,s.from,s.to,p.x,p.y,p.z,p.speed,n.x,n.y,n.z,z,away); break; }
            }
            const Pose& p=g->Player();
            CHECK((to-at)*hand<=0.,"%s: at %.0f m/s he stops at %.1f,%.1f,%.1f, %.0f m before the end",s.name,pace,p.x,p.y,p.z,(to-at)*hand);
            CHECK(off<2.2,"%s: he drives on the road, not %.1f m away from it",s.name,off); count++;
        }
        // Beside the road is a wall, and the hill lies over it whole.
        for(double at=s.from+30.;at<s.to-30.;at+=9.) { double yaw; const Waypoint q=RoadAt(w,at,&yaw); for(double e:{-1.,1.}) { auto g=World(q.x,q.y,q.z,yaw+e*1.5708); for(int k=0;k<60*4;k++) { Control c; c.viewYaw=yaw+e*1.5708; c.go=1.; c.boost=true; g->Step(c,1./60.); } const Pose& p=g->Player();
            CHECK(std::abs(p.z-q.z)<2.5 && InTunnel(p.x,p.y,p.z+1.),"%s: at %.0f he walks through the wall to %.1f,%.1f,%.1f",s.name,at,p.x,p.y,p.z); } }
        double cover=1.e9; for(double at=s.from+22.;at<s.to-22.;at+=3.) { double yaw,top; const Waypoint q=RoadAt(w,at,&yaw); for(double e:{-6.,0.,6.}) { const double x=q.x-std::sin(yaw)*e,y=q.y+std::cos(yaw)*e; if(shape::Vault(x,y,top)) cover=std::min(cover,Terrain(x,y)-top); } }
        CHECK(cover>1.,"%s: the hill over it is whole (%.1f m)",s.name,cover);
        std::printf("      %s: %.0f m, %.0f m of rock over it at least\n",s.name,s.to-s.from,cover);
    }
    std::printf("PASS  land: %d drives through the tunnels of the roads, both ways, slow and fast, in the middle and in his lane\n",count);
}
void Tarns()
{
    int swims=0,rides=0;
    for(const Basin& b:shape::Tarns()) {
        double z; if(shape::Vault(b.x,b.y,z)) continue;
        if(shape::Stream(b.x,b.y)<1.6) continue;      // a pond in a river: the current takes him along (Tests/Rivers)
        for(int way=0;way<16;way++) {
            const double a=way*.3927,r=b.halfX+14.; const double x=b.x+std::cos(a)*r,y=b.y+std::sin(a)*r;
            auto g=World(x,y,Surface(x,y),a+3.1416); bool swam=false; double low=1.e9,sunk=0.;   // beside a bowl on a hillside the land itself lies lower: there he stands on it
            for(int k=0;k<60*45 && (g->Player().x-b.x)*std::cos(a)+(g->Player().y-b.y)*std::sin(a)>-b.halfX-(g->swim?26.:5.);k++) { const Pose& p=g->Player(); Control c; c.viewYaw=a+3.1416; c.go=1.; c.boost=true; swam|=g->swim; if(std::hypot(p.x-b.x,p.y-b.y)<b.halfX) low=std::min(low,p.z); sunk=std::max(sunk,Terrain(p.x,p.y)-p.z); g->Step(c,1./60.); }
            const Pose& p=g->Player(); swims+=swam; const bool wade=b.depth<1.75;
            CHECK(std::hypot(p.x-b.x,p.y-b.y)>b.halfX+4. && !g->swim && std::abs(Turn(std::atan2(p.y-b.y,p.x-b.x),a+3.1416))<1.2,"lake at %.0f,%.0f: he walks in at %.1f and does not come out at the other side: %.1f,%.1f,%.1f swim %d",b.x,b.y,a,p.x,p.y,p.z,int(g->swim));
            CHECK(swam || wade,"lake at %.0f,%.0f: he swims",b.x,b.y); CHECK(low>b.level-b.depth-1.5,"lake at %.0f,%.0f: %.1f under it",b.x,b.y,b.level-low); CHECK(sunk<.6,"lake at %.0f,%.0f: he sinks %.1f into the ground",b.x,b.y,sunk);
            // A ride that goes in stands on the edge again.
            auto c1=World(x,y,Surface(x,y)+.1,a+3.1416,Rally); for(int k=0;k<60*12;k++) { Control c; c.go=1.; c1->Step(c,1./60.); } const Pose& q=c1->Player();
            CHECK((q.z>b.level-1.2 || std::hypot(q.x-b.x,q.y-b.y)>b.halfX+3.) && q.z>Terrain(q.x,q.y)-.6,"lake: his car lies at %.1f,%.1f,%.1f",q.x,q.y,q.z); rides++;
        }
    }
    std::printf("PASS  land: %d swims through the high lakes from side to side, %d cars that drove into them stand on dry land\n",swims,rides);
}
void Rope()
{
    for(const RoadSpan& s:RoadSpans()) if(s.look==3) {
        const CountryRoad& w=CountryRoads()[size_t(s.way)];
        for(double hand:{1.,-1.}) {
            double low=1.e9,at=hand>0.?1.:RoadLength(w)-1.; const Waypoint a=RoadAt(w,at); auto g=World(a.x,a.y,a.z,0.);
            for(at+=hand*6.;at>0. && at<RoadLength(w);at+=hand*6.) { const Waypoint q=RoadAt(w,at); const bool there=Walk(*g,q.x,q.y,1.2,12.); const Pose& p=g->Player(); CHECK(there && std::abs(p.z-Surface(p.x,p.y))<1.,"footpath: stuck at %.1f,%.1f,%.1f, %.0f m along",p.x,p.y,p.z,at); if(at>s.from && at<s.to) low=std::min(low,p.z-Terrain(p.x,p.y)); }
            (void)low;
        }
        double deep=0.; for(double at=s.from;at<s.to;at+=2.) { const Waypoint q=RoadAt(w,at); deep=std::max(deep,q.z-Terrain(q.x,q.y)); }
        std::printf("PASS  land: the footpath of %.0f m both ways, over the rope bridge of %.0f m, %.0f m over the river\n",RoadLength(w),s.to-s.from,deep);
    }
}
// Over the sandbar to the volcano and back: on foot, and with a car through both shallow places.
void Sandbar()
{
    const auto& line=shape::Bar(); const int n=int(line.size()); if(n<2) { std::printf("      land: no sandbar\n"); return; }
    for(int who:{int(Foot),int(Rally)}) for(int way=0;way<2;way++) {
        struct P { double v[2]; double operator[](int k) const { return v[k]; } }; const auto at=[&](int i) { const Waypoint& w=line[size_t(way?n-1-i:i)]; return P{{w.x,w.y}}; };
        auto g=World(at(0)[0],at(0)[1],Surface(at(0)[0],at(0)[1]),std::atan2(at(1)[1]-at(0)[1],at(1)[0]-at(0)[0]),who); double low=9.; int wet=0;
        for(int i=1;i<n;i++) {
            bool there=false;
            for(int k=0;k<60*25 && !there;k++) {
                const Pose p=g->Player(); there=std::hypot(at(i)[0]-p.x,at(i)[1]-p.y)<(who==int(Foot)?2.:6.); const double to=std::atan2(at(i)[1]-p.y,at(i)[0]-p.x);
                Control c; c.go=who==int(Foot) || p.speed<13.?1.:0.; if(who==int(Foot)) c.viewYaw=to; else c.steer=std::clamp(Turn(p.yaw,to)*2.4,-1.,1.);
                g->Step(c,1./60.); const Pose& q=g->Player(); low=std::min(low,q.z); if(std::hypot(q.x-p.x,q.y-p.y)>3.) wet++;
            }
            const Pose& p=g->Player(); CHECK(there && !wet,"sandbar: %s stops at %.1f,%.1f,%.1f (%d times put back)",who==int(Foot)?"on foot he":"the car",p.x,p.y,p.z,wet);
        }
        CHECK(low<-.02,"sandbar: he goes through the water (%.2f)",low);
    }
    std::printf("PASS  land: over the sandbar to the volcano and back, on foot and by car, through two shallow places\n");
}
// A lay-by lies level with its road, and he can walk up to the wall.
void Laybys()
{
    for(const auto& b:shape::Laybys()) {
        double away=0.,z=0.,along=0.; int which=0; const bool near=RoadNear(b.x,b.y,18.,away,z,which,along); double worst=0.;
        for(int k=0;k<12;k++) worst=std::max(worst,std::abs(Terrain(b.x+6.*std::cos(k*.5236),b.y+6.*std::sin(k*.5236))-b.z));
        CHECK(near && std::abs(z-b.z)<.8 && worst<.8,"lay-by at %.0f,%.0f: road %.2f, its height %.2f, ground off by %.2f",b.x,b.y,z,b.z,worst);
    }
    std::printf("PASS  land: %d lay-bys lie level beside their road\n",int(shape::Laybys().size()));
}
// The land ends before the edge of the world, where he is turned round, and there is no wall in the sea: at the net's own lines the shore must not leap.
void Edge_()
{
    double far=0.; int leaps=0;
    const double X=world::HalfX+128.,Y=world::HalfY+128.; for(double x=-X;x<=X;x+=16.) for(double y=-Y;y<=Y;y+=16.) if(Terrain(x,y)>-.3) { far=std::max(far,Outward(x,y)); CHECK(std::abs(x)<world::HalfX && std::abs(y)<world::HalfY,"land outside the drawn world at %.0f,%.0f",x,y); }
    for(int way=0;way<2;way++) for(double a=way?-Y:-X;a<=(way?Y:X);a+=16.) { double last=0.; for(double b=way?-X:-Y,b0=b;b<=(way?X:Y);b+=16.) { const double s=way?shape::Shore(b,a):shape::Shore(a,b); if(b>b0 && std::abs(s-last)>40.) leaps++; last=s; } }
    CHECK(far<4760. && leaps==0,"the land reaches %.0f of 4850, the shore leaps %d times",far,leaps);
    std::printf("PASS  land: the furthest land lies at %.0f of 4850, the shore leaps nowhere\n",far);
}
// The land is made in squares of 128 m. Two of them that touch have to agree: a difference is a little wall right across a meadow.
void Seams()
{
    double worst=0.,at[2]={};
    for(double e=-world::HalfX;e<=world::HalfX;e+=128.) for(double o=-world::HalfX+2.;o<world::HalfX-2.;o+=5.3) for(int k=0;k<2;k++) {
        const double x=k?o:e,y=k?e:o; if(std::abs(y)>world::HalfY || Terrain(x,y)<-1.5) continue;      // the old sea bed has steps of its own round the islands
        const double step=std::abs(Terrain(x-(k?0.:.01),y-(k?.01:0.))-Terrain(x+(k?0.:.01),y+(k?.01:0.))); if(step<=worst) continue;
        double s=0.,side=0.,z=0.; bool front=false;      // the front of a railway tunnel is a wall, and is drawn as one
        if(RailNear(x,y,95.,s,side,z)) for(const RailSpan& n:RailSpans()) front|=n.on==Footing::Tunnel && std::min(std::abs(s-n.from),std::abs(s-n.to))<30.;
        if(!front) { worst=step; at[0]=x; at[1]=y; }
    }
    CHECK(worst<.7,"a step of %.2f m between two squares at %.0f,%.0f",worst,at[0],at[1]);
    std::printf("PASS  land: the squares it is made of fit together, %.2f m at most in 2 cm\n",worst);
}
// How far it is to the sandbar that runs out to the treasure island: it was laid over the bottom of the sea there.
double Beside(double x,double y)
{
    double best=1.e9; const auto& bar=shape::Bar(); for(size_t k=0;k+1<bar.size();k++) { const Waypoint &a=bar[k],&b=bar[k+1]; const double dx=b.x-a.x,dy=b.y-a.y,t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/(dx*dx+dy*dy),0.,1.); best=std::min(best,std::hypot(x-a.x-t*dx,y-a.y-t*dy)); }
    return best;
}
// Every place that moved stands on its own ground, whole, and nowhere round it is there a wall where that ground ends.
void Places()
{
    for(const Site& s:Sites()) if(s.hx>0.) {
        double off=0.,step=0.,at[2]={},where[2]={}; int cut=0;
        for(double a=-s.hx;a<=s.hx;a+=4.) for(double b=-s.hy;b<=s.hy;b+=4.) {
            const double x=s.nx+a,y=s.ny+b; if(shape::Kept(x,y)<1. || shape::Kept(x+5.,y)<1. || shape::Kept(x-5.,y)<1. || shape::Kept(x,y+5.)<1. || shape::Kept(x,y-5.)<1.) continue; double away,z,along; int which;
            // On a rock or beside a wall half a metre aside is metres of height: there it holds if the old ground has that height within one step.
            double lo=1e9,hi=-1e9; for(int k=0;k<9;k++) { const double g=shape::SiteGround(s,x+(k%3-1)*4.,y+(k/3-1)*4.); lo=std::min(lo,g); hi=std::max(hi,g); }
            const double l=shape::Land(x,y),d=hi-lo<3.?std::abs(l-shape::SiteGround(s,x,y)):std::max({0.,lo-l,l-hi}); if(RoadNear(x,y,22.,away,z,which,along) || Beside(x,y)<140.) continue;
            if(shape::Handmade(x,y)) continue;        // the shelves of rock and the headlands lie on the old beaches on purpose
            if(l<-2.5 && d<2.) continue;      // on the slopes of the sea bed the land has a grid of four metres: nobody sees or feels that there
            if(d>off) { off=d; where[0]=x; where[1]=y; } cut+=d>.05;
        }
        const double w=s.soft+30.; for(double a=-s.hx-w;a<=s.hx+w;a+=4.) for(double b=-s.hy-w;b<=s.hy+w;b+=4.) {
            const double x=s.nx+a,y=s.ny+b,k=shape::Kept(x,y); if(k<=0. || k>=1.) continue; const double h=Terrain(x,y); if(h<.5) continue; double sl,side,z; if(RailNear(x,y,60.,sl,side,z)) continue;
            const double g=std::hypot(Terrain(x+2.,y)-Terrain(x-2.,y),Terrain(x,y+2.)-Terrain(x,y-2.))/4.; if(g>step) { step=g; at[0]=x; at[1]=y; }
        }
        std::printf("      %-14s own ground off by %.2f m (%d spots, %.0f %.0f); steepest at its edge %.2f at %.0f %.0f\n",s.name,off,cut,where[0],where[1],step,at[0],at[1]);
        CHECK(off<.3,"%s: its ground is %.2f m off at %.0f,%.0f",s.name,off,where[0],where[1]);
    }
    std::printf("PASS  land: every place stands on its own ground\n");
}
// Every small harbour: he can walk onto the jetty from dry land, there is water under its end, his boat floats and can leave for the open sea.
void Harbours()
{
    int wrong=0; const auto say=[&](bool good,const char* what,const char* name,double a,double b) { if(!good) { wrong++; std::printf("  WRONG %s: %s (%.1f, %.1f)\n",name,what,a,b); } };      // all of them at once
    for(const Haven& h:Havens) {
        const double root=Terrain(h.Along(-3.,0.),h.Across(-3.,0.)),in=Terrain(h.Along(-24.,0.),h.Across(-24.,0.)),end=Terrain(h.Along(h.Long(),0.),h.Across(h.Long(),0.)); const Pose b=h.Berth(); const double boat=Terrain(b.x,b.y);
        double over=-9.; for(double at=-3.;at<=h.Long();at+=1.) over=std::max(over,Terrain(h.Along(at,0.),h.Across(at,0.)));
        std::printf("      %-20s beach %.1f, inland %.1f, under the end %.1f, under the boat %.1f, highest under the planks %.1f\n",h.name,root,in,end,boat,over);
        say(root>.35 && root<2.6 && in>.5,"the jetty does not begin on a beach",h.name,root,in);
        say(end<-1.6 && boat<-1.5,"too shallow for a boat",h.name,end,boat);
        for(double out:{20.,40.,80.}) say(Terrain(b.x+std::cos(b.yaw)*out,b.y+std::sin(b.yaw)*out)<-1.4,"the boat runs aground so many metres out",h.name,out,Terrain(b.x+std::cos(b.yaw)*out,b.y+std::sin(b.yaw)*out));
    }
    CHECK(!wrong,"%d things wrong at the small harbours",wrong);
    std::printf("PASS  land: %d small harbours, each with a beach, a jetty and a boat that floats\n",HavenCount);
}
void Cost()
{
    volatile double sum=0.; const auto now=[] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    double best[2]={1e9,1e9};
    for(int turn=0;turn<5;turn++) for(int what=0;what<2;what++) {
        const double from=now(); int n=0;
        for(int k=0;k<400000;k++) { const double u=std::fmod(k*.61803398875,1.),v=std::fmod(k*.75487766624,1.),x=(1.8*u-.9)*world::HalfX,y=(1.8*v-.9)*world::HalfY; sum=sum+(what?Terrain(x,y):Former(x,y)); n++; }
        if(turn) best[what]=std::min(best[what],(now()-from)/n*1e6);
    }
    std::printf("PASS  land: Terrain %.3f us a call, the old island %.3f us\n",best[1],best[0]);
}
}
// By itself everything; with a name behind it only that part (to look at one thing).
int main(int n,char** v)
{
    const auto Do=[&](const char* name,void (*part)()) { if(n<2 || !std::strcmp(v[1],name)) part(); };
    Do("Places",Places); Do("Rope",Rope); Do("Sandbar",Sandbar); Do("Laybys",Laybys); Do("Edge",Edge_); Do("Seams",Seams); Do("Cave",Cave); Do("Tunnels",Tunnels); Do("Tarns",Tarns); Do("Harbours",Harbours); Do("Cost",Cost);
    std::printf("LAND PASS\n");
}
