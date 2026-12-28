// He never gets stuck: leaving a ride, the reset button, calling a ride, the map and jumping out, tried
// all over his house, the launch centre, the decks of the ship, a jetty and the whole shore. What counts
// is where he or his ride ends up: not in a wall, and with a way on from there by the game's own rules.
// V=1 prints more of the places that go wrong.
#undef NDEBUG
#include "IslandInside.h"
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
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>
using namespace island;

static bool Loud() { static const bool loud=std::getenv("V")!=nullptr; return loud; }
static const double Pi=3.14159265358979;

struct Tally { int tried=0,bad=0; };
static std::map<std::string,Tally> tallies;
static std::vector<std::string> order;
static bool Check(const char* what,bool ok,const Pose& from,const Pose& to,const char* who="")
{
    if(!tallies.count(what)) order.push_back(what);
    Tally& t=tallies[what];
    ++t.tried;
    if(ok) return true;
    if(++t.bad<=(Loud()?12:3)) std::printf("  BAD %s %s: from %.1f %.1f %.2f to %.1f %.1f %.2f\n",what,who,from.x,from.y,from.z,to.x,to.y,to.z);
    return false;
}

// Everywhere a body of this size can stand in a square, and from where it can get out to the edge.
struct Roam
{
    const Game& g; double cx,cy,half,step,radius; bool foot; int n;
    struct Node { double z; bool out=false; std::vector<int> from; };
    std::vector<Node> nodes; std::vector<std::vector<int>> at;
    double X(int i) const { return cx-half+i*step; }
    double Y(int j) const { return cy-half+j*step; }
    bool Dry(double x,double y,double z) const { return z>(foot?-50.:.3) && (foot || !g.Pool(x,y,z+.1)); }
    bool Solid(double x,double y,double z) const { return g.Obstructed(x,y,z,radius); }
    // One step with the rules of Game::Move. False when something stops him.
    bool Walk(Pose& p,double x,double y) const
    {
        const double d=std::hypot(x-p.x,y-p.y);
        const int parts=std::max(1,int(std::ceil(d/.2)));
        const double ox=p.x,oy=p.y;
        for(int k=1;k<=parts;k++) {
            const double qx=ox+(x-ox)*k/parts,qy=oy+(y-oy)*k/parts;
            const Basin* pool=foot?g.Pool(p.x,p.y,p.z+.05):nullptr;
            double f=g.Floor(qx,qy,p.z);
            if(pool) f=std::max(f,g.Floor(qx,qy,pool->level+.8));      // he climbs out over the edge
            else if(f>p.z+.55) return false;
            if(g.Hits(p,qx,qy,std::max(f,p.z),radius)) return false;
            p.x=qx; p.y=qy; p.z=f;
            if(!Dry(qx,qy,f)) return false;
        }
        return true;
    }
    Roam(const Game& game,double x,double y,double h,double s,double r,bool f):g(game),cx(x),cy(y),half(h),step(s),radius(r),foot(f),n(int(2*h/s)+1),at(size_t(n)*n)
    {
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) {
            // All floors above each other here.
            double z=90.;
            for(int k=0;k<14;k++) {
                const double top=g.Floor(X(i),Y(j),z);
                if(Dry(X(i),Y(j),top)) { at[j*n+i].push_back(int(nodes.size())); nodes.push_back({top,false,{}}); }
                if(top<=Surface(X(i),Y(j))+.01 && top>=z-.01) break;
                const double below=top-.62;
                if(below<-8. || g.Floor(X(i),Y(j),below)>=top-1.e-6) break;     // a plate two centimetres above the roof hides nothing
                z=below;
            }
        }
        std::deque<int> todo;
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) for(int a:at[j*n+i]) {
            if(i==0 || j==0 || i==n-1 || j==n-1) { nodes[a].out=true; todo.push_back(a); }
            for(int dj=-1;dj<=1;dj++) for(int di=-1;di<=1;di++) {
                if((!di && !dj) || i+di<0 || j+dj<0 || i+di>=n || j+dj>=n) continue;
                Pose p; p.x=X(i); p.y=Y(j); p.z=nodes[a].z;
                if(!Walk(p,X(i+di),Y(j+dj))) continue;
                const int b=NodeAt(i+di,j+dj,p.z);
                if(b>=0) nodes[b].from.push_back(a);
            }
        }
        while(!todo.empty()) { const int b=todo.front(); todo.pop_front(); for(int a:nodes[b].from) if(!nodes[a].out) { nodes[a].out=true; todo.push_back(a); } }
    }
    int NodeAt(int i,int j,double z) const { int best=-1; double near=.3; for(int a:at[j*n+i]) if(std::abs(nodes[a].z-z)<near) { near=std::abs(nodes[a].z-z); best=a; } return best; }
    bool Inside(double x,double y) const { return std::abs(x-cx)<half && std::abs(y-cy)<half; }
    // Can he get to the edge of the square from here?
    bool Free(const Pose& from) const
    {
        if(!Inside(from.x,from.y)) return true;
        const int i0=int((from.x-cx+half)/step),j0=int((from.y-cy+half)/step);
        for(int dj=-1;dj<=2;dj++) for(int di=-1;di<=2;di++) {
            const int i=i0+di,j=j0+dj;
            if(i<0 || j<0 || i>=n || j>=n) continue;
            Pose p=from; p.z=g.Floor(p.x,p.y,p.z+.1);
            if(!Walk(p,X(i),Y(j))) continue;
            const int b=NodeAt(i,j,p.z);
            if(b>=0 && nodes[b].out) return true;
        }
        return false;
    }
};

