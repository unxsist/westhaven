#include "IslandSounds.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
constexpr int MixLoops=0, EarLoops=1024;                 // which loops of the mixer are whose
static_assert(int(ESound::Count)<EarLoops && EarLoops+int(gehoor::Keys)<=klank::Slots);

// Sounds that belong to the world round him: walls, a tunnel and the water between them make them duller.
bool Outside(ESound Which)
{
    using S=ESound;
    switch(Which) {
    case S::thunder_1: case S::thunder_2: case S::thunder_3: case S::horn_truck: case S::horn_car: case S::horn_small: case S::train_horn: case S::church_bell: case S::seagull:
    case S::dog_bark: case S::cow_moo: case S::sheep_baa: case S::duck_quack: case S::rooster_crow: case S::firework_launch: case S::firework_burst_1: case S::firework_burst_2: case S::firework_crackle:
    case S::vuur_fluit: case S::vuur_knal_1: case S::vuur_knal_2: case S::vuur_knal_ver: case S::vuur_knetter: case S::vuur_ritsel: case S::boom_far: case S::f1_flyby: case S::foghorn:
    case S::rain_light: case S::rain_heavy: case S::wind_gusts: case S::sea_waves: case S::crowd_murmur: case S::crowd_stadium: case S::fair_crowd: case S::jungle_ambience: case S::waterfall:
    case S::spoor_stoomfluit: case S::spoor_hoorn: case S::spoor_bel: case S::spoor_puf: case S::spoor_diesel:
    case S::brug_schipshoorn: case S::brug_scholekster: case S::brug_havik: case S::werf_scheepshoorn: case S::werf_dolfijnhoorn: case S::werf_touchdown: case S::noord_ijs_val: case S::noord_windgolf:
    case S::noord_licht: case S::dorp_alphoorn: case S::boem_flat: case S::boem_schoorsteen: case S::boem_sirene: case S::raket_start: case S::raket_vuur: case S::raket_landt:
    case S::stadium_roar: case S::stadium_ooh: case S::stadium_drum: case S::stadion_klap: case S::stadion_trom: case S::stadion_hoe: case S::stadion_zang: return true;      // the stand through the walls of the dressing room
    default: return false;
    }
}
// What makes everything else hold its breath for a moment, and how much.
double Weight(ESound Which)
{
    using S=ESound;
    switch(Which) {
    case S::boom_big: return 1.; case S::boom_near: return .8; case S::boom_water: return .6; case S::crunch_big: return .5; case S::crunch_mid: return .25;
    case S::vuur_knal_1: case S::vuur_knal_2: return .4; case S::thunder_1: return .5; case S::raket_start: case S::boem_flat: return .45; case S::boem_schoorsteen: case S::noord_ijs_val: return .3; case S::thunder_2: case S::thunder_3: return .3; default: return 0.;
    }
}
// How much of it goes into the place he is in: a bang and a horn fill a street, a bell of the game hardly.
double Answers(ESound Which)
{
    using S=ESound;
    switch(Which) {
    case S::chime_star: case S::chime_win: case S::ding: case S::pop: case S::magic_sparkle: case S::level_up: case S::coin_get: case S::radio_beep: return .05;
    case S::horn_car: case S::horn_truck: case S::horn_small: case S::horn_boat: case S::boom_near: case S::boom_big: case S::crunch_mid: case S::crunch_big: case S::metal_clank: case S::church_bell:
    case S::ball_kick: case S::landing_thud: case S::brug_schipshoorn: case S::werf_scheepshoorn: case S::werf_pak: case S::werf_zet: case S::boem_hap: case S::boem_boer: return .38;
    case S::stadion_klap: case S::stadion_hoe: case S::stadion_trom: case S::stadion_toeter: case S::ruimte_adem: case S::noord_drup: return .3;
    default: return .16;
    }
}
}

