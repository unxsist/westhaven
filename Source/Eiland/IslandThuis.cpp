// His own house while he plays in it: keys that sound on the way to the front door and make the fountain dance, the train round his
// room, a photograph for every place he has been and a star on the ceiling for every star he found, cakes he bakes with one button,
// the case of books that opens for who pulls the red one, and his cinema. The rules are in IslandThuisRules.cpp.
#include "IslandGame.h"
#include "IslandThuis.h"
#include "IslandAlbum.h"
#include "IslandInside.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Crc.h"

using namespace island;
double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace IslandOwn
{
const FLinearColor Rainbow[Thuis::Keys]={{.81f,.05f,.03f},{.92f,.22f,.01f},{1.f,.62f,.03f},{.09f,.48f,.06f},{.01f,.39f,.36f},{.03f,.21f,.67f},{.15f,.09f,.58f},{.69f,.09f,.35f}};
// Views over the island for his cinema: where the camera starts, how it drifts, and what it looks at.
struct FView { double X,Y,Z,DX,DY,DZ,TX,TY,TZ,Wide; };
constexpr wijk::Stek Kerk=wijk::Place("oud/kerk"), Water=wijk::Place("nieuw/Waterplein"), Kaap=wijk::Place("nieuw/Kaapplein");
const FView Views[]={
    {-404.,96.,16.,26.,20.,3.,-402.,330.,6.,58.},                                    // the pier and the arch
    {at::dinoeiland.X(-940.),at::dinoeiland.Y(2785.),40.,-30.,60.,-8.,at::dinoeiland.X(-960.),at::dinoeiland.Y(3225.),25.,50.},      // the island of the dinosaurs
    {LinerX-190.,LinerY-210.,36.,20.,90.,-8.,LinerX,LinerY+10.,24.,58.},             // the ship
    {CastleX-110.,CastleY-150.,58.,40.,-20.,-16.,CastleX,CastleY,14.,54.},           // the castle in the bay
    {TrackStartX-16.,TrackStartY-10.,3.4,4.,40.,1.,TrackStartX+2.,TrackStartY+70.,1.,48.},
    {Kerk.x+190.,Kerk.y-230.,Kerk.z+75.,-70.,30.,-12.,Kerk.x,Kerk.y,Kerk.z+6.,58.},  // the old city on its hill
    {WinterX-70.,WinterY-60.,WinterHigh+34.,40.,-10.,-10.,WinterX,WinterY,WinterHigh+4.,56.},
    {Kaap.x+230.,Kaap.y+170.,Kaap.z+80.,-60.,-60.,-20.,Water.x,Water.y,Water.z+10.,58.},                                            // the new city from the sea
    {RocketX-170.,RocketY-150.,52.,30.,50.,-10.,RocketX,RocketY,30.,52.},            // the rocket on its pad
    {HomeX-92.,HomeY-52.,HomeZ+34.,10.,60.,-6.,HomeX-14.,HomeY,HomeZ+3.,52.},        // his own house from the air
};
FVector Arc(const FVector& A,const FVector& B,double K,double High) { return FMath::Lerp(A,B,K)+FVector(0.,0.,High*4.*K*(1.-K)); }
}

// Everything here that a friend can do as well. His game tells which, and nothing else is listened to.
static const TCHAR* const ThuisNooks[]={TEXT("golf"),TEXT("toneel"),TEXT("lekker"),TEXT("speel"),TEXT("drijf"),TEXT("kussen"),TEXT("slaap"),TEXT("pannenkoek"),TEXT("reis"),TEXT("klimmuur"),TEXT("surfen"),TEXT("schaken"),TEXT("sportveld"),TEXT("feestknop"),TEXT("entree"),TEXT("raketlamp"),TEXT("aquarium"),TEXT("treintje"),TEXT("bakken"),TEXT("boekdeur"),TEXT("popcorn"),TEXT("bioscoop"),TEXT("wc"),TEXT("hondenbak"),TEXT("scheepshoorn"),TEXT("stuurwiel"),TEXT("machine"),TEXT("airhockey"),TEXT("bliep"),TEXT("tafelvoetbal"),TEXT("drumstel"),TEXT("koelkast"),TEXT("album"),TEXT("hockey")};
uint32 AIslandPilot::HomeNook(const FName& Id) { return FCrc::StrCrc32(*Id.ToString().ToLower()); }
FName AIslandPilot::HomeNook(uint32 Number) { for(const TCHAR* Each:ThuisNooks) if(HomeNook(FName(Each))==Number) return FName(Each); return NAME_None; }

bool AIslandPilot::ThuisNook(const FName& Id,const Spot3& Where)
{
    if(!Thuiswerk) return false;
    bool bMine=false;
    for(const TCHAR* Each:ThuisNooks) bMine|=Id==FName(Each);
    if(!bMine) return false;
    const FVector At(Where.x,Where.y,Where.z);
    if(Id==FName(TEXT("scheepshoorn")) && Game.time<=HomeLife.NextHorn) return true;
    if(HomeTold.Num()<16) HomeTold.Add({Id,uint32(Game.time*1000.),At});
    ThuisDo(Id,At,Where.yaw,-1);
    return Id!=FName(TEXT("scheepshoorn"));                                          // the horn itself is in IslandHome.cpp
}

void AIslandPilot::HomeTouched(int Who,const FTouch& What)
{
    if(!Thuiswerk || Who<0 || !FMath::IsFinite(What.At.X+What.At.Y+What.At.Z)) return;
    if(What.Nook==FName(TEXT("hockey"))) {
        Hockey& H=Game.hockey;
        const int Kind=int(What.Seed&15u), Side=int(What.Seed>>4&1u);
        if(Kind==4) { for(int i=0;i<2;i++) H.Goes(i); return; }
        if(Side==H.mine) return;
        if(H.side[Side].who!=Hockey::Who::Far) { if(Kind!=1) return; H.Arrives(Side); }
        if(Kind==1) H.Moves(Side,What.A,What.B); else if(Kind==2) H.Struck(Side,What.A,What.B,What.C,What.D); else if(Kind==3) H.Scored(1-Side);
        return;
    }
    if(What.Nook==FName(TEXT("lekker"))) { LekkerHeard(Who,What); return; }
    if(What.Nook==FName(TEXT("speel"))) { SpeelHeard(Who,What); return; }
    if(What.Nook==FName(TEXT("drijf"))) { DrijfHeard(Who,What); return; }
    if(What.Nook==FName(TEXT("kussen"))) { KussenHeard(Who,What); return; }
    if(What.Nook==FName(TEXT("slaap"))) { SlaapHeard(Who,What); return; }
    if(What.Nook==FName(TEXT("pannenkoek"))) { PanHeard(Who,What); return; }
    if(What.Nook==FName(TEXT("toneel"))) { ToneelHeard(Who,What); return; }
    if(What.Nook==FName(TEXT("golf"))) {
        Golf::Ball Ball; Ball.course=int(What.Seed&15u); Ball.hole=int(What.Seed>>4&15u); Ball.x=What.At.X; Ball.y=What.At.Y; Ball.vx=What.A; Ball.vy=What.B;
        Game.golf.Heard(Who,Ball);
        return;
    }
    if(What.Nook==FName(TEXT("reis"))) {
        // Where the ship is now, from whoever steers her. Only the other hand on the wheel is worth more than mine.
        if(Game.helming && (Game.helmAt>1.5 || bCaptain)) return;
        bCaptain=false;
        Game.voyage.Hear({int(What.Seed&15u),What.At.X,What.At.Y,What.At.Z,FMath::Clamp(double(What.A),-1.,1.),FMath::Clamp((What.Seed>>4)*.001,0.,1.),FMath::Clamp(double(What.B),0.,4000.)},.08);
        return;
    }
    // Only at a place that exists, and only when he can see or hear it.
    for(const Spot3& N:Game.spots) if(What.Nook==FName(N.id) && FMath::Square(N.x-What.At.X)+FMath::Square(N.y-What.At.Y)<1. && FMath::Abs(N.z-What.At.Z)<1.) {
        const FVector At(N.x,N.y,N.z);
        if(FVector::Dist(At,Camera->GetComponentLocation()*.01)<(What.Nook==FName(TEXT("scheepshoorn"))?700.:120.)) ThuisDo(What.Nook,At,N.yaw,Who);
        return;
    }
}

