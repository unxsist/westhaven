#pragma once
// What he hears, worked out from the game itself: his steps on every ground, the voice of what he drives, the wheels on
// the road, the place round him with everything that calls from somewhere, and how that place answers.
// No engine types: Tests/Gehoor.cpp plays whole trips without a renderer and listens to them.
// It only sends orders to the mixer (IslandKlank.h). A sound whose file is missing falls back on an older one, or is silent.
#include "IslandKlank.h"
#include "IslandRondom.h"
#include "IslandStreken.h"
#include "IslandSim.h"
#include <functional>
#include <string>

namespace gehoor
{
// name of the file, and which older sound stands in for it ("" is silence)
#define GEHOOR_SOUNDS(X) \
    X(stap_steen,"") X(stap_gras,"") X(stap_grind,"") X(stap_hout,"") X(stap_sneeuw,"snow_step") X(stap_zand,"") X(stap_metaal,"") \
    X(stap_modder,"") X(stap_blad,"") X(stap_zacht,"") X(stap_water,"splash_small") X(sprong,"") X(neerkomen,"landing_thud") \
    X(autodeur_open,"") X(autodeur_dicht,"door_slide") X(zwaar_deur,"door_slide") X(start_auto,"") X(start_v8,"") X(start_diesel,"") X(start_motor,"") X(motor_uit,"") \
    X(remlucht,"") X(turbo_af,"") X(plof,"") X(schakel,"") X(veer,"landing_thud") X(stroom_aan,"radio_beep") \
    X(band_rol,"road_roll") X(band_grind,"road_roll") X(band_gras,"road_roll") X(band_sneeuw,"road_roll") X(band_zand,"road_roll") X(band_modder,"road_roll") X(band_nat,"") \
    X(band_piep,"tyre_skid") X(band_schuif,"") X(wind_rit,"wind_fast") X(achteruit,"") X(brander,"dragon_puff") X(bellen,"sleigh_bells") \
    X(boeg,"") X(romp_klap,"splash_small") X(zeil,"") X(bubbels,"bubbles") X(rotor_ver,"heli_rotor") X(voorbij,"whoosh") \
    X(bed_bos,"birds_forest") X(bed_weide,"") X(bed_berg,"snow_wind") X(bed_woestijn,"") X(bed_strand,"sea_waves") X(bed_haven,"") X(bed_stad,"city_hum") X(bed_nacht,"night_crickets") \
    X(bed_station,"crowd_murmur") X(bed_speeltuin,"") X(bed_grot,"") X(bed_kamer,"") X(bed_boerderij,"farm_ambience") X(bed_diep,"under_water") X(blad_wind,"") X(regen_dak,"") \
    X(specht,"") X(merel,"") X(koekoek,"") X(uil,"") X(vink,"") X(duif,"") X(kraai,"") X(leeuwerik,"") X(kikker,"") X(krekel,"") X(bij,"") X(meeuw,"seagull") X(roofvogel,"") \
    X(golf,"") X(tram,"") X(fietsbel,"") X(klok_ver,"church_bell") X(toeter_ver,"") X(hond_ver,"dog_bark") X(druppel,"") X(hoorn_ver,"") X(boei,"") X(vlag,"") X(tak,"") X(ritsel,"") \
    X(steentje,"") X(kraan,"") X(kinderen_ver,"") X(koe_ver,"cow_moo") X(schaap_ver,"sheep_baa") X(eend,"duck_quack") X(kat_ver,"cat_meow") X(vlieger,"") X(mast,"") X(beek,"") X(molen,"") X(kerk,"") \
    X(bed_top,"snow_wind") X(kloof,"") X(rivier,"") X(waterval,"waterfall") X(waterval_ver,"") X(bed_rots,"sea_waves") X(bed_oever,"") X(bed_avond,"") X(golf_rots,"") X(meeuw_klif,"seagull") \
    X(volcano_rumble,"") X(stoom,"") X(lava,"") \
    X(bed_vliegveld,"") X(bed_goud,"") X(bed_basis,"") X(bed_boor,"lift_hum") X(bed_oerwoud,"jungle_ambience") X(bed_palm,"jungle_ambience") X(bed_paddock,"crowd_murmur") X(bed_zwembad,"bed_speeltuin") X(bed_schip,"lift_hum") \
    X(bed_winkelstraat,"") X(bed_nieuwestad,"") X(bed_naald,"blad_wind") X(bed_cicade,"") X(regen_blad,"") X(regen_water,"") X(regen_doek,"") X(tik,"") X(koel,"") X(aquarium,"bubbles") \
    X(container,"metal_clank") X(staal_kreun,"") X(houtkraak,"gate_creak") X(uithangbord,"gate_creak") X(houweel,"") X(horse_whinny,"") X(raaf,"") X(schaats,"") X(hak,"") X(sleigh_bells,"") X(sneeuw_val,"snow_step") X(kip,"hen_cluck") X(maaier,"") \
    X(windgong,"") X(koebel,"") X(ontluchting,"") X(misthoorn,"foghorn") X(parrot,"") X(oervogel,"") X(dino_ver,"") X(dino_chirp,"") X(moer,"") X(race_ver,"f1_flyby") X(kart_ver,"") X(nachtegaal,"") X(winkelbel,"") \
    X(gans,"") X(zwaluw,"") X(roodborst,"") X(duiker,"") X(ijs_zing,"") \
    X(bed_kasteel,"") X(bed_kart,"") X(bed_tuin,"") X(bed_dorp,"") X(bed_jachthaven,"") X(bed_winterdorp,"") \
    X(bed_wad,"") X(bed_moeras,"") X(bed_kikkers,"night_crickets") X(bed_reuzen,"") X(bed_jungle_nacht,"jungle_ambience") X(bed_savanne,"") X(bed_pakijs,"") X(bed_bloesem,"") X(bed_heide,"") X(bed_toendra,"snow_wind") X(bed_atol,"") X(bed_rif,"under_water") \
    X(bed_onderijs,"under_water") X(bed_fluitrots,"") X(bed_kolonie,"") X(pinguin,"") X(papegaaiduiker,"") X(scholekster,"") X(wulp,"") X(gibbon,"") X(zeehond,"") X(parelhoen,"") X(canyonvogel,"") X(marmot,"") X(reus_kraak,"") X(ijs_dreun,"") \
    X(oerwoudvogel,"") X(kikker_groot,"") X(lava_tik,"") X(kokosnoot,"") X(modderbel,"") X(stap_ijs,"") X(stap_lava,"") X(bed_lavaveld,"") X(bed_sneeuw,"") X(bed_savanne_nacht,"night_crickets") \
    X(wagen_skate_rol,"road_roll") X(wagen_bad_bubbel,"bubbles") X(wagen_bed_rammel,"road_roll") X(wagen_slee_glij,"band_sneeuw") X(wagen_hover,"heli_rotor") X(wagen_tapijt_suis,"wind_fast") X(wagen_fiets_ketting,"") X(wagen_skeeler,"") X(wagen_maaidorser,"") X(wagen_pistenbully,"") X(wagen_zeil_wapper,"") X(wagen_bobslee,"") \
    X(wagen_zwaan_trap,"") X(wagen_peddel,"") X(wagen_viking_riem,"") X(wagen_surf_golf,"") X(wagen_zweef,"wind_fast") X(wagen_luchtschip,"") X(wagen_jetpack,"jet_engine") X(wagen_ufo_zoem,"") X(wagen_stampvoet,"landing_thud") X(wagen_skippy,"boing") X(spoor_puf,"") X(metal_clank,"") \
    X(bed_toendra_nacht,"bed_toendra") X(bed_sneeuw_nacht,"bed_sneeuw") X(bed_heide_nacht,"bed_heide") X(bed_reuzen_nacht,"bed_reuzen") X(bed_palm_nacht,"bed_palm") X(bed_lavaveld_nacht,"bed_lavaveld") X(bed_steppe,"bed_savanne") X(bed_steppe_nacht,"bed_steppe") X(nachtzwaluw,"") X(bed_stad_nacht,"bed_stad") X(bed_oude_nacht,"bed_stad_nacht") X(accordeon_ver,"")

enum Key : int {
#define X(Name,Instead) Name,
    GEHOOR_SOUNDS(X)
#undef X
    Keys
};
const char* NameOf(int key);
const char* InsteadOf(int key);

// The voices of the engines: motor_<name>.wav.
enum Voice : int { v12, v8, sport, zes, klein, kever, f1, vracht, trekker, cross, kart, boot, buiten, jetski, schip, prop, rotor, straal, elektrisch,
    twin, tweetakt, ster, drag, brommer, reus, sleep, acht, drone, Engines, Silent=-1 };
const char* EngineName(int voice);
Voice VoiceOf(const island::Model& ride);
bool Heard(const island::Model& ride);  // something of it is heard: an engine, or what rolls, glides, flaps or lands
struct Range { float idle,top; };
Range RangeOf(Voice voice);

// Where a place of the island of before 23 December 2026 lies now; so far away that nobody hears it when it is gone.
struct Point { double x,y; };
Point Moved(double x,double y);
int Lost();                             // for the test: how many places of the game (castle, farm, harbour, waterfall ...) the ears have somewhere else
extern const bool Archipelago;          // the world of 23 December, with its kinds of country

enum class Ground : uint8_t { Stone, Grass, Gravel, Wood, Snow, Sand, Metal, Mud, Leaves, Soft, Water, Ice, Lava, None };
Ground GroundAt(const island::Game& g,double x,double y,double z,double trees);

// What only the renderer knows, once a frame. All of it may stay as it is.
struct Scene
{
    double yaw=0.;                       // where he looks
    double shore=0., city=0.;            // 0..1: how close the water with birds and boats is, and the city
    double trees=0.;                     // 0..1: how thick the wood is here
    double gone=0.;                      // 0..1: up among the stars, where nothing sounds
    double inside=0.;                    // 0..1: he looks out of his own eyes, from the seat of his ride or of the train
    double eyes=0.;                      // 0..1: on foot through his own eyes: his own steps are nearer
    bool under=false;                    // the picture is under water
    bool menu=false;
    struct Passer { bool on=false; double away=1.e9, side=0., speed=0., closing=0.; Voice voice=klein; } car, plane;
    double music=.28;
};

class Ears
{
public:
    // Which recordings of the mixer belong to a key, and which engine to a voice. Set before the first Step.
    std::array<std::vector<int>,Keys> bank;
    std::array<int,Engines> engine;
    Kinds (*kinds)(double,double);       // which kind of country it is somewhere; nothing on an island without such a map
    int slot0=256;                       // the loops of the mixer from here on are mine
    klank::Mixer* mixer=nullptr;

