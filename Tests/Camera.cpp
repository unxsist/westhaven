// The camera behind him (IslandView.h), played with for hours by a young child with keyboard and mouse, in the real
// game and the real city (Tests/World.txt): walking outside, in his house and through the ship, driving, sailing and flying.
//   (nothing)            the manoeuvres one by one and a fixed stretch of play, for Tests/run.sh
//   CAMERA_HOURS=4       that many hours (CAMERA_JOBS threads, CAMERA_FROM first episode) with a table
//   CAMERA_OLD=1         the same child with the camera as it was before 20 December 2026 (Tests/OldView.h); nothing is judged
//   CAMERA_SEAT=1        from his own seat (IslandSeat.h) in every ride; Tests/Seat.cpp judges that
//   CAMERA_AREA=huis     only there; CAMERA_SEED=12 one episode, CAMERA_TRACE=1 with every step; CAMERA_WORST=1 where the worst moments are
#undef NDEBUG
#include "IslandInside.h"
#include "IslandView.h"
#include "OldView.h"
#include "IslandSeat.h"
#include "IslandTraffic.h"
#include "IslandHouse.inl"
#include "IslandShip.inl"
#include "IslandSpace.inl"
#include "IslandCastle.inl"
#include "IslandVuur.inl"
#include "IslandPiraat.inl"
#include "IslandLoods.inl"
#include "IslandHangar.inl"
#include "IslandSpook.inl"
#include "IslandBroer.inl"
#include "IslandBoor.inl"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <exception>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace island;
using sight::Point;

