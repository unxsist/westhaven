#include "IslandSim.h"
#include "IslandRailBrug.h"
#include "IslandCityPlan.h"
#include <algorithm>
#include <cmath>
#include <cstring>

// The bridges of the railway that have a look of their own: a slender white viaduct through the cities and over the turquoise sea, bows of steel over
// the big water, high arches of stone in the mountains, a trestle of timber by the gold town. Where every piece and every leg comes is worked out here,
// so that Tests/Rail.cpp can see that nothing stands on a road; IslandRailway.inl only lays the models down (Tools/rail/brug.py).
namespace island
{
namespace railbrug                                  // a name of its own: the game puts several files into one parcel for the compiler
{
using std::abs; using std::max; using std::min;

struct Manner { const char* name; RailBridge::Look look; int bows; RailBridge::Look bow; double amid; };         // bows: how many we would like, amid: the middle of them along the span (0..1)
constexpr Manner Manners[]={
    {"Baaibrug",RailBridge::Stone,1,RailBridge::Red,.617},                               // arches of stone, and over the way out of the harbour one red bow
    {"Stadsdam",RailBridge::White,0,RailBridge::White,0.}, {"Stadsbaan",RailBridge::White,0,RailBridge::White,0.}, {"Stadsboog",RailBridge::White,0,RailBridge::White,0.},
    {"Eilandjesbrug",RailBridge::White,0,RailBridge::White,0.}, {"Turkooisbrug",RailBridge::White,3,RailBridge::Yellow,.40},
    {"Grote Spoorbrug",RailBridge::White,5,RailBridge::Yellow,.5}, {"Hoge Boog",RailBridge::White,3,RailBridge::Red,.5},
    {"Fjordmondbrug",RailBridge::Tall,0,RailBridge::Tall,0.}, {"Hoge Fjordbrug",RailBridge::Tall,0,RailBridge::Tall,0.}, {"Ravijnbrug",RailBridge::Tall,0,RailBridge::Tall,0.}, {"Winterbrug",RailBridge::Tall,0,RailBridge::Tall,0.},
    {"Houten Brug",RailBridge::Timber,0,RailBridge::Timber,0.}, {"Kleine Houten Brug",RailBridge::Timber,0,RailBridge::Timber,0.}};

// Every place where a road comes near this bridge: how far along and beside it, how high it lies there.
struct Asphalt { double s,off,half,z; };
std::vector<Asphalt> Roads(const RailSpan& span,const std::vector<Street>& streets)
{
    std::vector<RailPoint> line; std::vector<double> at;
    double x0=1.e9,x1=-1.e9,y0=1.e9,y1=-1.e9;
    for(double s=span.from;s<=span.to+.01;s+=4.) { const RailPoint p=RailAt(s); line.push_back(p); at.push_back(s); x0=min(x0,p.x-30.); x1=max(x1,p.x+30.); y0=min(y0,p.y-30.); y1=max(y1,p.y+30.); }
    std::vector<Asphalt> out;
    for(const Street& way:streets) {
        const size_t n=way.line.size();
        for(size_t k=0;k+(way.closed?0:1)<n;k++) {
            const Waypoint a=way.line[k],b=way.line[(k+1)%n];
            if(max(a.x,b.x)<x0 || min(a.x,b.x)>x1 || max(a.y,b.y)<y0 || min(a.y,b.y)>y1) continue;
            const int steps=max(1,int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)/3.)));
            for(int i=0;i<=steps;i++) {
                const double t=double(i)/steps,x=a.x+(b.x-a.x)*t,y=a.y+(b.y-a.y)*t,z=a.z+(b.z-a.z)*t;
                double least=1.e9; size_t best=0;
                for(size_t j=0;j<line.size();j++) { const double d=std::hypot(line[j].x-x,line[j].y-y); if(d<least) { least=d; best=j; } }
                if(least>30.) continue;
                const RailPoint& p=line[best];
                const double dx=x-p.x,dy=y-p.y;
                out.push_back({at[best]+dx*std::cos(p.yaw)+dy*std::sin(p.yaw),dy*std::cos(p.yaw)-dx*std::sin(p.yaw),way.width*.5,z});
            }
        }
    }
    return out;
}
// How much a leg here is in the way (0: not at all). `wide`: half its size, `beside`: how far to the right of the line it stands.
double Bad(const std::vector<Asphalt>& roads,double s,double wide,double beside=0.)
{
    const RailPoint p=RailAt(s); const double x=p.x-std::sin(p.yaw)*beside,y=p.y+std::cos(p.yaw)*beside;
    double bad=0.;
    for(const Asphalt& r:roads) if(r.z<p.z-1.) { const double d=std::hypot(r.s-s,r.off-beside)-r.half-wide; if(d<1.) bad=max(bad,1.-d); }
    if(wijk::Planned(x,y)) { const double free=wijk::Clear(wijk::Of(wijk::TownAt(x,y)),x,y,8.)-wide; if(free<.6) bad=max(bad,.6-free); }
    return bad;
}
double Soil(double s,double along,double aside,double beside=0.)
{
    const RailPoint p=RailAt(s); const double c=std::cos(p.yaw),d=std::sin(p.yaw); double low=1.e9;
    for(double u:{-along,along}) for(double v:{beside-aside,beside+aside}) low=min(low,Terrain(p.x+c*u-d*v,p.y+d*u+c*v));
    return low;
}
// A road runs along below the line, or it is too wide to step over: a frame with a leg on either side of it. The narrowest that stands free.
constexpr double Beam=1.6;
bool Frame(const std::vector<Asphalt>& roads,double s,RailBridge::Leg& leg)
{
    const RailPoint p=RailAt(s); const double top=p.z+RailBridge::Under;
    std::vector<double> sides[2];
    for(int e=0;e<2;e++) for(double d=2.6;d<19.;d+=.8) { const double at=e?d:-d; if(Bad(roads,s,.75,at)<=0.) sides[e].push_back(at); }
    double least=26.;
    for(double a:sides[0]) for(double b:sides[1]) {
        if(b-a>=least || max(-a,b)>4.5*min(-a,b)) continue;
        bool fine=true;                                                                  // a lorry fits below the beam
        for(const Asphalt& r:roads) if(abs(r.s-s)<r.half+1.5 && r.off>a-r.half && r.off<b+r.half && r.z<p.z-1. && r.z>top-Beam-5.) { fine=false; break; }
        const double f=Soil(s,.6,.8,a),g=Soil(s,.6,.8,b);
        if(!fine || max(f,g)>top-Beam-.5) continue;
        least=b-a; leg={s,RailBridge::Under,f,RailBridge::White,false,0.,false,a,b,g};
    }
    return least<26.;
}

