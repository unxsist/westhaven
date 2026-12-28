// The black box: an ordinary ride writes nothing down, and everything that goes wrong is written down once, at its own place, with the way it ended.
// Then a wild session of three hours: the file stays small and looking costs nothing. And the last forty files stay, whatever else lies in the folder.
#include "../Source/Eiland/IslandDoos.h"
#include "../Source/Eiland/IslandSpelers.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <random>
using namespace island;
using namespace island::doos;

static int bad=0;
#define CHECK(x) do { if(!(x)) { if(++bad<40) std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)

constexpr double Dt=1./60.;
struct Play
{
    Box box; Seen l;
    Play() { box.player=2; box.begun="2026-01-02 15:04"; box.stamp="7"; box.road=[](double,double y) { return std::abs(y)<4.; }; l.real=Dt; l.ride=5; l.on=On::Wheels; Lens(); }
    void Lens() { l.ex=l.x-7.*std::cos(l.yaw); l.ey=l.y-7.*std::sin(l.yaw); l.ez=l.z+2.5; }
    void For(double seconds,const std::function<void(double)>& each={}) { for(double t=0.;t<seconds;t+=Dt) { if(each) each(t); l.x+=l.speed*Dt; Lens(); box.See(l); l.reset=l.moved=l.cut=false; } }
    void Screens(Screen s,const char* by) { box.Press(by); l.screen=s; box.See(l); }
    int Wrong() const { return box.stuck.n+box.slip.n+box.back.n+box.self.n+box.net.n+box.bang.n+box.blast.n+box.push.n+box.jerk.n+box.shift.n+box.dead.n+box.lates+int(box.down.size()); }
};

struct Shelf : spelers::Disk
{
    std::map<std::string,std::string> files; bool full=false; int64_t age=0;
    bool Read(const std::string& p,std::string& o) override { const auto f=files.find(p); if(f==files.end()) return false; o=f->second; return true; }
    bool Write(const std::string& p,const std::string& b) override { if(full) return false; files[p]=b; return true; }
    bool Move(const std::string& a,const std::string& b) override { if(!files.count(a)) return false; files[b]=files[a]; files.erase(a); return true; }
    bool Make(const std::string&) override { return true; }
    bool Drop(const std::string& p) override { return files.erase(p)>0; }
    bool There(const std::string& p) override { return files.count(p)>0; }
    int64_t When(const std::string&) override { return age; }
    std::vector<Entry> List(const std::string& folder) override { std::vector<Entry> all; for(const auto& f:files) if(f.first.compare(0,folder.size()+1,folder+"/")==0) all.push_back({f.first.substr(folder.size()+1),false}); return all; }
    std::shared_ptr<void> Claim(const std::string&) override { return nullptr; }
};

static std::string Ride(int id) { return id?"Wagen "+std::to_string(id):"te voet"; }
static std::string Where(double x,double) { return x<0.?"Het | dorp":"De haven"; }
static bool Has(const std::string& s,const char* what) { return s.find(what)!=std::string::npos; }