namespace
{
constexpr double Pi=3.14159265358979,Degree=Pi/180.;
constexpr double Wide=3440./1440.;       // his screen

struct Dice
{
    uint64_t s;
    explicit Dice(uint64_t seed):s(seed*0x9E3779B97F4A7C15ull+0x1234567ull) { for(int i=0;i<4;i++) Next(); }
    uint64_t Next() { s^=s<<13; s^=s>>7; s^=s<<17; return s*0x2545F4914F6CDD1Dull; }
    double R() { return double(Next()>>11)/9007199254740992.; }
    double R(double a,double b) { return a+(b-a)*R(); }
    int N(int n) { return std::min(n-1,int(R()*n)); }
    bool Chance(double p) { return R()<p; }
};

// ---- The world, as Tests/Child.cpp builds it
int cityWalls=0;
void Load(Game& g,const char* file)
{
    std::ifstream in(file);
    if(!in) { std::printf("no %s\n",file); return; }
    const int first=int(g.walls.size());
    std::string line;
    while(std::getline(in,line)) {
        std::istringstream s(line);
        char sort=0; s>>sort;
        if(sort=='W') { Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; if(int firm=0;s>>firm) { b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; } if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; g.walls.push_back(b); ++cityWalls; }
        else if(sort=='S') { Stair t{}; s>>t.x0>>t.y0>>t.z0>>t.x1>>t.y1>>t.z1>>t.half; g.stairs.push_back(t); }
        else if(sort=='F') { int kind=0,wall=-1; double px,py,pz,high,wide,hx,hy; s>>kind>>px>>py>>pz>>high>>wide>>hx>>hy>>wall; const int id=g.crash.AddFrail(Brittle(kind),px,py,pz,high,wide,hx,hy,wall<0?-1:first+wall); if(double core,cx,cy; s>>core>>cx>>cy) g.crash.Core(id,core,cx,cy); }
    }
}
std::unique_ptr<Game> Build()
{
    auto g=std::make_unique<Game>();
    g->Furnish(HouseInside); g->Furnish(ShipInside); g->Furnish(SpaceInside); g->Furnish(CastleInside); g->Furnish(VuurInside); g->Furnish(PiraatInside); g->Furnish(LoodsInside); g->Furnish(BoorInside); g->Furnish(HangarInside); g->Furnish(SpookInside); g->Furnish(BroerInside);
    Load(*g,"Tests/World.txt");
    g->Settle();
    return g;
}

// ---- The eye: the new camera, or the one from before
struct Eye
{
    bool before=false,seated=false;
    seat::Seat inside; double handX=0.,handY=0.;
    seat::Eyes own; bool afoot=false;
    sight::Chase chase;
    island::before::Chase was;
    double Yaw() const { return before?was.yaw:chase.yaw; }
    void Set(double yaw) { if(before) was.yaw=yaw; else chase.yaw=yaw; }
    void Look(const Game& g,Control& c,double mx,double my,bool hold,double dt)
    {
        if(before) was.Look(g,c,mx,my,hold,dt); else chase.Look(g,c,{mx,my,0.,0.,hold,0},dt);
        if(afoot) own.Look(g,chase.handX-handX,chase.handY-handY,dt);
        if(seated) inside.Look(g,chase.handX-handX,chase.handY-handY,chase.Aiming(),chase.yaw,dt);
        handX=chase.handX; handY=chase.handY;
    }
    // He sits beside a friend: the same ride, but as it comes over the line (IslandSamen.cpp): thirty times a second, a tenth of a second late.
    struct Line { bool on=false; struct Word { double t; seat::Stand s; seat::Mover m; double vx,vy,vz; }; std::deque<Word> said; double clock=0.,next=0.; int place=1; } line;
    seat::Stand Hear(const Game& g,const seat::Stand& real,bool cut,double dt)
    {
        const Pose& p=g.Player();
        const auto say=[&] { seat::Mover m=seat::MoverOf(g); line.said.push_back({line.clock,real,m,p.speed*std::cos(p.yaw),p.speed*std::sin(p.yaw),p.vz}); };
        line.clock+=dt;
        if(cut || dt<=0. || line.said.empty() || line.said.back().m.who!=int(g.active) || line.said.back().m.model!=g.model[g.active] || std::hypot(real.x-line.said.back().s.x,real.y-line.said.back().s.y)>12.) { line.said.clear(); line.next=line.clock; }
        if(line.clock>=line.next) { say(); line.next=std::max(line.next+1./30.,line.clock); }
        const double when=line.clock-.1;
        while(line.said.size()>2 && line.said[1].t<=when) line.said.pop_front();
        const auto& a=line.said.front(); const auto& b=line.said.size()>1?line.said[1]:a;
        seat::Stand out=a.s;
        const double h=b.t-a.t,u=h>0.?std::clamp((when-a.t)/h,0.,1.):0.,u2=u*u,u3=u2*u;
        const auto curve=[&](double x0,double v0,double x1,double v1) { return h>0.?x0*(2.*u3-3.*u2+1.)+v0*h*(u3-2.*u2+u)+x1*(3.*u2-2.*u3)+v1*h*(u3-u2):x0; };
        out.x=curve(a.s.x,a.vx,b.s.x,b.vx); out.y=curve(a.s.y,a.vy,b.s.y,b.vy); out.z=curve(a.s.z,a.vz,b.s.z,b.vz);
        out.yaw=a.s.yaw+Wrap(b.s.yaw-a.s.yaw)*u; out.pitch=a.s.pitch+Wrap(b.s.pitch-a.s.pitch)*u; out.roll=a.s.roll+Wrap(b.s.roll-a.s.roll)*u;
        seat::Mover& m=inside.mate; m=a.m; m.who+=seat::Mover::Friends; m.place=line.place; m.tumbles=false;           // that nobody says
        m.x=out.x; m.y=out.y; m.z=out.z; m.yaw=out.yaw; m.pitch=out.pitch; m.bank=out.roll;
        m.speed=a.m.speed+(b.m.speed-a.m.speed)*u; m.vz=a.m.vz+(b.m.vz-a.m.vz)*u; m.steering=a.m.steering+(b.m.steering-a.m.steering)*u; m.acceleration=a.m.acceleration;
        inside.rides=true;
        return out;
    }
    sight::Lens Follow(const Game& g,const Control& c,double dt)
    {
        if(before) return was.Follow(g,dt);
        chase.given=c;
        sight::Scene s; s.cut=g.sound==Cue::Reset; s.aspect=Wide;
        if(afoot && g.active==Foot) { if(own.in<=0.) own.wish=true; const sight::Lens out=chase.Follow(g,s,dt); return own.View(g,out,chase.yaw,nullptr,s,Wide,dt); }
        if(!seated) return chase.Follow(g,s,dt);
        const Pose& p=g.Player();
        const double pivot=g.Aloft()?1.44:0.;
        const seat::Point up=seat::Place({0.,0.,0.,p.yaw,p.pitch,p.bank},{0.,0.,pivot});
        seat::Stand drawn{p.x-up.x,p.y-up.y,p.z+pivot-up.z,p.yaw,p.pitch,p.bank};
        if(line.on && g.active!=Foot) drawn=Hear(g,drawn,s.cut,dt); else inside.rides=false;
        inside.Step(g,drawn,pivot,s,dt);
        inside.Hand(g,chase);
        return inside.View(g,chase.Follow(g,s,dt));
    }
};

enum Area { Outside, Town, House, Ship, Stations_, City, Mountain, Rough, Boats, Planes, Helis, Flycar, Water, Steep, Areas };
// Everything he does on his own feet.
constexpr bool Afoot(int a) { return a<=Stations_ || a==Water || a==Steep; }
const char* AreaName[Areas]={"buiten","stadje","huis","schip","station","stad","berg","veld","boot","vliegtuig","heli","vliegauto","zwemmen","steil"};

// Walls, floors and ceilings between two places. What stands loose is not drawn when it stands before him (IslandVeil.cpp).
double Solid(const Game& g,const Point& a,const Point& b)
{
    const Point d=b-a;
    double free=1.;
    g.crash.Walls(g.walls).Near((a.x+b.x)*.5,(a.y+b.y)*.5,std::max(std::abs(d.x),std::abs(d.y))*.5+.1,[&](int i) {
        if(sight::Post(g.walls[size_t(i)]) || g.walls[size_t(i)].goes) return;
        if(const double t=sight::Touch(g.walls[size_t(i)],a,d,.01); t<free && !sight::Loose(g,i)) free=t;
    });
    return free;
}

// What it was like, for one sort of place.
struct Tally
{
    double seconds=0.,moving=0.,hidden=0.,outside=0.,close=0.,away=0.,wall=0.,asked=0.,longest=0.,through=0.,room=0.,front=0.,open=0.,wide=0.,apart=0.;
    int jumps=0,turns=0,lost=0,cuts=0;
    std::vector<float> turn,turnKick,nod,nodKick,bounce,roll,lens,wait;
    std::vector<float> seat[3];          // the bounce once more, with his own seat: inside, on the way in or out, and behind the ride
    struct Moment { float v; uint64_t seed; float t,x,y,z; };
    std::vector<Moment> worst[5];        // turning, turn kick, bounce, hidden, cut open
    void Note(int k,double v,uint64_t seed,double t,const Pose& p)
    {
        auto& w=worst[k];
        if(w.size()<6 || v>w.back().v) {
            for(auto& m:w) if(m.seed==seed && std::abs(m.t-t)<3.) { if(v>m.v) m={float(v),seed,float(t),float(p.x),float(p.y),float(p.z)}; return; }
            w.push_back({float(v),seed,float(t),float(p.x),float(p.y),float(p.z)});
            std::sort(w.begin(),w.end(),[](const Moment& a,const Moment& b) { return a.v>b.v; });
            if(w.size()>6) w.pop_back();
        }
    }
    void Add(const Tally& o)
    {
        seconds+=o.seconds; moving+=o.moving; hidden+=o.hidden; outside+=o.outside; close+=o.close; away+=o.away; wall+=o.wall; asked+=o.asked; through+=o.through; room+=o.room; front+=o.front; open+=o.open; wide+=o.wide; longest=std::max(longest,o.longest); apart=std::max(apart,o.apart);
        jumps+=o.jumps; turns+=o.turns; lost+=o.lost; cuts+=o.cuts;
        const auto join=[](std::vector<float>& a,const std::vector<float>& b) { a.insert(a.end(),b.begin(),b.end()); };
        join(turn,o.turn); join(turnKick,o.turnKick); join(nod,o.nod); join(nodKick,o.nodKick); join(bounce,o.bounce); join(roll,o.roll); join(lens,o.lens); join(wait,o.wait); for(int k=0;k<3;k++) join(seat[k],o.seat[k]);
        for(int k=0;k<5;k++) { for(const auto& m:o.worst[k]) worst[k].push_back(m); std::sort(worst[k].begin(),worst[k].end(),[](const Moment& a,const Moment& b) { return a.v>b.v; }); if(worst[k].size()>8) worst[k].resize(8); }
    }
};
double At(std::vector<float>& v,double part)
{
    if(v.empty()) return 0.;
    const size_t k=std::min(v.size()-1,size_t(part*double(v.size())));
    std::nth_element(v.begin(),v.begin()+long(k),v.end());
    return v[k];
}

// Looks at every picture: how it moved, and what is to be seen on it.
class Judge
{
public:
    Tally out;
    uint64_t seed=0;
    bool trace=false;
    double seated=0.;                   // how far he is in his own seat (Tests/Seat.cpp)
    void See(const Game& g,const Control& c,const sight::Lens& e,double asked,double t,double dt)
    {
        const Pose& p=g.Player();
        const bool foot=g.active==Foot;
        const Kind kind=g.KindOf(g.active);
        out.seconds+=dt;
        // A cut, or a moment that somebody else makes the picture: nothing to compare with.
        const bool fresh=e.cut || first || g.rail.aboard>=0 || g.space.Busy();
        out.cuts+=e.cut && !first;
        const Point me{p.x,p.y,p.z},at=e.eye-me;
        const double turn=fresh?0.:(Wrap(e.yaw-yaw)-asked)/dt/Degree,nod=fresh?0.:(e.pitch-pitch)/dt/Degree;
        const double up=fresh?0.:(e.eye.z-eye.z)/dt,opening=fresh?0.:(e.fov-fov)/dt;
        if(asked!=0.) quiet=.25; else quiet-=dt;
        const bool swap=g.active!=ride;
        if(!fresh && ready>2) {
            const double kick=(turn-turnWas)/dt,nodKick=(nod-nodWas)/dt,bounce=(up-upWas)/dt;
            if(quiet<=0.) {
                out.turn.push_back(float(std::abs(turn))); out.turnKick.push_back(float(std::abs(kick)));
                out.nod.push_back(float(std::abs(nod))); out.nodKick.push_back(float(std::abs(nodKick)));
                out.Note(0,std::abs(turn),seed,t,p); out.Note(1,std::abs(kick),seed,t,p);
            }
            if(quiet<=0.) { out.bounce.push_back(float(std::abs(bounce))); out.seat[seated>=1.?0:seated>0.?1:2].push_back(float(std::abs(bounce))); out.Note(2,std::abs(bounce),seed,t,p); }
            out.roll.push_back(float(std::abs(e.roll)/Degree)); out.lens.push_back(float(std::abs(opening)));
            // A jump: the lens is somewhere else than half a picture's movement away.
            const double reach=std::max(4.,sight::Long(at)),step=sight::Long(at-rel);
            if(!swap && step>.22*reach*dt*30. && sight::Long(me-was)<6.+std::abs(p.speed)*dt*2.) { ++out.jumps; if(trace || std::getenv("CAMERA_JUMPS")) std::printf("*** %llu %7.2f jump %.2f m %s %.0f %.0f %.1f v%.0f vz%.0f%s\n",(unsigned long long)seed,t,step,g.Ride().id,p.x,p.y,p.z,p.speed,(p.z-was.z)/dt,g.airborne?" los":""); }
        }
        // Is he to be seen? From his chest (or the middle of his ride) to where the picture begins.
        const double tall=foot?(g.Swimming()?.7:.85):kind==Kind::Plane || kind==Kind::Heli?1.6:kind==Kind::Boat?1.4:1.1;
        const Point him=me+Point{0.,0.,tall},way=sight::Along(e.yaw,e.pitch),right{-std::sin(e.yaw),std::cos(e.yaw),0.};
        const Point d=him-e.eye;
        const double ahead=d.x*way.x+d.y*way.y+d.z*way.z,side=d.x*right.x+d.y*right.y;
        const Point top{-way.z*std::cos(e.yaw),-way.z*std::sin(e.yaw),std::cos(e.pitch)};
        const double above=d.x*top.x+d.y*top.y+d.z*top.z,high=sight::High(e.fov),wide=high*Wide;
        const bool shown=ahead>.2 && std::abs(side)<ahead*wide && std::abs(above)<ahead*high;
        const bool lifted=g.Lifting();
        const auto shut=[&](const Point& to) {
            const Point start=ahead>.2?sight::Mix(e.eye,to,std::clamp(e.clip/ahead,0.,.98)):e.eye;
            if(Solid(g,to,start)<.99 || sight::Trains(g,to,start,.01)<.99) return true;
            for(int k=1;k<12 && ahead>.2;k++) { const Point q=sight::Mix(to,start,k/12.); if(sight::Soil(g,q,-1.e9)>q.z+.15) return true; }
            return false;
        };
        bool covered=shut(him) && (!foot || g.Swimming() || shut(me+Point{0.,0.,1.12}));     // over a kitchen counter his head shows
        if(covered && !foot) {
            // Something big is only gone when most of it is: its nose, its tail and its roof.
            const double half=g.Ride().length*.4;
            int gone=1;
            for(const Point& part:{Point{std::cos(p.yaw)*half,std::sin(p.yaw)*half,0.},{-std::cos(p.yaw)*half,-std::sin(p.yaw)*half,0.},{0.,0.,std::max(.5,g.Ride().length*.12)}}) gone+=shut(him+part);
            covered=gone>2;
        }
        covered|=ahead>.2 && e.clip>ahead-.05;                  // the picture begins behind him: he is cut away
        const bool bad=covered || !shown;
        out.hidden+=covered?dt:0.; out.outside+=shown?0.:dt;
        run=bad?run+dt:0.; out.longest=std::max(out.longest,run);
        if(run>.25) out.Note(3,run,seed,t,p);
        out.close+=foot && !g.Swimming() && !lifted && ahead<1.5?dt:0.;
        out.through+=Solid(g,him,e.eye)<.999?dt:0.;
        // How much of what he could see from where he stands is behind a wall that stands close to the lens?
        if(foot && shown && !lifted) {
            int open=0,dark=0;
            for(const double u:{-.85,-.55,-.28,.28,.55,.85}) for(const double v:{.05,.5}) {
                const Point ray=way+right*(u*wide)+top*(v*high),q=e.eye+ray*ahead;
                if(Solid(g,him,q)<.999) continue;
                ++open; dark+=Solid(g,q,e.eye+ray*std::min(e.clip,ahead*.98))<.999;
            }
            if(open) out.room+=dt*dark/open;
            // And how much of the picture is a wall, a floor or a ceiling much nearer than he is?
            int near=0;
            for(const double u:{-.9,-.6,-.3,0.,.3,.6,.9}) for(const double v:{-.2,.3,.8}) {
                const Point ray=way+right*(u*wide)+top*(v*high);
                near+=Solid(g,e.eye+ray*std::min(e.clip,ahead*.98),e.eye+ray*(ahead*.7))<.999 && e.clip<ahead*.7;
            }
            out.front+=dt*near/21.;
        }
        // Much further away than it belongs, for longer than a moment: it was left behind somewhere.
        farRun=sight::Long(at)>(foot?18.:24.+3.2*g.Ride().length) && !g.framing.hold?farRun+dt:0.; out.apart=std::max(out.apart,farRun);
        // The inside of a wall: the picture begins in the middle of one.
        bool inside=false;
        const Point from=e.eye+way*(e.clip+.01);
        g.crash.Walls(g.walls).Near(from.x,from.y,.1,[&](int i) { inside|=!sight::Post(g.walls[i]) && !g.walls[i].goes && sight::Within(g.walls[i],from,-.02) && !sight::Loose(g,i); });
        inside|=!lifted && !g.Swimming() && ahead>.2 && sight::Soil(g,from,-1.e9)>from.z+.05;
        out.wall+=inside && !lifted?dt:0.;
        // Something cut open: where the picture begins (the plane at `clip`) it runs through the inside of a wall, a floor or the
        // land. Whatever stands loose out of doors disappears as a whole (IslandMotion.cpp), so that does not count.
        if(e.clip>.12 && !g.Swimming()) {
            int cut=0; const int across=12,upward=6;
            std::vector<int> walls;
            g.crash.Walls(g.walls).Near(e.eye.x+way.x*e.clip,e.eye.y+way.y*e.clip,e.clip*wide+.2,[&](int i) { if(!sight::Post(g.walls[size_t(i)]) && !g.walls[size_t(i)].goes && !sight::Loose(g,i)) walls.push_back(i); });
            for(int i=0;i<=across;i++) for(int j=0;j<=upward;j++) {
                const Point q=e.eye+(way+right*((2.*i/across-1.)*wide)+top*((2.*j/upward-1.)*high))*e.clip;
                bool in=sight::Soil(g,q,-1.e9)>q.z+.05;
                for(int k:walls) in|=sight::Within(g.walls[size_t(k)],q,-.03);
                cut+=in;
            }
            const double part=double(cut)/((across+1)*(upward+1));
            out.open+=part>.02?dt:0.; out.wide+=part*dt; if(part>.04) out.Note(4,part,seed,t,p);
        }
        // Does he see where he is going?
        const double vx=(p.x-was.x)/dt,vy=(p.y-was.y)/dt,pace=std::hypot(vx,vy);
        const double wantYaw=foot?std::atan2(c.steer,c.go-c.brake)+c.viewYaw:p.yaw;
        const bool push=foot?std::hypot(c.go-c.brake,c.steer)>.3:pace>2. && p.speed>0.;
        if(push && !fresh && !swap && g.riding<0 && g.hoist<=0. && pace>.8) {
            out.moving+=dt;
            const double off=std::abs(Wrap((foot?p.yaw:std::atan2(vy,vx))-e.yaw));
            out.away+=off>60.*Degree?dt:0.;
        }
        out.asked+=quiet>0.?dt:0.;
        if(foot && push && g.riding<0 && g.rail.aboard<0) {
            // From the moment that he sets off in another direction until that is in the picture.
            if(waiting<0. && std::abs(Wrap(wantYaw-e.yaw))>55.*Degree) { waiting=0.; ++out.turns; }
            if(waiting>=0.) {
                waiting+=dt;
                if(std::abs(Wrap(wantYaw-e.yaw))<40.*Degree) { out.wait.push_back(float(waiting)); waiting=-1.; }
                else if(waiting>4.) { out.wait.push_back(4.f); ++out.lost; waiting=-1.; }
            }
        } else waiting=-1.;
        if(trace && (std::getenv("CAMERA_FINE") || int(t*10.)!=int((t-dt)*10.))) std::printf("%7.2f %-9s %8.2f %8.2f %6.2f yaw %4.0f v %5.1f | keys %+.0f %+.0f | view %4.0f %4.0f turn %5.0f kick %6.0f nod %4.0f dz %5.1f eye %.2f %.2f %.2f far %.2f clip %.2f%s%s%s\n",
            t,foot?"voet":g.Ride().id,p.x,p.y,p.z,p.yaw/Degree,p.speed,c.go-c.brake,c.steer,e.yaw/Degree,e.pitch/Degree,turn,(turn-turnWas)/dt,nod,up,e.eye.x,e.eye.y,e.eye.z,sight::Long(d),e.clip,covered?" VERBORGEN":"",shown?"":" BUITEN BEELD",inside?" IN MUUR":"");
        yaw=e.yaw; pitch=e.pitch; eye=e.eye; fov=e.fov; turnWas=turn; nodWas=nod; upWas=up; rel=at; was=me; first=false; ride=g.active;
        ready=fresh?0:ready+1;
    }
private:
    bool first=true;
    int ready=0;
    double yaw=0.,pitch=0.,fov=0.,turnWas=0.,nodWas=0.,upWas=0.,quiet=0.,run=0.,farRun=0.,waiting=-1.;
    Point eye,rel,was;
    Vehicle ride=Foot;
};

// ---- The child
class Episode
{
public:
    Episode(const Game& master,uint64_t number,Area where,bool before,bool trace):g(master),dice(number),seed(number),area(where) { view.before=before; view.seated=std::getenv("CAMERA_SEAT")!=nullptr; view.afoot=std::getenv("CAMERA_EYES")!=nullptr; view.line.on=std::getenv("CAMERA_MATE")!=nullptr; for(bool& w:view.inside.wish) w=view.seated; judge.trace=trace; judge.seed=number; }
    Tally Play(double length)
    {
        Start();
        for(double t=0.;t<length;t+=dt) {
            Think(t);
            mouseX=mouseY=0.; Mouse(t);
            Control given=c;
            const double before=view.Yaw();
            g.rail.events=0;
            if(roads) roads->Step(dt,g.Player(),g.active==Foot,false);
            view.Look(g,given,mouseX,mouseY,hold,dt);
            // What the mouse did to the view counts as asked for; and while he steers with the button held.
            const double asked=Wrap(view.Yaw()-before);
            g.Step(given,dt);
            const sight::Lens lens=view.Follow(g,given,dt);
            sight::Lens seen=lens; seen.cut|=view.seated && g.active==Foot;      // from his seat: what he sees on foot is judged elsewhere
            judge.seated=view.inside.in; judge.See(g,given,seen,asked,t,dt);
            if(judge.trace && std::getenv("CAMERA_FINE")) std::printf("        pitch %.1f crane %.1f lift %.2f arm %.2f range %.2f\n",view.chase.pitch/Degree,view.chase.crane/Degree,view.chase.lift,view.chase.arm,view.chase.range);
            c.use=c.jump=c.reset=false;
        }
        return judge.out;
    }
private:
    Game g;
    Dice dice;
    uint64_t seed;
    Area area;
    Eye view;
    Judge judge;
    std::unique_ptr<RoadNetwork> roads;
    double dt=1./60.;
    Control c;
    double until=0.,goalUntil=0.,nextJump=3.,lookAt=0.,lookFor=0.,lookX=0.,lookY=0.,nudge=2.,mouseX=0.,mouseY=0.;
    bool hold=false,wheels=false; double stuck=0.;
    Pose goal; int way=0; double dir=1.;

