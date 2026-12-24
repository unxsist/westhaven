#include "IslandLagune.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace island::lagune
{
namespace
{
constexpr double Pile=4.4,Wet=.35,Pi=3.14159265358979323846;
// A line through these places, as smooth as rope, with a place every half metre.
std::vector<Waypoint> Smooth(std::vector<Waypoint> p)
{
    std::vector<Waypoint> fine,out;
    for(size_t i=0;i+1<p.size();i++) {
        const Waypoint a=i?p[i-1]:p[i],b=p[i],c=p[i+1],d=i+2<p.size()?p[i+2]:p[i+1];
        for(int k=0;k<60;k++) {
            const double t=k/60.,t2=t*t,t3=t2*t;
            const auto mix=[&](double A,double B,double C,double D) { return .5*(2.*B+(C-A)*t+(2.*A-5.*B+4.*C-D)*t2+(3.*B-A-3.*C+D)*t3); };
            fine.push_back({mix(a.x,b.x,c.x,d.x),mix(a.y,b.y,c.y,d.y),b.z+(c.z-b.z)*t});
        }
    }
    fine.push_back(p.back());
    double left=0.; out.push_back(fine.front());
    for(size_t i=1;i<fine.size();i++) {
        const double dx=fine[i].x-fine[i-1].x,dy=fine[i].y-fine[i-1].y,len=std::hypot(dx,dy); if(len<1.e-6) continue;
        double at=.5-left;
        for(;at<=len;at+=.5) { const double t=at/len; out.push_back({fine[i-1].x+dx*t,fine[i-1].y+dy*t,fine[i-1].z+(fine[i].z-fine[i-1].z)*t}); }
        left=len-(at-.5);
    }
    if(std::hypot(out.back().x-p.back().x,out.back().y-p.back().y)>.1) out.push_back(p.back());
    return out;
}
struct Side { const char* model; int jetty; double run; int side; int hue; };       // side: 1 to the right of who walks out from the round deck
constexpr Side Beside[]={
    {"Paal1",1,13.,-1,0},{"Paal2",1,24.,1,2},{"Paal3",1,33.,-1,1},{"Paal1",1,45.,1,3},{"Paal2",1,55.,-1,4},{"Paal3",1,66.,1,0},{"Paal1",1,75.,-1,5},
    {"Paal3",2,12.,1,3},{"Paal2",2,22.,-1,5},{"Paal1",2,33.,1,2},{"Paal3",2,44.,-1,4},{"Paal2",2,53.,1,0},{"Paal1",2,66.,-1,1}
};
Waypoint On(const std::vector<Waypoint>& l,double run,double* yaw=nullptr)
{
    const double k=std::clamp(run*2.,0.,double(l.size()-1)); const size_t i=std::min(size_t(k),l.size()-2); const double t=k-double(i); const Waypoint &a=l[i],&b=l[i+1];
    if(yaw) { const size_t p=i>1?i-2:0,q=std::min(i+3,l.size()-1); *yaw=std::atan2(l[q].y-l[p].y,l[q].x-l[p].x); }
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
}
struct Made
{
    std::vector<Jetty> jetties; std::vector<Board> boards; std::vector<Post> posts; std::vector<Lamp> lamps; std::vector<Rim> rims; std::vector<House> houses;
    Made()
    {
        const double X=PlazaX,Y=PlazaY,shore=Terrain(X,Y-52.);
        // From the beach, over a ramp, to the round deck; east and west past the houses; and south to the tower.
        jetties.push_back({Smooth({{X,Y-52.,shore+.04},{X+1.5,Y-44.,Deck},{X-1.5,Y-27.,Deck},{X,Y-Round+.3,Deck}})});
        jetties.push_back({Smooth({{X+Round-.3,Y,Deck},{X+33.,Y-4.,Deck},{X+60.,Y-10.,Deck},{X+88.,Y-6.,Deck}})});
        jetties.push_back({Smooth({{X-Round+.3,Y,Deck},{X-34.,Y+2.,Deck},{X-60.,Y-4.,Deck},{X-84.,Y-2.,Deck}})});
        jetties.push_back({Smooth({{X,Y+Round-.3,Deck},{X+2.,Y+24.,Deck},{TowerX,TowerY-4.5,Deck}})});
        for(const Side& s:Beside) {
            double yaw; const Waypoint q=On(jetties[size_t(s.jetty)].line,s.run,&yaw); const double a=yaw+s.side*Pi*.5;       // a: from the jetty to the house
            houses.push_back({s.model,q.x+std::cos(a)*(Half+.03),q.y+std::sin(a)*(Half+.03),Wrap(a+Pi),Deck-.15,s.hue});
        }
        for(size_t j=0;j<jetties.size();j++) {
            const auto& l=jetties[j].line; const double whole=.5*double(l.size()-1); int nth=int(j)*7;
            for(double run=.23;run<whole;run+=.46) {
                double yaw; const Waypoint q=On(l,run,&yaw),r=On(l,std::min(whole,run+.4)); nth++;
                boards.push_back({q.x,q.y,q.z,yaw+(nth*37%11-5)*.0035,std::atan2(r.z-q.z,.4),nth*5%4});
            }
            for(size_t i=0;i+1<l.size();i+=4) {
                const Waypoint a=l[i],b=l[std::min(i+4,l.size()-1)]; const double len=std::hypot(b.x-a.x,b.y-a.y),turn=std::atan2(b.y-a.y,b.x-a.x); if(len<.3 || std::abs(a.z-b.z)>.005) continue;
                for(int side:{-1,1}) rims.push_back({(a.x+b.x)*.5-std::sin(turn)*side*(Half-.04),(a.y+b.y)*.5+std::cos(turn)*side*(Half-.04),Deck,side>0?turn:turn+Pi,len});
            }
            // Piles on both sides, and a lantern on every third one; none before a door.
            int k=0;
            for(double run=j?2.2:9.;run<whole-1.;run+=Pile,k++) for(int side:{-1,1}) {
                double yaw; const Waypoint q=On(l,run,&yaw); const double a=yaw+side*Pi*.5,x=q.x+std::cos(a)*(Half+.15),y=q.y+std::sin(a)*(Half+.15);
                bool door=false; for(const House& h:houses) door=door || (std::abs((x-h.x)*std::cos(h.yaw)+(y-h.y)*std::sin(h.yaw))<1.2 && std::abs((y-h.y)*std::cos(h.yaw)-(x-h.x)*std::sin(h.yaw))<6.3);
                if(door || std::hypot(x-PlazaX,y-PlazaY)<Round+.3) continue;
                posts.push_back({x,y,q.z});
                if((k+(side>0))%3==0) lamps.push_back({x,y,q.z,a});
            }
        }
        // Four round the deck, on piles of its own rim, reaching in over the boards: between the ways in, the stalls and the flowers.
        for(int k=0;k<4;k++) {
            const double a=.15*Pi+k*Pi*.5;
            lamps.push_back({PlazaX+std::cos(a)*(Round-.10),PlazaY+std::sin(a)*(Round-.10),Deck,a+Pi});
        }
        for(int k=0;k<32;k++) { const double a=(k+.5)*Pi/16.; rims.push_back({PlazaX+std::cos(a)*(Round-.06),PlazaY+std::sin(a)*(Round-.06),Deck,a-Pi*.5,2.*Round*std::tan(Pi/32.)}); }
        // Round the floor of the tower; not where the pier arrives.
        for(double e:{-2.55,-.85,.85,2.55}) { if(std::abs(e)>1.6) rims.push_back({TowerX+e,TowerY-4.55,Deck,0.,1.7}); rims.push_back({TowerX+e,TowerY+3.55,Deck,0.,1.7}); }
        for(double side:{-1.,1.}) for(double e:{-3.075,-1.025,1.025,3.075}) rims.push_back({TowerX+side*3.36,TowerY-.5+e,Deck,Pi*.5,2.05});
    }
};
const Made& All() { static const Made one; return one; }
constexpr Judge Seats[]={{TowerX-3.1,TowerY+17.2,2.5,-Pi*.5},{TowerX+.2,TowerY+18.4,3.1,-Pi*.5},{TowerX+3.5,TowerY+17.2,2.5,-Pi*.5}};
}
const std::vector<Jetty>& Jetties() { return All().jetties; }
const std::vector<Board>& Boards() { return All().boards; }
const std::vector<Post>& Posts() { return All().posts; }
const std::vector<Lamp>& Lamps() { return All().lamps; }
const std::vector<Rim>& Rims() { return All().rims; }
const std::vector<House>& Houses() { return All().houses; }
std::span<const Judge> Judges() { return Seats; }

void Build(Game& g)
{
    const Made& m=All();
    const auto floor=[&](double x,double y,double hx,double hy,double top,double low,double turn=0.) { Block b{x,y,hx,hy,top}; b.low=low; b.deck=true; b.turn=Askew(turn); g.walls.push_back(b); };
    const auto wall=[&](double x,double y,double hx,double hy,double low,double top,double turn=0.) { Block b{x,y,hx,hy,top}; b.low=low; b.turn=Askew(turn); g.walls.push_back(b); };
    // ---- The jetties: level pieces of two metres, each a little longer than it has to be, and the ramp from the beach.
    for(const Jetty& j:m.jetties) for(size_t i=0;i+1<j.line.size();i+=4) {
        const Waypoint a=j.line[i],b=j.line[std::min(i+4,j.line.size()-1)]; const double dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy); if(len<.05) continue;
        if(std::abs(a.z-b.z)>.005) g.stairs.push_back({a.x,a.y,a.z,b.x,b.y,b.z,Half});
        else floor((a.x+b.x)*.5,(a.y+b.y)*.5,len*.5+.08,Half,Deck,Wet,std::atan2(dy,dx));
    }
    for(const Post& p:m.posts) wall(p.x,p.y,.12,.12,-9.,p.z+.8);
    for(const Lamp& l:m.lamps) wall(l.x,l.y,.09,.09,l.z,l.z+2.2);
    // ---- The round deck: eight turned slabs make it round to a hand's breadth, and a ring of posts with rope between them, open to the four sides.
    for(int k=0;k<8;k++) floor(PlazaX,PlazaY,Round*std::cos(Pi/16.)-.02,Round*std::sin(Pi/16.)+.04,Deck,Wet,k*Pi/8.);
    const auto open=[](double a) { double least=9.; for(int q=0;q<4;q++) least=std::min(least,std::abs(std::remainder(a-q*Pi*.5,2.*Pi))); return least<.30; };
    for(int k=0;k<20;k++) {
        const double a=k*Pi/10.+Pi/20.,b=a+Pi/10.,r=Round-.1; if(open(a)) continue;
        wall(PlazaX+std::cos(a)*r,PlazaY+std::sin(a)*r,.12,.12,-9.,Deck+1.05);
        if(!open(b)) { const double c=(a+b)*.5; wall(PlazaX+std::cos(c)*r*std::cos(Pi/20.),PlazaY+std::sin(c)*r*std::cos(Pi/20.),.06,r*std::sin(Pi/20.),Deck,Deck+.95,c); }
    }
    // ---- The tower. In its own measure x is to the WEST and v to the north, as it was made (Tools/stad/lagune.py, toren; put down with heading -90).
    const double X=TowerX,Y=TowerY,D=Deck;
    const auto slab=[&](double x0,double x1,double v0,double v1,double z) { floor(X-(x0+x1)*.5,Y-(v0+v1)*.5,(x1-x0)*.5,(v1-v0)*.5,D+z,D+z-.3); };
    const auto rail=[&](double x0,double v0,double x1,double v1,double z) { wall(X-(x0+x1)*.5,Y-(v0+v1)*.5,std::abs(x1-x0)*.5+.04,std::abs(v1-v0)*.5+.04,D+z,D+z+1.05); };
    floor(X,Y-.5,3.4,4.1,D,Wet); slab(-3.3,3.3,-4.4,-2.2,3.); slab(-3.3,3.3,2.9,5.1,6.);
    g.stairs.push_back({X-2.45,Y-3.1,D,X-2.45,Y+2.2,D+3.,.66}); g.stairs.push_back({X+2.45,Y+2.2,D+3.,X+2.45,Y-2.9,D+6.,.66});
    for(double x:{-3.25,3.25}) for(double v:{-4.35,-2.25,2.95,5.05}) wall(X-x,Y-v,.12,.12,-9.,D+(v<0.?4.1:x<0. && v>5.?8.6:7.1));
    rail(-3.25,-4.35,-3.25,-2.25,3.); rail(3.25,-4.35,3.25,-2.25,3.); rail(-1.70,-2.25,1.70,-2.25,3.);
    rail(-3.25,5.05,3.25,5.05,6.); rail(-1.70,2.95,3.25,2.95,6.); rail(-3.25,2.95,-3.25,5.05,6.);
    // Beside the stairs, so that he does not walk off them by accident: a rail that climbs along, in pieces.
    for(int k=0;k<6;k++) { const double t=(k+.5)/6.; for(double e:{-.76,.76}) {
        wall(X-2.45+e,Y-3.1+5.3*t,.035,.46,D+3.*t-.2,D+3.*t+1.05); wall(X+2.45+e,Y+2.2-5.1*t,.035,.44,D+3.+3.*t-.2,D+3.+3.*t+1.05); } }
    // The boards: he walks out over the water, and whoever jumps there goes up again, higher with the key.
    const auto board=[&](double x0,double x1,double v0,double v1,double z,double bx,double bv,double most) {
        floor(X-(x0+x1)*.5,Y-(v0+v1)*.5,(x1-x0)*.5,(v1-v0)*.5,D+z+.16,D+z+.02);
        g.bouncies.push_back({X-bx,Y-bv,.42,.62,D+z+.16,.80,1.9,most,0});
    };
    board(-1.8,-1.2,-6.0,-3.9,3.,-1.5,-5.5,12.); board(1.2,1.8,-6.0,-3.9,3.,1.5,-5.5,12.);
    floor(X-4.05,Y-4.,1.05,.3,D+6.16,D+6.02); g.bouncies.push_back({X-4.6,Y-4.,.62,.42,D+6.16,.80,1.9,13.,0});
    for(const Judge& j:Judges()) wall(j.x,j.y,.16,.16,-9.,j.z);
}

