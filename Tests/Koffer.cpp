// The belt of the suitcases: he walks in from the quay, sits down between the suitcases, comes past the scanner and the stamp and out at the door of the ship. Nobody ever
// sits in a suitcase, at any number of pictures a second, alone, with his dog and with a friend; and as long as the ship is away it stands still.
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandKoffer.h"
#include "../Source/Eiland/IslandShip.inl"
#include "../Source/Eiland/IslandSim.h"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)

static void Put(Game& g,double x,double y,double z,double yaw)
{
    Pose p{}; p.x=LinerX+x; p.y=LinerY+y; p.z=z; p.yaw=yaw; g.fleet[Foot]=p; g.airborne=false; g.riding=-1; g.salto=0.;
}
static bool Walk(Game& g,double x,double y,double within,double most,double dt=1./60.)       // the way he would: turned to it and forwards
{
    for(double t=0.;t<most && g.riding<0;t+=dt) {
        const Pose& p=g.fleet[Foot]; const double dx=LinerX+x-p.x,dy=LinerY+y-p.y; if(std::hypot(dx,dy)<within) return true;
        Control c; c.go=1.; c.viewYaw=std::atan2(dy,dx); g.Step(c,dt);
    }
    return g.riding>=0;
}
static double Gap(const Koffer& k,double s) { double m=99.; for(const auto& b:k.bags) if(b.kind>=0) m=std::fmin(m,std::fabs(b.s-s)); return m; }