    void Put(double x,double y,double z,double yaw)
    {
        Pose& p=g.fleet[Foot]; p={}; p.x=x; p.y=y; p.z=g.Floor(x,y,z+.3); p.yaw=yaw;
        g.SetActiveForTest(Foot);
    }
    void Call(const char* id,double x,double y,double yaw,double up=0.)
    {
        g.model[Garage]=FindModel(id); assert(g.model[Garage]>=0); g.present[Garage]=true;
        Pose& p=g.fleet[Garage]; p={}; p.x=x; p.y=y; p.yaw=yaw; p.z=ModelAt(g.model[Garage]).kind==Kind::Boat?Afloat:g.Floor(x,y,std::max(0.,Surface(x,y))+.5)+up;
        g.SetActiveForTest(Garage);
    }
    void Start()
    {
        const auto nook=[&](const Inside& i) { const Nook& n=i.nooks[dice.N(i.nookCount)]; Put(i.x+n.x,i.y+n.y,i.z+n.z,dice.R(-Pi,Pi)); };
        const char* cars[]={"Sport","Suv","Kever","MonsterTruck","Bus","Scania","Formula","Vliegauto"};
        const auto car=[&] { for(;;) { const char* id=cars[dice.N(7)]; if(FindModel(id)>=0) return id; } };
        const auto of=[&](Kind kind) { for(;;) { const int m=1+dice.N(ModelCount()-1); if(ModelAt(m).kind==kind) return ModelAt(m).id; } };
        switch(area) {
        case Outside: {
            const Pose at=dice.Chance(.4)?Pose{HomeX-25.+dice.R(-12.,12.),HomeY+dice.R(-30.,30.),HomeZ}:Trip(dice.N(TripCount)).start;
            Pose p=g.Place(Kind::Walk,at); Put(p.x,p.y,p.z+.2,dice.R(-Pi,Pi)); break; }
        case Town: { const double x=TownX+dice.R(-60.,60.),y=TownY+dice.R(-50.,50.); Pose p=g.Place(Kind::Walk,Pose{x,y,Surface(x,y)}); Put(p.x,p.y,p.z+.2,dice.R(-Pi,Pi)); break; }
        case House: nook(HouseInside); break;
        case Ship: nook(ShipInside); break;
        case Stations_: {
            const Station& s=Stations()[dice.N(StationCount)]; const RailPoint r=RailAt(s.at+dice.R(-40.,40.)); const double out=s.side*dice.R(4.,12.);
            Put(r.x-std::sin(r.yaw)*out,r.y+std::cos(r.yaw)*out,r.z+1.4,dice.R(-Pi,Pi)); break; }
        case City: {
            const double spots[][3]={{-2000.,-93.,0.},{at::PX(-1060.),at::PY(0.),0.},{2240.,-93.,0.},{1905.,-93.,0.},{at::VX(-640.),at::VY(0.),3.14},{-738.,505.,0.},{-1060.,330.,0.}};
            const auto& s=spots[dice.N(7)]; Call(car(),s[0]+dice.R(-30.,30.),s[1],s[2]+(dice.Chance(.5)?Pi:0.));
            if(g.Obstructed(g.Player().x,g.Player().y,g.Player().z+.3,4.,3.)) { Start(); return; }
            roads=std::make_unique<RoadNetwork>(); roads->Build(); g.crash.roads=roads.get(); break; }
        case Mountain: { const double s=dice.R(850.,RoadLength(RoadOf("pas"))-850.); dir=dice.Chance(.5)?1.:-1.; way=1; double yaw=0.; const Waypoint p=RoadAt(RoadOf("pas"),s,&yaw); Call(car(),p.x,p.y,yaw+(dir<0.?Pi:0.)); break; }
        case Rough: { double x,y; do { x=dice.R(-2500.,2500.); y=dice.R(-1900.,1300.); } while(Terrain(x,y)<3. || Terrain(x,y)>120.); Call(dice.Chance(.5)?"MonsterTruck":car(),x,y,dice.R(-Pi,Pi)); if(g.Obstructed(x,y,g.Player().z+.3,3.,3.)) { Start(); return; } break; }
        case Boats: Call(of(Kind::Boat),PierX-20.,dice.R(250.,900.),1.57); g.weather.Set(dice.Chance(.4)?Climate::Storm:Climate::Sunny,12.); break;
        case Planes: case Helis: {
            Call(of(area==Planes?Kind::Plane:Kind::Heli),at::VX(dice.R(-900.,200.)),at::VY(0.),0.);
            if(dice.Chance(.6)) { Pose& p=g.fleet[Garage]; p.z+=dice.R(20.,120.); p.speed=area==Planes?45.:10.; g.airborne=true; }
            else if(g.Player().z<.5 || g.Obstructed(g.Player().x,g.Player().y,g.Player().z+1.5,3.,3.)) { Start(); return; }
            break; }
        case Flycar: Call("Vliegauto",dice.Chance(.5)?-3700.:-738.,dice.Chance(.5)?44.:505.,dice.R(-Pi,Pi)); break;
        case Water: { const double a=dice.R(-Pi,Pi); Put(PierX-30.+20.*std::cos(a),420.+60.*std::sin(a),0.,a); g.fleet[Foot].z=-1.; if(g.Obstructed(g.Player().x,g.Player().y,-1.,1.,1.)) { Start(); return; } break; }
        case Steep: {
            // The snow mountains, the red canyon, the volcano and the pass: somewhere on a slope he can only just climb, or cannot.
            const double high[][3]={{-1213.,-2063.,90.},{-629.,-2171.,90.},{-109.,-2674.,70.},{1051.,-3604.,70.},{2640.,2060.,160.},{-3080.,2380.,140.}};
            for(int i=0;i<400;i++) {
                const auto& h=high[dice.N(6)]; const double x=h[0]+dice.R(-h[2],h[2]),y=h[1]+dice.R(-h[2],h[2]),z=Terrain(x,y);
                const double slope=std::hypot(Terrain(x+1.,y)-Terrain(x-1.,y),Terrain(x,y+1.)-Terrain(x,y-1.))*.5;
                if(z<4. || slope<.45 || slope>1.6 || (i<300 && g.Obstructed(x,y,z+.5,.5,1.6))) continue;
                Put(x,y,z+.3,dice.R(-Pi,Pi)); break;
            }
            break; }
        default: break;
        }
        wheels=g.active!=Foot;
        view.Set(g.Player().yaw);
        g.Step({},dt); view.Follow(g,{},0.);
        nudge=dice.R(1.,8.); lookAt=dice.R(5.,30.); nextJump=dice.R(2.,9.);
    }
    void Mouse(double t)
    {
        // His other hand rests on the mouse: it is bumped now and then, and sometimes he really looks.
        if(t>nudge) { nudge=t+dice.R(3.,12.); mouseX=dice.R(-14.,14.)*.0022; mouseY=dice.R(-9.,9.)*.0018; }
        if(t>lookAt && lookFor<=0.) { lookFor=.45; lookAt=t+dice.R(12.,45.); lookX=dice.R(-1.6,1.6)/.45; lookY=dice.R(-.35,.35)/.45; }
        if(lookFor>0.) { lookFor-=dt; mouseX+=lookX*dt; mouseY+=lookY*dt; }
    }
    void Think(double t)
    {
        const Pose& p=g.Player();
        const double step=std::hypot(p.x-last.x,p.y-last.y)/dt; last={p.x,p.y,p.z};
        const bool push=std::abs(c.go-c.brake)>.3 || (g.active==Foot && std::abs(c.steer)>.3);
        stuck=push && step<.4 && g.riding<0?stuck+dt:0.;
        if(g.riding>=0 || g.rail.aboard>=0) return;
        if(g.active==Foot) {
            if(wheels && g.hoist<=0. && !g.airborne && t>until) c.use=true;        // he fell out of it: back in
            if(t>goalUntil || std::hypot(goal.x-p.x,goal.y-p.y)<1.2 || stuck>1.2) {
                // Where to? Something on this floor, or just over there.
                goalUntil=t+dice.R(2.5,9.); stuck=0.;
                const double a=dice.R(-Pi,Pi),far=area==House || area==Ship?dice.R(2.5,9.):dice.R(4.,25.);
                goal.x=p.x+far*std::cos(a); goal.y=p.y+far*std::sin(a);
                const Inside* in=area==House?&HouseInside:area==Ship?&ShipInside:nullptr;
                if(in && dice.Chance(.6)) for(int i=0;i<12;i++) {
                    const Nook& n=in->nooks[dice.N(in->nookCount)];
                    if(std::abs(in->z+n.z-p.z)<1.5 && std::hypot(in->x+n.x-p.x,in->y+n.y-p.y)<25.) { goal.x=in->x+n.x; goal.y=in->y+n.y; break; }
                }
                if(dice.Chance(.2)) for(const Stair& s:g.stairs) if(std::hypot(s.x0-p.x,s.y0-p.y)+4.*std::abs(s.z0-p.z)<9.) { goal.x=s.x1; goal.y=s.y1; break; }
                until=0.;
                if(dice.Chance(.12)) { c=Control{}; until=t+dice.R(.5,2.5); goalUntil=std::max(goalUntil,until); }       // stands a while
            }
            if(t>until) {
                // The key that points there on the screen as he sees it now. He looks again after a moment.
                until=t+dice.R(.25,.9);
                const double off=Wrap(std::atan2(goal.y-p.y,goal.x-p.x)-view.Yaw()),part=dice.Chance(.6)?Pi*.5:Pi*.25;
                // As long as it goes roughly the right way he keeps holding what he holds.
                const double heading=p.yaw,wrong=std::abs(Wrap(std::atan2(goal.y-p.y,goal.x-p.x)-heading));
                if(wrong>.42 || std::hypot(c.go-c.brake,c.steer)<.3) {
                    const double a=std::round(off/part)*part;
                    c.go=std::cos(a)>.3?1.:0.; c.brake=std::cos(a)<-.3?1.:0.; c.steer=std::sin(a)>.3?1.:std::sin(a)<-.3?-1.:0.;
                }
                c.boost=dice.Chance(.3);
            }
            if(t>nextJump) { nextJump=t+dice.R(2.,9.); c.jump=true; }
            if(g.Swimming()) c.up=dice.Chance(.01)?-1.:std::abs(c.up)>.5 && dice.Chance(.02)?0.:c.up;
            return;
        }
        if(t<until && stuck<1.2) return;
        until=t+dice.R(.4,2.6);
        const bool backwards=stuck>1.1; stuck=0.;
        hold=dice.Chance(.2);
        c.boost=dice.Chance(.25); c.up=0.;
        if(g.Aloft()) {
            c.go=dice.Chance(.85)?1.:0.; c.brake=c.go==0. && dice.Chance(.5)?1.:0.; c.steer=dice.Chance(.5)?0.:dice.Chance(.5)?1.:-1.;
            c.up=dice.Chance(.5)?0.:p.z-g.Floor(p.x,p.y,p.z)>90.?-1.:dice.Chance(.6)?1.:-1.;
            return;
        }
        c.go=1.; c.brake=0.;
        if(backwards || dice.Chance(.07)) { c.go=0.; c.brake=1.; until=t+dice.R(1.,2.5); }
        c.steer=dice.Chance(.45)?0.:dice.Chance(.5)?1.:-1.;
        if(way==1 && dice.Chance(.85)) {
            // Along the mountain road, as well as a child can: full left, full right or straight on.
            // Back to the pass from wherever a jump has thrown him, as he always did.
            const CountryRoad& pas=RoadOf("pas"); double near=1.e18,along=0.; for(size_t k=0;k<pas.line.size();k++) if(const double d=(pas.line[k].x-p.x)*(pas.line[k].x-p.x)+(pas.line[k].y-p.y)*(pas.line[k].y-p.y);d<near) { near=d; along=pas.run[k]; }
            const Waypoint to=RoadAt(pas,along+dir*14.); const double off=Wrap(std::atan2(to.y-p.y,to.x-p.x)-p.yaw);
            c.steer=std::abs(off)<.12?0.:off>0.?1.:-1.; until=t+dice.R(.12,.4); c.go=p.speed<(std::abs(off)>.4?12.:30.)?1.:0.;
        }
        if(dice.Chance(.1)) c.jump=true;
    }
    Point last;
};

std::vector<Tally> PlayAll(const Game& world,int count,uint64_t from,double length,bool before,int jobs,int only,bool trace)
{
    std::vector<Tally> parts(static_cast<size_t>(count)),all(Areas);
    std::vector<int> where(static_cast<size_t>(count));
    std::atomic<int> next{0};
    std::vector<std::thread> crew;
    for(int j=0;j<std::min(jobs,count);j++) crew.emplace_back([&] {
        for(int k=next++;k<count;k=next++) {
            const uint64_t seed=from+uint64_t(k);
            where[size_t(k)]=only>=0?only:int(seed%Areas);
            parts[size_t(k)]=std::make_unique<Episode>(world,seed,Area(where[size_t(k)]),before,trace)->Play(length);
        }
    });
    for(auto& w:crew) w.join();
    for(int k=0;k<count;k++) all[size_t(where[size_t(k)])].Add(parts[size_t(k)]);
    return all;
}
void Table(std::vector<Tally>& all,bool worst)
{
    std::printf("            hours | turning deg/s   kick deg/s2     | nodding        kick     | bounce m/s2  | roll lens | sprongen | bedekt uit beeld te dicht in muur langste | zicht dicht muur vooraan | >60 gr. weg | ziet het na s (med 90%% nooit) | kijkt door | open gesneden: tijd, beeld\n");
    for(int a=0;a<Areas;a++) {
        Tally& t=all[size_t(a)];
        if(t.seconds<=0.) continue;
        const double h=t.seconds/3600.,pc=100./t.seconds;
        std::printf("%-10s %5.2f | %4.1f %5.0f %5.0f  %5.0f %6.0f | %4.1f %4.0f  %5.0f %5.0f | %4.1f %5.0f | %3.1f %4.0f | %6.1f/u | %5.2f%% %5.2f%% %5.2f%% %5.2f%% %5.2fs | %5.1f%% %5.1f%% | %5.1f%% | %4.2f %4.2f %3d/%d | %4.0f%% | %5.2f%% %5.3f%%\n",AreaName[a],h,
            At(t.turn,.5),At(t.turn,.99),At(t.turn,1.),At(t.turnKick,.99),At(t.turnKick,1.),At(t.nod,.99),At(t.nod,1.),At(t.nodKick,.99),At(t.nodKick,1.),At(t.bounce,.99),At(t.bounce,1.),At(t.roll,1.),At(t.lens,1.),
            t.jumps/h,t.hidden*pc,t.outside*pc,t.close*pc,t.wall*pc,t.longest,t.room*pc,t.front*pc,100.*t.away/std::max(1.,t.moving),At(t.wait,.5),At(t.wait,.9),t.lost,t.turns,t.through*pc,t.open*pc,t.wide*pc);
        if(t.apart>0.) std::printf("     te ver weg, hoogstens %.2f s aan een stuk\n",t.apart);
        if(worst) for(int k=0;k<5;k++) {
            const char* what[]={"draait","ruk","stuitert","verborgen","open"};
            std::printf("     %-10s",what[k]);
            for(const auto& m:t.worst[k]) std::printf(" %.*f (%llu @%.1f: %.0f %.0f %.1f)",k==3?1:k==4?2:0,double(m.v),static_cast<unsigned long long>(m.seed),double(m.t),double(m.x),double(m.y),double(m.z));
            std::puts("");
        }
    }
}

// ---- One thing at a time

#define MUST(x,...) do { if(!(x)) { std::printf("camera: %s\n  ",#x); std::printf(__VA_ARGS__); std::puts(""); std::fflush(stdout); std::abort(); } } while(0)

struct Stage
{
    Game g;
    sight::Chase eye;
    Control c;
    sight::Hand hand;
    sight::Lens lens;
    bool put=false;                          // somebody set him down somewhere else, and the picture flows after him
    Framing ask; bool asks=true;             // what the test asks for, or what the game itself does
    double t=0.,dt=1./60.,turned=0.,nodded=0.,heaved=0.,tilted=0.,gone=0.,unseen=0.;     // the worst of everything since Calm()
    explicit Stage(const Game& world,double rate=60.):g(world),dt(1./rate) {}
    void Walk(double x,double y,double z,double yaw) { g.SetActiveForTest(Foot); Pose& p=g.fleet[Foot]; p={}; p.x=x; p.y=y; p.z=g.Floor(x,y,z+.3); p.yaw=yaw; Begin(); }
    void Ride(const char* id,double x,double y,double yaw,double up=0.,double speed=0.)
    {
        g.model[Garage]=FindModel(id); MUST(g.model[Garage]>=0,"%s",id); g.present[Garage]=true;
        Pose& p=g.fleet[Garage]; p={}; p.x=x; p.y=y; p.yaw=yaw; p.speed=speed; p.z=ModelAt(g.model[Garage]).kind==Kind::Boat?Afloat:g.Floor(x,y,std::max(0.,Surface(x,y))+.5)+up;
        g.SetActiveForTest(Garage); g.airborne=up>0.; Begin();
    }
    void Begin()
    {
        c={}; hand={}; eye=sight::Chase(); eye.yaw=g.Player().yaw;
        for(int i=0;i<30;i++) Step(true);
        Calm();
    }
    void Calm() { turned=nodded=heaved=tilted=gone=unseen=0.; }
    double Angle() const { const Pose& p=g.Player(); const sight::Point d{p.x-lens.eye.x,p.y-lens.eye.y,0.}; return Wrap(std::atan2(d.y,d.x)-lens.yaw); }
    void Step(bool cut=false)
    {
        const sight::Lens was=lens;
        const double asked=eye.yaw,tilt=eye.pitch;
        Control in=c;
        eye.Look(g,in,hand,dt);
        const double dx=Wrap(eye.yaw-asked),dy=eye.pitch-tilt;
        g.Step(in,dt); g.rail.events=0; if(asks) g.framing=ask;
        eye.given=in;
        sight::Scene scene; scene.cut=cut; scene.snap=put; put=false; scene.aspect=Wide;
        lens=eye.Follow(g,scene,dt);
        t+=dt;
        MUST(std::isfinite(lens.eye.x+lens.eye.y+lens.eye.z+lens.yaw+lens.pitch+lens.fov+lens.clip),"at %.2f s",t);
        if(cut) { climb=0.; return; }
        turned=std::max(turned,std::abs(Wrap(lens.yaw-was.yaw-dx))/dt); nodded=std::max(nodded,std::abs(lens.pitch-was.pitch-dy)/dt);
        const double up=(lens.eye.z-was.eye.z)/dt;
        heaved=std::max(heaved,std::abs(up-climb)/dt); climb=up; tilted=std::max(tilted,std::abs(lens.roll));
        gone=std::max(gone,sight::Long(lens.eye-was.eye));
        unseen=Seen()?0.:unseen+dt;
    }
    // Is he in the picture, and nothing in front of him?
    bool Seen(bool walls=true) const
    {
        const Pose& p=g.Player();
        const bool foot=g.active==Foot;
        const sight::Point him{p.x,p.y,p.z+(foot?.85:1.1)},d=him-lens.eye,way=sight::Along(lens.yaw,lens.pitch);
        const double ahead=d.x*way.x+d.y*way.y+d.z*way.z,side=d.y*std::cos(lens.yaw)-d.x*std::sin(lens.yaw);
        const double above=(d.x*std::cos(lens.yaw)+d.y*std::sin(lens.yaw))*-way.z+d.z*std::cos(lens.pitch),high=sight::High(lens.fov);
        if(ahead<.3 || std::abs(side)>ahead*high*Wide || std::abs(above)>ahead*high) return false;
        if(lens.clip>ahead-.05) return false;                  // the picture begins behind him
        return !walls || Solid(g,him,sight::Mix(lens.eye,him,std::clamp(lens.clip/ahead,0.,.97)))>.99;
    }
    template<class F> void For(double seconds,F each) { for(double end=t+seconds-1e-6;t<end;) { Step(); each(); } }
    void For(double seconds) { For(seconds,[]{}); }
    void Keys(double ahead,double aside) { c.go=std::max(0.,ahead); c.brake=std::max(0.,-ahead); c.steer=aside; }
private:
    double climb=0.;
};
double Deg(double rad) { return rad/Degree; }
constexpr double FieldX=at::VX(-250.),FieldY=at::VY(0.);          // the runway: flat and empty

// The keys mean what they meant when he pressed them, and the view comes round after him.
void Keys(const Game& world)
{
    struct Way { double ahead,aside,to; const char* name; };
    for(const Way& w:{Way{0.,1.,90.,"to the right"},Way{0.,-1.,-90.,"to the left"},Way{-1.,0.,180.,"back"}}) {
        Stage s(world); s.Walk(FieldX,FieldY,3.,0.);
        s.Keys(w.ahead,w.aside);
        double saw=-1.,bent=0.;
        s.For(4.,[&] {
            if(saw<0. && std::abs(Wrap(w.to*Degree-s.lens.yaw))<40.*Degree) saw=s.t-.5;
            if(s.t>1.2) bent=std::max(bent,std::abs(Wrap(s.g.Player().yaw-w.to*Degree)));
        });
        std::printf("  %s: a straight line within %.1f degrees, he sees where he goes after %.2f s, then the view stands %.0f degrees off\n",w.name,Deg(bent),saw,std::abs(Deg(Wrap(w.to*Degree-s.lens.yaw))));
        MUST(bent<3.*Degree && saw>0. && saw<1.75 && std::abs(Wrap(w.to*Degree-s.lens.yaw))<10.*Degree,"%s",w.name);
        MUST(s.unseen==0. && s.turned<=131.*Degree,"turned %.0f",Deg(s.turned));
        // Now that it stands behind him forward is simply on in the same direction, also if he changes over finger by finger.
        s.Keys(w.ahead<0.?0.:1.,w.aside); s.For(.05); s.Keys(1.,0.); s.For(1.2);
        MUST(std::abs(Wrap(s.g.Player().yaw-w.to*Degree))<25.*Degree,"on the way %s he turned off by %.0f",w.name,Deg(Wrap(s.g.Player().yaw-w.to*Degree)));
    }
    // Forward and aside together is a bend with the view behind him all the time.
    Stage s(world); s.Walk(FieldX,FieldY,3.,0.); s.Keys(1.,1.);
    double off=0.; s.For(4.,[&] { off=std::max(off,std::abs(Wrap(s.g.Player().yaw-s.lens.yaw))); });
    MUST(off<62.*Degree && s.g.Player().yaw!=0. && s.unseen==0.,"%.0f off",Deg(off));
    // Little taps to one side and the other, and turning about on the spot: the picture stays quiet.
    Stage q(world); q.Walk(FieldX,FieldY,3.,0.);
    for(int i=0;i<12;i++) { q.Keys(0.,i%2?1.:-1.); q.For(.1); q.Keys(0.,0.); q.For(.25); }
    MUST(std::abs(Wrap(q.lens.yaw))<22.*Degree && q.turned<80.*Degree,"taps turned it %.0f degrees",Deg(q.lens.yaw));
}

// The mouse: nudged it does nothing, a look of his own counts, and walking on brings the view back behind him.
void Mouse(const Game& world)
{
    Stage s(world); s.Walk(FieldX,FieldY,3.,0.);
    const double rest=s.lens.pitch;
    for(int i=0;i<6;i++) { s.hand.x=i%2?.03:-.028; s.hand.y=.02; s.Step(); s.hand={}; s.For(.7); }
    MUST(std::abs(s.lens.yaw)<.002 && std::abs(s.lens.pitch-rest)<.002,"a nudge turned it %.2f degrees",Deg(s.lens.yaw));
    s.hand.x=1.5/30.; s.hand.y=.9/30.; s.For(.5); s.hand={};
    MUST(s.lens.yaw>1.35,"a look of 86 degrees gave %.0f",Deg(s.lens.yaw));
    s.For(4.); MUST(s.lens.yaw>1.3 && s.Seen(),"he looked round and it took that away: %.0f",Deg(s.lens.yaw));
    MUST(std::abs(s.lens.pitch-rest)<.06,"after four seconds the lens still points %.0f degrees",Deg(s.lens.pitch));
    s.Keys(1.,0.); s.For(.3); const double went=s.g.Player().yaw; MUST(std::abs(Wrap(went-s.lens.yaw))<.15,"forward is not where he looks: %.0f",Deg(went));
    // Looking aside and down while he walks on.
    s.hand.x=-2./30.; s.hand.y=-1.2/30.; s.For(.5); s.hand={};
    const double held=s.eye.yaw; s.For(2.1);
    MUST(std::abs(Wrap(s.lens.yaw-s.g.Player().yaw))<14.*Degree && std::abs(s.lens.pitch-rest)<.08,"two seconds after a look the view is %.0f degrees off (from %.0f), %.0f down",Deg(Wrap(s.lens.yaw-s.g.Player().yaw)),Deg(held),Deg(s.lens.pitch));
}

// Steering with the button: the ride turns to where he looks and then stays there, whatever it is and however slow.
void Aim(const Game& world)
{
    struct Try { const char* id; double up,speed,go,brake; };
    for(const Try& r:{Try{"Sport",0.,0.,.25,0.},Try{"Sport",0.,20.,1.,0.},Try{"Kever",0.,-3.,0.,1.},Try{"Bus",0.,8.,1.,0.},Try{"Cessna172",90.,45.,1.,0.}}) {
        if(FindModel(r.id)<0) continue;
        Stage s(world); s.Ride(r.id,r.speed==20.?FieldX-60.:FieldX,FieldY,0.,r.up,r.speed);      // clear of the legs of the canopy, five seconds further on
        s.c.go=r.go; s.c.brake=r.brake; s.hand.hold=true;
        s.For(1.);
        s.hand.x=.9/24.; s.For(.4); s.hand.x=0.;
        const double aim=s.eye.yaw;
        int swings=0; double way=0.; s.Calm();
        s.For(5.,[&] { const double turn=Wrap(s.lens.yaw-aim); if(std::abs(turn)>4.*Degree && turn*way<0.) ++swings; if(std::abs(turn)>4.*Degree) way=turn; });
        const double off=Wrap(s.g.Player().yaw-aim);
        std::printf("  %s at %.0f m/s: pointed at %.0f degrees, after five seconds it goes %.0f degrees off that, the view swung %d times\n",r.id,r.speed,Deg(aim),Deg(off),swings);
        MUST(swings<=1 && s.unseen<.1,"%s swings",r.id);
        if(r.brake==0.) MUST(std::abs(off)<14.*Degree,"%s does not go where he points: %.0f",r.id,Deg(off));
    }
}

// Backwards, into a wall, over a bump and rolling over.
void Drive(const Game& world)
{
    Stage s(world); s.Ride("Sport",FieldX,FieldY,0.);
    s.c.brake=1.; double off=0.; s.For(3.,[&] { off=std::max(off,std::abs(Wrap(s.lens.yaw-s.g.Player().yaw))); });
    MUST(s.g.Player().speed<-3. && off<6.*Degree && s.unseen==0.,"reversing turned it %.0f degrees",Deg(off));
    s.c={}; s.c.go=1.; s.For(2.); s.Calm();
    // Thrown up and on its side, as in a crash: the picture stays level and he stays in it.
    for(const double bank:{1.4,-2.6,3.1}) {
        Pose& p=s.g.fleet[Garage];
        p.z+=2.5; p.vz=7.; p.bank=bank; s.g.airborne=true; s.For(2.5);
        MUST(s.tilted<=sight::TiltMost+1e-9 && s.unseen<.12 && s.turned<=131.*Degree,"tilted %.1f, unseen %.2f, turned %.0f",Deg(s.tilted),s.unseen,Deg(s.turned));
        s.Calm(); p.bank=0.;
    }
    // Along a wall and against it.
    Game& g=s.g; g.walls.push_back(Block{FieldX+40.,FieldY+90.,30.,1.,12.,0.}); g.Settle();
    s.Ride("Sport",FieldX,FieldY+86.,.25); s.c.go=1.; off=0.;
    s.For(4.);
    MUST(s.turned<=131.*Degree && s.unseen<.15 && s.tilted<=sight::TiltMost+1e-9,"against a wall: turned %.0f, unseen %.2f",Deg(s.turned),s.unseen);
    // With his back to it: the lens comes closer or looks through, and he is to be seen all the time.
    s.Walk(FieldX+40.,FieldY+88.3,3.,-Pi*.5); MUST(s.Seen(),"with his back to a wall"); s.Keys(0.,1.); s.For(3.);
    MUST(s.unseen==0. && s.turned<=131.*Degree,"along a wall on foot");
}

// Something he builds or lifts asks for a wider picture: both it and he are on it, it comes and goes gently.
void Wider(const Game& world)
{
    for(const bool foot:{true,false}) {
        Stage s(world); if(foot) s.Walk(FieldX,FieldY,3.,0.); else s.Ride("Scania",FieldX,FieldY,0.);
        const Pose& p=s.g.Player();
        const sight::Point it{p.x+(foot?9.:14.),p.y+(foot?8.:12.),p.z+(foot?5.:9.)};
        const double far=sight::Long(s.lens.eye-sight::Point{p.x,p.y,p.z});
        s.ask.range=7.; s.ask.pitch=.12; s.ask.x=it.x; s.ask.y=it.y; s.ask.z=it.z; s.ask.share=1.; s.For(4.);
        const sight::Point d=it-s.lens.eye,way=sight::Along(s.lens.yaw,s.lens.pitch);
        const double ahead=d.x*way.x+d.y*way.y+d.z*way.z,side=d.y*std::cos(s.lens.yaw)-d.x*std::sin(s.lens.yaw),above=(d.x*std::cos(s.lens.yaw)+d.y*std::sin(s.lens.yaw))*-way.z+d.z*std::cos(s.lens.pitch),high=sight::High(s.lens.fov);
        MUST(s.unseen==0. && ahead>1. && std::abs(side)<ahead*high*Wide && std::abs(above)<ahead*high,"it is not in the picture: %.2f %.2f",side/ahead/high/Wide,above/ahead/high);
        MUST(s.gone<.35 && s.turned<=sight::TurnMost+.02 && sight::Long(s.lens.eye-sight::Point{p.x,p.y,p.z})>far+4.,"a step of %.2f m, turned %.0f, %.1f m away, was %.1f",s.gone,Deg(s.turned),sight::Long(s.lens.eye-sight::Point{p.x,p.y,p.z}),far);
        s.ask={}; s.For(5.);
        MUST(std::abs(sight::Long(s.lens.eye-sight::Point{p.x,p.y,p.z})-far)<.6 && s.gone<.35,"it does not come back: %.1f, was %.1f",sight::Long(s.lens.eye-sight::Point{p.x,p.y,p.z}),far);
    }
}

// He jumps across the map, gets in or gets out while something still asks for a picture somewhere else: the lens is with
// him at once, and whatever pulled it away lets go of it within a moment.
void Jumps(const Game& world)
{
    double worst=0.; int tries=0;
    for(const char* id:{"","Sport","Scania","Cessna172","Tractor"}) for(const bool hold:{false,true}) for(const double off:{30.,170.,900.}) for(const int how:{0,1,2}) {
        if(*id && FindModel(id)<0) continue;
        Stage s(world); if(!*id) s.Walk(FieldX,FieldY,3.,0.); else s.Ride(id,FieldX,FieldY,0.);
        s.For(1.); const Pose rest=s.g.Player(); const double usual=sight::Long(s.lens.eye-sight::Point{rest.x,rest.y,rest.z});
        // Busy with something beside him, with a long way back as the garbage truck and the crane ask for.
        s.ask.range=9.; s.ask.share=.5; s.ask.x=rest.x+9.; s.ask.y=rest.y+4.; s.ask.z=rest.z+4.; s.ask.hold=hold; s.ask.away=26.; s.For(3.);
        Pose& p=s.g.fleet[s.g.active]; p.x=FieldX+off; p.y=FieldY; p.z=s.g.Floor(p.x,p.y,4.); p.speed=0.;
        if(how==1) { const Pose q=p; s.g.SetActiveForTest(Foot); s.g.fleet[Foot]=q; }
        s.Step(how==2);
        // What asked keeps on asking for a while.
        s.For(.5); s.ask={}; s.For(off<60.?2.:1.1);
        const Pose& q=s.g.Player(); const double now=sight::Long(s.lens.eye-sight::Point{q.x,q.y,q.z}),room=s.g.active==Foot && *id?6.5:usual+1.6;
        worst=std::max(worst,now-usual); ++tries;
        MUST(now<room && s.Seen(),"%s: %.1f m away %.1f s after a jump of %.0f m (usually %.1f), %s",*id?id:"on foot",now,off<60.?2.5:1.6,off,usual,how==1?"on foot now":how==2?"with a cut":"in the same ride");
    }
    std::printf("  %d jumps across the map in the middle of something: a moment later the lens is at most %.1f m further away than usual\n",tries,worst);
}

// Where something is in the picture: the edges are at one.
sight::Point Spot(const sight::Lens& l,const sight::Point& it)
{
    const sight::Point d=it-l.eye,way=sight::Along(l.yaw,l.pitch);
    const double ahead=d.x*way.x+d.y*way.y+d.z*way.z,high=sight::High(l.fov);
    if(ahead<.2) return {9.,9.,ahead};
    return {(d.y*std::cos(l.yaw)-d.x*std::sin(l.yaw))/(ahead*high*Wide),((d.x*std::cos(l.yaw)+d.y*std::sin(l.yaw))*-way.z+d.z*std::cos(l.pitch))/(ahead*high),ahead};
}

// Round the loop that he built: seen from the side, the whole ring and him in it, and it does not turn while he goes round.
void Ring(const Game& world)
{
    for(const char* id:{"Kart","Aventador","MonsterTruck","Scania"}) for(const double rate:{30.,60.}) {
        if(FindModel(id)<0) continue;
        Stage s(world,rate); s.asks=false; s.Ride(id,at::PX(-1040.),at::PY(60.),0.);
        const double X=s.g.Player().x+45.,Y=at::PY(60.),Z=s.g.Floor(X,Y,5.);
        s.g.toybox.Add(s.g,build::Part::Loop,X,Y,Z,0.);
        s.c.go=1.; s.Calm();
        double in=0.,lost=0.,cut=0.,from=1.e9,to=-1.e9,through=0.;
        s.For(9.,[&] {
            const auto& r=s.g.toybox.round;
            const sight::Point e=s.lens.eye; const double ring=std::hypot(e.x-X,e.z-Z-build::LoopR);
            through+=std::abs(ring-build::LoopR)<.9 && std::abs(e.y-Y)<4.6?s.dt:0.;
            if(r.piece<0) return;
            const Pose& p=s.g.Player();
            const sight::Point him=Spot(s.lens,{p.x,p.y,p.z}); in+=s.dt; lost+=std::abs(him.x)>.9 || std::abs(him.y)>.9?s.dt:0.;
            if(r.angle<1.6) return;
            from=std::min(from,s.lens.yaw); to=std::max(to,s.lens.yaw);
            for(int k=0;k<12;k++) { double u=0.,v=0.,z=0.; build::Builder::LoopAt(k*Pi/6.,u,v,z); const sight::Point q=Spot(s.lens,{X+u,Y+v,Z+z}); if(std::abs(q.x)>.95 || std::abs(q.y)>.95) { cut+=s.dt; break; } }
        });
        MUST(in>.8 && lost==0. && cut==0.,"%s: %.1f s in the ring, %.2f s out of the picture, %.2f s the ring is not whole",id,in,lost,cut);
        MUST(to-from<8.*Degree && s.turned<97.*Degree && through==0.,"%s: the view turns %.0f degrees during the round, at most %.0f a second; %.2f s inside the ring itself",id,Deg(to-from),Deg(s.turned),through);
        const Pose& p=s.g.Player(); MUST(std::abs(Wrap(s.lens.yaw-p.yaw))<4.*Degree && s.Seen(),"%s: afterwards it is not behind him again: %.0f",id,Deg(Wrap(s.lens.yaw-p.yaw)));
    }
    std::puts("  round the loop: he and the whole ring in the picture all the time, and it stands still meanwhile");
}

// The digger and the crane at work: the bucket and the hook in the middle of a picture that stands still.
void Arms(const Game& world)
{
    for(const bool digs:{true,false}) for(const int turn:{0,1}) {
        Stage s(world); s.asks=false; Game& g=s.g;
        if(digs) { g.SetActiveForTest(Vehicle(81)); Pose& p=g.fleet[g.active]; p={}; p.x=at::zandbak.X(-643.5); p.y=at::zandbak.Y(30.); p.z=g.Floor(p.x,p.y,4.); s.Begin(); } else s.Ride("Hijskraan",at::zandbak.X(-700.),at::zandbak.Y(-4.6),0.);
        g.yards.Restart(g); g.yards.turn.fill(turn); g.yards.arm.kind=Work::Of(g.Ride());
        double works=0.,out=0.,moves=0.,settled=0.,x=0.,y=0.,away=0.; sight::Point was=s.lens.eye; int pictures=0;
        for(int f=0;f<90*60;f++) {
            const Pose& p=g.Player(); Waypoint to{}; double reach=0.; s.c={};
            if(g.yards.Goal(g,to,reach)) {
                const double off=Wrap(std::atan2(to.y-p.y,to.x-p.x)-p.yaw),far=std::hypot(to.x-p.x,to.y-p.y),want=std::min(far*.9+1.5,std::abs(off)>.7?3.6:10.);
                s.c.go=p.speed<want; s.c.brake=p.speed>want+2.5; s.c.steer=std::clamp(off*2.6,-1.,1.);
            } else { s.c.brake=p.speed>.8; s.c.horn=f%70==0; }
            s.Step();
            const bool other=g.framing.hold && std::hypot(g.framing.x-x,g.framing.y-y)+std::abs(g.framing.away-away)>.01; pictures+=other; x=g.framing.x; y=g.framing.y; away=g.framing.away;
            settled=g.framing.hold && !other?settled+s.dt:0.;
            if(g.yards.Busy()) {
                const auto pin=g.yards.Pin(p); const sight::Point q=Spot(s.lens,{pin.x,pin.y,pin.z});
                works+=s.dt; out+=std::abs(q.x)>.72 || q.y<-.62 || q.y>.74?s.dt:0.;
                if(settled>4.) moves=std::max(moves,sight::Long(s.lens.eye-was)/s.dt);
            }
            was=s.lens.eye;
        }
        std::printf("  %s, job %d: %.0f s of work, the %s outside the middle of the picture %.1f%%, %d pictures, each within %.2f m/s\n",digs?"digger":"crane",turn,works,digs?"bucket":"hook",100.*out/std::max(1.,works),pictures,moves);
        MUST(works>15. && out<.09*works,"%.1f of %.1f s",out,works);
        MUST(moves<.5 && pictures<9,"it follows every swing: %.1f m/s, %d pictures",moves,pictures);
    }
}

// The same at 30, 60 and 144 pictures a second.
void Rates(const Game& world)
{
    for(const char* id:{"","Sport","Cessna172"}) {
        std::vector<sight::Lens> ends;
        std::vector<Pose> his;
        for(const double rate:{30.,60.,144.}) {
            Stage s(world,rate);
            if(!*id) s.Walk(FieldX,FieldY,3.,0.); else s.Ride(id,FieldX,FieldY,0.,*id=='C'?80.:0.,*id=='C'?45.:15.);
            s.Keys(1.,0.); s.For(1.); s.Keys(*id?1.:0.,.6); s.For(1.3); s.Keys(1.,0.); s.hand.x=.6/rate; s.For(.5); s.hand={}; s.For(.7);
            sight::Lens e=s.lens; const Pose& p=s.g.Player(); e.eye=e.eye-sight::Point{p.x,p.y,p.z}; ends.push_back(e); his.push_back(p);
        }
        for(size_t i=1;i<ends.size();i++) {
            const double apart=sight::Long(ends[i].eye-ends[0].eye),turn=std::abs(Wrap(ends[i].yaw-his[i].yaw-ends[0].yaw+his[0].yaw));
            MUST(apart<(*id=='C'?1.6:.55) && turn<5.*Degree && std::abs(ends[i].pitch-ends[0].pitch)<3.*Degree,"%s: %.2f m and %.1f degrees apart",*id?id:"on foot",apart,Deg(turn));
        }
    }
}

// The railway tunnel, the bridges and the hills: never in the ground, never up on the hill above him.
void Country(const Game& world)
{
    const RailSpan* bore=nullptr;
    for(const RailSpan& r:RailSpans()) if(!bore && r.on==Footing::Tunnel) bore=&r;
    MUST(bore,"no tunnel");
    const RailPoint mouth=RailAt(bore->from-12.);
    Stage s(world); s.Walk(mouth.x,mouth.y,mouth.z,mouth.yaw);
    double deep=0.;
    s.For(14.,[&] {
        const Pose& p=s.g.Player(); double at=0.,side=0.,z=0.; RailNear(p.x,p.y,20.,at,side,z);
        const double off=Wrap(RailAt(at+6.).yaw-s.eye.yaw)-side*.12; s.Keys(1.,off>.12?1.:off<-.12?-1.:0.);
        double ground=0.; if(sight::Tube(sight::Point{p.x,p.y,p.z+.5},0.,ground)) { deep+=s.dt; MUST(s.lens.eye.z<p.z+sight::Vault && s.lens.eye.z>p.z-1.,"in the tunnel the lens is %.1f m above him",s.lens.eye.z-p.z); }
    });
    MUST(deep>4. && s.gone<.6,"%.1f s in the tunnel, steps of %.2f m",deep,s.gone);
    MUST(sight::Bottom({-360.,242.,3.},0.)==0. && std::abs(sight::Bottom({-360.,242.,Bridge(-360.)+2.},0.)-Bridge(-360.))<1e-9,"below the long bridge");
    // Under the long bridge and over it.
    s.Ride("Sport",-366.,180.,Pi*.5); s.c.go=.5; double low=1.e9;
    s.For(6.,[&] { low=std::min(low,s.lens.eye.z-sight::Soil(s.g,s.lens.eye,0.)); });
    MUST(low>.05 && s.unseen<.1,"under the bridge: %.2f m above the ground",low);
    // Across the hills on big wheels.
    Dice dice(3); double under=0.,all=0.; low=1.e9;
    for(int k=0;k<6;k++) {
        double x,y; do { x=dice.R(-1800.,1200.); y=dice.R(-1900.,-800.); } while(Surface(x,y)<20.);
        s.Ride("MonsterTruck",x,y,dice.R(-Pi,Pi)); s.c.go=1.;
        s.For(12.,[&] { if(int(s.t*60.)%90==0) s.c.steer=dice.R(-.6,.6); const double over=s.lens.eye.z-sight::Soil(s.g,s.lens.eye,0.); low=std::min(low,over); all+=s.dt; under+=over<.02?s.dt:0.; });
    }
    std::printf("  across the hills: %.2f%% of the time in the ground, %.2f m at the lowest\n",100.*under/all,low);
    MUST(under<all*.004,"%.2f s of %.0f in the ground",under,all);
}

// Up and down in every lift: the camera rides along, and no floor that goes by throws it about or hides him.
void Lifts(const Game& world)
{
    int rides=0; double nod=0.,turn=0.,step=0.,longest=0.;
    for(const Chute& c:world.chutes) if(c.lift && !c.called) for(const bool top:{false,true}) for(const double rate:{30.,120.}) for(int side=0;side<4;side++) {
        const Waypoint w=top?c.line.back():c.line.front();
        const double a=side*Pi*.5;
        Stage s(world,rate); s.Walk(w.x-2.4*std::cos(a),w.y-2.4*std::sin(a),w.z,a); s.c.go=.5;
        bool rode=false,inside=false; double in=0.,hidden=0.; sight::Point was;
        s.For(34.,[&] {
            if(!s.g.Lifting()) { inside=false; return; }
            const Pose& p=s.g.Player(); const sight::Point at=s.lens.eye-sight::Point{p.x,p.y,p.z};
            if(!inside) { s.Calm(); in=0.; }                 // (out of the one and into the next beside it: a new ride)
            rode=inside=true; in+=s.dt;
            if(in>1.2) { step=std::max(step,sight::Long(at-was)/s.dt); nod=std::max(nod,s.nodded); turn=std::max(turn,s.turned); }
            MUST(s.Seen(false),"in a lift he is out of the picture"); hidden=s.Seen()?0.:hidden+s.dt; longest=std::max(longest,hidden);
            was=at;
        });
        if(rode) { ++rides; break; }
    }
    std::printf("  %d rides in a lift: the lens moves at most %.2f m/s past him, nods %.0f and turns %.0f degrees/s, a floor hides him for %.2f s at most\n",rides,step,Deg(nod),Deg(turn),longest);
    MUST(rides>=8 && step<3.5 && turn<=131.*Degree && longest<=.5,"lifts");
}

// In a pool, along every side of it and out of it again: the edge is higher than he is, and right beside him.
void Pools(const Game& world)
{
    int walks=0; double nod=0.,turn=0.,longest=0.,unseen=0.,all=0.;
    for(const Basin& b:world.basins) if(b.depth>.7) for(int spot=0;spot<9;spot++) for(int way=0;way<8;way++) for(const bool dives:{false,true}) {
        const double x=b.x+(spot%3-1)*std::max(0.,b.halfX-.5),y=b.y+(spot/3-1)*std::max(0.,b.halfY-.5);
        Stage s(world); bool stone=false;          // no start in the middle of a wall (the sill of the castle's gate stands in the moat): he never is there
        double from=b.level-.3;                   // and where the stone ends at the water line (the foot of the castle's walls) he stands on it, not in it
        for(const Block& w:s.g.walls) if(w.low<b.level-.5 && w.top>from && std::abs(x-w.x)<w.halfX && std::abs(y-w.y)<w.halfY) { if(w.top>b.level+.2) stone=true; else from=w.top; }
        if(stone) continue;
        s.Walk(x,y,from,way*Pi*.25);
        double run=0.,worst=0.;
        for(int part=0;part<4;part++) {
            s.c={}; (part==1?s.c.steer:s.c.go)=part==3?-1.:1.; if(part==2) s.c.jump=true; if(dives && part<3) s.c.up=-1.;
            s.For(2.,[&] { const bool bad=!s.Seen(); run=bad?run+s.dt:0.; worst=std::max(worst,run); unseen+=bad?s.dt:0.; all+=s.dt; nod=std::max(nod,s.nodded); turn=std::max(turn,s.turned); });
        }
        if(worst>longest || worst>.9) { longest=std::max(longest,worst); if(std::getenv("CAMERA_WORST")) std::printf("   %.0f %.0f spot %d way %d%s: %.2f s not seen; pool %.1f x %.1f at %.1f, %.1f deep; he %.1f %.1f %.1f, lens %.1f %.1f %.1f\n",b.x,b.y,spot,way,dives?" diving":"",worst,b.halfX,b.halfY,b.level,b.depth,s.g.Player().x,s.g.Player().y,s.g.Player().z,s.lens.eye.x,s.lens.eye.y,s.lens.eye.z); }
        ++walks;
    }
    std::printf("  %d times through a pool: not seen %.2f%% of the time, %.2f s at most, nods %.0f and turns %.0f degrees/s\n",walks,100.*unseen/std::max(1.,all),longest,Deg(nod),Deg(turn));
    MUST(walks>=500 && longest<=1.2 && unseen<.01*all && nod<=90.*Degree && turn<=131.*Degree,"pools");
}

// The limits, over hours of play by a child, everywhere the same. There are no exceptions for hard places.
void Judged(std::vector<Tally>& all)
{
    bool good=true;
    const auto most=[&](int a,const char* what,double v,double limit) { if(v>limit) { std::printf("camera: %s %s is %.2f, at most %.2f\n",AreaName[a],what,v,limit); good=false; } };
    for(int a=0;a<Areas;a++) {
        Tally& t=all[size_t(a)];
        if(t.seconds<=0.) continue;
        const bool foot=Afoot(a),flies=a==Planes;
        const double pc=100./t.seconds;
        most(a,"turning (degrees/s)",At(t.turn,1.),131.); most(a,"turning, 99% (degrees/s)",At(t.turn,.99),126.);
        most(a,"gathering speed (degrees/s2)",At(t.turnKick,1.),800.);
        most(a,"nodding (degrees/s)",At(t.nod,1.),90.);
        most(a,"up and down (m/s2)",At(t.bounce,1.),185.);
        most(a,"tilt (degrees)",At(t.roll,1.),1.25); most(a,"lens (degrees/s)",At(t.lens,1.),13.1);
        most(a,"out of the picture (%)",t.outside*pc,flies?2.5:foot?.8:1.1); most(a,"behind something (%)",t.hidden*pc,flies?1.5:.9);
        most(a,"longest not seen (s)",t.longest,flies?2.:1.2); most(a,"too close (%)",t.close*pc,.5);
        most(a,"too far away at a stretch (s)",t.apart,flies?1.6:1.2);
        if(foot) {
            most(a,"time until he sees where he goes, median (s)",At(t.wait,.5),a==Water?1.2:1.); most(a,"the same, 90%",At(t.wait,.9),2.4);
            if(a!=Water) most(a,"jumps on foot",t.jumps/std::max(.02,t.seconds/3600.),60.);
        }
    }
    // The last hundredth of all pictures together: on foot, on wheels and water, and in the air. One wild minute on a
    // mountainside would say too much on its own.
    for(int group=0;group<3;group++) {
        std::vector<float> nod,bounce;
        double cut=0.,whole=0.;
        for(int a=0;a<Areas;a++) if((Afoot(a)?0:a==Planes || a==Helis || a==Flycar?2:1)==group) {
            nod.insert(nod.end(),all[size_t(a)].nod.begin(),all[size_t(a)].nod.end()); bounce.insert(bounce.end(),all[size_t(a)].bounce.begin(),all[size_t(a)].bounce.end());
            cut+=all[size_t(a)].open; whole+=all[size_t(a)].seconds;
        }
        if(nod.empty()) continue;
        const char* who[]={"on foot","on wheels and water","in the air"};
        const double n=At(nod,.99),b=At(bounce,.99),roughest[]={75.,130.,150.};
        // Time with more than a fiftieth of the picture inside a wall or a hill (what stands loose the engine leaves out as a whole).
        const double open=100.*cut/std::max(1.,whole),widest[]={5.5,2.,1.5};
        std::printf("  %s, 99%%: nods %.0f degrees/s, up and down %.0f m/s2, looking into a wall %.1f%%\n",who[group],n,b,open);
        if(open>widest[group] && whole>400.) { std::printf("camera: %s it looks into walls too long, at most %.1f%%\n",who[group],widest[group]); good=false; }
        if(n>50. || b>roughest[group]) { std::printf("camera: %s it is too rough, at most 50 and %.0f\n",who[group],roughest[group]); good=false; }
    }
    MUST(good,"the camera is too rough for a young child");
}
}