// The world these places stand in.
static Game World()
{
    Game g;
    g.Furnish(HouseInside); g.Furnish(ShipInside); g.Furnish(SpaceInside); g.Furnish(CastleInside); g.Furnish(VuurInside); g.Furnish(PiraatInside); g.Furnish(LoodsInside); g.Furnish(BoorInside); g.Furnish(HangarInside); g.Furnish(SpookInside); g.Furnish(BroerInside);
    // The jetty at the end of the beach path, as IslandHome.inl builds it.
    for(int i=0;i<HouseInside.nookCount;i++) if(!std::strcmp(HouseInside.nooks[i].id,"strand")) {
        const double Jx=HomeX+HouseInside.nooks[i].x,Jy=HomeY+HouseInside.nooks[i].y;
        double shore=Jx;
        while(shore<Jx+90. && Terrain(shore,Jy)>-.2) shore+=1.;
        const double from=std::min(Jx+3.,shore-4.),to=shore+26.,deck=1.15;
        Block walk{(from+to)*.5,Jy,(to-from)*.5,1.6,deck,deck-.3};
        walk.deck=true;
        g.walls.push_back(walk);
        g.stairs.push_back({from-3.4,Jy,std::max(.2,Terrain(from-3.4,Jy)),from,Jy,deck,1.6});
    }
    g.Settle();
    return g;
}
static bool OnWater(const Pose& p) { return Terrain(p.x,p.y)< -.3; }
static void Seat(Game& g,const char* id,const Pose& p)
{
    const int m=FindModel(id);
    if(m<0) std::abort();
    g.model[Garage]=m; g.present[Garage]=true; g.fleet[Garage]=p; g.form[Garage]=Kind::Walk;
    g.SetActiveForTest(Garage);
    g.blokken.Step(g,0.);      // the test lifts him from one seat into the next without a step between: for the gate of blocks in the garden that is no walk
}
static void Tap(Game& g,bool use) { Control c; c.use=use; c.reset=!use; g.Step(c,1./60.); }
static void Rest(Game& g,double seconds) { for(int i=0;i<int(seconds*30.);i++) g.Step({},1./30.); }

static bool Roofed(const Game& g,const Pose& p)
{
    for(const Block& b:g.walls) if(b.low>p.z+1. && b.Touches(p.x,p.y,1.)) return true;
    return false;
}

// A car that drove into a pool comes out on the edge of it, and so does he when he leaves it there.
static void Pools(Game& g)
{
    for(const Basin& b:g.basins) if(b.halfX>2.5) {
        Pose p; p.x=b.x; p.y=b.y; p.z=b.level-b.depth;
        Seat(g,"Aventador",p); Tap(g,false);
        Check("a car in a pool: reset puts it on the deck",!g.Pool(g.Player().x,g.Player().y,g.Player().z+.1) && std::abs(g.Player().z-b.level)<1.,p,g.Player());
        Seat(g,"Aventador",p); Tap(g,true);
        Check("a car in a pool: he steps out onto the deck",g.active==Foot && !g.Pool(g.Player().x,g.Player().y,g.Player().z+.1) && std::abs(g.Player().z-b.level)<1.,p,g.Player());
    }
}

