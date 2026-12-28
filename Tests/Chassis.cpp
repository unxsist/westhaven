// The chassis: every car against the numbers it drove with before it had one, at rest, over bumps, in bends and in the air.
#include "IslandGrounding.h"
#include "IslandInside.h"
#include "IslandHouse.inl"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <array>
#include <random>
#include <vector>
using namespace island;

namespace
{
constexpr double Degree=3.14159265358979/180.;
int failed=0;
template<class... A> void need(bool good,const char* what,A... a)
{
    if(good) return;
    failed++; std::printf("FAIL  %s",what); ((std::printf(" %.4g",double(a))),...); std::printf("\n");
}

// ---- How it drives, on flat asphalt. The numbers are those of the version before the springs, measured by the same code.
struct Manners { double top,t80,stop,r14,r14half,r8,reach; };
struct Before { const char* id; Manners was; };
constexpr Before Table[]={
    {"Sport",{54.00,3.467,27.59,9.50,23.33,4.53,0.217}},
    {"SportGT",{66.00,3.825,41.15,9.14,22.43,4.36,0.208}},
    {"Buggy",{43.00,3.558,17.54,8.26,20.28,3.94,0.200}},
    {"Rio",{46.00,4.692,20.05,8.80,21.60,4.19,0.208}},
    {"Taxi",{44.00,4.667,18.33,9.05,22.22,4.31,0.208}},
    {"Suv",{45.00,4.075,19.18,9.31,22.87,4.44,0.208}},
    {"Van",{39.00,4.417,14.42,10.00,24.55,4.77,0.217}},
    {"Bus",{31.00,4.833,9.15,11.88,29.16,5.66,0.233}},
    {"FireVan",{41.00,4.367,15.95,10.00,24.55,4.77,0.217}},
    {"PoliceSuv",{52.00,4.108,25.59,9.14,22.43,4.36,0.208}},
    {"Ambulance",{52.00,4.425,25.59,9.70,23.80,4.62,0.217}},
    {"Aventador",{76.00,3.792,54.51,8.97,22.01,4.27,0.208}},
    {"Brandweer",{42.00,4.258,16.72,11.05,27.12,5.27,0.225}},
    {"Chiron",{84.00,3.758,66.64,9.14,22.43,4.36,0.208}},
    {"GKlasse",{48.00,4.100,21.82,9.31,22.87,4.44,0.208}},
    {"Kart",{34.00,3.075,10.99,7.20,17.67,3.43,0.183}},
    {"Kever",{43.00,4.567,17.54,8.80,21.60,4.19,0.208}},
    {"LaFerrari",{84.00,3.758,66.64,9.14,22.43,4.36,0.208}},
    {"McLarenP1",{84.00,3.758,66.64,9.14,22.43,4.36,0.208}},
    {"Mini",{50.00,4.108,23.65,7.92,19.44,3.78,0.192}},
    {"MonsterTruck",{42.00,3.250,16.72,8.63,21.20,4.12,0.200}},
    {"Politie",{62.00,4.017,36.37,8.96,22.01,4.27,0.208}},
    {"Porsche911",{64.00,3.808,38.69,9.05,22.22,4.31,0.208}},
    {"Quad",{36.00,3.008,12.32,7.31,17.94,3.48,0.192}},
    {"Rally",{58.00,3.667,31.85,8.48,20.83,4.04,0.200}},
    {"Raptor",{46.00,4.092,20.05,9.50,23.33,4.53,0.217}},
    {"RedBullF1",{92.00,3.658,79.83,8.19,20.11,3.91,0.200}},
    {"Scania",{36.00,4.450,12.32,11.31,27.77,5.39,0.233}},
    {"Schoolbus",{31.00,4.833,9.15,11.88,29.16,5.66,0.233}},
    {"Tractor",{22.00,2.992,4.63,8.64,21.20,4.12,0.200}},
    {"Vliegauto",{78.00,3.500,57.39,8.80,21.60,4.20,0.208}},
};

void seat(Game& g,int model,double x,double y,double yaw,double from=1000.)
{
    g.present.fill(false);        // nothing parked in the way
    g.model[Garage]=model; g.present[Garage]=true;
    Pose& p=g.fleet[Garage]; p={}; p.x=x; p.y=y; p.yaw=yaw; p.z=g.Floor(x,y,from);
    g.SetActiveForTest(Garage);
}
// The runway is as long as it has to be.
void keep(Game& g) { Pose& p=g.fleet[Garage]; if(p.x>at::VX(200.)) p.x-=400.; if(p.x<at::VX(-300.)) p.x+=400.; if(p.y>at::VY(60.)) p.y-=60.; if(p.y<at::VY(-60.)) p.y+=60.; }

Manners manners(int model,int fps)
{
    Manners d{};
    const double dt=1./fps;
    const Model& m=ModelAt(model);
    {
        Game g; seat(g,model,at::VX(-250.),at::VY(0.),0.);
        Control gas; gas.go=1.;
        for(int i=0;i<fps*40;i++) { g.Step(gas,dt); keep(g); if(d.t80==0. && g.Player().speed>=.8*m.drive.top) d.t80=(i+1)*dt; d.top=std::max(d.top,g.Player().speed); }
        // And stopping, from four fifths of it.
        Control ease;
        for(int i=0;i<fps*30 && g.Player().speed>.8*m.drive.top;i++) { g.Step(ease,dt); keep(g); }
        Control brake; brake.brake=1.;
        for(int i=0;i<fps*20 && g.Player().speed>.05;i++) { d.stop+=g.Player().speed*dt; g.Step(brake,dt); keep(g); }
    }
    const auto bend=[&](double v,double steer) {
        Game g; seat(g,model,at::VX(0.),at::VY(0.),0.);
        const double pace=std::min(v,.8*m.drive.top);
        Control go; go.go=pace/m.drive.top;
        g.fleet[Garage].speed=pace;
        for(int i=0;i<fps*2;i++) { g.Step(go,dt); keep(g); }
        go.steer=steer;
        for(int i=0;i<fps*3/2;i++) { g.Step(go,dt); keep(g); }
        double turn=0.,way=0.;
        for(int i=0;i<fps*2;i++) { const Pose was=g.Player(); g.Step(go,dt); const Pose& p=g.Player(); turn+=Wrap(p.yaw-was.yaw); way+=std::hypot(p.x-was.x,p.y-was.y); keep(g); }
        return way/std::max(1e-6,std::abs(turn));
    };
    d.r14=bend(14.,1.); d.r14half=bend(14.,.5); d.r8=bend(8.,1.);
    // How quickly the nose answers: seconds until it has turned a tenth of a radian at 14 m/s.
    {
        Game g; seat(g,model,at::VX(0.),at::VY(0.),0.);
        const double pace=std::min(14.,.8*m.drive.top); Control go; go.go=pace/m.drive.top; g.fleet[Garage].speed=pace;
        for(int i=0;i<fps*2;i++) { g.Step(go,dt); keep(g); }
        const double was=g.Player().yaw; go.steer=1.;
        for(int i=0;i<fps && d.reach==0.;i++) { g.Step(go,dt); if(std::abs(Wrap(g.Player().yaw-was))>.1) d.reach=(i+1)*dt; }
    }
    return d;
}

void check_table()
{
    std::printf("same toy to drive, against the version before (%%):\n%-14s%9s%9s%9s%9s%9s%9s%9s\n","","top","0-80%","stopping","bend 14","half","bend 8","answer");
    double worst[7]={}; const double limit[7]={3.,8.,10.,10.,10.,10.,10.};
    const char* name[7]={"top speed","0 to 80%","stopping distance","bend at 50 km/h","half a stick","bend at 29 km/h","answer"};
    int known=0;
    for(int i=0;i<ModelCount();i++) if(ModelAt(i).kind==Kind::Car) {
        const Before* b=nullptr;
        for(const Before& t:Table) if(!std::strcmp(t.id,ModelAt(i).id)) b=&t;
        if(!b) continue;
        known++;
        const Manners d=manners(i,120);
        const double now[7]={d.top,d.t80,d.stop,d.r14,d.r14half,d.r8,d.reach},old[7]={b->was.top,b->was.t80,b->was.stop,b->was.r14,b->was.r14half,b->was.r8,b->was.reach};
        std::printf("%-14s",b->id);
        for(int k=0;k<7;k++) {
            const double off=100.*(now[k]/old[k]-1.); worst[k]=std::max(worst[k],std::abs(off));
            std::printf("%+9.1f",off);
            need(std::abs(off)<=limit[k],name[k],double(i),off);
        }
        std::printf("\n");
    }
    need(known==int(std::size(Table)),"every car of the table is still there",known);
    std::printf("PASS  %d cars, at most: ",known); for(int k=0;k<7;k++) std::printf("%s %.1f%%%s",name[k],worst[k],k<6?", ":"\n");
}

// The skippy ball and the giant shoe go in leaps, as they should: what is said below of wheels that stay on the road is not for them.
// Tests/Wagens.cpp drives them.
bool Hops(int i) { return ModelAt(i).wagen && ModelAt(i).wagen->hops>0.; }

// ---- At rest. Once it stands, nothing moves: not a tenth of a millimetre in a minute.
struct Still { double mm=0.,turn=0.; bool flew=false; };
Still rest(Game& g,double seconds)
{
    const double dt=1./60.;
    for(int i=0;i<540;i++) g.Step({},dt);       // it was put down out of nothing: the monster truck rocks for seconds
    const Pose was=g.Player(); const Chassis then=g.motion.chassis;
    const Undercart& f=UndercartOf(g.Ride());
    Still s;
    for(int i=0;i<int(seconds*60.);i++) {
        g.Step({},dt);
        const Pose& p=g.Player(); const Chassis& b=g.motion.chassis;
        s.mm=std::max(s.mm,1000.*std::hypot(p.x-was.x,p.y-was.y));
        s.turn=std::max(s.turn,std::abs(Wrap(p.yaw-was.yaw))/Degree);
        for(int k=0;k<f.wheels;k++) {
            s.mm=std::max(s.mm,1000.*std::abs(b.z+f.a[k]*b.nose+f.b[k]*b.side-then.z-f.a[k]*then.nose-f.b[k]*then.side));
            s.mm=std::max(s.mm,1000.*std::abs(b.foot[k]-then.foot[k]));
        }
        s.flew|=g.airborne;
    }
    return s;
}
// A slope of twenty in the hundred, smooth under a whole lorry and away from every road: the first there is on this land.
Waypoint slope()
{
    static const Waypoint at=[] {
        for(double y=-3600.;y<3600.;y+=36.) for(double x=-4200.;x<4200.;x+=36.) {
            const double z=Terrain(x,y),a=(Terrain(x+7.,y)-Terrain(x-7.,y))/14.,b=(Terrain(x,y+7.)-Terrain(x,y-7.))/14.,steep=std::hypot(a,b); if(z<5. || steep<.17 || steep>.24 || Reserved(x,y)) continue;
            double off=0.,d,h,l; int w; for(double u=-7.;u<=7.;u+=3.5) for(double v=-7.;v<=7.;v+=3.5) off=std::max(off,std::abs(Terrain(x+u,y+v)-z-a*u-b*v)); if(off<.12 && !RoadNear(x,y,30.,d,h,w,l)) return Waypoint{x,y,z};
        }
        return Waypoint{};
    }();
    return at;
}
void check_rest()
{
    double most[4]={};
    const char* where[4]={"flat","on a ramp","on a hillside","half on a kerb"};
    int cars=0;
    for(int i=0;i<ModelCount();i++) if(ModelAt(i).kind==Kind::Car) {
        cars++;
        for(int k=0;k<4;k++) {
            Game g;
            if(k==0) seat(g,i,at::VX(0.),at::VY(0.),.4);
            if(k==1) { const Ramp& q=Ramps[2]; seat(g,i,q.start+q.dir*q.run*.5,q.y,.6); }
            if(k==2) seat(g,i,slope().x,slope().y,1.1);
            if(k==3) { g.Furnish(HouseInside); seat(g,i,HomeX-56.2,HomeY-11.,i%2?0.:1.2,5.4); }
            const Still s=rest(g,60.);
            most[k]=std::max(most[k],s.mm);
            need(s.mm<.1 && s.turn<.01 && !s.flew,where[k],i,s.mm,s.turn);
        }
    }
    std::printf("PASS  %d cars at rest for a minute move at most: flat %.4f mm, on a ramp %.4f mm, on a hillside %.4f mm, half on a kerb %.4f mm\n",cars,most[0],most[1],most[2],most[3]);
}

// ---- Weight. What braking and bending take off one side and put on the other: force times height, over the distance.
void check_transfer()
{
    double worst=0.; int seen=0;
    for(int i=0;i<ModelCount();i++) if(ModelAt(i).kind==Kind::Car && !Hops(i) && !blok::Rit::Is(ModelAt(i),blok::Rit::Robot) && UndercartOf(ModelAt(i)).wheels==4) {      // what walks has no springs
        const Undercart& f=UndercartOf(ModelAt(i));
        const double top=ModelAt(i).drive.top,dt=1./120.;
        // Pulling away: a force that stays the same long enough for the springs to come to rest.
        // Then the bend of 50 km/h.
        double along=0.,force=0.,total=0.; int n=0;
        {
            Game g; seat(g,i,at::VX(-250.),at::VY(0.),0.); Control gas; gas.go=1.; g.fleet[Garage].speed=.45*top;
            for(int k=0;k<360;k++) { g.Step(gas,dt); keep(g); if(k>=160 && k<300) { const Chassis& b=g.motion.chassis; along+=(b.load[2]+b.load[3]-b.load[0]-b.load[1])*.5; force+=b.pull; total+=b.load[0]+b.load[1]+b.load[2]+b.load[3]; n++; } }
        }
        along/=n; force/=n; total/=n;
        const double book=force*f.high/(f.front+f.rear);
        need(std::abs(along-book)<.05*std::abs(book)+.02,"weight to the back when pulling away",i,along,book);
        need(std::abs(total-15.)<.15,"and together they carry the car",i,total);
        double across=0.,push=0.; n=0;
        {
            Game g; seat(g,i,at::VX(0.),at::VY(0.),0.); const double pace=std::min(14.,.8*top); Control go; go.go=pace/top; g.fleet[Garage].speed=pace; go.steer=.5;
            for(int k=0;k<600;k++) { g.Step(go,dt); keep(g); if(k>=360) { const Chassis& b=g.motion.chassis; across+=(b.load[0]+b.load[2]-b.load[1]-b.load[3])*.5; push+=b.push; n++; } }
        }
        across/=n; push/=n;
        const double paper=push*f.high/(2.*f.half);
        need(std::abs(across-paper)<.05*std::abs(paper)+.02,"weight to the outside of a bend",i,across,paper);
        worst=std::max({worst,std::abs(along/book-1.),std::abs(across/paper-1.)}); seen++;
        if(!std::strcmp(ModelAt(i).id,"Taxi") || !std::strcmp(ModelAt(i).id,"Aventador") || !std::strcmp(ModelAt(i).id,"Schoolbus"))
            std::printf("      %-10s pulling away at %.1f m/s2: %.3f to the back, the book says %.3f; bend at %.1f m/s2: %.3f to the outside, the book says %.3f (of 15)\n",ModelAt(i).id,force,along,book,push,across,paper);
    }
    std::printf("PASS  the weight moves as the book says in %d cars, at most %.1f%% off\n",seen,100.*worst);
}

// ---- Bumps: a washboard of 4 cm every 1.8 m, and a kerb of 8 cm like the one round the court of his house.
struct Ride { double up=0.,nod=0.,off=0.; bool flew=false; };
Ride over(const char* id,double pace,bool board,int fps)
{
    Game g;
    const double edge=board?at::VX(-70.):HomeX-56.2,end=board?at::VX(-40.):HomeX-44.;
    if(board) {
        seat(g,FindModel(id),at::VX(-95.),at::VY(0.),0.);
        g.relief=[](double x,double) { const double on=x-at::VX(-80.); return on>0.?.02*(1.-std::cos(on*2.*3.14159265/1.8)):0.; };
    } else {
        g.Furnish(HouseInside); seat(g,FindModel(id),edge-9.,HomeY-11.,0.,5.4);
    }
    Control gas; Pose& p=g.fleet[Garage]; p.speed=pace;
    const Undercart& f=UndercartOf(g.Ride());
    Ride r; double lo=99.,hi=-99.,nlo=9.,nhi=-9.; int hung=0,all=0;
    for(int i=0;i<fps*60 && p.x<end;i++) {
        gas.go=p.speed<pace?.4:0.; g.Step(gas,1./fps);
        const Chassis& b=g.motion.chassis;
        r.flew|=g.airborne;
        if(p.x<edge-(board?0.:4.)) continue;
        lo=std::min(lo,b.z); hi=std::max(hi,b.z); nlo=std::min(nlo,b.nose); nhi=std::max(nhi,b.nose);
        for(int k=0;k<f.wheels;k++) { hung+=b.load[k]<=0.; all++; }
    }
    r.up=1000.*(hi-lo); r.nod=(nhi-nlo)/Degree; r.off=100.*hung/std::max(1,all);
    return r;
}
void check_bumps()
{
    for(bool board:{true,false}) {
        std::printf("%s, up and down in mm / nose in degrees / wheels that hang free, at 10, 30 and 60 km/h:\n",board?"washboard, 40 mm every 1.8 m":"the 80 mm kerb of his court");
        for(const char* id:{"Kart","RedBullF1","Aventador","Taxi","GKlasse","Schoolbus","MonsterTruck"}) {
            std::printf("      %-13s",id);
            for(double kmh:{10.,30.,60.}) {
                const Ride r=over(id,kmh/3.6,board,60),again=over(id,kmh/3.6,board,144);
                std::printf("  %5.0f /%5.1f /%3.0f%%",r.up,r.nod,r.off);
                need(!r.flew && !again.flew,"a bump does not make it fly",kmh);
                need(r.up<(board?70.:230.),"and does not throw it about",kmh,r.up);
                need(std::abs(r.up-again.up)<12.+.15*r.up,"the same at 144 frames a second",kmh,r.up,again.up);
            }
            std::printf("\n");
        }
    }
    // Fast over a washboard the wheels dance and the body hardly moves: that is what springs are for.
    for(const char* id:{"Aventador","Taxi","GKlasse","MonsterTruck"}) need(over(id,60./3.6,true,60).up<24.,"the springs swallow a washboard",over(id,60./3.6,true,60).up);
    std::printf("PASS  bumps and kerbs: it rides over them, at 60 and at 144 frames a second\n");
}

// ---- Full gas and full stick, in every car: it leans and slides, and stays on its wheels.
void check_bends()
{
    double most=0.,slide=0.,longest=0.; int shown=0; const char* who=""; const char* slider="";
    std::printf("a bend of 90 degrees at full gas, from 50 km/h: lean, slide and lightest wheel\n");
    for(int i=0;i<ModelCount();i++) if(ModelAt(i).kind==Kind::Car && !Hops(i)) {
        double lean=0.,slip=0.,took=0.,light=99.,spun=0.;
        {
            Game g; seat(g,i,at::VX(0.),at::VY(0.),0.); const double pace=std::min(14.,.8*g.Ride().drive.top); g.fleet[Garage].speed=pace;
            Control go; go.go=1.; for(int k=0;k<20;k++) { g.Step(go,1./60.); keep(g); }
            go.steer=1.; double turned=0.;
            for(int k=0;k<60*12 && turned<90.*Degree;k++) {
                const double was=g.Player().yaw; g.Step(go,1./60.); keep(g); turned+=Wrap(g.Player().yaw-was); took=(k+1)/60.;
                lean=std::max(lean,std::abs(g.motion.chassis.side)); slip=std::max(slip,std::abs(g.motion.slip));
                for(int w=0;w<4;w++) light=std::min(light,g.motion.chassis.load[w]);
                need(!g.airborne,"stays on the ground",i);
            }
            need(turned>=90.*Degree,"gets round",i,turned/Degree);
        }
        // At the top of its speed, from one side to the other and back.
        {
            Game g; seat(g,i,at::VX(0.),at::VY(0.),0.); g.fleet[Garage].speed=g.Ride().drive.top; Control go; go.go=1.;
            for(int k=0;k<60*8;k++) {
                go.steer=(k/50)%2?-1.:1.; g.Step(go,1./60.); keep(g);
                spun=std::max(spun,std::abs(g.motion.slip)); lean=std::max(lean,std::abs(g.motion.chassis.side));
                need(!g.airborne,"stays on the ground at full speed",i);
            }
        }
        std::printf("      %-13s %4.1f deg %5.1f deg %5.1f%s",ModelAt(i).id,lean/Degree,slip/Degree,light,++shown%3?"   ":"\n");
        need(lean<14.*Degree,"does not tip over",i,lean/Degree);
        need(std::max(slip,spun)<38.*Degree,"does not spin out",i,slip/Degree,spun/Degree);
        if(lean>most) { most=lean; who=ModelAt(i).id; }
        if(std::max(slip,spun)>slide) { slide=std::max(slip,spun); slider=ModelAt(i).id; }
        longest=std::max(longest,took);
    }
    std::printf("\nPASS  nobody tips over or spins: the most is %.1f degrees of lean (%s) and %.1f degrees of slide (%s), round in at most %.1f s\n",most/Degree,who,slide/Degree,slider,longest);
}

// ---- The handbrake: the tail comes round, hangs there as long as he holds it, and comes back when he lets go.
void check_handbrake()
{
    double low=99.,high=0.,late=0.,spread=0.;
    for(const char* id:{"Sport","Aventador","Taxi","Mini","Rally","GKlasse","Kart","Schoolbus","MonsterTruck","RedBullF1"}) {
        double first=0.;
        for(int fps:{30,60,144}) {
            Game g; seat(g,FindModel(id),at::VX(-250.),at::VY(0.),0.); const double pace=std::min(24.,.8*g.Ride().drive.top); g.fleet[Garage].speed=pace;
            Control c; c.go=.6;
            const auto go=[&](double s) { double top=0.; for(int k=0;k<int(std::lround(s*fps));k++) { const Pose was=g.Player(); g.Step(c,1./fps); const Pose& p=g.Player(); top=std::max(top,std::abs(Wrap(std::atan2(p.y-was.y,p.x-was.x)-p.yaw))); keep(g); } return top; };
            go(1.); c.steer=1.; c.up=-1.; const double out=go(1.); c={}; go(.75);
            const double left=std::abs(g.motion.slip);
            low=std::min(low,out); high=std::max(high,out); late=std::max(late,left);
            need(out>18.*Degree && out<62.*Degree,"the tail comes out",fps,out/Degree);
            need(left<4.*Degree,"and comes back in line",fps,left/Degree);
            need(!g.airborne && std::abs(g.motion.chassis.side)<15.*Degree,"on its wheels",fps);
            if(fps==30) first=out;
            spread=std::max(spread,std::abs(out-first));
        }
    }
    std::printf("PASS  handbrake: the tail comes out %.0f to %.0f degrees, and 0.75 s after letting go at most %.1f are left; %.1f degrees between 30 and 144 frames a second\n",low/Degree,high/Degree,late/Degree,spread/Degree);
}

// ---- Off a ramp: the same flight and the same landing at any frame rate.
void check_jump()
{
    int whole=0;
    for(int trip:{0,8,4}) {
        double dist[3]={},settle[3]={},seen[3]={}; int bounces[3]={},n=0;
        for(int fps:{30,60,144}) {
            Game g; Control use; use.use=true; Control turbo; turbo.go=1.; turbo.boost=true;
            g.Travel(trip); g.Step(use,1./fps);
            bool flew=false,was=false; double down=-1.,calm=0.,high=0.,nose=0.,strip=0.; int left=0;
            for(int k=0;k<fps*40;k++) {
                Control c=turbo; if(down>=0.) c={};
                g.Step(c,1./fps);
                if(g.airborne && !was) left++;
                if(was && !g.airborne && g.records[Jump]>50. && down<0.) { down=double(k)/fps; left=0; strip=g.Player().z; }
                was=g.airborne; flew|=was;
                const Chassis& b=g.motion.chassis;
                need(!b.live || (std::isfinite(b.z) && b.z>g.Floor(g.Player().x,g.Player().y,g.Player().z)-.8),"never into the ground",trip,fps);       // out of the sea and back on the shore it has no body yet for one step, and nobody draws it
                if(down>=0.) {
                    const double h=b.z-g.Player().z,d=b.nose-std::tan(g.Player().pitch);          // against the road, that may go downhill
                    if(g.airborne || std::abs(h-high)*fps>.35 || std::abs(d-nose)*fps>.3) calm=double(k)/fps-down;
                    high=h; nose=d;
                    // It rolls on at 150 km/h: where the land goes up or down 1.5 m the landing strip is over, and what it does there comes from the hills.
                    if(double(k)/fps>down+3. || std::abs(g.Player().z-strip)>1.5+std::max(0.,g.Player().z-g.Floor(g.Player().x,g.Player().y,g.Player().z))) { seen[n]=double(k)/fps-down; break; }
                }
            }
            need(flew && down>0.,"flies and lands",trip,fps);
            dist[n]=g.records[Jump]; bounces[n]=left; settle[n]=calm; n++;
        }
        std::printf("      jump %d: %.1f, %.1f and %.1f m at 30, 60 and 144 frames a second; %d, %d and %d more hops; calm after %.1f, %.1f and %.1f s\n",trip,dist[0],dist[1],dist[2],bounces[0],bounces[1],bounces[2],settle[0],settle[1],settle[2]);
        need(std::abs(dist[0]/dist[2]-1.)<.02 && std::abs(dist[1]/dist[2]-1.)<.02,"the same distance",trip,dist[0],dist[2]);
        for(int k=0;k<3;k++) need(bounces[k]<=3 && settle[k]<2.9,"and it settles",trip,bounces[k],settle[k]);
        whole+=seen[0]>2.9 && seen[1]>2.9 && seen[2]>2.9;
    }
    need(whole>0,"one landing with a strip that is long enough to watch it settle",whole);
    std::printf("PASS  jumps and landings, the same at 30, 60 and 144 frames a second\n");
}

// ---- Flying into a hillside as steep as a wall: it slides off or lands, but never hangs there or ends up inside.
void check_cliff()
{
    std::mt19937 dice(7);
    const auto any=[&](double low,double high) { return std::uniform_real_distribution<>(low,high)(dice); };
    int tries=0; double hang=0.,under=0.;
    while(tries<400) {
        const double x=any(-3300.,3000.),y=any(-3600.,2300.),e=3.;
        const double gx=(Terrain(x+e,y)-Terrain(x-e,y))/(2.*e),gy=(Terrain(x,y+e)-Terrain(x,y-e))/(2.*e);
        if(Terrain(x,y)<3. || std::hypot(gx,gy)<1.6) continue;
        const double yaw=std::atan2(gy,gx)+any(-.9,.9),speed=any(8.,30.),up=any(.3,12.),vz=any(-18.,0.);
        const int model=std::array<int,7>{1,3,5,8,21,14,20}[size_t(tries++%7)];
        Game g; g.Summon(model);
        const int ride=g.active;
        Pose at; at.x=x-12.*std::cos(yaw); at.y=y-12.*std::sin(yaw); at.yaw=yaw; at.z=std::max(Terrain(at.x,at.y),0.)+up; at.speed=speed; at.vz=vz;
        g.fleet[ride]=at; g.airborne=true;
        Control c; c.go=1.;
        double still=0.,low=0.; Pose was=at;
        for(int k=0;k<60*6 && g.active==ride;k++) {
            c.steer=(k/90)%2?.6:-.4;
            g.Step(c,1./60.);
            const Pose& p=g.Player(); const double land=Terrain(p.x,p.y);
            still=g.airborne && p.z>.6 && std::hypot(p.x-was.x,p.y-was.y)+std::abs(p.z-was.z)<.004?still+1./60.:0.;
            low=land>.2 && land-p.z>.45 && !InTunnel(p.x,p.y,p.z)?low+1./60.:0.;
            hang=std::max(hang,still); under=std::max(under,low); was=p;
        }
        need(still<1. && low<.3,"a cliff holds it",tries-1,still,low);
    }
    need(hang<1. && under<.3,"against a cliff",hang,under);
    std::printf("PASS  %d cars into a cliff: none hangs longer than %.1f s, none is in the rock longer than %.1f s\n",tries,hang,under);
}

// ---- Astride a gully, with nothing under its middle: its wheels carry it, so it stands. It used to count as flying there for as long
// as it stood: he could not get out, it hardly steered, and a hop became a somersault on the spot (23 December).
void check_gully()
{
    std::mt19937 dice(11);
    const auto any=[&](double low,double high) { return std::uniform_real_distribution<>(low,high)(dice); };
    int tries=0,rests=0,astride=0,out=0,away=0; double turned=0.,far=0.;
    while(tries<240) {
        const bool known=tries<12;                                    // here his pencil track let him down on it
        const double x=known?1189.4:any(-6200.,6200.),y=known?1896.5:any(-4700.,4700.),z=Surface(x,y),yaw=known?tries*.5236:any(-3.14,3.14),c=std::cos(yaw),s=std::sin(yaw);
        if(!known) {
            // Lower in the middle than where the wheels come down, and no wall.
            double rim=1e9,top=-1e9; for(double a:{-1.3,1.3}) for(double b:{-.8,.8}) { const double h=Surface(x+a*c-b*s,y+a*s+b*c); rim=std::min(rim,h); top=std::max(top,h); }
            const double lift=.25*(Surface(x+1.3*c-.8*s,y+1.3*s+.8*c)+Surface(x+1.3*c+.8*s,y+1.3*s-.8*c)+Surface(x-1.3*c-.8*s,y-1.3*s+.8*c)+Surface(x-1.3*c+.8*s,y-1.3*s-.8*c))-z;
            if(z<2. || lift<.12 || top-rim>1.6) continue;
        }
        Game g; g.Summon(std::array<int,7>{1,3,5,8,21,14,20}[size_t(tries++%7)]);
        const int ride=g.active; if(g.KindOf(Vehicle(ride))!=Kind::Car) continue;      // what flies hangs there by itself
        const auto drop=[&] { Pose at; at.x=x; at.y=y; at.yaw=yaw; at.z=g.Floor(x,y,z+1.)+.8; g.fleet[ride]=at; g.airborne=true; for(int k=0;k<60*4;k++) g.Step({},1./60.); return g.active==ride && std::abs(g.Player().speed)<.3 && std::abs(g.Player().vz)<.3; };
        if(!drop()) continue;
        rests++; astride+=g.motion.chassis.astride;
        const Pose at=g.Player(); need(!g.airborne,"at rest it stands",ride,at.x,at.y,at.z,g.Floor(at.x,at.y,at.z));
        Control c1; c1.go=1.; c1.steer=1.; for(int k=0;k<90 && g.active==ride;k++) g.Step(c1,1./60.);
        turned+=std::abs(std::remainder(g.fleet[ride].yaw-at.yaw,6.2831853)); double went=std::hypot(g.fleet[ride].x-at.x,g.fleet[ride].y-at.y);
        c1.go=0.; c1.steer=0.; c1.brake=1.; for(int k=0;k<180 && g.active==ride;k++) { g.Step(c1,1./60.); went=std::max(went,std::hypot(g.fleet[ride].x-at.x,g.fleet[ride].y-at.y)); }
        far+=went; away+=went>3.;
        if(drop()) { Control use; use.use=true; g.Step(use,1./60.); out+=g.active==Foot; }
    }
    std::printf("PASS  %d cars at rest on hollow ground, %d of them astride a gully: %d drove away (%.1f m on average, %.2f rad round), %d times he could get out at once\n",rests,astride,away,far/std::max(1,rests),turned/std::max(1,rests),out);
    need(rests>100 && astride>5,"places enough",rests,astride);
}

// ---- Loose ground and ice: less grip, but never stuck.
void check_ground()
{
    double far[2]={},spin[2]={},stop[2]={};
    for(int k=0;k<2;k++) {
        Game g; seat(g,FindModel("Aventador"),at::VX(-250.),at::VY(0.),0.); g.paved=[k](double,double,double){ return k==0; };
        Control gas; gas.go=1.; Control brake; brake.brake=1.;
        for(int i=0;i<30;i++) g.Step({},1./60.);
        const double x=g.Player().x;
        for(int i=0;i<60;i++) { g.Step(gas,1./60.); for(int w=2;w<4;w++) spin[k]=std::max(spin[k],g.motion.chassis.speed[w]-g.Player().speed); }
        far[k]=g.Player().x-x; g.fleet[Garage].speed=24.;
        for(int i=0;i<600 && g.Player().speed>.1;i++) { const double was=g.Player().x; g.Step(brake,1./60.); stop[k]+=g.Player().x-was; }
    }
    std::printf("PASS  road and grass: full gas brings an Aventador %.1f and %.1f m in a second, its wheels turn %.1f and %.1f m/s too fast, and it stops from 86 km/h in %.1f and %.1f m\n",far[0],far[1],spin[0],spin[1],stop[0],stop[1]);
    need(far[1]>.55*far[0] && far[1]<=far[0]+.01,"grass holds less, and is no trap",far[0],far[1]);
    need(spin[1]>spin[0]+1.,"on grass the wheels spin",spin[0],spin[1]);
    need(stop[1]>stop[0],"and it needs longer to stop",stop[0],stop[1]);
}

// ---- What it costs.
void check_cost()
{
    using Clock=std::chrono::steady_clock;
    const auto run=[](const char* id,bool drives) {
        Game g; if(id) seat(g,FindModel(id),at::VX(-250.),at::VY(0.),0.);
        Control c; c.go=drives?1.:0.; for(int i=0;i<600;i++) { g.Step(c,1./60.); if(id) keep(g); }
        const auto from=Clock::now(); for(int i=0;i<3000;i++) { c.steer=drives?std::sin(i*.02):0.; g.Step(c,1./60.); if(id) keep(g); }
        return std::chrono::duration<double,std::micro>(Clock::now()-from).count()/3000.;
    };
    const double walk=run(nullptr,false),still=run("Aventador",false),drive=run("Aventador",true),bus=run("Scania",true);
    std::printf("PASS  a frame of the whole game: on foot %.0f, car at rest %.0f, driving %.0f, with the truck %.0f microseconds\n",walk,still,drive,bus);
    need(std::max(drive,bus)<1000.,"under a millisecond",drive,bus);
}
}

int main()
{
    check_table(); check_rest(); check_transfer(); check_bumps(); check_bends(); check_handbrake(); check_jump(); check_cliff(); check_gully(); check_ground(); check_cost();
    std::printf(failed?"CHASSIS: %d failed\n":"CHASSIS OK\n",failed);
    return failed?1:0;
}