// Getting off while he looks at the sky (or at his feet): the camera behind him takes over from another one that may look much further up than it may itself. Cut off at once that was a jolt of 17 degrees in one picture.
// And he is put down beside his seat, metres away from where it was following him: the lens starts from rest all the same.
void LookingUp()
{
    double first=0.,jerk=0.,rest=0.,shove=0.;
    for(const double beside:{0.,1.,2.4,4.6}) for(const double hz:{30.,60.,144.}) for(const double tilt:{-.8,-.3,.1,.29,.37,.6,1.}) for(const double aside:{-.6,0.,.6}) {
        Game g; sight::Chase eye; sight::Scene s; Pose& p=g.fleet[Foot]; g.active=Foot; p.x=-986.; p.y=102.; p.z=Surface(p.x,p.y); p.yaw=.3;
        for(int i=0;i<60;i++) { g.Step({},1./hz); eye.Follow(g,s,i?1./hz:0.); }
        const Pose& q=g.Player(); const double toward=.3+aside; const sight::Point from{q.x-6.*std::cos(toward),q.y-6.*std::sin(toward),q.z+1.2};
        p.x+=beside*std::sin(p.yaw); p.y-=beside*std::cos(p.yaw); p.z=Surface(p.x,p.y);
        eye.Adopt(from,toward,tilt,72.); sight::Scene back; back.snap=true; double pitch=tilt,step=0.; sight::Point at=from,going{};
        for(int i=0;i<int(3.*hz);i++) {
            g.Step({},1./hz); const double was=pitch,before=step; const sight::Lens l=eye.Follow(g,i?s:back,1./hz); pitch=l.pitch; step=(pitch-was)*hz;          // radians/s
            const sight::Point now=(l.eye-at)*hz; shove=std::max(shove,sight::Long(now-going)*hz); going=now; at=l.eye;          // metres/s2
            jerk=std::max(jerk,std::abs(step-before)); if(!i) first=std::abs(step)>first?std::abs(step):first;
        }
        rest=std::max(rest,pitch);
    }
    std::printf("  off a ride while he looks up or down: the view starts to turn with %.0f degrees/s, changes that by %.0f at most in one picture, and ends at %.0f degrees; the lens itself is pushed with %.0f m/s2 at most\n",Deg(first),Deg(jerk),Deg(rest),shove);
    MUST(first<=30.*Degree && jerk<=45.*Degree && rest<=.3 && shove<=60.,"getting off a ride");
}

