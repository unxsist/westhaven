#include "IslandCityPlan.h"
#include "IslandCityPlaces.h"
#ifdef WIJK_PLEKKEN
#include <fstream>
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string_view>

// Where the buildings of the towns stand. They follow their street: every front stands on the edge of the pavement and
// turns with it, and nothing stands in a street, a canal, a square or in the sea. What kind of house comes where depends on the place:
// how near the heart, how near the water, how steep the hill. So the same rules build a town on any land.
namespace island
{
double WildLand(double x,double y);
namespace wijk
{
namespace
{
constexpr double Pi=3.141592653589793;
struct Dice {
    uint32_t seed;
    double Next() { seed=1664525u*seed+1013904223u; return (seed>>8)*(1./16777216.); }
    int Of(int a,int b) { return a+int(Next()*(b-a+1)*.999999); }
};
// most: no more than so many in one town (0: as many as the dice want). row: shoulder to shoulder with its neighbours. An empty name is a house of the kit.
struct Model { const char* name; double front,depth; int weight,most=0; bool row=false; };
struct List { const Model* at; int many; double back,room,gap; int least,storeys; double homes; bool gables; };      // back: metres behind the pavement; room: between two of them

// ---- The old towns.
constexpr Model Kade[]={{"gevel/Kade1",7.,10.,4,0,true},{"gevel/Kade2",8.4,10.,3,3,true},{"gevel/Kade3",6.2,10.,4,0,true},{"",7.2,8.6,6,0,true},{"gevel/Gracht4",6.2,8.6,2,0,true},{"gevel/Gracht6",5.4,8.6,2,0,true}};
constexpr Model Laag[]={{"",7.6,8.6,16,0,true},{"gevel/Gracht1",5.8,8.6,2,0,true},{"gevel/Gracht2",6.6,8.6,2,0,true},{"gevel/Gracht3",7.4,8.6,2,0,true},{"gevel/Gracht4",6.2,8.6,2,0,true},{"gevel/Gracht5",7.,8.6,2,0,true},
    {"gevel/Gracht6",5.4,8.6,2,0,true},{"gevel/Heren1",11.4,8.6,2,6,true},{"gevel/Heren2",9.6,8.6,2,8,true}};
constexpr Model Berg[]={{"gevel/Berg1",5.6,8.4,3,0,true},{"gevel/Berg2",6.4,8.4,3,0,true},{"gevel/Berg3",7.2,8.4,3,0,true},{"gevel/Berg4",5.2,8.4,3,0,true},{"gevel/Berg5",8.,8.4,3,0,true},{"gevel/Berg6",6.8,8.4,3,0,true},{"",7.2,8.6,5,0,true}};
constexpr Model Stap[]={{"gevel/Stap1",8.,15.,3,0,true},{"gevel/Stap2",10.,16.,3,0,true},{"gevel/Berg2",6.4,8.4,1,0,true},{"gevel/Berg5",8.,8.4,1,0,true}};
constexpr Model Villa[]={{"building/house_1880_villa_a",15.4,14.8,3},{"building/house_1930_detached_a",14.8,11.8,3},{"building/house_1930_semi_a",15.4,15.2,2},{"building/house_villa_a",13.4,7.4,3},
    {"building/house_1925_council_a",15.4,14.8,2},{"building/house_1930_semi_b",15.4,15.2,2},{"building/house_cottage_c",6.9,7.4,2},{"building/house_timber_a",6.9,5.9,2},{"building/house_cottage_a",6.4,5.9,2},{"gevel/Berg3",7.2,8.4,2},{"gevel/Berg5",8.,8.4,2}};
// ---- The new city: offices and flats along its wide streets, flats and town houses in the others, and houses with a garden at its edge.
constexpr Model Wide[]={{"building/office_2005_glass_a",30.9,21.9,2,3},{"building/office_2040_a",30.9,20.4,2,3},{"building/office_2032_white_a",31.9,23.4,2,3},{"building/flats_2015_colour_a",31.4,14.9,2},
    {"building/flats_2038_colour_a",31.4,14.9,2},{"building/flats_2020_colour_b",21.9,14.4,2},{"building/building_2050_apartments_a",15.4,13.9,2},{"building/flats_2035_infill_a",14.4,13.9,2},{"building/building_2050_corner_a",15.4,7.4,2},
    {"gevel/Golf",31.4,14.9,4,7},{"gevel/Kleur",31.4,14.9,4,7},{"gevel/Trap",21.9,14.4,4,8},{"gevel/Bocht",15.4,13.9,4,8},{"gevel/Vin",30.9,21.9,3,5}};
constexpr Model Mid[]={{"building/flats_2000_row_a",23.4,14.9,2},{"building/house_2005_town_a",18.9,11.4,2},{"building/flats_2000_infill_a",15.4,13.9,2},{"building/flats_2035_row_a",22.4,13.9,3},{"building/house_2040_row_a",18.4,13.9,3},
    {"building/building_2050_terrace_a",15.4,6.9,3},{"building/flats_2035_infill_a",14.4,13.9,2},{"building/building_2050_infill_a",7.4,6.9,2},{"gevel/Rijhuis",18.9,11.4,5},{"gevel/Bocht",15.4,13.9,2,4},{"",7.6,8.6,5,0,true}};
constexpr Model Winkel[]={{"",7.8,8.6,20,0,true},{"gevel/Bocht",15.4,13.9,2,4},{"building/building_2050_infill_a",7.4,6.9,2},{"gevel/Trap",21.9,14.4,2,4}};
constexpr Model Yard[]={{"building/house_2012_semi_a",14.4,9.9,3},{"building/house_2005_detached_a",6.9,6.9,2},{"building/house_2032_solar_a",6.9,5.9,3},{"building/house_2040_detached_a",10.9,8.4,3},{"building/house_1995_a",13.9,9.9,2},
    {"building/house_1985_detached_a",13.9,9.4,2},{"gevel/Rijhuis",18.9,11.4,2}};

struct Rect { double x,y,ux,uy,hu,hv; };     // the middle, the way of its front, and half its sizes
Rect RectOf(double x,double y,double yaw,double front,double depth)
{
    const double c=std::cos(yaw),s=std::sin(yaw);
    return {x-c*depth*.5,y-s*depth*.5,-s,c,front*.5,depth*.5};
}
// How deep two of them lie in each other; below zero there is room between them.
double Overlap(const Rect& a,const Rect& b)
{
    double least=1.e9;
    const double dx=b.x-a.x,dy=b.y-a.y;
    for(const Rect* r:{&a,&b}) for(int k=0;k<2;k++) {
        const double nx=k?-r->uy:r->ux,ny=k?r->ux:r->uy;
        const auto reach=[&](const Rect& q) { return q.hu*std::abs(q.ux*nx+q.uy*ny)+q.hv*std::abs(-q.uy*nx+q.ux*ny); };
        least=std::min(least,reach(a)+reach(b)-std::abs(dx*nx+dy*ny));
    }
    return least;
}

// The roads that come in from the country, with their verges, as far as the edge of the zone.
Rect Way_(const Approach& a,double verge) { return {a.x+std::cos(a.yaw)*80.,a.y+std::sin(a.yaw)*80.,std::cos(a.yaw),std::sin(a.yaw),80.,a.half+verge}; }

// The line of the two jumps: off the ramp, over the water and down in the landing street. No house stands there, not even to close the end of a street.
std::vector<Rect> Flights(const Plan& p)
{
    std::vector<Rect> out;
    const auto lay=[&](const char* name,double from,double to,double half) {
        const Stek* k=Find(name);
        if(!k || k->x<p.x0 || k->x>p.x1 || k->y<p.y0 || k->y>p.y1) return;
        const double c=std::cos(k->yaw),s=std::sin(k->yaw),m=(from+to)*.5;
        out.push_back({k->x+c*m,k->y+s*m,-s,c,half,(to-from)*.5});
    };
    lay("nieuw/sprong",-10.,12.,7.1); lay("nieuw/sprong",12.,170.,9.);
    lay("oud/sprong",-10.,12.,7.1); lay("oud/sprong",12.,122.,4.6);
    return out;
}

struct Builder {
    const Plan& plan;
    std::vector<Lot> lots;
    std::vector<Rect> rects;
    std::map<std::string_view,int> made;       // how many of each model there are by now
    static constexpr double Cell=40.;
    int nx,ny;
    std::vector<std::vector<int>> grid;
    std::vector<Waypoint> rail;                 // the railway through the town, on its viaduct
    std::vector<Rect> flights;
    explicit Builder(const Plan& p):plan(p),nx(int((p.x1-p.x0)/Cell)+1),ny(int((p.y1-p.y0)/Cell)+1),grid(size_t(nx)*size_t(ny)) { rail=Rails(p); flights=Flights(p); }
#ifndef WIJK_PLEKKEN
    static std::vector<Waypoint> Rails(const Plan& p)
    {
        static constexpr double InTown[][3]={
        #include "IslandCityRails.inl"
        };
        std::vector<Waypoint> out;
        for(const auto& q:InTown) if(q[0]>p.x0-20. && q[0]<p.x1+20. && q[1]>p.y0-20. && q[1]<p.y1+20.) out.push_back({q[0],q[1],q[2]});
        return out;
    }
#else
    // The place finder runs without the railway's own code: plan/railkaart wrote the line down for it.
    static std::vector<Waypoint> Rails(const Plan& p)
    {
        std::vector<Waypoint> out; std::ifstream in("plan/land/rail.path"); Waypoint q;
        while(in>>q.x>>q.y>>q.z) if(q.x>p.x0-20. && q.x<p.x1+20. && q.y>p.y0-20. && q.y<p.y1+20.) out.push_back(q);
        return out;
    }
#endif
    // Trains pass overhead, not through a bedroom: eleven metres free on both sides of the line.
    static constexpr double Trains=11.;
    bool Track(double x,double y,double reach) const { for(const Waypoint& q:rail) if((q.x-x)*(q.x-x)+(q.y-y)*(q.y-y)<reach*reach) return true; return false; }

