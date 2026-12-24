#include "IslandZuidHart.h"
#include <span>
#include <unordered_map>
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandSites.h"
#include "IslandCityPlan.h"
#include "IslandRail.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
#include "IslandZuidRots.inl"
}
namespace island::zuid
{
namespace
{
struct Row { const char* name; double x,y,yaw,size; };
constexpr Row Rows[]={
#if __has_include("IslandZuidRocks.inl")
#include "IslandZuidRocks.inl"
#endif
    {nullptr,0.,0.,0.,0.}
};
constexpr Row Heads[]={
#include "IslandZuidKoppen.inl"
    {nullptr,0.,0.,0.,0.}
};
struct Step { char kind; float x,y,z,yaw,size,deep; int8_t skin; };
constexpr Step Steps[]={
#if __has_include("IslandZuidWanden.inl")
#include "IslandZuidWanden.inl"
#endif
    {0,0.f,0.f,0.f,0.f,0.f,0.f,0}
};
}
namespace
{
constexpr Wonder Places[]={
#if __has_include("IslandZuidPlekken.inl")
#include "IslandZuidPlekken.inl"
#endif
#if __has_include("IslandNoordPoelen.inl")
#include "IslandNoordPoelen.inl"
#endif
    {Find::Model,nullptr,0.,0.,0.,0.,0.,0.,0.}
};
double Soft(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
// A crescent of sand: up gently with the wind, a sharp crest, and down as steep as sand can lie; its horns point where the wind blows.
double Barchan(const Wonder& w,double x,double y)
{
    const double dx=x-w.x,dy=y-w.y,c=std::cos(w.yaw),s=std::sin(w.yaw),u=dx*c+dy*s,v=(dy*c-dx*s)/w.size; if(std::abs(v)>=1. || std::abs(u)>w.size*3.) return 0.;
    const double high=w.a*std::pow(1.-v*v,1.15),crest=w.size*(.75*v*v-.1)+w.size*.05*std::sin(v*5.+w.x),run=crest-u;
    return run>=0.?high*(1.-Soft(run/(w.a*5.2+4.))):std::max(0.,high+run*.60);
}
}
const std::vector<Wonder>& Wonders()
{
    static const std::vector<Wonder> all=[] { std::vector<Wonder> v; for(const Wonder& w:Places) if(w.name) v.push_back(w); return v; }();
    return all;
}
// Only what changes the land: this is asked for every point of it.
const std::vector<Wonder>& Shapes() { static const std::vector<Wonder> all=[] { std::vector<Wonder> v; for(const Wonder& w:Wonders()) if(w.what==Find::Pool || w.what==Find::Dune || w.what==Find::Hole) v.push_back(w); return v; }(); return all; }
double Dunes(double x,double y) { double top=0.; for(const Wonder& w:Shapes()) if(w.what==Find::Dune && std::abs(x-w.x)<w.size*3.) top=std::max(top,Barchan(w,x,y)); return top; }
bool Bare=false;
double Relief(double x,double y,double h)
{
    if(Bare) return h;
    for(const Wonder& w:Shapes()) {
        if(w.what==Find::Pool) {
            const double dx=x-w.x,dy=y-w.y; if(std::abs(dx)>w.size+9. || std::abs(dy)>w.size+9.) continue;
            const double d=std::hypot(dx,dy),rim=w.size*(1.+.06*std::sin(3.*std::atan2(dy,dx)+w.x)); if(d>=rim+8.) continue;
            h=d<rim?w.z-w.a*Soft((rim-d)/(rim*.62)):w.z+(h-w.z)*Soft((d-rim)/8.);
        } else if(w.what==Find::Hole) {
            const double d=std::hypot(x-w.x,y-w.y); if(d<w.size) h=std::min(h,h-w.a*Soft((w.size-d)/(w.size*.30)));
        }
    }
    return h+Dunes(x,y);
}
bool Reaches(double x,double y,double within) { if(Bare) return false; for(const Wonder& w:Shapes()) { const double far=within+(w.what==Find::Pool?1.5*w.size+13.:w.what==Find::Dune?4.3*w.size:w.size); if(std::abs(x-w.x)<far && std::abs(y-w.y)<far) return true; } return false; }
bool Mine(double x,double y) { for(const Wonder& w:Wonders()) if(w.what==Find::Pool && std::abs(w.x-x)<1. && std::abs(w.y-y)<1.) return true; return false; }

const char* RockName(int kind) { return RockKinds[kind].name; }
double RockWide(int kind) { return RockKinds[kind].wide; }
double RockHigh(int kind) { return RockKinds[kind].high; }
int RockKind(const char* name) { for(int i=0;i<int(std::size(RockKinds));i++) if(!std::strcmp(RockKinds[i].name,name)) return i; return -1; }

const std::vector<Rock>& Rocks()
{
    static const std::vector<Rock> all=[] {
        std::vector<Rock> out;
        for(const bool sea:{false,true}) for(const Row& r:sea?std::span<const Row>(Heads):std::span<const Row>(Rows)) {
            if(!r.name) break;
            const int k=RockKind(r.name); if(k<0) continue;
            // It stands on the lowest ground under its own boxes that touch the earth: nothing of it hangs in the air.
            double z=1.e9; const double c=std::cos(r.yaw),s=std::sin(r.yaw);
            for(int i=0;i<RockKinds[k].n;i++) { const RockBox& b=RockKinds[k].box[i]; if(b.low>0.f) continue; const double x=b.x*r.size,y=b.y*r.size; z=std::min(z,Terrain(r.x+x*c-y*s,r.y+x*s+y*c)); }
            if(z>1.e8) z=Terrain(r.x,r.y);
            out.push_back({k,r.x,r.y,z-.15*r.size,r.yaw,r.size,sea?Reefstone:-1});
        }
        return out;
    }();
    return all;
}

const std::vector<Cliff>& Cliffs()
{
    static const std::vector<Cliff> all=[] {
        std::vector<Cliff> out; const int kinds[4]={RockKind("wand_a"),RockKind("wand_b"),RockKind("wand_c"),RockKind("wand_d")};
        for(const Step& s:Steps) if(s.kind) out.push_back({kinds[s.kind-'a'],s.x,s.y,s.z,s.yaw,s.size,s.deep,s.skin});
        return out;
    }();
    return all;
}

void RockWalls(std::vector<Block>& out)
{
    if(!OwnWalls) return;
    for(const Rock& r:Rocks()) {
        const double c=std::cos(r.yaw),s=std::sin(r.yaw);
        for(int i=0;i<RockKinds[r.kind].n;i++) {
            const RockBox& b=RockKinds[r.kind].box[i]; const double x=b.x*r.size,y=b.y*r.size; if(r.skin==Reefstone && b.hx*b.hy*r.size*r.size<.30) continue;      // no swimmer feels a knob of that size
            Block w{r.x+x*c-y*s,r.y+x*s+y*c,b.hx*r.size,b.hy*r.size,r.z+b.top*r.size}; if(b.low>0.f) w.low=r.z+b.low*r.size;
            w.turn=Askew(r.yaw); out.push_back(w);
        }
    }
    for(const Wonder& w:Wonders()) if(w.what==Find::Model || w.what==Find::Liana) {
        // the palm that lies over the water: he walks out along its trunk (the curve of Tools/nature/zuid_palmen.py), and there he sits
        if(!std::strcmp(w.name,"tree_kokos_e")) { constexpr int Bits=14; for(int i=0;i<Bits;i++) { const auto at=[](double u) { return 6.4*std::pow(u,.85); }; const double u0=.95*i/Bits,u1=.95*(i+1)/Bits,u=(u0+u1)*.5,x=(at(u0)+at(u1))*.5,z=.15+.5775*std::sin(u*1.4)+2.1*std::pow(u,4.),r=.15*(1.-.35*u);
            Block b{w.x+x*w.size*std::cos(w.yaw),w.y+x*w.size*std::sin(w.yaw),((at(u1)-at(u0))*.5+.05)*w.size,.29,w.z+(z+r)*w.size}; b.low=w.z+(z-r*1.6)*w.size; b.deck=true; b.turn=Askew(w.yaw); out.push_back(b); } continue; }
        const double post=w.what==Find::Liana?.8:w.a,up=w.what==Find::Liana?0.:w.b; const int k=std::strncmp(w.name,"stone_rots_",11)?-1:RockKind(w.name+11); const double c=std::cos(w.yaw),s=std::sin(w.yaw);
        if(k<0) { if(post>0.) { Block b{w.x,w.y,post*w.size,post*w.size,w.z+(up>0.?up:4.)*w.size}; b.turn=Askew(w.yaw); out.push_back(b); } continue; }
        for(int i=0;i<RockKinds[k].n;i++) { const RockBox& q=RockKinds[k].box[i]; const double x=q.x*w.size,y=q.y*w.size; Block b{w.x+x*c-y*s,w.y+x*s+y*c,q.hx*w.size,q.hy*w.size,w.z+q.top*w.size}; if(q.low>0.f) b.low=w.z+q.low*w.size; b.turn=Askew(w.yaw); out.push_back(b); }
    }
    for(const Lily& l:Lilies()) if(!l.kind) { Block b{l.x,l.y,Tray*l.size*.80,Tray*l.size*.80,l.z+.05}; b.low=l.z-.30; b.turn=Askew(l.yaw); out.push_back(b); }
    // Of a cliff in the canyon everything that sticks out of the land; elsewhere, where there are thousands, only its foot: three boxes, as far forward as the rock itself on average.
    struct Foot { double y,half,front,top; }; static const std::vector<std::vector<Foot>> feet=[] {
        std::vector<std::vector<Foot>> all(std::size(RockKinds));
        for(size_t k=0;k<all.size();k++) for(int part=-1;part<=1;part++) {
            double sum=0.,wide=0.,top=0.; for(int i=0;i<RockKinds[k].n;i++) { const RockBox& q=RockKinds[k].box[i]; if(q.low<=0.f && std::abs(q.y-part*12.)<6.+q.hy) { sum+=(q.x+q.hx)*q.hy; wide+=q.hy; top=std::max(top,double(q.top)); } }
            if(wide>0.) all[k].push_back({part*12.,6.,sum/wide,std::min(top,9.)});
        }
        return all;
    }();
    for(const Cliff& r:Cliffs()) {
        const double c=std::cos(r.yaw),s=std::sin(r.yaw),wide=r.size*r.deep;
        const auto put=[&](double bx,double by,double hx,double hy,double low,double high) {
            const double x=bx*wide,y=by*r.size,front=(bx+hx)*wide,top=r.z+high*r.size;
            if(top<LandShape(r.x+front*c-y*s,r.y+front*s+y*c)+1.) return;      // the land covers it, also at its front
            Block w{r.x+x*c-y*s,r.y+x*s+y*c,hx*wide,hy*r.size,top}; if(low>0.) w.low=r.z+low*r.size;
            w.turn=Askew(r.yaw); out.push_back(w);
        };
        if(!r.skin) for(int i=0;i<RockKinds[r.kind].n;i++) { const RockBox& b=RockKinds[r.kind].box[i]; put(b.x,b.y,b.hx,b.hy,b.low,b.top); }
        else for(const Foot& f:feet[size_t(r.kind)]) put(f.front-3.,f.y,3.,f.half,0.,f.top);
    }
}

bool Taken(double x,double y,double within)
{
    double away,z,along; int which; if(RoadNear(x,y,within+7.,away,z,which,along) && away<CountryRoads()[size_t(which)].half+1.2+within) return true;
    double s,side; if(RailNear(x,y,within+5.,s,side,z)) return true;
    return SiteAt(x,y,within)!=nullptr || InCityZone(x,y);      // and a town is a town: no head of stone on a crossing
}

// The places of the story keep the ground they had (shape::Kept) and nothing of the tables grows there. On these four it does: they are wild islands. Where something is to be found, dug up or landed on it stays open.
bool Garden(double x,double y)
{
    static const std::vector<const Site*> mine=[] { std::vector<const Site*> v; for(const Site& s:SiteTable) for(const char* n:{"schateiland","laguneeiland1","laguneeiland2","vulkaanstrand"}) if(!std::strcmp(s.name,n)) v.push_back(&s); return v; }();
    bool in=false; for(const Site* s:mine) in=in || (std::abs(x-s->nx)<s->hx+s->soft && std::abs(y-s->ny)<s->hy+s->soft); if(!in) return false;
    struct Open { double x,y,r; }; constexpr double Tx=TreasureX,Ty=TreasureY; constexpr double Px=at::vulkaanstrand.X(2964.),Py=at::vulkaanstrand.Y(2332.);
    static constexpr Open open[]={{Tx+44.,Ty-62.,13.},{Tx-38.,Ty+18.,10.},{Tx+30.,Ty-40.,11.},{Tx+130.,Ty+28.,34.},{Tx-70.,Ty-66.,5.},{Tx+58.,Ty-78.,5.},{Tx+104.,Ty+8.,5.},{Tx+30.,Ty+82.,5.},{Tx-92.,Ty+30.,5.},{Tx-120.,Ty-30.,4.},{Tx+10.,Ty-118.,5.},
        {Px,Py,26.},{Px-18.,Py-28.,5.},{Px-40.,Py-46.,7.}};
    for(const Open& o:open) if(std::hypot(x-o.x,y-o.y)<o.r) return false;
    return !(std::abs(x-Tx)<4. && y<Ty-30. && y>Ty-200.);      // from the jetty up the beach
}

// ---- The lilies: over every dark pool a crooked row of trays from bank to bank, a hop apart; round them what is small
const std::vector<Lily>& Lilies()
{
    static const std::vector<Lily> all=[] {
        std::vector<Lily> v; const auto dice=[](uint32_t& h) { h=h*1664525u+1013904223u; uint32_t q=h; q^=q>>16; q*=0x7feb352du; q^=q>>15; return (q&0xffffffu)/16777216.; };
        for(const Wonder& w:Wonders()) if(w.what==Find::Pool) {
            const bool still=!std::strcmp(w.name,"moeras"),oasis=!std::strcmp(w.name,"oase"); if(!still && !oasis) continue; uint32_t h=uint32_t(int(w.x*7.)*31+int(w.y*13.)); const double level=w.z-w.b; const size_t first=v.size();
            if(still) { const double way=6.2832*dice(h),c=std::cos(way),s=std::sin(way); double bow=(dice(h)-.5)*w.size*.5; for(double u=-w.size*.93;u<w.size*.95;u+=2.75+.35*dice(h)) { const double q=u/w.size,side=bow*(1.-q*q)+(dice(h)-.5)*1.3,x=w.x+c*u-s*side,y=w.y+s*u+c*side; if(level-Terrain(x,y)<.10) continue; v.push_back({x,y,level,6.2832*dice(h),.86+.22*dice(h),0}); } }
            for(int k=0,n=0;k<260 && n<(still?17:6);k++) { const double a=6.2832*dice(h),d=w.size*.9*std::sqrt(dice(h)),x=w.x+std::cos(a)*d,y=w.y+std::sin(a)*d; if(level-Terrain(x,y)<.14) continue; bool open=true; for(size_t i=first;i<v.size();i++) if(std::hypot(v[i].x-x,v[i].y-y)<(v[i].kind?1.7:2.3)) { open=false; break; } if(!open) continue; v.push_back({x,y,level,6.2832*dice(h),.8+.35*dice(h),dice(h)<.6?1:2}); n++; }
        }
        return v; }();
    return all;
}

// ---- The cracks in the lava: each starts somewhere, goes on with elbows as cold crust breaks, and sends out a side branch now and then
std::vector<Crack> Cracks()
{
    std::vector<Crack> all; constexpr double Cell=24.;
    const auto dice=[](uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16; return (h&0xffffffu)/16777216.; };
    for(int j=int(1500/Cell);j<int(3100/Cell);j++) for(int i=0;i<int(1700/Cell);i++) {
        uint32_t h=uint32_t(i)*73856093u^uint32_t(j)*19349663u; const double x0=(i+dice(h+1))*Cell,y0=(j+dice(h+2))*Cell,part=shape::Part(shape::Biome::Lava,x0,y0); if(part<.45 || dice(h+3)>.30+.65*part) continue;
        const auto walk=[&](double x,double y,double way,int steps,double wide,double hot,const auto& self) -> void {
            Crack c; const uint32_t g=h+uint32_t(steps)*911u+uint32_t(all.size())*131u; double bend=0.;
            for(int k=0;k<=steps;k++) {
                const double z=Terrain(x,y),gx=(Terrain(x+1.5,y)-Terrain(x-1.5,y))/3.,gy=(Terrain(x,y+1.5)-Terrain(x,y-1.5))/3.; if(z<1.2 || gx*gx+gy*gy>.85 || Taken(x,y,3.) || shape::Stream(x,y)<1.6) break;
                bool rock=false; for(const auto& w:Wonders()) if((w.what==Find::Pool || w.what==Find::Geyser) && std::hypot(w.x-x,w.y-y)<(w.what==Find::Pool?w.size+2.5:6.)) { rock=true; break; } if(rock) break;
                const double u=double(k)/steps,taper=std::pow(std::sin(3.14159*std::clamp(.12+.88*u,0.,1.)),.6); c.line.push_back({float(x),float(y),float(std::max(.02,wide*taper*(.65+.7*dice(g+uint32_t(k)*7u)))),float(hot*(.55+.45*taper))});
                if(steps>12 && k>3 && k<steps-4 && dice(g+uint32_t(k)*13u)<.10) self(x,y,way+(dice(g+uint32_t(k)*17u)<.5?-1.:1.)*(.9+.5*dice(g+uint32_t(k)*19u)),5+int(6*dice(g+uint32_t(k)*23u)),wide*.62,hot*.85,self);
                bend=bend*.35+(dice(g+uint32_t(k)*29u)-.5)*1.35; const double a=way+bend,step=.75+.75*dice(g+uint32_t(k)*31u); x+=std::cos(a)*step; y+=std::sin(a)*step;
            }
            if(c.line.size()>=4) all.push_back(std::move(c)); };
        walk(x0,y0,dice(h+4)*6.2832,14+int(16*dice(h+5)),.13+.17*dice(h+6)*dice(h+7),.55+.45*dice(h+8),walk);
    }
    return all;
}

// ---- The wet road: stretches of fifty to a hundred metres with dry road between them, only where it is warm and open, never on a bridge or in a tunnel
std::vector<Sheen> Sheens()
{
    std::vector<Sheen> all; const auto& ways=CountryRoads();
    for(size_t w=0;w<ways.size();w++) {
        const CountryRoad& way=ways[w]; if(way.rank>=3) continue; const double end=RoadLength(way); Sheen now; double left=0.,gap=0.,full=1.; int n=0;
        const auto shut=[&] { if(now.line.size()>=6) all.push_back(now); now.line.clear(); };
        for(double s=20.;s<end-20.;s+=5.) {
            const Waypoint p=RoadAt(way,s); const double dry=std::max(shape::Part(shape::Biome::Desert,p.x,p.y),shape::Part(shape::Biome::Savanna,p.x,p.y));
            if(dry<.55 || RoadSpanAt(int(w),s)) { shut(); left=gap=0.; continue; }
            if(gap>0.) { gap-=5.; continue; }
            if(left<=0.) { const uint32_t h=uint32_t(w)*977u+uint32_t(n++)*7919u; const auto dice=[](uint32_t q) { q^=q>>16; q*=0x7feb352du; q^=q>>15; q*=0x846ca68bu; q^=q>>16; return (q&0xffffffu)/16777216.; }; left=full=50.+60.*dice(h+1); }
            const double u=1.-left/full; now.line.push_back({float(p.x),float(p.y),float(p.z+.13),float(way.half*.92),float(std::pow(std::sin(3.14159*std::clamp(u,.04,.96)),.5))}); left-=5.;
            if(left<=0.) { shut(); gap=25.+20.*((n*37)%11)/10.; }
        }
        shut();
    }
    return all;
}

// ---- The gardens of the reef
#include "IslandZuidRif.inl"
namespace
{
double Chance(uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16; return (h&0xffffffu)/16777216.; }
double Cloudy(double x,double y,uint32_t seed)      // soft noise, 0..1
{
    const int i=int(std::floor(x)),j=int(std::floor(y)); const double u=Soft(x-i),v=Soft(y-j); const auto at=[&](int a,int b) { return Chance(uint32_t(a)*374761393u+uint32_t(b)*668265263u+seed*2246822519u); };
    return (at(i,j)*(1.-u)+at(i+1,j)*u)*(1.-v)+(at(i,j+1)*(1.-u)+at(i+1,j+1)*u)*v;
}
}
std::span<const Coral> Corals() { return ReefRows; }
bool OwnReef(double x,double y) { const auto b=shape::SeabedAt(x,y); return b==shape::Seabed::Reef || b==shape::Seabed::White; }
// The heads of rock in the reef, by squares of 24 metres; and how high such a head comes at a spot (its boxes), or -1e9.
static const std::vector<const Rock*>& HeadsAt(double x,double y)
{
    static const auto all=[] { std::unordered_map<int64_t,std::vector<const Rock*>> m; for(const Rock& r:Rocks()) if(r.skin==Reefstone) { const double w=RockWide(r.kind)*r.size*1.3+GardenCell; for(int i=int(std::floor((r.x-w)/24.));i<=int(std::floor((r.x+w)/24.));i++) for(int j=int(std::floor((r.y-w)/24.));j<=int(std::floor((r.y+w)/24.));j++) m[int64_t(i)*100003+j].push_back(&r); } return m; }();
    static const std::vector<const Rock*> none; const auto it=all.find(int64_t(std::floor(x/24.))*100003+int64_t(std::floor(y/24.))); return it==all.end()?none:it->second;
}
static double HeadTop(double x,double y)
{
    double top=-1.e9; for(const Rock* r:HeadsAt(x,y)) { const double c=std::cos(r->yaw),s=std::sin(r->yaw),dx=(x-r->x)/r->size,dy=(y-r->y)/r->size,u=dx*c+dy*s,v=dy*c-dx*s; for(int i=0;i<RockKinds[r->kind].n;i++) { const RockBox& b=RockKinds[r->kind].box[i]; if(std::abs(u-b.x)<b.hx && std::abs(v-b.y)<b.hy) top=std::max(top,r->z+b.top*r->size); } }
    return top;
}
// What grows on a head: on top whatever wants light, on the walls fans, plates and sponges. Every spot lies on a face of one of its boxes that no other box covers.
static void Coat(const Rock& r,std::vector<Sprout>& out)
{
    static const auto rows=[](std::initializer_list<const char*> names) { std::vector<uint8_t> v; for(const char* n:names) for(size_t i=0;i<std::size(ReefRows);i++) if(!ReefRows[i].white && !std::strcmp(ReefRows[i].model,n)) { v.push_back(uint8_t(i)); break; } return v; };
    static const std::vector<uint8_t> light=rows({"koraal_tafel_b","koraal_hersen_a","koraal_blad_a","koraal_gewei_a","koraal_hersen_b","koraal_gewei_b","koraal_buis_b","koraal_gewei_c","koraal_anemoon_a"}),wall=rows({"koraal_waaier_a","koraal_blad_a","koraal_waaier_b","koraal_hersen_b","koraal_waaier_c","koraal_buis_a","koraal_anemoon_a","koraal_gewei_c"});
    const auto& K=RockKinds[r.kind]; const double S=r.size,c=std::cos(r.yaw),s=std::sin(r.yaw); const uint32_t seed=uint32_t(int(r.x*10.))*73856093u^uint32_t(int(r.y*10.))*19349663u;
    std::vector<double> sum; double all=0.; for(int i=0;i<K.n;i++) { const RockBox& b=K.box[i]; const double tall=double(b.top)-std::max(0.,double(b.low)); all+=4.*b.hx*b.hy+2.*(b.hx+b.hy)*tall; sum.push_back(all); }
    const int many=std::min(260,int(all*S*S*1.5));
    for(int k=0;k<many;k++) {
        const uint32_t h=seed+uint32_t(k)*104729u; const double at=Chance(h+1)*all; const size_t i=size_t(std::lower_bound(sum.begin(),sum.end(),at)-sum.begin()); if(i>=size_t(K.n)) continue; const RockBox& b=K.box[i];
        const double low=std::max(0.,double(b.low)),tall=double(b.top)-low,flat=4.*b.hx*b.hy; const bool up=Chance(h+2)*(flat+2.*(b.hx+b.hy)*tall)<flat; double u=(Chance(h+3)*2.-1.),v=(Chance(h+4)*2.-1.),z=b.top,nu=0.,nv=0.;
        if(!up) { z=low+tall*(.15+.8*Chance(h+5)); if(Chance(h+6)*(b.hx+b.hy)<b.hy) { u=u<0.?-1.:1.; nu=u; } else { v=v<0.?-1.:1.; nv=v; } }
        u=b.x+u*b.hx; v=b.y+v*b.hy; bool in=false; for(int q=0;q<K.n && !in;q++) { const RockBox& o=K.box[q]; in=q!=int(i) && std::abs(u+nu*.15-o.x)<o.hx && std::abs(v+nv*.15-o.y)<o.hy && z+.15<o.top && z>o.low; } if(in) continue;
        const double x=r.x+(u*c-v*s)*S,y=r.y+(u*s+v*c)*S,Z=r.z+z*S,nx=nu*c-nv*s,ny=nu*s+nv*c; if(Z<Terrain(x,y)+.12) continue;
        const auto& from=up?light:wall; const uint8_t row=from[std::min(from.size()-1,size_t((Cloudy(x/3.1+Z*.3,y/3.1,71)*.62+Chance(h+7)*.38)*double(from.size())))]; const Coral& C=ReefRows[row]; const bool fan=C.spin<=0.;
        const double size=std::min((up?.55:.5)+(up?1.:.75)*Chance(h+8)*Chance(h+9),(-Z-.35)*.75); if(size<.35) continue; const double lean=up?0.:fan?.35:1.5;
        out.push_back({row,float(x-nx*.22),float(y-ny*.22),float(Z-(up?.20:.05)),float(fan?std::atan2(ny,nx)+1.5708:Chance(h+10)*6.2832),float(size),float(nx*lean),float(ny*lean)});
    }
}
void Garden(int cx,int cy,std::vector<Sprout>& out)
{
    out.clear(); const double X=cx*GardenCell,Y=cy*GardenCell;
    for(const Rock* r:HeadsAt(X+GardenCell*.5,Y+GardenCell*.5)) if(r->x>=X && r->x<X+GardenCell && r->y>=Y && r->y<Y+GardenCell) Coat(*r,out);
    const auto bed=shape::SeabedAt(X+GardenCell*.5,Y+GardenCell*.5); if(bed!=shape::Seabed::Reef && bed!=shape::Seabed::White) return;
    const bool white=bed==shape::Seabed::White; const double deep=Terrain(X+GardenCell*.5,Y+GardenCell*.5); if(deep>-.2 || deep<-34.) return;
    // Islands of coral with lanes of sand between them that he can swim through.
    uint32_t dice=uint32_t(cx)*73856093u^uint32_t(cy)*19349663u; const bool head=!HeadsAt(X+GardenCell*.5,Y+GardenCell*.5).empty(); const double lush=white?4.:14.; int row=-1;
    for(const Coral& c:Corals()) {
        row++; if(c.white!=white) continue; const double most=c.many*lush*GardenCell*GardenCell*1.e-4; int n=int(most)+(Chance(dice+uint32_t(row)*977u)<most-int(most));
        for(int k=0;k<n;k++) {
            const uint32_t h=dice+uint32_t(row)*7919u+uint32_t(k)*104729u; const double x=X+Chance(h+1)*GardenCell,y=Y+Chance(h+2)*GardenCell;
            const double lane=white?1.:Soft((Cloudy(x/23.+(y/61.),y/19.,7)-.27)/.22); const double g=Soft((Cloudy(x/c.wide,y/c.wide,uint32_t(std::abs(c.kin?c.kin:row+50)))-.42)/.30),grove=c.kin<0?1.-g:g;
            if(Chance(h+3)>lane*(1.-c.clump+c.clump*grove)) continue;
            const double z=Terrain(x,y); if(z<c.low || z>c.high || (head && HeadTop(x,y)>z+.35)) continue;
            const double dx=(Terrain(x-.8,y)-Terrain(x+.8,y))/1.6,dy=(Terrain(x,y-.8)-Terrain(x,y+.8))/1.6; if(std::hypot(dx,dy)>c.steep) continue;
            double size=c.small+(c.big-c.small)*Chance(h+4)*(.4+.6*Chance(h+5)); size=std::min(size,(-z-.35)*.75); if(size<c.small*.5) continue;
            if(Taken(x,y,1.)) continue;
            out.push_back({uint8_t(row),float(x),float(y),float(z-c.sink*size),float(c.spin>0.?Chance(h+6)*6.2832:Chance(h+6)*.5-.25),float(size),float(dx*c.tilt),float(dy*c.tilt)});
        }
    }
}
// ---- Green on the limestone. Which spots of a rock lie open is asked once for every sort of rock; which of them grow something, for every rock by itself
const std::vector<Sprout>& Ledges()
{
    struct Spot { float x,y,z,room; bool crown; };      // room: how wide it is there
    static const std::vector<std::vector<Spot>> open=[] {
        std::vector<std::vector<Spot>> all(std::size(RockKinds));
        for(size_t k=0;k<all.size();k++) {
            const char* n=RockName(int(k)); if(std::strncmp(n,"karst",5) && std::strcmp(n,"zaal") && std::strncmp(n,"wand",4)) continue; const auto& K=RockKinds[k]; float high=0.f; for(int i=0;i<K.n;i++) high=std::max(high,K.box[i].top);
            const auto covered=[&](float x,float y,float z) { for(int i=0;i<K.n;i++) { const RockBox& q=K.box[i]; if(q.top>z+.5f && q.low<z+3.2f && std::abs(x-q.x)<q.hx+.25f && std::abs(y-q.y)<q.hy+.25f) return true; } return false; };
            for(int i=0;i<K.n;i++) { const RockBox& b=K.box[i]; const int nx=std::max(1,int(b.hx/1.0f)),ny=std::max(1,int(b.hy/1.0f)); for(int u=0;u<nx;u++) for(int v=0;v<ny;v++) {
                const float x=b.x-b.hx+b.hx*(2.f*float(u)+1.f)/float(nx),y=b.y-b.hy+b.hy*(2.f*float(v)+1.f)/float(ny); if(covered(x,y,b.top)) continue;
                float room=0.f; for(float r=1.f;r<5.f;r+=1.f) { bool free=true; for(int q=0;q<8 && free;q++) free=!covered(x+r*std::cos(float(q)*.7854f),y+r*std::sin(float(q)*.7854f),b.top); if(!free) break; room=r; }
                all[k].push_back({x,y,b.top,room,b.top>high*.72f}); } }
        }
        return all; }();
    static const std::vector<Sprout> out=[] {
        std::vector<Sprout> v; const auto dress=[&v](int kind,double X,double Y,double Z,double yaw,double size,double deep,double much,bool cold,uint32_t dice) {
            const double c=std::cos(yaw),s=std::sin(yaw); const size_t first=v.size(); uint32_t n=0;
            for(const Spot& p:open[size_t(kind)]) {
                const uint32_t h=dice+(++n)*7919u; const double luck=Chance(h+1); if(luck>much) continue;      // the cheap question first: there are half a million spots
                const double px=p.x*size*deep+(Chance(h+2)-.5)*.9,py=p.y*size+(Chance(h+3)-.5)*.9,x=X+px*c-py*s,y=Y+px*s+py*c,z=Z+p.z*size;
                // It hangs in mats with bare stone between them; a crown is covered all over.
                const double mat=p.crown?1.:Soft((Cloudy((x+.6*y)/8.5,(z+.5*(y-x))/6.5,401)-.50)/.12); if(luck>much*mat) continue;
                if(z<2.6) continue;
                const double q=Chance(h+4); int row; if(cold) row=p.room>=2.f && q<.34?6:p.crown && q<.50?9:q<.74?7:8; else row=p.crown && p.room>=2.f && q<.30?3:p.crown && q<.48?4:q<.66?0:q<.84?1:q<.93?2:5;
                const bool tree=row==3 || row==6 || row==9; const double apart=tree?3.1:row==4?1.9:1.15; bool free=true;
                for(size_t i=first;i<v.size() && free;i++) free=std::abs(v[i].z-z)>3. || std::hypot(v[i].x-x,v[i].y-y)>apart;
                if(!free || z<Terrain(x,y)+.8) continue;       // asking for the land is the dear part: last
                const double big=row==3?.30+.32*Chance(h+5):row==4?.5+.5*Chance(h+5):row==6?.5+.7*Chance(h+5):row==9?.22+.3*Chance(h+5):.75+1.25*Chance(h+5)*Chance(h+6)*(.4+.6*mat); v.push_back({uint8_t(row),float(x),float(y),float(z-(tree?.7:.42)*std::min(1.,big)),float(6.2832*Chance(h+7)),float(big),float((Chance(h+8)-.5)*.4),float((Chance(h+9)-.5)*.4)});
            } };
        const auto seed=[](double x,double y) { return uint32_t(int(x*3.))*73856093u^uint32_t(int(y*3.))*19349663u; };
        for(const Wonder& w:Wonders()) if(w.what==Find::Model && !std::strncmp(w.name,"stone_rots_",11)) if(const int k=RockKind(w.name+11); k>=0 && !open[size_t(k)].empty()) dress(k,w.x,w.y,w.z,w.yaw,w.size,1.,.85,false,seed(w.x,w.y));
        for(const Cliff& r:Cliffs()) {
            using B=shape::Biome; if(r.skin==0 || r.skin==2 || r.skin==5) continue; const auto part=[&](B b) { return shape::Part(b,r.x,r.y); };
            const double warm=part(B::Jungle)+.85*part(B::Palms),cool=part(B::Pine)+part(B::Wood)+part(B::Giants)+.7*(part(B::Meadow)+part(B::Heath)+part(B::Flowers))+.35*part(B::Tundra); if(std::max(warm,cool)<.3) continue;
            dress(r.kind,r.x,r.y,r.z,r.yaw,r.size,r.deep,warm>=cool?.68*std::min(1.,warm):.30*std::min(1.,cool),cool>warm,seed(r.x,r.y));
        }
        return v; }();
    return out;
}

// ---- The desert after rain. Whole fields of one colour that run into each other, thinner towards the rocks; paths stay bare
bool Shafted(int cx,int cy,Shaft& out)
{
    const uint32_t h=uint32_t(cx)*2654435761u^uint32_t(cy)*83492791u; const double x=(cx+Chance(h+1))*ShaftCell,y=(cy+Chance(h+2))*ShaftCell;
    if(Chance(h+3)>.5*Soft((Cloudy(x/24.,y/24.,377)-.50)/.16) || shape::Part(shape::Biome::Jungle,x,y)+.7*shape::Part(shape::Biome::Swamp,x,y)<.6 || Taken(x,y,3.)) return false;
    const double z=Terrain(x,y); if(z<-.3) return false; out={x,y,z,.35+.95*Chance(h+4)*Chance(h+5)}; return true;
}
void Bloom(int cx,int cy,std::vector<Sprout>& out)
{
    out.clear(); const double X=cx*BloomCell,Y=cy*BloomCell; if(shape::Part(shape::Biome::Desert,X+4.,Y+4.)<.35) return; const uint32_t dice=uint32_t(cx)*83492791u^uint32_t(cy)*19349663u;
    for(uint32_t k=0;k<54;k++) {
        const uint32_t h=dice+k*104729u; const double x=X+Chance(h+1)*BloomCell,y=Y+Chance(h+2)*BloomCell,field=Soft((Cloudy(x/19.,y/19.,301)-.30)/.22); if(Chance(h+3)>.10+.90*field) continue;
        const double z=Terrain(x,y); if(z<.6 || Taken(x,y,1.2) || shape::Stream(x,y)<1.4) continue; const double dx=(Terrain(x-.8,y)-Terrain(x+.8,y))/1.6,dy=(Terrain(x,y-.8)-Terrain(x,y+.8))/1.6; if(std::hypot(dx,dy)>.62) continue;
        const double a=Cloudy(x/27.,y/27.,302)+.10*(Chance(h+4)-.5),b=Cloudy(x/21.,y/21.,303)+.10*(Chance(h+5)-.5); const uint8_t row=a>.56?1:b>.56?2:0;
        out.push_back({row,float(x),float(y),float(z-.03),float(Chance(h+6)*6.2832),float(1.45+1.*Chance(h+7)*Chance(h+8)),float(dx),float(dy)});
    }
}
}