void FIslandSounds::Load(const FString& Folder)
{
    static const TCHAR* Names[]={
#define X(Name) TEXT(#Name),
        ISLAND_SOUNDS(X)
#undef X
    };
    Mixer=MakeShared<klank::Mixer,ESPMode::ThreadSafe>(); Mixer->Half(HalfNow);
    Loaded=0;
    // Which files there are at all: asking for each possible variation would be a thousand times no.
    TSet<FString> There;
    { TArray<FString> Files; IFileManager::Get().FindFiles(Files,*(Folder/TEXT("*.wav")),true,false); for(FString& File:Files) There.Add(FPaths::GetBaseFilename(File)); }
    TArray<uint8> File; klank::Tune Tune;
    const auto Read=[&](const FString& Name) { return There.Contains(Name) && FFileHelper::LoadFileToArray(File,*(Folder/Name+TEXT(".wav")),FILEREAD_Silent) && klank::Read(File.GetData(),size_t(File.Num()),Tune) && Tune.channels==1; };
    TMap<FString,TArray<int>> Known;
    const auto Family=[&](const FString& Name,TArray<int16>* First) -> TArray<int>& {
        if(TArray<int>* Found=Known.Find(Name)) return *Found;
        TArray<int> Ids;
        for(int k=1;k<9;k++) {
            if(!Read(k==1?Name:FString::Printf(TEXT("%s_%d"),*Name,k))) { break; }
            TArray<int16>& Keep=k==1 && First?*First:Others.AddDefaulted_GetRef();
            Keep=TArray<int16>(Tune.data.data(),int32(Tune.data.size()));
            Ids.Add(Mixer->AddWave({Keep.GetData(),Keep.Num(),Tune.rate}));
        }
        return Known.Add(Name,MoveTemp(Ids));
    };
    for(int i=0;i<int(ESound::Count);i++) { Bank[i]=Family(Names[i],&Waves[i]); Loaded+=Bank[i].Num()>0; }
    int More=0;
    for(int k=0;k<gehoor::Keys;k++) {
        const TArray<int>* Ids=&Family(UTF8_TO_TCHAR(gehoor::NameOf(k)),nullptr);
        More+=Ids->Num()>0;
        if(!Ids->Num() && *gehoor::InsteadOf(k)) Ids=&Family(UTF8_TO_TCHAR(gehoor::InsteadOf(k)),nullptr);
        Ears.bank[size_t(k)].assign(Ids->GetData(),Ids->GetData()+Ids->Num());
    }
    int Engines=0;
    for(int v=0;v<gehoor::Engines;v++) {
        if(!Read(FString(TEXT("motor_"))+UTF8_TO_TCHAR(gehoor::EngineName(v))) || Tune.layers.empty()) {
            // No voice of its own yet: the one recording there was, as if made in the middle of its range.
            static constexpr ESound Before[]={ESound::engine_super,ESound::engine_v8,ESound::engine_sport,ESound::engine_sport,ESound::engine_sport,ESound::engine_small,ESound::engine_f1,ESound::engine_truck,ESound::engine_truck,
                ESound::engine_motocross,ESound::engine_small,ESound::boat_motor,ESound::boat_motor,ESound::boat_motor,ESound::boat_motor,ESound::plane_prop,ESound::heli_rotor,ESound::jet_engine,ESound::engine_electric,
                ESound::engine_motocross,ESound::engine_motocross,ESound::plane_prop,ESound::engine_v8,ESound::engine_small,ESound::engine_truck,ESound::boat_motor,ESound::engine_super,ESound::heli_rotor};
            static_assert(sizeof(Before)/sizeof(Before[0])==gehoor::Engines);
            const int Id=Bank[int(Before[v])].Num()?Bank[int(Before[v])][0]:-1;
            if(Id<0) continue;
            const gehoor::Range Range=gehoor::RangeOf(gehoor::Voice(v)); const klank::Wave& Old=Mixer->WaveAt(Id);
            klank::Layer Only; Only.rpm=FMath::Sqrt(Range.idle*Range.top); Only.cycles=FMath::Max(1.f,FMath::RoundToFloat(Only.rpm/120.f*float(Old.frames)/Old.rate)); Only.frames=Old.frames;
            Only.rpm=Only.cycles*120.f*Old.rate/float(Old.frames);
            klank::Engine One; One.wave=Old; One.pull.push_back(Only); Ears.engine[size_t(v)]=Mixer->AddEngine(MoveTemp(One));
            continue;
        }
        TArray<int16>& Keep=Others.AddDefaulted_GetRef();
        Keep=TArray<int16>(Tune.data.data(),int32(Tune.data.size()));
        klank::Engine Engine; Engine.wave={Keep.GetData(),Keep.Num(),Tune.rate};
        for(const klank::Layer& Layer:Tune.layers) (Layer.pull?Engine.pull:Engine.coast).push_back(Layer);
        Ears.engine[size_t(v)]=Mixer->AddEngine(MoveTemp(Engine)); Engines++;
    }
    Mixer->SetPops(Ears.bank[size_t(gehoor::plof)]);
    Ears.mixer=Mixer.Get(); Ears.slot0=EarLoops;
    bReady=Loaded>=100;
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SOUNDS %d of %d from %s, %d of %d for his ears, %d of %d engines, %d recordings in all"),Loaded,int(ESound::Count),*Folder,More,int(gehoor::Keys),Engines,int(gehoor::Engines),int(Mixer->WaveCount()));
}