bool Taken(double x,double y,double within)
{
    if(std::abs(x-PlazaX)>120.+within || y<PlazaY-60.-within || y>PlazaY+80.+within) return false;
    if(std::hypot(x-PlazaX,y-PlazaY)<Round+within || (std::abs(x-TowerX)<12.+within && y>TowerY-6.-within && y<TowerY+21.+within)) return true;
    const Made& m=All();
    for(const Jetty& j:m.jetties) for(size_t i=0;i<j.line.size();i+=2) if(std::hypot(j.line[i].x-x,j.line[i].y-y)<Half+.6+within) return true;
    for(const House& h:m.houses) { const double ox=std::cos(h.yaw),oy=std::sin(h.yaw),dx=x-h.x,dy=y-h.y,u=dx*oy-dy*ox,v=dx*ox+dy*oy; if(std::abs(u)<6.4+within && v>-11.6-within && v<within) return true; }
    return false;
}

void Jury::Step(double dt,std::span<const Swimmer> who,std::vector<Event>& out)
{
    now+=dt;
    for(const Swimmer& s:who) {
        if(s.who<0 || s.who>=int(std::size(each))) continue;
        Each& e=each[s.who];
        const bool here=std::abs(s.x-TowerX)<15. && s.y>TowerY-10. && s.y<TowerY+22. && s.z<30.;
        if(!here) { e.known=false; continue; }
        if(!e.known) { e.known=true; e.z=e.top=s.z; e.air=false; continue; }
        const double fall=(e.z-s.z)/std::max(dt,1.e-3);
        if(fall<.6) { e.top=s.z; if(!s.salto) e.turned=false; }            // he stands, climbs or still goes up: from here he falls
        e.turned=e.turned || s.salto;
        const bool in=s.z<.25 && e.z>=.25;
        e.z=s.z;
        if(!in || fall<3. || e.top<1. || now-e.since<1.) continue;
        // In he goes.
        const double high=e.top; const bool together=now-last<1.4 && lastWho!=s.who; const bool turn=e.turned;
        e.since=now; e.turned=false; last=now; lastWho=s.who; ++count;
        int points=6+(high>2.4)+(high>5.2)+(high>8.6)+turn; points=std::min(points,10);
        if(together) points=10;
        out.push_back({Says::Splash,-1,points,s.who}); if(together) out.push_back({Says::Together,-1,10,s.who});
        // They do not always agree: the middle one counts it, the left one is strict once in a while, the right one likes everybody.
        const int strict=together?0:(count*7+points)%3==0,kind=(count*5+points)%2;
        next[0]=std::max(6,points-strict); next[1]=points; next[2]=std::min(10,points+kind);
        for(int k=0;k<3;k++) { wait[k]=.75+.38*k; card[k]=0; up[k]=0.; shown[k]=0.; }
        // Every fourth time one of them cannot hold itself any longer and jumps in as well.
        if(count%4==0) { const int k=(count/4)%3; if(dive[k]<=0.) { dive[k]=1.e-4; next[k]=0; wait[k]=0.; out.push_back({Says::Dive,k,0,s.who}); } }
    }
    for(int k=0;k<3;k++) {
        if(wait[k]>0.) { wait[k]-=dt; if(wait[k]<=0. && next[k]>0) { card[k]=next[k]; next[k]=0; shown[k]=5.5; hop[k]=card[k]>=9?1.2:.5; out.push_back({Says::Card,k,card[k],lastWho}); } }
        shown[k]=std::max(0.,shown[k]-dt); hop[k]=std::max(0.,hop[k]-dt);
        up[k]=std::clamp(up[k]+(card[k] && shown[k]>0.?dt/.22:-dt/.35),0.,1.); if(up[k]<=0. && shown[k]<=0.) card[k]=0;
        if(dive[k]>0.) { dive[k]+=dt/3.4; if(dive[k]>=1.) { dive[k]=0.; out.push_back({Says::Back,k,0,-1}); } }
    }
}
}