void AIslandPilot::ThuisDo(const FName& Id,const FVector& At,double Yaw,int Who)
{
    FThuis& T=*Thuiswerk;
    const auto Is=[&](const TCHAR* Name) { return Id==FName(Name); };
    // What a friend does sounds from where it is.
    const double Soft=Who<0?1.:FMath::Clamp(1.15-FVector::Dist(At,Camera->GetComponentLocation()*.01)/34.,0.,1.);
    const auto Hear=[&](ESound Which,double Gain,double Rate=1.) { if(Soft>0.) Sounds.Play(Which,Gain*Soft,0.,Rate); };
    if(DekDo(Id,At,Yaw,Who)) return;
    if(Is(TEXT("raketlamp"))) {
        // The lamps on, dark with the stars of the ceiling, a party.
        T.Lamplight=(T.Lamplight+1)%3; T.LampSince=0.; T.Beat=0; T.NextBeat2=0.;
        Hear(ESound::pop,.4,T.Lamplight==1?.6:1.2); if(T.Lamplight==1) Hear(ESound::magic_sparkle,.55,.8); else if(T.Lamplight==2) Hear(ESound::rocket_roar,.12,2.2);
        return;
    }
    if(Is(TEXT("aquarium"))) { FeedBol(At,Soft); return; }
    if(Is(TEXT("treintje"))) { Huis.Toot(); T.LastToot=Game.time; Hear(ESound::train_horn,.42,2.05); Hear(ESound::ding,.4,1.7); }
    else if(Is(TEXT("bakken"))) {
        if(Huis.Bake()) { Hear(ESound::pop,.6,.8); T.LastSecond=-1.; T.NextFlour=0.; }
        else Hear(ESound::ding,.25,2.);
    }
    else if(Is(TEXT("boekdeur"))) {
        if(!Huis.Open()) {
            Hear(ESound::metal_clank,.35,.7); Hear(ESound::volcano_rumble,.3,1.6); Hear(ESound::magic_sparkle,.6);
            if(Who<0) Wreck.Jolt=FMath::Max(Wreck.Jolt,.06);
            const FVector Book=T.Base+FVector(-8.75,-6.95,5.+1.55);
            for(int i=0;i<26;i++) Effects.Emit(Book,FVector(Effects.Random.FRandRange(-1.2f,1.2f),Effects.Random.FRandRange(.2f,1.6f),Effects.Random.FRandRange(-.2f,1.8f)),{.3f,.75f,1.f,1.f},EIslandMask::Core,1.3,.035,.0,1.2);
        }
        Huis.Pull();
    }
    else if(Is(TEXT("wc"))) {
        T.Pot=At+FVector(.72*FMath::Cos(Yaw),.72*FMath::Sin(Yaw),.42);
        if(T.Flush<=0.) { T.Flush=2.6; Hear(ESound::splash_big,.32,.8); Hear(ESound::bubbles,.6,.62); Hear(ESound::boing,.22,.8); }
    }
    else if(Is(TEXT("hondenbak"))) { if(T.Meal<=0.) { T.Meal=5.2; Hear(ESound::debris_patter,.4,1.5); if(Who<0) Game.pet.Whistle(Game); } }
    // The bridge of the ship: IslandHome.cpp blows the horn, this lets the whole ship answer. The wheel spins, and the water boils beside her bow.
    else if(Is(TEXT("scheepshoorn"))) {
        T.Blast=0.; T.NextPaper=0.; if(bVaart) T.Answer=2.4;
        if(Who<0) AlbumAsk(TEXT("schip"),-1,-1,1.4);
        if(Who>=0) { const double Far=FMath::Clamp(1.1-FVector::Dist(At,Camera->GetComponentLocation()*.01)/650.,.15,1.); Sounds.Play(ESound::horn_boat,Far,0.,.5); Sounds.Play(ESound::horn_boat,.9*Far,0.,.63); }
    }
    else if(Is(TEXT("stuurwiel"))) { T.Way=-T.Way; T.Spin=T.Way*11.; HomeLife.Helm=6.; Hear(ESound::harbour_bells,.5); Hear(ESound::whoosh,.4,.7); if(Who<0) Voice.Say(TEXT("schip_draai"),12.,1.); }
    else if(Is(TEXT("machine"))) { T.Power=9.; T.NextHiss=0.; Hear(ESound::metal_clank,.6,.75); Hear(ESound::harbour_bells,.35,1.25); Hear(ESound::boost_whoosh,.4,.6); }
    else if(Is(TEXT("popcorn"))) { T.Popping=1.5; T.NextPop=0.; if(Who<0) T.bPopcorn=true; }
    else if(Is(TEXT("album"))) Hear(ESound::leaf_burst,.3,1.4);
    else if(Is(TEXT("airhockey"))) { if(Who<0) { T.BliepGlad=2.; Hear(ESound::boost_whoosh,.22,1.8); Hear(ESound::chime_win,.35,1.2); } }
    else if(Is(TEXT("bliep"))) { T.BliepJig=2.6; T.BliepGlad=3.; T.BliepWave=2.6; Hear(ESound::radio_beep,.5,1.3); Hear(ESound::magic_sparkle,.35,1.4); }
    else if(Is(TEXT("tafelvoetbal"))) { if(T.Kick<=0.) { T.Kick=2.4; T.KickTurn=0; T.KickWas=-1; Hear(ESound::ball_kick,.4,1.8); } }
    else if(Is(TEXT("drumstel"))) { T.Drum=0.; Hear(ESound::drum_fill,.8,Effects.Random.FRandRange(.94f,1.08f)); if(Who<0) Cast2.Cheer=1.6; }
    else if(Is(TEXT("koelkast"))) {
        T.Fridge=3.6; T.Snack++;
        Hear(ESound::door_slide,.3,1.6); if(Who<0) Voice.Say(TEXT("huis_mjam"),20.,1.);
    }
    // The film starts for everybody in the hall; sitting down goes by itself (Game::Reign).
    else if(Is(TEXT("bioscoop"))) { if(T.Film<0.) { T.Film=0.; T.Scene=-1; Hear(ESound::fanfare_hero,.4); } }
}