// Every ride that waits somewhere stays there when he presses the button, and he can get out of it and back in.
static void Waiting(Game& g)
{
    for(int i=Parked;i<VehicleCount;i++) {
        const Pose b=g.fleet[i];
        g.SetActiveForTest(Vehicle(i)); Tap(g,false);
        Pose p=g.Player();
        Check("reset: a ride on a good spot stays there",Distance(p,b)<.1 || Surface(b.x,b.y)>60. ||
            (g.KindOf(Vehicle(i))==Kind::Plane && Roofed(g,b) && !Roofed(g,p) && (p.x-b.x)*std::cos(b.yaw)+(p.y-b.y)*std::sin(b.yaw)>.7*Distance(p,b)),b,p,g.Ride().id);      // an aeroplane in a hangar rolls out of the doors: there it can take off
        g.fleet[i]=b;
        g.SetActiveForTest(Vehicle(i)); Tap(g,true);
        p=g.Player();
        Check("out: beside the ride, and he can get back in",g.active==Foot && g.Nearby()!=Foot && Distance(p,b)<g.Ride(Vehicle(i)).length*.5+9.,b,p,g.Ride(Vehicle(i)).id);
        g.fleet[i]=b;
    }
}

// Wherever there is something to do, on every floor and deck: the ride he calls has its nose the right way.
static void Corners(Game& g)
{
    const auto spots=g.spots;
    for(const Spot3& s:spots) for(const char* id:{"Aventador","Schoolbus","Cessna172","Ecureuil"}) {
        Pose p; p.x=s.x; p.y=s.y; p.z=g.Floor(s.x,s.y,s.z+.3); p.yaw=s.yaw;
        g.fleet[Foot]=p; g.SetActiveForTest(Foot); g.Summon(FindModel(id));
        const Pose was=g.Player();
        double far=0.;
        Control c; c.go=1.;
        for(int k=0;k<30*4 && far<9. && g.active==Garage;k++) { g.Step(c,1./30.); far=std::max(far,Distance(was,g.Player())); }
        Check("call: full throttle takes it away",far>=9. && !g.splash,p,was,id);
        g.SetActiveForTest(Foot); g.crash.Clear(g); g.crash.Renew(g);
    }
}

// All round the island: where the land ends.
static void Shores(Game& g)
{
    int n=0;
    for(double a=0.;a<2.*Pi;a+=Pi/36.) for(double from:{0.,900.,2600.}) {
        // Outwards until the water begins.
        double r=from;
        const auto deep=[&](double at) { return Terrain(std::cos(a)*at,std::sin(a)*at); };
        while(r<4600. && deep(r)>-.4) r+=2.;
        if(r>=4600. || r<from+2.) continue;
        ++n;
        Pose wet; wet.x=std::cos(a)*(r+6.); wet.y=std::sin(a)*(r+6.); wet.z=-1.; wet.yaw=a;
        // Out of the sea.
        g.fleet[Foot]=wet; g.SetActiveForTest(Foot); g.swim=true; Tap(g,false); Rest(g,.5);
        Check("shore: reset takes a swimmer to dry land",!g.swim && g.wade<=0. && g.Player().z>.5,wet,g.Player());
        Pose dry=wet; dry.x=std::cos(a)*(r-3.); dry.y=std::sin(a)*(r-3.); dry.z=Surface(dry.x,dry.y);
        for(const Pose& at:{wet,dry}) for(const char* id:{"Aventador","Scania","Boat","Ferry","AW139","Vliegauto"}) {
            g.fleet[Foot]=at; g.SetActiveForTest(Foot); g.swim=at.z<0.;
            g.Summon(FindModel(id));
            const Pose p=g.Player();
            Rest(g,.4);
            const bool boat=g.KindOf(Garage)==Kind::Boat;
            Check("shore: a called ride floats or stands dry",!g.splash && Distance(p,g.Player())<4. && (boat?OnWater(p):p.z>.5),at,p,id);
            // The ships of the sea keep to their own course: one that comes past right before his bow goes first.
            const auto passes=[&] { for(int j=0;j<SeaCount;j++) if(const SailingRoute s=SeaTraffic(j,g.time);std::hypot(s.pose.x-g.Player().x,s.pose.y-g.Player().y)<45.) return true; return false; };
            if(boat) for(int k=0;k<60 && passes();k++) { if(!k) std::printf("  a ship passes at %.1f %.1f\n",g.Player().x,g.Player().y); Rest(g,1.); }
            Control c; c.go=1.; const Pose was=g.Player();
            if(boat) for(int k=0;k<30*3;k++) g.Step(c,1./30.);
            if(boat) Check("shore: the bow points at open water",Distance(was,g.Player())>12.,at,g.Player(),id);
            g.SetActiveForTest(Garage); g.fleet[Garage]=p; Tap(g,true);
            Check("shore: he can always get out",g.active==Foot,at,g.Player(),id);
        }
    }
    std::printf("%d places along the shore\n",n);
}