// The legs of the white one: about every 24 m, moved along until it stands clear of the asphalt.
void White(RailBridge& b,const std::vector<Asphalt>& roads,double from,double to,bool leg0,bool leg1)
{
    const auto stand=[&](double s) {
        const RailPoint p=RailAt(s); const double foot=Soil(s,.6,.8);
        if(p.z+RailBridge::Under-foot<1.5) return;                                   // there it lies on the bank
        if(Bad(roads,s,.75)>.5) return;                                              // no room at all: the girder reaches over it
        const bool dry=foot>.4, bench=dry && Bad(roads,s,1.75)<=0. && p.z-foot>6.2;
        b.legs.push_back({s,RailBridge::Under,foot,RailBridge::White,bench,Bad(roads,s,.75)});
    };
    if(leg0) stand(from);
    const int bays=max(1,int(std::lround((to-from)/24.)));
    for(int k=1;k<bays;k++) {
        const double want=from+(to-from)*k/bays; double best=want,least=1.e9;
        for(double d=0.;d<=8.01 && least>0.;d+=1.) for(double way:{1.,-1.}) { const double bad=Bad(roads,want+way*d,.75)*10.+d*.01; if(bad<least) { least=bad; best=want+way*d; } if(bad<=d*.01) { least=0.; break; } }
        if(Bad(roads,best,.75)>.2) {
            RailBridge::Leg frame; bool found=false;
            for(double d=0.;d<=10. && !found;d+=2.) for(double way:{1.,-1.}) if(!found && Frame(roads,want+way*d,frame)) found=true;
            if(found) { b.legs.push_back(frame); continue; }
        }
        stand(best);
    }
    if(leg1) stand(to);
}