int main()
{
    Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot);
    const double whole=Koffer::Long(); std::printf("the belt is %.1f m, scanner at %.1f, stamp at %.1f\n",whole,Koffer::Scan(),Koffer::Gate());
    CHECK(whole>50. && whole<110. && Koffer::Scan()>4. && Koffer::Gate()>Koffer::Scan()+10. && Koffer::Gate()<whole*.5);
    // ---- The line is smooth, and whoever sits on it has room above and beside him all the way.
    {
        int tight=0; double worst=0.; Koffer::Spot was=Koffer::At(0.);
        for(double s=.1;s<whole;s+=.1) {
            const auto q=Koffer::At(s); const double turn=std::remainder(q.yaw-was.yaw,6.283185307); worst=std::fmax(worst,std::fabs(turn)/.1); was=q;
            CHECK(std::fabs(q.pitch)<.62);
            if(g.Obstructed(LinerX+q.x,LinerY+q.y,q.z+.12,.32,1.05)) { if(++tight<6) std::printf("  no room at s %.1f: x %.2f y %.2f z %.2f\n",s,q.x,q.y,q.z); }
        }
        std::printf("sharpest bend %.2f rad a metre, %d places without room\n",worst,tight); CHECK(worst<.8); CHECK(tight==0);
        CHECK(std::fabs(Koffer::Along(Koffer::At(30.).x,Koffer::At(30.).y,Koffer::At(30.).z)-30.)<.2); CHECK(Koffer::Along(52.,14.,3.)<0.); CHECK(Koffer::Along(Koffer::At(8.).x+2.,Koffer::At(8.).y,3.)<0.);
    }
    // ---- In through the door, along the blue way, and up; what he holds down on the way does not matter.
    for(const double dt:{1./144.,1./60.,1./30.,1./9.}) for(const int holds:{0,1,2}) {
        Put(g,45.,14.,ShipInside.z+3.03,0.); Koffer k; for(int i=0;i<60;i++) k.Around(g,1./60.);
        CHECK(Walk(g,54.,14.,.9,12.,dt)); const bool on=Walk(g,56.,7.,.2,12.,dt); CHECK(on && g.riding>=0 && !std::strcmp(g.chutes[size_t(g.riding)].id,"koffers"));
        int scans=0,stamps=0,hops=0,pops=0,gone=0; double t=0.,near=99.,wild=0.; bool seen=false; double head=9.; const int before=g.belled;
        for(;t<60. && g.riding>=0;t+=dt) {
            Control c; c.viewYaw=g.fleet[Foot].yaw; c.go=holds==1?1.:0.; c.jump=holds==2 && std::fmod(t,2.)<dt; g.Step(c,dt); if(g.belled!=before && c.jump) k.Press(g.ridden);
            k.Friends({}); k.Around(g,dt); if(g.riding<0) break;
            near=std::fmin(near,Gap(k,g.ridden)); for(const auto& b:k.bags) if(b.kind>=0) { wild=std::fmax(wild,b.up); CHECK(std::isfinite(b.s) && b.s>=0. && b.s<whole+1.); }
            const double s=g.ridden; if(std::fabs(s-Koffer::Gate())<.35) head=std::fmin(head,k.Head());
            for(const auto& e:k.events) { scans+=e.what==Koffer::Event::Scanned && e.who==0; stamps+=e.what==Koffer::Event::Stamped && e.who==0; hops+=e.what==Koffer::Event::Hop; pops+=e.what==Koffer::Event::Pop; gone+=e.what==Koffer::Event::Gone; }
            seen|=k.picture==Koffer::Shows::Himself && s>Koffer::Scan()-1.4 && s<Koffer::Scan()+6.;
        }
        for(int i=0;i<int(1.5/dt);i++) g.Step({},dt);
        const Pose& p=g.fleet[Foot]; std::printf("%3.0f a second, holds %d: %.1f s, nearest suitcase %.2f m, highest jump %.2f, %d hops, %d new, %d gone, stamp down to %.2f, out at x %.1f y %.1f z %.2f\n",1./dt,holds,t,near,wild,hops,pops,gone,head,p.x-LinerX,p.y-LinerY,p.z);
        CHECK(t>9. && t<30.); CHECK(near>.95); CHECK(scans==1 && stamps==1 && seen); CHECK(head>.95 && head<(dt>.05?1.8:1.5)); CHECK(wild<1.1); CHECK(holds!=2 || hops>10);
        CHECK(std::fabs(p.z-ShipInside.z-9.)<.12 && p.x-LinerX<36.4 && p.x-LinerX>24.); CHECK(!g.Obstructed(p.x,p.y,p.z+.1,.3,1.)); CHECK(!g.airborne && !g.swim);
    }
    // ---- From there he simply walks aboard.
    { Put(g,35.,-18.8,ShipInside.z+9.,3.14159265); const bool in=Walk(g,8.,-18.8,1.2,14.); std::printf("aboard: x %.1f z %.2f\n",g.fleet[Foot].x-LinerX,g.fleet[Foot].z); CHECK(in && std::fabs(g.fleet[Foot].z-9.)<.3); }
    // ---- With his dog behind him and a friend before or after him, on a line that stutters: never in a suitcase, both on the picture, and the dog as well.
    for(const double behind:{2.6,-2.6,-5.,-9.}) {
        const double dt=1./60.; Put(g,56.,12.,ShipInside.z+3.03,-1.5707963); Koffer k; for(int i=0;i<600;i++) k.Around(g,dt);
        Walk(g,56.,7.,.2,8.); CHECK(g.riding>=0); double t=0.,near=99.,nearest=99.,told=0.; bool both=false,dog=false; int duo=0;
        for(;t<60. && g.riding>=0;t+=dt) {
            Control c; g.Step(c,dt); if(g.riding<0) break;
            const double mate=std::floor(t*15.)/15.; std::vector<std::array<double,4>> all; const double his=g.ridden+behind-g.rideSpeed*(t-mate);
            if(his>0. && his<whole) { const auto q=Koffer::At(his); all.push_back({4.,q.x,q.y,q.z}); told=his; } if(g.ridden>1.5) { const auto d=Koffer::At(g.ridden-1.5); all.push_back({double(Koffer::Dog),d.x,d.y,d.z}); }
            k.Friends(all); k.Around(g,dt); near=std::fmin(near,Gap(k,g.ridden)); if(his>1. && his<whole-1.) nearest=std::fmin(nearest,Gap(k,his));
            both|=k.picture==Koffer::Shows::Both; dog|=k.picture==Koffer::Shows::Dog_; for(const auto& e:k.events) duo+=e.what==Koffer::Event::Together;
        }
        std::printf("a friend %.1f m on: nearest suitcase to me %.2f, to my friend %.2f; both on the picture %d, dog %d, together %d\n",behind,near,nearest,both,dog,duo); (void)told;
        CHECK(near>.95 && nearest>.80); CHECK(both==(std::fabs(behind)<4.)); CHECK(dog); CHECK(duo==(std::fabs(behind)<7.?1:0));
    }
    // ---- An hour nobody comes: always some suitcases, never on top of each other, and nothing grows.
    {
        Koffer k; Put(g,45.,14.,ShipInside.z+3.03,0.); int least=99,most=0,news=0; double tight=99.;
        for(int i=0;i<60*600;i++) {
            if(i%97==0) k.Order();
            if(i%411==0) k.Press(20.);
            k.Friends({}); k.Around(g,1./10.); int n=0; for(const auto& b:k.bags) if(b.kind>=0) { ++n; for(const auto& o:k.bags) if(&o!=&b && o.kind>=0) tight=std::fmin(tight,std::fabs(o.s-b.s)); }
            if(i>600) { least=std::min(least,n); most=std::max(most,n); } for(const auto& e:k.events) news+=e.what==Koffer::Event::Pop;
        }
        std::printf("an hour alone: %d to %d suitcases, %d new, never nearer than %.2f m\n",least,most,news,tight); CHECK(least>=8 && most<=Koffer::Many && tight>1.1 && news>200);
        int each[Koffer::Kinds]{}; for(const auto& b:k.bags) if(b.kind>=0) ++each[b.kind]; for(const int n:each) CHECK(n<=6);
    }
    // ---- He climbs on the belt or walks round everything in the hall: he always gets out again.
    {
        const double doors[2]={48.5,14.}; int stuck=0,tried=0;
        for(double x=51.8;x<64.6;x+=1.1) for(double y=-27.6;y<23.6;y+=1.7) {
            const double z=g.Floor(LinerX+x,LinerY+y,ShipInside.z+3.03+.5); if(z>ShipInside.z+3.2 || g.Obstructed(LinerX+x,LinerY+y,z+.05,.3,1.)) continue;
            // Like a child: straight to the door; stuck: a jump and a bit sideways.
            ++tried; Put(g,x,y,z,0.); double t=0.,side=0.; int k=0; double px=0.,py=0.;
            for(;t<60.;t+=1./30.) {
                const Pose& p=g.fleet[Foot]; if(g.riding>=0 || p.x-LinerX<doors[0]+.6) break;
                if(++k%30==0) { const double went=std::hypot(p.x-px,p.y-py); px=p.x; py=p.y; if(went<.5) side=side>0.?-1.3-.2*((k/30)%5):1.3+.2*((k/30)%5); else if(k%90==0) side=0.; }
                const double ty=p.x-LinerX>52.6?doors[1]:14.,tx=p.x-LinerX>52.6 && std::fabs(p.y-LinerY-14.)>1.6?52.9:doors[0];
                Control c; c.go=1.; c.jump=side!=0. && k%20==0; c.viewYaw=std::atan2(LinerY+ty-p.y,LinerX+tx-p.x)+side; g.Step(c,1./30.);
            }
            if(t>=60.) { if(++stuck<8) std::printf("  stays in the hall from x %.1f y %.1f: at x %.1f y %.1f z %.2f\n",x,y,g.fleet[Foot].x-LinerX,g.fleet[Foot].y-LinerY,g.fleet[Foot].z); }
        }
        std::printf("out of the hall from %d of %d places\n",tried-stuck,tried); CHECK(tried>150 && stuck==0);
    }
    // ---- The ship is away: the belt stands still and does not take him.
    {
        g.Deepen(1); Koffer k; Put(g,56.,12.,ShipInside.z+3.03,-1.5707963); Control c; c.go=1.; c.viewYaw=-1.5707963; for(int i=0;i<240;i++) { g.Step(c,1./60.); k.Around(g,1./60.); CHECK(g.riding<0); }
        CHECK(!k.open && k.pace<.02); g.Deepen(0); Put(g,56.,12.,ShipInside.z+3.03,-1.5707963); CHECK(Walk(g,56.,7.,.2,8.) && g.riding>=0); k.Around(g,1./60.); CHECK(k.open);
    }
    std::printf(bad?"Koffer: %d WRONG\n":"Koffer: ok\n",bad); return bad!=0;
}