    template<class Do> void Near(double x,double y,double reach,Do&& what) const {
        const int i0=std::clamp(int((x-reach-plan.x0)/Cell),0,nx-1),i1=std::clamp(int((x+reach-plan.x0)/Cell),0,nx-1);
        const int j0=std::clamp(int((y-reach-plan.y0)/Cell),0,ny-1),j1=std::clamp(int((y+reach-plan.y0)/Cell),0,ny-1);
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) for(int k:grid[size_t(j)*size_t(nx)+size_t(i)]) what(k);
    }
    // May something stand here? `touch`: how far it may stand in its neighbour, for rows in a bend. `space`: room round it.
    bool Free(const Rect& r,double touch,double space,bool inPark=false) const
    {
        // The cheap questions first: most places are taken already.
        const double c=r.ux,s=r.uy,big=std::hypot(r.hu,r.hv);
        bool free=true;
        Near(r.x,r.y,big+36.,[&](int k) { if(free && Overlap(r,rects[size_t(k)])>(lots[size_t(k)].kind==Build::Row || lots[size_t(k)].kind==Build::Gate?touch:std::min(touch,-space))) free=false; });
        if(!free) return false;
        for(const Approach& a:Approaches) if(Overlap(r,Way_(a,4.5))>0.) return false;
        for(const Rect& f:flights) if(Overlap(r,f)>0.) return false;
        const bool train=Track(r.x,r.y,big+Trains);
        std::vector<const Patch*> open;
        if(!inPark) for(const Patch& p:plan.patches) if(std::hypot(p.x-r.x,p.y-r.y)<200.+big) open.push_back(&p);
        const int nu=std::max(2,int(std::ceil(r.hu/2.2))),nv=std::max(2,int(std::ceil(r.hv/2.2)));
        for(int i=-nu;i<=nu;i++) for(int j=-nv;j<=nv;j++) {
            if(std::abs(i)!=nu && std::abs(j)!=nv) continue;
            const double u=i*r.hu/nu,v=j*r.hv/nv,x=r.x+c*u-s*v,y=r.y+s*u+c*v;
            if(x<plan.x0+12. || x>plan.x1-12. || y<plan.y0+12. || y>plan.y1-12.) return false;
            if(Clear(plan,x,y,6.)<.05) return false;
            if(train && Track(x,y,Trains)) return false;
            // Along a canal the houses stand on the quay; and never in the sea or on the beach.
            if(Canalside(plan,x,y,24.)<10.5 || WildLand(x,y)<1.3) return false;
            for(const Patch* p:open) if(std::hypot(p->x-x,p->y-y)<200. && Inside(p->edge,x,y)) return false;
        }
        return free;
    }
    // How the ground lies under it, against its floor: the lowest and the highest place.
    struct Lie { double low,high; };
    static Lie Under(const Rect& r,double floor)
    {
        Lie l{1.e9,-1.e9};
        for(int i=-2;i<=2;i++) for(int j=-2;j<=2;j++) { const double h=Level(r.x+r.ux*r.hu*i*.5-r.uy*r.hv*j*.5,r.y+r.uy*r.hu*i*.5+r.ux*r.hv*j*.5)-floor; l.low=std::min(l.low,h); l.high=std::max(l.high,h); }
        return l;
    }
    // A door that he can walk in at: no step higher than his knee, and not under the pavement.
    static bool Door(const Lot& l) { const double d=l.z-Level(l.x+std::cos(l.yaw)*.6,l.y+std::sin(l.yaw)*.6); return d<.7 && d>-.55; }
    void Put(Lot l)
    {
        const Rect r=RectOf(l.x,l.y,l.yaw,l.front,l.depth);
        // It stands level, on a foot that reaches the lowest ground under it.
        l.low=std::max(0.,-Under(r,l.z).low);
        const int id=int(lots.size());
        lots.push_back(l); rects.push_back(r); made[l.name]++;
        const int i=std::clamp(int((r.x-plan.x0)/Cell),0,nx-1),j=std::clamp(int((r.y-plan.y0)/Cell),0,ny-1);
        grid[size_t(j)*size_t(nx)+size_t(i)].push_back(id);
    }
    // The front of a building of this width along a street: on the edge of the pavement, or `back` metres behind it.
    static bool Front(const Street& s,int side,double from,double wide,double back,Lot& l)
    {
        const double off=(s.half+s.walk+.15+back)*side;
        const auto on=[&](double at) { const Waypoint q=s.At(at); const double a=s.Yaw(at); return Waypoint{q.x-off*std::sin(a),q.y+off*std::cos(a),q.z}; };
        // Its two corners lie on the line of the fronts, as far apart as it is wide.
        const Waypoint a=on(from);
        double to=from+wide;
        for(int k=0;k<6;k++) { const Waypoint b=on(to); to+=(wide-std::hypot(b.x-a.x,b.y-a.y)); }
        if(to>s.Length() || to<=from) return false;
        const Waypoint b=on(to),m=s.At((from+to)*.5);
        l.x=(a.x+b.x)*.5; l.y=(a.y+b.y)*.5; l.z=m.z;
        // The new models want the highest place of the pavement, and lay their own steps down to the rest of it.
        if(!std::strncmp(l.name,"gevel/",6)) l.z=std::max({m.z,a.z,b.z})-.05;
        l.yaw=std::atan2(b.y-a.y,b.x-a.x)-side*Pi*.5;
        l.front=wide;
        // On the inside of a bend the pavement bulges in front of it: step back that much.
        double out=0.;
        for(int k=1;k<6;k++) { const Waypoint q=on(from+(to-from)*k/6.); out=std::max(out,-((q.x-l.x)*std::cos(l.yaw)+(q.y-l.y)*std::sin(l.yaw))); }
        l.x-=std::cos(l.yaw)*out; l.y-=std::sin(l.yaw)*out;
        return true;
    }
    static double Next(const Street& s,int side,double from,double wide,double back)
    {
        const double off=(s.half+s.walk+.15+back)*side;
        const auto on=[&](double at) { const Waypoint q=s.At(at); const double a=s.Yaw(at); return Waypoint{q.x-off*std::sin(a),q.y+off*std::cos(a),q.z}; };
        const Waypoint a=on(from);
        double to=from+wide;
        for(int k=0;k<6;k++) { const Waypoint b=on(to); to+=(wide-std::hypot(b.x-a.x,b.y-a.y)); }
        return to;
    }
    // A place by its name: a square, a park, a crossing or a street.
    Waypoint Called(const char* name) const
    {
        for(const Patch& p:plan.patches) if(!std::strcmp(p.name,name)) return {p.x,p.y,p.z};
        for(const NameTag& t:plan.called) if(!std::strcmp(t.name,name)) { const Node& n=plan.nodes[size_t(t.node)]; return {n.x,n.y,n.z}; }
        for(const Street& s:plan.streets) if(!std::strcmp(s.name,name)) return s.At(s.Length()*.5);
        Missed(name);
        return {plan.x,plan.y,0.};
    }
    // What the rules ask for and the town does not have: the tool that grows the towns says it aloud.
    void Missed([[maybe_unused]] const char* what) const
    {
#ifdef WIJK_PLEKKEN
        std::printf("%s: nothing found for %s\n",plan.name,what);
#endif
    }
    // One particular building beside a street, as near to (x,y) as there is room. `street`: only beside that one.
    bool At(double x,double y,Model m,Build kind,double back,double within=160.,const char* street=nullptr,int storeys=0)
    {
        struct Try { double d; int k,side; double from; };
        std::vector<Try> all;
        for(size_t k=0;k<plan.streets.size();k++) {
            const Street& s=plan.streets[k];
            if(s.way==Way::Walk || s.calm || (street && std::strcmp(s.name,street))) continue;
            if(x<s.x0-within || x>s.x1+within || y<s.y0-within || y>s.y1+within) continue;
            for(double at=m.front*.5+4.;at<s.Length()-m.front*.5-4.;at+=3.) for(int side:{-1,1}) {
                const Waypoint q=s.At(at); const double a=s.Yaw(at),off=(s.half+s.walk+back+m.depth*.5)*side,d=std::hypot(q.x-off*std::sin(a)-x,q.y+off*std::cos(a)-y);
                if(d<within) all.push_back({d,int(k),side,at-m.front*.5});
            }
        }
        std::sort(all.begin(),all.end(),[](const Try& a,const Try& b) { return a.d<b.d; });
        for(const Try& t:all) {
            Lot l;
            l.name=m.name; l.kind=kind; l.depth=m.depth; l.storeys=storeys; l.street=t.k; l.seed=int(t.from);
            if(!Front(plan.streets[size_t(t.k)],t.side,t.from,m.front,back,l)) continue;
            const Rect r=RectOf(l.x,l.y,l.yaw,l.front,l.depth);
            if(!Free(r,-1.,3.)) continue;
            const Lie lie=Under(r,l.z);
            if(lie.low<-3.4 || lie.high>1.6) continue;
            Put(l);
            return true;
        }
        Missed(m.name);
        return false;
    }
    bool At(const char* place,Model m,Build kind,double back,double within=160.) { const Waypoint q=Called(place); return At(q.x,q.y,m,kind,back,within); }
    // A building that looks at a square, on the side where there is most room for it.
    bool Facing(const char* square,Model m,Build kind,double wish=99.)
    {
        for(const Patch& p:plan.patches) {
            if(std::strcmp(p.name,square)) continue;
            const size_t n=p.edge.size();
            struct Try { double d; Lot l; };
            std::vector<Try> all;
            for(int k=0;k<72;k++) for(double out=4.;out<70.;out+=1.) {
                // Outwards from its heart until it stands clear of the square.
                const double a=k*Pi/36.; Lot l;
                l.name=m.name; l.kind=kind; l.front=m.front; l.depth=m.depth; l.x=p.x+std::cos(a)*out; l.y=p.y+std::sin(a)*out; l.yaw=a+Pi; l.z=p.z;
                const double sx=-std::sin(a),sy=std::cos(a);
                bool clear=true;
                for(double u=-m.front*.5;u<=m.front*.5+.1 && clear;u+=m.front/8.) clear=!Inside(p.edge,l.x+sx*u,l.y+sy*u);
                if(!clear) continue;
                const Rect r=RectOf(l.x,l.y,l.yaw,l.front,l.depth);
                const Lie lie=Under(r,l.z);
                if(Free(r,-.5,1.) && lie.low>-3.4 && lie.high<1.9) all.push_back({out+(wish<9.?std::abs(std::remainder(a-wish,2.*Pi))*12.:0.)+std::max(0.,lie.high)*4.,l});
                break;
            }
            (void)n;
            if(all.empty()) { Missed(m.name); return false; }
            Put(std::min_element(all.begin(),all.end(),[](const Try& a,const Try& b) { return a.d<b.d; })->l);
            return true;
        }
        Missed(m.name);
        return false;
    }
    // Houses round a square, looking at it.
    void Round(const Patch& p,const List& list)
    {
        Dice dice{5519u};
        const size_t n=p.edge.size();
        double turn=0.;
        for(size_t i=0;i<n;i++) turn+=p.edge[i].x*p.edge[(i+1)%n].y-p.edge[(i+1)%n].x*p.edge[i].y;
        // Along its edge, brushed: a house turns with the piece it stands before.
        std::vector<double> run(n+1,0.);
        for(size_t i=0;i<n;i++) run[i+1]=run[i]+std::hypot(p.edge[(i+1)%n].x-p.edge[i].x,p.edge[(i+1)%n].y-p.edge[i].y);
        const auto on=[&](double s) { s=std::fmod(s+run[n],run[n]); const size_t k=std::clamp<size_t>(size_t(std::upper_bound(run.begin(),run.end(),s)-run.begin()),1,n)-1; const double t=(s-run[k])/std::max(1.e-9,run[k+1]-run[k]); const Waypoint &a=p.edge[k],&b=p.edge[(k+1)%n]; return Waypoint{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,0.}; };
        for(double at=0.;at<run[n]-5.;) {
            const Model& m=Pick(list,dice,nullptr);
            const Waypoint a=on(at),b=on(at+m.front);
            const double dx=b.x-a.x,dy=b.y-a.y,length=std::hypot(dx,dy),out=turn>0.?1.:-1.;
            Lot l;
            l.name=m.name; l.front=m.front; l.depth=m.depth; l.yaw=std::atan2(dx*out,-dy*out); l.x=(a.x+b.x)*.5-std::cos(l.yaw)*.25; l.y=(a.y+b.y)*.5-std::sin(l.yaw)*.25;
            l.seed=dice.Of(0,9999); l.storeys=dice.Of(list.least,list.storeys); l.home=dice.Next()<.1; l.gables=list.gables; l.z=p.z;
            // Not on the bulge of the square.
            for(int k=0;k<14;k++) { bool in=false; for(double u=-.5;u<=.5;u+=.125) in|=Inside(p.edge,l.x-std::sin(l.yaw)*u*l.front,l.y+std::cos(l.yaw)*u*l.front); if(!in) break; l.x-=std::cos(l.yaw)*.3; l.y-=std::sin(l.yaw)*.3; }
            if(length>m.front*.9 && Door(l) && Free(RectOf(l.x,l.y,l.yaw,l.front,l.depth),.6,1.)) { Put(l); at+=m.front; } else at+=1.;
        }
    }
    // Where two streets meet: a house with a round nose, if the corner has the angle of one.
    void Corners()
    {
        for(size_t n=0;n<plan.nodes.size();n++) {
            const Node& node=plan.nodes[n];
            if(node.ring>0. || Far_(node.x,node.y)>.85) continue;
            std::vector<const Arm*> in;
            for(const Arm& a:plan.arms) if(a.node==int(n)) in.push_back(&a);
            if(in.size()<3) continue;
            std::sort(in.begin(),in.end(),[](const Arm* a,const Arm* b) { return a->yaw<b->yaw; });
            for(size_t k=0;k<in.size();k++) {
                const Arm &a=*in[k],&b=*in[(k+1)%in.size()];
                const Street &s=plan.streets[size_t(a.street)],&t=plan.streets[size_t(b.street)];
                double open=std::remainder(b.yaw-a.yaw,2.*Pi); if(open<0.) open+=2.*Pi;
                open*=180./Pi;
                const bool old=plan.kind!=Kind::New;
                const Model m=open>50. && open<72.?Model{"gevel/Punt60",12.,10.4,1}:open>=80. && open<101.?Model{(n+k)%2?"gevel/Hoek1":"gevel/Hoek2",11.,11.,1}:open>108. && open<132.?Model{"gevel/Punt120",13.,9.5,1}:Model{"",0.,0.,0};
                if(m.front<=0. || (!old && Far_(node.x,node.y)>.6)) continue;
                // Where the lines of the two fronts meet.
                const double ca=std::cos(a.yaw),sa=std::sin(a.yaw),cb=std::cos(b.yaw),sb=std::sin(b.yaw),ha=s.half+s.walk+.15,hb=t.half+t.walk+.15,det=ca*sb-sa*cb;
                if(std::abs(det)<.2) continue;
                const double px=-sa*ha,py=ca*ha,qx=sb*hb,qy=-cb*hb,u=((qx-px)*sb-(qy-py)*cb)/det;
                Lot l;
                l.name=m.name; l.kind=Build::Free; l.front=m.front; l.depth=m.depth; l.street=a.street; l.seed=int(n*7+k);
                l.x=node.x+px+ca*(u+m.front*.5+.3); l.y=node.y+py+sa*(u+m.front*.5+.3); l.yaw=std::atan2(-ca,sa);
                l.z=-1.e9;
                for(double e:{-.5,0.,.5}) l.z=std::max(l.z,Level(l.x-std::sin(l.yaw)*e*l.front+std::cos(l.yaw),l.y+std::cos(l.yaw)*e*l.front+std::sin(l.yaw)));
                // The pavement may bulge out before it.
                for(int g=0;g<10 && !Free(RectOf(l.x,l.y,l.yaw,l.front,l.depth),-.2,1.);g++) { l.x-=std::cos(l.yaw)*.15-ca*.1; l.y-=std::sin(l.yaw)*.15-sa*.1; }
                const Rect r=RectOf(l.x,l.y,l.yaw,l.front,l.depth);
                const Lie lie=Under(r,l.z);
                if(Door(l) && Free(r,-.2,1.) && lie.low>-3.4 && lie.high<1.4) Put(l);
            }
        }
    }
    double Far_(double x,double y) const { return std::hypot(x-plan.x,y-plan.y)/std::max(1.,plan.reach); }
    const Model& Pick(const List& list,Dice& dice,const char* last) const
    {
        const auto open=[&](const Model& m) { const auto n=made.find(m.name); return !m.most || n==made.end() || n->second<m.most; };
        int sum=0,pick=0;
        for(int i=0;i<list.many;i++) if(open(list.at[i])) sum+=list.at[i].weight;
        int n=dice.Of(0,std::max(0,sum-1));
        for(int i=0;i<list.many;i++) { if(!open(list.at[i])) continue; if(n<list.at[i].weight) { pick=i; break; } n-=list.at[i].weight; }
        for(int k=0;k<list.many && ((last && *last && !std::strcmp(last,list.at[pick].name)) || !open(list.at[pick]));k++) pick=(pick+1)%list.many;
        return list.at[pick];
    }
    // What is built here: beside this street, on this side of it.
    List Look(const Street& s,const Waypoint& q,double yaw,int side) const
    {
        const double far=Far_(q.x,q.y);
        // How the hill goes behind the houses: metres up over twenty.
        const double off=s.half+s.walk+2.,wx=-std::sin(yaw)*side,wy=std::cos(yaw)*side;
        const double up=(WildLand(q.x+wx*(off+20.),q.y+wy*(off+20.))-Ground-q.z)/20.;
        double water=1.e9;
        for(const Canal& c:plan.canals) for(size_t i=0;i<c.line.size();i+=2) water=std::min(water,std::hypot(c.line[i].x-q.x,c.line[i].y-q.y)-c.half);
        if(plan.kind==Kind::New) {
            if(far<.42) return s.way==Way::Boulevard || s.way==Way::Avenue?List{Wide,int(std::size(Wide)),1.,1.4,.03,3,5,.1,false}:List{Winkel,int(std::size(Winkel)),0.,.4,.02,3,5,.1,false};
            if(s.way==Way::Boulevard || (s.way==Way::Avenue && far<1.)) return {Wide,int(std::size(Wide)),1.6,2.4,.08+.3*std::max(0.,far-.7),2,4,.4,false};
            if(far<.85) return {Mid,int(std::size(Mid)),1.4,1.4,.05,2,4,.7,false};
            return {Yard,int(std::size(Yard)),5.,4.,std::min(.75,.10+1.1*(far-.85)),1,2,1.,false};
        }
        if(s.lane) return {Laag,int(std::size(Laag)),0.,0.,.01,far<.6?2:1,far<.6?3:2,.72,true};
        if(water<34.) return {Kade,int(std::size(Kade)),0.,0.,.02,2,4,.35,true};
        if(far>.95) return {Villa,int(std::size(Villa)),4.6,4.,std::min(.8,.14+1.3*(far-.95)),1,2,1.,true};
        if(up>.22 && s.way!=Way::Avenue) return {Stap,int(std::size(Stap)),0.,0.,.06,2,3,1.,true};
        if(far<.52 && std::abs(up)<.2) return {Laag,int(std::size(Laag)),0.,0.,.02,2,3,.3,true};
        return {Berg,int(std::size(Berg)),0.,0.,.05+.25*std::max(0.,far-.6),1,3,.8,true};
    }
    // On a deck in the air, or in the slope up to it? Nothing stands there.
    bool Aloft(int street,double at) const { for(const Flyover& f:plan.overs) if(f.street==street && at>f.from-34. && at<f.to+34.) return true; return false; }
    void Rows()
    {
        Dice dice{97563u};
        // The wide streets choose first, the alleys take what is left.
        for(int turn=0;turn<4;turn++) for(size_t k=0;k<plan.streets.size();k++) {
            const Street& s=plan.streets[k];
            if(s.steps || (s.calm && !s.lane) || turn!=(s.lane?3:s.way==Way::Boulevard?0:s.way==Way::Avenue?1:s.way==Way::Street?2:-1)) continue;
            for(int side:{-1,1}) {
                int since=0; const char* last="";
                for(double at=1.;at<s.Length()-6.;) {
                    const Waypoint q=s.At(at);
                    if(Aloft(int(k),at)) { at+=4.; since=0; continue; }
                    const List look=Look(s,q,s.Yaw(at),side);
                    if(dice.Next()<look.gap && since>1) { at+=look.back>3.?dice.Of(8,30):4.5; since=0; continue; }
                    bool put=false;
                    for(int attempt=0;attempt<4 && !put;attempt++) {
                        const Model& m=Pick(look,dice,last);
                        Lot l;
                        l.street=int(k); l.seed=dice.Of(0,9999); l.gables=look.gables; l.garden=look.back>3.; l.name=m.name;
                        const bool kit=!*m.name;
                        l.home=dice.Next()<look.homes; l.storeys=dice.Of(look.least,look.storeys);
                        l.kind=m.row?Build::Row:Build::Free;
                        if(kit && since>0 && since%9==5 && !l.garden) l.kind=Build::Gate;
                        l.depth=m.depth;
                        const double wide=kit?(l.kind==Build::Gate?7.8:m.front*(.93+.14*dice.Next())):m.front,room=m.row?0.:look.room;
                        if(!Front(s,side,at+room*.5,wide,look.back,l)) break;
                        const Rect r=RectOf(l.x,l.y,l.yaw,l.front,l.depth);
                        if(!Door(l) || !Free(r,m.row?1.3:-.2,1.)) continue;
                        const Lie lie=Under(r,l.z);
                        const bool stap=!std::strncmp(m.name,"gevel/Stap",10);
                        if(lie.low<-3.5 || lie.high>(stap?5.4:1.7)) continue;
                        Put(l); last=m.name; since++; at=Next(s,side,at+room*.5,wide,look.back)+room*.5; put=true;
                    }
                    if(!put) { at+=.9; since=0; }
                }
            }
        }
    }
    // The tall ones of a skyline: along the wide streets, the tallest nearest to its middle, and with air between them.
    void Skyline(double x,double y,double reach,const Model* list,int many)
    {
        std::vector<Waypoint> up;
        for(int i=0;i<many;i++) {
            struct Try { double d; int k,side; double from; };
            std::vector<Try> all;
            const Model& m=list[i];
            for(size_t k=0;k<plan.streets.size();k++) {
                const Street& s=plan.streets[k];
                if(s.way==Way::Walk || s.calm) continue;
                for(double at=m.front*.5+4.;at<s.Length()-m.front*.5-4.;at+=5.) for(int side:{-1,1}) {
                    const Waypoint q=s.At(at); const double a=s.Yaw(at),off=(s.half+s.walk+2.+m.depth*.5)*side,px=q.x-off*std::sin(a),py=q.y+off*std::cos(a),d=std::hypot(px-x,py-y);
                    if(d>reach) continue;
                    double crowd=0.;
                    for(const Waypoint& u:up) crowd+=std::max(0.,1.-std::hypot(u.x-px,u.y-py)/62.);
                    if(crowd<.35) all.push_back({d+crowd*120.+(s.way==Way::Street?25.:0.),int(k),side,at-m.front*.5});
                }
            }
            std::sort(all.begin(),all.end(),[](const Try& a,const Try& b) { return a.d<b.d; });
            for(const Try& t:all) {
                Lot l;
                l.name=m.name; l.kind=Build::Tower; l.depth=m.depth; l.street=t.k; l.seed=int(t.from);
                if(!Front(plan.streets[size_t(t.k)],t.side,t.from,m.front,2.,l)) continue;
                const Rect r=RectOf(l.x,l.y,l.yaw,l.front,l.depth);
                if(!Free(r,-1.,3.)) continue;
                Put(l); up.push_back({l.x,l.y,0.});
                break;
            }
        }
    }
};

// The things a town has one of come first, then the corners, and then everybody else.
std::vector<Lot> Make(const Plan& plan)
{
    Builder b(plan);
    if(plan.kind==Kind::New) {
        b.At("oost1",{"ziekenhuis",50.,42.,1},Build::Mark,2.,260.);
        b.At("noord1",{"uitkijktoren",40.,40.,1},Build::Mark,3.,260.);
        b.At("eiland",{"gevel/Museum",27.,18.,1},Build::Free,1.5);
        b.At("Waterplein",{"gevel/Theater",22.8,24.,1},Build::Free,1.);
        constexpr Model Tall[]={{"gevel/Naald",29.4,29.4,1},{"gevel/Bol",29.9,29.9,1},{"gevel/Zeil",30.,20.,1},{"gevel/Draai",21.9,21.9,1},{"gevel/Kiezel",24.,24.,1},{"gevel/Tuin",22.4,22.9,1},{"gevel/Terras",22.4,22.9,1},
            {"building/tower_2045_white_a",29.9,30.9,1},{"building/tower_2042_landmark_a",29.9,29.9,1},{"building/tower_2008_glass_c",21.9,21.9,1},{"building/tower_2045_timber_a",21.9,22.9,1},{"building/tower_2005_a",21.9,21.9,1},
            {"building/tower_2024_glass_d",14.4,14.4,1},{"building/tower_2046_timber_b",14.9,14.9,1},{"building/tower_2005_b",20.4,20.4,1},{"building/tower_2040_terrace_a",22.4,22.9,1},{"building/tower_1995_glass_a",22.4,22.9,1},
            {"building/tower_2035_slim_a",14.9,14.9,1},{"building/tower_2000_glass_b",14.4,14.4,1},{"building/tower_2035_mid_a",22.4,22.9,1},{"gevel/Draai",21.9,21.9,1},{"building/tower_2035_slim_a",14.9,14.9,1},{"gevel/Tuin",22.4,22.9,1},
            {"building/farm_2040_vertical_a",20.4,20.4,1}};
        const Waypoint kaap=b.Called("kaap");
        b.Skyline(kaap.x,kaap.y,360.,Tall,int(std::size(Tall)));
        b.At("hart",{"building/mall_2000_a",45.9,33.9,1},Build::Free,3.,300.);
        b.At("w2",{"gevel/Hotel",31.4,20.8,1},Build::Free,2.,300.);
        b.At("kaap",{"building/library_2035_a",20.9,17.9,1},Build::Free,3.,200.);
        b.At("kwest",{"building/block_2040_court_a",45.4,45.4,1},Build::Free,3.,300.);
        b.At("oost1",{"building/school_2025_a",37.4,20.9,1},Build::Free,5.,300.);
        b.At("oost2",{"building/data_2045_hall_a",42.4,29.4,1},Build::Free,5.,300.);
        b.At("noord2",{"building/baths_1968_a",37.9,22.9,1},Build::Free,4.,300.);
        b.At("lag",{"building/leisure_1995_a",38.9,21.9,1},Build::Free,3.,300.);
        b.At("Waterplein",{"building/building_2050_market_a",15.4,14.9,1},Build::Free,1.,200.);
        b.At("noord1",{"building/school_1965_a",45.4,16.4,1},Build::Free,5.,400.);
        b.At("zuido",{"building/block_2040_court_a",45.4,45.4,1},Build::Free,4.,400.);
    } else if(plan.kind==Kind::Old) {
        b.Facing("Kerkplein",{"gevel/Kerk",18.,34.,1},Build::Mark);
        b.Facing("Markt",{"gevel/Stadhuis",31.4,21.8,1},Build::Free);
        b.At("Markt",{"gevel/Markthal",31.4,22.4,1},Build::Free,.6,220.);
        b.At("a",{"politie",44.,30.,1},Build::Mark,2.,420.);
        b.At("Markt",{"gevel/Theater",22.8,24.,1},Build::Free,.6,220.);
        b.At("mw3",{"gevel/Hotel",31.4,20.8,1},Build::Free,.6,260.);
        b.At("mw2",{"gevel/Bioscoop",22.8,28.,1},Build::Free,.6,260.);
        b.At("mw1",{"gevel/Warenhuis",31.4,14.4,1},Build::Free,.6,260.);
        b.At("h1",{"gevel/Bibliotheek",22.8,13.8,1},Build::Free,1.4,260.);
        b.At("h3",{"gevel/School",30.9,15.4,1},Build::Free,4.,260.);
        b.At("Vismarkt",{"gevel/Fabriek",31.4,14.9,1},Build::Free,1.,260.);
        b.At("top",{"molen",14.,14.,1},Build::Mark,6.,300.);
        b.At("s1",{"uitkijktoren",40.,40.,1},Build::Mark,3.,300.);
    }
    const List round=plan.kind==Kind::New?List{Winkel,int(std::size(Winkel)),0.,0.,0.,3,5,.1,false}:List{Laag,int(std::size(Laag)),0.,0.,0.,2,4,.1,true};
    for(const Patch& p:plan.patches) if(p.kind==Field::Square) b.Round(p,round);
    b.Corners();
    b.Rows();
    return std::move(b.lots);
}

std::vector<Opening> Rooms(const Plan& plan,const std::vector<Lot>& lots)
{
    // On a net of five metres: how far is everything? Then the largest circle first, and so on.
    constexpr double Net=5.;
    const int nx=int((plan.x1-plan.x0)/Net),ny=int((plan.y1-plan.y0)/Net);
    std::vector<float> room(size_t(nx)*size_t(ny),0.f);
    Builder b(plan);
    for(const Lot& l:lots) {
        const Rect r=RectOf(l.x,l.y,l.yaw,l.front,l.depth);
        b.lots.push_back(l); b.rects.push_back(r);
        const int i=std::clamp(int((r.x-plan.x0)/Builder::Cell),0,b.nx-1),j=std::clamp(int((r.y-plan.y0)/Builder::Cell),0,b.ny-1);
        b.grid[size_t(j)*size_t(b.nx)+size_t(i)].push_back(int(b.lots.size())-1);
    }
    for(int j=0;j<ny;j++) for(int i=0;i<nx;i++) {
        const double x=plan.x0+(i+.5)*Net,y=plan.y0+(j+.5)*Net;
        double r=Planned(x,y)?std::min(26.,Clear(plan,x,y,60.)):0.;      // the open country is not ours
        if(r>2.) r=std::min({r,Canalside(plan,x,y,40.)-6.,(WildLand(x,y)-1.4)*4.});
        if(r>2.) for(const Patch& p:plan.patches) if(Paved(p.kind) && Inside(p.edge,x,y)) r=0.;
        if(r>2.) for(const Approach& a:Approaches) {
            const Rect w=Way_(a,2.);
            const double u=std::abs((x-w.x)*w.ux+(y-w.y)*w.uy)-w.hu,v=std::abs(-(x-w.x)*w.uy+(y-w.y)*w.ux)-w.hv;
            r=std::min(r,u>0. && v>0.?std::hypot(u,v):std::max(u,v));
        }
        if(r>2.) b.Near(x,y,r+30.,[&](int k) {
            const Rect& q=b.rects[size_t(k)];
            const double u=std::abs((x-q.x)*q.ux+(y-q.y)*q.uy)-q.hu,v=std::abs(-(x-q.x)*q.uy+(y-q.y)*q.ux)-q.hv;
            r=std::min(r,u>0. && v>0.?std::hypot(u,v):std::max(u,v));
        });
        room[size_t(j)*size_t(nx)+size_t(i)]=float(r);
    }
    std::vector<Opening> out;
    for(float least:{16.f,11.f,7.f,4.f}) for(int j=1;j+1<ny;j++) for(int i=1;i+1<nx;i++) {
        const float r=room[size_t(j)*size_t(nx)+size_t(i)];
        if(r<least) continue;
        // A little top of the hill of free room, and not in an earlier circle.
        bool top=true;
        for(int v=-1;v<=1 && top;v++) for(int u=-1;u<=1;u++) top&=room[size_t(j+v)*size_t(nx)+size_t(i+u)]<=r+.01f;
        if(!top && least>4.f) continue;
        const double x=plan.x0+(i+.5)*Net,y=plan.y0+(j+.5)*Net,mine=std::min(double(r),22.);
        bool free=true;
        for(const Opening& o:out) if(std::hypot(o.x-x,o.y-y)<(o.r+mine)*.92) { free=false; break; }
        if(!free) continue;
        bool park=false;
        for(const Patch& p:plan.patches) park|=p.kind==Field::Park && Inside(p.edge,x,y);
        out.push_back({x,y,CityLift(x,y),mine,park});
    }
    return out;
}
}

const std::vector<Lot>& Lots(int town)
{
    static std::vector<std::vector<Lot>> all(static_cast<size_t>(Towns()));
    static std::vector<std::once_flag> once(static_cast<size_t>(Towns()));
    const size_t k=size_t(std::clamp(town,0,Towns()-1));
    std::call_once(once[k],[k] { all[k]=Make(Of(int(k))); });
    return all[k];
}
bool Housed(double x,double y)
{
    if(!Planned(x,y)) return false;
    // A net of three metres, filled once with the feet of all houses.
    constexpr double Net=3.;
    struct Feet { double x0,y0; int nx,ny; std::vector<uint8_t> in; };
    static const std::vector<Feet> all=[] {
        std::vector<Feet> out;
        for(int town=0;town<Towns();town++) {
            const Plan& p=Of(town);
            Feet f{p.x0,p.y0,int((p.x1-p.x0)/Net)+1,int((p.y1-p.y0)/Net)+1,{}};
            f.in.assign(size_t(f.nx)*size_t(f.ny),0);
            for(const Lot& l:Lots(town)) {
                const double c=std::cos(l.yaw),s=std::sin(l.yaw);
                for(double u=-l.front*.5+.7;u<l.front*.5;u+=1.4) for(double v=.7;v<l.depth;v+=1.4) {
                    const int i=int((l.x-s*u-c*v-f.x0)/Net),j=int((l.y+c*u-s*v-f.y0)/Net);
                    if(i>=0 && j>=0 && i<f.nx && j<f.ny) f.in[size_t(j)*size_t(f.nx)+size_t(i)]=1;
                }
            }
            out.push_back(std::move(f));
        }
        return out;
    }();
    const Feet& f=all[size_t(TownAt(x,y))];
    const int i=int((x-f.x0)/Net),j=int((y-f.y0)/Net);
    return i>=0 && j>=0 && i<f.nx && j<f.ny && f.in[size_t(j)*size_t(f.nx)+size_t(i)]!=0;
}
const std::vector<Opening>& Openings(int town)
{
    static std::vector<std::vector<Opening>> all(static_cast<size_t>(Towns()));
    static std::vector<std::once_flag> once(static_cast<size_t>(Towns()));
    const size_t k=size_t(std::clamp(town,0,Towns()-1));
    std::call_once(once[k],[k] { all[k]=Rooms(Of(int(k)),Lots(int(k))); });
    return all[k];
}
}
}
