#include "IslandNoordHart.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandHavens.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <thread>

namespace island::noord
{
namespace
{
#include "IslandNoordDozen.inl"
constexpr Wonder Places[]={
#if __has_include("IslandNoordPlekken.inl")
#include "IslandNoordPlekken.inl"
#endif
    {What::Still,nullptr,0.,0.,0.,0.,0.,0}
};
const Sort* Find(const char* model) { for(const Sort& s:Sorts) if(!std::strcmp(s.name,model)) return &s; return nullptr; }
uint32_t Hash(int i,int j,uint32_t k) { uint32_t h=uint32_t(i)*374761393u+uint32_t(j)*668265263u+k*2246822519u; h=(h^(h>>13))*1274126177u; return h^(h>>16); }
double Dice(int i,int j,uint32_t k) { return double(Hash(i,j,k)&0xffffff)/16777216.; }
double Wave(double x,double y,uint32_t k)
{
    const double fx=std::floor(x),fy=std::floor(y); const int i=int(fx),j=int(fy); double u=x-fx,v=y-fy; u=u*u*(3.-2.*u); v=v*v*(3.-2.*v);
    return (Dice(i,j,k)*(1.-u)+Dice(i+1,j,k)*u)*(1.-v)+(Dice(i,j+1,k)*(1.-u)+Dice(i+1,j+1,k)*u)*v;
}
// He waits for all this when the game starts: several hands do it at once. part(k,mine) for k = 0..n-1, each with a list of its own; they are joined in order, so it comes out as if one hand had done it.
template<class T,class F> std::vector<T> Crew(int n,F part)
{
    std::vector<std::vector<T>> got(static_cast<size_t>(n)); std::atomic<int> next{0};
    const auto hand=[&] { for(int k=next++;k<n;k=next++) part(k,got[size_t(k)]); };
    std::vector<std::thread> crew; for(int k=std::clamp(int(std::thread::hardware_concurrency()),1,8);k>1;k--) crew.emplace_back(hand);
    hand(); for(std::thread& t:crew) t.join();
    size_t many=0; for(const auto& g:got) many+=g.size(); std::vector<T> all; all.reserve(many); for(auto& g:got) all.insert(all.end(),std::make_move_iterator(g.begin()),std::make_move_iterator(g.end())); return all;
}
// Where in the world one sort of sea bed can lie, in squares of 32 metres. What is far from it needs no question.
struct Where
{
    static constexpr double Sq=32.; const int w=int(2*world::HalfX/Sq)+2,h=int(2*world::HalfY/Sq)+2; std::vector<uint8_t> may;
    Where(shape::Seabed bed,double round):may(size_t(w)*size_t(h),0) { for(int j=0;j<h;j++) for(int i=0;i<w;i++) may[size_t(j)*size_t(w)+size_t(i)]=shape::BedNear(bed,-world::HalfX+i*Sq-round,-world::HalfY+j*Sq-round,-world::HalfX+(i+1)*Sq+round,-world::HalfY+(j+1)*Sq+round); }
    // Every i of row j, in steps of so many metres from the west and north edge, whose cell can have it: do_(i). One cell at the edge of a square belongs to it with all its width (round is at least a step).
    template<class F> void Row(int j,int n,double step,F do_) const { const uint8_t* m=&may[size_t(std::min(h-1,int(j*step/Sq)))*size_t(w)]; for(int i=0;i<n;i++) { const int s=std::min(w-1,int(i*step/Sq)); if(m[s]) do_(i); else i=std::max(i,int((s+1)*Sq/step)-1); } }
};
}
bool Bare=false;
const std::vector<Wonder>& Wonders()
{
    static const std::vector<Wonder> all=[] { std::vector<Wonder> v; for(const Wonder& w:Places) if(w.name) v.push_back(w); return v; }();
    return all;
}
double Wide(const char* model) { const Sort* s=Find(model); return s?s->wide:0.; }
double High(const char* model) { const Sort* s=Find(model); return s?s->high:0.; }
bool Near(double x,double y,double within)
{
    constexpr double Cell=32.; struct Spot { float x,y,r; }; static const int W=int(2*world::HalfX/Cell)+1,H=int(2*world::HalfY/Cell)+1;
    static const std::vector<std::vector<Spot>> at=[] { std::vector<std::vector<Spot>> v(size_t(W)*size_t(H)); for(const Wonder& w:Wonders()) { const double wide=Wide(w.name),r=wide>0.?wide*w.size*.9:!std::strncmp(w.name,"tree_",5)?1.5*w.size:!std::strcmp(w.name,"mushroom_kring")?4.*w.size:1.1*w.size; v[size_t(std::clamp(int((w.y+world::HalfY)/Cell),0,H-1))*size_t(W)+size_t(std::clamp(int((w.x+world::HalfX)/Cell),0,W-1))].push_back({float(w.x),float(w.y),float(r)}); } return v; }();
    if(Bare) return false;
    const int n=1+int(std::max(0.,within)/Cell),i=int((x+world::HalfX)/Cell),j=int((y+world::HalfY)/Cell);
    for(int b=std::max(0,j-n);b<=std::min(H-1,j+n);b++) for(int a=std::max(0,i-n);a<=std::min(W-1,i+n);a++) for(const Spot& s:at[size_t(b)*size_t(W)+size_t(a)]) if(std::hypot(s.x-x,s.y-y)<s.r+within) return true;
    return false;
}

// Pack ice as the wind makes it: great sheets with small floes in the cracks between them, and long open lanes where a boat can go. Dense near land that is frozen, loose further out.
const std::vector<Floe>& Floes()
{
    static const std::vector<Floe> all=[] {
        std::vector<Floe> out; struct Sheet { double x,y,r; }; std::vector<Sheet> sheets; std::vector<std::vector<int>> at; constexpr double Big=38.,Small=9.;
        const int W=int(2*world::HalfX/Big)+1,H=int(2*world::HalfY/Big)+1; at.resize(size_t(W)*size_t(H)); const Where frozen(shape::Seabed::Ice,Small);
        // How closed the ice is: 1 packed, 0 open water. A lane follows the line where a slow wave passes its middle.
        // The waves lie askew and bend, and towards the edge of a field the ice thins out until nothing is left before the border of the map is reached: from the summit the fields used to be squares with corners,
        // and in the north they all ended on one straight line, the end of the world. Land counts as ice: against a shore it stays packed.
        const auto edge=[](double x,double y) { int in=0; for(int r=0;r<3;r++) { const double far=r==0?60.:r==1?120.:185.; for(int k=0;k<8;k++) { const double turn=k*.7854+far,X=x+std::cos(turn)*far,Y=y+std::sin(turn)*far; in+=Y>-world::HalfY+60. && std::abs(X)<world::HalfX-66. && (shape::SeabedAt(X,Y)==shape::Seabed::Ice || Terrain(X,Y)>0.); } } return in/24.; };
        const auto closed=[&](double x,double y) {
            const double u=x*.83+y*.56,v=y*.83-x*.56,p=u+130.*(Wave(u/190.,v/190.,14)-.5)+44.*(Wave(u/61.,v/61.,15)-.5),q=v+130.*(Wave(u/190.+7.,v/190.,14)-.5)+44.*(Wave(u/61.+7.,v/61.,15)-.5);
            const double lane=std::abs(Wave(p/230.+3.,q/160.,11)-.5)+.35*std::abs(Wave(p/74.,q/74.+9.,12)-.5),field=Wave(p/520.+7.,q/520.,13)*.75+Wave(p/210.,q/210.+4.,16)*.5-.02,much=std::clamp((lane-.045)*14.,0.,1.)*std::clamp(field*1.6,0.,1.); if(much<=0.) return 0.;
            const double t=std::clamp((edge(x,y)+.55*(Wave(p/120.,q/120.+2.,17)-.5)+.25*(Wave(p/43.,q/43.,18)-.5)-.42)/.38,0.,1.); return much*t*t*(3.-2.*t); };
        const auto free=[](double x,double y,double r) {
            if(shape::SeabedAt(x,y)!=shape::Seabed::Ice) return false;
            for(int k=0;k<8;k++) { const double a=k*.7854,X=x+std::cos(a)*r,Y=y+std::sin(a)*r; if(Terrain(X,Y)>-.35) return false; if(k%2==0 && shape::SeabedAt(X,Y)!=shape::Seabed::Ice) return false; }
            double away,z,along; int which; return !RoadNear(x,y,r+16.,away,z,which,along);
        };
        for(int j=0;j<H;j++) for(int i=0;i<W;i++) {
            const double x=-world::HalfX+(i+.5+.36*(Dice(i,j,1)*2.-1.))*Big,y=-world::HalfY+(j+.5+.36*(Dice(i,j,2)*2.-1.))*Big; if(shape::SeabedAt(x,y)!=shape::Seabed::Ice) continue;
            const double c=closed(x,y); if(Dice(i,j,3)>c*1.15) continue;
            const int kind=Dice(i,j,4)<.5?0:2; const double size=(kind==2?1.:1.45)*(1.6+2.3*Dice(i,j,5)*Dice(i,j,6)+.9*c),r=FloeWide[kind]*size*1.12; if(!free(x,y,r)) continue;
            bool room=true; for(int b=std::max(0,j-2);b<=std::min(H-1,j+2) && room;b++) for(int a=std::max(0,i-2);a<=std::min(W-1,i+2) && room;a++) for(const int k:at[size_t(b)*size_t(W)+size_t(a)]) if(std::hypot(sheets[size_t(k)].x-x,sheets[size_t(k)].y-y)<sheets[size_t(k)].r+r+.5) { room=false; break; }
            if(!room) continue;
            at[size_t(j)*size_t(W)+size_t(i)].push_back(int(sheets.size())); sheets.push_back({x,y,r}); out.push_back({float(x),float(y),float(Dice(i,j,7)*6.2832),float(size),float(1.05+.5*Dice(i,j,8)),int8_t(kind)});
        }
        // What broke off: small ones in the cracks.
        const int w=int(2*world::HalfX/Small)+1,h=int(2*world::HalfY/Small)+1;
        struct Loose { double x,y,r; Floe f; };         // whether there is room for it depends on those before it: that is asked afterwards, in order
        const std::vector<Loose> loose=Crew<Loose>(h,[&](int j,std::vector<Loose>& mine) { frozen.Row(j,w,Small,[&](int i) {
            const double x=-world::HalfX+(i+.5+.30*(Dice(i,j,21)*2.-1.))*Small,y=-world::HalfY+(j+.5+.30*(Dice(i,j,22)*2.-1.))*Small; if(shape::SeabedAt(x,y)!=shape::Seabed::Ice) return;
            const double c=closed(x,y); if(Dice(i,j,23)>c*.72-.02) return;
            const double d=Dice(i,j,24); const int kind=d<.42?1:d<.85?0:2; const double size=(kind==2?.62:.72)+.42*Dice(i,j,25),r=FloeWide[kind]*size*1.08; if(!free(x,y,r)) return;
            mine.push_back({x,y,r,{float(x),float(y),float(Dice(i,j,26)*6.2832),float(size),float(.7+.45*Dice(i,j,27)),int8_t(kind)}}); }); });
        for(const Loose& q:loose) {
            const double x=q.x,y=q.y,r=q.r;
            const int I=int((x+world::HalfX)/Big),J=int((y+world::HalfY)/Big); bool room=true;
            for(int b=std::max(0,J-1);b<=std::min(H-1,J+1) && room;b++) for(int a=std::max(0,I-1);a<=std::min(W-1,I+1) && room;a++) for(const int k:at[size_t(b)*size_t(W)+size_t(a)]) if(std::hypot(sheets[size_t(k)].x-x,sheets[size_t(k)].y-y)<sheets[size_t(k)].r+r+.15) { room=false; break; }
            if(!room) continue;
            at[size_t(J)*size_t(W)+size_t(I)].push_back(int(sheets.size())); sheets.push_back({x,y,r}); out.push_back(q.f);
        }
        // Nothing floats through a wonder that stands in the sea.
        std::erase_if(out,[](const Floe& f) { for(const Wonder& q:Wonders()) if(q.z<.5 && std::hypot(q.x-f.x,q.y-f.y)<Wide(q.name)*q.size+FloeWide[f.kind]*f.size*.8) return true; return false; });
        return out;
    }();
    return all;
}

void Walls(std::vector<Block>& out)
{
    for(const Wonder& w:Wonders()) {
        const double c=std::cos(w.yaw),n=std::sin(w.yaw);
        const auto put=[&](const char* model,double lift,bool hangs) {
            const Sort* s=Find(model); if(!s) return;
            for(int i=0;i<s->n;i++) {
                const Box& q=s->box[i]; const double x=q.x*w.size,y=q.y*w.size;
                Block b{w.x+x*c-y*n,w.y+x*n+y*c,q.hx*w.size,q.hy*w.size,w.z+lift+q.top*w.size}; if(q.low>-19.f) b.low=w.z+lift+q.low*w.size; else if(hangs) b.low=w.z+lift;
                b.turn=Askew(w.yaw); out.push_back(b);
            }
        };
        if(w.what==What::Mole || w.what==What::Heap) continue;      // these give way
        if(w.what==What::Rocker) { put("stone_wiebel_voet",0.,false); put(w.name,RockOn*w.size,true); } else put(w.name,0.,false);
    }
    // A floe is a floor: two squares across each other, so that its corners are gone.
    for(const Floe& f:Floes()) {
        const double r=FloeWide[f.kind]*f.size,top=FloeHigh*f.tall;
        for(int k=0;k<(r>4.?2:1);k++) { Block b{f.x,f.y,r*(r>4.?.80:.86),r*(r>4.?.80:.86),top}; b.low=-1.1*f.tall; b.deck=true; b.turn=Askew(f.yaw+k*.7854); out.push_back(b); }
    }
}

// The way for boats: from the harbour of the bay between the blossom islands to the open sea in the west, 30 m wide and 2.2 m deep, with branches of birch on both sides.
static constexpr double Way[][2]={{-2040,-1090},{-2090,-1165},{-2170,-1205},{-2275,-1212},{-2385,-1190},{-2480,-1212},{-2570,-1185},{-2628,-1105},{-2622,-1015},{-2680,-935},{-2775,-868},{-2890,-812},{-3010,-790}};
double Fairway(double x,double y)
{
    if(x<-3400. || x>-1650. || y<-1600. || y>-400.) return 400.;
    double best=400.; constexpr int N=int(sizeof(Way)/sizeof(Way[0]));
    x+=10.*std::sin(y*.021+x*.006); y+=12.*std::sin(x*.024+1.);          // no leg of it is straight
    for(int k=0;k+1<N;k++) { const double ax=Way[k][0],ay=Way[k][1],bx=Way[k+1][0]-ax,by=Way[k+1][1]-ay,t=std::clamp(((x-ax)*bx+(y-ay)*by)/(bx*bx+by*by),0.,1.); best=std::min(best,std::hypot(x-ax-bx*t,y-ay-by*t)); }
    return best;
}
// Mud that falls dry. What is shallow in the bay of the mud flats becomes plains of a hand above and below the sea; what is deep stays deep and is the way for boats. Through the plains runs a tree of
// gullies, wide and deep where they reach the sea, thin as a finger at the shore. They bend, and nowhere run beside each other in straight lines. The harbour of the bay and the water of its races keep their depth.
double Relief(double x,double y,double h)
{
    if(Bare || h>1.3 || h<-3.4 || shape::SeabedAt(x,y)!=shape::Seabed::Mud) return h;
    const auto smooth=[](double a) { a=std::clamp(a,0.,1.); return a*a*(3.-2.*a); };
    const double wx=x+26.*(Wave(x/46.,y/46.,41)-.5)+8.*(Wave(x/13.,y/13.,42)-.5),wy=y+26.*(Wave(x/46.+5.,y/46.,43)-.5)+8.*(Wave(x/13.+5.,y/13.,44)-.5);
    const auto creek=[&](double size,double wide,uint32_t k) { const double v=std::abs(Wave(wx/size,wy/size,k)-.5)*size*1.7; return smooth(1.-v/wide); };
    const double plain=smooth((h+3.3)/1.5)*smooth((std::hypot(x+2110.,y+1240.)-330.)/110.);           // how much of a plain it is here
    if(plain>0.) h+=(std::max(h,std::min(.62,.13+.42*(Wave(x/95.,y/95.,45)-.5)+.16*(Wave(x/31.,y/31.,46)-.5)+.16*smooth((h+1.4)/1.6)))-h)*plain;
    const double sea=std::clamp((.5-h)/1.4,0.,1.);
    h=h-std::max({creek(230.,11.,50)*1.35*plain,creek(120.,3.+4.5*std::max(sea,.35*plain),51)*(.35+.55*std::max(sea,.4*plain)),creek(47.,1.6+1.2*sea,52)*(.20+.22*sea),creek(19.,.75,53)*.12})+.05*(Wave(x/5.,y/5.,54)-.5);
    const double way=smooth((34.-Fairway(x,y))/19.); return h-(h+2.2>0.?(h+2.2)*way:0.);
}
const char* const ShellName[ShellKinds]={"mossel_a","wad_hoop_a","wad_prik_a","wad_prik_b","flowers_zeekraal_a","flowers_zeekraal_b","grass_slijk_a","grass_slijk_b","flowers_lamsoor_a","flowers_lamsoor_b","wad_schelp_a","wad_schelp_b","wad_vloed_a","wad_vloed_b"};
const float ShellFar[ShellKinds]={85.f,34.f,600.f,600.f,70.f,70.f,150.f,150.f,75.f,75.f,32.f,32.f,90.f,90.f};
const std::vector<Shell>& Shells()
{
    static const std::vector<Shell> all=[] {
        // The world has sixty million of these cells and mud lies in one corner of it: only what can be mud is asked, eight rows at a time by whoever has nothing to do.
        std::vector<Shell> all_; const Where muddy(shape::Seabed::Mud,3.); constexpr int Rows=8;
        const auto each=[&](double step,uint32_t k,auto what) { const int W=int(2*world::HalfX/step),H=int(2*world::HalfY/step); const std::vector<Shell> more=Crew<Shell>((H+Rows-1)/Rows,[&](int part,std::vector<Shell>& out) { for(int j=part*Rows;j<std::min(H,(part+1)*Rows);j++) muddy.Row(j,W,step,[&](int i) { const double x=-world::HalfX+(i+Dice(i,j,k))*step,y=-world::HalfY+(j+Dice(i,j,k+1))*step; if(shape::SeabedAt(x,y)==shape::Seabed::Mud) what(out,i,j,x,y); }); }); all_.insert(all_.end(),more.begin(),more.end()); };
        // Banks: where two slow waves are both nearly zero, so that they are long, bent, and broken here and there.
        each(1.5,61,[&](std::vector<Shell>& out,int i,int j,double x,double y) {
            const double line=std::abs(Wave(x/62.,y/62.,63)-.5)*62.*1.7,gap=Wave(x/27.,y/27.,64); if(line>3.0*(gap-.34) || gap<.52) return;
            const double z=Terrain(x,y); if(z<-.75 || z>.30) return;
            out.push_back({float(x),float(y),float(z-.02),float(Dice(i,j,65)*6.2832),float(.8+.7*Dice(i,j,66)),0}); });
        each(2.6,71,[&](std::vector<Shell>& out,int i,int j,double x,double y) {
            const bool worm=Dice(i,j,73)<=std::clamp((Wave(x/21.,y/21.,74)-.46)*3.,0.,.85),shell=!worm && Dice(i,j,77)<std::clamp((Wave(x/15.,y/15.,78)-.42)*1.6,.03,.42); if(!worm && !shell) return;      // worms where they like it, and between them what the water left lying
            const double z=Terrain(x,y); if(z<-.35 || z>(worm?.55:.95)) return;
            if(shell) { out.push_back({float(x),float(y),float(z-.002),float(Dice(i,j,75)*6.2832),float(.85+.5*Dice(i,j,76)),int8_t(10+(Dice(i,j,79)<.4))}); return; }
            out.push_back({float(x),float(y),float(z-.004),float(Dice(i,j,75)*6.2832),float(.8+.9*Dice(i,j,76)),1}); });
        // The branches: every 46 metres along the way, by turns on this side and that, where the mud beside the deep water begins.
        constexpr int N=int(sizeof(Way)/sizeof(Way[0])); double left=20.; int n=0; for(int k=0;k+1<N;k++) { const double bx=Way[k+1][0]-Way[k][0],by=Way[k+1][1]-Way[k][1],l=std::hypot(bx,by); for(;left<l;left+=46.) { const double side=n++%2?1.:-1.,mx=Way[k][0]+bx*left/l,my=Way[k][1]+by*left/l;
            for(double d=0.;d<60.;d+=1.) { const double x=mx-by/l*d*side,y=my+bx/l*d*side; if(Fairway(x,y)<24.) continue; const double z=Terrain(x,y); if(z>-2.6 && z<.5 && Fairway(x,y)<40.) all_.push_back({float(x),float(y),float(z),float(Dice(n,k,81)*.7-.35),float(.9+.35*Dice(n,k,82)-std::min(0.,z)*.12),int8_t(Dice(n,k,83)<.35?3:2)}); break; } } left-=l; }
        // What grows: each sort at its own height above the sea, in fields with crooked edges, thinning out where the next begins.
        each(1.7,91,[&](std::vector<Shell>& out,int i,int j,double x,double y) {
            const double z=Terrain(x,y); if(z<.22 || z>1.15) return;
            // The line where the last tide turned: weed, straw and shells in long bent strings just above the highest water, with holes in them. Every piece lies along the line.
            if(std::abs(z-.38)<.12) { const double gx=(Terrain(x+1.5,y)-Terrain(x-1.5,y))/3.,gy=(Terrain(x,y+1.5)-Terrain(x,y-1.5))/3.,s=std::hypot(gx,gy),off=std::abs(z-.375-.03*(Wave(x/33.,y/33.,98)-.5))/std::max(s,.006); if(off<.75 && Wave(x/12.,y/12.,99)>.40) { out.push_back({float(x),float(y),float(z-.006),float(std::atan2(gx,-gy)),float(.85+.4*Dice(i,j,96)),int8_t(12+(Dice(i,j,97)<.45))}); return; } }
            if(Fairway(x,y)<30.) return; const double f=Wave(x/38.,y/38.,92)*.7+Wave(x/9.,y/9.,93)*.3,d=Dice(i,j,94); const auto put=[&](int kind) { out.push_back({float(x),float(y),float(z-.01),float(Dice(i,j,95)*6.2832),float(.75+.55*Dice(i,j,96)),int8_t(kind+(Dice(i,j,97)<.4))}); };
            if(z>.50+.1*(d-.5)) { if(f>.44 && d<.66) put(8); else if(f<.42 && d<.38) put(6); } else if(z>.28+.08*(d-.5)) { if(f>.46 && d<.72) put(4); else if(f<.42 && d<.42) put(6); } });
        return all_; }();
    return all;
}
bool Polar(double x,double y) { return y<-3890. && x>1010. && !(y>-4140. && x<2200.); }
const char* const CragName[CragKinds]={"ijs_rug_a","ijs_rug_b","ijs_rug_c","ijs_schol_a","ijs_schol_b","ijs_schol_c","sneeuw_duin_a","sneeuw_duin_b","sneeuw_duin_c"};
const std::vector<Crag>& Crags()
{
    static const std::vector<Crag> all=[] {
        std::vector<Crag> out; struct Round { float x,y,r; }; std::vector<Round> hard; const auto free=[&](double x,double y,double r) { for(const Haven& h:Havens) { const double c=std::cos(h.dir*Haven::Circle/360.),t=std::sin(h.dir*Haven::Circle/360.),u=(x-h.x)*c+(y-h.y)*t,v=(y-h.y)*c-(x-h.x)*t; if(u>-24.-r && u<h.Long()+6.+r && std::abs(v)<10.+r) return false; }      // (bruggen: not on the jetty of a small harbour, nor on the way up from it)
        double away,z,along; int which; if(shape::Kept(x,y)>.05 || Near(x,y,r+3.) || RoadNear(x,y,r+12.,away,z,which,along)) return false; for(const Round& q:hard) if(std::hypot(q.x-x,q.y-y)<q.r+r) return false; for(const auto& line:Slides()) if(std::hypot(line[0].x-x,line[0].y-y)<90.) for(const Dot& p:line) if(std::hypot(p.x-x,p.y-y)<r+2.5) return false; return true; };
        const auto each=[&](double step,uint32_t k,auto what) { const int W=int(2*world::HalfX/step),H=int((900.+world::HalfY)/step); for(int j=0;j<H;j++) for(int i=0;i<W;i++) { const double x=-world::HalfX+(i+Dice(i,j,k))*step,y=-world::HalfY+(j+Dice(i,j,k+1))*step; what(i,j,x,y); } };
        // The foot of the ice: along the water of the cold land the swell piles up broken ice, in banks with openings of ten metres and more between them, so that he gets ashore everywhere.
        each(5.5,131,[&](int i,int j,double x,double y) {
            if(!Polar(x,y) || Wave(x/31.,y/31.,132)<.47) { return; }
            const double z=Terrain(x,y); if(z<.10 || z>1.0) return;
            const double gx=Terrain(x+3.,y)-Terrain(x-3.,y),gy=Terrain(x,y+3.)-Terrain(x,y-3.),s=std::hypot(gx,gy)/6.; if(s<.02 || s>.55) return; const int kind=Dice(i,j,134)<.45?0:Dice(i,j,134)<.80?1:2; const double size=.62+.36*Dice(i,j,135),r=(kind==0?6.6:kind==1?4.4:2.8)*size; if(!free(x,y,r*.72)) return;
            const double yaw=std::atan2(gx,-gy); double low=z; for(double d:{-.8,-.4,.4,.8}) low=std::min(low,Terrain(x+std::cos(yaw)*r*d,y+std::sin(yaw)*r*d)); if(z-low>1.4) return; hard.push_back({float(x),float(y),float(r*.72)}); out.push_back({float(x),float(y),float(low*.5+z*.5-.12),float(yaw),float(size),int8_t(kind)}); });
        // Ridges follow the lines where two fields of ice met: where a slow wave passes its middle. Plates on edge stand near them.
        const auto seam=[](double x,double y) { return Wave(x/88.,y/88.,101)*.8+Wave(x/27.,y/27.,102)*.2-.5; };
        each(9.,103,[&](int i,int j,double x,double y) {
            if(!Polar(x,y)) return;
            const double z=Terrain(x,y),s=seam(x,y); if(z<.5 || std::abs(s)>.016) return; const double gx=seam(x+3.,y)-seam(x-3.,y),gy=seam(x,y+3.)-seam(x,y-3.); const int kind=Dice(i,j,104)<.34?0:Dice(i,j,104)<.70?1:2; const double size=.8+.45*Dice(i,j,105),r=(kind==0?6.6:kind==1?4.4:2.8)*size; if(!free(x,y,r)) return;
            const double yaw=std::atan2(gx,-gy); double low=z; for(double d:{-.8,-.4,.4,.8}) low=std::min(low,Terrain(x+std::cos(yaw)*r*d,y+std::sin(yaw)*r*d)); if(z-low>1.6) return; hard.push_back({float(x),float(y),float(r)}); out.push_back({float(x),float(y),float(low*.6+z*.4-.05),float(yaw),float(size),int8_t(kind)}); });
        each(13.,111,[&](int i,int j,double x,double y) {
            if(!Polar(x,y)) return;
            const double z=Terrain(x,y); if(z<.4 || Dice(i,j,112)>(std::abs(seam(x,y))<.07?.36:.006)) return; const int kind=3+int(Dice(i,j,113)*2.999); const double size=.7+.7*Dice(i,j,114); if(!free(x,y,2.6*size)) return; hard.push_back({float(x),float(y),float(2.2*size)}); out.push_back({float(x),float(y),float(z-.04),float(Dice(i,j,115)*6.2832),float(size),int8_t(kind)}); });
        // Banks of snow: over all open snow, in fields; the wind comes from the west.
        each(15.,121,[&](int i,int j,double x,double y) {
            const double f=Wave(x/120.,y/120.,122); if(Dice(i,j,123)>(f-.36)*1.5) return; const shape::Country c=shape::CountryAt(x,y); if(c.first!=shape::Biome::Snow || c.share>.3) return; const double z=Terrain(x,y); if(z<1.2) return; const double s=std::hypot(Terrain(x+5.,y)-Terrain(x-5.,y),Terrain(x,y+5.)-Terrain(x,y-5.))*.1; if(s>.24) return;
            const double d=Dice(i,j,124); const int kind=d<.3?6:d<.65?7:8; const double size=.7+.7*Dice(i,j,125); if(!free(x,y,1.5)) return; const double yaw=.25+.35*(Wave(x/300.,y/300.,126)-.5)+.2*(Dice(i,j,127)-.5);
            // The whole bank has to lie on the snow: over the edge of the beach it hung above the water with a straight sharp end.
            { const double L=(kind==6?6.4:kind==7?4.1:2.3)*size,W=(kind==6?3.6:kind==7?2.4:1.1)*size,c0=std::cos(yaw),s0=std::sin(yaw); double least=z,most=z; for(int k=0;k<8;k++) { const double u=L*std::cos(k*.7854),v=W*std::sin(k*.7854),h=Terrain(x+u*c0-v*s0,y+u*s0+v*c0); least=std::min(least,h); most=std::max(most,h); } if(least<1.1 || most-least>1.5*size) return; }
            out.push_back({float(x),float(y),float(z-.05-s*.8),float(yaw),float(size),int8_t(kind)}); });
        return out; }();
    return all;
}
double Track(double x,double y,double* way)
{
    using B=shape::Biome; double gone=9.; switch(shape::CountryAt(x,y).first) { case B::Heath: gone=-.75; break; case B::Flowers: gone=-.4; break; case B::Steppe: gone=-.35; break; case B::Meadow: case B::Wood: gone=-.2; break;
        case B::Tundra: gone=-.1; break; case B::Giants: gone=0.; break; case B::Pine: gone=.1; break; default: return 99.; }
    const auto s=[](double a) { return std::sin(a); }; const auto c=[](double a) { return std::cos(a); }; const auto fade=[](double from,double to,double v) { const double t=std::clamp((v-from)/(to-from),0.,1.); return t*t*(3.-2.*t); };
    const double p1=y*.017+.3,q1=x*.011-y*.023,r1=y*.061+x*.02,p2=x*.015+2.,q2=y*.012+x*.019,r2=x*.057-y*.013;
    const double u=x*.030+y*.012+1.9*s(p1)+1.1*s(q1)+.28*s(r1),v=y*.027-x*.010+2.*s(p2)+.9*s(q2)+.28*s(r2);
    const double ux=.030+.0121*c(q1)+.0056*c(r1),uy=.012+.0323*c(p1)-.0253*c(q1)+.01708*c(r1),vx=-.010+.030*c(p2)+.0171*c(q2)+.01596*c(r2),vy=.027+.0108*c(q2)-.00364*c(r2);
    const double ga=s(x*.0083+1.7*s(y*.0061))+.6*s(y*.0117+1.),gb=s(y*.0079+1.6*s(x*.0067+2.))+.6*s(x*.0109);
    const double a=std::abs(s(u))/std::max(std::hypot(ux,uy),.018)+1.5*fade(gone+.3,gone,ga),b=std::abs(s(v))/std::max(std::hypot(vx,vy),.018)+1.5*fade(gone+.4,gone+.1,gb);
    if(way) *way=a<b?std::atan2(ux,-uy):std::atan2(vx,-vy);
    return std::min(a,b);
}
const std::vector<std::vector<Dot>>& Slides()
{
    static const std::vector<std::vector<Dot>> all=[] {
        constexpr double Leg=2.5; struct Run { double worth; bool ice; std::vector<Dot> line; };
        // One slide from here: every step where the ground falls, looked at over twelve metres so that no stone turns it, and never a sharp bend.
        const auto trace=[](std::vector<Run>& runs,double x,double y,bool ice) {
            Run r{0.,ice,{}}; double way=0.,steep=0.; for(int k=0;k<29;k++) {
                const double gx=(Terrain(x+6.,y)-Terrain(x-6.,y))/12.,gy=(Terrain(x,y+6.)-Terrain(x,y-6.))/12.,fall=std::hypot(gx,gy); if(fall>.72) return; const bool flat=fall<.13; if(flat && k<14) return;
                double turn=std::remainder(std::atan2(-gy,-gx)-way,6.28318530718); if(!k) { way+=turn; turn=0.; } if(std::abs(turn)>1.3 && !flat) return; way+=flat?0.:std::clamp(turn,-.24,.24);
                const double ax=-std::sin(way),ay=std::cos(way); double z=Terrain(x,y),low=z; for(double d:{-.8,.8}) { const double e=Terrain(x+ax*d,y+ay*d); z=std::max(z,e); low=std::min(low,e); } if(z-low>.75 || low<1.3) return;
                r.line.push_back({x,y,z+.10}); steep+=fall; if(flat) break; x+=std::cos(way)*Leg; y+=std::sin(way)*Leg; }
            const size_t n=r.line.size(); if(n<15) return; for(size_t k=1;k<n;k++) if(r.line[k].z>r.line[k-1].z+.15) return;
            for(int turn=0;turn<2;turn++) for(size_t k=1;k+1<n;k++) r.line[k].z=std::max(r.line[k].z,(r.line[k-1].z+r.line[k].z*2.+r.line[k+1].z)*.25);          // no humps; the snow under it fills the hollows
            const double drop=r.line.front().z-r.line.back().z; if(drop<7.) return; double away,q,along; int which; for(size_t k=0;k<n;k+=2) { const Dot& p=r.line[k]; if(shape::Kept(p.x,p.y)>.05 || Near(p.x,p.y,5.) || RoadNear(p.x,p.y,16.,away,q,which,along)) return; }
            // The best one is long, not too steep, and people come near it.
            const double mean=steep/n; r.worth=n*Leg*.5+drop-60.*std::abs(mean-.34)+(!ice && RoadNear(r.line.back().x,r.line.back().y,170.,away,q,which,along)?45.:0.)+(ice?200.:0.); runs.push_back(std::move(r)); };
        std::vector<Run> runs=Crew<Run>(int(std::ceil((world::HalfY+800.)/19.)),[&](int part,std::vector<Run>& mine) { const double y=-world::HalfY-800.+part*19.; for(double x=-world::HalfX;x<world::HalfX;x+=19.) {
            const bool ice=Polar(x,y); if(!ice) { const shape::Country c=shape::CountryAt(x,y); if(c.first!=shape::Biome::Snow || c.share>.2) continue; } const double z=Terrain(x,y); if(z<(ice?6.:9.)) continue; trace(mine,x,y,ice);
            if(ice) for(int k=1;k<9;k++) trace(mine,x+(k%3-1)*6.3,y+(k/3-1)*6.3,true); } });          // the ice island is small and low: looked at three times as closely
        std::stable_sort(runs.begin(),runs.end(),[](const Run& a,const Run& b) { return a.worth>b.worth; });
        std::vector<std::vector<Dot>> out; int ices=0,snows=0; for(Run& r:runs) { int& n=r.ice?ices:snows; if(n>=(r.ice?4:8)) continue; bool free=true; for(const auto& o:out) if(std::hypot(o[0].x-r.line[0].x,o[0].y-r.line[0].y)<(r.ice?170.:420.)) { free=false; break; } if(free) { n++; out.push_back(std::move(r.line)); } }
        return out; }();
    return all;
}
double Fits(double tall,bool rock,double x,double y,double z)
{
    if(Polar(x,y) || Track(x,y)<(tall<2.5?.85:1.15)) return 0.;
    if(rock || tall<2.5 || z<8.) return 1.;
    // A ledge: within sixteen metres the land falls away on one side and rises on the other. A plain slope does so too, but there the middle is no step: its ground is as steep as what is round it.
    int falls=0,rises=0; for(int k=0;k<8;k++) { const double a=k*.7854,d=Terrain(x+std::cos(a)*16.,y+std::sin(a)*16.)-z; falls+=d<-11.; rises+=d>11.; } if(!falls || !rises) return 1.;
    const double f=Wave(x/33.,y/33.,131)*.7+Wave(x/12.,y/12.,132)*.3; return std::clamp((f-.50)*7.,.04,1.);
}
double Tide(double hours) { const double w=std::cos((hours-1.5)/12.*6.28318530718); return .17+.17*w; }      // high at half past one, at night and by day; low at half past seven
double TideShare(double x,double y)
{
    if(!shape::BedNear(shape::Seabed::Mud,x-52.1,y-52.1,x+52.1,y+52.1)) return 0.;
    const double g=Terrain(x,y); if(g>1.2 || g<-2.4) return 0.;
    int mud=0; for(int k=0;k<8;k++) for(int r=1;r<=2;r++) mud+=shape::SeabedAt(x+std::cos(k*.7854)*r*26.,y+std::sin(k*.7854)*r*26.)==shape::Seabed::Mud;
    const double t=std::clamp((mud-3)/9.,0.,1.); return t*t*(3.-2.*t)*std::clamp((g+2.4)/1.,0.,1.);
}
std::vector<double> TideNet(int a0,int b0,int cols,int rows,double step)
{
    return Crew<double>(rows,[&](int j,std::vector<double>& out) { out.reserve(size_t(cols)); for(int i=0;i<cols;i++) out.push_back(TideShare((a0+i)*step,(b0+j)*step)); });
}
}