int main()
{
    {   // An ordinary drive: gas, a bend, braking to a stop, waiting, looking round with the mouse, the pause, the map to somewhere else. Nothing is wrong.
        Play p; p.l.wants=1.;
        p.For(6.,[&](double t) { p.l.speed=std::min(30.,t*9.); });
        p.For(3.,[&](double) { p.l.hand=.09; p.l.yaw+=.09; }); p.l.hand=0.;
        p.For(2.,[&](double t) { p.l.speed=std::max(0.,30.-t*22.); }); p.l.speed=0.; p.l.wants=0.;
        p.For(20.);
        p.Screens(Screen::Pause,"Escape"); p.For(5.); p.Screens(Screen::Garage,"Shop"); p.For(8.); p.Screens(Screen::Play,"Go"); p.For(1.);
        p.Screens(Screen::Map,"M"); p.For(6.); p.box.Press("MapGo"); p.l.screen=Screen::Play; p.l.moved=true; p.l.cut=true; p.l.x=3000.; p.l.y=-700.; p.For(3.);
        CHECK(p.Wrong()==0); CHECK(p.box.shown.size()==3); CHECK(p.box.shown[0].shut=="Shop"); CHECK(p.box.shown[1].shut=="Go"); CHECK(p.box.shown[2].what==Screen::Map && p.box.shown[2].shut=="MapGo");
        CHECK(std::abs(p.box.total[size_t(Screen::Pause)].sum-5.)<.2); CHECK(p.box.total[size_t(Screen::Pause)].brief==0); CHECK(p.box.rides.size()==1); CHECK(p.box.rides[0].way>150. && p.box.rides[0].way<400.);
        if(p.Wrong()) std::printf("%s",p.box.Text(Ride,Where).c_str());
    }
    {   // Stuck, five ways out of it. Held by something, or in the air, it is not being stuck.
        const auto stuck=[](const std::function<void(Play&)>& out,const char* how) {
            Play p; p.l.x=-40.; p.l.wants=1.; p.For(8.); out(p); p.l.wants=0.; p.For(4.);
            CHECK(p.box.stuck.n==1); CHECK(!p.box.stuck.all.empty() && p.box.stuck.all[0].how==how); CHECK(!p.box.stuck.all.empty() && p.box.stuck.all[0].most>7.5 && p.box.stuck.all[0].most<8.6);
            if(!p.box.stuck.all.empty() && p.box.stuck.all[0].how!=how) std::printf("  %s, not %s\n",p.box.stuck.all[0].how.c_str(),how);
        };
        stuck([](Play& p) { p.l.speed=8.; p.For(1.); p.l.speed=0.; },"zelf");
        stuck([](Play& p) { p.l.reset=true; p.For(.1); },"R");
        stuck([](Play& p) { p.l.ride=0; p.l.on=On::Foot; p.For(.1); },"stapte-uit");
        stuck([](Play& p) { p.l.wants=0.; p.For(3.); },"hield-op");
        stuck([](Play& p) { p.Screens(Screen::Map,"M"); p.For(2.); p.Screens(Screen::Play,"M"); p.l.wants=0.; },"kaart");
        Play p; p.l.wants=1.; p.l.held=true; p.For(9.); p.l.held=false; p.l.aloft=true; p.For(9.); CHECK(p.box.stuck.n==0);
        Play q; q.l.x=-40.; for(int i=0;i<3;i++) { q.l.wants=1.; q.For(5.); q.l.wants=0.; q.l.reset=true; q.For(3.); }        // three times at the same place is one line
        CHECK(q.box.stuck.n==3 && q.box.stuck.all.size()==1 && q.box.stuck.all[0].n==3 && q.box.back.n==3); CHECK(Has(q.box.Text(Ride,Where),"vast n=3")); CHECK(Has(q.box.Text(Ride,Where),"| Het   dorp"));
    }
    {   // He stays at one place for a while: a look round on foot, or a car that waits. Not while the pause is open, nor while he drives.
        Play p; p.l.speed=10.; p.For(20.); CHECK(p.box.rest.n==0); p.l.speed=0.; p.For(40.); CHECK(p.box.rest.n==0); CHECK(Has(p.box.Text(Ride,Where),"tel stil n=1"));       // he stands there still
        p.l.speed=10.; p.For(2.); CHECK(p.box.rest.n==1 && p.box.rest.all[0].most>39. && p.box.rest.all[0].most<42.);
        p.l.speed=0.; p.Screens(Screen::Pause,"Escape"); p.For(60.); p.Screens(Screen::Play,"Escape"); p.For(5.); p.l.speed=10.; p.For(2.); CHECK(p.box.rest.n==1);
    }
    {   // Set down by the game: counted, but not at the start of a race, where he is kept for a moment.
        Play p; p.For(3.); p.l.moved=true; p.l.x+=60.; p.For(1.); CHECK(p.box.self.n==1); p.l.held=true; p.l.moved=true; p.l.x+=60.; p.For(3.); CHECK(p.box.self.n==1); p.l.held=false; p.l.nets=1; p.For(1.); CHECK(p.box.net.n==1);
        CHECK(p.box.bang.n==0 && p.box.jerk.n==0 && p.box.shift.n==0);
    }
    {   // Off the road and back within ten seconds is a slip, longer is a trip into the country. A crawl is neither.
        Play p; p.l.wants=1.; p.l.speed=15.; p.For(4.); p.l.y=9.; p.For(3.); p.l.y=0.; p.For(3.); CHECK(p.box.slip.n==1); CHECK(p.box.slip.all[0].most>2.4 && p.box.slip.all[0].most<3.6);
        p.l.y=9.; p.For(14.); p.l.y=0.; p.For(3.); CHECK(p.box.slip.n==1); CHECK(p.box.off>15. && p.box.off<18.); CHECK(p.box.onRoad>8.);
        p.l.speed=2.; p.l.y=9.; p.For(3.); p.l.y=0.; p.For(3.); CHECK(p.box.slip.n==1);
    }
    {   // Bangs: a wall at 20 m/s, not a hard stop, and his ride that blows up.
        Play p; p.l.wants=1.; p.l.speed=20.; p.For(2.); p.l.speed=3.; p.For(2.); CHECK(p.box.bang.n==1); CHECK(std::abs(p.box.bang.all[0].most-17.)<1.);
        p.l.speed=20.; p.For(2.,[&](double t) { p.l.speed=std::max(0.,20.-26.*t); }); CHECK(p.box.bang.n==1);
        p.l.blasts=1; p.l.ride=0; p.l.on=On::Foot; p.For(2.); CHECK(p.box.blast.n==1 && p.box.blast.all[0].ride==5);
    }
    {   // The graphics card is full for two seconds.
        Play p; p.For(2.); CHECK(!Has(p.box.Text(Ride,Where),"kaart over")); p.l.over=134.; p.For(1.); p.l.over=90.; p.For(1.); p.l.over=0.; p.For(2.); CHECK(Has(p.box.Text(Ride,Where),"kaart over=134 s=2 t=2\n")); CHECK(p.Wrong()==0);
    }
    {   // The camera: swinging by itself, jumping, and close against him. His own hand and a new picture on purpose are none of these.
        Play p; p.For(2.); p.l.yaw+=.6; p.For(2.); CHECK(p.box.jerk.n==1 && std::abs(p.box.jerk.all[0].most-34.)<2.); p.l.yaw+=.6; p.l.hand=.6; p.For(Dt); p.l.hand=0.; p.For(2.); CHECK(p.box.jerk.n==1);
        p.l.yaw+=2.; p.l.cut=true; p.For(2.); CHECK(p.box.jerk.n==1 && p.box.shift.n==0);
        Seen off=p.l; off.ez+=1.5; p.box.See(off); CHECK(p.box.shift.n==1); p.For(2.); CHECK(p.box.shift.n==1);       // and back, at once, is the same one
        p.l.arm=.3; p.For(3.); p.l.arm=1.; p.For(1.); CHECK(p.box.push.n==1 && std::abs(p.box.push.all[0].most-3.)<.1); p.l.arm=.3; p.l.own=true; p.For(3.); CHECK(p.box.push.n==1);
    }
    {   // Right after the pencil it says so; right after the map he was set down, and then it is nothing.
        Play p; p.For(2.); p.Screens(Screen::Pencil,"P"); p.For(3.); p.Screens(Screen::Play,"Escape"); p.For(.3); p.l.yaw+=.6; p.For(2.); CHECK(p.box.jerk.n==1 && p.box.jerk.all[0].how=="na-potlood");
        p.Screens(Screen::Map,"M"); p.For(2.); p.l.moved=p.l.cut=true; p.l.x+=900.; p.l.screen=Screen::Play; p.For(.1); p.l.yaw+=.6; p.For(2.); CHECK(p.box.jerk.n==1 && p.box.shift.n==0);
    }
    {   // Slow pictures by the minute, a PC that slept is not one of them.
        Play p; for(int i=0;i<200;i++) { p.For(.5); p.l.real=.03+.0001*i; p.box.See(p.l); p.l.real=Dt; }
        CHECK(p.box.lates==200); CHECK(p.box.late.size()==10); int all=0; for(const auto n:p.box.lateIn) all+=n; CHECK(all==200); CHECK(p.box.lateIn.size()==2);
        p.l.real=40.; p.box.See(p.l); p.l.real=Dt; CHECK(p.box.lates==200 && p.box.holes>39.); for(const auto& e:p.box.late) CHECK(e.ms>48.);
    }
    {   // Presses for nothing: only when nothing comes of it.
        Play p; p.l.ride=0; p.l.on=On::Foot; p.For(1.); p.box.Press("E",2); p.For(1.); CHECK(p.box.dead.n==1); p.box.Press("E",2); p.box.Did(); p.For(1.); CHECK(p.box.dead.n==1);
        p.box.Press("E",2); p.l.ride=5; p.l.on=On::Wheels; p.For(1.); CHECK(p.box.dead.n==1); p.box.Press("G",1); p.l.screen=Screen::Garage; p.For(1.); p.Screens(Screen::Play,"Escape"); p.For(1.); CHECK(p.box.dead.n==1);
        p.box.Press("G",1); p.For(1.); CHECK(p.box.dead.n==2); p.Screens(Screen::Toybox,"B"); p.For(1.); p.Screens(Screen::Play,"B"); CHECK(p.box.total[size_t(Screen::Toybox)].brief==1); CHECK(Has(p.box.Text(Ride,Where),"scherm speeldoos n=1")); 
    }
    {   // Coming down: gently, hard, with a bang, and nearly.
        Play p; p.l.on=On::Air; p.l.speed=30.;
        const auto up=[&] { p.l.aloft=true; p.l.sinks=-8.; p.For(12.,[&](double t) { p.l.high=8.*t; }); };
        const auto to=[&](double sinks,double low) { p.l.sinks=sinks; p.For(std::max(0.,(p.l.high-low)/sinks),[&](double) { p.l.high-=sinks*Dt; }); };
        up(); to(4.,0.); p.l.aloft=false; p.l.high=p.l.sinks=0.; p.For(2.); up(); to(11.,0.); p.l.aloft=false; p.l.high=p.l.sinks=0.; p.For(2.);
        up(); to(5.,9.); p.l.sinks=-8.; p.For(12.,[&](double) { p.l.high+=8.*Dt; }); to(25.,0.); p.l.blasts++; p.l.ride=0; p.l.on=On::Foot; p.l.aloft=false; p.For(2.);
        std::string how; for(const auto& e:p.box.down) how+=e.how; CHECK(how=="zhdk"); if(how!="zhdk") std::printf("  landings: %s\n",how.c_str());
    }
    {   // Three wild hours: small, cheap, and whole.
        Play p; std::mt19937 dice(7); std::uniform_real_distribution<double> d(0.,1.); std::vector<Seen> all; Seen l=p.l;
        for(int i=0;i<3*3600*60;i++) {
            if(d(dice)<.002) l.screen=Screen(int(d(dice)*int(Screen::Count))); if(d(dice)<.004) l.screen=Screen::Play;
            if(d(dice)<.0006) { l.ride=int(d(dice)*110.); l.on=On(int(d(dice)*4.)); } if(d(dice)<.0004) { l.x=9000.*d(dice)-4000.; l.y=7000.*d(dice)-3500.; }
            if(d(dice)<.01) l.wants=d(dice); if(d(dice)<.01) l.speed=45.*d(dice); if(d(dice)<.004) l.speed=0.; if(d(dice)<.004) l.aloft=!l.aloft; if(d(dice)<.0005) ++l.blasts; if(d(dice)<.0005) ++l.nets;
            l.reset=d(dice)<.0006; l.moved=d(dice)<.0003; l.real=d(dice)<.01?.05*d(dice):Dt; l.x+=l.speed*Dt; l.y+=.2*l.speed*Dt; l.high=l.aloft?80.*d(dice):0.; l.sinks=20.*d(dice)-10.; l.arm=d(dice)<.002?.2:l.arm<.3 && d(dice)>.01?.2:1.; l.yaw=d(dice)<.002?6.*d(dice):l.yaw;
            l.ex=l.x-6.; l.ey=l.y; l.ez=l.z+2.; all.push_back(l);
        }
        const auto t0=std::chrono::steady_clock::now(); int k=0;
        for(const Seen& e:all) { if(++k%400==0) p.box.Press("key"+std::to_string(k%77),k%3); if(k%900==0) p.box.Missed(); p.box.See(e); }
        const double us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count()/double(all.size());
        const auto t1=std::chrono::steady_clock::now(); const std::string text=p.box.Text(Ride,Where); const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t1).count();
        std::printf("a picture costs %.3f us, the text %.2f ms; %zu bytes for three wild hours\n",us,ms,text.size());
        CHECK(us<3.); CHECK(text.size()<40000); CHECK(text.compare(0,7,"doos 1\n")==0); CHECK(text.size()>7 && text.compare(text.size()-6,6,"einde\n")==0);
        for(const char* word:{"vast ","terug ","vanzelf ","klem ","klap ","knal ","ruk ","dood ","landing ","beeld ","rit ","vak "}) CHECK(Has(text,(std::string("\n")+word).c_str()));
        double seen=0.; for(const auto& r:p.box.rides) seen+=r.time; CHECK(std::abs(seen-p.box.Played())<1.);
    }
    {   // The last forty. What somebody else put there stays, a full disk harms nothing.
        Shelf disk; disk.files["Doos/lees mij, dit is een lang verhaal.txt"]="x"; disk.files["Doos/2026-01-01_10-00-00_iets-anders-van-hem.txt"]="x"; char name[64];
        for(int i=0;i<47;i++) { std::snprintf(name,sizeof name,"2026-02-%02d_10-%02d-00_speler%d.txt",1+i/24,i%24,1+i%3); CHECK(Write(disk,"Doos",name,"doos 1\n")); CHECK(Write(disk,"Doos",name,"doos 1\neinde\n")); }
        CHECK(disk.files.size()==42); CHECK(disk.files.count("Doos/2026-02-01_10-06-00_speler1.txt")==0); CHECK(disk.files.count("Doos/2026-02-01_10-07-00_speler2.txt")==1); CHECK(disk.files["Doos/"+std::string(name)]=="doos 1\neinde\n");
        disk.full=true; CHECK(!Write(disk,"Doos","2026-03-01_10-00-00_speler1.txt","y")); CHECK(disk.files.size()==42);
        disk.full=false; disk.files["Doos/2026-02-09_10-00-00_speler1.txt.tmp"]="half"; CHECK(Write(disk,"Doos",name,"z")); CHECK(disk.files.size()==42);
    }
    std::printf(bad?"%d WRONG\n":"the box is good\n",bad);
    return bad?1:0;
}
