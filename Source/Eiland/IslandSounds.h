#pragma once
#include "CoreMinimal.h"
#include "IslandGehoor.h"

// Recorded sounds from Art/Sounds. The names are the file names: mono, 16 bit, any rate.
// name_2.wav, name_3.wav ... beside name.wav are variations: they take turns by themselves.
// Everything goes to the mixer on the thread of the sound card (IslandKlank.h, IslandSpeaker.h).
#define ISLAND_SOUNDS(X) \
    X(engine_sport) X(engine_super) X(engine_truck) X(engine_small) X(engine_f1) X(heli_rotor) X(plane_prop) \
    X(jet_engine) X(boat_motor) X(tyre_skid) X(road_roll) X(wind_fast) X(rain_light) X(rain_heavy) X(wind_gusts) \
    X(sea_waves) X(birds_forest) X(night_crickets) X(city_hum) X(crowd_murmur) X(fire_crackle) X(water_hose) \
    X(siren_nl) X(thunder_1) X(thunder_2) X(thunder_3) X(crowd_cheer) X(kids_yay) X(applause_short) X(splash_big) \
    X(splash_small) X(whoosh) X(parachute_open) X(landing_thud) X(crash_boxes) X(pins_strike) X(ball_kick) \
    X(metal_clank) X(horn_car) X(horn_truck) X(horn_boat) X(horn_small) X(firework_launch) X(firework_burst_1) \
    X(firework_burst_2) X(firework_crackle) X(dog_bark) X(cat_meow) X(cow_moo) X(sheep_baa) X(seagull) \
    X(duck_quack) X(dolphin) X(radio_beep) X(chime_star) X(chime_win) X(ding) X(pop) X(boost_whoosh) \
    X(fanfare_hero) X(fair_crowd) X(harbour_bells) X(farm_ambience) X(jungle_ambience) X(waterfall) X(snow_wind) \
    X(volcano_rumble) X(church_bell) X(train_horn) X(rocket_roar) X(whale_song) X(magic_sparkle) \
    X(boom_near) X(boom_big) X(boom_far) X(boom_water) X(crunch_small) X(crunch_mid) X(crunch_big) X(crunch_roll) \
    X(glass_smash) X(skid_hit) X(debris_patter) X(wood_smash) X(post_clang) X(palm_fall) X(fire_burn) X(warn_beep) X(poof_new) \
    X(under_water) X(bubbles) X(swim_stroke) X(dive_in) X(surface_up) X(chest_open) X(coin_get) X(crowd_stadium) \
    X(f1_flyby) X(start_lamp) X(level_up) X(piano_note) X(drum_fill) \
    X(boing) X(door_slide) X(lift_hum) X(slide_water) \
    X(leaf_burst) X(crop_rustle) X(mud_splash) \
    X(sonar_ping) X(engine_v8) X(engine_motocross) X(engine_electric) \
    X(coaster_clack) X(coaster_roar) X(kids_scream) X(bumper_bonk) X(fair_bell) X(camera_flash) \
    X(dino_roar) X(dino_glad) X(dino_hiccup) X(dino_burp) X(dino_snort) X(dino_bellow) X(dino_song) X(dino_chirp) \
    X(dino_screech) X(dino_crunch) X(dino_peep) X(dino_step) X(egg_crack) X(gate_creak) \
    X(hen_cluck) X(horse_whinny) X(rooster_crow) X(straw_burst) \
    X(sleigh_bells) X(elephant) X(snow_step) X(hohoho) \
    X(stadium_roar) X(stadium_ooh) X(stadium_drum) \
    X(dragon_snore) X(dragon_puff) X(dragon_purr) \
    X(foghorn) X(ship_bell) X(parrot) X(drill_rig) \
    X(vuur_fluit) X(vuur_knal_1) X(vuur_knal_2) X(vuur_knal_klein) X(vuur_knal_ver) X(vuur_knetter) X(vuur_ritsel) X(vuur_fontein) \
    X(vuur_wiel) X(vuur_lont) X(publiek_oooh) \
    X(spoor_stoomfluit) X(spoor_puf) X(spoor_stoom_sis) X(spoor_bel) X(spoor_kolen) X(spoor_vuur) X(spoor_rijden) X(spoor_dadum) \
    X(spoor_zoef) X(spoor_optrek) X(spoor_diesel) X(spoor_hoorn) X(spoor_deur) X(spoor_conducteur) X(spoor_gong) X(spoor_wissel) \
    X(spoor_slagboom) X(spoor_koe) \
    X(plof) X(schraap) X(vuur_woesj) X(hydrauliek) X(schep) X(stort) X(ton) X(blok_hout) X(blok_klik) X(blok_groot) \
    X(deur_huis) X(deur_toe) X(koelkast) X(slurp) X(hap) X(sissen) X(bladzij) X(kleren) X(airhockey) X(minigolf) X(trampoline) X(sneeuwbal) \
    X(samen_erbij) X(samen_weg) X(samen_highfive) X(samen_roep) \
    X(zit_wisser) X(zit_klik) X(zit_radio_aan) X(zit_poppetje) \
    X(pinguin) X(papegaaiduiker) X(zeehond) X(gibbon) X(marmot) X(parelhoen) X(kikker_groot) X(ijs_dreun) X(reus_kraak) X(kokosnoot) X(lava_tik) X(modderbel) \
    X(samen_tel) X(samen_start) X(samen_tik) X(samen_giechel) X(samen_gevonden) X(samen_verkleed) X(samen_feest) \
    X(dier_paard_hinnik) X(dier_paard_snuif) X(dier_hoef_zand) X(dier_hoef_steen) X(dier_olifant) X(dier_olifant_brom) X(dier_olifant_spuit) \
    X(dier_beer) X(dier_lama) X(dier_lama_nee) X(dier_draak) X(dier_draak_vuur) X(dier_draak_spin) X(dier_vleugel) X(dier_renner) X(dier_schildpad) \
    X(dier_manta) X(dier_uil) X(dier_vos) X(dier_hert) X(dier_otter) X(dier_pinguin) X(dier_wei_dag) X(dier_wei_nacht) \
    X(wagen_motor) X(wagen_skate_rol) X(wagen_bad_bubbel) X(wagen_bed_rammel) X(wagen_sneeuwscooter) X(wagen_slee_glij) X(wagen_hover) \
    X(wagen_badeend_kwaak) X(wagen_stermotor) X(wagen_tapijt_suis) X(wagen_step_zoem) X(wagen_fiets_ketting) X(wagen_fiets_bel) X(wagen_skeeler) \
    X(wagen_dragster) X(wagen_tuktuk) X(wagen_busje) X(wagen_stoomtrein) X(wagen_stoomfluitje) X(wagen_roadtrain_hoorn) X(wagen_mijntruck) \
    X(wagen_maaidorser) X(wagen_popcorn) X(wagen_stampvoet) X(wagen_skippy) X(wagen_monowiel) X(wagen_zeil_wapper) X(wagen_bobslee) X(wagen_husky) \
    X(wagen_pistenbully) X(wagen_zwaan_trap) X(wagen_peddel) X(wagen_vleugelboot) X(wagen_moerasboot) X(wagen_sleepboot) X(wagen_viking_trommel) \
    X(wagen_viking_riem) X(wagen_surf_golf) X(wagen_zweef) X(wagen_drone) X(wagen_jetpack) X(wagen_luchtschip) X(wagen_ufo_zoem) X(wagen_ufo_straal) \
    X(lijn_pak) X(lijn_weg) X(lijn_teken) X(lijn_noot) X(lijn_looping) X(lijn_klik) X(lijn_klaar) X(lijn_paal) X(lijn_gum) X(lijn_wissel) X(lijn_verras) X(lijn_trein) X(lijn_mijn) X(lijn_kabel) X(lijn_regenboog) \
    X(dier_ooievaar) X(dier_zeehond) X(dier_spreeuwen) X(dier_ei) X(dier_zebra) X(dier_giraf) X(dier_leeuw) X(dier_stokstaart) X(dier_konijn) X(dier_krokodil) X(dier_aap) X(dier_eend) X(dier_rendier) X(dier_flamingo) X(dier_hap) X(dier_snuffel) \
    X(stadion_klap) X(stadion_trom) X(stadion_hoe) X(stadion_zang) X(stadion_schot) X(stadion_net) X(stadion_roep) X(stadion_hendel) X(stadion_licht) X(stadion_opkomst) X(stadion_kaarten) X(stadion_rollen) X(stadion_poortje) X(stadion_toeter) \
    X(stadion_band) X(stadion_band_b) X(stadion_band_c) X(stadion_band_d) X(stadion_band_e) X(stadion_band_f) X(stadion_band_g) X(stadion_band_h) X(stadion_d_bas) X(stadion_d_snaar) X(stadion_d_hihat) X(stadion_d_tom1) X(stadion_d_tom2) X(stadion_d_bekken) X(stadion_plet) X(stadion_schaats) X(stadion_slee) \
    X(dorp_alphoorn) X(dorp_gong) X(dorp_ijs) X(dorp_kruik) X(dorp_molen) X(dorp_plank) X(dorp_pudding) X(dorp_schelp) X(dorp_trommel) X(dorp_tulp) \
    X(brug_klok) X(brug_motor) X(brug_schipshoorn) X(brug_trol_snurk) X(brug_trol_wakker) X(brug_reus) X(brug_sneeuwpop) X(brug_ijs) X(brug_wind) X(brug_touw) X(brug_mand) X(brug_bol) X(brug_papegaai) X(brug_uil) X(brug_marmot) X(brug_mijnkar) X(brug_schalen) X(brug_parel) X(brug_scholekster) X(brug_zeehond) X(brug_havik) X(brug_toeter_tunnel) \
    X(zuid_kokos) X(zuid_kokos_plons) X(zuid_geiser_borrel) X(zuid_geiser_spuit) X(zuid_geiser_spuit2) X(zuid_vogels_op) X(zuid_stofhoos) X(zuid_duin) X(zuid_zand) X(zuid_modder) X(zuid_sis) X(zuid_liaan) X(zuid_blad) X(zuid_schelp) X(zuid_flits) X(zuid_krab) X(zuid_tumble) X(zuid_spuitgat_zuigt) X(zuid_spuitgat) \
    X(noord_ijs_krak) X(noord_ijs_val) X(noord_pegels) X(noord_rib) X(noord_schots) X(noord_steen_wiebel) X(noord_mol) X(noord_paddo) X(noord_blaadjes) X(noord_plof_sneeuw) X(noord_struik) X(noord_reus_kraak) X(noord_windgolf) X(noord_bever) X(noord_drup) X(noord_licht) \
    X(werf_kraan) X(werf_pak) X(werf_zet) X(werf_giraf) X(werf_piep) X(werf_scan) X(werf_scheepshoorn) X(werf_dolfijnhoorn) X(werf_eendjes) X(werf_koffer) X(werf_dingdong) X(werf_deurvlieg) X(werf_motoren) X(werf_touchdown) \
    X(boem_hap) X(boem_kauw) X(boem_boer) X(boem_hatsjie) X(boem_plop) X(boem_sirene) X(boem_tel) X(boem_giechel) X(boem_flat) X(boem_schoorsteen) X(boem_blokje) X(boem_verf) X(boem_klodder) \
    X(raket_druk) X(raket_start) X(raket_vuur) X(raket_trap) X(raket_landt) X(ruimte_stil) X(ruimte_adem) X(ruimte_vlies) X(maan_stap) X(maan_piep) \
    X(dier_toekan) X(dier_vleugelklap) X(wagen_brandbel) X(wagen_harmonica) X(haven_lier) X(haven_net) X(haven_krab) X(haven_octopus) X(haven_fietsbel) X(raket_ver) \
    X(dorp_bel) X(dorp_glas) X(dorp_jodel) X(dorp_kabel) X(dorp_slee) X(dorp_stamp) X(dorp_piano) X(dorp_zwengel) X(speeldoos) X(kussen) X(ballenbak) X(boeggolf) \
    X(straat_snaar) \
    X(spel_kegels) X(spel_kegel_tik) X(spel_reuskegel) X(spel_rol) X(spel_elastiek) X(spel_twang) X(spel_wip) X(spel_raak) X(spel_mis) X(spel_spuit) X(spel_touw) X(spel_modder) X(spel_emmer) X(spel_scheet) X(spel_hooi) \
    X(dorp_knor) X(dorp_melk) X(dorp_kip) X(dorp_wieken) X(zoef_brabbel) X(zoef_motor) X(zoef_joepie) X(haven_giraf) X(glas_tik) X(blik_tik) \
    X(dorp_steeldrum) X(dorp_kiep) X(dorp_kiepbel) X(dorp_pier) X(roei_trommel) X(roei_hup) X(sputter_brul) X(sputter_snuif) X(sputter_oef) X(boei_bel) \
    X(aarde_boer) X(aarde_hart) X(aarde_hart_wakker) X(aarde_val) X(dorp_asplank) X(dorp_bloemlach) X(dorp_fakkel) X(dorp_kist) \
    X(dorp_klokspel) X(dorp_lach) X(dorp_munten) X(dorp_rommel) X(dorp_schep) X(dorp_tandrad) X(dorp_tank) X(klein_auto) \
    X(klein_baan) X(klein_boot) X(klein_dauw) X(klein_groei) X(klein_hik) X(klein_hond) X(klein_klop) X(klein_krimp) \
    X(klein_lus) X(klein_paraplu) X(klein_piep) X(klein_pluis) X(klein_slak) X(klein_slok) X(klein_terug) X(klein_tik) \
    X(klein_trein) X(klein_zoem) X(reus_juich) X(reus_klap) X(reus_lach) X(reus_plons) X(reus_schip) X(reus_stap) \
    X(reus_til) X(ruimte_puf) X(schijn_aan) X(schijn_dans) X(schijn_glas) \
    X(aquarium) X(band_start) X(dorp_koepel) X(draak_giechel) X(kwal) X(rontgen) X(ruit_tik) X(schildpad_hallo) X(stempel) \
    X(tocht_bel) X(tocht_blub) X(tocht_fluit) X(tocht_gans) X(tocht_giechel) X(tocht_haa) X(tocht_hatsjoe) X(tocht_hup) \
    X(tocht_kar) X(tocht_kolk) X(tocht_kristal) X(tocht_lach) X(tocht_lont) X(tocht_meer) X(tocht_munt) X(tocht_otter) \
    X(tocht_peddel) X(tocht_piep) X(tocht_plof) X(tocht_plop) X(tocht_poort) X(tocht_rivier) X(tocht_rol) X(tocht_rolbal) \
    X(tocht_scherm) X(tocht_sneeuw) X(tocht_snurk) X(tocht_vogel) X(wonder_bel) X(wonder_bellen) X(wonder_blaas) X(wonder_blad) \
    X(wonder_boer) X(wonder_brabbel) X(wonder_fanfare) X(wonder_gak) X(wonder_glans) X(wonder_grom) X(wonder_hallo) \
    X(wonder_klop) X(wonder_knijp) X(wonder_koor) X(wonder_kuiken) X(wonder_kwaak) X(wonder_kwast) X(wonder_mee) X(wonder_oehoe) \
    X(wonder_piep) X(wonder_poef) X(wonder_poets) X(wonder_reuzenkwaak) X(wonder_schep) X(wonder_smak) X(wonder_ster) \
    X(wonder_val) X(zuid_knabbel) X(zuid_visjes) X(zwaai_brabbel) \
    X(giraf_kus) X(koor_boek) X(koor_brood) X(koor_doos) X(koor_pizza) X(koor_snoep) X(koor_sok) X(paddo) X(treintje_fluit) \
    X(treintje_rijdt) X(vogeltje) X(wind_dak) X(wind_knal) X(wind_tunnel) X(wind_wiel) X(zoef_bij) X(zoef_draak) X(zoef_haai) \
    X(zoef_ijs) X(zoef_robot) \
    X(blok_gras_weg) X(blok_aarde_weg) X(blok_steen_weg) X(blok_zand_weg) X(blok_sneeuw_weg) X(blok_hout_weg) X(blok_glas_weg) X(blok_kristal_weg) X(blok_blad_weg) X(blok_zacht_weg) X(blok_water_weg) \
    X(blok_gras_zet) X(blok_aarde_zet) X(blok_steen_zet) X(blok_zand_zet) X(blok_sneeuw_zet) X(blok_hout_zet) X(blok_glas_zet) X(blok_kristal_zet) X(blok_blad_zet) X(blok_zacht_zet) X(blok_water_zet) \
    X(blok_kist) X(blok_kan) X(blok_sis) X(blok_veer) X(blok_poort) X(blok_tik) \
    X(robot_vouw) X(robot_auto) X(robot_stap) X(robot_neer) X(robot_spring) X(robot_stomp) X(robot_nee) X(robot_hoi) X(robot_pak) X(robot_gooi) X(robot_dans) X(weg_leg) \
    X(blok_mens) X(bot_hoi) X(bot_ja) X(bot_nee) X(bot_klaar) X(bot_bloem) \
    X(blok_hoi) X(blok_ja) X(blok_knor) X(blok_tril) X(blok_boem) X(kar_rol) X(kar_bel) X(kar_stoot)

