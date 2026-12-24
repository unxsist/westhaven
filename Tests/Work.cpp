// The work machines (IslandWork.h): every job done by a simple driver, the sand counted, loads that never end in a
// wall or under the ground, machines that never get stuck in their own hole, and the same at every picture rate.
#include "Measure.h"
#include "IslandInside.h"
#include "IslandHouse.inl"
#include "IslandShip.inl"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
using namespace measure;

namespace
{
constexpr double Pi=3.14159265358979;
bool loud=false;
std::vector<Block>& Plan()
{
    static std::vector<Block> walls=[] {
        std::vector<Block> out; std::ifstream file("Tests/World.txt"); std::string line;
        while(std::getline(file,line)) if(line[0]=='W') { std::istringstream s(line.substr(1)); Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; if(int firm=0;s>>firm) b.firm=firm!=0; if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; out.push_back(b); }
        assert(!out.empty());
        return out;
    }();
    return walls;
}
std::unique_ptr<Game> World()
{
    auto g=std::make_unique<Game>();
    g->walls=Plan();
    bool there=false;
    for(const Block& b:g->walls) there|=std::abs(b.x-(g->yards.sites[0].pit.x+Work::ShedX-3.85))<.01 && std::abs(b.y-(g->yards.sites[0].pit.y+Work::ShedY))<.01;
    if(!there) Work::Build(*g);
    return g;
}
int Lot(const char* id,int nth=0)
{
    Game g;
    for(int i=Parked;i<VehicleCount;i++) if(!std::strcmp(g.Ride(Vehicle(i)).id,id) && !nth--) return i;
    return -1;
}
const char* Names[]={"-","sand","pool","load","tower","bins","plough","hay"};

// A young driver: W, a bit of A and D, back when it does not go on, and the button. It knows nothing but the arrow.
struct Kid {
    double slip=0.,stuck=0.,back=0.,wait=0.,wrong=0.,press=.4; int dir=1; uint32_t dice=7; double most=0.,round=0.,aside=0.,calm=0.,sx=0.,sy=0.; int tries=0;
    double Roll() { dice=1664525u*dice+1013904223u; return (dice>>8)/16777216.; }
    Control Hands(const Game& g,double dt)
    {
        Control c;
        const Pose& p=g.Player();
        Waypoint to; double reach=0.;
        press-=dt;
        if(!g.yards.Goal(g,to,reach)) {
            stuck=0.; back=0.;
            if(press<=0.) { c.horn=true; press=.35+.9*Roll(); }
            return c;
        }
        const double off=Wrap(std::atan2(to.y-p.y,to.x-p.x)-p.yaw),far=std::hypot(to.x-p.x,to.y-p.y);
        if((wrong-=dt)<=0.) { wrong=.5+Roll(); slip=(Roll()-.5)*.3; }
        // Twice stuck in one place: along the wall first, and then on. (In the game the arrows lead him round.)
        if(round>0. && back<=0.) { round-=dt; c.go=p.speed<9.?1.:0.; c.steer=std::clamp(Wrap(aside-p.yaw)*2.,-1.,1.); return c; }
        if(std::hypot(p.x-sx,p.y-sy)>7.) { sx=p.x; sy=p.y; calm=0.; }
        if((calm+=dt)>7.) { calm=0.; round=std::min(14.,3.4+1.6*tries); aside=Wrap(p.yaw+off+(++tries%2?1.5:-1.5)); }      // the rail beside the motorway is a hundred and fifty metres long: every time he follows it further
        if(back>0.) { back-=dt; c.brake=1.; c.steer=dir; stuck=0.; return c; }
        c.steer=std::clamp((off+slip)*2.4,-1.,1.);
        const double want=std::min(far*.9+1.2,std::abs(off)>.7?3.5:14.);
        c.go=p.speed<want?1.:0.; if(p.speed>want+2.5) c.brake=1.;
        // Too close beside it to turn in: first back a bit.
        if(std::abs(off)>1.1 && far<7. && std::abs(p.speed)<4.) { back=1.6; dir=off>0.?-1:1; }
        stuck=std::abs(p.speed)<.4?stuck+dt:0.;
        most=std::max(most,stuck);
        if(stuck>1.4 && g.yards.arm.legs<.04) { back=1.5; dir=Roll()<.5?-1:1; }
        return c;
    }
};
double AllSand(const Game& g) { double s=0.; for(const auto& y:g.yards.sites) s+=y.pit.Volume()+y.store+y.lorry.sand; return s+g.yards.arm.sand; }
void Sound(const Game& g)
{
    const Work& w=g.yards;
    const Pose& p=g.Player();
    assert(std::isfinite(p.x+p.y+p.z+p.yaw+p.speed) && std::isfinite(w.arm.yaw+w.arm.r+w.arm.z+w.arm.ox+w.arm.oy));
    for(const auto& c:w.cargo) {
        if(c.state==Work::Cargo::Away) continue;
        assert(std::isfinite(c.x.x+c.x.y+c.x.z));
        const double half=std::min({Work::Half(c.kind).x,Work::Half(c.kind).y,Work::Half(c.kind).z});
        if(c.x.z<Ground+half-.35 && g.Floor(c.x.x,c.x.y,c.x.z)>Ground-.2) { std::printf("cargo %d at %.2f %.2f %.2f state %d\n",c.kind,c.x.x,c.x.y,c.x.z,c.state); assert(false); }
    }
    // The bales: never in the ground, and on the cart when they are on the cart. The cart hangs on the tractor.
    for(const auto& b:w.bales) {
        if(b.state==Work::Bale::Gone) continue;
        assert(std::isfinite(b.x.x+b.x.y+b.x.z+b.q.w));
        if(b.x.z<Ground+.35 && g.Floor(b.x.x,b.x.y,b.x.z)>Ground-.2) { std::printf("bale at %.2f %.2f %.2f state %d\n",b.x.x,b.x.y,b.x.z,b.state); assert(false); }
        if(b.state==Work::Bale::Aboard && w.cart.on) assert(std::hypot(b.x.x-w.cart.x,b.x.y-w.cart.y)<2.6);
    }
    if(w.cart.on) {
        const Pose& t=g.fleet[size_t(w.arm.ride)];
        assert(std::isfinite(w.cart.x+w.cart.y+w.cart.yaw+w.cart.dip) && std::abs(w.cart.dip)<.35);
        assert(std::abs(std::hypot(t.x-w.cart.x,t.y-w.cart.y)-4.9)<1.9);
    }
}
struct Outcome { double seconds=0.; int medals=0,presses=0; double sand=0.,stuck=0.; };
Outcome Do(Game& g,Kid& kid,double limit,double fps=60.,int trouble=0)
{
    Outcome r;
    const int before=g.yards.task.serial;
    const double all=AllSand(g),dt=1./fps;
    const Work::Job job=g.yards.task.job;
    const int had=g.yards.finished[job];
    double shown=0.;
    while(r.seconds<limit && g.yards.finished[job]==had) {
        Control c=kid.Hands(g,dt);
        r.presses+=c.horn;
        if(trouble==1 && std::fmod(r.seconds,11.)<dt) c.use=true;                          // out, and in again
        if(trouble==1 && g.active==Foot) { c=Control(); c.use=std::fmod(r.seconds,.5)<dt; }
        if(trouble==2 && std::fmod(r.seconds+7.,19.)<dt) c.reset=true;
        g.Step(c,dt); r.seconds+=dt;
        Sound(g);
        r.sand=std::max(r.sand,std::abs(AllSand(g)-all));
        if(loud && (shown-=dt)<=0.) {
            shown=1.; const auto& w=g.yards; const Pose& p=g.Player(); const auto& s=w.sites[size_t(w.task.site)];
            Waypoint to; double reach; const bool goal=w.Goal(g,to,reach);
            std::printf("  %5.1f %s %d/%d at %.1f %.1f yaw %.2f v %.1f  arm %.2f %.2f %.2f c%.2f sand %.2f held %d legs %.2f busy %d  lorry %.1f go%d sand %.2f wait %.1f goal %d %.1f %.1f store %.1f pool %.2f\n",r.seconds,Names[w.task.job],w.task.done,w.task.need,p.x-s.pit.x,p.y-s.pit.y,p.yaw,p.speed,w.arm.yaw,w.arm.r,w.arm.z,w.arm.curl,w.arm.sand,w.arm.held,w.arm.legs,w.Busy(),s.lorry.s,s.lorry.go,s.lorry.sand,s.lorry.wait,goal,goal?to.x-s.pit.x:0.,goal?to.y-s.pit.y:0.,s.store,s.pool);
        }
    }
    r.medals=g.yards.task.medals; r.stuck=kid.most;
    (void)before;
    return r;
}
void Cheer(Game& g,Kid& kid,double seconds) { for(double t=0.;t<seconds;t+=1./60.) { Control c; (void)kid; g.Step(c,1./60.); Sound(g); } }

void sums()
{
    double worst=0.;
    for(double r=rig::Least;r<=rig::Most;r+=.1) for(double z=-1.;z<5.6;z+=.1) {
        const double d=std::hypot(r-rig::FootX,z-rig::FootZ);
        if(d<2.75 || d>rig::Boom+rig::Stick-.07) continue;
        const auto a=Work::Bend(r,z);
        worst=std::max(worst,std::hypot(rig::FootX+rig::Boom*std::cos(a.boom)+rig::Stick*std::cos(a.stick)-r,rig::FootZ+rig::Boom*std::sin(a.boom)+rig::Stick*std::sin(a.stick)-z));
    }
    double off=0.;
    for(double r=rig::Short;r<=rig::Far;r+=.1) for(double h=7.6;h<=11.4;h+=.2) {
        if(std::hypot(r-rig::MastX,h-rig::MastZ)>14.3) continue;
        const auto m=Work::Raise(r,h);
        const double l=rig::Section+rig::Head+2.*m.slide,x=rig::MastX+std::cos(m.angle)*l+std::sin(m.angle)*rig::Drop,z=rig::MastZ+std::sin(m.angle)*l-std::cos(m.angle)*rig::Drop;
        off=std::max(off,std::hypot(x-r,z-h));
    }
    std::printf("   bones: bucket pin off by %.6f m, crane tip off by %.3f m\n",worst,off);
    assert(worst<1.e-6 && off<.5);
    std::printf("   the round of the lorry is %.1f m\n",Work::RoundLength(false));
}

void jobs(double fps)
{
    const struct { const char* id; int nth,rounds; double limit; } list[]={{"Graafmachine",0,4,240.},{"Graafmachine",1,2,240.},{"Vuilniswagen",0,2,420.},{"Hijskraan",0,6,300.},{"Hijskraan",1,3,300.},{"Tractor",1,4,400.}};
    for(const auto& l:list) {
        const int lot=Lot(l.id,l.nth);
        assert(lot>0);
        auto g=World();
        g->SetActiveForTest(Vehicle(lot));
        Kid kid;
        g->Step(Control(),1./fps);
        for(int k=0;k<l.rounds;k++) {
            const auto job=g->yards.task.job; const int part=g->yards.task.part;
            const Outcome r=Do(*g,kid,l.limit,fps);
            std::printf("   %-13s %-7s %d  %6.1f s  %2d presses  medals %d  sand off %.5f m3\n",l.id,Names[job],part,r.seconds,r.presses,r.medals,r.sand);
            if(r.seconds>=l.limit) { std::puts("   NOT DONE"); if(loud) std::exit(1); std::exit(1); }
            assert(r.sand<.01);
            Cheer(*g,kid,9.);
            assert(g->yards.task.job!=Work::Free && g->yards.task.done<g->yards.task.need);
        }
    }
}

// Whatever happens in between: out and in again, the button that puts him back, a crash.
void trouble()
{
    const struct { const char* id; int nth; double limit; } list[]={{"Graafmachine",0,300.},{"Vuilniswagen",0,600.},{"Hijskraan",0,400.},{"Tractor",1,500.}};
    for(int kind=1;kind<=2;kind++) for(const auto& l:list) {
        if(loud && (kind==1 || std::strcmp(l.id,"Vuilniswagen"))) continue;
        auto g=World();
        g->SetActiveForTest(Vehicle(Lot(l.id,l.nth)));
        Kid kid; kid.dice=uint32_t(91+kind);
        g->Step(Control(),1./60.);
        for(int k=0;k<2;k++) {
            const auto job=g->yards.task.job;
            const Outcome r=Do(*g,kid,l.limit,60.,kind);
            std::printf("   %-13s %-7s %s  %6.1f s  medals %d\n",l.id,Names[job],kind==1?"getting out and in":"put back by the button",r.seconds,r.medals);
            assert(r.seconds<l.limit && r.sand<.01);
            Cheer(*g,kid,9.);
        }
    }
}
// Halfway the ride blows up, or he calls another one and drives that for a while. The job is still there when he comes back.
void between()
{
    const struct { const char* id; double limit; } list[]={{"Graafmachine",300.},{"Vuilniswagen",600.},{"Hijskraan",400.},{"Tractor",500.}};
    for(int kind=0;kind<2;kind++) for(const auto& l:list) for(int job=0;job<2;job++) {
        auto g=World();
        const Vehicle lot=Vehicle(Lot(l.id,std::strcmp(l.id,"Tractor")?0:1));
        g->yards.turn.fill(job);
        g->SetActiveForTest(lot);
        Kid kid; kid.dice=uint32_t(17+kind+job*5);
        const double all=AllSand(*g);
        for(int i=0;i<60*14;i++) { g->Step(kid.Hands(*g,1./60.),1./60.); Sound(*g); }
        if(kind==0) {
            g->crash.Boom(*g);
            double wait=0.;
            for(;wait<60. && (wait<6. || g->active!=Foot || g->airborne || g->Swimming());wait+=1./60.) { g->Step(Control(),1./60.); Sound(*g); }
            assert(wait<60.);
            for(int i=0;i<60*12;i++) { g->Step(Control(),1./60.); Sound(*g); }
        } else {
            g->Summon(FindModel("Kart"));
            for(int i=0;i<60*12;i++) { Control c; c.go=1.; c.steer=.4*std::sin(i*.02); g->Step(c,1./60.); Sound(*g); }
        }
        assert(std::abs(AllSand(*g)-all)<.01);
        g->SetActiveForTest(lot);
        g->Step(Control(),1./60.); g->Step(Control(),1./60.);
        const auto what=g->yards.task.job;
        const Outcome r=Do(*g,kid,l.limit,60.);
        if(r.seconds>=l.limit) { Waypoint to; double reach=0.; const bool on=g->yards.Goal(*g,to,reach); std::printf("   he stands at %.1f %.1f %.1f, held %d, done %d, goal %d %.1f %.1f, cart %d\n",g->Player().x,g->Player().y,g->Player().z,g->yards.Held(),g->yards.task.done,on,to.x,to.y,g->yards.cart.on); for(const auto& b:g->yards.bales) std::printf("     bale %d at %.1f %.1f %.1f given %d\n",b.state,b.x.x,b.x.y,b.x.z,b.given); }
        std::printf("   %-13s %-7s %s  %6.1f s more\n",l.id,Names[what],kind?"after a ride in the kart":"after a big bang",r.seconds);
        assert(what!=Work::Free && r.seconds<l.limit && r.sand<.01);
    }
}
// Who does nothing but press the button gets there as well: both machines stand where they can begin.
void button()
{
    for(const char* id:{"Graafmachine","Hijskraan"}) for(int nth=0;nth<2;nth++) for(int job=0;job<(std::strcmp(id,"Hijskraan")?1:2);job++) {
        auto g=World();
        g->yards.turn.fill(job);
        g->SetActiveForTest(Vehicle(Lot(id,nth)));
        g->Step(Control(),1./60.);
        const auto what=g->yards.task.job; const int had=g->yards.finished[what];
        double t=0.;
        for(int i=0;t<150. && g->yards.finished[what]==had;i++,t+=1./60.) { Control c; c.horn=i%50==0; g->Step(c,1./60.); Sound(*g); }
        std::printf("   %-13s %-7s at yard %d with the button alone  %5.1f s\n",id,Names[what],nth+1,t);
        assert(t<150.);
    }
}
// He stops halfway and drives away: nothing is kept from him, and it goes on where it was.
void away()
{
    auto g=World();
    g->SetActiveForTest(Vehicle(Lot("Hijskraan")));
    Kid kid;
    for(int i=0;i<60*60 && g->yards.arm.held<0;i++) g->Step(kid.Hands(*g,1./60.),1./60.);
    assert(g->yards.arm.held>=0);
    // With the load on the hook he drives off, over the street and against the houses.
    Control go; go.go=1.;
    double far=0.; const Pose from=g->Player();
    for(int i=0;i<60*90;i++) { go.steer=.5*std::sin(i*.011); go.brake=i%400>340?1.:0.; go.go=go.brake>0.?0.:1.; g->Step(go,1./60.); Sound(*g); far=std::max(far,Distance(from,g->Player())); }
    std::printf("   with a load on the hook he came %.0f m far\n",far);
    assert(far>25.);
    // Every machine drives away from where it stands, whatever its arm is doing.
    for(const char* id:{"Graafmachine","Vuilniswagen","Hijskraan"}) for(int nth=0;nth<(std::strcmp(id,"Vuilniswagen")?2:1);nth++) for(double turn:{-1.,0.,1.}) {
        auto h=World();
        h->SetActiveForTest(Vehicle(Lot(id,nth)));
        Control press; press.horn=true; h->Step(press,1./60.);
        for(int i=0;i<30;i++) h->Step(Control(),1./60.);
        const Pose was=h->Player(); double most=0.,slow=0.,least=0.;
        for(int i=0;i<60*22;i++) {
            Control c; const bool back=std::fmod(i/60.,7.)>5.; c.go=back?0.:1.; c.brake=back; c.steer=turn*(back?-1.:1.);
            h->Step(c,1./60.); Sound(*h);
            most=std::max(most,Distance(was,h->Player())); slow=h->Player().speed*h->Player().speed<.04?slow+1./60.:0.; least=std::max(least,slow);
        }
        std::printf("   %-13s %d turning %+.0f: %5.1f m away, stood still %.1f s at most\n",id,nth,turn,most,least);
        assert(most>4. && least<9.);
    }
}
// Into the hole and over the heap with everything that drives, and out again.
void holes()
{
    for(const char* id:{"Graafmachine","Vuilniswagen","Hijskraan","Tractor","Kart","RedBullF1","MonsterTruck","Kever","Bus","Vliegauto","Quad"}) for(int from=0;from<6;from++) {
        auto g=World();
        const bool wet=from>3;                                  // the pool is done, and full of water
        auto& pit=g->yards.sites[0].pit;
        for(auto& h:pit.h) { const size_t k=size_t(&h-&pit.h[0]); if(pit.Hole(pit.x+double(k%Work::Side)*Work::Cell,pit.y+double(k/Work::Side)*Work::Cell)) h=-1.f; }
        if(wet) { g->yards.sites[0].pool=2.; g->yards.sites[0].swim=true; }
        g->Summon(FindModel(id));
        const bool heap=from==2 || from==3;
        g->fleet[Garage]={pit.x+(heap?Work::HeapX:Work::PitX),pit.y+(heap?Work::HeapY:Work::PitY),0.,from%2?.9:-2.1};
        g->fleet[Garage].z=g->Floor(g->fleet[Garage].x,g->fleet[Garage].y,9.);
        g->SetActiveForTest(Garage);
        const Pose was=g->Player(); double out=-1.;
        for(int i=0;i<60*25 && out<0.;i++) {
            Control c; const bool back=std::fmod(i/60.,6.)>4.; c.go=!back; c.brake=back; c.steer=back?.6:0.;
            g->Step(c,1./60.); Sound(*g);
            if(Distance(was,g->Player())>8.) out=i/60.;
        }
        if(out<0. || out>6.) std::printf("   %-13s %s: out after %.1f s\n",id,heap?"on the heap":wet?"in the pool":"in the hole",out);
        assert(out>=0.);
    }
    std::puts("PASS  eleven rides out of the hole, out of the pool and off the heap");
    // He walks into the pool from every side, swims and climbs out again, with nothing but the one key.
    double longest=0.;
    for(int way=0;way<12;way++) {
        auto g=World();
        auto& s=g->yards.sites[0];
        for(auto& h:s.pit.h) { const size_t k=size_t(&h-&s.pit.h[0]); if(s.pit.Hole(s.pit.x+double(k%Work::Side)*Work::Cell,s.pit.y+double(k/Work::Side)*Work::Cell)) h=float(-Work::PitDeep-.14); }
        s.pool=2.; s.swim=true;
        const double a=way*6.283185/12.,x=s.pit.x+Work::PitX,y=s.pit.y+Work::PitY;
        g->SetActiveForTest(Foot);
        g->fleet[Foot]={x-5.6*std::cos(a),y-5.6*std::sin(a),0.,a};
        g->fleet[Foot].z=g->Floor(g->fleet[Foot].x,g->fleet[Foot].y,2.);
        bool swam=false; double out=-1.;
        for(int i=0;i<60*30 && out<0.;i++) {
            Control c; c.go=1.; c.viewYaw=a; g->Step(c,1./60.); Sound(*g);
            swam|=g->Swimming();
            if(swam && !g->Swimming() && !s.pit.Hole(g->Player().x,g->Player().y,.1) && !g->airborne) out=i/60.;
        }
        if(!swam || out<0.) std::printf("   swimming, way %d: swam %d, out %.1f, at %.1f %.1f %.2f\n",way,swam,out,g->Player().x-s.pit.x,g->Player().y-s.pit.y,g->Player().z);
        assert(swam && out>0.); longest=std::max(longest,out);
    }
    std::printf("PASS  swimming in the pool he dug, and out again within %.0f s\n",longest);
}
// The same at 30, 60 and 144 pictures a second.
void rates()
{
    const struct { const char* id; int nth; } list[]={{"Graafmachine",0},{"Vuilniswagen",0},{"Hijskraan",0}};
    for(const auto& l:list) {
        double first=0.; int done=0;
        for(double fps:{60.,30.,144.}) {
            auto g=World();
            g->SetActiveForTest(Vehicle(Lot(l.id,l.nth)));
            // Presses on the clock, not on the picture.
            int pressed=0; double t=0.;
            if(!std::strcmp(l.id,"Vuilniswagen")) { g->fleet[g->active]={-640.8,-5.7,Ground,0.}; }
            while(t<26.) { Control c; if(int(t/1.5)>=pressed) { c.horn=true; ++pressed; } g->Step(c,1./fps); t+=1./fps; }
            const auto& w=g->yards; const double sum=w.sites[0].lorry.sand+w.sites[0].store+w.arm.r+w.arm.z+w.arm.load*10.+w.arm.held+w.task.done;
            std::printf("   %-13s %3.0f fps: %d done, %.3f\n",l.id,fps,w.task.done,sum);
            if(fps==60.) { first=sum; done=w.task.done; } else assert(w.task.done==done && std::abs(sum-first)<.6);
        }
    }
}
// Called from the garage, wherever he stands around the yard or the field and whichever way he looks: both jobs get done.
void starts()
{
    static constexpr double Yard[][2]={{-22.,-3.},{58.,-3.},{16.,44.},{46.,32.},{4.,29.},{-8.,35.}},Land[][2]={{-22.,12.},{58.,14.},{20.,66.},{16.,-34.},{104.,6.},{44.,-26.}};
    for(const char* id:{"Graafmachine","Vuilniswagen","Hijskraan","Tractor"}) for(int job=0;job<2;job++) {
        double least=1.e9,most=0.;
        for(int k=0;k<6;k++) {
            const bool farm=!std::strcmp(id,"Tractor");
            auto g=World();
            g->yards.turn.fill(job);
            const auto& s=g->yards.sites[size_t(k%2)];
            Pose at; at.x=farm?Work::FarmLeft+Land[k][0]:s.pit.x+Yard[k][0]; at.y=farm?Work::FarmTop+Land[k][1]:s.pit.y+Yard[k][1]; at.yaw=k*2.1; at.z=g->Floor(at.x,at.y,9.);
            g->fleet[Foot]=at; g->SetActiveForTest(Foot);
            g->Step(Control(),1./60.);
            g->Summon(FindModel(id));
            for(int i=0;i<30;i++) g->Step(Control(),1./60.);
            Kid kid; kid.dice=uint32_t(31+k*7+job);
            const auto what=g->yards.task.job;
            const Outcome r=Do(*g,kid,600.,60.);
            if(r.seconds>=600.) std::printf("   %s %s from %.0f %.0f: NOT DONE, at %.1f %.1f, %d of %d\n",id,Names[what],at.x,at.y,g->Player().x-s.pit.x,g->Player().y-s.pit.y,g->yards.task.done,g->yards.task.need);
            assert(r.seconds<600. && r.sand<.01);
            least=std::min(least,r.seconds); most=std::max(most,r.seconds);
        }
        std::printf("   %-13s job %d from six places: %5.1f to %5.1f s\n",id,job+1,least,most);
    }
    std::puts("PASS  both jobs of all four machines, called anywhere near");
}
// Halfway the tower something drives into it, with the next piece on the hook or not: he builds it all the same.
void knocked()
{
    for(int kind=0;kind<4;kind++) {
        auto g=World();
        g->yards.turn.fill(1);
        const Vehicle lot=Vehicle(Lot("Hijskraan",kind%2));
        g->SetActiveForTest(lot);
        Kid kid; kid.dice=uint32_t(9+kind);
        double t=0.; auto& w=g->yards;
        for(;t<300. && !(w.task.job==Work::Tower && w.task.done==1+kind/2 && !w.Busy() && (w.arm.held>=0)==(kind!=2));t+=1./60.) { g->Step(kid.Hands(*g,1./60.),1./60.); Sound(*g); }
        assert(t<300.);
        for(auto& c:w.cargo) if(c.site==w.task.site && c.kind==Work::BoxRed && c.body>=0) { auto& b=g->bodies.bodies[size_t(c.body)]; b.x.x+=kind%2?1.6:2.4; g->bodies.Moved(c.body); g->bodies.Wake(c.body); }
        double more=0.;
        for(;more<400. && !w.finished[Work::Tower];more+=1./60.) { g->Step(kid.Hands(*g,1./60.),1./60.); Sound(*g); }
        std::printf("   the tower with %d knocked about: done %.1f s later\n",1+kind/2,more);
        assert(more<400.);
    }
    // And where it has to stand lies a fallen fence, or he left his car there.
    for(int kind=0;kind<3;kind++) {
        auto g=World();
        g->yards.turn.fill(1);
        auto& w=g->yards;
        const auto& s=w.sites[0];
        const double x=s.pit.x-8.2,y=s.pit.y+5.6;
        if(kind<2) for(int i=0;i<3;i++) g->bodies.Add(body::Tag::Scenery,-300-i,body::BoxForm(kind?body::Vec{1.7,.04,1.}:body::Vec{.3,1.1,.28}),kind?.06:.4,{x+(kind?-1.5+1.3*i:1.+i),y+(kind?.9:0.),Ground+(kind?.1+.12*i:.3)},body::Attitude(kind?.5*i:0.,0.,kind?1.5708:0.));
        else { g->Summon(FindModel("Scania")); g->fleet[g->active]={x+.5,y,Ground,.4}; g->Step(Control(),1./60.); }
        const Vehicle lot=Vehicle(Lot("Hijskraan",0));
        g->SetActiveForTest(lot);
        Kid kid; kid.dice=uint32_t(19+kind);
        double t=0.;
        for(;t<400. && !w.finished[Work::Tower];t+=1./60.) { g->Step(kid.Hands(*g,1./60.),1./60.); Sound(*g); }
        if(kind==2) { const Pose& q=g->fleet[Garage]; std::printf("   the lorry went to %.1f %.1f\n",q.x-s.pit.x,q.y-s.pit.y); assert(g->present[Garage] && std::hypot(q.x-x,q.y-y)>8.); }
        std::printf("   the tower where %s: done after %.1f s\n",kind==2?"a lorry was left":kind?"a fence lies":"beams lie",t);
        assert(t<45.);
    }
    std::puts("PASS  the tower gets built, also when something drives into it");
}
// What the crane needs next fell over and is gone, while he stands beside the place where the new one comes, or right on it: it comes all the same, and he gets the job done.
struct Wait { double came=-1.,done=-1.; bool aside=false; };
Wait Waiting(int piece,int where,int look)
{
    Wait r;
    auto g=World(); auto& w=g->yards;
    w.turn.fill(piece==3?4:1);                          // the three pieces of the tower, and the pipes, that lie closest to him
    const Vehicle lot=Vehicle(Lot("Hijskraan",look%2));
    g->SetActiveForTest(lot);
    Kid kid; kid.dice=uint32_t(40+piece*13+where*5+look);
    g->Step(Control(),1./60.);                          // he gets in, and the job is chosen
    double t=0.;
    for(;t<300. && !(w.task.done==piece%3 && w.arm.held<0 && !w.Busy());t+=1./60.) { g->Step(kid.Hands(*g,1./60.),1./60.); Sound(*g); }
    const auto& s=w.sites[size_t(w.task.site)];
    const auto tell=[&](const char* what) {
        const Pose& p=g->Player(); std::printf("   piece %d, place %d, look %d: %s, %d of %d, at %.1f %.1f yaw %.2f, holds %d, legs %.2f\n",piece,where,look,what,w.task.done,w.task.need,p.x-s.pit.x,p.y-s.pit.y,p.yaw,w.arm.held,w.arm.legs);
        for(const auto& c:w.cargo) if(c.site==w.task.site) std::printf("      thing %d state %d at %.1f %.1f %.2f\n",c.kind,c.state,c.x.x-s.pit.x,c.x.y-s.pit.y,c.x.z);
    };
    const int next=w.Wanted();
    if(t>=300. || next<0) { tell("does not get as far as that"); return r; }
    auto& c=w.cargo[size_t(next)];
    if(c.body>=0) g->bodies.Drop(c.body);
    c.body=-1; c.state=Work::Cargo::Away; c.lost=1.;
    const double sx=s.pit.x-3.5,sy=s.pit.y+14.,part=where==0?0.:where==1?.55:1.;      // where the arrow sends him, on the way to it, and on the place itself
    Pose& p=g->fleet[lot]; p={sx+(c.home.x-sx)*part,sy+(c.home.y-sy)*part,Ground,look*Pi*.5+.3}; p.speed=0.;
    // Standing on it he may have knocked the tower over: then it is another load that he waits for.
    const auto there=[&] { const int k=w.Wanted(); return k>=0 && w.cargo[size_t(k)].state!=Work::Cargo::Away; };
    for(t=0.;t<60. && (t<2. || !there());t+=1./60.) { g->Step(Control(),1./60.); Sound(*g); }
    if(!there()) { tell("nothing comes"); return r; }
    r.came=t; r.aside=c.state!=Work::Cargo::Away && std::hypot(c.x.x-c.home.x,c.x.y-c.home.y)>1.;
    if(loud) tell("there it is");
    const Outcome o=Do(*g,kid,400.);
    if(o.seconds>=400.) { tell("NOT DONE"); return r; }
    r.done=o.seconds; return r;
}
void waits()
{
    double longest=0.,all=0.; int count=0,aside=0,bad=0;
    for(int piece=0;piece<4;piece++) for(int where=0;where<3;where++) for(int look=0;look<4;look++) {
        const Wait r=Waiting(piece,where,look);
        ++count; aside+=r.aside; bad+=r.came<0. || r.done<0.;
        longest=std::max(longest,r.came); all=std::max(all,r.done);
    }
    std::printf("%s  a new load comes, wherever he waits for it: %d times, %d beside its place, after %.1f s at most, and the job done within %.0f s; %d wrong\n",bad?"WRONG":"PASS",count,aside,longest,all,bad);
    assert(!bad);
}
// The bales are rolling off the cart when it goes wrong: a bang, the button that puts him back, or he steps out and walks away.
void halfway()
{
    for(int kind=0;kind<3;kind++) {
        auto g=World();
        g->yards.turn.fill(1);
        const Vehicle lot=Vehicle(Lot("Tractor",1));
        g->SetActiveForTest(lot);
        Kid kid; kid.dice=uint32_t(5+kind);
        double t=0.;
        for(;t<300. && g->yards.tipping<1.1;t+=1./60.) { g->Step(kid.Hands(*g,1./60.),1./60.); Sound(*g); }
        assert(t<300.);
        if(kind==0) g->crash.Boom(*g);
        for(int i=0;i<60*25;i++) { Control c; c.reset=kind==1 && i==0; c.use=kind==2 && i==0; if(g->active==Foot) c.go=1.; g->Step(c,1./60.); Sound(*g); }
        if(g->active!=lot) g->SetActiveForTest(lot);
        g->Step(Control(),1./60.);
        double more=0.;
        for(;more<400. && !g->yards.finished[Work::Hay];more+=1./60.) { g->Step(kid.Hands(*g,1./60.),1./60.); Sound(*g); }
        std::printf("   halfway the unloading %s: done %.1f s later\n",kind==0?"a bang":kind==1?"the reset":"he walks away",more);
        assert(more<400.);
    }
}
// Along the bales at every picture rate: the same ones on the cart, and the cart in the same place.
void carts()
{
    double x=0.,y=0.; int held=0;
    for(double fps:{60.,30.,144.}) {
        auto g=World();
        g->yards.turn.fill(1);
        const Vehicle lot=Vehicle(Lot("Tractor",1));
        g->SetActiveForTest(lot);
        for(int i=0;i<int(fps*4.);i++) g->Step(Control(),1./fps);
        g->fleet[lot]={Work::FarmLeft-9.,Work::FarmTop-10.5,Ground,0.};
        double t=0.; int most=0;
        while(t<15.) { Control c; c.go=1.; g->Step(c,1./fps); t+=1./fps; Sound(*g); most=std::max(most,g->yards.Held()); }
        std::printf("   cart %3.0f fps: %d bales, at %.2f %.2f\n",fps,most,g->yards.cart.x-Work::MeadowX,g->yards.cart.y-Work::MeadowY);
        if(fps==60.) { x=g->yards.cart.x; y=g->yards.cart.y; held=most; assert(held>=2); }
        else assert(most==held && std::hypot(g->yards.cart.x-x,g->yards.cart.y-y)<1.);
    }
}
// What is kept between sessions, and what is made of nonsense.
void kept()
{
    Work w; w.finished={0,3,1,4,0,2,9,6}; w.best={0,3,2,1,0,3,3,2}; w.turn={0,4,1,2,7};
    Work v; v.Unpack(w.Pack());
    assert(v.finished==w.finished && v.best==w.best && v.turn==w.turn && v.Pack()==w.Pack());
    const std::string good=w.Pack();
    for(size_t k=0;k<=good.size();k++) { Work c; c.Unpack(good.substr(0,k)); Work d; d.Unpack(good.substr(k)); }
    uint32_t dice=5;
    for(int i=0;i<20000;i++) {
        std::string s=good; const int n=1+int(dice%9);
        for(int k=0;k<n;k++) { dice=1664525u*dice+1013904223u; s[(dice>>9)%s.size()]=char(dice>>24); }
        Work c; c.Unpack(s);
        for(int f:c.finished) assert(f>=0 && f<=9999);
        for(int b:c.best) assert(b>=0 && b<=3);
        for(int b:c.turn) assert(b>=0 && b<=9999);
    }
    Work c; c.Unpack("99999999999999999999.77777,-5.-3;4444444444444444444444444"); assert(c.finished[0]==9999 && c.best[0]==3 && c.turn[0]==9999);
    std::printf("PASS  the save: \"%s\", and twenty thousand damaged ones\n",good.c_str());
}
}

int main(int argc,char**)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    loud=argc>1;
    if(std::getenv("ONLY")) { knocked(); waits(); return 0; }
    sums();
    jobs(60.);
    button(); starts(); between();
    std::puts("PASS  with the button alone, after a bang, and after another ride");
    trouble(); away(); holes(); rates(); carts(); halfway(); knocked(); waits(); kept();
    std::puts("ALL PASS");
}