void AIslandPilot::AnimateThuis(double Dt)
{
    if(!Thuiswerk) return;
    { FDekView Aan1(*this); AnimateLiner(Dt); AnimateDek(Dt); AnimateToneel(Dt); AnimateSpeel(Dt); AnimateKoor(Dt); AnimateDrijf(Dt,true); }
    AnimateBallen(Dt); AnimateGolf(Dt); AnimatePrijs(Dt);
    AnimateKoffer(Dt); AnimateKwal(Dt); AnimateBak(Dt); AnimateWereld(Dt);                              // on the quay: it stays where it is
    FZeeView Zee(*this);                          // the house stays where it is, also when he is at sea
    AnimateDrijf(Dt,false); AnimatePadden(Dt); AnimateMeet(Dt);
    FThuis& T=*Thuiswerk;
    const Pose& P=Game.Player();
    const double Now=Game.time;
    const FVector Me=FVector(P.x,P.y,P.z)-T.Base, Eye=Camera->GetComponentLocation()*.01-T.Base;
    const bool Walking=Game.active==Foot && Game.riding<0;
    const double Speed0=FMath::Abs(P.speed);
    // ---- Something soft under his feet: higher and higher.
    Game.bounceMates=0;
    if(Walking && Game.bouncesInRow>0) for(const FOther& Mate:HomeOthers) if(FVector::Dist2D(Mate.At,FVector(P.x,P.y,P.z))<3.4 && FMath::Abs(Mate.At.Z-P.z)<8.) ++Game.bounceMates;
    if(Game.bounced!=T.Bounced) {
        const int Kind=Game.bouncedOn; const double Hard=Game.bouncedHard; const FVector At(P.x,P.y,P.z);
        if(Dt>0.) {
            if(Kind==0) { Sounds.Play(Klank(TEXT("trampoline"),ESound::boing),FMath::Clamp(.12+Hard*.035,.1,.55),0.,FMath::Clamp(1.32-Hard*.045,.7,1.25)); if(Hard>9.) Sounds.Play(ESound::whoosh,.22,0.,1.25); }
            else if(Kind!=5) { Sounds.Play(ESound::pop,FMath::Clamp(.05+Hard*.02,.05,.22),0.,Kind==1?.55:.72); Sounds.Play(ESound::boing,FMath::Clamp(.04+Hard*.02,.05,.2),0.,Kind==3?1.5:.95); }
            // Feathers out of the pillows, dust stars from the trampoline.
            auto& Luck=Effects.Random;
            const int Much=Kind==5?0:Kind==0?(Hard>9.?10:4):Hard>6.5?8:3;
            for(int i=0;i<Much;i++) { const double A=Luck.FRand()*2.*PI; const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                Effects.Emit(At+Out*.35+FVector(0.,0.,.08),Out*Luck.FRandRange(.5f,1.8f)+FVector(0.,0.,Luck.FRandRange(.5f,2.4f)),Kind==0?FLinearColor(1.f,.86f,.3f,.9f):FLinearColor(1.f,.98f,.94f,.9f),Kind==0?EIslandMask::Halo:EIslandMask::Core,Kind==0?.6:1.7,Kind==0?.10:.055,0.,Kind==0?3.:.55,Luck.FRandRange(-3.f,3.f)); }
            if(Kind==0 && Game.bouncesInRow==6) { Sounds.Play(ESound::kids_yay,.45); AlbumAsk(TEXT("trampoline"),-1,-1,.35); }
        }
        T.Bounced=Game.bounced;
    }
    if(!bTest || Now>1.) if(const int Fresh=Huis.Visit(Game); Fresh>=0 && Now>4.) AlbumAsk(TEXT("plek"),-1,Fresh,1.2);
    { FDekView Aan1(*this,Zee.bOn); AnimateAlbum(Dt); }
    // For the pictures: been= so many photographs, stars= on the ceiling, cakes= baked.
    const int Shown=bTest?int(IslandTune(TEXT("stars"),0.)):0;
    if(bTest) { if(const int Hang=int(IslandTune(TEXT("been"),0.))) Huis.been=(1u<<FMath::Clamp(Hang,0,TripCount))-1u; if(const int Baked=int(IslandTune(TEXT("cakes"),0.)); Baked>Huis.cakes) Huis.cakes=Baked; }
    const bool Near=Eye.X>-130. && Eye.X<150. && FMath::Abs(Eye.Y)<100. && Eye.Z<70.;
    if(Near!=T.bShown || Dt==0.) {
        T.bShown=Near;
        for(auto* Key:T.Keys) if(Key) Key->SetVisibility(Near);
        for(auto* Plate:T.Hink.Plates) if(Plate) Plate->SetVisibility(Near);
        for(auto* Car:T.Train) if(Car) Car->SetVisibility(Near);
        for(auto* Part:{T.Grips[0],T.Grips[1],T.Grips[2],T.Bowl,T.Whisk,T.Door,T.Cloth[0],T.Cloth[1],T.Canvas,T.Cold[0],T.Cold[1]}) if(Part) Part->SetVisibility(Near);
        ShowTafel(Near);
        for(auto* Part:T.Stands) if(Part) Part->SetVisibility(Near);
        if(T.Stars) T.Stars->SetVisibility(Near);
        if(!Near) {
            for(auto* Part:{T.Tin,T.Dough,T.Bag}) if(Part) Part->SetVisibility(false);
            for(auto* Part:T.Cakes) if(Part) Part->SetVisibility(false);
            for(auto* Part:T.Photos) if(Part) Part->SetVisibility(false);
            T.Hung=0; T.KeyGlow->SetVisibility(false); T.Fire->SetVisibility(false); T.Film=-1.;
        }
    }
    if(!Near) return;
    // ---- The zip line: a grip rides above whoever hangs on it, and goes back by itself.
    for(int i=0;i<int(Game.chutes.size());i++) if(!FCStringAnsi::Strcmp(Game.chutes[size_t(i)].id,"kabelbaan")) {
        const auto& Line=Game.chutes[size_t(i)].line; const FVector A(Line.front().x,Line.front().y,Line.front().z), B(Line.back().x,Line.back().y,Line.back().z);
        const bool bHe=Game.riding==i;
        if(bHe!=T.bZips) { T.bZips=bHe; if(Dt>0.) { if(bHe) { Sounds.Play(ESound::metal_clank,.35,0.,1.3); Sounds.Play(ESound::kids_yay,.6,0.,1.1); } else Sounds.Play(ESound::whoosh,.4,0.,1.2); } }
        FVector Hangs[3]; int n=0; if(bHe) Hangs[n++]=FVector(P.x,P.y,P.z);
        for(const FOther& Mate:HomeOthers) if(n<3) if(const double K=(Mate.At.X-A.X)/(B.X-A.X); K>.01 && K<.99 && FMath::Abs(Mate.At.Y-FMath::Lerp(A.Y,B.Y,K))<.7 && Mate.At.Z>FMath::Lerp(A.Z,B.Z,K)-1.6 && Mate.At.Z<A.Z+1.) Hangs[n++]=Mate.At;
        for(int k=0;k<3;k++) if(T.Grips[k]) {
            const FVector Now0=T.Grips[k]->GetRelativeLocation()*.01, Home=A+FVector(.55,0.,2.03); FVector To=k<n?Hangs[k]+FVector(0.,0.,2.05):Home;
            if(k>=n) { To=FMath::VInterpConstantTo(Now0,Home,float(Dt),26.f); const double K=FMath::Clamp((To.X-A.X)/(B.X-A.X),0.,1.); To.Z=FMath::Lerp(A.Z,B.Z,K)-1.6*K*(1.-K)+2.03; if(Dt==0.) To=Home; }
            if(!To.Equals(Now0,.0005)) T.Grips[k]->SetRelativeLocation(To*100.);
        }
        if(bHe && Dt>0. && (Now>T.Whirr || T.Whirr>Now+1.)) { T.Whirr=Now+.13; Sounds.Play(ESound::coaster_clack,.10,0.,1.1+.06*FMath::Abs(P.speed)); }
    }
    Huis.Door(Game,Dt);
    AnimateTafel(Dt,Eye); AnimateBol(Dt,Eye);

    AnimateHinkel(Dt);
    // ---- The keys: his feet and those of his dog. Every note throws water of that colour out of the fountain.
    const auto StepOn=[&](const FVector& At,int& Was,double Loud) {
        const int Key=Thuis::Key(At.X,At.Y,At.Z);
        if(Key==Was) return;
        Was=Key;
        if(Key<0) return;
        Sounds.Play(ESound::piano_note,Loud,0.,Thuis::Note(Key));
        T.Lit[Key]=.42; T.Glow=1.;
        const FLinearColor Tint=IslandOwn::Rainbow[Key];
        T.KeyGlow->SetLightColor(FLinearColor(Tint.R*.7f+.3f,Tint.G*.7f+.3f,Tint.B*.7f+.3f));
        T.KeyGlow->SetRelativeLocation((T.Base+FVector(Thuis::KeyX+(Key+.5)*Thuis::KeyWide,0.,.7))*100.);
        const FLinearColor Wet(FMath::Lerp(Tint.R,1.f,.35f),FMath::Lerp(Tint.G,1.f,.35f),FMath::Lerp(Tint.B,1.f,.35f),.9f);
        for(int i=0;i<34;i++) {
            const double A=i*2.39996,Out=.25+.95*Effects.Random.FRand(),Up=5.6+Key*.45+1.4*Effects.Random.FRand();
            Effects.Emit(T.Base+FVector(-35.,0.,3.1),FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,Up),Wet,EIslandMask::Drop,1.7,.085,.05,8.6);
        }
        Sounds.Play(ESound::splash_small,.12,-.3,1.5);
    };
    if(Walking && !Game.airborne) StepOn(Me,T.Under,.7); else T.Under=-1;
    T.OtherUnder.SetNum(FMath::Max(T.OtherUnder.Num(),HomeOthers.Num()),EAllowShrinking::No);
    for(int i=0;i<T.OtherUnder.Num();i++) { if(i<HomeOthers.Num() && HomeOthers[i].bFoot) StepOn(HomeOthers[i].At-T.Base,T.OtherUnder[i],.55); else T.OtherUnder[i]=-1; }
    if(Game.pet.Visible()) { const Pose D=Game.pet.World(Game); StepOn(FVector(D.x,D.y,D.z)-T.Base,T.DogUnder,.32); }
    for(int i=0;i<T.Keys.Num();i++) if(auto* Key=T.Keys[i]) {
        const double Was=T.Lit[i];
        T.Lit[i]=FMath::Max(0.,Was-Dt);
        const bool On=T.Lit[i]>0.;
        if(On!=(Was>0.) || Was==.42) {
            Key->SetMaterial(0,On?T.Bright.Get():T.Dull.Get());
            FVector At=Key->GetRelativeLocation(); At.Z=(T.Base.Z-(On?.012:0.))*100.; Key->SetRelativeLocation(At);
        }
    }
    const double GlowWas=T.Glow;
    T.Glow=FMath::Max(0.,T.Glow-Dt*1.9);
    if(T.Glow>0. || GlowWas>0.) { T.KeyGlow->SetVisibility(T.Glow>0.); T.KeyGlow->SetIntensity(float(14.*T.Glow)); }

    // ---- His room.
    const bool Above=Me.Z>4., Room=Above && Me.X>1.3 && Me.X<15. && Me.Y>7. && Me.Y<23.;
    if(Room && !T.bInRoom && Now-T.LastToot>45.) { T.LastToot=Now; Sounds.Play(ESound::train_horn,.2,0.,2.05); }
    T.bInRoom=Room;
    if(T.Rocket) {
        T.LampSince+=Dt;
        const FVector Lamp(2.1,16.25,6.3);
        if(T.Lamplight && FVector::Dist(Eye,Lamp)>40.) T.Lamplight=0;
        if(T.Lamplight==2 && T.LampSince>19.) { T.Lamplight=0; Sounds.Play(ESound::kids_yay,.4); }
        T.Rocket->SetVisibility(T.Lamplight>0);
        if(T.Lamplight==1) { T.Rocket->SetLightColor(FLinearColor(1.f,.52f,.2f)); T.Rocket->SetRelativeLocation((T.Base+Lamp+FVector(.4,0.,0.))*100.); T.Rocket->SetIntensity(float(5.+.6*FMath::Sin(Now*1.3))); }
        else if(T.Lamplight==2) {
            // Coloured light runs through the room on the beat, and he dances.
            static const int Tune[16]={0,4,7,12,9,7,4,7, 5,9,12,16,14,12,7,4};
            const double Turn=T.LampSince*2.1;
            T.Rocket->SetLightColor(IslandOwn::Rainbow[(T.Beat/2)%Thuis::Keys]);
            T.Rocket->SetRelativeLocation((T.Base+FVector(7.6+3.4*FMath::Cos(Turn),15.4+3.6*FMath::Sin(Turn*1.3),7.4))*100.);
            T.Rocket->SetIntensity(float(46.+46.*FMath::Exp(-6.*FMath::Fmod(T.LampSince,.46))));
            if(Dt>0. && T.LampSince>=T.NextBeat2) {
                const double Soft=Room?1.:FMath::Clamp(1.2-FVector::Dist(Eye,Lamp)/26.,0.,1.);
                T.NextBeat2=T.LampSince+.23;
                Sounds.Play(ESound::piano_note,.42*Soft,T.Beat%2?.25:-.25,FMath::Pow(2.,Tune[T.Beat%16]/12.));
                if(T.Beat%2==0) Sounds.Play(ESound::stadium_drum,.22*Soft,0.,T.Beat%4?1.5:1.);
                if(T.Beat%16==15) Sounds.Play(ESound::drum_fill,.3*Soft);
                for(int i=0;i<5;i++) Effects.Emit(T.Base+FVector(Effects.Random.FRandRange(4.f,13.f),Effects.Random.FRandRange(10.f,20.f),Effects.Random.FRandRange(6.f,8.4f)),FVector(0.,0.,-.25),IslandOwn::Rainbow[(T.Beat+i*3)%Thuis::Keys],EIslandMask::Halo,.9,.16,0.,.0);
                ++T.Beat;
            }
            if(Room && Walking && Speed0<.4) Cast2.Dance=FMath::Max(Cast2.Dance,.4);
        }
    }
    const bool Seen=Eye.Z>3. && Eye.Y>-4. && Eye.X>-6.;
    KleinTrein(); Huis.Roll(Dt,Seen);
    if(Huis.pace>.02 || Dt==0.) {
        static const double Behind[]={0.,.475,.88,1.285};
        for(int i=0;i<4;i++) if(T.Train[i]) {
            double X,Y,Yaw; Thuis::Rail(Huis.train-Behind[i],X,Y,Yaw);
            T.Train[i]->SetRelativeLocationAndRotation((T.Base+FVector(X,Y,Thuis::RailZ+.0012*FMath::Sin(Huis.train*66.+i*2.)))*100.,FRotator(0.,FMath::RadiansToDegrees(Yaw),.5*FMath::Sin(Huis.train*9.+i*1.7)));
        }
        if(Room && Now>T.NextPuff) {
            T.NextPuff=Now+.17/FMath::Max(.3,Huis.pace);
            double X,Y,Yaw; Thuis::Rail(Huis.train,X,Y,Yaw);
            Effects.Emit(T.Base+FVector(X+.12*FMath::Cos(Yaw),Y+.12*FMath::Sin(Yaw),Thuis::RailZ+.25),FVector(Effects.Random.FRandRange(-.04f,.04f),Effects.Random.FRandRange(-.04f,.04f),.16),{.96f,.97f,1.f,.55f},EIslandMask::Smoke,1.3,.028,.075,-.05,.6);
        }
    }
    if(T.NextPuff>Now+2.) T.NextPuff=0.;
    // Photographs he earned since he was last here come up one after the other, with a flash.
    if(Eye.Z>2.) for(int i=0;i<T.Photos.Num();i++) if((Huis.been>>i&1u) && !(T.Hung>>i&1u) && T.Photos[i]) {
        const bool Quiet=!Room || T.Hung==0u;
        if(!Quiet && Now<T.NextPhoto) break;
        T.Hung|=1u<<i; T.Photos[i]->SetVisibility(true);
        if(!Quiet) {
            T.NextPhoto=Now+.45; Sounds.Play(ESound::camera_flash,.45);
            const FVector At=T.Photos[i]->GetRelativeLocation()*.01;
            for(int k=0;k<8;k++) Effects.Emit(At+FVector(Effects.Random.FRandRange(-.3f,.3f),.06,Effects.Random.FRandRange(-.2f,.2f)),FVector(0.,.3,.1),{1.f,.9f,.6f,1.f},EIslandMask::Core,.8,.03,0.,0.);
        }
        if(!Quiet) break;
    }
    if(T.NextPhoto>Now+2.) T.NextPhoto=0.;
    // And so do the stars on the ceiling: as many as he has found.
    if(const int Found=FMath::Min(FMath::Max(Game.stars,Shown),T.StarAt.Num()); T.Stars && T.StarsUp!=Found && Eye.Z>2.) {
        if(Found<T.StarsUp) { T.Stars->ClearInstances(); T.StarsUp=0; }
        if(!Room) while(T.StarsUp<Found) T.Stars->AddInstance(T.StarAt[T.StarsUp++]);
        else if(Now>T.NextStar || T.NextStar>Now+1.) {
            T.NextStar=Now+.14; T.Stars->AddInstance(T.StarAt[T.StarsUp]);
            Sounds.Play(ESound::ding,.18,0.,1.2+.6*(T.StarsUp%12)/12.);
            Effects.Emit(T.StarAt[T.StarsUp].GetLocation()*.01-FVector(0.,0.,.1),FVector::ZeroVector,{1.f,.85f,.3f,1.f},EIslandMask::Core,.6,.12,.2,0.);
            T.StarsUp++;
        }
    }

    // ---- Water that whirls round and down, with a strip of paper on it.
    if(T.Flush>0.) {
        T.Flush-=Dt;
        for(int i=0;i<3 && T.Flush>.5;i++) {
            const double A=Now*11.+i*2.1, Out=.12*FMath::Clamp(T.Flush/2.6,.2,1.);
            Effects.Emit(T.Pot+FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,.02),FVector(-FMath::Sin(A)*.9,FMath::Cos(A)*.9,Effects.Random.FRandRange(.5f,1.5f)),{.80f,.95f,1.f,.9f},EIslandMask::Drop,.55,.028,.02,6.);
        }
        if(Effects.Random.FRand()<Dt*14.) Effects.Emit(T.Pot+FVector(0.,0.,.1),FVector(Effects.Random.FRandRange(-.8f,.8f),Effects.Random.FRandRange(-.8f,.8f),Effects.Random.FRandRange(1.4f,2.8f)),{1.f,1.f,1.f,1.f},EIslandMask::Paper,2.2,.07,0.,1.5,Effects.Random.FRandRange(-5.f,5.f));
    }
    // ---- Food for his dog: it rattles into the bowl, the dog comes running, crunches it up and is glad.
    if(T.Meal>0.) {
        const double Was=T.Meal; T.Meal-=Dt;
        const FVector Bowl=T.Base+FVector(1.95,12.15,5.12);
        if(T.Meal>4.2) for(int i=0;i<2;i++) Effects.Emit(Bowl+FVector(Effects.Random.FRandRange(-.05f,.05f),Effects.Random.FRandRange(-.05f,.05f),.75),FVector(0.,0.,-.8),{.42f,.22f,.09f,1.f},EIslandMask::Core,.34,.017,0.,7.);
        if(T.Meal<3.2 && FMath::FloorToInt(T.Meal/.34)!=FMath::FloorToInt(Was/.34)) Sounds.Play(ESound::crunch_small,.13,-.2,1.5+.4*Effects.Random.FRand());
        if(T.Meal<=0. && Game.pet.Visible()) { Game.pet.hearts++; Sounds.Play(ESound::dog_bark,.4,0.,1.15); }
    }

    // ---- The oven.
    const FVector Oven(3.45,-15.62,.93);
    const double B=Huis.baking;
    const bool Cooks=B>=0., Kitchen=Eye.X>-16. && Eye.X<30. && Eye.Y<4.;
    const auto Every=[&](double Step) { const bool Hit=Cooks && FMath::FloorToInt(B/Step)!=FMath::FloorToInt(T.LastSecond/Step); return Hit; };
    if(Cooks) {
        if(B<Thuis::Mixed && Every(.28)) {
            Sounds.Play(ESound::leaf_burst,.16,0.,1.5+.3*Effects.Random.FRand());
            for(int i=0;i<7;i++) Effects.Emit(T.Base+Oven+FVector(-.86,-.12,.20),FVector(Effects.Random.FRandRange(-.5f,.5f),Effects.Random.FRandRange(-.5f,.5f),Effects.Random.FRandRange(.5f,1.3f)),i%3?FLinearColor(1.f,.98f,.92f,.7f):IslandOwn::Rainbow[(i+Huis.recipe*2)%8],i%3?EIslandMask::Smoke:EIslandMask::Paper,.9,i%3?.05:.03,.08,1.6);
        }
        if(T.LastSecond<Thuis::Mixed && B>=Thuis::Mixed) Sounds.Play(ESound::whoosh,.4,0.,1.5);
        if(T.LastSecond<Thuis::Shut && B>=Thuis::Shut) Sounds.Play(ESound::door_slide,.35,0.,1.7);
        if(B>Thuis::Shut && B<Thuis::Rings && Every(.5)) Sounds.Play(ESound::ding,.10,0.,FMath::Fmod(B,1.)<.5?2.6:2.2);        // tick, tock
        if(T.LastSecond<Thuis::Rings && B>=Thuis::Rings) { Sounds.Play(ESound::ding,.8,0.,1.15); Sounds.Play(ESound::fair_bell,.35,0.,1.3); Sounds.Play(ESound::whoosh,.4,0.,1.2); }
    }
    T.LastSecond=B;
    if(Huis.Bakes(Dt)) {
        Sounds.Play(ESound::chime_win,.5); Sounds.Play(ESound::kids_yay,.45); Lore.Confetti=FMath::Max(Lore.Confetti,1.);
        Voice.Say(TEXT("huis_mjam"),20.,1.);
        const FVector At=T.Base+FVector(1.95+Huis.Stand()*.82,-14.93,1.25);
        for(int i=0;i<30;i++) Effects.Emit(At,FVector(Effects.Random.FRandRange(-1.2f,1.2f),Effects.Random.FRandRange(-1.2f,1.2f),Effects.Random.FRandRange(.6f,2.4f)),IslandOwn::Rainbow[i%8],i%2?EIslandMask::Paper:EIslandMask::Core,1.4,.035,0.,2.6,Effects.Random.FRandRange(-4.f,4.f));
        Game.pet.Whistle(Game);                                                     // somebody smells cake
    }
    if(Kitchen || Dt==0.) {
        const bool Tinned=Cooks && B>Thuis::Mixed-.2 && B<Thuis::Rings+.15;
        const double Fly=FMath::SmoothStep(Thuis::Mixed,Thuis::Shut-.15,B), Rise=FMath::SmoothStep(Thuis::Shut,Thuis::Rings-.3,B);
        if(T.Whisk) {
            const double Turn=Cooks && B<Thuis::Mixed?B*14.:0., Dip=Cooks && B<Thuis::Mixed?1.:0.;
            T.Whisk->SetRelativeLocationAndRotation((T.Base+Oven+FVector(-.86+.05*FMath::Cos(Turn)*Dip,-.12+.05*FMath::Sin(Turn)*Dip,.085))*100.,FRotator(Dip?6.*FMath::Sin(Turn):24.,Dip?FMath::RadiansToDegrees(Turn*2.):0.,Dip?6.*FMath::Cos(Turn):0.));
        }
        const FVector From=Oven+FVector(-.40,-.12,.0), In=Oven+FVector(0.,-.02,.175), Mid=IslandOwn::Arc(From+FVector(0.,-.42*FMath::Min(1.,Fly*3.),0.),In,Fly,.28);
        for(auto* Part:{T.Tin,T.Dough}) if(Part) { Part->SetVisibility(Tinned); if(Tinned) Part->SetRelativeLocation((T.Base+Mid+FVector(0.,0.,Part==T.Dough?.012:0.))*100.); }
        if(T.Dough && Tinned) { const double Wobble=1.+.05*FMath::Sin(B*17.)*Rise*(1.-Rise)*4.; T.Dough->SetRelativeScale3D(FVector(1./FMath::Sqrt(Wobble),1./FMath::Sqrt(Wobble),(.35+1.75*Rise)*Wobble)); }
        // Its door: open for the tin, shut while it bakes, and wide open for the cake.
        const double Wants=!Cooks?0.:B<Thuis::Mixed-.3?0.:B<Thuis::Shut-.05?1.:B<Thuis::Rings?0.:B<Thuis::Over-.5?1.:0.;
        T.OvenOpen=Dt==0.?Wants:FMath::FInterpConstantTo(T.OvenOpen,Wants,Dt,4.6);
        const double Rattle=Cooks && B>Thuis::Shut+.3 && B<Thuis::Rings?1.6*FMath::Sin(B*41.)*FMath::Square(FMath::Sin(B*2.6)):0.;
        if(T.Door) T.Door->SetRelativeRotation(FRotator(-86.*FMath::SmoothStep(0.,1.,T.OvenOpen)-FMath::Abs(Rattle),-90.,0.));
        const double Heat=Cooks?FMath::Clamp(B/1.5,0.,1.)*(.8+.2*FMath::Sin(B*9.)+.1*FMath::Sin(B*23.)):0.;
        T.Fire->SetVisibility(Heat>0.); T.Fire->SetIntensity(float(9.*Heat));
        // The cakes: the last five stand on their stands, the newest comes flying out of the oven.
        for(int i=0;i<T.Cakes.Num();i++) if(auto* Cake=T.Cakes[i]) {
            const FVector Rest(1.95+i*.82,-14.93,.93+.128);
            const bool Coming=Cooks && i==Huis.recipe && B>=Thuis::Rings && B<Thuis::Lands;
            const bool There=Coming || (i<Huis.cakes && !(Cooks && i==Huis.recipe && B<Thuis::Rings));
            Cake->SetVisibility(There);
            if(!There) continue;
            const double K=Coming?FMath::SmoothStep(Thuis::Rings+.1,Thuis::Lands,B):1.;
            const FVector Way=IslandOwn::Arc(Oven+FVector(0.,-.30*FMath::Min(1.,K*4.),.2),Rest,K,.75);
            const double Since=Cooks && i==(Huis.cakes-1)%Thuis::Recipes && B>=Thuis::Lands?B-Thuis::Lands:9.;
            const double Squash=1.+.22*FMath::Exp(-Since*6.)*FMath::Cos(Since*22.);
            Cake->SetRelativeLocationAndRotation((T.Base+(Coming?Way:Rest))*100.,FRotator(0.,i*37.+360.*K,0.));
            Cake->SetRelativeScale3D(FVector(FMath::Lerp(.35,1.,FMath::Min(1.,K*1.6))/FMath::Sqrt(Squash),FMath::Lerp(.35,1.,FMath::Min(1.,K*1.6))/FMath::Sqrt(Squash),FMath::Lerp(.35,1.,FMath::Min(1.,K*1.6))*Squash));
        }
    }

    // ---- Popcorn: it jumps out of the kettle for a moment, and a bag goes with him to his chair.
    const FVector Cart(8.75,-8.35,5.);
    if(T.Popping>0.) {
        T.Popping-=Dt;
        if(Now>T.NextPop || T.NextPop>Now+1.) {
            T.NextPop=Now+.055;
            Sounds.Play(ESound::pop,.16+.2*Effects.Random.FRand(),0.,1.3+.9*Effects.Random.FRand());
            for(int i=0;i<3;i++) Effects.Emit(T.Base+Cart+FVector(Effects.Random.FRandRange(-.2f,.2f),-.05,1.55),FVector(Effects.Random.FRandRange(-1.1f,1.1f),Effects.Random.FRandRange(-1.5f,.2f),Effects.Random.FRandRange(1.f,2.9f)),{1.f,.93f,.72f,1.f},EIslandMask::Foam,1.5,.035,0.,6.,Effects.Random.FRandRange(-6.f,6.f));
        }
    }

    // ---- The cinema: he sits down, the curtains go, the lamps go down, and the island plays on the screen.
    const bool Cinezaal=Above && Me.X>2.4 && Me.X<10.4 && Me.Y>-21. && Me.Y<-7.5, Sits=Cinezaal && Game.throne>.2;
    if(T.Film>=0.) { T.Film+=Dt; if(!Cinezaal || (T.Film>1.6 && !Sits)) { T.Film=-1.; if(Cinezaal) Sounds.Play(ESound::door_slide,.3,0.,.6); } }
    const double Wide=T.Film>.5?1.:0.;
    T.Apart=Dt==0.?Wide:FMath::FInterpConstantTo(T.Apart,Wide,Dt,.42);
    T.Dim=FMath::FInterpTo(T.Dim,T.Film>=0.?.08:1.,Dt,1.6);
    const bool Looks=Eye.Z>3. && Eye.X>2. && Eye.X<11. && Eye.Y<-7.;
    if(Looks || Dt==0.) {
        const double E=FMath::SmoothStep(0.,1.,T.Apart);
        for(int i=0;i<2;i++) if(T.Cloth[i]) T.Cloth[i]->SetRelativeScale3D(FVector(FMath::Lerp(1.,.13,E),1.+.9*E,1.));
        if(FHome* Mine=Homes.FindByPredicate([&](const FHome& One) { return One.Plan && !FCStringAnsi::Strcmp(One.Plan->id,"house"); }))
            for(int i:T.Bulbs) { auto& L=Mine->Lamps[i]; if(L.Lit>0.) L.Light->SetIntensity(float(L.Power*L.Lit*T.Dim)); }
    }
    if(T.Bag) {
        T.Bag->SetVisibility(T.bPopcorn && Above);
        if(T.bPopcorn) T.Bag->SetRelativeLocation((T.Base+(Sits || T.Film>=0.?FVector(6.42-.41,-15.6-.24,5.+.955):Cart+FVector(-.3,-.30,.97)))*100.);
        if(Sits && T.bPopcorn && T.Film>3. && FMath::FloorToInt(T.Film/2.3)!=FMath::FloorToInt((T.Film-Dt)/2.3)) {
            Sounds.Play(ESound::straw_burst,.08,0.,2.2);
            for(int i=0;i<3;i++) Effects.Emit(T.Base+FVector(6.42-.41,-15.84,6.16),FVector(.45+.1*i,.1,1.7),{1.f,.93f,.72f,1.f},EIslandMask::Foam,.5,.02,0.,7.);
        }
        if(!Above) T.bPopcorn=false;
    }
    if(T.Film<0. || !T.Picture) return;
    if(!T.Lens) {
        auto* Film=NewObject<UTextureRenderTarget2D>(this);
        Film->RenderTargetFormat=RTF_RGBA8_SRGB; Film->ClearColor=FLinearColor::Black;
        Film->InitAutoFormat(1138,480); Film->UpdateResourceImmediate(true);
        auto* Filmer=NewObject<USceneCaptureComponent2D>(this);
        Filmer->bCaptureEveryFrame=false; Filmer->bCaptureOnMovement=false; Filmer->bAlwaysPersistRenderingState=true;
        Filmer->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR; Filmer->TextureTarget=Film; Filmer->LODDistanceFactor=1.4f;
        Filmer->ShowFlags.SetLumenGlobalIllumination(false); Filmer->ShowFlags.SetLumenReflections(false);
        Filmer->ShowFlags.SetMotionBlur(false); Filmer->ShowFlags.SetVolumetricFog(false); Filmer->ShowFlags.SetDepthOfField(false);
        Filmer->RegisterComponent();
        T.Lens=Filmer; T.Picture->SetTextureParameterValue(TEXT("Picture"),Film);
    }
    constexpr double Long=7.5; constexpr int Count=UE_ARRAY_COUNT(IslandOwn::Views);
    const int Scene=int(T.Film/Long);
    if(Scene!=T.Scene) { T.Scene=Scene; T.NextShot=0.; if(Scene) Sounds.Play(ESound::whoosh,.18,0.,1.6); }
    if(Now<T.NextShot && T.NextShot<Now+1.) return;
    T.NextShot=Now+1./24.;
    // The film of today: what he did himself, between the views of the island. It begins with it.
    const bool bToday=!(Scene&1) && TodayFilm(Scene/2,FMath::Fmod(T.Film,Long),Long);
    T.Picture->SetTextureParameterValue(TEXT("Picture"),bToday?T.Reel.Get():T.Lens->TextureTarget.Get());
    if(bToday) return;
    const auto& V=IslandOwn::Views[((Album && Album->All.Num()?Scene/2:Scene)+Huis.cakes)%Count];
    const double K=FMath::Fmod(T.Film,Long)/Long;
    const FVector From(V.X+V.DX*K,V.Y+V.DY*K,V.Z+V.DZ*K), To(V.TX,V.TY,V.TZ);
    T.Lens->PostProcessSettings=Camera->PostProcessSettings; T.Lens->PostProcessBlendWeight=1.f;
    T.Lens->FOVAngle=float(V.Wide);
    T.Lens->SetWorldLocationAndRotation(From*100.,(To-From).Rotation());
    T.Lens->CaptureSceneDeferred();
}

