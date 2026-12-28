// How the rides of round six sound that go like nothing else he has: one row for each, looked up by its id.
// An engine out of the tables (motor_*.wav), or a loop of what rolls, glides and flaps, or both. Included by IslandGehoor.cpp.
struct Rit
{
    const char* id;
    Voice voice;                   // its engine; Silent: none
    double loud;                   // how loud that engine is beside the others
    int loop;                      // what else there is to hear, -1: nothing
    double low,high;               // how loud, at rest and at full speed; low 0: it only sounds while it moves, and not in the air
    double slow,fast;              // and how high
    double tyres;                  // how much of ordinary tyres it has on the road, 0: none
    bool roof;                     // rain falls on a roof, and from the seat he looks through a window
    bool doors;                    // a door falls shut when he gets in
    int lands=-1;                  // what comes down after a jump; -1: springs
};
constexpr Rit Ritten[]={
    {"Motor",twin,1.,-1,0.,0.,1.,1.,.75,false,false},              {"Skateboard",Silent,0.,wagen_skate_rol,0.,.55,.8,1.45,0.,false,false,schakel},
    {"Badkuip",Silent,0.,wagen_bad_bubbel,.22,.36,.85,1.15,.3,false,false},   {"Bed",Silent,0.,wagen_bed_rammel,0.,.46,.75,1.2,.15,false,false},
    {"Sneeuwscooter",tweetakt,.95,wagen_slee_glij,0.,.26,.8,1.3,0.,false,false}, {"Slee",Silent,0.,wagen_slee_glij,0.,.5,.75,1.35,0.,false,false},
    {"Hovercraft",Silent,0.,wagen_hover,.3,.56,.72,1.2,0.,false,false},        {"Badeend",buiten,.5,-1,0.,0.,1.,1.,0.,false,false},
    {"Dubbeldekker",ster,1.,wagen_zeil_wapper,0.,.10,.8,1.2,.4,false,false},   {"Tapijt",Silent,0.,wagen_tapijt_suis,.2,.46,.8,1.25,0.,false,false},
    {"Scooter",elektrisch,.6,-1,0.,0.,1.,1.,.4,false,false},                   {"Bakfiets",Silent,0.,wagen_fiets_ketting,0.,.42,.6,1.3,.35,false,false},
    {"Tandem",Silent,0.,wagen_fiets_ketting,0.,.44,.7,1.45,.3,false,false},    {"Rolschaatsen",Silent,0.,wagen_skeeler,0.,.52,.7,1.35,0.,false,false},
    {"Ballonquad",cross,.9,-1,0.,0.,1.,1.,.8,false,false},                     {"Dragster",drag,1.05,-1,0.,0.,1.,1.,1.,false,false},
    {"Zilverpijl",acht,1.,-1,0.,0.,1.,1.,.9,false,true},                       {"Tuktuk",brommer,.9,-1,0.,0.,1.,1.,.6,true,false},
    {"Kampeerbus",kever,.95,-1,0.,0.,1.,1.,.9,true,true},                      {"Treintje",Silent,0.,wagen_bed_rammel,0.,.16,.6,.9,.3,true,false},
    {"Roadtrain",vracht,1.05,-1,0.,0.,1.,1.,1.2,true,true},                    {"Mijntruck",reus,1.1,-1,0.,0.,1.,1.,1.25,true,true},
    {"Maaidorser",trekker,.85,wagen_maaidorser,.16,.34,.9,1.05,.9,true,true},  {"Popcornwagen",klein,.85,-1,0.,0.,1.,1.,.9,true,true},
    {"Hotdogwagen",vracht,.8,-1,0.,0.,1.,1.,1.,true,true},                     {"Bank",elektrisch,.5,-1,0.,0.,1.,1.,.25,false,false},
    {"Winkelwagen",Silent,0.,wagen_bed_rammel,0.,.55,.95,1.5,0.,false,false,metal_clank}, {"Schoen",Silent,0.,-1,0.,0.,1.,1.,0.,false,false,wagen_stampvoet},
    {"Skippybal",Silent,0.,-1,0.,0.,1.,1.,0.,false,false,wagen_skippy},        {"Monowiel",cross,.85,-1,0.,0.,1.,1.,.7,false,false},
    {"Hamsterbal",Silent,0.,band_gras,0.,.3,.55,.8,.4,false,false,wagen_skippy}, {"Zeilwagen",Silent,0.,wagen_zeil_wapper,.14,.44,.85,1.15,.7,false,false},
    {"Bobslee",Silent,0.,wagen_bobslee,0.,.62,.75,1.4,0.,false,false},         {"Hondenslee",Silent,0.,wagen_slee_glij,0.,.46,.7,1.15,0.,false,false},
    {"Pistenbully",vracht,.85,wagen_pistenbully,0.,.24,.8,1.1,0.,true,true},   {"Rupsauto",trekker,.8,wagen_pistenbully,0.,.2,.9,1.3,.15,false,false},
    {"Zwaan",Silent,0.,wagen_zwaan_trap,0.,.42,.6,1.25,0.,false,false},        {"Kajak",Silent,0.,wagen_peddel,0.,.46,.65,1.25,0.,false,false},
    {"Catamaran",Silent,0.,wagen_zeil_wapper,.16,.44,.85,1.15,0.,false,false}, {"Vleugelboot",jetski,.85,-1,0.,0.,1.,1.,0.,true,false},
    {"Moerasboot",prop,1.05,-1,0.,0.,1.,1.,0.,false,false},                    {"Sleepboot",sleep,1.05,-1,0.,0.,1.,1.,0.,true,false},
    {"Vikingschip",Silent,0.,wagen_viking_riem,0.,.5,.7,1.1,0.,false,false},   {"Surfplank",Silent,0.,wagen_surf_golf,0.,.5,.8,1.15,0.,false,false},
    {"Zweefvliegtuig",Silent,0.,wagen_zweef,.06,.5,.7,1.3,.3,true,true},       {"Deltavlieger",Silent,0.,wagen_zweef,.08,.46,.8,1.35,0.,false,false},
    {"Gyrocopter",prop,.85,-1,0.,0.,1.,1.,.4,false,false},                     {"Stuntjet",straal,1.,-1,0.,0.,1.,1.,.5,true,true},
    {"Luchtschip",Silent,0.,wagen_luchtschip,.26,.42,.8,1.15,0.,true,false},   {"Jetpack",Silent,0.,wagen_jetpack,.22,.46,.8,1.2,0.,false,false},
    {"Drone",drone,.85,-1,0.,0.,1.,1.,0.,false,false},                         {"Schotel",Silent,0.,wagen_ufo_zoem,.28,.44,.75,1.4,0.,true,false},
    {"Zijspan",twin,.9,-1,0.,0.,1.,1.,.8,false,false},                         {"Spuitwagen",vracht,.95,-1,0.,0.,1.,1.,1.1,false,true},
    {"Harmonicabus",vracht,.9,-1,0.,0.,1.,1.,1.1,true,true},                   {"Blokkenwagen",trekker,.9,-1,0.,0.,1.,1.15,.9,true,true},
    {"Blokkenrobot",Silent,0.,wagen_hover,.05,.13,.7,1.1,0.,true,false}};
int RitOf(const Model& m) { int i=0; for(const Rit& r:Ritten) { if(!std::strcmp(m.id,r.id)) return i; i++; } return -1; }