// The rides of the fair: the picture flows from behind him into the ride and back again (IslandParkShow.cpp, IslandMotion.cpp),
// it never stands in something solid, and once he is out he is seen from behind as always.
void Fairground(const Game& world)
{
    // What the ride itself is made of does not count: its boxes are rougher than it is, and he sits in the middle of them.
    constexpr double Reach[]={0.,0.,9.,14.,7.,9.,0.,26.,9.};
    double into=0.,back=0.,turn=0.,late=0.; int rides=0,walled=0;
    for(int k=1;k<int(Park::Rides);k++) for(const double rate:{30.,120.}) {
        const auto ride=Park::Ride(k);
        Stage s(world,rate); const Pose gate=s.g.fair.Gate(ride);
        s.Walk(gate.x,gate.y,gate.z,gate.yaw);
        for(double wait=0.;wait<160. && s.g.fair.Near(s.g)!=ride;wait+=s.dt) s.Step();
        MUST(s.g.fair.Near(s.g)==ride,"%s never lets him in",Park::Name(ride));
        s.For(.5);
        ParkView view; bool fresh=true; double in=0.; sight::Lens from=s.lens,shown=s.lens;
        s.c.use=true;
        int walls=0; double out=-1.; bool asked=false;
        for(double end=s.t+230.;s.t<end;) {
            const sight::Lens was=shown;
            s.Step(); s.c.use=false;
            if(s.g.fair.Busy()) {
                view.Step(s.g.fair,0.,0.,0,s.dt,fresh); fresh=false; in=std::min(1.,in+s.dt/1.3);
                const double q=in*in*in*(in*(in*6.-15.)+10.);
                shown.eye=sight::Mix(from.eye,{view.x,view.y,view.z},q); shown.yaw=from.yaw+Wrap(view.yaw-from.yaw)*q; shown.pitch=from.pitch+(view.pitch-from.pitch)*q; shown.fov=from.fov+(view.fov-from.fov)*q;
                if(in<1.) into=std::max(into,sight::Long(shown.eye-was.eye)/s.dt);
                else {
                    bool inside=false;
                    s.g.crash.Walls(s.g.walls).Near(shown.eye.x,shown.eye.y,.1,[&](int i) { const Block& w=s.g.walls[size_t(i)]; const double off=std::hypot(w.x-s.g.fair.Seat().x,w.y-s.g.fair.Seat().y); if(!inside && ride!=Park::Draak && off>Reach[k] && sight::Within(s.g.walls[size_t(i)],shown.eye,-.02)) { inside=true; if(!walls && std::getenv("CAMERA_FAIR")) { const Block& b=s.g.walls[size_t(i)]; std::printf("    %s %.1f s: the lens at %.1f %.1f %.1f is in a wall %.1f %.1f (%.1f x %.1f, %.1f..%.1f)\n",Park::Name(ride),s.t,shown.eye.x,shown.eye.y,shown.eye.z,b.x,b.y,b.halfX,b.halfY,b.low,b.top); } } });
                    walls+=inside;
                }
                // He has seen enough after half a minute, wherever that is; the train and the tower bring him back by themselves.
                if(!asked && s.g.fair.Asks() && in>=1. && s.t>end-200.) { s.c.use=true; asked=true; }
                if(asked && s.g.fair.Asks() && int(s.t*2.)!=int((s.t-s.dt)*2.)) s.c.use=true;
                continue;
            }
            if(out<0.) {
                MUST(!fresh,"%s: he never sat in it",Park::Name(ride));
                out=0.; const Pose& p=s.g.Player();
                if(sight::Long(shown.eye-sight::Point{p.x,p.y,p.z+1.2})<17.) { s.eye.Adopt(shown.eye,shown.yaw,shown.pitch,shown.fov); s.put=true; s.Step(); s.Calm(); const double leap=sight::Long(s.lens.eye-shown.eye); if(std::getenv("CAMERA_FAIR")) std::printf("    %-12s out: %.2f m and %.1f degrees in the first picture, %.1f m from him\n",Park::Name(ride),leap,Deg(std::abs(Wrap(s.lens.yaw-shown.yaw))+std::abs(s.lens.pitch-shown.pitch)),sight::Long(shown.eye-sight::Point{p.x,p.y,p.z+1.2})); back=std::max(back,leap/s.dt); }
                else if(std::getenv("CAMERA_FAIR")) { std::printf("    %-12s out: a new picture\n",Park::Name(ride)); s.Step(true); s.Calm(); }
                else { s.Step(true); s.Calm(); }
            }
            shown=s.lens; out+=s.dt;
            if(out>1.) { late=std::max(late,s.unseen); }
            if(out>3.) break;
        }
        MUST(out>3.,"%s: he is still in it after four minutes",Park::Name(ride));
        turn=std::max(turn,s.turned); walled+=walls; ++rides;
        MUST(s.Seen(),"%s: out of it he is not in the picture",Park::Name(ride));
    }
    std::printf("  %d times on a ride of the fair: into it the lens flows at most %.1f m/s, out of it it starts at %.1f m/s and turns %.0f degrees/s; hidden for %.2f s at most; %d pictures from inside a wall\n",rides,into,back,Deg(turn),late,walled);
    MUST(into<45. && back<16. && turn<=262.*Degree && late<=.6 && walled==0,"the fair");
}