enum class ESound : uint16 {                          // more than 255 of them since round six
#define X(Name) Name,
    ISLAND_SOUNDS(X)
#undef X
    Count
};

struct FIslandSounds
{
    TArray<int16> Waves[int(ESound::Count)];             // the first of its variations; empty when there is no file
    bool bReady=false;
    int Loaded=0;
    TSharedPtr<klank::Mixer,ESPMode::ThreadSafe> Mixer;
    gehoor::Ears Ears;                                   // his steps, his engine, the place round him: IslandGehoor.h
    // Reads every sound it can find. A sound that is not there is not heard, or an older one stands in for it.
    void Load(const FString& Folder);
    void Shuffle(uint32 By) { Seed^=By*2654435761u; Ears.Shuffle(By); }     // not twice the same afternoon
    bool Has(ESound Which) const { return Waves[int(Which)].Num()>0; }
    // A loop plays for as long as something asks for it every frame: Flush() after all the asking, Quiet() right behind it. NOT at the start of
    // PlaySounds: UpdateWorld has asked by then, and everything it asked for was lost that way until 24 December.
    void Quiet();
    void Hold(ESound Which,double Gain,double Rate=1.);
    // bScreen: in a menu, where the game itself stands still. Only what is asked for now (the motor in the garage hall), the loops of the game stay as they are.
    void Flush(double Dt=0.,bool bScreen=false);
    // Something that goes on for a moment after it was last heard of: a scrape, a stream of sand.
    void Linger(ESound Which,double Gain,double Seconds,double Rate=1.);
    // A sound of its own when there is one, else what stood in for it before.
    ESound Or(ESound Own,ESound Else) const { return Has(Own)?Own:Else; }
    // Late: seconds on its way, for a bang far off.
    void Play(ESound Which,double Gain=1.,double Pan=0.,double Rate=1.,double Late=0.);
    // Something at a place, seen from his ears: later, softer and duller with the distance. `Near` is how close it is at full strength.
    void PlayAt(ESound Which,double Gain,const FVector& From,double Yaw,double Near=12.,double Rate=1.);
    // The buttons of the screens: they sound in a menu as well, where everything else is silent.
    void Click(ESound Which,double Gain=1.,double Rate=1.);
    // Two games beside each other on one PC, one pair of speakers: -1 the left half (everything, his own things a little to the left), 1 the right half
    // (only what belongs to his own figure and ride, softer, from the right; no world, no music, no guide), 0 alone. It may change while they play.
    void Half(int32 Which);
    int32 WhichHalf() const { return HalfNow; }
    bool bAboard=false;                                  // he sits in a train
    // What both must hear at the same moment (a count-down, a high five, a finale): only the left half lets it be heard.
    void Shared(ESound Which,double Gain=1.,double Pan=0.,double Rate=1.,double Late=0.) { if(HalfNow<=0) Play(Which,Gain,Pan,Rate,Late); }
    // What the world has asked for before PlaySounds begins: no loop of it louder than -21 LUFS by itself (the island lies at -18 to -25).
    void Temper();
    // Every loop asked for so far this frame, softer by K (up in space).
    void Hush(double K);
    // For the tape: every loop that plays now, and what was played since the last time it was asked.
    FString Tell(double Least);
    // Nobody reads our memory any more after this.
    void Close();
private:
    struct FAsk { double Aim=0., Rate=1., Told=0., ToldRate=1., Left=0., Stay=0., StayRate=1.; bool bOn=false, bScreen=false; };
    FAsk Asks[int(ESound::Count)];
    TArray<int> Bank[int(ESound::Count)];                // its variations in the mixer
    int Last[int(ESound::Count)]={};
    uint16 Told[int(ESound::Count)]={};
    TArray<TArray<int16>> Others;                        // the memory of everything else: variations, engines
    uint32 Seed=5077;
    int32 HalfNow=0;
    bool World(ESound Which) const;
    int Pick(int Which);
    // Somebody who asks for the same sound every frame gets it three times and then silence, until he has let go for a tenth of a second.
    bool Stutters(int Which,double Rate);
    struct FAgain { double At=-9., Rate=0.; int Often=0; } Again[int(ESound::Count)];
};
