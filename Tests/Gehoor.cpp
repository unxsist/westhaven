// What he hears: the mixer (no cracks, never too loud, cheap) and the ears that tell it what to play (a step for every
// step, a voice for every ride, silence when it is over). Whole trips with the real game, without a renderer.
//   Gehoor                                     the checks, with made-up sounds
//   Gehoor <folder of sounds> <trip> <out.wav> one trip with the real sounds, to look at and to listen to
#undef NDEBUG
#include "IslandGehoor.h"
#if __has_include("IslandShape.h")
#include "IslandShape.h"
#include "IslandSites.h"
#include "IslandCityPlan.h"
#define KLANK_WOOD
#endif
#include <algorithm>
#include <ctime>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <string>

using namespace island;
using klank::Bus;
static int bad=0;
static void Check(bool ok,const char* what) { if(!ok) { ++bad; std::printf("FAIL  %s\n",what); } }

struct Shelf { std::vector<std::unique_ptr<klank::Tune>> all; int files=0; };
static klank::Tune* Load(Shelf& shelf,const std::string& path)
{
    static std::map<std::string,std::unique_ptr<klank::Tune>> known;                  // a second trip in the same run does not read them again
    if(const auto it=known.find(path);it!=known.end()) { shelf.files++; return it->second.get(); }
    std::ifstream f(path,std::ios::binary);
    if(!f) return nullptr;
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
    auto t=std::make_unique<klank::Tune>();
    if(!klank::Read(bytes.data(),bytes.size(),*t)) { std::printf("FAIL  cannot read %s\n",path.c_str()); ++bad; return nullptr; }
    shelf.files++; return (known[path]=std::move(t)).get();
}
static int Add(klank::Mixer& m,klank::Tune* t) { return t?m.AddWave({t->data.data(),int(t->data.size())/t->channels,t->rate}):-1; }
static bool AddEngine(klank::Mixer& m,gehoor::Ears& ears,int v,klank::Tune* t)
{
    if(!t || t->layers.empty()) return false;
    klank::Engine e; e.wave={t->data.data(),int(t->data.size()),t->rate};
    for(const klank::Layer& y:t->layers) (y.pull?e.pull:e.coast).push_back(y);
    ears.engine[size_t(v)]=m.AddEngine(std::move(e));
    return true;
}
// The work folder first, and what is not there from the folder of the game.
static void Furnish(klank::Mixer& m,gehoor::Ears& ears,Shelf& shelf,const std::string& folder,const std::string& older)
{
    std::vector<int> pops;
    const auto find=[&](const std::string& name,std::vector<int>& into) {
        for(const std::string& where:{folder,older}) {
            for(int k=1;k<9;k++) { const std::string file=where+"/"+name+(k>1?"_"+std::to_string(k):"")+".wav"; if(!std::ifstream(file)) break; into.push_back(Add(m,Load(shelf,file))); }
            if(!into.empty()) return true;
        }
        return false;
    };
    for(int k=0;k<gehoor::Keys;k++) if(!find(gehoor::NameOf(k),ears.bank[size_t(k)]) && *gehoor::InsteadOf(k)) find(gehoor::InsteadOf(k),ears.bank[size_t(k)]);
    m.SetPops(ears.bank[size_t(gehoor::plof)]);
    for(int v=0;v<gehoor::Engines;v++) AddEngine(m,ears,v,Load(shelf,folder+"/motor_"+gehoor::EngineName(v)+".wav"));
    ears.mixer=&m;
}
// Made-up sounds for the checks: a hum for every loop, a knock for the rest, and engines of pure tones.
static void Pretend(klank::Mixer& m,gehoor::Ears& ears,Shelf& shelf)
{
    for(int k=0;k<gehoor::Keys;k++) {
        for(int n=0;n<3;n++) {
            auto t=std::make_unique<klank::Tune>(); t->rate=48000.f; t->data.resize(9600);
            for(int i=0;i<9600;i++) t->data[size_t(i)]=int16_t(8000.*std::sin(i*2.*3.14159265358979*(4+k%20)/960.)*std::min(1.,std::min(i,9599-i)/200.));
            shelf.all.push_back(std::move(t)); ears.bank[size_t(k)].push_back(Add(m,shelf.all.back().get()));
        }
    }
    m.SetPops(ears.bank[size_t(gehoor::plof)]);
    for(int v=0;v<gehoor::Engines;v++) {
        const gehoor::Range r=gehoor::RangeOf(gehoor::Voice(v));
        auto t=std::make_unique<klank::Tune>(); t->rate=48000.f;
        for(int side=0;side<2;side++) for(int i=0;i<4;i++) {
            const double rpm=r.idle*std::pow(r.top/r.idle,i/3.); const int cycles=std::max(4,int(rpm/120.*.4)), frames=int(cycles*120./rpm*48000.);
            t->layers.push_back({float(double(cycles)*120.*48000./frames),float(cycles),int(t->data.size()),frames,side==0});
            for(int j=0;j<frames;j++) { const double a=2.*3.14159265358979*cycles*j/frames; t->data.push_back(int16_t((side?2500.:7000.)*(std::sin(a*2.)+.5*std::sin(a*4.)))); }
        }
        Check(AddEngine(m,ears,v,t.get()),"an engine of tones"); shelf.all.push_back(std::move(t));
    }
    ears.mixer=&m;
}