// His own photographs on the big screen, two in a scene: the picture itself in a white border, turning and coming closer, before a dark and wide copy of itself.
// The newest twelve, in the order in which they happened. False while there is nothing to show yet.
bool AIslandPilot::TodayFilm(int Part,double Since,double Long)
{
    FThuis& T=*Thuiswerk;
    if(!Album || !Album->All.Num()) return false;
    const int All=Album->All.Num(), Many=FMath::Min(All,12), First=All-Many;
    const auto Of=[&](int n) { return AlbumPicture(First+n%Many); };
    const int Half=Since<Long*.5?0:1, Now0=Part*2+Half;
    UTexture2D* const Now1=Of(Now0); Of(Now0+1);                                    // the next one is read already while this one shows
    if(!Now1) return T.Reel.IsValid() && T.ReelShows>=0;                         // still being read: the last one stays a moment longer
    if(!T.Reel.IsValid()) {
        T.Reel=TStrongObjectPtr<UTextureRenderTarget2D>(NewObject<UTextureRenderTarget2D>(this));
        T.Reel->RenderTargetFormat=RTF_RGBA8_SRGB; T.Reel->ClearColor=FLinearColor::Black; T.Reel->TargetGamma=1.f;
        T.Reel->InitAutoFormat(1138,480); T.Reel->UpdateResourceImmediate(true);
    }
    if(T.ReelShows!=Now0) { T.ReelShows=Now0; Sounds.Play(ESound::pop,.22,0.,.8); if(Half) Sounds.Play(ESound::whoosh,.14,0.,1.9); }
    const double Age=Since-Half*Long*.5, In=FMath::SmoothStep(0.,.45,Age), Lean=(Now0&1?1.:-1.);
    UCanvas* Cloth=nullptr; FVector2D Size; FDrawToRenderTargetContext Drawing;
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,T.Reel.Get(),Cloth,Size,Drawing);
    if(Cloth) {
        const auto Draw=[&](const UTexture2D* Skin,const FVector2D& Mid,const FVector2D& Big,const FVector2D& From,const FVector2D& Part2,const FLinearColor& Tint,double Turn) {
            FCanvasTileItem Tile(Mid-Big*.5,Skin?Skin->GetResource():GWhiteTexture,Big,From,From+Part2,Tint);
            Tile.BlendMode=SE_BLEND_Translucent; Tile.Rotation=FRotator(0.,Turn,0.); Tile.PivotPoint=FVector2D(.5,.5);
            Cloth->DrawItem(Tile);
        };
        const FVector2D Mid=Size*.5;
        const double Shape=double(Now1->GetSizeX())/FMath::Max(1,Now1->GetSizeY()), Slice=Shape/(Size.X/Size.Y)*.8;
        Draw(Now1,Mid,Size,{.1,.5-Slice*.5+.04*FMath::Sin(Age*.5)},{.8,Slice},FLinearColor(.16f,.17f,.22f,1.f),0.);
        const double Tall=Size.Y*(.76+.10*Age/Long), Turn=Lean*(4.-3.*Age/Long)+Lean*(1.-In)*18.;
        const FVector2D Photo(Tall*Shape,Tall), At=Mid+FVector2D(Lean*(1.-In)*Size.X*.75,-Size.Y*.01);
        Draw(nullptr,At+FVector2D(5.,7.),Photo+FVector2D(26.,26.),{0.,0.},{1.,1.},FLinearColor(0.f,0.f,0.f,.35f),Turn);
        Draw(nullptr,At,Photo+FVector2D(22.,22.),{0.,0.},{1.,1.},FLinearColor(.93f,.91f,.86f,1.f),Turn);
        Draw(Now1,At,Photo,{0.,0.},{1.,1.},FLinearColor::White,Turn);
    }
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Drawing);
    return true;
}