// Jumping out, and the map while he flies.
static void Above(Game& g)
{
    struct High { const char* what; double x,y; };
    const High highs[]={{"his house",HomeX,HomeY-10.},{"his garden",HomeX-40.,HomeY+30.},{"the ship",LinerX,LinerY-20.},{"the launch tower",RocketX,RocketY-41.},
                        {"the assembly hall",RocketX-15.,RocketY-198.},{"the bay",-404.,700.},{"the open sea",0.,4400.},{"the summit",SummitX-40.,SummitY}};
    for(const High& h:highs) for(const char* id:{"Plane","Ecureuil","Vliegauto","Boeing747"}) {
        Pose p; p.x=h.x; p.y=h.y; p.z=std::max(0.,Surface(h.x,h.y))+200.; p.speed=30.;
        Seat(g,id,p);
        g.form[Garage]=g.Shifter()?Kind::Heli:Kind::Walk; g.airborne=true;
        Tap(g,true);
        const Pose q=g.fleet[Garage];
        Check("jump: he floats",g.active==Foot && g.skydive,p,g.Player(),id);
        Check("jump: the ride waits in the open",(g.KindOf(Garage)==Kind::Boat?OnWater(q) && q.z<.5:q.z>1. && !g.Obstructed(q.x,q.y,q.z+.2,1.)) && !Roofed(g,q),p,q,h.what);
        // The same spot on the map, in the air: well above whatever stands there.
        Seat(g,id,p); g.form[Garage]=g.Shifter()?Kind::Heli:Kind::Walk; g.airborne=true;
        g.Teleport(h.x,h.y,.4);
        double top=0.;
        for(const Block& b:g.walls) if(b.Touches(h.x,h.y,8.)) top=std::max(top,b.top);
        Check("map: flying stays above the roofs",g.airborne && g.Player().z>top+20.,p,g.Player(),id);
        // The reset button up there puts it on its wheels, in the open.
        Seat(g,id,p); g.form[Garage]=g.Shifter()?Kind::Heli:Kind::Walk; g.airborne=true;
        Tap(g,false);
        Check("reset: from the air into the open",!g.airborne && !Roofed(g,g.Player()),p,g.Player(),id);
    }
}

// A yard with a wall all round it: no door, no gap. The button gets him and his ride out.
static void Boxed()
{
    for(double half:{2.4,4.,9.}) {
        Game g;
        const double x=at::PX(-1200.),y=at::PY(-6.);
        for(double s:{-1.,1.}) {
            g.walls.push_back({x+s*(half+.3),y,.3,half+.6,Ground+5.});
            g.walls.push_back({x,y+s*(half+.3),half+.6,.3,Ground+5.});
        }
        const auto outside=[&](const Pose& p) { return std::abs(p.x-x)>half+.5 || std::abs(p.y-y)>half+.5; };
        Pose p; p.x=x; p.y=y;
        Seat(g,"Rio",p); Tap(g,true);
        Check("walled in: he gets out on the other side",g.active==Foot && outside(g.Player()),p,g.Player());
        Seat(g,"Rio",p); Tap(g,false);
        Check("walled in: reset takes the car out",outside(g.Player()),p,g.Player());
        g.fleet[Foot]=p; g.SetActiveForTest(Foot); g.Summon(FindModel("Schoolbus"));
        Check("walled in: a called bus comes outside",outside(g.Player()),p,g.Player());
        g.fleet[Foot]=p; g.SetActiveForTest(Foot); g.Summon(FindModel("Ecureuil"));
        if(half>8.) Check("walled in: a helicopter may stand there",!outside(g.Player()),p,g.Player());
    }
}