// Time this thread really worked: a busy machine beside it does not count.
double Worked() { return double(std::clock())/CLOCKS_PER_SEC; }

struct Tour
{
    std::unique_ptr<Game> made=std::make_unique<Game>();
    Game& g=*made;
    std::unique_ptr<klank::Mixer> mix=std::make_unique<klank::Mixer>();
    klank::Mixer& mixer=*mix;
    gehoor::Ears ears; gehoor::Scene scene; Shelf shelf;
    std::vector<float> out;
    std::vector<float> now=std::vector<float>(1600);
    double seconds=0., worst=0., thought=0., hardest=0., hardAt=0.; int ways=0, frames=0;
    void Frame(const Control& c,double fps=60.)
    {
        g.Step(c,1./fps);
        scene.yaw=c.viewYaw; scene.under=g.Under()>.6;
        const double t1=Worked(); ears.Step(g,scene,1./fps); const double think=Worked()-t1; thought+=think; if(think>hardest) { hardest=think; hardAt=frames/60.; } frames++;
        const int n=int(48000./fps); now.resize(size_t(n)*2);
        const double t0=Worked();
        mixer.Render(now.data(),n);
        const double took=Worked()-t0; seconds+=took; worst=std::max(worst,took*fps);
        out.insert(out.end(),now.begin(),now.end());
    }
    void Go(double secs,const Control& c) { for(int i=0;i<int(secs*60.);i++) Frame(c); }
    void Sit(const char* id,double x,double y,double yaw,double z=-1000.)
    {
        const int model=FindModel(id); if(model<0) { std::printf("no ride %s\n",id); return; }
        g.SetActiveForTest(Foot); Pose p; p.x=x; p.y=y; p.z=z<-900.?std::max(0.,Surface(x,y)):z; p.yaw=yaw; g.fleet[Foot]=p;
        const Vehicle v=ModelAt(model).garage?Vehicle(Garage):Rally;
        g.model[Garage]=model; g.fleet[Garage]=p; g.form[Garage]=ModelAt(model).kind; (void)v;
        g.SetActiveForTest(Garage);
    }
};

static void Save(const std::string& path,const std::vector<float>& x)
{
    std::ofstream f(path,std::ios::binary); const uint32_t n=uint32_t(x.size()*2), rate=48000, bytes=rate*4, size=36+n, sixteen=16; const uint16_t one=1, two=2, four=4, bits=16;
    const auto put=[&](const auto& v) { f.write(reinterpret_cast<const char*>(&v),sizeof(v)); };
    f.write("RIFF",4); put(size); f.write("WAVEfmt ",8); put(sixteen); put(one); put(two); put(rate); put(bytes); put(four); put(bits); f.write("data",4); put(n);
    for(float v:x) { const int16_t s=int16_t(std::lround(std::clamp(v,-1.f,1.f)*32767.f)); put(s); }
}
struct Seen { double peak=0., rms=0., crack=0., crackAt=0.; bool finite=true; };
// A crack is a jump that stands far above the ordinary movement of the sound round it.
static double Clip(double v,double a,double b) { return v<a?a:v>b?b:v; }
static Seen Look(const std::vector<float>& x)
{
    Seen s; double sum=0.; const size_t n=x.size()/2; std::vector<double> bend(n);
    for(size_t i=0;i<x.size();i++) { if(!std::isfinite(x[i])) s.finite=false; s.peak=std::max(s.peak,double(std::abs(x[i]))); sum+=double(x[i])*x[i]; }
    s.rms=std::sqrt(sum/std::max<size_t>(1,x.size()));
    for(size_t i=2;i<n;i++) bend[i]=std::abs(double(x[i*2])-2.*x[i*2-2]+x[i*2-4]);
    for(size_t i=480;i+480<n;i+=240) {
        double most=0., mean=0.; size_t where=i;
        for(size_t j=i;j<i+240;j++) if(bend[j]>most) { most=bend[j]; where=j; }
        for(size_t j=i-480;j<i+480;j++) mean+=bend[j]/960.;
        const double c=most/(mean+.0006); if(most>.01 && c>s.crack) { s.crack=c; s.crackAt=double(where)/48000.; }
    }
    return s;
}

