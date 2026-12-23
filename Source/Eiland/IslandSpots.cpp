// What there is to find on the archipelago since it became one: the far lands, the hamlets, the squares of both cities, the bridges and the wonders of
// nature. No engine types. Nobody writes a coordinate here that somebody else already keeps: a hamlet is asked of gevel, a square of wijk, a bridge of
// the road it lies in, a wonder of whoever found its spot. What is not in the world (yet) is not on the map either.
// Each place says where he comes to stand and which way he looks: a few steps before it, on dry level ground, with the thing itself in front of him.
#include "IslandAtlas.h"
#include "IslandCityPlaces.h"
#include "IslandLavaStroom.h"
#include "IslandShape.h"
#include "IslandSites.h"
#if __has_include("IslandHamlets.h")
#include "IslandHamlets.h"
#endif
#if __has_include("IslandNoordHart.h")
#include "IslandNoordHart.h"
#endif
#if __has_include("IslandZuidHart.h")
#include "IslandZuidHart.h"
#endif
#if __has_include("IslandKabel.h")
#include "IslandKabel.h"
#endif
#include <algorithm>
#include <array>
#include <cstring>
#include <string>

namespace island
{
namespace
{
constexpr double Turn=6.283185307179586;
constexpr double Dry=2.405;     // the game never puts him down lower than this: above the beach (Refuge::Stands in IslandSim.cpp), but on the first good spot farther on
// How good a spot is to stand on: 0 flat and dry, larger the steeper it is, and very large when it is wet or lies at another height than `level`.
double Rough(double x,double y,double level,double apart)
{
    const double z=Terrain(x,y); if(z<1.4) return 1.e6;
    for(const Basin& l:shape::Tarns()) if(z<l.level+.15 && std::hypot((x-l.x)/(l.halfX+3.),(y-l.y)/(l.halfY+3.))<1.) return 1.e6;       // in a lake with a level of its own
    if(stroom::InLake(x,y,3.)) return 1.e6;       // nor in the lava of the crater, where he would bounce away at once
    double worst=0.;
    for(int k=0;k<8;k++) { const double q=Terrain(x+3.*std::cos(k*Turn/8.),y+3.*std::sin(k*Turn/8.)); if(q<.9) return 1.e6; worst=std::max(worst,std::abs(q-z)/3.); }
    return worst+(z<Dry?.3:0.)+std::max(0.,std::abs(z-level)-apart)*.12;
}
// The nearest spot round something, `from` to `far` metres away, where the game really puts him down. None: false, and nothing changes.
template<class Free> bool Nearest(double x,double y,double from,double far,double& bx,double& by,const Free& free)
{
    for(double r=from;r<=far;r+=5.) {
        double least=.24; bool found=false; const int around=std::max(12,int(r*1.5));
        for(int i=0;i<around;i++) { const double px=x+r*std::cos(i*Turn/around),py=y+r*std::sin(i*Turn/around); if(!free(px,py)) continue; const double q=Rough(px,py,Terrain(px,py),1.); if(q<least) { least=q; bx=px; by=py; found=true; } }
        if(found) return true;
    }
    return false;
}
// A few steps before something: on the side `side` when that is good enough (radians; above 9: any side), else on the best of all sides.
Spot Before(const char* name,double x,double y,double away,Sort sort,int rank,int mark,double side=99.)
{
    double best=1.e9,bx=x,by=y; const double level=std::max(1.,Terrain(x,y));
    for(double r:{away,away*1.4,away*.7}) {
        for(int k=0;k<24;k++) {
            const double a=k*Turn/24.,px=x+r*std::cos(a),py=y+r*std::sin(a);
            double cost=Rough(px,py,level,away*.3)+std::abs(r-away)*.02;
            if(side<9.) cost+=(1.-std::cos(a-side))*.22;
            if(cost<best) { best=cost; bx=px; by=py; }
        }
        if(best<.2) break;
    }
    // In the sea, or in a lake: from the nearest shore. When there is none within sight, it is not on the map (no number).
    if(best>1.e5 && !Nearest(x,y,away,420.,bx,by,[](double,double) { return true; })) mark=-1;
    Spot s{name,bx,by,sort,-1}; s.rank=rank; s.mark=mark; s.yaw=std::atan2(y-by,x-bx); s.lookX=x; s.lookY=y;
    return s;
}
// The nearest dry and level ground: the far lands have no spot of their own that somebody keeps.
Spot Ashore(const char* name,double x,double y,double lookX,double lookY,Sort sort,int mark)
{
    double bx=x,by=y; bool found=false;
    for(double r=0.;r<=900. && !found;r+=r<200.?25.:60.) {
        double least=.24; const int around=r>0.?std::max(8,int(r/14.)):1;
        for(int i=0;i<around;i++) { const double px=x+r*std::cos(i*Turn/around),py=y+r*std::sin(i*Turn/around),q=Rough(px,py,Terrain(px,py),1.); if(q<least) { least=q; bx=px; by=py; found=true; } }
    }
    Spot s{name,bx,by,sort,-1}; s.mark=mark; s.yaw=std::atan2(lookY-by,lookX-bx); s.lookX=lookX; s.lookY=lookY;
    return s;
}
#if __has_include("IslandHamlets.h")
void Hamlets(std::vector<Spot>& out)
{
    int k=0;
    for(const hamlet::Place& h:hamlet::Places()) {
        const int mark=64+k++; if(mark>=96) break;
        // He comes in over a path, and sees the square with the houses round it.
        double best=1.e9,bx=h.x+9.,by=h.y;
        for(const auto& path:hamlet::Paths()) for(const Waypoint& w:path) {
            const double d=std::hypot(w.x-h.x,w.y-h.y); if(d<6. || d>16.) continue;
            double free=1.e9; for(const hamlet::House& b:hamlet::Houses()) if(std::hypot(b.x-w.x,b.y-w.y)<30.) free=std::min(free,std::hypot(b.x-w.x,b.y-w.y));
            const double cost=std::abs(d-10.)+std::max(0.,9.-free)*2.+Rough(w.x,w.y,h.z,2.)*6.; if(cost<best) { best=cost; bx=w.x; by=w.y; }
        }
        // A hamlet on the beach lies too low to be put down in: then from the nearest higher ground, with the houses before him.
        if(Terrain(bx,by)<Dry) Nearest(h.x,h.y,7.,170.,bx,by,[](double px,double py) { for(const hamlet::House& b:hamlet::Houses()) if(std::hypot(b.x-px,b.y-py)<9.) return false; return true; });
        // Two names are those of a harbour as well: the houses there are the village.
        bool twice=false; for(const Spot& s:out) twice|=!std::strcmp(s.name,h.name);
        static std::array<std::string,32> own; std::string& name=own[size_t(mark-64)]; name=twice?std::string("Dorpje ")+h.name:h.name;
        Spot s{name.c_str(),bx,by,Sort::Town,-1}; s.rank=1; s.mark=mark; s.yaw=std::atan2(h.y-by,h.x-bx); s.lookX=h.x; s.lookY=h.y; out.push_back(s);
    }
}
#endif
void CitySquares(std::vector<Spot>& out)
{
    static constexpr struct { const char* at; const char* name; Sort sort; double away; } List[]={
        {"oud/Markt","Marktplein",Sort::Town,16.},{"oud/Kerkplein","Kerkplein",Sort::Town,17.},{"oud/Burchtplein","Burchtplein",Sort::Fun,17.},{"oud/Vismarkt","Vismarkt",Sort::Town,15.},{"oud/Stadspark","Oude Stadspark",Sort::Nature,16.},
        {"nieuw/Waterplein","Waterplein",Sort::Town,18.},{"nieuw/Havenplein","Havenplein",Sort::Town,18.},{"nieuw/Kaapplein","Kaapplein",Sort::Town,16.},{"nieuw/Stadspark","Stadspark",Sort::Nature,20.},{"nieuw/Zonnepark","Zonnepark",Sort::Nature,20.}};
    int mark=96;
    for(const auto& q:List) { const wijk::Stek* s=wijk::Find(q.at); if(s) if(const Spot at=Before(q.name,s->x,s->y,q.away,q.sort,1,mark);at.mark>=0) out.push_back(at); mark++; }
}
void Bridges(std::vector<Spot>& out)
{
    // Stored by name: the roads may be laid out again. A tunnel is seen from its mouth, a bridge from its bank.
    static constexpr const char* Known[]={"De Krabbenbrug","De Zeesterbrug","De Kwallenbrug","De Palmenbrug","De Schildpadbrug","De Dolfijnenbrug","De Raketbrug","De Racebrug","De Havikstunnel","De Trollentunnel","Het Fjordviaduct","De Fjordbrug",
        "Het Reuzenviaduct","Het Goudviaduct","De Walvistunnel","De Wadweg","De Schelpenbrug","De Bergtunnel","De Dassentunnel","De Drakenbrug"};
    for(const RoadSpan& span:RoadSpans()) {
        int which=-1; for(int k=0;k<int(std::size(Known));k++) if(!std::strcmp(Known[k],span.name)) which=k;
        if(which<0 || span.look==3) continue;                                   // the rope bridge was on the map already
        const CountryRoad& way=CountryRoads()[size_t(span.way)]; const double mid=(span.from+span.to)*.5,all=RoadLength(way);
        // From the end where the road leaves him the most room, on the verge beside it, thirty steps before it begins.
        double best=1.e9; Spot s{};
        for(int end=0;end<2;end++) for(double back:{16.,26.,38.}) for(double beside:{-1.,1.}) {
            const double at=end?span.to+back:span.from-back; if(at<6. || at>all-6.) continue;
            double yaw=0.; const Waypoint w=RoadAt(way,at,&yaw); if(RoadSpanAt(span.way,at)) continue;
            const double x=w.x-std::sin(yaw)*beside*(way.half+2.6),y=w.y+std::cos(yaw)*beside*(way.half+2.6),cost=Rough(x,y,w.z,1.5)+back*.004;
            if(cost>=best) continue;
            const Waypoint to=span.look==2?RoadAt(way,end?span.to:span.from):RoadAt(way,mid);
            best=cost; s=Spot{span.name,x,y,Sort::Car,-1}; s.rank=2; s.mark=128+which; s.yaw=std::atan2(to.y-y,to.x-x); s.lookX=to.x; s.lookY=to.y;
        }
        if(best<1.) { if(!std::strncmp(s.name,"De ",3)) s.name+=3; else if(!std::strncmp(s.name,"Het ",4)) s.name+=4; out.push_back(s); }
    }
}
#if __has_include("IslandKabel.h")
// The giraffes with the zip lines (IslandKabel.h). Of the fifteen he can travel to three; the others are drawn on the map. He arrives at the lift, with the giraffe before him.
void Giraffes(std::vector<Spot>& out)
{
    static constexpr struct { int which; const char* name; int mark; } List[]={{0,"Stadsgiraf",179},{7,"Havengiraf",180},{11,"Heuvelgiraf",181}};
    const auto posts=kabel::Posts();
    for(const auto& q:List) if(q.which<int(posts.size())) {
        const kabel::Post& p=posts[size_t(q.which)]; Spot s{q.name,p.x+std::cos(p.yaw)*8.,p.y+std::sin(p.yaw)*8.,Sort::Fun,-1};
        s.rank=1; s.mark=q.mark; s.lookX=p.x; s.lookY=p.y; s.yaw=std::atan2(p.y-s.y,p.x-s.x); out.push_back(s);
    }
}
#endif
// One wonder of each kind, the one nearest to where it lay when this was written. Who found the spots keeps them (IslandNoordPlekken.inl, IslandZuidPlekken.inl).
template<class List> void Wonder(std::vector<Spot>& out,const List& all,const char* model,const char* name,double x,double y,double away,Sort sort,int mark,double front=99.)
{
    // The one nearest to where it used to stand, however far that is: when a landscape moves, its place goes along and does not fall off the map.
    double least=1.e9; int best=-1;
    for(size_t i=0;i<all.size();i++) if(!std::strcmp(all[i].name,model)) if(const double d=std::hypot(all[i].x-x,all[i].y-y);d<least) { least=d; best=int(i); }
    if(best<0) return;
    // front: where its face is, seen from the way the model looks; then he comes to stand before it when the ground lets him.
    if(const Spot at=Before(name,all[size_t(best)].x,all[size_t(best)].y,away,sort,2,mark,front<9.?std::remainder(all[size_t(best)].yaw+front,Turn):99.);at.mark>=0) out.push_back(at);
}
}

void FarSpots(std::vector<Spot>& out)
{
    // ---- The far lands: whole landscapes, on the map from the very beginning. (96 + 10 squares, so these begin at 106.)
    out.push_back(Ashore("Duizend Rotsen",-2900.,2150.,-2700.,2450.,Sort::Beach,106));
    out.push_back(Ashore("Zoutmeer",2524.,-2500.,2640.,-2490.,Sort::Nature,107));
    out.push_back(Ashore("Het Wad",-2050.,-860.,-2200.,-1080.,Sort::Beach,108));
    // On the edge along the road: into the middle of the swamp no car goes and no boat.
    out.push_back(Ashore("Delta",2968.,-1000.,3190.,-880.,Sort::Nature,109));
    out.push_back(Ashore("Oude Vuurberg",3080.,2700.,3080.,2500.,Sort::Nature,110));
    out.push_back(Ashore("Reuzenbos",-2700.,-2720.,-2690.,-2675.,Sort::Nature,111));
    out.push_back(Ashore("Rode Kloof",2060.,-2230.,2120.,-2140.,Sort::Nature,112));
    out.push_back(Ashore("Bloesemdal",-1960.,-300.,-1900.,-260.,Sort::Nature,113));
    out.push_back(Ashore("Bergtop",at::top.X(-260.),at::top.Y(-2400.)+14.,at::top.X(-260.)+200.,at::top.Y(-2400.)+400.,Sort::Nature,114));
    out.push_back(Ashore("Savanne",3080.,740.,2955.,622.,Sort::Nature,115));
#if __has_include("IslandHamlets.h")
    Hamlets(out);
#endif
#if __has_include("IslandKabel.h")
    Giraffes(out);
#endif
    CitySquares(out);
    Bridges(out);
    // Where the longest river begins and the rings lie: he looks at the water. (190: vorm)
    { double looks=0.; const Waypoint q=shape::DuckStart(&looks); Spot at{"Eendenrivier",q.x,q.y,Sort::Swim,-1}; at.rank=1; at.mark=190; at.yaw=looks; at.lookX=q.x+8.*std::cos(looks); at.lookY=q.y+8.*std::sin(looks); out.push_back(at); }
#if __has_include("IslandNoordHart.h")
    {
        const auto& n=noord::Wonders();
        Wonder(out,n,"ijs_grot","IJsgrot",-920.,-1865.,14.,Sort::Nature,148); Wonder(out,n,"ijs_mammoet","Mammoet",-1233.,-2028.,11.,Sort::Nature,149);
        Wonder(out,n,"bot_walvis","Walvisbotten",4238.,-2312.,18.,Sort::Nature,150); Wonder(out,n,"tree_reus_hol","Holle Reus",-2672.,-2682.,16.,Sort::Nature,151);
        Wonder(out,n,"stone_hunebed","Hunebed",-2652.,-411.,11.,Sort::Nature,152); Wonder(out,n,"ijs_val","IJswaterval",-629.,-2243.,20.,Sort::Nature,153);
        Wonder(out,n,"tree_boot","Boomboot",-2441.,-442.,13.,Sort::Nature,154); Wonder(out,n,"mushroom_kring","Paddenstoelen",-2716.,-2693.,8.,Sort::Nature,155);
        Wonder(out,n,"tree_eik_oud_a","Oude Eik",-2643.,406.,18.,Sort::Nature,156); Wonder(out,n,"trunk_burcht","Beverburcht",-2135.,-374.,14.,Sort::Nature,157);
        Wonder(out,n,"tree_blauweregen","Bloemendak",-1970.,-319.,10.,Sort::Nature,158); Wonder(out,n,"trunk_wrak","Scheepsribben",-1967.,-1041.,16.,Sort::Beach,159);
    }
#endif
#if __has_include("IslandZuidHart.h")
    {
        const auto& z=zuid::Wonders();
        Wonder(out,z,"geiser","Geiser",1139.,2530.,17.,Sort::Nature,160); Wonder(out,z,"warm_a","Regenboogbron",875.,2637.,17.,Sort::Swim,161);
        Wonder(out,z,"oase","Oase",2836.,-1284.,20.,Sort::Swim,162); Wonder(out,z,"zingt","Zingend Duin",3380.,-1713.,24.,Sort::Nature,163);
        Wonder(out,z,"stone_rots_tempel","Tempel",-1483.,-39.,22.,Sort::Nature,164); Wonder(out,z,"tree_baobab_hol","Baobab",3162.,883.,15.,Sort::Nature,165);
        Wonder(out,z,"stone_rots_troon","Leeuwenrots",2955.,622.,22.,Sort::Nature,166); Wonder(out,z,"stone_rots_hoofd","Lachend Hoofd",-1505.,692.,12.,Sort::Nature,167,0.);
        Wonder(out,z,"stone_rots_basalt_a","Steenorgel",1156.,2240.,16.,Sort::Nature,168); Wonder(out,z,"stone_rots_lavabuis","Lavabuis",367.,2247.,14.,Sort::Nature,169);
        Wonder(out,z,"cenote","Diepe Put",2557.,811.,16.,Sort::Swim,170); Wonder(out,z,"gat","Blauwe Gat",4536.,3867.,40.,Sort::Swim,171);
        Wonder(out,z,"stone_rots_zaal","Zonnezaal",-2196.,2854.,40.,Sort::Swim,172); Wonder(out,z,"stone_rots_karst_boog","Zeepoort",-2146.,2279.,40.,Sort::Swim,173);
    }
#endif
}
}
