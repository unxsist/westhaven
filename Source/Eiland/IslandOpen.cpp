// Everybody's own places (IslandOpen.h).
#include "IslandOpen.h"
#include "IslandSim.h"
#include "IslandAarde.h"
#include "IslandAtlas.h"
#include "IslandCityPlaces.h"
#include "IslandDorp.h"
#include "IslandHamlets.h"
#include "IslandHof.h"
#include "IslandKoepel.h"
#include "IslandLagune.h"
#include "IslandRail.h"
#include "IslandRegenboog.h"
#include "IslandTochtKern.h"
#include <algorithm>
#include <cmath>
namespace island::open
{
std::vector<Place> Places(const Game& game)
{
    const Game* g=&game; std::vector<Place> all;
    const auto add=[&](std::string who,double x,double y,double z,double r=.28) { all.push_back({std::move(who),x,y,z,r}); };
    // Along a line: its own points, and every step between them.
    const auto walk=[&](const std::string& who,const auto& line) {
        for(size_t i=0;i<line.size();i++) {
            add(who,line[i].x,line[i].y,line[i].z); all.back().way=true; if(!i) continue;
            const auto &a=line[i-1],&b=line[i]; const double l=std::hypot(b.x-a.x,b.y-a.y); const int n=l<40.?int(l/.8):0;
            for(int k=1;k<n;k++) { const double t=double(k)/n; add(who,a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t); all.back().way=true; }
        }
    };
    for(const auto& p:hamlet::Guests()) add("gevel: somebody of a hamlet",p.x,p.y,p.z);
    for(const auto& p:hamlet::Places()) add("gevel: the middle of a hamlet",p.x,p.y,p.z);
    for(const auto& line:hamlet::Paths()) walk("gevel: a path of a hamlet",line);
    for(const auto& p:hof::Visitors()) add("gevel: a visitor of a garden",p.x,p.y,p.z);
    for(const auto& p:hof::Gardens()) add("gevel: the heart of a garden",p.mx,p.my,p.z+.05);
    for(const auto& w:hof::Ways()) walk("gevel: the way to a garden",w.stones);
    for(const auto& h:dorp::Huizen()) if(h.vorm) for(int k=0;k<h.vorm->nPlekken;k++) { const auto& p=h.vorm->plekken[k]; const dorp::V at=dorp::Buiten(h,p.x,p.y,p.z); add(std::string("dorp: ")+h.naam+" "+p.naam,at.x,at.y,at.z); }
    for(const auto& p:dorp::Kijkers()) add("dorp: somebody along the great jump",p.at.x,p.at.y,p.at.z);
    for(const auto& p:dorp::Voetpaden()) add("dorp: trodden ground",p.x,p.y,Surface(p.x,p.y));
    for(double s=0.;s<dorp::OvaalLang();s+=1.) { const dorp::V2 p=dorp::Ovaal(s); add("dorp: the rails of the little train",p.x,p.y,Surface(p.x,p.y),.8); }
    for(size_t i=0;i<Stations().size();i++) {
        const Station& s=Stations()[i];
        for(double u=-Rail::Halfway+3.;u<Rail::Halfway-2.;u+=3.) for(double v:{1.,3.,5.}) { const RailPoint p=RailAt(s.at+u); const double e=s.side*(Rail::Edge+v); add(std::string("spoor: platform of ")+s.name,p.x-std::sin(p.yaw)*e,p.y+std::cos(p.yaw)*e,p.z+Rail::Floor); }
        if(const RailDeck* d=RailDeckAt(int(i))) {
            const auto at=[&](const char* what,double u,double v,double z) { const Waypoint p=d->At(u,v,z); add(std::string("spoor: ")+what+" of "+s.name,p.x,p.y,p.z); };
            at("foot of the stairs",d->foot.x,d->foot.y,d->foot.z); at("foot of the lift",d->lift.x,d->lift.y,d->lift.z); for(const auto& p:d->panels) at("deck",p.u+2.7,p.v+2.4,d->top);
        }
    }
    for(const auto& p:koepel::Boats()) add("gevel: a boat of the white town",p.x,p.y,-.1);
    for(const auto& f:lagune::Jetties()) walk("gevel: a jetty of the lagoon",f.line);
    for(const auto& f:regenboog::Works().jetties) walk("gevel: a jetty of the rainbow village",f.line);
    for(const auto& p:wijk::Steden) add(std::string("stad: ")+p.name,p.x,p.y,p.z);
    for(const auto& p:tocht::Kern::Beginnen()) add("tocht: a place to begin",p.at.x,p.at.y,p.at.z-p.hoog);
    for(const auto& f:Aarde::Ends) for(int k=0;k<9;k++) { const double r=k?1.:0.; add("werf: the mouth of the pipe through the earth",f.x+r*std::cos(k*.7854),f.y+r*std::sin(k*.7854),f.z); }
    for(const Spot& s:Atlas::Spots()) add(std::string("map: ")+s.name,s.x,s.y,s.floor>-90.?s.floor:Surface(s.x,s.y));
    for(const Spot3& s:g->spots) add(std::string("to do: ")+s.id,s.x,s.y,s.z);
    for(const Pickup& p:g->pickups) add("something to pick up",p.x,p.y,p.z);
    for(const Chute& c:g->chutes) for(const Waypoint& p:{c.line.front(),c.line.back()}) add(std::string("end of ")+c.id,p.x,p.y,p.z);
    return all;
}
}
