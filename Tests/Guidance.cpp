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
    {1,6.0,"welcome"},{6.1,1.4,"praise_2"},{15.2,2.9,"sky_mist"},{18.2,3.3,"day_noon"},{30.7,3.2,"ride_bus"},{50.2,1.3,"praise_4"},{66.1,3.5,"ride_rescue"},
    {84.2,2.4,"ride_car"},{88.8,5.4,"ride_fire"},{93.4,3.1,"ride_yacht"},{102.1,3.6,"ride_monster"},{117.3,3.3,"day_noon"},{122.6,3.8,"splash_2"},{155.3,3.4,"ride_sport"},
    {249.1,1.4,"praise_2"},{250.9,4.1,"place_boom"},{262.7,6.0,"garage_open"},{273.3,4.1,"sky_rain"},{289.8,2.4,"ride_car"},{291.5,3.1,"ride_offroad"},{298.6,2.9,"place_lake"},
    {306.2,1.4,"praise_2"},{308.5,3.8,"ride_police"},{321.3,4.1,"sky_storm"},{327.2,2.5,"sky_sunny"},{336.2,2.0,"boom_2"},{340.3,3.4,"call_new"},{342.9,4.5,"call_00"},
    {359.6,2.7,"crash_1"},{372.4,1.0,"praise_1"},{376,3.9,"ride_jumbo"},{385.4,2.5,"sky_sunny"},{437,3.2,"ride_bus"},{451.7,1.9,"call_there"},{471.3,2.4,"done_00"},
    {480.8,2.8,"sky_rainbow"},{489,3.0,"call_medal_3"},{494.4,2.0,"boom_2"},{507.9,4.0,"ride_f1"},{517.3,1.1,"praise_3"},{525.7,2.5,"sky_sunny"},{530.7,1.0,"praise_1"},
    {539.5,3.1,"ride_yacht"},{560.3,3.2,"ride_bus"},{589.6,1.8,"sky_cloudy"},{595.1,4.1,"sky_storm"},{598.8,3.6,"ride_monster"},{618.6,1.1,"praise_3"},{626.2,3.8,"splash_1"},
    {667.8,1.8,"sky_cloudy"},{676.4,2.1,"boom_water"},{681.2,1.4,"praise_2"},{683.2,3.8,"ride_police"},{691.6,3.0,"barrels_1"},{693.4,2.5,"sky_sunny"},{695.9,6.4,"fly_key"},
    {710.9,4.1,"skydive"},{726.1,3.4,"day_evening"},{732.5,3.5,"ride_rescue"},{769,3.3,"ride_plane"},{772.6,3.4,"call_new"},{784.8,4.0,"call_06"},{823.7,1.4,"praise_2"},
    {825.6,2.5,"sky_sunny"},{844.7,3.5,"goal"},{852.9,1.1,"praise_3"},{856.1,1.9,"call_there"},{858.5,2.4,"done_06"},{885.1,3.0,"call_medal_3"},{891.8,3.5,"place_bridge"},
    {910.8,2.0,"boom_2"},{920.2,3.1,"place_airport"},{926.2,2.1,"crash_2"},{961.6,2.4,"ride_car"},{981.8,3.4,"day_evening"},{992.3,4.0,"place_oldtown"},{999.4,4.0,"ride_f1"},
    {1014.8,2.1,"boom_water"},{1021.9,3.8,"day_night"},{1053.4,3.1,"boom_4"},{1064.3,1.8,"sky_cloudy"},{1072.3,3.5,"ride_rescue"},{1076.8,3.1,"ride_offroad"},
    {1102.8,3.4,"call_new"},{1113.5,3.9,"call_07"},{1133.5,4.1,"skydive"},{1138,2.9,"place_harbour"},{1146.1,3.1,"chain_1"},{1152.1,1.9,"call_there"},{1156.8,2.9,"done_07"},
    {1166.5,2.9,"place_lake"},{1175.5,3.0,"call_medal_3"},{1184.9,2.1,"crash_2"},{1204.5,3.4,"ride_sport"},{1226,2.9,"sky_mist"},{1230.8,4.1,"skydive"},{1257.5,2.9,"ride_kart"},
    {1265.3,3.0,"ride_speedboat"},{1288.9,2.7,"ride_medic"},{1327.9,3.5,"place_bridge"},{1332,3.2,"ride_bus"},{1343.7,1.3,"praise_4"},{1345.8,3.1,"ride_offroad"},
    {1357,3.2,"ride_bus"},{1361.7,6.0,"garage_open"},{1368.9,3.2,"ride_bus"},{1372.1,3.0,"fresh_2"},{1409.5,3.4,"day_morning"},{1424.8,3.5,"ride_rescue"},{1441.6,3.4,"day_morning"},
    {1455.1,1.4,"praise_2"},{1459.7,1.8,"sky_cloudy"},{1464.7,3.1,"place_airport"},{1470,2.1,"boom_water"},{1477.4,3.0,"ride_speedboat"},{1485.4,3.4,"call_new"},
    {1488.6,3.5,"call_10"},{1491,1.9,"call_there"},{1505.5,2.5,"done_10"},{1516.9,4.1,"place_boom"},{1536.8,2.9,"ride_kart"},{1549.5,3.1,"place_airport"},{1554.2,3.8,"splash_2"},
    {1580.7,2.9,"sky_mist"},{1595.6,2.9,"place_harbour"},{1631.1,3.0,"call_medal_3"},{1648.2,4.0,"place_oldtown"},{1650.9,3.6,"ride_monster"},{1657,4.1,"smoke_1"},
    {1678,2.1,"crash_2"},{1696.1,3.1,"place_airport"},{1724.8,1.3,"praise_4"},{1730.4,3.2,"ride_bus"},{1747,2.7,"crash_1"},{1759.7,2.1,"crash_2"},{1762.5,3.5,"place_bridge"},
    {1776.6,2.9,"ride_kart"},{1778.7,2.4,"ride_car"},{1785.2,3.3,"place_city"},{1790.3,2.9,"place_lake"},{1794.9,2.1,"crash_2"},{1805.2,2.9,"ride_kart"},{1838.3,3.6,"ride_monster"},
    {1846.3,3.0,"fresh_2"},{1849.9,2.0,"boom_2"},{1854.8,1.0,"praise_1"},{1858.9,3.1,"place_airport"},{1894,1.8,"sky_cloudy"},{1904.3,3.8,"splash_1"},{1914.9,3.4,"call_new"},
    {1928.5,4.4,"call_14"},{1947.3,1.9,"call_there"},{1960.8,2.4,"done_14"},{1962.4,3.6,"place_stadium"},{2005,2.9,"sky_mist"},{2036.9,2.9,"place_harbour"},
    {2081.6,2.8,"fireworks"},{2103.6,3.0,"call_medal_3"},{2108,3.5,"place_bridge"},{2121.8,1.3,"praise_4"},{2130,3.0,"ride_speedboat"},{2141.8,3.8,"day_night"},
    {2155.5,3.4,"day_evening"},{2183.3,4.1,"skydive"},{2205.1,1.8,"sky_cloudy"},{2220.1,3.4,"ride_sport"},{2233.9,3.1,"chain_1"},{2241.1,3.3,"ride_plane"},
    {2244.8,3.8,"ride_police"},{2324.5,3.4,"call_new"},{2329.4,4.5,"call_00"},{2353.8,2.4,"ride_car"},{2391,1.9,"call_there"},{2430.1,2.4,"done_00"},};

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
