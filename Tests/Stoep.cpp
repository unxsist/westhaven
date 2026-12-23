// The painted sea on the quay: nothing in the way, the whale throws him up and lets him land, the pump, the octopus and her echo, the fishes that lead to the gangway, the bows
// of water before a runner, a car over the blowhole, and nothing at all when nobody is there.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandHouse.inl"
#include "../Source/Eiland/IslandShip.inl"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static constexpr double Dt=1./60.;
static void Place(Game& g,double x,double y,double yaw=0.) { Pose p{}; p.x=LinerX+x; p.y=LinerY+y; p.z=Stoep::Ground+.01; p.yaw=yaw; g.fleet[Foot]=p; g.airborne=false; g.swim=false; }
static void Wait(Game& g,double time) { for(int i=0;i<int(time/Dt);i++) g.Step({},Dt); }
static bool Walk(Game& g,double x,double y,double time,double speed=1.)
{
    for(int i=0;i<int(time/Dt);i++) { const Pose& p=g.fleet[Foot]; const double dx=LinerX+x-p.x,dy=LinerY+y-p.y; if(std::hypot(dx,dy)<.25) return true; Control c; c.go=speed; c.viewYaw=std::atan2(dy,dx); g.Step(c,Dt); }
    return false;
}

int main()
{
    Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.SetActiveForTest(Foot); Stoep& s=g.stoep; using namespace stoep_;
    // ---- Every painting lies on the paving, with room to stand.
    const auto Free=[&](double x,double y,const char* what,int k) { const double f=g.Floor(LinerX+x,LinerY+y,3.6); const bool shut=g.Obstructed(LinerX+x,LinerY+y,3.13,.3,1.4); if(std::fabs(f-Paved)>.04 || shut) { ++bad; std::printf("  WRONG %s %d at %.2f %.2f: floor %.2f, shut %d\n",what,k,x,y,f,int(shut)); } };
    for(int k=0;k<FishMany;k++) Free(Fishes[k].x,Fishes[k].y,"fish",k);
    for(int k=0;k<BowMany;k++) { Free(Bows[k].west,Bows[k].y,"west nozzle",k); Free(Bows[k].east,Bows[k].y,"east nozzle",k); Free(.5*(Bows[k].west+Bows[k].east),Bows[k].y,"path",k); }
    Free(HoleX,HoleY,"blowhole",0); Free(TailX,TailY,"tail",0); Free(OctoX,OctoY,"octopus",0);
    for(int k=0;k<8;k++) { const double r=2.6,a=(k+.5)*.7853981634+1.5707963268+Swirl*(r-ArmIn); const double x=OctoX+r*std::cos(a),y=OctoY+r*std::sin(a); Free(x,y,"arm",k); CHECK(Stoep::Arm(x,y)==k); }
    // ---- Nobody there: nothing happens.
    Place(g,40.,-150.); Wait(g,20.); CHECK(!s.awake && s.blasts==0 && s.notes==0 && s.spouts==0);
    // ---- He stands beside it and looks: now and then the whale blows by himself, and lets him stand.
    Place(g,HoleX+4.,HoleY); Wait(g,16.); CHECK(s.blasts>=1 && s.blasts<=3); CHECK(!g.airborne); std::printf("by himself: %d jets in 16 s\n",s.blasts);
    // ---- On the blowhole: up, down again beside or on it, and higher every time.
    Place(g,HoleX,HoleY); double top=0.; int was=s.blasts; std::vector<double> tops; bool up=false;
    for(int i=0;i<60*24;i++) { g.Step({},Dt); const double h=g.fleet[Foot].z-Paved; if(h>.3) { up=true; top=std::fmax(top,h); CHECK(h<Stoep{}.Top()+14.); } else if(up && !g.airborne) { tops.push_back(top); top=0.; up=false; } }
    std::printf("on the blowhole: %d jets in 24 s, tops",s.blasts-was); for(double t:tops) std::printf(" %.1f",t); std::printf(" m\n");
    CHECK(tops.size()>=5); CHECK(tops.size()>=5 && tops[0]>1.5 && tops[3]>tops[0]+1. && *std::max_element(tops.begin(),tops.end())<8.);
    CHECK(!g.chute && g.fleet[Foot].z>Paved-.1);
    // ---- And he can walk off it whenever he likes.
    bool off=false; for(int i=0;i<60*8 && !off;i++) { Control c; c.go=1.; c.viewYaw=0.; g.Step(c,Dt); off=!g.airborne && g.fleet[Foot].x-LinerX>HoleX+1.6; } CHECK(off);
    // ---- A friend on the tail pumps: a good deal higher.
    Wait(g,5.); Place(g,HoleX+3.,HoleY); Wait(g,1.); const int pumped=s.pumps; double jump=Paved;
    for(int i=0;i<60*5;i++) { if(i>=60*2) { if(i==60*2) Place(g,HoleX,HoleY); } jump=std::fmax(jump,g.fleet[Foot].z); const bool stamp=(i/18)%2==0; s.Friends({{{1.,TailX,TailY,Paved+(stamp?0.:.5)}}}); g.Step({},Dt); if(s.blasts && i>60*2 && jump>Paved+1. && !g.airborne) break; }
    std::printf("with a friend at the pump: %d stamps, %.1f m\n",s.pumps-pumped,jump-Paved); CHECK(s.pumps-pumped>=4); CHECK(jump-Paved>3.6 && jump-Paved<10.);
    s.Friends({});
    // ---- He dances round the octopus: eight different notes; on her head she plays them back.
    Place(g,OctoX+2.6,OctoY+6.); Wait(g,5.); std::vector<int> played; int notes=s.notes;
    for(int k=0;k<8;k++) { const double r=2.6,a=(k+.5)*.7853981634+1.5707963268+Swirl*(r-ArmIn); if(k==0) Place(g,OctoX+r*std::cos(a),OctoY+r*std::sin(a)); const double to=a; for(int i=0;i<60*3;i++) { const Pose& p=g.fleet[Foot]; const double dx=OctoX+r*std::cos(to)-(p.x-LinerX),dy=OctoY+r*std::sin(to)-(p.y-LinerY); if(std::hypot(dx,dy)<.2) break; Control c; c.go=.6; c.viewYaw=std::atan2(dy,dx); g.Step(c,Dt); if(s.notes!=notes) { notes=s.notes; played.push_back(s.arm); } } g.Step({},Dt); if(s.notes!=notes) { notes=s.notes; played.push_back(s.arm); } }
    std::printf("octopus: played"); for(int a:played) std::printf(" %d",a); std::set<int> all(played.begin(),played.end()); CHECK(all.size()==8);
    std::vector<int> back; const int echoes=s.echoes; for(int i=0;i<60*6 && s.echo<0;i++) { const Pose& p=g.fleet[Foot]; Control c; c.go=.6; c.viewYaw=std::atan2(OctoY-(p.y-LinerY),OctoX-(p.x-LinerX)); g.Step(c,Dt); notes=s.notes; }
    CHECK(s.echo==0); const std::vector<int> tune(s.tune.begin(),s.tune.begin()+s.length);
    for(int i=0;i<60*12 && s.echoes==echoes;i++) { g.Step({},Dt); if(s.notes!=notes) { notes=s.notes; CHECK(s.soft); back.push_back(s.arm); } }
    std::printf(", played back"); for(int a:back) std::printf(" %d",a); std::printf("\n"); CHECK(s.echoes==echoes+1); CHECK(back==tune && back.size()>=8);
    // ---- The fishes: from the car park to the gangway, each leaps on to the next; the last one brings the party.
    for(int line=0;line<2;line++) {
        const int a=line?FishFirst:0,b=line?FishMany:FishFirst; Place(g,Fishes[a].x,Fishes[a].y,Fishes[a].yaw); Wait(g,8.); Place(g,Fishes[a].x-std::cos(Fishes[a].yaw)*1.2,Fishes[a].y-std::sin(Fishes[a].yaw)*1.2,Fishes[a].yaw); Wait(g,.2);
        const int hops=s.hops,parties=s.parties; int leapt=0,right=0;
        for(int k=a;k<b;k++) { const int h=s.hops; CHECK(Walk(g,Fishes[k].x,Fishes[k].y,8.)); g.Step({},Dt); if(s.hops!=h) ++leapt; for(const auto& l:s.leaps) if(l.from==k && l.to==(k+1<b?k+1:-1)) { ++right; break; } }
        std::printf("trail %d: %d fishes, %d leapt, %d of them on to the next, %d parties\n",line,b-a,leapt,right,s.parties-parties); CHECK(s.hops-hops>=b-a-1); CHECK(right>=b-a-2); CHECK(s.parties==parties+1);
        CHECK(std::hypot(g.fleet[Foot].x-LinerX-34.,g.fleet[Foot].y-LinerY-11.)<6.);
    }
    // ---- Back over the trail the fish goes back along with him.
    CHECK(Stoep::Next(5,0.,-4.)==4 && Stoep::Next(5,0.,4.)==6 && Stoep::Next(5,0.,0.)==6 && Stoep::Next(0,0.,-4.)==-1);
    // ---- He runs between the spitting fishes: every bow stands before he is there, and stops behind him.
    Place(g,36.7,Bows[0].y-12.,1.57); Wait(g,3.); CHECK(g.fleet[Foot].z<Paved+.1); int ready=0; std::array<bool,BowMany> seen{};
    for(int i=0;i<60*30 && g.fleet[Foot].y-LinerY<Bows[BowMany-1].y+4.;i++) { Control c; c.go=1.; c.viewYaw=std::atan2(Bows[BowMany-1].y+8.-(g.fleet[Foot].y-LinerY),36.7-(g.fleet[Foot].x-LinerX)); g.Step(c,Dt); for(int k=0;k<BowMany;k++) if(!seen[size_t(k)] && g.fleet[Foot].y-LinerY>Bows[k].y) { seen[size_t(k)]=true; ready+=s.bows[size_t(k)].to>=1. && s.bows[size_t(k)].from<=0.; } }
    std::printf("bows: %d of %d stood when he ran under them, %d in all\n",ready,BowMany,s.spouts); CHECK(ready==BowMany);
    Place(g,36.7,Bows[BowMany-1].y+13.); Wait(g,3.); int left=0; for(const auto& b:s.bows) left+=b.to>0.; CHECK(left==0);
    // ---- A car over the blowhole hops and drives on.
    for(Vehicle v:{Garage}) { Pose p{}; p.x=LinerX+HoleX; p.y=LinerY+HoleY-9.; p.z=Paved; p.yaw=1.5707963; g.fleet[v]=p; g.SetActiveForTest(v); double high=0.; const int b=s.blasts; Control c; c.go=.5;
        for(int i=0;i<60*8;i++) { const double d=g.Player().y-LinerY-HoleY; Control k=c; if(d>1.) k={}; g.Step(k,Dt); high=std::fmax(high,g.Player().z-Paved); if(std::fabs(d)<.5) { k={}; } }
        std::printf("a car: %d jets, %.1f m up, at %.1f %.1f, ends %.2f high, bank %.2f\n",s.blasts-b,high,g.Player().x-LinerX,g.Player().y-LinerY,g.Player().z-Paved,g.Player().bank); CHECK(high>.5 && high<3.); CHECK(g.Player().z>Paved-.3 && g.Player().z<Paved+1.2); CHECK(std::fabs(g.Player().bank)<.3); }
    std::printf(bad?"Stoep: %d WRONG\n":"Stoep ok\n",bad); return bad?1:0;
}