// ---------------------------------------------------------------- the trips
static bool Follow(Tour& t,const std::string& name)
{
    Control c; Game& g=t.g;
    const auto plains=[&](double yaw=0.) { c.viewYaw=yaw; };
    if(name=="lopen") {
        // From the street into the grass, a jump, and on.
        g.SetActiveForTest(Foot); Pose p; p.x=TownX; p.y=TownY-10.; p.z=std::max(0.,Surface(p.x,p.y)); g.fleet[Foot]=p; t.scene.city=.3;
        c.go=.45; t.Go(4.,c); c.go=1.; t.Go(3.,c); c.jump=true; t.Frame(c); c.jump=false; t.Go(2.5,c); c.boost=true; t.Go(4.,c); c.go=0.; t.Go(1.5,c);
        return true;
    }
    if(name=="bos" || name=="bosnacht") {
        g.SetActiveForTest(Foot); Pose p; p.x=-900.; p.y=-900.; p.z=std::max(0.,Surface(p.x,p.y)); g.fleet[Foot]=p; t.scene.trees=.8; g.weather.Set(Climate::Sunny,name=="bos"?9.:23.5);
        t.Go(24.,c); c.go=.5; t.Go(6.,c); return true;
    }
    if(name=="strand") { g.SetActiveForTest(Foot); Pose p; p.x=BeachX; p.y=BeachY; p.z=std::max(0.,Surface(p.x,p.y)); g.fleet[Foot]=p; g.weather.Set(Climate::Sunny,14.); t.scene.shore=.8; t.Go(16.,c); c.go=1.; t.Go(6.,c); return true; }
    if(name=="stad") { g.SetActiveForTest(Foot); Pose p; p.x=-2140.; p.y=-90.; p.z=std::max(0.,Surface(p.x,p.y)); g.fleet[Foot]=p; g.weather.Set(Climate::Sunny,14.); t.scene.city=1.; t.Go(20.,c); c.go=.5; t.Go(6.,c); return true; }
    if(name=="berg") { g.SetActiveForTest(Foot); Pose p; p.x=SummitX; p.y=SummitY; p.z=Surface(p.x,p.y); g.fleet[Foot]=p; t.Go(16.,c); c.go=.5; t.Go(6.,c); return true; }
    // Places of the new city (only heard when IslandCityPlan.h is there).
    struct Spot { const char* name; double x,y,hour; }; constexpr Spot spots[]={{"molen",-1846.,-300.,14.},{"kerk",-2086.,270.,11.72},{"fontein",2210.,-240.,14.},{"park",-1700.,-50.,14.},{"markt",-2100.,-30.,14.},{"mast",2004.,-120.,14.},
        // And what the land gives of itself.
        {"haven",PierX,140.,20.},{"klif",0.,0.,14.},{"val",FallX-60.,FallY-20.,14.},{"vulkaan",VolcanoX-70.,VolcanoY,14.},{"vulkaanver",VolcanoX-900.,VolcanoY,14.}};
    for(const Spot& spot:spots) if(name==spot.name) {
        g.SetActiveForTest(Foot); Pose p; p.x=spot.x; p.y=spot.y; p.z=std::max(0.,Surface(p.x,p.y)); g.fleet[Foot]=p; g.weather.Set(Climate::Sunny,spot.hour); g.weather.wind=.4; t.scene.city=1.; t.Go(name=="kerk"?40.:16.,c); return true;
    }
    // Every kind of country: "land:number:hour:seed", as if the whole island were like that. (+warm: summer in the south, always.)
    if(name.rfind("land:",0)==0) {
        static int which=0; which=std::atoi(name.c_str()+5); const size_t a0=name.find(':',5), b0=name.find(':',a0+1);
        t.ears.kinds=[](double,double) { return gehoor::Kinds{which,which,0.}; };
        const double x=-900., y=-900.; g.SetActiveForTest(Foot); Pose p; p.x=x; p.y=y; p.z=std::max(0.,Surface(x,y)); g.fleet[Foot]=p; g.weather.Set(Climate::Sunny,std::atof(name.c_str()+a0+1)); g.weather.wind=.35; g.weather.hold=1.e6;
        t.scene.trees=which==gehoor::soort::Wood || which==gehoor::soort::Pine || which==gehoor::soort::Jungle || which==gehoor::soort::Giants?.9:which==gehoor::soort::Swamp || which==gehoor::soort::Palms || which==gehoor::soort::Flowers?.35:.05;
        if(which==gehoor::soort::Snow) { g.weather.white=1.; g.weather.winter=true; }
        t.ears.Shuffle(uint32_t(std::atoi(name.c_str()+b0+1))); t.Go(20.,c); return true;
    }
    // Any place by itself: "streek:name:hour:seed", or "@x,y:hour:seed", twenty seconds with his eyes shut. "+regen" or "+sneeuw" behind it changes the weather.
    if(name.rfind("streek:",0)==0 || name[0]=='@') {
        double x=0.,y=0.,hour=14.; int seed=1; bool found=false;
        const size_t a0=name.find(':',name[0]=='@'?0:7), b0=name.find(':',a0+1);
        const std::string who=name[0]=='@'?name.substr(1,a0-1):name.substr(7,a0-7); hour=std::atof(name.substr(a0+1).c_str()); seed=std::atoi(name.substr(b0+1).c_str());
        if(name[0]=='@') { x=std::atof(who.c_str()); y=std::atof(who.substr(who.find(',')+1).c_str()); found=true; }
        else if(who.rfind("stad",0)==0) { const auto& plan=wijk::Of(std::atoi(who.c_str()+4)); x=plan.x; y=plan.y; found=true; }      // the heart of a city: stad0, stad1
        else for(const auto& r:gehoor::Regions()) if(who==r.name) { x=r.x; y=r.y; found=true; }
        if(!found) return false;
        g.SetActiveForTest(Foot); Pose p; p.x=x+4.; p.y=y+3.; p.z=std::max(0.,Surface(p.x,p.y)); g.fleet[Foot]=p; g.weather.Set(Climate::Sunny,hour); g.weather.wind=.35; g.weather.hold=1.e6;
        if(name.find("+regen")!=std::string::npos) { g.weather.Set(Climate::Rain,hour); g.weather.hold=1.e6; } if(name.find("+sneeuw")!=std::string::npos) { g.weather.white=1.; g.weather.winter=true; }
        t.scene.city=std::clamp(wijk::Built(p.x,p.y),0.,1.); t.scene.trees=name.find("+bos")!=std::string::npos?.9:.15;
        if(t.ears.kinds) { const gehoor::Kinds k=t.ears.kinds(p.x,p.y); const int w=k.first; using namespace gehoor::soort; t.scene.trees=w==Wood || w==Pine || w==Jungle || w==Giants?.9:w==Swamp || w==Palms || w==Flowers?.35:.05; }
        t.ears.Shuffle(uint32_t(seed)); t.Go(20.,c);
        const gehoor::Lie& lie=t.ears.rondom.now; std::printf("  z %.0f, top %.2f gorge %.2f face %.2f wall %.0f, water %.0f edge %.1f wide %.0f %s, brook %.2f torrent %.2f, feet %d, city %.2f; ",p.z,lie.top,lie.gorge,lie.face,lie.wall,std::min(lie.water,9999.),lie.edge,lie.wide,lie.afloat?"afloat":"",t.ears.brook,t.ears.torrent,int(gehoor::GroundAt(g,p.x,p.y,p.z,.3)),t.scene.city);
        constexpr const char* Lands[]={"sea","meadow","wood","pine","snow","desert","jungle","swamp","lava","heath","flowers","town","savanna","giants","palms","tundra","steppe"}; for(int k=0;k<17;k++) if(lie.country[size_t(k)]>.04f) std::printf("%s %.2f ",Lands[k],double(lie.country[size_t(k)])); std::printf("\n");
        return true;
    }
    if(name=="tunnel") { g.SetActiveForTest(Foot); t.Go(1.,c); return true; }
    if(FindModel(name.c_str())>=0) {
        const Model& m=ModelAt(FindModel(name.c_str()));
        const bool sea=m.kind==Kind::Boat, air=m.kind==Kind::Plane || m.kind==Kind::Heli;
        g.SetActiveForTest(Foot);
        // A long level stretch: the main road, or the open sea.
        const double x=sea?-404.:-1500., y=sea?1400.:0.;
        { Pose p; p.x=x; p.y=y-3.; p.z=std::max(0.,Surface(x,y)); g.fleet[Foot]=p; }
        t.Go(1.2,c);
        t.Sit(name.c_str(),x,y,sea?1.57:0.); plains();
        t.Go(1.6,c);
        c.go=1.; if(air) c.up=1.; t.Go(air?9.:8.,c); c.up=0.;
        c.go=0.; t.Go(1.8,c); c.go=1.; t.Go(2.6,c); c.go=0.; c.brake=1.; t.Go(2.2,c); c.brake=0.; t.Go(1.4,c);
        if(!air && !sea) { c.brake=1.; t.Go(2.4,c); c.brake=0.; t.Go(.8,c); }
        return true;
    }
    return false;
}