int FIslandSounds::Pick(int Which)
{
    const TArray<int>& All=Bank[Which]; ++Told[Which];
    if(All.Num()<2) return All.Num()?All[0]:-1;
    Seed=Seed*1664525u+1013904223u;
    int At=int((Seed>>9)%uint32(All.Num()));
    if(At==Last[Which]) At=(At+1)%All.Num();
    Last[Which]=At;
    return All[At];
}

bool FIslandSounds::Stutters(int Which,double Rate)
{
    FAgain& A=Again[Which]; const double Now=FPlatformTime::Seconds();
    A.Often=Now-A.At<.09 && FMath::Abs(Rate-A.Rate)<.005?A.Often+1:0; A.At=Now; A.Rate=Rate;
    if(A.Often<4) return false;
    ++Told[Which]; return true;                       // it still counts in the log, so that the one who asks is found
}

FString FIslandSounds::Tell(double Least)
{
    static const TCHAR* Names[]={
#define X(Name) TEXT(#Name),
        ISLAND_SOUNDS(X)
#undef X
    };
    FString Out;
    for(int i=0;i<int(ESound::Count);i++) if(Asks[i].bOn && Asks[i].Told>=Least) Out+=FString::Printf(TEXT(" %s %.2f"),Names[i],Asks[i].Told);
    for(int i=0;i<int(ESound::Count);i++) if(Told[i]) { Out+=FString::Printf(TEXT(" %s x%d"),Names[i],int(Told[i])); Told[i]=0; }
    return Out+TEXT(" | ears")+UTF8_TO_TCHAR(Ears.Tell(Least).c_str());
}

void FIslandSounds::Quiet()
{
    for(FAsk& Ask:Asks) { Ask.Aim=Ask.Left>0.?Ask.Stay:0.; if(Ask.Left>0.) Ask.Rate=Ask.StayRate; }
}

void FIslandSounds::Linger(ESound Which,double Gain,double Seconds,double Rate)
{
    FAsk& Ask=Asks[int(Which)];
    Ask.Stay=Ask.Left>0.?FMath::Max(Ask.Stay*.9,Gain):Gain; Ask.StayRate=Rate; Ask.Left=FMath::Max(Ask.Left,Seconds);
}

void FIslandSounds::Hold(ESound Which,double Gain,double Rate)
{
    FAsk& Ask=Asks[int(Which)];
    const double Loud=FMath::Clamp(Gain,0.,2.);
    if(Loud<Ask.Aim) return;                                  // two who ask for the same loop in one picture: the loudest has its way, also in pitch
    Ask.Aim=Loud; Ask.Rate=FMath::Clamp(Rate,.3,3.5);
}