    Ears();
    void Step(const island::Game& g,const Scene& s,double dt);
    void Shuffle(uint32_t by) { seed^=by*2654435761u; }      // another afternoon: other birds at other moments
    // One sound, never the same variation twice in a row.
    struct How { double rate=1., pan=0.; klank::Bus bus=klank::Bus::Near; double cut=20000., send=.12, delay=0., thump=0.; };
    void One(int key,double gain,const How& how);
    void One(int key,double gain) { One(key,gain,How()); }
    // Something at a place: softer, duller and later with the distance, and from its own side.
    void At(int key,double gain,double dx,double dy,double dz,double near,double rate=1.);
    bool Has(int key) const { return !bank[size_t(key)].empty(); }

    // For the tests and the tape. Tell: every loop that plays now with its loudness, and what called since the last time it was asked.
    std::string Tell(double least);
    std::array<uint16_t,Keys> told{};
    double reefy=0., icy=0.;                   // under water: how much reef, how much ice
    int steps=0, shifts=0, pops=0, calls=0;
    Ground feet=Ground::Stone;
    klank::Room room;
    klank::Rev rev;
    double shut=0., hall=0.;             // 0..1: how closed in he is, and how high the roof
    double cabin=0.;                     // 0..1: how much of the world the windows of his ride keep out
    double shell=0.;                     // 1: his ride has a roof
    bool cave=false;                     // under the ground, and not in a tunnel
    bool second=false;                   // two games on one pair of speakers: this one only lets him hear himself
    double brook=0., torrent=0.;         // 0..1: how close a river runs, and how steep it comes down
    Rondom rondom;                       // the land round him

private:
    void Feet(const island::Game& g,const Scene& s,double dt);
    void Motor(const island::Game& g,const Scene& s,double dt);
    void Wheels(const island::Game& g,const Scene& s,double dt);
    void Loose(const island::Game& g,const Scene& s,double dt);      // what a ride has beside its engine, or instead of it
    void Around(const island::Game& g,const Scene& s,double dt);
    void Walls(const island::Game& g,const Scene& s,double dt);
    void Traffic(const Scene& s,double dt);
    void Hold(int key,double gain,double rate=1.,double cut=20000.,double send=.08,double pan=0.,klank::Bus bus=klank::Bus::Near,bool wander=false);
    double Luck() { seed=seed*1664525u+1013904223u; return double(seed>>8)/16777216.; }
    double Some(double a,double b) { return a+(b-a)*Luck(); }

