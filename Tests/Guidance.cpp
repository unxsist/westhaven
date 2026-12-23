// When the guide may speak: the rules of IslandVoice.h, without the engine, and a real afternoon of playing through them.
#undef NDEBUG
#define WESTHAVEN_PLAIN
#include "IslandVoice.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
using namespace island;

// An evening made up by dice, forty minutes long: when a line is offered, how long it is, and its name. In the first version of the
// game somebody who plays heard one every fifteen seconds.
struct Event { double at,length; const char* key; };
static const Event Afternoon[]={
    {1,6.0,"welcome"},{9,2.7,"crash_1"},{22.6,3.4,"ride_sport"},{49.4,3.1,"chain_1"},{62.4,3.8,"splash_1"},{82.3,3.2,"ride_bus"},{105.5,4.1,"sky_rain"},{123.9,3.3,"ride_plane"},
    {132.6,4.1,"smoke_1"},{146,3.0,"barrels_1"},{151.7,2.7,"crash_1"},{160.2,1.9,"call_there"},{174.4,3.8,"ride_police"},{182.5,2.4,"done_14"},{228.9,4.0,"place_oldtown"},
    {250.1,3.8,"place_port"},{264.1,3.4,"ride_sport"},{267.2,2.9,"place_harbour"},{272.9,7.1,"sky_key"},{278.9,2.9,"ride_kart"},{284.9,2.5,"sky_sunny"},{291.6,3.6,"place_stadium"},
    {294.9,4.0,"ride_f1"},{306.6,4.1,"skydive"},{315.4,4.0,"chute"},{341.8,3.8,"splash_1"},{372.7,1.1,"praise_3"},{394.8,3.8,"garage_key"},{427.1,4.1,"sky_storm"},
    {437.8,3.1,"ride_offroad"},{449.5,3.1,"boom_4"},{471,2.1,"crash_3"},{497.3,3.1,"ride_yacht"},{513.7,3.1,"chain_1"},{522.9,4.0,"ride_f1"},{550.1,3.3,"ride_plane"},
    {563.4,2.7,"crash_1"},{577.9,2.7,"ride_medic"},{582.8,2.9,"sky_mist"},{597.3,1.3,"praise_4"},{607.2,3.1,"place_airport"},{622.8,3.0,"ride_speedboat"},{631.1,1.3,"praise_4"},
    {652.4,3.9,"map_key"},{655.1,5.2,"boat"},{695.4,3.8,"splash_1"},{727.8,3.4,"ride_sport"},{759.1,3.8,"place_port"},{774.9,3.8,"garage_key"},{785.4,3.6,"ride_monster"},
    {806.5,3.5,"ride_rescue"},{821.1,2.8,"sky_rainbow"},{843.3,2.1,"boom_water"},{851.6,3.5,"place_bridge"},{860.3,1.9,"call_there"},{864.9,3.4,"ride_sport"},
    {906.3,2.4,"done_06"},{940.1,3.3,"ride_plane"},{968.9,6.0,"garage_open"},{973.7,1.0,"praise_1"},{976.1,3.2,"ride_bus"},{979.1,5.2,"boat"},{992.2,2.9,"ride_kart"},
    {1004.8,3.0,"call_medal_3"},{1009.9,2.4,"done_14"},{1011.9,3.6,"turbo_key"},{1050.1,7.1,"sky_key"},{1056.3,4.0,"place_oldtown"},{1071.3,4.1,"place_boom"},
    {1090.6,2.5,"sky_sunny"},{1105.6,3.3,"ride_plane"},{1116.7,2.1,"crash_3"},{1128.2,3.1,"ride_offroad"},{1154.1,3.8,"splash_1"},{1160.3,3.5,"ride_rescue"},
    {1175.1,3.2,"ride_bus"},{1194.6,2.1,"crash_3"},{1200.1,4.1,"smoke_1"},{1208.3,2.7,"record"},{1218.4,3.4,"day_morning"},{1225.9,2.4,"done_14"},{1233,3.1,"chain_1"},
    {1235.5,4.4,"call_14"},{1250.1,4.0,"place_oldtown"},{1252.8,3.1,"boom_4"},{1259.2,3.1,"ride_offroad"},{1267.9,6.3,"mouse_key"},{1279.6,2.7,"crash_1"},{1291,3.6,"ride_monster"},
    {1295.1,3.3,"day_noon"},{1299.7,3.1,"ride_yacht"},{1306.3,3.6,"turbo_key"},{1311.5,4.1,"smoke_1"},{1323.1,3.5,"call_10"},{1327.7,2.1,"boom_water"},{1329.5,2.4,"done_06"},
    {1361.7,2.9,"sky_mist"},{1370.4,4.0,"call_06"},{1380.4,2.5,"done_10"},{1383.5,2.0,"boom_2"},{1387.5,1.8,"sky_cloudy"},{1414.5,3.4,"ride_sport"},{1418.6,2.1,"crash_3"},
    {1425.5,2.9,"done_07"},{1436,4.0,"ride_f1"},{1444,3.0,"call_medal_3"},{1450.6,2.9,"done_07"},{1459.5,6.0,"garage_open"},{1467,2.4,"ride_car"},{1473,2.4,"done_00"},
    {1481.2,3.3,"ride_plane"},{1501.5,1.8,"sky_cloudy"},{1522.1,3.5,"goal"},{1527.2,4.1,"drive_key"},{1553.9,3.4,"call_new"},{1562,2.9,"place_harbour"},{1601.1,2.4,"done_06"},
    {1624.1,3.8,"place_port"},{1635.9,4.0,"place_oldtown"},{1656.3,2.5,"sky_sunny"},{1659.1,4.1,"drive_key"},{1670.9,4.3,"heli_key"},{1688.6,4.1,"sky_storm"},
    {1695.1,2.8,"sky_rainbow"},{1709.5,6.0,"garage_open"},{1714.3,2.1,"crash_2"},{1716.7,6.0,"garage_open"},{1722.5,5.4,"ride_fire"},{1742.1,3.9,"call_07"},
    {1756.4,2.9,"done_07"},{1766.3,3.1,"chain_1"},{1778.4,4.3,"heli_key"},{1784.9,3.5,"call_10"},{1789,3.5,"place_bridge"},{1791.8,2.5,"fresh_3"},{1816.5,3.2,"ride_bus"},
    {1824.6,2.5,"fresh_3"},{1826.8,5.2,"boat"},{1830.2,3.0,"fresh_2"},{1833.1,2.7,"crash_1"},{1844.6,2.8,"sky_rainbow"},{1850.6,2.9,"place_lake"},{1863.1,2.7,"ride_medic"},
    {1865.2,2.5,"stars_10"},{1871.1,1.3,"praise_4"},{1882.2,4.1,"drive_key"},{1929.1,4.0,"ride_f1"},{1944.8,2.7,"crash_1"},{1959.6,3.0,"ride_speedboat"},{1967.1,2.5,"fresh_3"},
    {1969.3,3.8,"place_port"},{1995.8,5.4,"ride_fire"},{2012.7,4.3,"heli_key"},{2030.2,6.3,"mouse_key"},{2038,2.7,"crash_1"},{2044,2.4,"ride_car"},{2054.4,2.0,"boom_2"},
    {2058.1,2.9,"place_lake"},{2074.5,3.9,"call_07"},{2078.9,2.7,"crash_1"},{2082,2.1,"crash_2"},{2091.8,2.1,"crash_3"},{2105.1,3.8,"splash_1"},{2107.7,6.3,"mouse_key"},
    {2113,4.1,"skydive"},{2121,3.2,"ride_bus"},{2140.2,6.4,"fly_key"},{2161.2,3.5,"enter_key"},{2172.3,2.4,"done_06"},{2187,2.9,"sky_mist"},{2214,1.1,"praise_3"},
    {2217.6,3.4,"day_evening"},{2223.4,2.0,"boom_2"},{2230.8,3.3,"ride_plane"},{2234.5,4.1,"place_boom"},{2238,4.1,"smoke_1"},{2249.7,2.4,"done_00"},{2270.9,3.4,"ride_sport"},
    {2284.5,2.9,"place_harbour"},{2286.9,4.1,"place_boom"},{2300.7,5.2,"boat"},{2311.1,2.5,"fresh_3"},{2325.7,3.5,"enter_key"},{2357.9,3.4,"day_morning"},{2374.1,2.7,"record"},
    {2410.4,3.8,"place_port"},};