// Through every tunnel of a road, on foot, in a car and in a bus, in the middle and along the wall: he is in the picture and the lens stays under the vault.
// Until 28 December the lens only knew the tunnels of the railway: here it took the top of the mountain for the ground, crept onto his head and looked down on it for as long as he was inside.
void Tunnels(const Game& world)
{
    double inside=0.,longest=0.,rock=0.,nods=0.; int many=0;
    for(const auto& hall:shape::Halls()) {
        const auto& way=hall.line; if(hall.cave || way.size()<4) continue;
        ++many;
        for(const char* id:{"Sport","Bus",""}) for(const double aside:{0.,.6}) {
            Stage s(world); const Waypoint &from=way[1],&to=way[2]; const double yaw=std::atan2(to.y-from.y,to.x-from.x); size_t next=2;
            if(*id) { s.Ride(id,from.x,from.y,yaw); s.g.fleet[Garage].z=from.z; s.Begin(); } else s.Walk(from.x,from.y,from.z,yaw);
            double tilt=s.lens.pitch;
            s.For(30.,[&] {
                const double nod=std::abs(s.lens.pitch-tilt)/s.dt; tilt=s.lens.pitch;
                const Pose& p=s.g.Player(); while(next+1<way.size() && std::hypot(way[next].x-p.x,way[next].y-p.y)<9.) next++;
                const double off=hall.half[std::min(next,hall.half.size()-1)]*aside,to1=std::atan2(way[next].y-way[next-1].y,way[next].x-way[next-1].x),turn=Wrap(std::atan2(way[next].y+std::cos(to1)*off-p.y,way[next].x-std::sin(to1)*off-p.x)-(*id?p.yaw:s.eye.yaw));
                if(*id) { s.c.go=p.speed<13.?.6:0.; s.c.steer=std::clamp(turn*2.,-1.,1.); } else s.Keys(1.,turn>.1?1.:turn<-.1?-1.:0.);
                double top=0.; if(next+1>=way.size() || !shape::Roofed(p.x,p.y,p.z+.5,top)) return;
                inside+=s.dt; longest=std::max(longest,s.unseen); if(s.t>1.5) nods=std::max(nods,nod); if(shape::Vault(s.lens.eye.x,s.lens.eye.y,top) && s.lens.eye.z>top) rock+=s.dt;
            });
        }
    }
    std::printf("  %d road tunnels, %.0f s inside: not seen for %.2f s at most, %.1f s in the rock, nods %.0f degrees/s\n",many,inside,longest,rock,Deg(nods));
    MUST(many>=5 && inside>400. && longest<.6 && rock<.5 && nods<80.*Degree,"the tunnels of the roads");
}

