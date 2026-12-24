#include "IslandRegenboog.h"
#include <algorithm>
#include <cmath>

namespace island::regenboog
{
namespace
{
constexpr double Pi=3.14159265358979323846,Porch=1.72;                              // two of the models have a floor under a little roof before the door
struct Side { const char* model; double run; int side; double wide,deep; };         // along the quay, from the cliff to the west; side 1: over the water, -1: on the shore
constexpr Side Beside[]={
    {"Vishuis3",26.,1,5.4,7.8},{"Vishuis1",44.,-1,6.6,8.2},{"Vishuis8",58.,1,6.4,7.8},{"Vishuis2",66.,-1,6.2,8.0},{"Vishuis6",82.,-1,6.6,8.2},
    {"Vishuis5",128.,-1,7.4,9.2},{"Vishuis4",143.,1,6.4,7.8},{"Vishuis7",158.,-1,5.4,7.8},{"Vishuis2",174.,-1,6.2,8.0},{"Vishuis3",170.,1,5.4,7.8},{"Vishuis1",192.,-1,6.6,8.2},{"Vishuis8",196.,1,6.4,7.8}
};
struct Moor { const char* model; int jetty; double run; int side; double half,wide,turn; };
constexpr Moor Moored[]={
    {"Vissloep1",1,37.,1,2.3,.8,0.},{"Vissloep2",1,48.,1,2.3,.8,3.14},{"Vissloep3",1,75.,1,2.3,.8,0.},{"Vissloep2",1,131.,1,2.3,.8,0.},{"Vissloep1",1,183.,1,2.3,.8,3.14},{"Viskotter",2,24.,1,3.6,1.35,0.},{"Vissloep3",2,44.,-1,2.3,.8,3.14}
};
struct Made
{
    steiger::Works w; std::vector<Thing> things; std::vector<Boat> boats;
    Made()
    {
        using steiger::Smooth;
        // Down from the road, along the cliff, round the corner and along the shore.
        w.jetties.push_back({Smooth({{-1943.9,-1335.,Terrain(-1942.6,-1335.)+.03},{-1964.5,-1339.,Deck},{-1974.,-1356.,Deck},{-1975.5,-1385.,Deck},{-1974.5,-1420.,Deck},{-1977.,-1452.,Deck},{-1982.,-1482.,Deck},{-1988.,-1510.,Deck},{-1998.,-1534.,Deck},{-2012.,-1556.,Deck}}),Broad});
        // Where the bank stands higher than a straight slope from the road to the deck, the boards follow the bank, and go down from there no steeper than one in six.
        {
            auto& l=w.jetties[0].line; std::vector<double> bank(l.size(),-99.);
            for(size_t i=0;i<l.size();i++) {
                const Waypoint &a=l[i?i-1:0],&b=l[std::min(i+1,l.size()-1)]; const double way=std::atan2(b.y-a.y,b.x-a.x);
                for(double u:{-1.,-.5,0.,.5,1.}) bank[i]=std::max(bank[i],Terrain(l[i].x-std::sin(way)*u*Broad,l[i].y+std::cos(way)*u*Broad)+.04);
            }
            for(size_t i=1;i<l.size();i++) bank[i]=std::max(bank[i],bank[i-1]-.17*std::hypot(l[i].x-l[i-1].x,l[i].y-l[i-1].y));
            for(size_t i=l.size()-1;i-->0;) bank[i]=std::max(bank[i],bank[i+1]-.17*std::hypot(l[i].x-l[i+1].x,l[i].y-l[i+1].y));
            for(size_t i=0;i<l.size();i++) l[i].z=std::max(l[i].z,bank[i]);
        }
        w.jetties.push_back({Smooth({{-2012.,-1556.,Deck},{-2034.,-1577.,Deck},{-2062.,-1592.,Deck},{-2097.,-1597.,Deck},{-2135.,-1594.,Deck},{-2170.,-1577.,Deck},{-2198.,-1552.,Deck},{-2219.,-1533.,Deck}}),Broad});
        // The pier, from the round deck to the light.
        w.jetties.push_back({Smooth({{PleinX,PleinY+Round-.3,Deck},{-2098.,-1562.,Deck},{-2090.,-1538.,Deck},{LichtX-1.5,LichtY-8.,Deck},{LichtX,LichtY-3.2,Deck}}),1.9});
        // Up the slope behind the houses, on boards that lie just above the ground.
        const auto up=[&](std::vector<Waypoint> q) { for(Waypoint& p:q) p.z=std::max(Deck,Terrain(p.x,p.y)+.26); return q; };
        { std::vector<Waypoint> q{{-2108.,-1598.6,0.},{-2109.,-1606.,0.},{-2111.,-1614.,0.},{-2114.,-1622.,0.},{-2118.,-1630.,0.},{-2124.,-1638.,0.},{-2132.,-1645.,0.},{-2141.,-1651.,0.},{-2150.,-1656.,0.}}; auto l=Smooth(up(q)); for(Waypoint& p:l) for(double u:{-.9,0.,.9}) for(double v:{-.9,0.,.9}) p.z=std::max(p.z,Terrain(p.x+u,p.y+v)+.08); w.jetties.push_back({l,1.2}); }
        w.jetties.push_back({Smooth({{LichtX,LichtY-3.4,Deck},{LichtX,LichtY,Deck},{LichtX,LichtY+3.2,Deck}}),3.3});
        for(const Side& s:Beside) {
            double yaw; const Waypoint q=steiger::On(w.jetties[1].line,s.run,&yaw); const double a=yaw-s.side*Pi*.5,off=Broad+.03+(s.model[7]=='4' || s.model[7]=='8'?Porch:0.);       // it walks to the west: the water is on its left hand
            w.houses.push_back({s.model,q.x+std::cos(a)*off,q.y+std::sin(a)*off,Wrap(a+Pi),Deck,-1,s.wide,s.deep});
        }
        // Three more up the slope, on both sides of the path.
        struct Hill { const char* model; double run; int side; double wide,deep; }; constexpr Hill hills[]={{"Vishuis6",24.,-1,6.6,8.2},{"Vishuis7",43.,1,5.4,7.8},{"Vishuis2",57.,-1,6.2,8.0}};
        for(const Hill& s:hills) {
            double yaw; const auto& l=w.jetties[3].line; const Waypoint q=steiger::On(l,std::min(s.run,.5*double(l.size()-1)-2.),&yaw); const double a=yaw-s.side*Pi*.5;
            w.houses.push_back({s.model,q.x+std::cos(a)*1.3,q.y+std::sin(a)*1.3,Wrap(a+Pi),q.z,-1,s.wide,s.deep});
        }
        for(const Moor& b:Moored) { double yaw; const auto& j=w.jetties[size_t(b.jetty)]; const Waypoint q=steiger::On(j.line,b.run,&yaw); const double a=yaw-b.side*Pi*.5,off=j.half+b.wide+.42; boats.push_back({b.model,q.x+std::cos(a)*off,q.y+std::sin(a)*off,Wrap(yaw+b.turn),b.half,b.wide}); }
        w.Lay([](double x,double y) { return std::hypot(x-PleinX,y-PleinY)<Round+.3; });
        const auto on=[&](const char* model,double r,double deg,double turn,int sort) { const double a=deg*Pi/180.; things.push_back({model,PleinX+std::cos(a)*r,PleinY+std::sin(a)*r,a+Pi+turn,sort}); };
        on("Visrek",6.6,42.,Pi*.5,0); on("Visrek",6.6,138.,Pi*.5,0); on("Kraam2",6.2,-45.,0.,1); on("Viskooien",6.8,-128.,.6,3);
        // Along the quay, against the wall of a house or between two: pots and flowers.
        for(const auto& [run,side,model,sort]:{std::tuple{35.,1,"Viskooien",3},{75.,1,"Bloemkuip",2},{95.,-1,"Viskooien",3},{120.,1,"Bloemkuip",2},{134.6,-1,"Viskooien",3},{183.,-1,"Bloemkuip",2}}) {
            double yaw; const Waypoint q=steiger::On(w.jetties[1].line,run,&yaw); const double a=yaw-side*Pi*.5; things.push_back({model,q.x+std::cos(a)*(Broad-.62),q.y+std::sin(a)*(Broad-.62),a+Pi,sort});
        }
    }
};
const Made& All() { static const Made one; return one; }
}
const steiger::Works& Works() { return All().w; }
const std::vector<Boat>& Boats() { return All().boats; }
const std::vector<Thing>& Things() { return All().things; }

void Build(Game& g)
{
    const Made& m=All(); m.w.Floors(g);
    const auto wall=[&](double x,double y,double hx,double hy,double low,double top,double turn=0.,bool deck=false) { Block b{x,y,hx,hy,top}; b.low=low; b.deck=deck; b.turn=Askew(turn); g.walls.push_back(b); };
    for(int k=0;k<8;k++) wall(PleinX,PleinY,Round*std::cos(Pi/16.)-.02,Round*std::sin(Pi/16.)+.04,steiger::Wet,Deck,k*Pi/8.,true);
    // Between the round deck and the quay lies a strip of boards.
    wall(PleinX,PleinY-Round+.2,2.4,1.0,steiger::Wet,Deck,0.,true);
    // Rope between posts round the deck, open to the four sides, as in the lagoon.
    const auto open=[](double a) { double least=9.; for(int q=0;q<4;q++) least=std::min(least,std::abs(std::remainder(a-q*Pi*.5,2.*Pi))); return least<.30; };
    for(int k=0;k<20;k++) {
        const double a=k*Pi/10.+Pi/20.,b=a+Pi/10.,r=Round-.1; if(open(a)) continue;
        wall(PleinX+std::cos(a)*r,PleinY+std::sin(a)*r,.12,.12,-9.,Deck+1.05);
        if(!open(b)) { const double c=(a+b)*.5; wall(PleinX+std::cos(c)*r*std::cos(Pi/20.),PleinY+std::sin(c)*r*std::cos(Pi/20.),.06,r*std::sin(Pi/20.),Deck,Deck+.95,c); }
    }
    // The houses: their walls, and the roof in three steps.
    for(const steiger::House& h:m.w.houses) {
        const double c=std::cos(h.yaw),s=std::sin(h.yaw),half=h.wide*.5-.1,deep=h.deep-.2;
        const bool high=h.model[7]=='2',barn=h.model[7]=='5'; const double eave=h.z+(high?5.4:barn?3.5:3.0),ridge=h.z+(high?8.3:barn?7.0:6.0);
        const auto put=[&](double u0,double u1,double v0,double v1,double low,double top) { const double u=(u0+u1)*.5,v=(v0+v1)*.5; wall(h.x-s*u-c*v,h.y+c*u-s*v,(v1-v0)*.5,(u1-u0)*.5,low,top,h.yaw); };
        if(h.model[7]=='4' || h.model[7]=='8') { put(-3.1,3.1,-Porch,.1,steiger::Wet,h.z); g.walls.back().deck=true; for(double e:{-2.7,2.7}) put(e-.08,e+.08,-1.43,-1.27,h.z,h.z+2.7); }
        if(!barn) put(-half,half,0.,deep,-4.6,eave);
        else { put(-half,half,0.,deep,-4.6,h.z+.03); g.walls.back().deck=true; for(double e:{-1.,1.}) { put(std::min(e*half,e*(half-.25)),std::max(e*half,e*(half-.25)),0.,deep,h.z,eave); put(std::min(e*1.9,e*half),std::max(e*1.9,e*half),0.,.25,h.z,eave); }
            put(-half,half,deep-.25,deep,h.z,eave); put(-half,half,0.,deep,h.z+3.25,eave); put(-.9,.9,1.4,5.9,h.z,h.z+1.1); }      // the boat inside
        put(-half*.72,half*.72,0.,deep,eave,eave+(ridge-eave)*.40); put(-half*.36,half*.36,0.,deep,eave,eave+(ridge-eave)*.76);
    }
    wall(LichtX,LichtY,1.0,1.0,Deck,Deck+4.8); wall(LichtX,LichtY,.55,.55,Deck+4.8,Deck+6.);
    for(const Boat& b:Boats()) wall(b.x,b.y,b.half,b.wide,-.4,.42,b.yaw);
}
bool Taken(double x,double y,double within)
{
    if(x>-1940.+within || x<-2235.-within || y<-1680.-within || y>-1325.+within) return false;
    if(std::hypot(x-PleinX,y-PleinY)<Round+within || std::hypot(x-StaartX,y-StaartY)<14.+within) return true;
    for(const Boat& b:Boats()) if(std::hypot(x-b.x,y-b.y)<b.half+within) return true;
    return All().w.Taken(x,y,within);
}

void Whale::Step(double dt,std::span<const Someone> who,std::vector<Event>& out)
{
    // Whoever comes to the rope pulls it, once each time he comes.
    int pulled=-1;
    for(size_t k=0;k<who.size() && k<9;k++) {
        const double d=std::hypot(who[k].x-BelX,who[k].y-BelY); const bool here=d<(near_[k]?1.5:1.0) && std::abs(who[k].z-Deck)<1.6;
        if(here && !near_[k]) { pulled=int(k); } near_[k]=here;
    }
    if(pulled>=0) {
        out.push_back({Does::Ring,pulled}); ++rings; push=1.;
        if(state==State::Deep && wait<0.) wait=1.3; else again=true;
    }
    push=std::max(0.,push-dt*.42); swing=.62*push*std::sin((1.-push)*32.);
    t+=dt;
    const auto ease=[](double v) { v=std::clamp(v,0.,1.); return v*v*(3.-2.*v); };
    switch(state) {
    case State::Deep: up=std::max(0.,up-dt); sway=lean=back=0.; if(wait>=0. && (wait-=dt)<0.) { state=State::Up; t=0.; wait=-1.; out.push_back({Does::Rise,-1}); } break;
    case State::Up: up=ease(t/1.7); if(t>=1.7) { state=State::Waving; t=0.; ++waves; out.push_back({Does::Wave,-1}); } break;
    case State::Waving: up=1.+.03*std::sin(t*2.); sway=std::sin(t*2.*Pi/1.5)*ease(t/.4)*ease((4.5-t)/.4); if(t>=4.5) { state=State::Down; t=0.; } break;
    case State::Down:
        // Rung again meanwhile: she lays her tail flat on the water with a smack.
        if(again) { const double was=lean; lean=t<.7?-.22*ease(t/.7):-.22+1.22*std::min(1.,(t-.7)/.28); if(lean>=1. && was<1.) out.push_back({Does::Slap,-1}); up=1.-ease((t-1.5)/1.1); if(t>=2.6) { state=State::Blow; t=0.; up=lean=0.; again=false; } }
        else { up=1.-ease(t/1.5); if(t>=1.5) { state=State::Deep; t=0.; up=0.; out.push_back({Does::Gone,-1}); } }
        break;
    case State::Blow: { const double was=t-dt; back=ease((t-.8)/1.2)*ease((6.-t)/1.4); if(t>=2. && was<2.) out.push_back({Does::Spout,-1}); if(t>=6.) { state=State::Deep; back=0.; t=0.; out.push_back({Does::Gone,-1}); if(again) { again=false; wait=.6; } } break; }
    }
}
}