// The rules with a voice: a line lasts as long as its recording.
struct Guide2
{
    SpeechRules rules;
    std::map<std::string,int> names;
    struct Spoken { double at,end; std::string key; bool cut; };
    std::vector<Spoken> spoken;
    double left=0.;
    explicit Guide2(int amount) { rules.SetAmount(amount); }
    int Id(const std::string& key,double length=3.) { auto it=names.find(key); return it!=names.end()?it->second:names[key]=rules.Add(key,length); }
    bool Say(const std::string& key,double again=60.,double patience=5.,bool idle=false,double length=3.) { return rules.Want(Id(key,length),again,patience,idle); }
    void Run(double seconds,double dt=1./60.)
    {
        for(const double until=rules.clock+seconds;rules.clock<until-1e-9;) {
            const int next=rules.Step(dt);
            if(next>=0) { left=rules.lines[size_t(next)].length; spoken.push_back({rules.clock,0.,rules.lines[size_t(next)].key,false}); }
            else if(rules.Speaking()) {
                left-=dt;
                if(rules.Cut() || left<=0.) { spoken.back().end=rules.clock; spoken.back().cut=rules.Cut(); rules.Over(); }
            }
        }
    }
    int Count(const std::string& stem) const { int n=0; for(const auto& each:spoken) n+=each.key.rfind(stem,0)==0; return n; }
};