void FIslandSounds::Temper()
{
    // Measured per file (klank/tmp/plafond.py). These gains were chosen in the time that nobody could hear them; what is not in this list is soft enough at 0.7.
    using S=ESound;
    static constexpr struct { S Which; float Most; } Loudest[]={
        {S::crunch_roll,.40f},{S::water_hose,.40f},{S::slide_water,.45f},{S::sea_waves,.46f},{S::crowd_murmur,.46f},{S::crowd_stadium,.24f},{S::engine_f1,.47f},{S::engine_small,.49f},
        {S::snow_wind,.49f},{S::waterfall,.49f},{S::engine_truck,.50f},{S::wind_fast,.50f},{S::siren_nl,.51f},{S::jet_engine,.52f},{S::fair_crowd,.52f},{S::under_water,.53f},
        {S::boost_whoosh,.53f},{S::bubbles,.53f},{S::coaster_clack,.54f},{S::sleigh_bells,.55f},{S::dragon_purr,.56f},{S::coaster_roar,.57f},{S::engine_v8,.58f},{S::plane_prop,.61f},
        {S::road_roll,.63f},{S::wind_gusts,.65f},{S::boat_motor,.67f},{S::engine_electric,.67f},{S::fire_burn,.70f},
        {S::zoef_motor,.65f},{S::werf_motoren,.65f},{S::stadion_slee,.61f},{S::stadion_band_c,.65f}};
    for(const auto& One:Loudest) { FAsk& Ask=Asks[int(One.Which)]; Ask.Aim=FMath::Min(Ask.Aim,double(One.Most)); }
    // Only what was on the tape of build 10 and was judged there may be heard from the world. All other loops the world asks for stay silent, as they always were,
    // until a tape has them; PlaySounds itself still plays them. Not in the list though it was on the tape: tocht_rivier, for the ears already make that river.
    static constexpr S Judged[]={
        S::aarde_val, S::boat_motor, S::boost_whoosh, S::crowd_murmur, S::crowd_stadium, S::dier_wei_dag, S::dragon_purr, S::engine_f1, S::engine_truck,
        S::engine_v8, S::fire_burn, S::fire_crackle, S::klein_auto, S::klein_baan, S::klein_trein, S::lift_hum, S::lijn_teken, S::raket_druk, S::road_roll,
        S::siren_nl, S::sleigh_bells, S::slide_water, S::speeldoos, S::tocht_meer, S::tocht_rolbal, S::volcano_rumble, S::water_hose, S::waterfall, S::werf_motoren,
        S::wind_fast, S::wind_tunnel, S::wonder_fanfare, S::zoef_motor };
    static const TArray<bool> May=[] { TArray<bool> Out; Out.Init(false,int(S::Count)); for(const S One:Judged) Out[int(One)]=true; return Out; }();
    static const bool bAll=FParse::Param(FCommandLine::Get(),TEXT("IslandAlleLussen"));             // only for the tape that has to judge the others
    if(!bAll) for(int i=0;i<int(S::Count);i++) if(!May[i]) Asks[i].Aim=Asks[i].Left>0.?Asks[i].Stay:0.;     // what lingers was always heard
}

void FIslandSounds::Hush(double K)
{
    for(FAsk& Ask:Asks) Ask.Aim*=FMath::Clamp(K,0.,1.);
}