int main(int argc,char** argv)
{
    // Gehoor <sounds> <trip> <out.wav> [older sounds], or a whole list at once: Gehoor <sounds> lijst:<file with trip|out.wav> - [older sounds]
    if(argc>3) {
        std::vector<std::pair<std::string,std::string>> trips{{argv[2],argv[3]}};
        if(const std::string one=argv[2];one.rfind("lijst:",0)==0) { trips.clear(); std::ifstream f(one.substr(6)); for(std::string line;std::getline(f,line);) if(const size_t k=line.find('|');k!=std::string::npos) trips.push_back({line.substr(0,k),line.substr(k+1)}); }
        for(const auto& [trip,file]:trips) {
        auto tour=std::make_unique<Tour>(); Tour& t=*tour; Furnish(t.mixer,t.ears,t.shelf,argv[1],argc>4?argv[4]:argv[1]);
        if(!Follow(t,trip)) { std::printf("no such trip: %s\n",trip.c_str()); return 2; }
        Save(file,t.out); const Seen s=Look(t.out);
        std::printf("%-12s %5.1f s  files %d  peak %.2f  rms %.1f dB  worst crack %.0f at %.2f  steps %d gears %d pops %d calls %d  cost %.2f%% (worst frame %.1f%%)\n",trip.c_str(),double(t.out.size())/96000.,t.shelf.files,s.peak,20.*std::log10(s.rms+1e-9),s.crack,s.crackAt,
            t.ears.steps,t.ears.shifts,t.ears.pops,t.ears.calls,100.*t.seconds/(double(t.out.size())/96000.),100.*t.worst);
        std::printf("  hears:%s\n",t.ears.Tell(.01).c_str()); std::fflush(stdout);
        }
        return bad;
    }
    // ---- the mixer by itself
    {
        auto m=std::make_unique<klank::Mixer>(); std::vector<int16_t> tone(4800), loud(48000);
        for(size_t i=0;i<tone.size();i++) tone[i]=int16_t(12000.*std::sin(double(i)*2.*3.14159265358979*10./4800.));
        for(size_t i=0;i<loud.size();i++) loud[i]=int16_t(32000.*std::sin(double(i)*2.*3.14159265358979*60./48000.)*std::exp(-double(i)/16000.));
        const int a=m->AddWave({tone.data(),4800,48000.f}), b=m->AddWave({loud.data(),48000,48000.f});
        std::vector<float> all, part(1600);
        const auto play=[&](int frames) { for(int i=0;i<frames;i++) { m->Render(part.data(),800); all.insert(all.end(),part.begin(),part.end()); } };
        m->Loop(3,a,.5f,1.f,0.f,Bus::Near); play(60); m->Loop(3,a,.2f,1.6f,.8f,Bus::Near); play(60); m->Loop(3,-1,0.f,1.f,0.f,Bus::Near); play(60);
        const Seen s=Look(all); Check(s.finite,"a loop is a number"); Check(s.crack<14.,"a loop that starts, turns and stops does not crack"); std::printf("loop: peak %.2f, worst bend %.1f times its surroundings\n",s.peak,s.crack);
        double tail=0.; for(size_t i=all.size()-1600;i<all.size();i++) tail=std::max(tail,double(std::abs(all[i]))); Check(tail<.0015,"a loop that nobody asks for falls silent");
        // Twelve of the heaviest bangs at once.
        all.clear(); for(int k=0;k<12;k++) m->Shot(b,1.f,.8f+.03f*float(k),float(k%3)-1.f,Bus::Near,20000.f,.3f,.01f*float(k),1.f); play(60);
        const Seen h=Look(all); Check(h.finite && h.peak<=.995,"twelve bangs at once stay below the edge"); Check(h.crack<14.,"and do not crack"); std::printf("twelve bangs: peak %.3f, worst bend %.1f\n",h.peak,h.crack);
        // Two games on one pair of speakers: the right one gives up the world and leans to the right, the left one keeps everything and leans to the left.
        const auto levels=[&](int half,Bus bus) { auto n=std::make_unique<klank::Mixer>(); const int c=n->AddWave({tone.data(),4800,48000.f}); n->Half(half); all.clear(); n->Loop(3,c,.4f,1.f,0.f,bus); std::vector<float> one(96000); n->Render(one.data(),48000); n->Render(one.data(),48000);
            double l=0.,r=0.; for(size_t i=0;i<96000;i+=2) { l+=double(one[i]*one[i]); r+=double(one[i+1]*one[i+1]); } return std::pair{std::sqrt(l/48000.),std::sqrt(r/48000.)}; };
        const auto alone=levels(0,Bus::Near), left=levels(-1,Bus::Near), right=levels(1,Bus::Near), world=levels(1,Bus::World), kept=levels(-1,Bus::World);
        const auto dB=[](double x,double y) { return 20.*std::log10(x/y); };
        std::printf("two halves: left %+.1f %+.1f dB, right %+.1f %+.1f dB, the world of the right one %.5f\n",dB(left.first,alone.first),dB(left.second,alone.second),dB(right.first,alone.first),dB(right.second,alone.second),world.second);
        Check(world.first+world.second<.02*alone.first,"the right half leaves the world to the left one"); Check(std::abs(dB(kept.first,alone.first))<.5 && std::abs(dB(kept.second,alone.second))<.5,"the left half keeps the world as it was");
        Check(right.second>right.first*1.6 && left.first>left.second*1.1,"each leans to his own side"); Check(dB(right.second,alone.second)<-1.5,"the right half is softer");
        { auto n=std::make_unique<klank::Mixer>(); const int c=n->AddWave({tone.data(),4800,48000.f}); all.clear(); n->Loop(3,c,.4f,1.f,0.f,Bus::Near); n->Loop(4,c,.3f,1.3f,.3f,Bus::World);
          for(int half:{0,1,0,-1,1,0}) { n->Half(half); for(int i=0;i<40;i++) { n->Render(part.data(),800); all.insert(all.end(),part.begin(),part.end()); } } Check(Look(all).crack<14.,"changing sides does not crack"); }
        // In a menu the game stands still, and what belongs to the screen goes on (the motor in the garage hall). Afterwards the game goes on as it was.
        { auto n=std::make_unique<klank::Mixer>(); const int c=n->AddWave({tone.data(),4800,48000.f});
          const auto loud=[&](int frames) { double sum=0.; all.clear(); for(int i=0;i<frames;i++) { n->Render(part.data(),800); all.insert(all.end(),part.begin(),part.end()); } for(size_t i=all.size()/2;i<all.size();i++) sum+=double(all[i]*all[i]); return std::sqrt(sum/double(all.size()/2)); };
          n->Volume(0.f,1.f); n->Loop(3,c,.4f,1.f,0.f,Bus::World,20000.f,0.f); const double game=loud(60);
          n->Volume(0.f,0.f); const double still=loud(60); n->Loop(4,c,.4f,1.f,0.f,Bus::Screen,20000.f,0.f); const double hall=loud(60); const Seen in=Look(all);
          n->Loop(4,-1,0.f,1.f,0.f,Bus::Screen); const double after=loud(120); n->Volume(0.f,1.f); const double again=loud(60);
          std::printf("menu: the game %.4f, still %.5f, the hall %.4f, silent again %.5f, back in the game %.4f\n",game,still,hall,after,again);
          Check(game>.02 && still<.0005,"in a menu the loops of the game are silent"); Check(hall>.02 && in.crack<14.,"in a menu a loop of the screen sounds"); Check(after<.0005,"and stops again");
          Check(std::abs(20.*std::log10(again/game))<.5,"after a menu the loops of the game are as loud as before"); }
        // More orders than fit: the rest is dropped, nothing breaks.
        int taken=0; for(int k=0;k<9000;k++) taken+=m->Shot(a,.2f,1.f,0.f,Bus::Near)?1:0; Check(taken>=4000 && taken<9000,"a full queue refuses"); play(4); Check(m->busyVoices.load()<=klank::Voices,"never more voices than there are");
        m->Close(); play(1); double after=0.; for(float v:part) after=std::max(after,double(std::abs(v))); Check(after==0.,"closed is closed");
    }
    // ---- his feet. A flat dry spot in a wood of leaves, wherever the land has one.
    double woodX=-900., woodY=-900.;
#ifdef KLANK_WOOD
    double away=0., high=0., along=0.; int way=0;
    for(double x=-6000.;x<6000. && Surface(woodX,woodY)<1.;x+=61.) for(double y=-4500.;y<4500.;y+=61.) {
        const double h=Surface(x,y); const auto c=shape::CountryAt(x,y);
        if(c.first==shape::Biome::Wood && c.share<.1 && h>3. && h<20. && shape::Shore(x,y)>90. && !SiteAt(x,y,60.) && !RoadNear(x,y,30.,away,high,way,along) && std::hypot(Surface(x+3.,y)-h,Surface(x,y+3.)-h)<.5 && Desert(x,y)+Strand(x,y)<.1) { woodX=x; woodY=y; break; }
    }
    std::printf("wood at %.0f %.0f\n",woodX,woodY);
#endif
    {
        Tour t; Pretend(t.mixer,t.ears,t.shelf); Control c;
        t.g.SetActiveForTest(Foot); Pose p; p.x=TownX; p.y=TownY-10.; p.z=std::max(0.,Surface(p.x,p.y)); t.g.fleet[Foot]=p;
        t.Go(1.,c); const int none=t.ears.steps; const double from=t.g.motion.stride; c.go=1.; t.Go(6.,c); const int walked=t.ears.steps; const double paces=(t.g.motion.stride-from)*2.;
        std::printf("feet: %d steps for %.1f paces\n",walked,paces);
        Check(none==0,"standing still makes no steps"); Check(walked>6 && std::abs(walked-paces)<2.5,"a sound for every step");
        Check(gehoor::GroundAt(t.g,BeachX,BeachY,Surface(BeachX,BeachY),0.)!=gehoor::Ground::Snow,"no snow on the beach");
        t.g.paved=[](double,double,double) { return false; };
        Check(gehoor::GroundAt(t.g,woodX,woodY,Surface(woodX,woodY),.8)==gehoor::Ground::Leaves,"leaves in the wood");
        Check(gehoor::GroundAt(t.g,woodX,woodY,Surface(woodX,woodY),0.)==gehoor::Ground::Grass,"grass in the open");
        t.g.weather.white=1.; Check(gehoor::GroundAt(t.g,woodX,woodY,Surface(woodX,woodY),0.)==gehoor::Ground::Snow,"snow when it is white"); t.g.weather.white=0.;
        t.g.paved=[](double,double,double) { return true; }; Check(gehoor::GroundAt(t.g,woodX,woodY,Surface(woodX,woodY),0.)==gehoor::Ground::Stone,"stone on a road");
        const Seen s=Look(t.out); Check(s.finite,"a walk is a number");
#ifdef KLANK_WOOD
        // And on the real land: in every country he hears the ground that is drawn there. A flat dry spot of each, away from roads and places.
        t.g.paved=[](double,double,double) { return false; }; t.g.weather.Set(Climate::Sunny,12.); t.g.weather.white=0.; t.g.weather.wet=0.;
        using gehoor::Ground; using shape::Biome;
        struct Want { Biome land; double trees; Ground ground; const char* name; };
        constexpr Want wants[]={{Biome::Meadow,.1,Ground::Grass,"meadow"},{Biome::Wood,.8,Ground::Leaves,"wood"},{Biome::Pine,.8,Ground::Leaves,"pine wood"},{Biome::Snow,0.,Ground::Snow,"snow"},{Biome::Desert,0.,Ground::Sand,"desert"},
            {Biome::Jungle,.8,Ground::Leaves,"jungle"},{Biome::Swamp,.3,Ground::Mud,"swamp"},{Biome::Lava,0.,Ground::Lava,"lava"},{Biome::Heath,0.,Ground::Grass,"heath"},{Biome::Flowers,.2,Ground::Grass,"blossom"},{Biome::Savanna,.1,Ground::Grass,"savanna"},
            {Biome::Giants,.8,Ground::Leaves,"giant wood"},{Biome::Palms,.2,Ground::Sand,"palm beach"},{Biome::Tundra,0.,Ground::Gravel,"tundra"},{Biome::Steppe,0.,Ground::Grass,"steppe"}};
        Check(gehoor::Lost()==0,"the ears know where castle, farm, harbour, rig, rocket and waterfall are");
        std::array<int,15> seen{}, right{}, white{};
        for(double x=-6100.;x<6200.;x+=151.) for(double y=-4700.;y<4700.;y+=151.) {
            const auto spot=shape::CountryAt(x,y); if(spot.share>.15) continue; const double h=Surface(x,y); if(h<1.2 || shape::Shore(x,y)<45. || SiteAt(x,y,40.) || shape::Stream(x,y)<1.6 || std::hypot(Surface(x+3.,y)-h,Surface(x,y+3.)-h)>1.2) continue;
            double s0=0.,side=0.,rail=0.,z0=0.,a0=0.; int w0=0; if(RailNear(x,y,12.,s0,side,rail) || RoadNear(x,y,14.,a0,z0,w0,s0)) continue;
            for(size_t k=0;k<15;k++) if(wants[k].land==spot.first) { seen[k]++; const Ground hears=gehoor::GroundAt(t.g,x,y,h,wants[k].trees); right[k]+=hears==(Snowfield(x,y,h)>.42?Ground::Snow:wants[k].ground); if(hears==Ground::Snow) white[k]++; }
        }
        for(size_t k=0;k<15;k++) { std::printf("%s %d/%d (%d under snow)  ",wants[k].name,right[k],seen[k],white[k]); if(seen[k]>3) Check(right[k]>=.8*seen[k],wants[k].name); } std::printf("\n");
#endif
    }
    // ---- every ride has its voice, and it is quiet when he gets out
    {
        int silent=0;
        for(int i=1;i<ModelCount();i++) {
            const Model& m=ModelAt(i); const gehoor::Voice v=gehoor::VoiceOf(m);
            if(v==gehoor::Silent) { silent+=!gehoor::Heard(m); continue; }
            Check(gehoor::RangeOf(v).top>gehoor::RangeOf(v).idle,m.id);
        }
        Check(silent==3,"only the balloon, the sailing boat and the sleigh have no engine and no row of their own");
        for(const char* id:{"Rally","Aventador","RedBullF1","Scania","Kart","Boat"}) {
            Tour t; Pretend(t.mixer,t.ears,t.shelf); Check(Follow(t,id),id);
            const Seen s=Look(t.out); Check(s.finite && s.peak<=.995,"a ride stays below the edge"); Check(s.crack<30.,"a ride does not crack");
            const bool boat=!std::strcmp(id,"Boat"); if(!boat) Check(t.ears.shifts>=2,"he hears it change gear");
            Control c; t.g.SetActiveForTest(Foot); t.Go(1.5,c);
            Check(t.ears.rev.engine<0,"the engine is off when he gets out");
            std::printf("%-10s peak %.2f rms %.1f dB, worst bend %.0f at %.2f s, %d gears, cost %.2f%% of a core, ears %.0f us a frame (worst %.0f at %.1f s)\n",id,s.peak,20.*std::log10(s.rms+1e-9),s.crack,s.crackAt,t.ears.shifts,100.*t.seconds/(double(t.out.size())/96000.),1.e6*t.thought/std::max(1,t.frames),1.e6*t.hardest,t.hardAt);
        }
    }
    // ---- from his own seat the world comes through the glass; an open ride has no glass
    for(const char* id:{"Aventador","Kart"}) {
        Tour t; Pretend(t.mixer,t.ears,t.shelf); t.Sit(id,-1500.,0.,0.); Control c; t.Go(1.,c);
        Check(t.ears.cabin==0.,"from behind nothing is shut out"); const float open=t.ears.room.worldGain; const bool closed=!std::strcmp(id,"Aventador");
        t.scene.inside=1.; t.Go(2.,c);
        Check(closed?t.ears.cabin>.99 && t.ears.room.worldGain<open*.7f && t.ears.room.worldCut<2100.f && t.ears.rev.cut<5000.f:t.ears.cabin==0. && t.ears.room.worldGain==open,"the glass of a closed ride, and only that");
        t.scene.inside=0.; t.Go(2.,c); Check(std::abs(t.ears.room.worldGain-open)<.05f,"outside again it is as it was");
        const Seen s=Look(t.out); Check(s.finite && s.crack<30.,"no crack on the way in and out");
    }
    // ---- the land itself: made-up islands, and what it says about them
    {
        using gehoor::Rondom; using gehoor::Lie;
        const auto at=[](double (*land)(double,double),double x,double y) { Rondom r; r.ground=land; const double h=land(x,y); r.Feel(x,y,std::max(h,0.),.016); return r.now; };
        const auto cone=[](double x,double y) { return 300.-.5*std::hypot(x,y); };                                   // a mountain in the sea, 600 m wide
        const auto ravine=[](double x,double y) { return y>1.e5?0.:20.+std::min(90.,std::max(0.,std::abs(x)-18.)*1.6); };      // walls on both sides
        const auto sandy=[](double x,double) { return Clip(.05*x,-20.,12.); };                                       // a beach along the open sea
        const auto rocky=[](double x,double) { return x<0.?-25.:Clip(9.+1.2*x,0.,70.); };                            // a cliff along the open sea
        const auto pond=[](double x,double y) { return Clip(.2*(std::hypot(x,y)-55.),-4.,6.); };                     // a pond in a meadow
        const auto flat=[](double,double) { return 12.; };
        const Lie top=at(cone,0.,0.), slope=at(cone,250.,0.), deep=at(ravine,0.,0.), sand=at(sandy,40.,0.), rock=at(rocky,30.,0.), water=at(pond,70.,0.), sea=at(sandy,-300.,0.), open=at(flat,0.,0.);
        std::printf("land: top %.2f (slope %.2f), gorge %.2f at %.0f m, beach edge %.1f at %.0f m wide %.0f, cliff edge %.1f, pond wide %.0f, boat %d at %.0f m\n",top.top,slope.top,deep.gorge,deep.wall,sand.edge,sand.water,sand.wide,rock.edge,water.wide,int(sea.afloat),sea.water);
        Check(top.top>.9 && slope.top<.3 && open.top<.01,"on the top and nowhere else"); Check(deep.gorge>.6 && deep.wall<120. && top.gorge<.01 && open.gorge<.01,"walls on both sides are a gorge");
        Check(sand.edge<1. && std::abs(sand.water-40.)<4. && sand.wide>800.,"a beach at the sea"); Check(rock.edge>6. && std::abs(rock.water-30.)<3. && rock.wide>800.,"a cliff at the sea");
        Check(water.edge<2.5 && water.wide<200. && water.water<20.,"a pond is not the sea"); Check(sea.afloat && std::abs(sea.water-300.)<30. && sea.sideX>.9,"from a boat the shore lies on the right side");
        Check(open.water>1.e8 && open.face<.01,"a meadow is only a meadow");
        // Walking and driving over it: nothing leaps, and it costs a handful of questions a frame.
        Rondom r; r.ground=sandy; r.Feel(200.,0.,12.,.016); double leap=0., before=r.now.water; r.asked=0; int frames=0;
        for(double x=200.;x>5.;x-=.5) { r.Feel(x,0.,std::max(0.,sandy(x,0.)),1./60.); leap=std::max(leap,std::abs(r.now.water-before)); before=r.now.water; frames++; }
        Check(leap<9. && r.now.water<30.,"it glides along"); std::printf("land: %.1f questions a frame, biggest step %.1f m\n",double(r.asked)/frames,leap); Check(double(r.asked)/frames<7.,"and asks little");
    }
    // ---- a file that is broken is refused, whatever is in it
    {
        std::vector<uint8_t> junk(400,0x41); klank::Tune into; Check(!klank::Read(junk.data(),junk.size(),into),"junk is refused");
        std::memcpy(junk.data(),"RIFF",4); std::memcpy(junk.data()+8,"WAVEfmt ",8); for(int k=0;k<300;k++) { junk[size_t(16+k%60)]=uint8_t(k*37); Check(!klank::Read(junk.data(),junk.size(),into) || !into.data.empty(),"a broken file"); }
    }
    std::printf(bad?"%d BAD\n":"sound ok\n",bad);
    return bad?1:0;
}