    struct Kept { float gain=0.f,rate=1.f,pan=0.f,cut=0.f,send=0.f; bool asked=false,on=false,wander=false; klank::Bus bus{}; float to=0.f,toRate=1.f,toPan=0.f,toCut=0.f; };      // what sounds, and what was asked this frame
    std::array<Kept,Keys> kept{};
    std::array<int,Keys> last{};
    uint32_t seed=9731u;
    // his feet
    double stride=0., fell=0., lastRise=0.; bool wasAir=false; double air=0.; int foot=0; double spat=0.;
    // what he drives
    int was=-1, own=-1; Voice voice=Silent; double alive=0., since=99., spool=0., gasWas=0., clunked=-9., cruise=0., waits=0., settle=0., turn=0., hiss=0., backing=0., sinkWas=0., rolled=0.; bool slams=true; int gearWas=1; double shiftWas=0., popAt=0., drops=0., heaveWas=0.;
    // the place
    std::array<double,288> next{};
    double clock=0., ring[16]={}, roof=99.; int ray=0;
    double brookAim=0., brookPan=0., torrentAim=0.; int struck=-1, strokes=0; double strokeAt=0.;
    double yaw=0.;
    // Something that calls now and then: is it time, and from where. `chance` 0..1.6, `aim` a direction or 99 for anywhere.
    void Now(int slot,int key,double every,double spread,double gain,double close,double away,double high,double chance,int times=1,double pause=0.,double aim=99.);
};
}