void FIslandSounds::Flush(double Dt,bool bScreen)
{
    if(!Mixer.IsValid()) return;
    if(!bScreen) for(FAsk& Ask:Asks) Ask.Left=FMath::Max(0.,Ask.Left-Dt);
    for(int i=0;i<int(ESound::Count);i++) {
        FAsk& Ask=Asks[i];
        const bool bNow=Ask.Aim>.0015 && Bank[i].Num()>0;
        if(!bNow && (!Ask.bOn || (bScreen && !Ask.bScreen))) continue;
        if(bNow && Ask.bOn && Ask.bScreen==bScreen && FMath::Abs(Ask.Aim-Ask.Told)<.003+.02*Ask.Told && FMath::Abs(Ask.Rate-Ask.ToldRate)<.004) continue;
        const ESound Which=ESound(i);
        // A full queue: the same order goes out again next frame.
        if(Mixer->Loop(MixLoops+i,bNow?Bank[i][0]:-1,bNow?float(Ask.Aim):0.f,float(Ask.Rate),0.f,bScreen?klank::Bus::Screen:World(Which)?klank::Bus::World:klank::Bus::Near,20000.f,bScreen?0.f:float(.5*Answers(Which)))) {
            Ask.bOn=bNow; Ask.bScreen=bScreen; Ask.Told=Ask.Aim; Ask.ToldRate=Ask.Rate;
        }
    }
}

void FIslandSounds::Play(ESound Which,double Gain,double Pan,double Rate,double Late)
{
    if(!Bank[int(Which)].Num() || Gain<=.004 || Stutters(int(Which),Rate)) return;
    Mixer->Shot(Pick(int(Which)),float(Gain),float(FMath::Clamp(Rate,.3,3.)),float(FMath::Clamp(Pan,-1.,1.)),World(Which)?klank::Bus::World:klank::Bus::Near,20000.f,
        float(Answers(Which)),float(FMath::Clamp(Late,0.,3.)),float(Weight(Which)*FMath::Min(1.,Gain*1.4)));
}

void FIslandSounds::PlayAt(ESound Which,double Gain,const FVector& From,double Yaw,double Near,double Rate)
{
    if(!Bank[int(Which)].Num() || Gain<=.004 || Stutters(int(Which),Rate)) return;
    const double Far=From.Size(), Loud=Gain/(1.+FMath::Square(Far/FMath::Max(1.,Near)));
    const double Side=(From.Y*FMath::Cos(Yaw)-From.X*FMath::Sin(Yaw))/FMath::Max(3.,Far);
    Mixer->Shot(Pick(int(Which)),float(Loud),float(FMath::Clamp(Rate,.3,3.)),float(.85*Side),klank::Bus::World,float(FMath::Clamp(17000./(1.+Far/80.),600.,17000.)),
        float(FMath::Min(.9,Answers(Which)+Far/300.)),float(FMath::Min(3.,Far/340.)),float(Weight(Which)*FMath::Min(1.,Loud*1.4)));
}

// Does it belong to the world? On the right half of two only his own horn sounds, and a train only when he sits in it.
bool FIslandSounds::World(ESound Which) const
{
    using S=ESound;
    if(HalfNow<=0) return Outside(Which);
    switch(Which) {
    case S::horn_truck: case S::horn_car: case S::horn_small: return false;
    case S::train_horn: case S::spoor_stoomfluit: case S::spoor_hoorn: case S::spoor_bel: case S::spoor_puf: case S::spoor_diesel:
    case S::spoor_rijden: case S::spoor_zoef: case S::spoor_dadum: case S::spoor_optrek: case S::spoor_stoom_sis: return !bAboard;
    default: return Outside(Which);
    }
}
void FIslandSounds::Half(int32 Which)
{
    HalfNow=FMath::Clamp(Which,-1,1); Ears.second=HalfNow>0;
    if(Mixer.IsValid()) Mixer->Half(HalfNow);
}
void FIslandSounds::Click(ESound Which,double Gain,double Rate)
{
    if(!Bank[int(Which)].Num()) return;
    Mixer->Shot(Pick(int(Which)),float(Gain),float(FMath::Clamp(Rate,.3,3.)),0.f,klank::Bus::Screen,20000.f,0.f);
}

void FIslandSounds::Close()
{
    if(Mixer.IsValid()) Mixer->Close();
}
