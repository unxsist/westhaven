// The wheel (Source/Eiland/IslandHulp.h): what a tap is and what holding is, the light hand and when it lets go, the old setting, and nobody stays stuck.
//   Hulp            all of it
//   Hulp stuur|hand|oud|vrij|vijf     one part
#include "IslandGrounding.h"
#include "IslandInside.h"
#include "IslandOutline.h"
#include "IslandHouse.inl"
#include "IslandAtlas.h"
#include "IslandDieren.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace island;
namespace
{
constexpr double dt=1./60.,Degree=3.14159265358979/180.;
int bad=0;
void Is(bool good,const std::string& what,double was) { if(!good) { ++bad; std::printf("FAIL %s: %.3f\n",what.c_str(),was); } }
int Id(const char* id) { for(int i=0;i<ModelCount();i++) if(!std::strcmp(ModelAt(i).id,id)) return i; Is(false,std::string("no ride ")+id,0.); return 0; }
std::shared_ptr<const handje::Ways> ways;
enum How { Oud, Groot, Hand };
void Seat(Game& g,int model,double x,double y,double z,double yaw,How how)
{
    const Vehicle v=ModelAt(model).kind==Kind::Boat?Launch:Garage; g.present.fill(false); g.model[v]=model; g.present[v]=true; g.form[v]=ModelAt(model).kind;
    Pose& p=g.fleet[v]; p={}; p.x=x; p.y=y; p.yaw=yaw; p.z=v==Launch?Afloat:g.Floor(x,y,z+1.5); g.SetActiveForTest(v);
    g.wens.oud=how==Oud; g.wens.hulp=how==Hand?speler::Gewoon:speler::Groot; g.stuurhand.ways=ways;
}
void Keys(Control& c,double steer) { c.steer=steer; c.by=steer!=0.?handje::Keys:handje::Number; }
// On the long flat runway: a second of driving, and then his fingers.
struct Drive { double aside=0.,turn=0.,rate=0.,round=9.; };
Drive Tap(int m,double kmh,double lang,How how,double after=1.)
{
    Game g; Seat(g,m,at::VX(-250.),at::VY(0.),Ground,0.,how); const Model& M=ModelAt(m); const double v=std::min(kmh/3.6,.95*M.drive.top); Control c; c.go=v/M.drive.top; g.fleet[Garage].speed=v;
    const auto keep=[&] { Pose& p=g.fleet[Garage]; if(p.x>at::VX(200.)) p.x-=400.; if(p.x<at::VX(-300.)) p.x+=400.; };
    for(int i=0;i<60;i++) { g.Step(c,dt); keep(); } g.fleet[Garage].y=at::VY(0.); g.fleet[Garage].yaw=0.; Drive d;
    for(int i=0;i<int(after*60.);i++) { Keys(c,i*dt<lang?1.:0.); const double was=g.Player().yaw; g.Step(c,dt); keep(); d.rate=Wrap(g.Player().yaw-was)/dt; if(d.round>8. && std::abs(g.Player().yaw)>90.*Degree) d.round=(i+1)*dt; }
    d.aside=g.Player().y-at::VY(0.); d.turn=g.Player().yaw/Degree; return d;
}
void Stuur()
{
    for(const char* id:{"Sport","Rio","Mini","MonsterTruck","Rally","Kart","Crossmotor","Quad","Bus","Scania","Tractor","Buggy"}) {
        const int m=Id(id); const double top=ModelAt(m).drive.top*3.6;
        for(double kmh:{50.,100.,150.}) if(kmh<top) {
            const std::string at=std::string(id)+" at "+std::to_string(int(kmh)); const Drive o=Tap(m,kmh,.15,Oud),n=Tap(m,kmh,.15,Groot),o3=Tap(m,kmh,.3,Oud),n3=Tap(m,kmh,.3,Groot),far=Tap(m,kmh,3.,Oud,3.),now=Tap(m,kmh,3.,Groot,3.);
            Is(n.aside>.15 && n.aside<.5*o.aside+.15,at+": a tap is no small correction (m)",n.aside); Is(n.turn<4.5,at+": a tap turns him away (degrees)",n.turn);
            Is(n3.aside>1.25*n.aside,at+": holding is no more than a tap (m)",n3.aside); Is(n3.aside<.75*o3.aside,at+": a third of a second is a swerve (m)",n3.aside);
            Is(now.round<far.round+.62 && (far.round>8. || now.round<8.),at+": a bend takes too long (s)",now.round); Is(std::abs(now.rate)>.96*std::abs(far.rate),at+": the whole wheel is less than it was (rad/s)",now.rate);
        }
        // At walking pace he turns as he always did.
        const Drive o=Tap(m,12.,.5,Oud),n=Tap(m,12.,.5,Groot); Is(std::abs(n.turn-o.turn)<.12*o.turn+.5,std::string(id)+" at walking pace (degrees)",n.turn-o.turn);
    }
    // On the back of an animal as well: a tap is a step aside, and it still comes round.
    {
        const auto rides=[&](bool old,double lang,double for_,bool& on) {
            Game g; Seat(g,Id("Rio"),at::VX(-250.),at::VY(60.),Ground,0.,old?Oud:Groot); g.SetActiveForTest(Foot); Pose& he=g.fleet[Foot]; he.x=at::VX(-250.); he.y=at::VY(-1.6); he.z=Ground; he.yaw=1.57; Dieren& d=g.dieren; d.kent|=1u<<Dieren::Paard; d.PutForTest(Dieren::Paard,at::VX(-250.),at::VY(0.),0.,g);
            for(int i=0;i<20;i++) g.Step({},dt); for(int again=0;again<6 && !d.Busy();again++) { Control c; c.use=true; g.Step(c,dt); for(int i=0;i<20;i++) g.Step({},dt); } for(int i=0;i<400 && d.Busy() && !d.Rides();i++) g.Step({},dt);
            on=d.Rides(); if(!on) return 0.; Control c; c.go=1.; for(int i=0;i<90;i++) g.Step(c,dt); const double was=d.Onder().yaw; for(int i=0;i<int(for_*60.);i++) { Keys(c,i*dt<lang?1.:0.); g.Step(c,dt); } return std::abs(Wrap(d.Onder().yaw-was))/Degree;
        };
        bool on=false; const double o=rides(true,.15,1.,on); Is(on,"nobody gets on the horse",0.); const double n=rides(false,.15,1.,on),o2=rides(true,.9,.9,on),n2=rides(false,.9,.9,on); std::printf("on a horse: a tap turns it %.1f degrees (it was %.1f), nine tenths of a second %.0f (%.0f)\n",n,o,n2,o2);
        Is(n>.3 && n<.75*o,"a tap on a horse (degrees)",n); Is(n2>.6*o2,"a horse comes round too slowly (degrees)",n2);
    }
    // With the handbrake everything is there at once, and from one bend into the other it is as well.
    handje::Fingers f; f.Step(1.,handje::Keys,20.,5.4,40.,true,dt); Is(f.push>19.9,"with the handbrake he waits for the wheel",f.push);
    f={}; for(int i=0;i<60;i++) f.Step(1.,handje::Keys,20.,5.4,40.,false,dt); const double most=f.push; f.Step(0.,handje::Number,20.,5.4,40.,false,dt); Is(f.push==0.,"let go and it does not come back",f.push); f.Step(-1.,handje::Keys,20.,5.4,40.,false,dt); Is(most>19. && f.push<-.7*most,"coming back out of a bend is slow",f.push);
}

// ---- The light hand. On real roads of the island, without anything beside them.
struct Along { double x,y,z,yaw,half; };
std::vector<Along> Straights(const Atlas& atlas,double turnsLess)
{
    std::vector<Along> out;
    for(const Street& road:atlas.Roads()) for(size_t i=0;i+1<road.line.size();i+=9) {
        const auto &a=road.line[i],&b=road.line[i+1]; if(std::hypot(b.x-a.x,b.y-a.y)<.5) continue;
        const double yaw=std::atan2(b.y-a.y,b.x-a.x); handje::Ways::Spot q; double x=a.x,y=a.y,z=a.z,most=0.; bool on=true; double way=yaw;
        for(int k=0;k<40 && on;k++) { on=ways->Find(x,y,z,way,0.,-1,q); if(!on) break; most=std::max(most,std::abs(Wrap(q.yaw-yaw))); way=q.yaw; x+=3.*std::cos(way); y+=3.*std::sin(way); z=Surface(x,y); }
        if(on && most<turnsLess && std::abs(Surface(a.x,a.y)-a.z)<.4) out.push_back({a.x,a.y,a.z,yaw,road.width*.5});
    }
    return out;
}
void Licht(const Atlas& atlas)
{
    const std::vector<Along> roads=Straights(atlas,.10); Is(roads.size()>20,"too few straight roads to test on",double(roads.size())); const int m=Id("Rio"); const double v=22.;
    int tried=0,straight=0,left=0,held=0,could=0,gone=0; double late=0.,slower=0.,worst=0.;
    for(size_t r=0;r<roads.size() && tried<40;r+=std::max<size_t>(1,roads.size()/40)) {
        const Along& a=roads[r]; ++tried;
        const auto start=[&](Game& g,How how) { Seat(g,m,a.x,a.y,a.z,a.yaw,how); g.fleet[Garage].speed=v; };
        const auto aside=[&](const Game& g) { const Pose& p=g.Player(); return (p.y-a.y)*std::cos(a.yaw)-(p.x-a.x)*std::sin(a.yaw); };
        Control c; c.go=v/ModelAt(m).drive.top;
        // A tap, and then nothing: with the hand he comes out along the road, without it he goes on aslant.
        { Game g,n; start(g,Hand); start(n,Groot); for(int i=0;i<108;i++) { Keys(c,i>=20 && i<31?1.:0.); g.Step(c,dt); n.Step(c,dt); }
          const auto askew=[&](const Game& w) { const Pose& p=w.Player(); handje::Ways::Spot q; return ways->Find(p.x,p.y,p.z,p.yaw,0.,-1,q)?std::abs(q.off):9.; };      // against the road as it runs there
          const double with=askew(g),without=askew(n); straight+=with<std::max(.02,.6*without); worst=std::max(worst,with); slower=std::max(slower,n.Player().speed-g.Player().speed); }
        // The moment he steers, it lets go: whatever it was doing is gone in a tenth of a second.
        { Game g; start(g,Hand); g.fleet[Garage].yaw=Wrap(a.yaw+.12); Keys(c,0.); for(int i=0;i<24;i++) g.Step(c,dt); held+=std::abs(g.stuurhand.pull)>.3; Keys(c,1.); double t=0.; for(int i=0;i<30;i++) { g.Step(c,dt); if(std::abs(g.stuurhand.pull)>.05) t=(i+1)*dt; } late=std::max(late,t); }
        // He wants off the road: two thirds of a second to one side, and he is off it, just as without the hand.
        { Game g,n; start(g,Hand); start(n,Groot); double out=0.,none=0.; for(int i=0;i<200;i++) { Keys(c,i>=10 && i<50?1.:0.); g.Step(c,dt); n.Step(c,dt); if(out==0. && aside(g)>a.half+2.) out=i*dt; if(none==0. && aside(n)>a.half+2.) none=i*dt; } could+=none>0.; { Game h; start(h,Hand); double off=0.; for(int i=0;i<200;i++) { Keys(c,i>=10 && i<70?1.:0.); h.Step(c,dt); if(off==0. && aside(h)>a.half+2.) off=i*dt; } gone+=none>0. && off>0. && off<none+.1; }      // and a whole second: always
          left+=none>0. && out>0. && out<none+.25; if(none>0. && (out==0. || out>none+.25)) std::printf("  road %d (%.0f %.0f, half %.1f): out %.2f, without the hand %.2f\n",tried,a.x,a.y,a.half,out,none); }
    }
    std::printf("light hand on %d roads: straight again after a tap on %d (at worst %.3f), off the road when he wants on %d of %d, holds on %d, lets go in %.3f s, costs %.2f m/s\n",tried,straight,worst,left,could,held,late,slower);
    Is(straight>=tried*.9,"a tap is not damped",straight); Is(could>tried*.6 && left>=could*.85,"he cannot leave the road",left); Is(gone==could,"holding on does not bring him off the road",gone); Is(held>=tried*.7,"nothing held him that could let go",held); Is(late<=.1,"it holds on while he steers (s)",late); Is(slower<.3,"it brakes (m/s)",slower);
    // Off the road, in the air, on his way to a jump, and when he asked for nothing: not a bit.
    const auto pulls=[&](Game& g,int steps) { Control c; c.go=.5; double most=0.; for(int i=0;i<steps;i++) { g.Step(c,dt); most=std::max(most,std::abs(g.stuurhand.pull)); } return most; };
    double fx=0.,fy=0.; for(double x=-2000.;x<2000. && fx==0.;x+=60.) for(double y=-1500.;y<1500.;y+=60.) {      // a field with no road anywhere near
        bool bare=true; handje::Ways::Spot q; for(double d=-20.;d<70. && bare;d+=5.) for(double b=-25.;b<26. && bare;b+=5.) { const double z=Surface(x+d,y+b); bare=z>.6 && std::abs(z-Surface(x,y))<1.5; for(double turn:{0.,1.57}) bare=bare && !ways->Find(x+d,y+b,z,turn,0.,-1,q); }
        if(bare) { fx=x; fy=y; break; }
    }
    Is(fx!=0.,"no field without a road",0.);
    { Game g; Seat(g,m,fx,fy,Surface(fx,fy),.1,Hand); g.fleet[Garage].speed=20.; const double q=pulls(g,120); Is(q==0.,"it steers where there is no road",q); }
    if(!roads.empty()) {
        const Along& a=roads[roads.size()/2]; const double cy=std::cos(a.yaw),sy=std::sin(a.yaw);
        { Game g; Seat(g,m,a.x,a.y,a.z,a.yaw+.1,Hand); g.fleet[Garage].speed=20.; g.fleet[Garage].z+=3.; g.fleet[Garage].vz=6.; g.airborne=true; double most=0.; Control c; c.go=.5; for(int i=0;i<60 && g.airborne;i++) { g.Step(c,dt); if(g.airborne) most=std::max(most,std::abs(g.stuurhand.pull)); } Is(most==0.,"it steers in the air",most); }
        { Game g; g.pickups.clear(); Pickup star; star.x=a.x+30.*cy+30.*.16*-sy; star.y=a.y+30.*sy+30.*.16*cy; star.z=a.z+1.; g.pickups.push_back(star); Seat(g,m,a.x,a.y,a.z,a.yaw+.16,Hand); g.fleet[Garage].speed=16.; const double q=pulls(g,45); Is(q<1.e-9,"it steers him away from a star",q); }
        for(How how:{Groot,Oud}) { Game g; Seat(g,m,a.x,a.y,a.z,a.yaw+.1,how); g.fleet[Garage].speed=20.; const double q=pulls(g,60); Is(q==0.,"it steers while it is off",q); }
    }
    // A boat on its way to graze the shore, hands off: with the hand it passes most of those. Straight at the beach it may go, and with the wheel over it goes where he wants.
    const int boat=Id("Boat"); int graze=0,bare=0,kept=0,straightOn=0,ashore=0,freely=0;
    for(uint32_t dice=7,n=0;n<14000 && graze<60;n++) {
        const auto die=[&] { dice=dice*1664525u+1013904223u; return double(dice>>8)/16777216.; }; const double x=-2400.+4800.*die(),y=-2400.+4800.*die(),yaw=6.2831853*die(),cy=std::cos(yaw),sy=std::sin(yaw);
        if(Terrain(x,y)>-2.5) continue;
        const auto shore=[&](double turn) { const double a=std::cos(yaw+turn),b=std::sin(yaw+turn); for(double d=0.;d<75.;d+=2.) if(Terrain(x+a*d,y+b*d)>-1.) return d; return 99.; };
        const double ahead=shore(0.),left_=shore(-.3),right=shore(.3); if(ahead<34. || ahead>62.) continue;
        const bool side=std::max(left_,right)>90. && std::min(left_,right)<ahead,front=left_<80. && right<80.; if(!side && (!front || straightOn>=20)) continue;
        const auto sails=[&](How how,double steer) { Game g; Seat(g,boat,x,y,0.,yaw,how); g.fleet[Launch].speed=13.; Control c; c.go=.6; Keys(c,steer); for(int i=0;i<330;i++) { g.Step(c,dt); const Pose& p=g.Player(); if(Terrain(p.x+3.*std::cos(p.yaw),p.y+3.*std::sin(p.yaw))>-.7) return true; } return false; };
        if(side) { const bool n0=sails(Groot,0.),h0=sails(Hand,0.); ++graze; bare+=n0; kept+=h0; } else { ++straightOn; ashore+=sails(Hand,0.); }
        { Game g,q; Seat(g,boat,x,y,0.,yaw,Hand); Seat(q,boat,x,y,0.,yaw,Groot); g.fleet[Launch].speed=q.fleet[Launch].speed=13.; Control c; c.go=.6; Keys(c,1.); for(int i=0;i<40;i++) { g.Step(c,dt); q.Step(c,dt); } freely+=std::abs(Wrap(g.Player().yaw-q.Player().yaw))<.02; }
    }
    std::printf("boats that would graze the shore: %d, without the hand %d did, with it %d; straight at it %d of %d go ashore; %d of %d go where he steers\n",graze,bare,kept,ashore,straightOn,freely,graze+straightOn);
    Is(graze>25 && bare>graze*.5,"too few shores to graze",bare); Is(kept<=bare*.4,"it grazes the shore",kept); Is(freely==graze+straightOn,"a boat does not go where he steers",freely); Is(ashore>=straightOn*.7,"he cannot get to the beach",ashore);
}
// ---- The old setting: whatever his hands are and whatever help is on, step for step what a ride without all of this does.
void Vroeger(const Atlas& atlas)
{
    static const char* rides[]={"Sport","Rio","Bus","MonsterTruck","Kart","Quad","Scania","Tractor","Crossmotor","RedBullF1","Boat","Yacht"}; int same=0,all=0;
    for(int k=0;k<36;k++) {
        const int m=Id(rides[k%12]); Game g,n; const bool boat=ModelAt(m).kind==Kind::Boat; const Street& road=atlas.Roads()[size_t(k*7)%atlas.Roads().size()]; const auto& q=road.line[road.line.size()/2];
        Seat(g,m,boat?-900.:q.x,boat?-1500.:q.y,q.z,k*.7,Oud); g.wens.hulp=speler::Gewoon; Seat(n,m,boat?-900.:q.x,boat?-1500.:q.y,q.z,k*.7,Oud); n.wens.hulp=speler::Groot; n.stuurhand.ways=nullptr;
        bool equal=true; Control c; uint32_t dice=uint32_t(k*7919+13);
        for(int i=0;i<900 && equal;i++) {
            if(i%23==0) { dice=dice*1664525u+1013904223u; c.steer=(dice>>8)%3==0?0.:(dice>>12)%2?1.:-1.; c.go=(dice>>16)%5?1.:0.; c.brake=c.go==0.?1.:0.; c.up=(dice>>20)%9==0?-1.:0.; }
            c.by=c.steer!=0.?handje::Keys:handje::Number; g.Step(c,dt); Control d=c; d.by=handje::Number; n.Step(d,dt);
            const Pose &a=g.Player(),&b=n.Player(); equal=a.x==b.x && a.y==b.y && a.z==b.z && a.yaw==b.yaw && a.speed==b.speed && g.stuurhand.vrij.came==0;
        }
        ++all; same+=equal;
    }
    std::printf("the old setting: %d of %d rides step for step the same\n",same,all); Is(same==all,"the old setting feels the help",same);
}
// ---- Nobody stays stuck. In the whole world, as it was dumped: against walls and posts with nothing but the gas, or the brake.
void Load(Game& g,const char* file)
{
    std::ifstream in(file); Is(bool(in),std::string("no ")+file,0.); const int first=int(g.walls.size()); std::string line;
    while(std::getline(in,line)) {
        std::istringstream w(line); char sort=0; w>>sort;
        if(sort=='W') { Block b{}; int deck=0; w>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;w>>turn) b.turn=turn; if(int firm=0;w>>firm) { b.firm=firm!=0; b.stays=firm==2; b.goes=firm==3; } if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; g.walls.push_back(b); }
        else if(sort=='S') { Stair t{}; w>>t.x0>>t.y0>>t.z0>>t.x1>>t.y1>>t.z1>>t.half; g.stairs.push_back(t); }
        else if(sort=='F') { int kind=0,wall=-1; double x,y,z,high,wide,hx,hy; w>>kind>>x>>y>>z>>high>>wide>>hx>>hy>>wall; const int id=g.crash.AddFrail(Brittle(kind),x,y,z,high,wide,hx,hy,wall<0?-1:first+wall); if(double core,cx,cy; w>>core>>cx>>cy) g.crash.Core(id,core,cx,cy); }
    }
}
struct Dice { uint64_t s; explicit Dice(uint64_t k):s(k*0x9E3779B97F4A7C15ull+0x1234567ull) { for(int i=0;i<4;i++) Next(); } uint64_t Next() { s^=s<<13; s^=s>>7; s^=s<<17; return s*0x2545F4914F6CDD1Dull; } double R() { return double(Next()>>11)/9007199254740992.; } double R(double a,double b) { return a+(b-a)*R(); } int N(int n) { return int(R()*n); } bool Chance(double p) { return R()<p; } };
// The five he gets into: his nose in a corner, on top of a stone, hooked into another ride, on its side against a wall, and a boat on the beach.
double Out(const char* id,int sort,bool old,int turn,bool back)
{
    Game g; const int m=Id(id); const double x=at::VX(-250.),y=at::VY(0.),half=.5*ModelAt(m).length,wide=.5*ModelAt(m).width; const auto wall=[&](double at,double beside,double hx,double hy,double top) { Block b{}; b.x=x+at; b.y=y+beside; b.halfX=hx; b.halfY=hy; b.top=Ground+top; b.low=-1.e9; b.firm=b.stays=true; g.walls.push_back(b); };
    double yaw=turn*.35,z=Ground;
    if(sort==0) { wall(half+1.6,0.,.5,9.,4.); wall(0.,wide+1.3,half+2.,.5,4.); }
    if(sort==1) { wall(0.,0.,.55,.5,.75); z=Ground+.8; }
    if(sort==3) wall(0.,wide+1.,9.,.5,4.);
    if(sort==4) { double best=1e9; for(double a=0.;a<6.28;a+=.02) for(double r=1500.;r<3400.;r+=3.) { const double h=Terrain(r*std::cos(a),r*std::sin(a)); if(std::abs(h+.2)<best && Terrain((r+40.)*std::cos(a),(r+40.)*std::sin(a))<-2.) { best=std::abs(h+.2); yaw=a+3.14159265+turn*.5; g.fleet[Launch].x=r*std::cos(a); g.fleet[Launch].y=r*std::sin(a); } } const Pose at=g.fleet[Launch]; g.Settle(); Seat(g,m,at.x,at.y,0.,yaw,old?Oud:Hand); }
    else { g.Settle(); Seat(g,m,x,y,z,yaw,old?Oud:Hand); g.fleet[Garage].z=z; }
    if(sort==2) { const Vehicle v=Rio; g.model[v]=Id("Rio"); g.present[v]=true; g.form[v]=Kind::Car; Pose& q=g.fleet[v]; q={}; q.x=x+half+1.2; q.y=y+.9; q.z=Ground; q.yaw=.9; }
    if(sort==3) { Pose& p=g.fleet[Garage]; p.bank=1.45; p.y=y+.2; p.z=Ground+.3; g.airborne=true; }
    const Pose from=g.Player(); Control c; (back?c.brake:c.go)=1.; for(int i=0;i<60*12;i++) { g.Step(c,dt); const Pose& p=g.Player(); if(std::hypot(p.x-from.x,p.y-from.y)>(sort==4?6.:2.+.0*half) && std::abs(p.speed)>.8 && std::abs(p.bank)<.5) return i*dt; } return 99.;
}
void Vijf()
{
    static const char* what[]={"nose in a corner","on top of a stone","hooked into another ride","on its side against a wall","a boat on the beach"};
    for(int sort=0;sort<5;sort++) {
        double worst=0.,was=0.; int late=0,lateWas=0,all=0; std::string which;
        for(const char* id:sort==4?std::vector<const char*>{"Boat","Yacht"}:std::vector<const char*>{"Sport","Rio","Bus","MonsterTruck","Kart","Quad","Scania"}) for(int turn=-1;turn<2;turn++) for(int back=0;back<2;back++) {
            const double n=Out(id,sort,false,turn,back),o=Out(id,sort,true,turn,back); ++all; if(n>worst) { worst=n; which=std::string(id)+(back?" back":" on")+" "+std::to_string(turn); } was=std::max(was,o); late+=n>3.; lateWas+=o>3.;
            if(n>4.) std::printf("  %s: %s %s turned %d: %.1f s (it was %.1f)\n",what[sort],id,back?"backwards":"forwards",turn,n,o);
        }
        std::printf("%s: at worst away after %.1f s (%s; it was %.1f), later than 3 s %d of %d (it was %d)\n",what[sort],worst,which.c_str(),was,late,all,lateWas); Is(worst<6.,std::string("stuck: ")+what[sort],worst);
    }
}
void Vrij(const Atlas& atlas)
{
    // Off he goes from standstill on an open road, uphill and with something heavy: nothing helps him, for he is not stuck.
    for(const char* id:{"Scania","Tractor","Bus","Rio","Kart"}) { Game g; Seat(g,Id(id),at::VX(-250.),at::VY(0.),Ground,0.,Hand); Control c; c.go=1.; for(int i=0;i<150;i++) g.Step(c,dt); Is(g.stuurhand.vrij.came==0 && g.stuurhand.vrij.lifted==0,std::string(id)+" is helped while it just drives off",g.stuurhand.vrij.came); }
    auto world=std::make_unique<Game>(); world->Furnish(HouseInside); Load(*world,"Tests/World.txt"); world->Settle();
    std::vector<Waypoint> roads; for(const Street& r:atlas.Roads()) for(size_t i=0;i<r.line.size();i+=6) roads.push_back({r.line[i].x,r.line[i].y,r.line[i].z});
    static const char* rides[]={"Sport","Rio","Bus","MonsterTruck","Kart","Quad","Scania","Tractor","Raptor","Crossmotor"}; int all=0,late=0,never=0; double sum=0.;
    for(uint64_t seed=1;seed<=150;seed++) {
        Dice d(seed); const int m=Id(rides[d.N(10)]); Game g(*world);
        for(int tries=0;tries<300;tries++) {
            const Waypoint q=roads[size_t(d.N(int(roads.size())))]; const double far=d.R(0.,34.),a=d.R(-3.14,3.14),x=q.x+far*std::cos(a),y=q.y+far*std::sin(a),z=g.Floor(x,y,q.z+1.5);
            if(std::abs(z-q.z)>4. || Surface(x,y)<.6 || g.Obstructed(x,y,z,2.6) || g.crash.Post(Pose{x,y+99.,z},x,y,z,2.6)) continue;
            const double yaw=d.R(-3.14,3.14); double hit=0.; for(double r=3.;r<22. && hit==0.;r+=.5) { const double px=x+r*std::cos(yaw),py=y+r*std::sin(yaw); if(std::abs(g.Floor(px,py,z+1.)-z)>1.2) break; if(g.Obstructed(px,py,z+.1,.6)) hit=r; }
            if(hit<5.) continue;
            const bool back=d.Chance(.3); Seat(g,m,x,y,z,back?Wrap(yaw+3.14159265):yaw,Hand); if(Buried(g,Garage,g.Player())>.02) continue;
            Control c; (back?c.brake:c.go)=1.; Pose at=g.Player(); double stop=-1.,gone=-1.;
            for(int i=0;i<60*14 && gone<0.;i++) { g.Step(c,dt); const Pose& p=g.Player(); if(g.active!=Garage) break; if(stop<0.) { if(i>20 && std::hypot(p.x-at.x,p.y-at.y)<.9*dt) stop=i*dt; at=p; if(i>300) break; } else if(std::hypot(p.x-at.x,p.y-at.y)>2.) gone=i*dt-stop; else if(i*dt>stop+8.) gone=9.; }
            if(stop>=0. && gone>=0.) { ++all; sum+=gone; late+=gone>3.; never+=gone>8.; if(gone>4.) std::printf("  seed %d %s %.1f s at %.1f %.1f %.1f\n",int(seed),ModelAt(m).id,gone,at.x,at.y,at.z); }
            break;
        }
    }
    std::printf("against %d walls: free and two metres on after %.2f s, later than 3 s %d times, never %d\n",all,sum/std::max(1,all),late,never);
    Is(all>70,"too few walls",all); Is(sum<1.75*all,"free too late (s)",sum/std::max(1,all)); Is(late<=all*.09,"too often later than three seconds",late); Is(never<=1,"stuck for good",never);
}
}
int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0); const std::string part=argc>1?argv[1]:""; const Atlas atlas; ways=std::make_shared<handje::Ways>(atlas);
    if(part.empty() || part=="stuur") Stuur();
    if(part.empty() || part=="hand") Licht(atlas);
    if(part.empty() || part=="oud") Vroeger(atlas);
    if(part.empty() || part=="vrij") Vrij(atlas);
    if(part.empty() || part=="vijf") Vijf();
    std::printf(bad?"HULP_FAIL %d\n":"HULP_PASS\n",bad); return bad!=0;
}
