// Winter and Christmas (IslandKerst.h): when it is, also with a wrong clock and with the bell; what the save keeps and swallows;
// how the sleigh drives and flies; where the presents come down; snowballs that hit nobody; and the big things, one at a time.
#include "IslandSim.h"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <set>
#include <vector>
#include <thread>
#include <memory>
#include <mutex>
#include <string>
using namespace island;

namespace
{
constexpr double Dt=1./60.;
constexpr double Pi=3.14159265358979323846;

void calendar()
{
    struct Day { int y,m,d; bool on; };
    const Day days[]={{2026,12,9,false},{2026,12,10,true},{2026,12,24,true},{2026,12,31,true},{2027,1,1,true},{2027,1,6,true},{2027,1,7,false},{2027,7,14,false},{2028,2,29,false},{2031,12,25,true},
        // Clocks that are plainly wrong: an empty battery, a month or a day that does not exist, a year of nonsense.
        {1970,1,1,false},{1980,1,4,false},{2023,12,25,false},{0,0,0,false},{-5,12,25,false},{2026,13,1,false},{2026,0,20,false},{2026,12,32,false},{2026,12,0,false},{2027,1,-3,false},{9999,12,25,false}};
    int seen=0;
    for(const Day& d:days) {
        assert(Yule::Season(d.y,d.m,d.d)==d.on);
        for(int lever=0;lever<3;lever++) for(int hour:{-1,0,3,4,12,23,99}) {
            Game g; Yule& k=g.kerst;
            k.lever=Yule::Lever(lever);
            k.Calendar(g,d.y,d.m,d.d,hour);
            assert(k.season==d.on);
            assert(k.Dressed()==(lever==0?d.on:lever==1) && g.weather.winter==k.Dressed());
            assert(k.eve==((d.y==2026 && d.m==12 && d.d==31) || (d.y==2027 && d.m==1 && d.d==1 && hour>=0 && hour<4)));
            for(int i=0;i<60;i++) { g.Step({},Dt); k.Calendar(g,d.y,d.m,d.d,hour); }
            seen++;
        }
    }
    // 1 January of a clock without a battery is no New Year's Eve either.
    { Game g; g.kerst.Calendar(g,1970,1,1,1); assert(!g.kerst.eve && !g.kerst.Dressed()); }
    // Midnight goes by while he plays: Christmas comes on the tenth of December and goes on the seventh of January, the land with it.
    Game g; Yule& k=g.kerst;
    k.Calendar(g,2026,12,9,23); assert(!k.Dressed() && g.weather.white==0.);
    k.Calendar(g,2026,12,10,0); assert(k.Dressed() && g.weather.white==1.);
    for(int i=0;i<600;i++) { g.Step({},Dt); k.Calendar(g,2026,12,10,0); }
    assert(g.weather.white>.9);
    k.Calendar(g,2027,1,7,0); assert(!k.Dressed());
    double was=g.weather.white;
    for(int i=0;i<60*400;i++) { g.Step({},Dt); assert(std::abs(g.weather.white-was)<.03); was=g.weather.white; }
    assert(g.weather.white==0.);
    // The bell: on in summer, off at Christmas, and back is really back (it follows the calendar again).
    k.Calendar(g,2027,7,14,12); k.Pull(g);
    assert(k.Dressed() && k.lever==Yule::Lever::On && g.weather.now==Climate::Snow && g.weather.winter);
    k.Pull(g); assert(!k.Dressed() && k.lever==Yule::Lever::Auto);
    k.Calendar(g,2027,12,24,12); assert(k.Dressed());
    k.Pull(g); assert(!k.Dressed() && k.lever==Yule::Lever::Off);
    k.Pull(g); assert(k.Dressed() && k.lever==Yule::Lever::Auto);
    std::printf("PASS  the calendar: %d days, clocks and bells\n",seen);
}

void snowy_weeks()
{
    // The first thing he sees in those weeks is snow that falls; in summer, or when he has been playing for a while, nothing changes at once.
    { Game g; g.kerst.Calendar(g,2026,12,24,9); assert(g.weather.now==Climate::Snow && g.weather.snow>.9 && g.weather.white>.9); }
    { Game g; g.kerst.Calendar(g,2026,7,24,9); assert(g.weather.now==Climate::Sunny && g.weather.white<.1); }
    { Game g; g.kerst.quiet=true; for(int i=0;i<60*20;i++) g.Step({},Dt); const auto was=g.weather.now; g.kerst.Calendar(g,2026,12,24,9); assert(g.weather.now==was); }
    // In those weeks it snows most of the time and never rains by itself; outside them snow comes only from the button.
    for(bool winter:{true,false}) {
        Game g; g.weather.winter=winter; g.kerst.quiet=true;
        double snow=0., rain=0., white=0., all=0.;
        for(double t=0.;t<6000.;t+=1./30.) {
            g.Step({},1./30.);
            const Weather& w=g.weather; all++;
            snow+=w.now==Climate::Snow; rain+=w.now==Climate::Rain || w.now==Climate::Storm; white+=w.white>.5;
            assert(w.snow>=0. && w.snow<=1. && w.white>=0. && w.white<=1.);
        }
        std::printf("   %s: snowing %.0f%%, rain %.0f%%, white %.0f%% of the time\n",winter?"Christmas weeks":"rest of the year",100.*snow/all,100.*rain/all,100.*white/all);
        if(winter) assert(snow/all>.35 && rain==0. && white/all>.9); else assert(snow==0. && white==0. && rain>0.);
    }
    // The road keeps its grip: the same car, the same turns, with and without snow, ends on the same spot.
    Pose end[2];
    for(int k=0;k<2;k++) {
        Game g; g.kerst.quiet=true;
        if(k) { g.weather.winter=true; g.weather.Set(Climate::Snow,12.); } else g.weather.Set(Climate::Cloudy,12.);
        g.weather.hold=1.e9;
        g.Summon(FindModel("Sport")); g.SetActiveForTest(Garage); g.fleet[Garage]={-80.,0.,Ground,0.};
        for(int i=0;i<60*14;i++) { Control c; c.go=i<500; c.brake=i>=500; c.steer=.5*std::sin(i*.02); g.Step(c,Dt); }
        end[k]=g.fleet[Garage];
    }
    assert(Distance(end[0],end[1])<.5);
    std::puts("PASS  snow falls often at Christmas, never by itself in other weeks, and the road keeps its grip");
}

// "I need an option to turn off the snow": whoever wants none, sees none, within seconds and for as long as he likes.
void off()
{
    for(bool season:{true,false}) {
        Game g; g.kerst.quiet=true; Yule& k=g.kerst;
        const int month=season?12:7;
        k.Calendar(g,2026,month,22,18);
        if(!season) k.Pull(g);                        // Christmas in July
        for(int i=0;i<60*60;i++) g.Step({},Dt);
        assert(k.Dressed() && g.weather.white>.9);
        k.Pull(g); assert(!k.Dressed());
        double gone=-1.,dry=-1.;
        for(int i=0;i<60*12;i++) {
            g.Step({},Dt);
            if(dry<0. && g.weather.snow<=0.) dry=i*Dt;
            if(gone<0. && g.weather.white<=0.) gone=i*Dt;
        }
        std::printf("   turned off in %s: no flake after %.1f s, all green after %.1f s\n",season?"December":"July",dry,gone);
        assert(dry>=0. && dry<2. && gone>=0. && gone<8.);
        for(int hour=0;hour<3;hour++) {
            // It stays away, also when he asks for other weather over and over, and after the game was closed.
            for(double t=0.;t<1800.;t+=1./30.) { g.Step({},1./30.); assert(g.weather.now!=Climate::Snow && g.weather.snow<=0. && g.weather.white<=0.); }
            if(season) for(int i=0;i<13;i++) { g.NextWeather(); assert(g.weather.now!=Climate::Snow); }
            Game next; next.kerst.quiet=true; next.kerst.Load(k.Save()); next.kerst.Calendar(next,2026,month,23,9);
            assert(!next.kerst.Dressed() && next.kerst.Snowless()==season);
            for(double t=0.;t<600.;t+=1./30.) { next.Step({},1./30.); assert(next.weather.snow<=0. && next.weather.white<=0.); }
        }
        // And back: it is white at once, and it snows.
        k.Pull(g); assert(k.Dressed() && !k.Snowless() && g.weather.white>.9 && g.weather.now==Climate::Snow);
        for(int i=0;i<60*20;i++) g.Step({},Dt);
        assert(g.weather.white>.9 && g.weather.snow>.2);
        // On, off, on, off, as quickly as he can press.
        for(int i=0;i<9;i++) { k.Pull(g); for(int j=0;j<7;j++) g.Step({},Dt); }
        assert(!k.Dressed());
        for(int i=0;i<60*8;i++) g.Step({},Dt);
        assert(g.weather.white<=0. && g.weather.snow<=0.);
    }
    std::puts("PASS  snow and Christmas go away when they are turned off, and stay away");
}

void save()
{
    Yule a; a.lever=Yule::Lever::On; a.total=1234;
    Yule b; b.Load(a.Save()); assert(b.lever==a.lever && b.total==a.total);
    // No line at all (an older save), half a line, nonsense, too much: never a crash, always something sensible.
    const char* odd[]={"","1","2,","7,5","-1,5",",","a,b","0,-9","0,99999999999999999999","0,12,13,14","  2 , 3","1,1e9","\xff\xfe","0,0x20","nan,inf"};
    for(const char* words:odd) {
        Yule k; k.lever=Yule::Lever::Off; k.total=77;
        k.Load(words);
        assert(int(k.lever)<=2 && k.total>=0 && k.total<=100000000);
        Yule back; back.Load(k.Save()); assert(back.lever==k.lever && back.total==k.total);
    }
    { Yule k; k.Load("2,55"); assert(k.lever==Yule::Lever::Off && k.total==55); }
    { Yule k; k.Load("7,5"); assert(k.lever==Yule::Lever::Auto && k.total==5); }
    std::puts("PASS  the save: round and round, old ones and damaged ones");
}

// He walks to the sleigh, drives off, goes up, flies over the old town, and comes down again.
Game Sleigh(const Pose& at)
{
    Game g; g.kerst.quiet=true; g.weather.Set(Climate::Sunny,12.); g.weather.hold=1.e9;
    const int m=FindModel("Arrenslee"); assert(m>=0);
    g.Summon(m); g.fleet[Garage]=at; g.SetActiveForTest(Garage);
    assert(g.Ride().trick==Trick::Gift);
    return g;
}

void sleigh()
{
    // On the ground it is a calm ride that turns, stops and goes back.
    Game g=Sleigh({at::VX(-140.),at::VY(0.),Ground,0.});
    Control gas,brake,bend,up,down,shift; gas.go=1.; brake.brake=1.; bend.go=.6; bend.steer=1.; up.go=1.; up.up=1.; down.up=-1.; shift.jump=true;
    double t=0.; while(g.Player().speed<14. && t<20.) { g.Step(gas,Dt); t+=Dt; }
    const double toRun=t;
    for(int i=0;i<60*8;i++) g.Step(gas,Dt);
    const double top=g.Player().speed;
    std::printf("   ground: 14 m/s in %.2f s, top %.1f\n",toRun,top);
    assert(toRun<4. && top>15. && top<56.);
    t=0.; while(g.Player().speed>.4 && t<20.) { g.Step(brake,Dt); t+=Dt; }
    const double stop=t; assert(stop<6.);
    double yaw=g.Player().yaw, turned=0.;
    for(int i=0;i<60*5;i++) { g.Step(bend,Dt); turned+=Wrap(g.Player().yaw-yaw); yaw=g.Player().yaw; }
    assert(std::abs(turned)>1.2);
    // Into the air with the key he knows, over the roofs, with the lane below him.
    g=Sleigh({at::VX(-140.),at::VY(0.),Ground,0.});
    for(int i=0;i<90;i++) g.Step(gas,Dt);
    g.Step(shift,Dt);
    assert(g.Hovering());
    t=0.; while(g.Player().z<Ground+40. && t<30.) { g.Step(up,Dt); t+=Dt; }
    const double toHigh=t; assert(toHigh<9.);
    // It never bucks: from step to step the way up, the nose and the lean change gently, whatever he does.
    double worstPitch=0., worstBank=0., worstYaw=0.; Pose was=g.Player();
    for(int i=0;i<60*40;i++) {
        Control c; c.go=(i/300)%3?1.:0.; c.brake=(i/300)%3?0.:1.; c.steer=(i/140)%3-1.; c.up=(i/200)%3-1.; c.boost=(i/500)%2;
        if(g.Player().z<Ground+22.) c.up=std::max(0.,c.up);
        g.Step(c,Dt); const Pose p=g.Player();
        worstPitch=std::max(worstPitch,std::abs(p.pitch-was.pitch)/Dt); worstBank=std::max(worstBank,std::abs(Wrap(p.bank-was.bank))/Dt); worstYaw=std::max(worstYaw,std::abs(Wrap(p.yaw-was.yaw))/Dt);
        was=p; assert(std::isfinite(p.x+p.y+p.z+p.speed) && p.z>=-1.);
    }
    assert(worstPitch<2.5 && worstBank<3.2 && worstYaw<2.6);
    // Hands off: it stays in the air. Down: softly on the ground, wherever that is.
    for(int i=0;i<60*3;i++) g.Step({},Dt);
    const double held=g.Player().z, there=g.Player().x; for(int i=0;i<60*20;i++) g.Step({},Dt);
    std::printf("   hands off for 20 s: %.2f m higher or lower, %.1f m further\n",g.Player().z-held,g.Player().x-there);
    assert(std::abs(g.Player().z-held)<3.);
    g=Sleigh({at::VX(-140.),at::VY(0.),Ground,0.}); g.Step(shift,Dt); for(int i=0;i<60*4;i++) g.Step(up,Dt);
    for(int i=0;i<60*4;i++) g.Step(brake,Dt);
    t=0.; double hardest=0.; while(g.airborne && t<60.) { const double z=g.Player().z; g.Step(down,Dt); hardest=std::max(hardest,(z-g.Player().z)/Dt); t+=Dt; }
    assert(!g.airborne && g.Player().z<Ground+1.);
    std::printf("PASS  the sleigh: 14 m/s in %.1f s, top %.0f m/s, stops in %.1f s, 40 m up in %.1f s, down in %.1f s at %.0f m/s; nose %.1f, lean %.1f, turn %.1f rad/s at most\n",toRun,top,stop,toHigh,t,hardest,worstPitch,worstBank,worstYaw);
}

void presents()
{
    // A round over roofs: every present lands, softly, and most of them find a roof. That house keeps its lights.
    Game g=Sleigh({at::VX(-140.),at::VY(0.),Ground,0.});
    // Some blocks as houses, on land where nothing stands.
    const double X=-1800., Y=-760.;
    const auto flat=[&](double x,double y) { return Terrain(x,y); };
    for(int k=0;k<8;k++) { const double x=X+k*34., y=Y+(k%2?17.:-17.), z=flat(x,y); g.walls.push_back({}); Block& b=g.walls.back(); b.x=x; b.y=y; b.halfX=6.; b.halfY=5.; b.top=z+7.; }
    double high=0.; for(int k=0;k<8;k++) high=std::max(high,flat(X+k*34.,Y));
    g.form[Garage]=Kind::Heli; Pose& p=g.fleet[Garage]; p={X-40.,Y,high+42.,0.}; p.speed=18.; g.airborne=true; g.hold=p.z;
    Control drop; drop.horn=true; drop.go=.6; Control on; on.go=.6;
    const int before=g.kerst.total;
    double softest=0.; std::vector<double> z;
    for(int i=0;i<60*18;i++) { g.Step(i%40==0?drop:on,Dt); }
    for(int i=0;i<60*40;i++) {
        z.clear(); for(const auto& q:g.kerst.gifts) z.push_back(q.landed?1.e9:q.z);
        g.Step({},Dt);
        for(size_t k=0;k<z.size() && k<g.kerst.gifts.size();k++) if(z[k]<1.e8 && g.kerst.gifts[k].open>.95) softest=std::max(softest,(z[k]-g.kerst.gifts[k].z)/Dt);
    }
    const Yule& k=g.kerst;
    std::printf("   %d presents, %d down, %d on a roof, %d houses lit, %.1f m/s down at most under the cloth\n",k.dropped,k.landings,k.roofs,int(k.houses.size()),softest);
    assert(k.dropped>12 && k.landings==k.dropped && k.total==before+k.dropped);
    assert(k.roofs>=5 && k.houses.size()>=4 && softest<4.6);
    for(const auto& q:k.gifts) assert(q.landed && std::isfinite(q.x+q.y+q.z) && q.z>=0. && (!q.roof || (q.house>=0 && q.house<int(k.houses.size()))));
    for(const auto& h:k.houses) assert(h.halfX>2. && h.top>h.low+2.);
    // For as long as he likes: the number of presents and of houses stays bounded, and nothing refers to a house that is gone.
    for(int i=0;i<60*240;i++) { Control c; c.horn=i%18==0; c.go=1.; c.steer=.35; g.Step(c,Dt); if(g.Player().z<high+30.) { c={}; c.up=1.; g.Step(c,Dt); }
        assert(int(k.gifts.size())<=Yule::MostGifts && int(k.houses.size())<=Yule::MostHouses);
        for(const auto& q:k.gifts) assert(q.house<int(k.houses.size())); }
    assert(k.dropped>300);
    // Fast over the houses: what he throws comes down before him, on the roof, gently, so that he sees the house light up.
    for(double fast:{12.,30.,48.}) {
        g=Sleigh({at::VX(-140.),at::VY(0.),Ground,0.});
        for(int n=0;n<24;n++) { const double x=X+n*34., y=Y+(n%2?17.:-17.); g.walls.push_back({}); Block& b=g.walls.back(); b.x=x; b.y=y; b.halfX=6.; b.halfY=5.; b.top=flat(x,y)+7.; }
        double top=0.; for(int n=0;n<24;n++) top=std::max(top,flat(X+n*34.,Y));
        g.form[Garage]=Kind::Heli; Pose& at2=g.fleet[Garage]; at2={X-60.,Y,top+44.,0.}; at2.speed=fast; g.airborne=true; g.hold=at2.z;
        int down=0, before2=0; double pace=0.; std::vector<double> had;
        for(int i=0;i<int(60*700./fast) && at2.x<X+500.;i++) {
            had.clear(); for(const auto& q:g.kerst.gifts) had.push_back(q.landed?1.e9:q.z);
            Control c; c.go=1.; c.horn=i%45==5; const int landed=g.kerst.landings; at2.speed=fast; g.Step(c,Dt);
            if(g.kerst.landings==landed) continue;
            for(size_t n=0;n<had.size() && n<g.kerst.gifts.size();n++) { const auto& q=g.kerst.gifts[n]; if(had[n]>1.e8 || !q.landed) continue; down++; before2+=q.x>at2.x; const double v=(had[n]-q.z)/Dt; pace=std::max(pace,v); }
        }
        std::printf("   at %.0f m/s: %d came down, %d of them before him, %d roofs, at most %.1f m/s at the end\n",fast,down,before2,g.kerst.roofs,pace);
        assert(down>=4 && before2>=down*3/4 && g.kerst.roofs>=down*3/4 && pace<4.8);
    }
    // On the ground he sets them down beside him; they do not end up in the sleigh, and he drives on through them unhindered.
    g=Sleigh({at::VX(-140.),at::VY(0.),Ground,0.}); { Control c; c.horn=true; g.Step(c,Dt); }
    assert(g.kerst.gifts.size()==1); for(int i=0;i<120;i++) g.Step({},Dt);
    assert(g.kerst.gifts[0].landed && std::hypot(g.kerst.gifts[0].x-g.Player().x,g.kerst.gifts[0].y-g.Player().y)<9.);
    // The horn of every other ride stays a horn.
    { Game o; o.kerst.quiet=true; o.Summon(FindModel("Sport")); o.SetActiveForTest(Garage); Control c; c.horn=true; for(int i=0;i<60;i++) o.Step(c,Dt); assert(o.kerst.dropped==0 && o.kerst.thrown==0); }
    std::puts("PASS  presents: all of them land, softly, most on a roof, and never too many");
}

void snowballs()
{
    Game g; g.kerst.quiet=true; g.active=Foot;
    Pose& me=g.fleet[Foot]; me={-900.,600.,Terrain(-900.,600.),0.}; g.swim=false;
    Control horn; horn.horn=true;
    for(int i=0;i<30;i++) g.Step({},Dt);
    // No snow, no ball: the key does what it did.
    g.weather.Set(Climate::Sunny,12.); g.Step(horn,Dt); assert(g.kerst.thrown==0);
    g.weather.Set(Climate::Snow,12.); g.weather.hold=1.e9; for(int i=0;i<30;i++) g.Step({},Dt);
    assert(g.kerst.Snowy(g));
    const Pose at=g.Player();
    const double yaw=.7;
    const int man=g.kerst.AddSnowman(at.x+std::cos(yaw)*9.,at.y+std::sin(yaw)*9.,Terrain(at.x+std::cos(yaw)*9.,at.y+std::sin(yaw)*9.),0.,false);
    // Aimed nearly right is right: the snowman loses his hat, and gets it back.
    horn.viewYaw=yaw+.25; g.Step(horn,Dt);
    assert(g.kerst.thrown==1);
    double shook=0., hat=-1.;
    for(int i=0;i<60*2;i++) { g.Step({},Dt); shook=std::max(shook,g.kerst.men[size_t(man)].wobble); hat=std::max(hat,g.kerst.men[size_t(man)].hat); }
    assert(g.kerst.men[size_t(man)].hits==1 && g.kerst.hats==1 && shook>.9 && hat>.5);
    for(int i=0;i<60*3;i++) g.Step({},Dt);
    assert(g.kerst.men[size_t(man)].hat<0.);
    // People everywhere, he throws all round for a minute: every ball falls apart a good step before somebody, and they laugh.
    struct Person { double x,y; }; std::vector<Person> crowd;
    for(int k=0;k<14;k++) crowd.push_back({at.x+std::cos(k*.45+1.6)*(4.+k%3*2.5),at.y+std::sin(k*.45+1.6)*(4.+k%3*2.5)});
    g.kerst.someone=[&](double x,double y,double,double r) { for(size_t i=0;i<crowd.size();i++) if(std::hypot(crowd[i].x-x,crowd[i].y-y)<r) return int(i); return -1; };
    double nearest=1.e9;
    for(int i=0;i<60*60;i++) {
        horn.viewYaw=i*.013; g.Step(i%34==0?horn:Control{},Dt);
        for(const auto& b:g.kerst.balls) if(b.from==0) for(const Person& q:crowd) nearest=std::min(nearest,std::hypot(q.x-b.x,q.y-b.y));
        assert(g.kerst.balls.size()<44 && g.kerst.splats.size()<=24);
    }
    std::printf("   %d thrown, %d times somebody laughed, closest to anybody %.2f m, %d hats\n",g.kerst.thrown,g.kerst.laughs,nearest,g.kerst.hats);
    assert(g.kerst.laughs>10 && nearest>.55);
    // At fifteen pictures a second a ball does not go through a snowman either.
    Game s; s.kerst.quiet=true; s.active=Foot; s.fleet[Foot]=at; s.weather.Set(Climate::Snow,12.); s.weather.hold=1.e9; for(int i=0;i<10;i++) s.Step({},1./15.);
    s.kerst.AddSnowman(s.Player().x+12.,s.Player().y,Terrain(s.Player().x+12.,s.Player().y),0.,false);
    Control c; c.horn=true; s.Step(c,1./15.); for(int i=0;i<45;i++) s.Step({},1./15.);
    assert(s.kerst.men[0].hits==1);
    std::puts("PASS  snowballs: only in the snow, on snowmen, never on somebody");
}

void wonders()
{
    // Two hours of standing about in different places: they come one at a time, all of them that fit, never twice in a row, and with a pause.
    struct Place { const char* name; double x,y; }; const Place places[]={{"the beach",-640.,520.},{"the old square",TownX,TownY-14.},{"the fire station",StationX+30.,StationY-40.},{"the city",2160.,-90.}};
    std::set<int> all; std::mutex door; std::vector<std::thread> crew;                  // the four places do not need each other
    for(const Place& at:places) crew.emplace_back([&,at] {
        Game g; g.active=Foot; g.fleet[Foot]={at.x,at.y,std::max(0.,Terrain(at.x,at.y)),1.2};
        std::set<int> seen; int last=0, times=0, twice=0; double pause=0., least=1.e9, worst=0.; auto was=Yule::Wonder::None;
        for(double t=0.;t<7200.;t+=1./30.) {
            g.fleet[Foot].x=at.x; g.fleet[Foot].y=at.y;
            g.kerst.look=std::remainder(t*.03,6.283185);           // he looks about him
            g.Step({},1./30.);
            const auto& n=g.kerst.now;
            // What begins in the water or the air begins where he looks, near enough to see and with nothing before it.
            if(n.what!=Yule::Wonder::None && was==Yule::Wonder::None && n.what!=Yule::Wonder::Engine && n.what!=Yule::Wonder::Circus) {
                const double off=std::abs(std::remainder(std::atan2(n.y-at.y,n.x-at.x)-g.kerst.look,6.283185)), far=std::hypot(n.x-at.x,n.y-at.y);
                assert(off<1. && far<630.); worst=std::max(worst,off);
            }
            if(n.what!=Yule::Wonder::None && was==Yule::Wonder::None) { if(times) least=std::min(least,pause); twice+=int(n.what)==last; last=int(n.what); seen.insert(last); times++; }
            pause=n.what==Yule::Wonder::None?pause+1./30.:0.; was=n.what;
            assert(std::isfinite(n.x+n.y+n.z) && n.age<=n.span+.1 && n.span<=200.);
        }
        const std::lock_guard<std::mutex> hold(door); all.insert(seen.begin(),seen.end());
        std::printf("   %-17s %3d in two hours, %d kinds, at least %.0f s between them\n",at.name,times,int(seen.size()),least);
        std::printf("   kinds:"); for(int k:seen) std::printf(" %d",k);
        std::printf("; twice in a row: %d; the furthest from the middle of his picture %.0f degrees\n",twice,worst*57.3);
        assert(times>10 && least>60. && twice<=(seen.size()>1?times/6:times));
    });
    for(std::thread& w:crew) w.join();
    // Every kind of the whole year has been; it is no Christmas here, so the Kerstman has not (he has his own test, santa).
    assert(all.size()==size_t(Yule::Wonder::Count)-2 && !all.count(int(Yule::Wonder::Santa)));
    // Never while he is busy: in a race, a call or a trip nothing begins.
    Game g; g.Summon(FindModel("Brandweer")); g.kerst.calm=0.;
    Control horn; horn.horn=true;
    g.Step(horn,Dt);
    if(g.call.stage) { for(int i=0;i<60*20 && g.call.stage;i++) { g.Step({},Dt); assert(g.kerst.now.what==Yule::Wonder::None || !g.call.stage); } }
    // The parade and the fire engine keep off every road of the traffic.
    for(double x=TownX-60.;x<=TownX+60.;x+=2.) assert(Terrain(x,TownY)>.5);
    std::puts("PASS  things that happen by themselves: one at a time, never while he is busy");
}

void Plan(Game& g);
// A present from his brother: wherever he stands it comes down in front of him, on open ground, and he only has to walk on to have it. In every season.
void brother()
{
    int places=0, came=0, had=0; double most=0., longest=0.;
    const auto one=std::make_unique<Game>(); Plan(*one); const Game& first=*one;
    for(int n=0;n<TripCount*4;n++) {
        const auto g=std::make_unique<Game>(first); g->Settle(); g->weather.Set(Climate::Sunny,12.); g->Travel(n/4); Pose& me=g->fleet[Foot]; if(g->active!=Foot) { Control c; c.use=true; g->Step(c,Dt); }
        for(int i=0;i<90;i++) g->Step({},Dt);
        if(g->active!=Foot || g->airborne || g->riding>=0 || Terrain(me.x,me.y)<.6 || std::abs(me.z-Terrain(me.x,me.y))>1.) continue;
        places++; const double way=me.yaw+n%4*1.5707963; me.yaw=way; g->kerst.look=way;
        assert(g->kerst.gaf<0 && g->kerst.gifts.empty()); if(!g->kerst.Cadeau(*g,3)) continue;
        came++; assert(g->kerst.gifts.size()==1 && g->kerst.gifts[0].van==3 && g->kerst.gifts[0].his);
        const double far=std::hypot(g->kerst.gifts[0].x-me.x,g->kerst.gifts[0].y-me.y); most=std::max(most,far); assert(far>5. && far<10.);
        int i=0; for(;i<60*20 && !g->kerst.gifts[0].landed;i++) { g->Step({},Dt); assert(g->kerst.gaf<0 && g->kerst.gifts.size()==1); }
        assert(g->kerst.gifts[0].landed); longest=std::max(longest,i*Dt);
        // He walks to it. He only looks where it stands.
        for(i=0;i<60*8 && g->kerst.gaf<0;i++) { Control c; if(!g->kerst.gifts.empty()) c.viewYaw=std::atan2(g->kerst.gifts[0].y-me.y,g->kerst.gifts[0].x-me.x); c.go=1.; g->Step(c,Dt); }
        if(g->kerst.gaf==3) had++; else std::printf("   NOT REACHED: trip %d, way %d, at %.1f %.1f %.1f, it stands at %.1f %.1f %.1f, he is %s\n",n/4,n%4,me.x,me.y,me.z,g->kerst.gifts.empty()?0.:g->kerst.gifts[0].x,g->kerst.gifts.empty()?0.:g->kerst.gifts[0].y,g->kerst.gifts.empty()?0.:g->kerst.gifts[0].z,g->active==Foot?"on foot":"in something");
        assert(g->kerst.gaf!=3 || g->kerst.gifts.empty());
    }
    std::printf("   %d places: it came at %d of them, at most %.1f m away, down in %.1f s, opened %d times\n",places,came,most,longest,had);
    assert(places>40 && came>=places*9/10 && had==came);
    // From the Kerstman stays from the Kerstman; and not under a roof, on the water, in the air.
    { const auto g=std::make_unique<Game>(first); g->Settle(); g->fleet[Foot].z+=40.; g->airborne=true; assert(!g->kerst.Cadeau(*g,2) && g->kerst.gifts.empty()); }
    std::puts("PASS  a present from his brother: in front of him, down softly, and his when he walks into it");
}

// Everything solid that the real game writes down (see SolidPlan in IslandWorld.cpp).
void Plan(Game& g)
{
    std::ifstream in("Tests/World.txt"); std::string line; int many=0;
    while(std::getline(in,line)) if(!line.empty() && line[0]=='W') {
        std::istringstream s(line.substr(1)); Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; if(int firm=0;s>>firm) b.firm=firm!=0; if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; g.walls.push_back(b); many++;
    }
    assert(many>10000);
    g.Settle();
}

void santa()
{
    // The Kerstman by himself: only at Christmas, and in the dark, except on 24 and 25 December. His round goes through nothing, and his
    // present comes down where the boy can get at it.
    struct Place { const char* name; double x,y,yaw; };
    const Place places[]={{"the drive",-745.,478.,1.4},{"the beach",-640.,520.,1.2},{"the old square",TownX,TownY+22.,-1.57},{"the winter village",-520.,-1868.,-1.57},{"the meadow",-900.,600.,2.4},{"the city",2174.,-82.,-1.9}};
    int came=0;
    for(const Place& at:places) {
        const std::unique_ptr<Game> world=std::make_unique<Game>(); Game& g=*world; Plan(g); g.active=Foot;
        g.fleet[Foot]={at.x,at.y,g.Floor(at.x,at.y,Terrain(at.x,at.y)+3.),at.yaw};
        auto& k=g.kerst; k.look=at.yaw; Yule::Happening h;
        g.weather.hour=20.; k.Calendar(g,2026,7,1,20); assert(!k.Fits(g,Yule::Wonder::Santa,h));
        k.Calendar(g,2026,12,20,20); const bool evening=k.Fits(g,Yule::Wonder::Santa,h);
        g.weather.hour=12.; assert(!k.Fits(g,Yule::Wonder::Santa,h));
        k.Calendar(g,2026,12,24,12); assert(k.Fits(g,Yule::Wonder::Santa,h)==evening);
        std::printf("   %-18s %s\n",at.name,evening?"he comes":"no room for him here");
        if(!evening) continue;
        came++;
        // On the day itself he is the first of all.
        k.calm=.1; k.done=0;
        // As long as he looks at a wall or runs, nothing else takes the turn; as soon as he stands in the open, there he is.
        for(int i=0;i<60*20;i++) { g.fleet[Foot]={at.x,at.y,g.fleet[Foot].z,at.yaw}; g.fleet[Foot].speed=6.; Control run; run.go=1.; run.boost=true; run.viewYaw=at.yaw; g.Step(run,Dt); }
        g.fleet[Foot]={at.x,at.y,g.Floor(at.x,at.y,Terrain(at.x,at.y)+3.),at.yaw};
        std::printf("      while he runs: %s\n",k.now.what==Yule::Wonder::None?"nothing yet":"something came");
        for(int i=0;i<60*5 && k.now.what==Yule::Wonder::None;i++) g.Step({},Dt);
        assert(k.now.what==Yule::Wonder::Santa);
        double low=1.e9, fast=0., turn=0.; Yule::Flight was=Yule::SantaAt(k.now,0.);
        for(double t=.1;t<k.now.span;t+=.1) {
            const auto f=Yule::SantaAt(k.now,t);
            low=std::min(low,f.z-std::max(0.,Terrain(f.x,f.y))); fast=std::max(fast,std::sqrt((f.x-was.x)*(f.x-was.x)+(f.y-was.y)*(f.y-was.y)+(f.z-was.z)*(f.z-was.z))/.1); turn=std::max(turn,std::abs(Wrap(f.yaw-was.yaw))/.1);
            assert(!g.Obstructed(f.x,f.y,f.z-1.5,2.5,3.)); was=f;
        }
        const int coins=g.rings;
        for(int i=0;i<60*45 && (k.gifts.empty() || !k.gifts.back().landed);i++) g.Step({},Dt);
        assert(!k.gifts.empty() && k.gifts.back().his && k.gifts.back().landed);
        const auto p=k.gifts.back(); const Pose& me=g.fleet[Foot]; const double off=std::hypot(p.x-p.tx,p.y-p.ty), far=std::hypot(p.x-me.x,p.y-me.y);
        // From where he stands he is not straight above but in the picture, at least most of the time that he passes in front.
        int within=0, before3=0; for(double t=3.;t<17.5;t+=.25) { const auto f=Yule::SantaAt(k.now,t); before3++; within+=std::atan2(f.z-g.fleet[Foot].z-2.6,std::hypot(f.x-at.x,f.y-at.y)+6.)<.35; }
        std::printf("      in the picture for his height %d of %d\n",within,before3); assert(within*3>before3*2);
        std::printf("      lowest %.0f m, at most %.0f m/s and %.1f rad/s; present %.1f m from its spot, %.1f m from him\n",low,fast,turn,off,far);
        assert(low>4.8 && fast<82. && off<2.5 && far<16. && std::abs(p.z-me.z)<1.6 && k.unwrapped==0);
        // He walks up to it, and it opens.
        Control c; c.go=1.; for(int i=0;i<60*12 && !k.unwrapped;i++) { c.viewYaw=std::atan2(p.y-me.y,p.x-me.x); g.Step(c,Dt); }
        assert(k.unwrapped==1 && g.rings==coins+5);
    }
    assert(came>=4);
    std::puts("PASS  the Kerstman: only in his weeks, through nothing, and his present is there to be opened");
}

void ways()
{
    // The dress stands in nobody's way: every trip, and every ride that is parked somewhere, gets away at full throttle just as far with it as
    // without it, forwards and backwards, and none of them is pushed off its place by a stall or a tree.
    std::vector<Block> all; std::vector<Block> dress;
    { const auto g=std::make_unique<Game>(); const size_t own=g->walls.size(); Plan(*g); all.assign(g->walls.begin()+std::ptrdiff_t(own),g->walls.end()); }
    { std::ifstream in("Tests/World.txt"); std::string line; while(std::getline(in,line)) if(!line.empty() && line[0]=='D') { std::istringstream s(line.substr(1)); Block b{}; s>>b.x>>b.y>>b.halfX>>b.halfY; dress.push_back(b); } }
    assert(dress.size()>20);
    std::vector<Block> bare; for(const Block& b:all) { bool of=false; for(const auto& d:dress) of=of || (std::abs(b.x-d.x)+std::abs(b.y-d.y)+std::abs(b.halfX-d.halfX)+std::abs(b.halfY-d.halfY)<.002); if(!of) bare.push_back(b); }
    assert(all.size()-bare.size()==dress.size());
    struct Way { bool trip; int id; double go,far[2]; Pose from[2]; };
    std::vector<Way> list; for(double go:{1.,-1.}) { for(int i=0;i<TripCount;i++) list.push_back({true,i,go,{},{}}); for(int i=1;i<VehicleCount;i++) list.push_back({false,i,go,{},{}}); }
    std::atomic<size_t> next{0}; std::vector<std::thread> hands;
    for(int h=0;h<4;h++) hands.emplace_back([&] { for(size_t n;(n=next++)<list.size();) { Way& w=list[n]; for(int k=0;k<2;k++) {
        const auto world=std::make_unique<Game>(); Game& g=*world; g.kerst.quiet=true; for(const Block& b:k?all:bare) g.walls.push_back(b); g.Settle(); g.weather.Set(Climate::Sunny,12.); g.weather.hold=1.e9;
        const int ride=w.trip?int(Trip(w.id).ride):w.id;
        if(w.trip) { g.Travel(w.id); Control in; in.use=true; w.from[k]=g.fleet[size_t(ride)]; g.Step(in,Dt); } else { g.SetActiveForTest(Vehicle(ride)); w.from[k]=g.fleet[size_t(ride)]; }
        for(int i=0;i<330 && g.active==ride;i++) { Control c; if(w.go>0.) { c.go=1.; c.boost=true; } else c.brake=1.; g.Step(c,Dt); w.far[k]=std::max(w.far[k],Distance(g.fleet[size_t(ride)],w.from[k])); }
    } } });
    for(auto& h:hands) h.join();
    int bad=0;
    // (Whoever is more than thirty metres on by then has left; there a nutcracker right before the wall that stops him anyway may cost him four.)
    for(const Way& w:list) if(w.far[1]<w.far[0]-(w.far[1]>30.?4.:.5) || Distance(w.from[0],w.from[1])>.3) { bad++; std::printf("   IN THE WAY: %s %d %s, %.1f m without the dress, %.1f m with it, from %.1f %.1f\n",w.trip?"trip":"ride",w.id,w.go>0.?"ahead":"back",w.far[0],w.far[1],w.from[1].x,w.from[1].y); }
    assert(!bad);
    std::printf("PASS  the dress (%d walls) is in nobody's way: %d departures\n",int(dress.size()),int(list.size()));
}
}

int main(int count,char** words)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    // Kerst wonders: only that part.
    const std::pair<const char*,void(*)()> parts[]={{"calendar",calendar},{"weeks",snowy_weeks},{"off",off},{"save",save},{"sleigh",sleigh},{"presents",presents},{"brother",brother},{"snowballs",snowballs},{"wonders",wonders},{"santa",santa},{"ways",ways}};
    for(const auto& [name,part]:parts) if(count<2 || !std::strcmp(words[1],name)) part();
}