// The ship while he is near: everybody at the rails waves back, the horn makes a party of it, steam from the funnels, the wheel of the bridge.
void AIslandPilot::AnimateLiner(double Dt)
{
    FThuis& T=*Thuiswerk;
    const Pose& P=Game.Player();
    const double Now=Game.time;
    const FVector Eye=Camera->GetComponentLocation()*.01-FVector(LinerX,LinerY,0.), Me=FVector(P.x,P.y,P.z)-FVector(LinerX,LinerY,0.);
    const double Far=FMath::Max3(FMath::Abs(Eye.X)-25.,FMath::Abs(Eye.Y)-183.,0.);
    T.Blast+=Dt;
    if(Far>450.) { T.HornWas=HornEcho; return; }
    const bool Aboard=FMath::Abs(Me.X)<30. && FMath::Abs(Me.Y)<186. && Me.Z>8., Below=Me.Z>-3. && Me.Z<8. && Me.X>20. && Me.X<80. && FMath::Abs(Me.Y)<200.;
    // His own horn does it too, when he is close by.
    if(HornEcho>T.HornWas+.5 && Far<90. && T.Blast>5.) { T.Blast=0.; T.NextPaper=0.; Sounds.Play(ESound::horn_boat,.35,0.,.5); }
    T.HornWas=HornEcho;
    const double Loud=T.Blast<7.?1.:0.;
    if(Dt>0. && T.Blast>=.5 && T.Blast-Dt<.5) { Sounds.Play(ESound::crowd_cheer,Aboard?.7:.55); Sounds.Play(ESound::applause_short,.4); }
    T.Joy=Dt==0.?Loud:FMath::FInterpTo(T.Joy,Loud,Dt,Loud>T.Joy?3.4:.8);
    if(T.Guests) {
        const bool Meets=!Aboard || Me.Z>13.;
        T.Guests->SetScalarParameterValue(TEXT("TurnC"),bVaart?float(FMath::Cos(Game.voyage.yaw)):1.f); T.Guests->SetScalarParameterValue(TEXT("TurnS"),bVaart?float(FMath::Sin(Game.voyage.yaw)):0.f);
        T.Guests->SetVectorParameterValue(TEXT("Him"),Meets?FLinearColor(float(Me.X),float(Me.Y),float(Me.Z),0.f):FLinearColor(9999.f,9999.f,0.f,0.f));
        T.Guests->SetScalarParameterValue(TEXT("Joy"),float(T.Joy));
    }
    // The first time he comes along the quay they call down to him.
    if(!Below && !Aboard) T.bGreeted=false;
    else if(Below && !T.bGreeted && Now>T.NextCheer) { T.bGreeted=true; T.NextCheer=Now+90.; Sounds.Play(ESound::kids_yay,.32,-.3); }
    if(T.NextCheer>Now+120.) T.NextCheer=0.;
    // Streamers from every deck after the horn.
    if(T.Blast<4.5 && (Now>T.NextPaper || T.NextPaper>Now+1.)) {
        T.NextPaper=Now+.05;
        const double Side=Eye.X<0.?-1.:1.;
        for(int i=0;i<7;i++) {
            const double Y=FMath::Clamp(Eye.Y+Effects.Random.FRandRange(-62.f,62.f),-116.,150.);
            Effects.Emit(FVector(LinerX,LinerY,0.)+FVector(Side*24.6,Y,Effects.Random.FRandRange(15.f,43.f)),FVector(Side*Effects.Random.FRandRange(.8f,4.4f),Effects.Random.FRandRange(-1.f,1.f),Effects.Random.FRandRange(.5f,3.f)),IslandOwn::Rainbow[Effects.Random.RandRange(0,7)],EIslandMask::Paper,5.5,.16,0.,1.1,Effects.Random.FRandRange(-4.f,4.f));
        }
    }
    // Steam: a slow breath, and a white cloud from both funnels when she blows.
    if(Now>T.NextSteam || T.NextSteam>Now+2.) {
        const bool Blows=T.Blast<2.8, bWas=Effects.bDek;
        Effects.bDek=false;                       // it stays hanging over the sea behind her
        T.NextSteam=Now+(Blows?.045:.42);
        for(int s:{-1,1}) Effects.Emit(AanM(FVector(LinerX+s*4.6,LinerY+131.5,67.),bWas),FVector(Effects.Random.FRandRange(-.5f,.5f)+.7,Effects.Random.FRandRange(-.5f,.5f)+1.1,Blows?9.:2.6),{.97f,.98f,1.f,Blows?.62f:.22f},EIslandMask::Smoke,Blows?3.4:5.2,Blows?1.5:1.1,Blows?2.1:.95,Blows?1.6:-.05,Effects.Random.FRandRange(-.3f,.3f));
        Effects.bDek=bWas;
    }
    // ---- The engine room. It hums along by itself; the lever gives her all she has for nine seconds.
    T.Power=FMath::Max(0.,T.Power-Dt);
    T.Pace=Dt==0.?.5:FMath::FInterpTo(T.Pace,T.Power>0.?2.6:.5,Dt,T.Power>0.?1.5:.7);
    const FVector Hold(1.7,64.5,5.);
    const double Off=FVector::Dist(Eye,Hold);
    if(Off<80. || Dt==0.) {
        T.Crank=FMath::Fmod(T.Crank+T.Pace*Dt*2.*PI,2.*PI*100.); T.Wheeled=FMath::Fmod(T.Wheeled+T.Pace*Dt*2.4,2.*PI*100.);
        const FVector Ship(LinerX,LinerY,3.03);
        const double Ends[2]={54.8,74.2};
        TArray<FTransform> Now2; Now2.Reserve(16);
        for(int e=0;e<2;e++) for(int i=0;i<8;i++) Now2.Add(FTransform(FRotator::ZeroRotator,(Ship+FVector(-1.-9.1+2.6*i,Ends[e]+(e?-.1:.1),4.34+.36*FMath::Sin(T.Crank+(i*3%8)*PI*.25+e*.7)))*100.));
        if(T.Pistons) T.Pistons->BatchUpdateInstancesTransforms(0,Now2,false,true,false);
        Now2.Reset();
        for(int e=0;e<2;e++) Now2.Add(FTransform(FQuat(FVector(1.,0.,0.),(e?-1.:1.)*T.Wheeled),(Ship+FVector(-1.+11.8,Ends[e],2.0))*100.));
        if(T.Wheels) T.Wheels->BatchUpdateInstancesTransforms(0,Now2,false,true,false);
        Now2.Reset();
        for(int k=0;k<5;k++) {
            const double High=FMath::Clamp((T.Pace-.5)/2.1,0.,1.), A=FMath::DegreesToRadians(-95.+k*9.+High*(200.-k*14.)+(1.5+5.*High)*FMath::Sin(Now*(5.+k*1.7)+k*2.)), S=k==2?1.22:1.;
            // Seen from the room east goes to the right hand: a hand that rises turns with the clock.
            Now2.Add(FTransform(FQuat(FVector(1.,0.,0.),A),(Ship+FVector(-20.+.36,64.5+(k-2)*2.05,3.0))*100.,FVector(1.,S,S)));
        }
        if(T.Hands) T.Hands->BatchUpdateInstancesTransforms(0,Now2,false,true,false);
        const double Pull=T.Power>0.?FMath::SmoothStep(0.,.45,9.-T.Power):FMath::Clamp((T.Pace-.5)/2.1,0.,1.);
        if(T.Lever) T.Lever->SetRelativeRotation(FRotator(FMath::Lerp(38.,-38.,Pull),0.,0.));
    }
    const bool Under=Me.X>-21. && Me.X<24. && Me.Y>46. && Me.Y<83. && Me.Z>1. && Me.Z<9.;
    const double Hears=Under?1.:FMath::Clamp(1.-(FVector::Dist(Me,FVector(24.,64.5,4.))-3.)/24.,0.,1.)*.55;
    if(Hears>0.) {
        const double High=FMath::Clamp((T.Pace-.5)/2.1,0.,1.);
        Sounds.Hold(ESound::boat_motor,Hears*(.17+.20*High),.42+.30*High);
        Sounds.Hold(ESound::lift_hum,Hears*(.10+.08*High),.55+.35*High);
        if(Dt>0. && (Now>T.NextBeat || T.NextBeat>Now+3.)) { T.NextBeat=Now+.5/T.Pace; Sounds.Play(ESound::coaster_clack,Hears*(.07+.07*High),Effects.Random.FRandRange(-.4f,.4f),.55+.2*High); }
        if(Under && Dt>0. && (Now>T.NextHiss || T.NextHiss>Now+9.)) {
            // A white breath out of one of the cylinders, often when she runs hard.
            const bool Hard=T.Power>.5;
            T.NextHiss=Now+(Hard?.16:Effects.Random.FRandRange(2.2f,4.6f));
            const int e=Effects.Random.RandRange(0,1), i=Effects.Random.RandRange(0,7);
            const FVector At=FVector(LinerX,LinerY,3.03)+FVector(-10.1+2.6*i,e?74.2:54.8,4.5);
            if(!Hard || Effects.Random.FRand()<.3) Sounds.Play(ESound::boost_whoosh,Hard?.10:.08,e?.4:-.4,1.7);
            for(int k=0;k<9;k++) Effects.Emit(At+FVector(Effects.Random.FRandRange(-.5f,.5f),Effects.Random.FRandRange(-.4f,.4f),0.),FVector(Effects.Random.FRandRange(-.7f,.7f),(e?-1.:1.)*Effects.Random.FRandRange(.2f,1.6f),Effects.Random.FRandRange(.6f,1.8f)),{1.f,1.f,1.f,.34f},EIslandMask::Smoke,1.2,.18,.75,.9);
        }
    }
    // At full power her funnels smoke like when she blows her horn.
    if(T.Power>0. && T.NextSteam>Now+.12) T.NextSteam=Now+.12;
    // The wheel.
    T.Spin*=FMath::Exp(-Dt*.62); T.Turned+=T.Spin*Dt;
    if(T.Wheel && FVector::Dist(Eye,FVector(0.,-135.,38.4))<40.) T.Wheel->SetRelativeRotation(FQuat(FVector(0.,1.,0.),T.Turned));
    if(HomeLife.Helm>0. && FMath::Abs(T.Spin)>.5) {
        const double Side=T.Way;
        for(int i=0;i<5;i++) {
            const double Y=-150.-Effects.Random.FRandRange(0.f,22.f);
            Effects.Emit(FVector(LinerX+Side*(24.-(-Y-150.)*.45+Effects.Random.FRandRange(0.f,3.f)),LinerY+Y,.3),FVector(Side*Effects.Random.FRandRange(4.f,11.f),Effects.Random.FRandRange(-2.f,2.f),Effects.Random.FRandRange(1.f,4.5f)),{.93f,.98f,1.f,.8f},EIslandMask::Spray,1.9,Effects.Random.FRandRange(.6f,1.5f),1.2,5.);
        }
    }
}