int main()
{
    // Once it stopped without a word (28 December): the next time it says why.
    std::set_terminate([] { try { if(auto e=std::current_exception()) std::rethrow_exception(e); std::puts("STOPS: no exception"); } catch(const std::exception& e) { std::printf("STOPS: %s\n",e.what()); } catch(...) { std::puts("STOPS: something else"); } std::fflush(stdout); std::abort(); });
    std::setvbuf(stdout,nullptr,_IONBF,0);                 // a test that stops itself still says why
    const auto number=[](const char* name,double otherwise) { const char* s=std::getenv(name); return s?std::atof(s):otherwise; };
    const std::unique_ptr<Game> world=Build();
    const bool before=number("CAMERA_OLD",0.)>0.,trace=number("CAMERA_TRACE",0.)>0.;
    int only=-1;
    if(const char* a=std::getenv("CAMERA_AREA")) for(int i=0;i<Areas;i++) if(!std::strcmp(a,AreaName[i])) only=i;
    if(std::getenv("CAMERA_SEED")) {
        auto all=PlayAll(*world,1,uint64_t(number("CAMERA_SEED",1.)),number("CAMERA_LONG",60.),before,1,only,trace);
        Table(all,true);
        return 0;
    }
    const double hours=number("CAMERA_HOURS",0.);
    if(hours>0.) {
        auto all=PlayAll(*world,int(hours*60.),uint64_t(number("CAMERA_FROM",1.)),60.,before,int(number("CAMERA_JOBS",5.)),only,false);
        Table(all,number("CAMERA_WORST",0.)>0.);
        if(!before) Judged(all);
        return 0;
    }
    if(std::getenv("CAMERA_FAIR")) { Fairground(*world); return 0; }
    if(std::getenv("CAMERA_POOLS")) { Pools(*world); return 0; }
    Keys(*world); Mouse(*world); Aim(*world); Drive(*world); Wider(*world); Jumps(*world); Ring(*world); Arms(*world); Rates(*world); Country(*world); Lifts(*world); Pools(*world); Tunnels(*world); LookingUp(); Fairground(*world);
    auto all=PlayAll(*world,Areas*6,1,60.,before,4,only,false);        // six minutes for every sort of place: in three a single fall off a rock said too much, and a rare fault was missed
    Table(all,false);
    Judged(all);
    std::printf("ok camera\n");
    return 0;
}