static void Replay(int amount,int most,double share)
{
    Guide2 g(amount);
    const double span=Afternoon[std::size(Afternoon)-1].at+10.;
    for(const Event& e:Afternoon) { if(e.at>g.rules.clock) g.Run(e.at-g.rules.clock); g.Say(e.key,5.,4.,false,e.length); }
    g.Run(10.);
    double talk=0., longest=0., before=0.;
    for(const auto& each:g.spoken) { talk+=each.end-each.at; longest=std::max(longest,each.at-before); before=each.end; }
    double was=0.; for(const Event& e:Afternoon) was+=e.length;
    longest=std::max(longest,g.rules.clock-before);
    std::printf("  %s: %zu lines instead of %zu, %.0f s of talk instead of %.0f in %.0f minutes, up to %.0f s of quiet\n",amount==2?"more":amount==1?"quiet":"off",g.spoken.size(),std::size(Afternoon),talk,was,span/60.,longest);
    assert(int(g.spoken.size())<=most && talk<=span*share);
    // Only what matters, and every emergency call once in a row.
    if(amount==1) for(const auto& each:g.spoken) assert(SpeechRules::PlaceOf(each.key).kind>=SpeechKind::Cheer);
    if(amount) assert(g.Count("call_1")+g.Count("call_0")>=5);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Replay(0,0,0.); Replay(1,18,.03); Replay(2,55,.08);

    // Where a line belongs: the longest name wins, and what nobody placed is chat.
    const auto kind=[](const char* key) { return SpeechRules::PlaceOf(key).kind; };
    assert(kind("film_2")==SpeechKind::Story && kind("q_welkom_0")==SpeechKind::Story && kind("count_10")==SpeechKind::Count);
    assert(kind("call_07")==SpeechKind::Task && kind("call_new")==SpeechKind::Chat && kind("call_medal_3")==SpeechKind::Chat);
    assert(kind("garage_key")==SpeechKind::Help && kind("garage_open")==SpeechKind::Chat && kind("sky_key")==SpeechKind::Help && kind("sky_rain")==SpeechKind::Chat);
    assert(kind("space_suit")==SpeechKind::Help && kind("space_suited")==SpeechKind::Chat && kind("kaart_weg")==SpeechKind::Help);
    assert(kind("schip_kapitein")==SpeechKind::Chat && kind("schip_kapitein_2")==SpeechKind::Task && kind("straat_kind_hoi")==SpeechKind::Street);
    assert(kind("something_new")==SpeechKind::Chat);

    // Quiet: no chat at all, however long it has been quiet. Nothing that was refused comes back later.
    { Guide2 g(1); g.Run(500.); for(const char* key:{"place_fair","ride_f1","sky_rain","straat_man_hoi","praise_1","crash_2","idle","rail_st_dorp","huis_bed","plek_1"}) assert(!g.Say(key)); g.Run(60.); assert(g.spoken.empty()); }
    // Cheers are rare: a lot of quiet before one, and four minutes between two.
    { Guide2 g(1); assert(g.Say("record")); g.Run(5.); for(int i=0;i<232;i++) { assert(!g.Say(i%2?"goal":"stars_10")); g.Run(1.); } g.Run(4.); assert(g.Say("goal")); }
    // Help: not right after something else, and not one after the other.
    { Guide2 g(1); assert(g.Say("q_welkom_0",0.,30.)); g.Run(4.); assert(!g.Say("drive_key",1.e9,4.)); g.Run(9.); assert(g.Say("drive_key",1.e9,14.)); g.Run(5.); assert(g.rules.lines[size_t(g.Id("drive_key"))].heard>0.);
      g.Run(30.); assert(!g.Say("boat",1.e9)); g.Run(30.); assert(g.Say("boat",1.e9)); g.Run(600.); assert(!g.Say("drive_key",60.)); }
    // The story is always said, one line after the other, and cuts off small talk but not a call.
    { Guide2 g(2); g.Run(100.); assert(g.Say("place_fair",300.,4.,false,4.)); g.Run(1.); assert(g.Say("q_pizza_0",0.,30.) && g.Say("q_pizza_1",0.,30.) && g.rules.Scene()); g.Run(12.);
      assert(g.spoken.size()==3 && g.spoken[0].cut && g.spoken[0].end-g.spoken[0].at<1.1 && g.spoken[1].key=="q_pizza_0" && g.spoken[2].at>g.spoken[1].end+.5 && !g.rules.Scene()); }
    { Guide2 g(1); g.Run(10.); assert(g.Say("call_06",5.,8.,false,4.)); g.Run(1.); assert(g.Say("q_pizza_0",0.,30.)); g.Run(12.); assert(g.spoken.size()==2 && !g.spoken[0].cut); }
    // Words on the screen keep waiting for the friend who says them, and for nobody else.
    { Guide2 g(1); g.Run(10.); g.Say("call_06"); g.Run(.5); assert(g.rules.Speaking() && !g.rules.Scene()); }
    // A friend who says hello is heard now and then. The words are on the screen every time.
    { Guide2 g(1); g.Run(30.); assert(g.Say("hallo_fenna_1",0.,30.) && g.rules.Scene()); g.Run(40.); assert(!g.Say("hallo_fenna_2",0.,30.)); g.Run(30.); assert(g.Say("hallo_sanne_1",0.,30.)); }
    // `again` 0 is for a line that has to be heard, as in the tests that measure the mix (IslandRailTest.cpp).
    { Guide2 g(1); g.Run(5.); for(const char* key:{"rail_st_raketbasis","rail_cab","space_wait","rail_wait"}) { assert(g.Say(key,0.,8.)); g.Run(4.); assert(g.spoken.back().key==key); } }
    // He skips the film: she stops, and asks who he is.
    { Guide2 g(1); g.Say("film_1",0.,30.,false,5.); g.Run(1.); assert(g.Say("kleding_eerste",60.,2.,false,5.)); g.Run(3.); assert(g.spoken.size()==2 && g.spoken[0].cut); g.rules.Moot(SpeechTopic::Menu); g.Run(1.); assert(!g.rules.Speaking()); }
    // Every number of the countdown, each on its own second, also when something else was going on.
    { Guide2 g(1); g.Run(30.);
      for(int i=10;i>=0;i--) { assert(g.Say("count_"+std::to_string(i),.1,.3,false,.83)==(i<=3)); g.Run(1.); }
      assert(g.Count("count_")==4); }
    { Guide2 g(2); g.Run(30.); g.Say("map_key",1.e9,4.,false,4.); g.Run(1.); const double zero=g.rules.clock;
      for(int i=10;i>=0;i--) { assert(g.Say("count_"+std::to_string(i),.1,.3,false,.83)); g.Run(1.); }
      assert(g.Count("count_")==11 && g.spoken[0].cut);
      for(size_t i=1;i<g.spoken.size();i++) assert(std::abs(g.spoken[i].at-zero-double(i-1))<.1); }
    // What it was about is over: not said any more. Hardly begun, so it may come back when it is needed.
    { Guide2 g(1); g.Run(30.); assert(g.Say("fly_key",1.e9,4.,false,6.)); g.Run(1.); g.rules.Moot(SpeechTopic::Ride); g.Run(90.); assert(g.spoken.size()==1 && g.spoken[0].end-g.spoken[0].at<1.1 && g.Say("fly_key",1.e9,4.)); }
    { Guide2 g(1); g.Run(30.); g.Say("q_pizza_0",0.,30.); g.Say("call_06",5.,8.); g.rules.Moot(SpeechTopic::Call); g.Run(20.); assert(g.Count("call_")==0); }
    // Too late is never: a call that has to wait longer than it is worth is dropped, and can be asked for again.
    { Guide2 g(1); g.Run(30.); g.Say("q_welkom_0",0.,30.,false,9.); g.Run(.5); assert(!g.Say("call_06",5.,8.)); g.Run(3.); assert(g.Say("call_06",5.,8.)); g.Run(8.); assert(g.Count("call_06")==1); }
    // Back from a menu with everything changed: first a look around.
    { Guide2 g(2); g.Run(100.); g.rules.Settle(8.); for(const char* key:{"place_fair","sky_storm","ride_f1","day_night","drive_key"}) assert(!g.Say(key,60.,4.)); g.Run(8.); assert(g.Say("place_fair",60.,4.)); assert(!g.Say("sky_storm",60.,4.)); }
    // Off in the middle of a word, on again, and nothing was saved up. What he asks for himself is said at once.
    { Guide2 g(1); g.Run(30.); g.Say("q_welkom_0",0.,30.,false,9.); g.Say("q_welkom_1",0.,30.); g.Run(2.); g.rules.SetAmount(0); assert(!g.rules.Scene()); g.Run(.1); assert(!g.rules.Speaking());
      assert(!g.Say("q_welkom_2",0.,30.) && !g.Say("count_3",.1,.3) && !g.rules.Ask(g.Id("q_welkom_2"))); g.Run(30.); g.rules.SetAmount(1); g.Run(30.); assert(g.spoken.size()==1);
      assert(g.rules.Latest()==g.Id("q_welkom_2") && g.rules.Ask(g.rules.Latest())); g.Run(1.); assert(g.spoken.back().key=="q_welkom_2");
      assert(g.rules.Ask(g.rules.Latest())); g.Run(1.); assert(g.spoken.size()==3); }
    // From more to quiet: what would not be said any more stops.
    { Guide2 g(2); g.Run(100.); g.Say("place_fair"); g.Run(1.); g.rules.SetAmount(1); g.Run(.1); assert(!g.rules.Speaking()); g.rules.SetAmount(7); assert(g.rules.AmountNow()==2); }
    // Without a sound card nobody tells her that the line has ended. It ends all the same.
    { SpeechRules r; const int line=r.Add("q_welkom_0",4.); r.Want(line,0.,30.); r.Step(.1); for(int i=0;i<80 && !r.Lost();i++) r.Step(.1); assert(r.Lost()); r.Over(); assert(!r.Scene()); }
    std::printf("GUIDANCE PASS\n");
}