// False: a road runs along below it, and piers this broad have no place.
bool Tall(RailBridge& b,const std::vector<Asphalt>& roads,double from,double to)
{
    // The bays, and how much smaller the first one is, that give the least trouble with roads: a pier beside the asphalt, and room for a bus under the arch.
    int best=0; double least=1.e9,small=1.;
    for(int n=max(1,int((to-from)/28.5));n<=int((to-from)/18.5)+1;n++) for(double first:{1.,.9,.8,.7,.6}) {
        const double bay=(to-from)/(n-1+first),start=from-(1.-first)*bay; double bad=0.;       // where the first one would have begun
        if(n>1 && (bay<19. || bay>28.5)) continue;
        for(int k=0;k<=n;k++) { const double s=k?start+k*bay:from; if(RailAt(s).z-Soil(s,1.,1.)>6.) bad+=Bad(roads,s,2.6); }
        for(const Asphalt& r:roads) if(abs(r.off)<r.half+3.6 && r.s>from && r.s<to) {
            const double z=RailAt(r.s).z; if(r.z>z-1.) continue;
            const double x=abs(std::fmod(r.s-start,bay)-bay*.5)*24./bay, roof=x<9.6?z-12.+std::sqrt(9.7*9.7-x*x):-1.e9;
            if(roof-r.z<5.2) bad+=.1;
        }
        bad+=abs(bay-24.)*.002+(1.-first)*.05;
        if(bad<least) { least=bad; best=n; small=first; }
    }
    if(!best) return false;
    const double bay=(to-from)/(best-1+small),start=from-(1.-small)*bay; int held=0;
    for(int k=0;k<best;k++) b.pieces.push_back({k?start+k*bay:from,start+(k+1)*bay,RailBridge::Tall,0,false});
    for(int k=0;k<=best;k++) { const double s=k?start+k*bay:from; b.legs.push_back({s,-12.,max(-30.,Soil(s,2.4,3.6)),RailBridge::Tall,false,Bad(roads,s,2.4)}); held+=b.legs.back().bad>.5; }
    if(!held) return true;
    b.pieces.clear(); b.legs.clear(); return false;
}

void Timber(RailBridge& b,const std::vector<Asphalt>& roads,double from,double to)
{
    const int n=max(1,int(std::lround((to-from)/6.))); const double bay=(to-from)/n;
    for(int k=0;k<n;k++) b.pieces.push_back({from+k*bay,from+(k+1)*bay,RailBridge::Timber,0,false});
    for(int k=0;k<=n;k++) {
        const double s=from+k*bay,foot=Soil(s,.2,3.); const RailPoint p=RailAt(s);
        if(p.z-1.08-foot<.6) continue;
        const double wide=2.4+.19*(p.z-foot);                                            // the frames grow wider going down
        if(Bad(roads,s,wide)>0.) continue;                                               // over a road the timber reaches from frame to frame
        b.legs.push_back({s,-1.08,foot,RailBridge::Timber,k<n && Bad(roads,s+bay*.5,3.6)<=0. && k%5==2,0.,false});
    }
    // The crosses of a frame reach on to the next one; where there is none (a road, the bank) they reach back.
    for(size_t k=0;k<b.legs.size();k++) b.legs[k].back=k+1==b.legs.size() || b.legs[k+1].s-b.legs[k].s>bay+1.;
    // A wide gap over a road: trusses beside the deck carry it.
    for(size_t k=0;k+1<b.legs.size();k++) {
        const double a=b.legs[k].s,gap=b.legs[k+1].s-a; const int bays=int(std::lround(gap/bay)); const RailPoint mid=RailAt(a+gap*.5);
        if(bays<3 || mid.z-Terrain(mid.x,mid.y)<5.) continue;
        for(int j=0;j<bays;j++) b.truss.push_back({a+j*bay,a+(j+1)*bay,RailBridge::Timber,j>0 && j+1<bays,j*2>=bays});
    }
}

