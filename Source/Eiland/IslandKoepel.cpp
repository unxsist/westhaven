#include "IslandKoepel.h"
#include "IslandSolid.h"
#include <algorithm>
#include <cmath>

namespace island::koepel
{
namespace
{
constexpr double Pi=3.14159265358979323846,Steep=Rise/Deep;
double Ease_(double v) { v=std::clamp(v,0.,1.); return v*v*(3.-2.*v); }
struct Kind { const char* model; double wide,deep,high; };                          // high: its flat roof above its floor
constexpr Kind Vault{"Wit1",6.0,4.7,3.3},Flat{"Wit2",7.2,4.7,3.3},Domed{"Wit3",6.6,4.7,3.4},Tall{"Wit4",6.0,4.7,6.0},Small{"Wit5",5.2,4.7,3.1},Shop{"Wit6",7.2,4.7,3.3},Loggia{"Wit7",7.0,4.7,6.0};
struct Free { double a0,a1; };
void Cut(std::vector<Free>& all,double a0,double a1)                                // takes a piece out of what is free
{
    std::vector<Free> left; for(const Free& f:all) { if(a1<=f.a0 || a0>=f.a1) { left.push_back(f); continue; } if(a0>f.a0) left.push_back({f.a0,a0}); if(a1<f.a1) left.push_back({a1,f.a1}); }
    all=std::move(left);
}
struct Made
{
    std::vector<Flight> flights; std::vector<House> houses; std::vector<Dome> domes; std::vector<Gap> gaps; std::vector<Thing> things; std::vector<Lamp> lamps; std::vector<Boat> boats; std::vector<Mill> mills; std::vector<Waypoint> slide;
    unsigned dice=20261223u; double Roll() { dice=dice*1664525u+1013904223u; return double(dice>>8)/16777216.; }
    double DomeAngle(int) const { return .30; }
    void Put(const Kind& k,int row,double a,double back=0.)
    {
        const double r=Edge(row)+(row?Path:Path+2.)+back; const Waypoint p=At(r,a,Level(row)); houses.push_back({k.model,row,a,r,p.x,p.y,Around(a),p.z,k.wide,k.deep,k.high,int(Roll()*6.)});
    }
    void Set(const char* model,double r,double a,int row,int sort,double turn=0.) { const Waypoint p=At(r,a,Level(row)); things.push_back({model,p.x,p.y,Around(a)+turn,p.z,sort}); }
    void Light(double r,double a,double z) { const Waypoint p=At(r,a,z); lamps.push_back({p.x,p.y,p.z,Around(a)}); }
    Made()
    {
        // The stairs, in metres along the terrace: every arrival lies near the next start, so that nobody has to look for it; one half is the mirror of the other.
        constexpr double Foot[Rows-1]={26.,17.,32.,28.,42.,39.,53.,50.},Top[Rows-1]={15.5,27.,22.,38.,32.,49.,43.,60.},Rest[Rows-1]={13.3,29.2,19.8,40.2,29.8,51.2,40.8,62.2};
        for(int row=0;row+1<Rows;row++) { const double r=Edge(row)+(row?0.:2.)+(FlightIn+FlightOut)*.5; for(int s:{1,-1}) flights.push_back({row,s*Foot[row]/r,s*Top[row]/r,s*Rest[row]/r}); }
        for(const Flight& f:flights) { const double soft=.25/Edge(f.row+1); gaps.push_back({f.row+1,std::min(f.top,f.rest)-soft*.2,std::max(f.top,f.rest)+soft*.2}); }
        for(int row=0;row<Rows;row++) {
            const double front=Edge(row)+(row?Path:Path+2.),mid=front+2.35,end=Wide-.35/mid; std::vector<Free> free{{-end,end}};
            for(const Flight& f:flights) if(f.row==row) { const double more=1.7/mid,lo=std::min({f.foot+(f.foot>f.top?more:-more),f.rest}),hi=std::max({f.foot+(f.foot>f.top?more:-more),f.rest}); Cut(free,lo,hi); }
            // The houses with a dome: one below the other, a leap apart.
            if(row+1<Rows) for(int s:{1,-1}) { const double a=s*DomeAngle(row); Put(Domed,row,a); const Waypoint p=At(mid,a,Level(row)+KapOver); domes.push_back({row,s>0?0:1,a,p.x,p.y,p.z}); Cut(free,a-3.45/front,a+3.45/front); }
            if(row==4) Cut(free,-9.5/front,9.5/front);                              // the little square half way
            if(row==Rows-1) Cut(free,-PleinHalf,PleinHalf);
            // What is left is filled with houses, the widest that fits first by chance.
            int nth=row*3;
            for(const Free& f:free) {
                double at=f.a0*front; const double to=f.a1*front; std::vector<const Kind*> in; double sum=0.;
                for(;;) {
                    const Kind* pool[]={row==0?&Shop:&Vault,&Tall,&Flat,&Small,row==0?&Shop:&Loggia,&Vault}; const Kind* k=pool[(nth++*5+int(Roll()*2.))%6];
                    if(row+1==Rows && k->high>5.) k=&Vault;                          // nothing stands higher than the rim but the mills
                    if(sum+k->wide+.25>to-at) k=&Small;
                    if(sum+k->wide+.25>to-at) break;
                    in.push_back(k); sum+=k->wide+.12;
                }
                if(in.empty()) { if(to-at>1.6) Set("Kruik1",front+1.2,(at+to)*.5/front,row,0); continue; }
                const double gap=(to-at-sum)/double(in.size()+1); at+=gap;
                for(const Kind* k:in) { const double a=(at+k->wide*.5)/front; Put(*k,row,a,row==0?0.:Roll()*.5); if(gap>1.1) Set(nth%2?"Kruik1":"Kruik2",front+.9,(at-gap*.5)/front,row,0); at+=k->wide+gap+.12; }
            }
        }
        // From the roof of a tall house you step onto the next terrace.
        for(const House& h:houses) if(h.high>5. && h.row+1<Rows) { const double w=.75/Edge(h.row+1); bool shut=false; for(const Gap& g:gaps) shut=shut || (g.row==h.row+1 && h.a+w>g.a0-.02 && h.a-w<g.a1+.02); if(!shut) gaps.push_back({h.row+1,h.a-w,h.a+w}); }
        // ---- Lanterns along the edge, where the wall is.
        for(int row=0;row<Rows;row++) { const double r=Edge(row)+.22; const int n=int(2.*Wide*r/11.); for(int k=0;k<=n;k++) { const double a=-Wide+.03+(2.*Wide-.06)*k/n; bool open=false; for(const Gap& g:gaps) open=open || (g.row==row && a>g.a0-.6/r && a<g.a1+.6/r); if(!open && !(row==Rows-1 && std::abs(a)<.09)) Light(r,a,Level(row)+(row?.86:0.)); } }
        // ---- The square half way: a well under an olive tree, benches. The one on the rim: tables with a parasol.
        for(double e:{-6.4,6.4}) Set("Kruik2",Edge(4)+6.9,e/61.,4,0);
        for(double e:{-3.6,3.6}) Set("Witbank",Edge(4)+7.1,e/61.,4,1);
        for(double e:{-.19,.19}) for(double r:{95.,101.}) Set("Tafel",r,e+(r>100.?-.03*(e>0.?1.:-1.):0.),Rows-1,2);
        for(double e:{-.235,.235}) { Set("Kruik1",91.2,e,Rows-1,0); Set("Witbank",105.,e*.55,Rows-1,1); }
        for(double e:{-.62,.62}) Set("Kraam2",Edge(0)+4.3,e*.32,0,3);
        for(double e:{-.40,.40}) { const Waypoint p=At(108.,e,0.); mills.push_back({p.x,p.y,Level(Rows-1)-.25,Around(e)}); }
        // ---- Boats at the quay, their side to it.
        constexpr struct { const char* model; double a,half,wide,turn; } Lie[]={{"Witboot1",-.80,2.3,.8,0.},{"Witboot2",-.52,2.3,.8,3.14159},{"Witboot3",.10,2.3,.8,0.},{"Witkotter",.60,3.6,1.35,0.},{"Witboot1",.92,2.3,.8,3.14159}};
        for(const auto& b:Lie) { const Waypoint p=At(Edge(0)-b.wide-.45,b.a); boats.push_back({b.model,p.x,p.y,Around(b.a)+Pi*.5+b.turn,b.half,b.wide}); }
        // ---- The slide: from the south end of the top terrace in wide swings down the slope, and out over the water.
        {
            std::vector<Waypoint> rough; constexpr int N=300; const double r0=Edge(Rows-1)+1.7,r1=13.;
            for(int i=0;i<=N;i++) {
                const double t=double(i)/N,r=r0+(r1-r0)*t,mid=1.165+.05*(1.-t),swing=std::sin(t*Pi*5.)*4.6*Ease_(t/.10)*Ease_((1.-t)/.16);
                double a=mid+swing/r; a+=(1.055-mid)*(1.-Ease_(t/.10)); if(r<34.) a+=(1.13-a)*Ease_((34.-r)/12.);          // it begins on the terrace and ends beside the quay
                // The height: with the slope, gentle at the start, level over the water.
                const double low=.92; double z=Level(Rows-1)+.35-(Level(Rows-1)+.35-low)*(t<.93?t/.93:1.); z=std::max(z,low);
                rough.push_back(At(r,a,z));
            }
            // Evened out, so that no bend in it gives a jolt.
            for(int k=0;k<14;k++) for(size_t i=1;i+1<rough.size();i++) rough[i].z=.25*rough[i-1].z+.5*rough[i].z+.25*rough[i+1].z;
            slide.push_back(rough.front()); for(const Waypoint& w:rough) if(std::hypot(w.x-slide.back().x,w.y-slide.back().y,w.z-slide.back().z)>=.5) slide.push_back(w);
        }
    }
};
const Made& All() { static const Made one; return one; }
}
Waypoint At(double r,double a,double z) { return {X-r*std::cos(a),Y+r*std::sin(a),z}; }
double Around(double a) { return -a; }
const std::vector<Flight>& Flights() { return All().flights; }
const std::vector<House>& Houses() { return All().houses; }
const std::vector<Dome>& Domes() { return All().domes; }
const std::vector<Gap>& Gaps() { return All().gaps; }
const std::vector<Thing>& Things() { return All().things; }
const std::vector<Lamp>& Lamps() { return All().lamps; }
const std::vector<Boat>& Boats() { return All().boats; }
const std::vector<Mill>& Mills() { return All().mills; }
const std::vector<Waypoint>& Slide() { return All().slide; }
Hook Hang(int k) { constexpr double Side[5]={-3.3,-1.55,0.,1.55,3.3},High[5]={-.15,.35,1.,.35,-.15}; return {X-PoortR,Y-Side[k],Level(Rows-1)+5.+High[k]}; }

// The bowl: a slope that lies a man's height under the terraces, so that it never comes through them; along both sides (cabin and slide) just under what runs
// there. Behind the terraces the rock goes up to where it was, and the square on the rim has level ground that goes over into the meadow.
double Ground(double x,double y,double land)
{
    if(!Open || x<-2190. || x>-1935. || y<3090. || y>3462.) return land;
    const double dx=X-x,dy=y-Y,r=std::hypot(dx,dy); if(r>170.) return land;
    const double a=std::atan2(dy,dx),A=std::abs(a),beside=Ease_((A-Wide-.01)*r/3.),end=First+Deep*Rows;
    const double under=std::max(-6.,Steep*r-22.6),along=r<21.?std::max(-6.,.9-(21.-r)*1.6):std::min(Level(Rows-1)-.5,std::max(.9,Quay-1.+Rise*(Rows-1)/(RopeHighR-RopeLowR)*(r-RopeLowR)));
    double h=under+(along-under)*beside;
    if(r>end) {
        const double edge=(Steep*end-22.6)+(Level(Rows-1)-.5-(Steep*end-22.6))*beside,wall=edge+(r-end)*1.6;
        const double back=land>edge?std::min(land,wall):land+(edge-land)*(1.-Ease_((r-end)/(10.+.8*(edge-land))));
        const double p=std::max(0.,(A-PleinHalf-.17)*r),q=std::max(0.,r-114.),o=std::hypot(p,q);           // level under the square and the two mills
        h=back+(Level(Rows-1)-.32-back)*(1.-Ease_(o/20.));
    } else if(r>end-8.) { const double p=std::max(0.,(A-PleinHalf-.17)*r); h+=(std::max(h,Level(Rows-1)-.9)-h)*(1.-Ease_(p/8.))*Ease_((r-end+8.)/6.); }
    // To both sides it goes over into the cliff as it was, in the harbour into the deep water.
    const double off=(A-1.31)*r; return off<=0.?h:h+(land-h)*Ease_(off/(13.+.8*std::max(0.,h-std::max(land,-8.))));
}

// The slopes beside the village keep nature away (Taken), because the slide and the rails run there: so the village plants its own garden on them, in drifts of
// one kind, from the wall of the last house to where the wild land takes over. Nothing in it is solid, and nothing reaches the slide or the cabin.
const std::vector<Plant>& Garden()
{
    static const std::vector<Plant> all=[] {
        std::vector<Plant> out; if(!Open) return out;
        constexpr double Broad[Kinds]={1.35,1.25,1.,1.5,1.1,1.,1.4,1.2},Tall[Kinds]={1.56,1.29,1.09,2.,1.6,1.8,1.03,.8};
        unsigned dice=77123u; const auto roll=[&] { dice=dice*1664525u+1013904223u; return double(dice>>8)/16777216.; };
        const Waypoint low=At(RopeLowR,RopeA,Level(0)),high=At(RopeHighR,RopeA,Level(Rows-1)); const double run=std::hypot(high.x-low.x,high.y-low.y);
        for(double s:{1.,-1.}) for(double r=30.;r<98.;r+=2.1) for(double along=1.4;along<(1.33-Wide)*r+13.;along+=2.1) {
            const double rr=r+(roll()-.5)*1.7,a=s*(Wide+(along+(roll()-.5)*1.7)/rr),luck=roll(),pick=roll(),big=roll(),yaw=roll()*2.*Pi,wild=std::max(0.,(std::abs(a)-1.33)*rr);
            const Waypoint p=At(rr,a); const double z=Terrain(p.x,p.y); if(z<2.4 || luck>.70-.03*wild) continue;
            if(std::hypot(p.x+1999.2,p.y-3195.9)<13.) continue;                     // a crag of the wild land stands there (zuid::Cliffs)
            if((std::abs(a)-Wide)*rr<1.5 || (rr>Edge(Rows-1)-3. && rr<Edge(Rows-1)+8. && (std::abs(a)-Wide)*rr<15.)) continue;           // the wall of the terraces, and the landings on top
            // Drifts: what grows at a place depends on the place, with now and then a stranger in between.
            const double drift=std::sin(p.x*.171+1.3)+std::sin(p.y*.149-.7)+std::sin((p.x+p.y)*.093+2.1); int kind=std::clamp(int((drift+3.)/6.*Kinds),0,Kinds-1); if(pick<.22) kind=int(pick/.22*Kinds)%Kinds;
            const double size=.95+.55*big,wide=Broad[kind]*size,tall=Tall[kind]*size;
            double slope=0.,least=z; for(int k=0;k<4;k++) { const double h=Terrain(p.x+std::cos(k*Pi*.5)*.5*size,p.y+std::sin(k*Pi*.5)*.5*size); slope=std::max(slope,std::abs(h-z)/(.5*size)); least=std::min(least,h); }
            if(slope>1.5) continue;
            bool clear=true;
            for(const Waypoint& q:All().slide) if(std::hypot(q.x-p.x,q.y-p.y)<wide+1.3 && q.z<z+tall+.9) { clear=false; break; }
            const double u=((p.x-low.x)*(high.x-low.x)+(p.y-low.y)*(high.y-low.y))/(run*run),off=std::abs((p.x-low.x)*(high.y-low.y)-(p.y-low.y)*(high.x-low.x))/run;
            if(!clear || (u>-.08 && u<1.08 && off<wide+1.9)) continue;
            out.push_back({kind,p.x,p.y,least-.05,yaw,size});
        }
        return out;
    }();
    return all;
}
std::vector<Waypoint> Stands()
{
    std::vector<Waypoint> all; if(!Open) return all;
    for(int row=0;row<Rows;row++) for(double a:{.80,.90,.97}) for(double s:{-1.,1.}) for(double in:{1.6,3.6}) all.push_back(At(Edge(row)+in,s*a,Level(row)));
    all.push_back(At(Edge(Rows-1)+1.8,Wide+.02,Level(Rows-1))); all.push_back(At(Edge(Rows-1)+1.8,-Wide-.02,Level(Rows-1)));
    return all;
}
void Build(Game& g)
{
    const Made& m=All();
    // A block that lies along the terrace: from r0 to r1, `half` metres to both sides of `a`.
    const auto put=[&](double r0,double r1,double a,double half,double low,double top,bool deck) { const Waypoint p=At((r0+r1)*.5,a); Block b{p.x,p.y,(r1-r0)*.5,half,top}; b.low=low; b.deck=deck; b.turn=Askew(-a); g.walls.push_back(b); };
    for(int row=0;row<Rows;row++) {
        const double z=Level(row),r0=Edge(row),r1=First+Deep*(row+1)+.4; const int n=int(std::ceil(2.*Wide*r1/4.2));
        for(int k=0;k<n;k++) { const double a=-Wide+(k+.5)*2.*Wide/n,half=Wide/n*r1+.02;
            if(!row) { put(r0,r0+1.2,a,Wide/n*(r0+1.2)+.02,.35,z,true); put(r0+1.2,r1,a,half,-6.,z,true); } else put(r0,r1,a,half,z-Rise-.2,z,true); }
        // The wall along the edge, open where a stair comes up or a roof lies level with it.
        if(row) { std::vector<Free> free{{-Wide,Wide}}; for(const Gap& q:m.gaps) if(q.row==row) Cut(free,q.a0,q.a1); if(row==Rows-1) Cut(free,Wide-3.2/r0,Wide);      // there the slide begins
            for(const Free& f:free) { const int parts=std::max(1,int(std::ceil((f.a1-f.a0)*r0/3.6))); for(int k=0;k<parts;k++) { const double w=(f.a1-f.a0)/parts; put(r0,r0+.30,f.a0+w*(k+.5),w*.5*r0+.02,z,z+.86,false); } } }
        // The ends of the terrace.
        for(int s:{1,-1}) if(row && row<Rows-1) put(r0,r1-.4,s*(Wide-.12/((r0+r1)*.5)),.12,z,z+.86,false);
    }
    // The square on the rim, in one piece with its terrace; cabin and slide start from the ends of that terrace.
    { const double z=Level(Rows-1); for(int k=0;k<14;k++) { const double a=-PleinHalf+(k+.5)*2.*PleinHalf/14.; put(First+Deep*Rows,PleinBack,a,PleinHalf/14.*PleinBack+.02,z-3.,z,true); }
      for(int s:{1,-1}) put(Edge(Rows-1),Edge(Rows-1)+5.2,s*(Wide+3.3/88.),3.5,z-6.,z,true);
      put(Edge(Rows-1),Edge(Rows-1)+5.2,-(Wide+9./88.),3.4,z-6.,z,true); }
    // Where the cabin waits below: a platform beside the quay.
    put(RopeLowR-4.4,RopeLowR+1.2,(-Wide+RopeA)*.5-.03,3.4,.35,Quay,true);
    // The stairs, in five pieces round the bend, closed below.
    for(const Flight& f:m.flights) {
        const double base=Edge(f.row)+(f.row?0.:2.),r=base+(FlightIn+FlightOut)*.5,z0=Level(f.row),half=(FlightOut-FlightIn)*.5; constexpr int N=5;
        for(int k=0;k<N;k++) { const double a0=f.foot+(f.top-f.foot)*k/N,a1=f.foot+(f.top-f.foot)*(k+1)/N; const Waypoint p=At(r,a0,z0+Rise*k/N),q=At(r,a1,z0+Rise*(k+1)/N); g.stairs.push_back({p.x,p.y,p.z,q.x,q.y,q.z,half,.12});
            if(k) put(base+FlightIn,base+FlightOut,(a0+a1)*.5,std::abs(a1-a0)*.5*(base+FlightOut),z0-.1,z0+Rise*k/N-.08,false); }
        // Its first metres in low steps: he walked into them from the side, up to his chest.
        for(int k=1;k<4;k++) { const double a0=f.foot+(f.top-f.foot)*k*.05,a1=f.foot+(f.top-f.foot)*(k+1)*.05; put(base+FlightIn,base+FlightOut,(a0+a1)*.5,std::abs(a1-a0)*.5*(base+FlightOut),z0-.1,z0+Rise*k*.05-.08,false); }
        put(base+FlightIn,base+FlightOut+.4,(f.top+f.rest)*.5,std::abs(f.rest-f.top)*.5*(base+FlightOut),z0-.1,z0+Rise,true);
    }
    // The houses. On a flat roof he can stand; a dome throws him up wherever he comes down on it.
    for(const House& h:m.houses) put(h.r,h.r+h.deep,h.a,h.wide*.5-.04,h.z-.1,h.z+h.high,true);
    for(const Dome& d:m.domes) for(const auto& [half,up]:{std::pair{2.05,.95},{1.55,1.62},{.92,2.08}}) {
        Block b{d.x,d.y,half,half,d.z+up}; b.low=d.z-.1; b.deck=true; b.turn=Askew(-d.a); g.walls.push_back(b); g.bouncies.push_back({d.x,d.y,half+.1,half+.1,d.z+up,.80,8.5,19.5,0});
    }
    for(const Dome& d:m.domes) { const double mid=std::hypot(d.x-X,d.y-Y); put(mid+1.8,mid+2.4,d.a,2.3,d.z-.1,d.z+.95,true); }      // no chink between the dome and the terrace behind it
    for(const Mill& w:m.mills) { Block b{w.x,w.y,2.3,2.3,w.z+7.}; b.low=w.z-1.; g.walls.push_back(b); b.turn=Askew(Pi*.25); g.walls.push_back(b); }
    // The gate with the bells: two pillars and what lies across them.
    for(int s:{1,-1}) put(PoortR-.45,PoortR+.45,s*3.4/PoortR,.75,Level(Rows-1),Level(Rows-1)+7.4,false);
    put(PoortR-.45,PoortR+.45,0.,2.7,Level(Rows-1)+3.6,Level(Rows-1)+7.4,false);
    // The well on the little square.
    { const Waypoint p=At(Edge(4)+5.4,0.); Block b{p.x,p.y,1.05,1.05,Level(4)+.85}; b.low=Level(4)-.1; b.turn=Askew(Pi*.25); g.walls.push_back(b); }
    // The trunk of the olive tree beside it.
    { const Waypoint p=At(Edge(4)+5.6,.062); Block b{p.x,p.y,.27,.27,Level(4)+1.9}; b.low=Level(4)-.1; b.turn=Askew(Pi*.25); g.walls.push_back(b); }
    for(const Boat& b:m.boats) { Block w{b.x,b.y,b.half,b.wide,.42}; w.low=-.4; w.turn=Askew(b.yaw); g.walls.push_back(w); }
    { Chute c; c.id="koepelcabine"; const Waypoint p=At(RopeLowR,RopeA,Quay+.06),q=At(RopeHighR,RopeA,Level(Rows-1)+.06); c.line={p,q}; c.far={0.,std::hypot(q.x-p.x,q.y-p.y,q.z-p.z)}; c.speed=5.2; c.lift=true; g.chutes.push_back(std::move(c)); }
    { Chute c; c.id="koepelglijbaan"; c.line=m.slide; double far=0.; for(size_t i=0;i<c.line.size();i++) { if(i) far+=std::hypot(c.line[i].x-c.line[i-1].x,c.line[i].y-c.line[i-1].y,c.line[i].z-c.line[i-1].z); c.far.push_back(far); } c.speed=8.; c.lift=false; g.chutes.push_back(std::move(c)); }
}
bool Taken(double x,double y,double within)
{
    const double dx=X-x,dy=y-Y,r=std::hypot(dx,dy); if(r>125.+within) return false;
    const double A=std::abs(std::atan2(dy,dx)); if(r<First+4.) return r<First+4.+within;
    if((A-1.33)*r<within && r<First+Deep*Rows+3.+within) return true;
    return (A-PleinHalf-.13)*r<within && r<115.+within;
}

void Choir::Step(double dt,std::span<const Someone> who,std::vector<Event>& out)
{
    const auto& all=All().domes; now+=dt; ringing=std::max(0.,ringing-dt);
    for(size_t k=0;k<who.size() && k<9;k++) {
        Each& e=each[k]; const Someone& w=who[k]; if(!w.there) { e=Each{}; continue; }
        const double vz=e.known && dt>0.?(w.z-e.z)/dt:0.,was=e.vz; const bool knew=e.known; e.z=w.z; e.vz=std::abs(vz)>40.?0.:vz; e.known=true; e.since+=dt;
        // Down with him, and up again: that was a dome, if there is one below him.
        if(knew && was<-1.2 && e.vz>1.2) for(size_t d=0;d<all.size();d++) {
            const Dome& o=all[d]; if(std::abs(w.x-o.x)>3. || std::abs(w.y-o.y)>3. || std::hypot(w.x-o.x,w.y-o.y)>2.9 || w.z<o.z+.4 || w.z>o.z+3.6) continue;
            const int n=int(d); speed[d]-=std::min(9.,3.+.6*std::abs(was));
            const bool two=now-hit[d]<.6 && by[d]!=int(k); hit[d]=now; by[d]=int(k);
            // In a row: the same chain, one terrace on, always the same way.
            if(e.last!=n) {
                const int step=e.last>=0 && all[size_t(e.last)].chain==o.chain?o.row-all[size_t(e.last)].row:0;
                if(std::abs(step)==1 && (e.way==0 || step==e.way) && e.since<12.) { e.way=step; ++e.count; } else { e.way=std::abs(step)==1?step:0; e.count=std::abs(step)==1?2:1; }
                e.last=n; e.since=0.; e.next=-1; const int to=o.row+(e.way?e.way:o.row<Rows/2?1:-1); for(size_t q=0;q<all.size();q++) if(all[q].chain==o.chain && all[q].row==to) e.next=int(q);
            } else e.since=0.;
            out.push_back({two?Does::Together:Does::Note,n,int(k),e.count});
            if(e.count>=Rows-1) { out.push_back({Does::Row,n,int(k),e.count}); ++rows; ringing=9.; e.count=0; e.way=0; e.last=-1; e.next=-1; }
            break;
        }
        if(e.since>14.) { e.last=-1; e.count=0; e.way=0; e.next=-1; }
    }
    // A dome gives way and comes back, like a pudding.
    for(size_t d=0;d<all.size();d++) for(double left=std::min(dt,.1);left>1e-6;left-=1./240.) { const double h=std::min(left,1./240.); speed[d]+=(-190.*push[d]-7.*speed[d])*h; push[d]+=speed[d]*h; pressed[d]=std::clamp(push[d]*3.4,-1.,1.); }
}
}

// The measured walls (IslandCuts.inl) make one block of a whole terrace with its stairs, of a tower with its platforms, of a house of planks he hides in. Those have a plan of
// their own with every wall and every stair in it (Build here, lagune::Build, Den and Slide in the towns), walked from end to end by Tests/Koepel, Tests/Lagune and Tests/StadMuren.
namespace island
{
void OwnTown(const std::string& mesh,std::vector<Cut>& cuts)
{
    for(const char* own:{"SM_StadKoepelrij","SM_StadCabinespoor","SM_StadGlijgoot","SM_StadWit1","SM_StadWit2","SM_StadWit3","SM_StadWit4","SM_StadWit5","SM_StadWit6","SM_StadWit7","SM_StadDuiktoren","SM_StadHofden","SM_StadSpeeltoren"})
        if(mesh.rfind(own,0)==0) cuts.clear();
}
}