int main()
{
    Game g=World();
    struct Plot { const char* name; double x,y,half; };
    const Plot plots[]={{"house",HomeX,HomeY,72.},{"launch",RocketX-15.,RocketY-198.,60.}};
    bool turn=false;
    for(const Plot& plot:plots) {
        const Roam feet(g,plot.x,plot.y,plot.half,.6,.28,true),wheels(g,plot.x,plot.y,plot.half,1.2,1.15,false);
        int walk=0,drive=0,shut=0,held=0;
        for(const auto& a:feet.nodes) { walk+=a.out; held+=!a.out; }
        for(const auto& a:wheels.nodes) { drive+=a.out; shut+=!a.out; }
        std::printf("%s: %d places on foot lead out, %d do not; %d for a car, %d do not\n",plot.name,walk,held,drive,shut);
        for(double x=plot.x-plot.half+4.;x<plot.x+plot.half-4.;x+=6.3) for(double y=plot.y-plot.half+4.;y<plot.y+plot.half-4.;y+=6.3) for(double up:{0.,5.,9.8}) {
            const double z=g.Floor(x,y,(plot.half==72.?HomeZ:Ground)+up+.1);
            if(z<.4 || (up>0. && z<Ground+up)) continue;
            Pose at; at.x=x; at.y=y; at.z=z;
            {
                const double yaw=(turn=!turn)?.3:Pi*.5;
                at.yaw=yaw;
                // The reset button in a ride, wherever it got itself into.
                for(const char* id:{"Aventador","Schoolbus","MonsterTruck"}) {
                    Seat(g,id,at); Tap(g,false); Rest(g,.3);
                    const Pose& p=g.Player();
                    Check("reset: the ride can drive away",wheels.Free(p),at,p,id);
                }
                Seat(g,"Chopper",at); Tap(g,false);
                { const Pose p=g.Player(); bool roof=false; for(const Block& b:g.walls) roof|=b.low>p.z+1. && b.Touches(p.x,p.y,1.); Check("reset: open sky above the helicopter",!roof,at,p); }
                // Getting out.
                if(!g.Obstructed(x,y,z,1.2)) for(const char* id:{"Aventador","Schoolbus"}) {
                    Seat(g,id,at); Tap(g,true);
                    if(!Check("out: he gets out at all",g.active==Foot,at,g.Player(),id)) continue;
                    const Pose p=g.Player();
                    Check("out: not into a wall",!g.Obstructed(p.x,p.y,p.z,.28),at,p,id);
                    Check("out: he can walk away",feet.Free(p) || !wheels.Free(at),at,p,id);
                    Pose q=at; bool through=false;
                    const int parts=int(std::hypot(p.x-at.x,p.y-at.y)/.15)+1;
                    for(int k=1;k<=parts;k++) { const double X=at.x+(p.x-at.x)*k/parts,Y=at.y+(p.y-at.y)*k/parts; if(g.Hits(q,X,Y,std::max(q.z,p.z)+.02,.05,false,false)) through=true; q.x=X; q.y=Y; }
                    Check("out: not through a wall",!through,at,p,id);
                }
                // Calling a ride from where he stands.
                if(!g.Obstructed(x,y,z,.28)) for(const char* id:{"Aventador","Schoolbus","Boeing747","Ecureuil","Ferry"}) {
                    g.fleet[Foot]=at; g.SetActiveForTest(Foot);
                    g.Summon(FindModel(id));
                    const Pose p=g.Player();
                    if(g.Sailing()) { Check("call: the boat floats",OnWater(p) && !g.Obstructed(p.x,p.y,.13,2.5),at,p,id); }
                    else if(g.Hovering()) { bool roof=false; for(const Block& b:g.walls) roof|=b.low>p.z+1. && b.Touches(p.x,p.y,1.); Check("call: open sky above the helicopter",!roof,at,p,id); }
                    else Check("call: the ride can drive away",wheels.Free(p),at,p,id);
                }
                // Straight here from the map.
                g.fleet[Foot]=at; g.SetActiveForTest(Foot); g.Teleport(x,y,yaw);
                Check("map: on foot he can walk away",feet.Free(g.Player()) && !g.Obstructed(g.Player().x,g.Player().y,g.Player().z,.28),at,g.Player());
                Seat(g,"Aventador",at); g.Teleport(x,y,yaw);
                Check("map: the car can drive away",wheels.Free(g.Player()),at,g.Player());
            }
        }
    }
    // The reset button in the water: pools and the sea.
    for(const Basin& b:g.basins) if(b.depth>1.) for(double fx:{-.7,0.,.7}) for(double fy:{-.7,0.,.7}) {
        Pose p; p.x=b.x+fx*b.halfX; p.y=b.y+fy*b.halfY; p.z=b.level-1.; 
        g.fleet[Foot]=p; g.SetActiveForTest(Foot); g.swim=true; g.tide=b.level;
        Tap(g,false); Rest(g,1.);
        Check("reset in a pool: out of the water, on the same deck",!g.swim && std::abs(g.Player().z-b.level)<1.,p,g.Player());
    }
    Pools(g);
    Waiting(g);
    Corners(g);
    Shores(g);
    Above(g);
    Boxed();
    int bad=0;
    for(const auto& w:order) { std::printf("%-55s %6d tried %6d bad\n",w.c_str(),tallies[w].tried,tallies[w].bad); bad+=tallies[w].bad; }
    std::puts(bad?"STUCK SOMEWHERE":"ESCAPE PASS");
    return bad?1:0;
}