std::vector<RailBridge> Plan(const std::vector<Street>& streets)
{
    std::vector<RailBridge> out;
    const auto& spans=RailSpans();
    for(size_t i=0;i<spans.size();i++) {
        const RailSpan& span=spans[i];
        if(span.on!=Footing::Bridge) continue;
        const Manner* m=nullptr;
        for(const Manner& one:Manners) if(!std::strcmp(one.name,span.name)) m=&one;
        RailBridge::Look look=m?m->look:RailBridge::Stone;
        if(!m) {                                                                         // a nameless one is stone; a high one gets the wide arches
            double high=0.; for(double s=span.from;s<=span.to;s+=6.) { const RailPoint p=RailAt(s); high=max(high,p.z-max(0.,Terrain(p.x,p.y))); }
            if(high>25. && span.to-span.from<700.) look=RailBridge::Tall;
        }
        RailBridge b; b.span=int(i); b.look=look;
        if(look==RailBridge::Stone) {
            if(m) {
                const double a=span.from+(span.to-span.from)*m->amid-48.;
                for(int j=0;j<12;j++) b.pieces.push_back({a+j*8.,a+(j+1)*8.,m->bow,j<6?j:11-j,j>=6});
                for(double s:{a,a+96.}) b.legs.push_back({s,-1.6,max(-30.,Soil(s,1.6,4.2)),m->bow,false,0.});
            }
            out.push_back(b); continue;
        }
        const std::vector<Asphalt> roads=Roads(span,streets);
        if(look==RailBridge::Tall && Tall(b,roads,span.from,span.to)) {}
        else if(look==RailBridge::Timber) Timber(b,roads,span.from,span.to);
        else {
            b.look=RailBridge::White;
            // Bows stand where nothing goes over the line, no wire hangs and there is water under them.
            std::vector<double> bows;
            const double length=span.to-span.from;
            if(m && m->bows>0) for(int count=m->bows;count>0 && bows.empty();count--) for(double move=0.;move<length && bows.empty();move+=12.) for(double way:{1.,-1.}) {
                const double a=span.from+length*m->amid-count*48.+way*move,e=a+count*96.;
                if(a<span.from+12. || e>span.to-12.) continue;
                bool fine=true;
                for(double s=a;s<=e && fine;s+=8.) { const RailPoint p=RailAt(s); fine=!Wired(s) && Terrain(p.x,p.y)<-1.; }
                for(const Asphalt& r:roads) if(fine && r.s>a-8. && r.s<e+8. && abs(r.off)<r.half+7. && r.z>RailAt(r.s).z-7.) fine=false;
                if(fine) { for(int k=0;k<count;k++) bows.push_back(a+k*96.); break; }
            }
            struct Bow { double from,to; RailBridge::Look look; };
            std::vector<Bow> laid;
            double done=span.from;
            for(size_t k=0;k<bows.size();k++) {
                if(bows[k]-done>.5) White(b,roads,done,bows[k],k==0,false);
                laid.push_back({bows[k],bows[k]+96.,m->bow});
                for(double s:{bows[k],bows[k]+96.}) if(std::none_of(b.legs.begin(),b.legs.end(),[&](const RailBridge::Leg& l) { return abs(l.s-s)<4.; })) b.legs.push_back({s,-1.6,max(-30.,Soil(s,1.6,4.2)),m->bow,false,Bad(roads,s,1.6)});
                done=bows[k]+96.;
            }
            White(b,roads,done,span.to,bows.empty(),true);
            std::sort(b.legs.begin(),b.legs.end(),[](const RailBridge::Leg& p,const RailBridge::Leg& q) { return p.s<q.s; });
            // Where the streets of a town leave no room for a leg over a long way, a red bow carries the line from leg to leg.
            for(size_t k=0;k+1<b.legs.size();k++) {
                RailBridge::Leg &one=b.legs[k],&two=b.legs[k+1]; const double a=one.s,z=two.s;
                if(z-a<60. || z-a>120. || (one.look!=RailBridge::White && !one.extra) || two.look!=RailBridge::White) continue;
                bool fine=one.right<=0. && two.right<=0.; const RailPoint mid=RailAt((a+z)*.5);
                fine=fine && mid.z-max(0.,Terrain(mid.x,mid.y))>6.;
                for(const Asphalt& r:roads) if(fine && r.s>a-6. && r.s<z+6. && abs(r.off)<r.half+7. && r.z>RailAt(r.s).z-3.) fine=false;
                // Not over a platform: its feet and its hangers stood there in everybody's way. It comes down on the deck just before it.
                double from=a,to=z;
                for(const Station& st:Stations()) { const double p0=st.at-Rail::Halfway-2.,p1=st.at+Rail::Halfway+2.; if(from<p1 && to>p0) { if(p0-from>to-p1) to=p0; else from=p1; } }
                if(!fine || to-from<60.) continue;
                laid.push_back({from,to,RailBridge::Red});
                for(RailBridge::Leg* leg:{&one,&two}) if(leg->s>=from-.01 && leg->s<=to+.01) { leg->look=RailBridge::Red; leg->extra=true; leg->top=-1.6; }
            }
            std::sort(laid.begin(),laid.end(),[](const Bow& p,const Bow& q) { return p.from<q.from; });
            done=span.from;
            const auto lay=[&](double from,double to) { const int n=max(1,int(std::lround((to-from)/8.))); const double each=(to-from)/n; if(to-from>.05) for(int k=0;k<n;k++) b.pieces.push_back({from+k*each,from+(k+1)*each,RailBridge::White,0,false}); };
            for(const Bow& bow:laid) {
                lay(done,bow.from); const double each=(bow.to-bow.from)/12.;
                for(int j=0;j<12;j++) b.pieces.push_back({bow.from+j*each,bow.from+(j+1)*each,bow.look,j<6?j:11-j,j>=6});
                done=bow.to;
            }
            lay(done,span.to);
        }
        out.push_back(b);
    }
    return out;
}
}

std::vector<RailBridge> RailBridges(const std::vector<Street>& streets) { return railbrug::Plan(streets); }
}
