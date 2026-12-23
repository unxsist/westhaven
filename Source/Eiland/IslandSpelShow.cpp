// The fair and the games for two, as he sees and hears them: his friend in the seat beside him with his arms up, the two of them looking at
// each other, the arrow over the free seat, the ring that runs out while a ride waits, the photograph of both. The rules are in
// IslandSpelKermis.cpp and IslandPark.cpp; nothing here decides anything.
#include "IslandGame.h"
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandSamenBrug.h"
#include "IslandPaint.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "IslandHero.inl"

using namespace island;

struct FSpelen
{
    // Each friend: how far his arms are up, how glad he is, and his hop into the seat.
    struct FPal { double Arms=0., Glad=0., In=9.; int Rides=0, Seat=-1; FVector From=FVector::ZeroVector; FTransform Was; };
    FPal Pals[samen::Most];
    double Mine=0.;                                            // how glad he himself is
    FVector Gaze=FVector::ZeroVector; bool bGaze=false;
    int Togethers=-1, Finals=0, Bops=0, Rounds=0, Boards=0, Calls=0; double Told=0., Knocks=0.;
    // The photograph of the two.
    TStrongObjectPtr<UTextureRenderTarget2D> Film; int Rolls=0, With=-1, Of=0, Shown=0; bool bTook=false; double Out=99., Age=99.; FVector Eye=FVector::ZeroVector, To=FVector::ZeroVector; double Wide=50.;
    double Flash=9.;
    // What nobody sees until the photograph is there: a hen on father's head, an octopus on his own. 0 himself, 1 his friend.
    TStrongObjectPtr<UStaticMeshComponent> Jokes[2]; double Joking=0.;
};

namespace spelshow
{
constexpr double Stays=6.5;                                    // seconds that the photograph is in the picture
FSpelen& Of(TSharedPtr<FSpelen>& All) { if(!All) All=MakeShared<FSpelen>(); return *All; }
double Toward(double Now,double Want,double Rate,double Dt) { return Now+(Want-Now)*(1.-FMath::Exp(-Rate*Dt)); }
// He goes over the edge: everybody's arms go up by themselves.
bool Wild(const Park& G,Park::Ride Ride,int Train)
{
    using On=Dragon::On;
    if(Ride==Park::Draak) { const CoasterTrain& T=G.dragon.trains[Train&1]; const On P=DragonPart(T.s+4.); return T.phase==CoasterTrain::Out && T.v>9. && (P==On::Drop || P==On::Over || P==On::Hill || P==On::Loop || P==On::Hop || P==On::Cork || P==On::Splash); }
    if(Ride==Park::Tower) return G.lift==Park::Fall && G.sink<-2.;
    if(Ride==Park::Logs) return G.stream.Falls(Train%Flume::Logs) && G.stream.logs[Train%Flume::Logs].v>2.;
    return false;
}
// The moments at which the two look at each other. It hangs on the ride and on the clock they share, so both do it at once.
bool Together(const Park& G,double Clock)
{
    const Park::Ride Ride=G.on; if(!G.berths[Park::Dock(Ride,G.train)].away) return true;                    // they wait: he looks at him
    switch(Ride) {
    case Park::Draak: { const double S=G.dragon.trains[G.train].s; return S>58. && S<138. && FMath::Fmod(Clock,7.)<4.6; }
    case Park::Tower: return G.lift==Park::Top || (G.lift==Park::Up && G.high>Park::TowerHigh*.55) || (G.lift==Park::Down && FMath::Fmod(Clock,8.)<4.);
    case Park::Wheel: return FMath::Fmod(Clock,11.)<6.5;
    case Park::Logs: return false;                                                                          // one behind the other
    case Park::Bumpers: return false;
    default: return FMath::Fmod(Clock,9.)<3.8;
    }
}
}
using namespace spelshow;

bool AIslandPilot::SpelRides(int Who) const { return Who>=0 && Who<Park::Mates && Game.fair.mates[size_t(Who)].on!=Park::None; }

// A friend in a ride of the fair: on the place he says he has, in the ride as it stands here. One and the same ride, so he sits still beside him.
bool AIslandPilot::SpelSits(int Who,FPuppet& Body,double Grown,double Dt,FTransform& Place)
{
    if(WeideSits(Who,Body,Grown,Dt,Place)) return true;
    if(!SpelRides(Who)) { if(Spelen && Who>=0 && Who<samen::Most) { auto& P=Spelen->Pals[Who]; P.Rides=0; P.In=9.; P.From=Place.GetLocation(); } return false; }
    auto& Set=Of(Spelen); auto& P=Set.Pals[Who];
    const Park& G=Game.fair; const Park::Mate& M=G.mates[size_t(Who)]; const bool bWheel=M.on==Park::Bumpers;
    const FTransform Seat=FairSeat(M.on,G.MatePlace(Who));
    Place=Seat; Place.AddToTranslation(-Seat.GetUnitAxis(EAxis::Z)*IslandHero::SeatHeight*Grown);
    Place=FTransform(FQuat(FRotator(0.,-90.,0.)),FVector::ZeroVector,FVector(Grown))*Place;
    // In with a hop, from where he stood.
    if(P.Rides!=int(M.on) || P.Seat!=M.seat) { const bool bNew=P.Rides==0 && FVector::Dist(P.From,Place.GetLocation())<1600.; P.Rides=int(M.on); P.Seat=M.seat; P.In=bNew && M.since<1.5?0.:9.; if(P.In<1. ) SamenHopSound(Place.GetLocation()*.01,Who); }
    P.In+=Dt*2.1;
    if(P.In<1.) { const double K=FMath::SmoothStep(0.,1.,P.In); Place.SetLocation(FMath::Lerp(P.From,Place.GetLocation(),K)+FVector(0.,0.,95.*FMath::Sin(PI*K))); }
    const bool bWild=Wild(G,M.on,M.train);
    P.Arms=Toward(P.Arms,bWheel?0.:bWild || M.cheer>0. || P.In<1.?1.:0.,bWild || M.cheer>0.?11.:4.,Dt); if(P.Arms<.004) P.Arms=0.;
    P.Glad=Toward(P.Glad,bWild || M.cheer>0.?1.:.35,6.,Dt);
    static const double Saddle[4]={0.,0.,0.,0.};
    FMateDoes Does; Does.Saddle=Saddle; Does.Clip=int(bWheel?IslandHero::EClip::Drive:IslandHero::EClip::Ride); Does.Frame=(Samen?Samen->Clock:Game.time)*30.+Who*17.; Does.Tall=Grown; Does.Arms=P.Arms; Does.Joy=P.Glad;
    if(bWheel) { Does.Ride="Botsauto"; Does.Steers=FMath::Clamp(G.cars[size_t(FMath::Clamp(M.seat,0,Park::BumperCount-1))].wheel,-1.,1.); }
    // He looks at him who sits here: at the moments that both do, and in the bumper cars at whoever he hunts.
    FVector To; const bool bMine=G.on==M.on && G.Busy() && (!Park::Trains(M.on) || G.train==M.train);
    if(bMine && (bWheel?FVector::Dist2D(Cast2.Hero.Was.GetLocation(),Place.GetLocation())<700.:G.Buddy()==Who && (Together(G,Game.words.clock) || G.cheer>0.))) { To=Cast2.Hero.Was.GetLocation()+Cast2.Hero.Was.GetUnitAxis(EAxis::Z)*(IslandHero::SeatHeight+62.); Does.Looks=&To; }
    EnlivenMate(Who,Body,Does,Dt,Place);
    P.Was=Place; P.From=Place.GetLocation();
    return true;
}

// Whom he himself looks at while they sit beside each other; his own eyes and head do it (Enliven).
void AIslandPilot::SpelLooks(double Dt)
{
    auto& Set=Of(Spelen); const Park& G=Game.fair; Set.bGaze=false; HeroLooks=nullptr;
    if(!G.Busy()) { Set.Mine=0.; HeroJoy=0.; return; }
    const int Pal=G.Buddy(); const bool bWild=Wild(G,G.on,G.train);
    Set.Mine=Toward(Set.Mine,bWild || G.cheer>0.?1.:Pal>=0?.35:0.,6.,Dt); HeroJoy=Set.Mine<.01?0.:Set.Mine;
    int At=Pal; if(G.on==Park::Bumpers) { double Best=700.; for(int i=0;i<Park::Mates;i++) if(G.mates[size_t(i)].on==Park::Bumpers) { const double Far=FVector::Dist(Set.Pals[i].Was.GetLocation(),Cast2.Hero.Was.GetLocation()); if(Far<Best) { Best=Far; At=i; } } }
    if(At<0 || (G.on!=Park::Bumpers && !Together(G,Game.words.clock) && G.mates[size_t(At)].cheer<=0.)) return;
    Set.Gaze=Set.Pals[At].Was.GetLocation()+Set.Pals[At].Was.GetUnitAxis(EAxis::Z)*(IslandHero::SeatHeight+62.); Set.bGaze=true; HeroLooks=&Set.Gaze;
}

void AIslandPilot::SamenHopSound(const FVector& At,int)
{
    double Pan=0.; if(const double Loud=SamenNear(At,60.,Pan); Loud>.02) { Sounds.Play(ESound::boing,.22*Loud,Pan,1.25); Sounds.Play(ESound::door_slide,.12*Loud,Pan,1.3); }
}

// Once a picture, after everybody has his place: what just happened between the two, and the photograph.
void AIslandPilot::SpelShow(double Dt)
{
    WeideShow(Dt); KartShow(Dt);
    auto& Set=Of(Spelen); const Park& G=Game.fair; auto& R=Effects.Random; using S=ESound; using Mask=EIslandMask;
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    if(Set.Togethers<0) { Set.Togethers=G.togethers; Set.Finals=G.finals; Set.Bops=G.bops; Set.Rounds=G.rounds; Set.Boards=G.boards; Set.Calls=G.calls; }
    Set.Age+=Dt; Set.Out+=Dt; Set.Flash+=Dt; Set.Told-=Dt; Set.Knocks-=Dt;
    const FVector Me=Cast2.Hero.Was.GetLocation()*.01+FVector(0.,0.,1.); const int Pal=G.Buddy();
    const FVector He=Pal>=0?Set.Pals[Pal].Was.GetLocation()*.01+FVector(0.,0.,1.):Me, Mid=(Me+He)*.5;
    auto* PC=Cast<APlayerController>(GetController());
    const auto Shake=[&](float Hard,float Long) { if(PC && !bTest && bPad) PC->PlayDynamicForceFeedback(Hard,Long,true,true,true,true); };
    // Both arms up at the same moment: a shriek in two voices, and a wreath of stars round the two of them.
    if(G.togethers!=Set.Togethers) {
        Set.Togethers=G.togethers;
        Sounds.Play(S::kids_yay,.5,-.35,1.12); Sounds.Play(Sounds.Waves[int(S::kids_scream)].Num()?S::kids_scream:S::kids_yay,.42,.35,.98); Sounds.Play(S::magic_sparkle,.32,0.,1.2); Shake(.5f,.25f);
        const FVector Go(G.Pace()*FMath::Cos(Game.fleet[Foot].yaw),G.Pace()*FMath::Sin(Game.fleet[Foot].yaw),0.);
        for(int i=0;i<30;i++) { const double A=i*UE_DOUBLE_PI/15.; const FVector Way(FMath::Cos(A),FMath::Sin(A),Any(-.1,.8)); Effects.Emit(Mid+Way*.7,Go+Way*Any(1.6,3.2),FLinearColor::MakeFromHSV8(uint8(R.RandRange(20,60)+(i%3)*70),190,255),i%3?Mask::Core:Mask::Halo,Any(.5,.9),i%3?Any(.05,.09):.14,.02,1.,Any(-5.,5.)); }
    }
    // A ride for two is over, or a round on the floor: a cheer, paper, and it begins again.
    if(G.finals!=Set.Finals) { Set.Finals=G.finals; Lore.Confetti=FMath::Max(Lore.Confetti,1.5); Lore.Cheered++; Sounds.Play(S::fanfare_hero,.3); Sounds.Play(S::applause_short,.45); Sounds.Play(S::kids_yay,.45); }
    if(G.rounds!=Set.Rounds) { Set.Rounds=G.rounds; Sounds.Play(Sounds.Waves[int(S::fair_bell)].Num()?S::fair_bell:S::ding,.6,0.,1.1); if(G.on==Park::Bumpers) { Lore.Confetti=FMath::Max(Lore.Confetti,1.4); Sounds.Play(S::kids_yay,.5); Sounds.Play(S::applause_short,.4); } }
    // Against each other: it bonks twice, and out of both cars something flies up.
    if(G.bops!=Set.Bops) {
        Set.Bops=G.bops; const double Hard=FMath::Clamp(G.bopHard/5.,.2,1.); const FVector At(G.bopX,G.bopY,Park::Ground+.75);
        Sounds.Play(Sounds.Waves[int(S::bumper_bonk)].Num()?S::bumper_bonk:S::landing_thud,.45+.4*Hard,0.,.82); Sounds.Play(S::boing,.25+.25*Hard,0.,1.35-.4*Hard); if(Set.Told<=0. && Hard>.35) { Set.Told=1.1; Sounds.Play(S::kids_yay,.42,G.bops%2?.4:-.4,1.+.06*(G.bops%4)); }
        Shake(float(.35+.5*Hard),.16f);
        for(int i=0;i<int(10+26*Hard);i++) { const double A=Any(0.,6.283); Effects.Emit(At,FVector(FMath::Cos(A)*Any(1.,4.)*Hard,FMath::Sin(A)*Any(1.,4.)*Hard,Any(1.5,5.)*Hard+.8),i%3?FLinearColor(1.f,.86f,.2f,1.f):FLinearColor::MakeFromHSV8(uint8(R.RandRange(0,255)),190,255),i%3?Mask::Core:Mask::Paper,Any(.4,.9),i%3?Any(.05,.1):.09,0.,6.,Any(-8.,8.)); }
    }
    if(G.calls!=Set.Calls) { Set.Calls=G.calls; Sounds.Play(S::ding,.4,0.,1.2); }
    SpelPhoto(Dt);
    if(Set.Joking>0.) {
        Set.Joking=G.Busy() && Set.With>=0?Set.Joking-FMath::Max(0.,Dt):0.;
        for(int e=0;e<2;e++) if(auto* On=Set.Jokes[e].Get()) { if(Set.Joking<=0.) On->SetVisibility(false); else On->SetWorldTransform(FTransform(FRotator(0.,90.,0.),FVector(0.,1.5,IslandHero::SeatHeight+81.))*(e?Set.Pals[Set.With].Was:Cast2.Hero.Was)); }
    }
}

// The joke in the photograph: at the flash there is something on their heads, only for the camera that makes the picture (and the one of the album). Out of the clock
// they share, so on both photographs it is the same: on the one, on the other or on both, and something else each time.
static void Jokes(AActor* Me,FSpelen& Set,int Own,double Clock,const TArray<UStaticMeshComponent*>& Hats)
{
    if(Set.With<0) return;
    static constexpr int Pool[]={10,2,6,0,3,5,1,4}; const uint32 Luck=(uint32(FMath::Max(0.,Clock)/20.)+3u)*2654435761u; const int Whose=int((Luck>>13)%3u);
    for(int e=0;e<2;e++) {
        const int Slot=e?Set.With:Own, Other=e?Own:Set.With, Which=Pool[((Luck>>17)+uint32(Slot)*3u)%8u]; const bool bOn=Whose==2 || (Whose==0)==(Slot<Other);
        UStaticMesh* Mesh=bOn && Hats.IsValidIndex(Which) && Hats[Which]?Hats[Which]->GetStaticMesh():nullptr;
        if(!Set.Jokes[e]) {
            if(!Mesh) continue;
            auto* New=NewObject<UStaticMeshComponent>(Me); New->SetMobility(EComponentMobility::Movable); New->SetCollisionEnabled(ECollisionEnabled::NoCollision); New->SetCastShadow(false); New->bVisibleInSceneCaptureOnly=true; New->RegisterComponent(); Set.Jokes[e]=TStrongObjectPtr<UStaticMeshComponent>(New);
        }
        if(Mesh) Set.Jokes[e]->SetStaticMesh(Mesh); Set.Jokes[e]->SetVisibility(Mesh!=nullptr);
    }
    Set.Joking=1.8;
}

// The photograph of the two, taken by itself at the funniest moment of the ride: when their mouths are wide open.
void AIslandPilot::SpelPhoto(double Dt)
{
    auto& Set=Of(Spelen); const Park& G=Game.fair; auto& F=Fair;
    if(G.boards!=Set.Boards) { Set.Boards=G.boards; Set.bTook=false; }
    // Out again: here it is.
    if(!G.Busy()) { if(Set.bTook && Set.Age<400.) { Set.bTook=false; Set.Out=0.; Set.Shown++; Sounds.Play(ESound::pop,.4,0.,.9); Sounds.Play(ESound::magic_sparkle,.25); } if(Set.Rolls<=0) return; }
    const int Pal=G.on==Park::Bumpers?G.bopped:G.Buddy(); const double Long=G.Youngest(G.on);
    if(Set.Rolls<=0 && !Set.bTook && Pal>=0 && G.Busy() && Dt>0.) {
        bool bNow=false; double Off=3.0, Up=.55, Aside=.5;
        switch(G.on) {
        case Park::Draak: bNow=G.dragon.flashed==G.train && F.Snap<=0. && F.bHis && F.Rolls==0 && G.dragon.trains[G.train].v>12. && Long>20.; break;        // that one hangs in the golden frame as well
        case Park::Tower: bNow=G.lift==Park::Fall && G.sink<-6.; Off=2.7; break;
        case Park::Ship: bNow=Long>9. && G.sway>.85 && FMath::Abs(G.angle[Park::Ship])>G.sway*.94; Off=2.4; Up=1.5; break;
        case Park::Swings: bNow=Long>12. && G.rate[Park::Swings]>.7 && Together(G,Game.words.clock); Off=1.9; Up=.35; Aside=3.3; break;
        case Park::Horses: bNow=Long>12. && Together(G,Game.words.clock); Off=3.2; Up=.5; Aside=.9; break;
        case Park::Wheel: bNow=Long>10. && Set.Pals[Pal].Was.GetLocation().Z>3600.; Off=2.7; break;
        case Park::Logs: bNow=G.stream.Falls(G.train) && G.stream.logs[G.train].v>5.; Off=3.6; Up=1.3; Aside=1.2; break;
        case Park::Bumpers: bNow=G.bopHard>2.6 && Set.Bops==G.bops && G.bops>1; Off=3.6; Up=1.1; break;
        default: break;
        }
        if(bNow) {
            const Perched A=G.Seat(),B=G.Place(G.on,G.MatePlace(Pal)); FVector C(.5*(A.x+B.x),.5*(A.y+B.y),.5*(A.z+B.z)+.42), Way(A.fx+B.fx,A.fy+B.fy,A.fz+B.fz); const FVector Top(A.ux,A.uy,A.uz);
            if(G.on==Park::Wheel) Way=FVector(0.,-1.,0.); else if(G.on==Park::Bumpers) { Way=FVector(-(B.y-A.y),B.x-A.x,0.); if(FVector::DotProduct(Way,FVector(Park::RinkX-C.X,Park::RinkY-C.Y,0.))<0.) Way=-Way; }
            Way=Way.GetSafeNormal(); FVector Side=FVector::CrossProduct(Top,Way).GetSafeNormal(); if(G.on==Park::Swings && FVector::DotProduct(Side,FVector(C.X-Park::SwingX,C.Y-Park::SwingY,0.))<0.) Side=-Side;      // from outside the ring
            Set.Eye=Way*Off+Top*Up+Side*Aside; Set.Rolls=5; Set.With=Pal; Set.Of=int(G.on); Set.Wide=G.on==Park::Bumpers || G.on==Park::Ship || G.on==Park::Swings?58.:50.; Set.Flash=0.;
            Sounds.Play(Sounds.Waves[int(ESound::camera_flash)].Num()?ESound::camera_flash:ESound::pop,.45); Flare(C+Set.Eye*1.1,FLinearColor(1.f,.98f,.94f),2200.,16.,.16); samenbrug::Snaps(*this,TEXT("kermis"),Pal); if(Samen) Jokes(this,Set,int(Samen->Link.slot),Game.words.clock,WeideParts.Hats);
        }
    }
    if(Set.Rolls>0 && Dt>0. && F.Rolls<=0) {
        if(!G.Busy() || Set.With<0 || G.mates[size_t(Set.With)].on!=G.on) { Set.Rolls=0; return; }
        if(!Set.Film) { auto* New=NewObject<UTextureRenderTarget2D>(this); New->RenderTargetFormat=RTF_RGBA8_SRGB; New->ClearColor=FLinearColor::Black; New->InitAutoFormat(1024,576); New->UpdateResourceImmediate(true); Set.Film=TStrongObjectPtr<UTextureRenderTarget2D>(New); }
        const Perched A=G.Seat(),B=G.Place(G.on,G.MatePlace(Set.With)); const FVector C(.5*(A.x+B.x),.5*(A.y+B.y),.5*(A.z+B.z)+.36);
        TakePhoto(C+Set.Eye,C,Set.Wide,Set.Film.Get());
        if(--Set.Rolls==0) { Set.bTook=true; Set.Age=0.; }
    }
}

// ---------------------------------------------------------------- on the glass
void FSketch::SpelGlas() const
{
    WeideGlas(); KartGlas();
    if(!Pawn->Samen || !Pawn->Samen->Link.In() || !Pawn->Spelen) return;
    const auto& M=*Pawn->Samen; const auto& G=Pawn->Game.fair; auto& Set=*Pawn->Spelen; const Pose& P=Pawn->Game.Player();
    const auto Ring=[&](double X,double Y,double D,double Part,double Alpha) { Arc(Dash::Ring,X,Y,D,-90.,270.,Faded(Ink(0x050f2c,.7f),Alpha),Faded(Ink(0x050f2c,.7f),Alpha)); if(Part>.01) Arc(Dash::Ring,X,Y,D,-90.,-90.+360.*FMath::Clamp(Part,0.,1.),Faded(Lemon,Alpha),Faded(Part<.35?Coral:Mint,Alpha)); };
    // ---- He is on foot, and over there his friend sits in something: over the free place beside him hangs his face with an arrow down, and a ring that runs out.
    if(!G.Busy() && Pawn->Game.active==Foot) for(int i=0;i<Park::Mates;i++) {
        const Park::Mate& One=G.mates[size_t(i)]; if(One.on==Park::None || !M.Buddies[i].bHere) continue;
        const Pose Gate=G.Gate(One.on); const double Far=FMath::Sqrt(FMath::Square(Gate.x-P.x)+FMath::Square(Gate.y-P.y)); if(Far>75.) continue;
        const auto& Dock=G.berths[Park::Dock(One.on,One.train)]; const bool bWaits=!Dock.away, bGoes=!Park::Trains(One.on) || bWaits; if(!bGoes) continue;
        const int Free=One.on==Park::Bumpers?-1:G.Beside(One.on,G.MatePlace(i)); const Perched Seat=G.Place(One.on,Free<0?One.seat:Free);
        const FVector At=(bWaits?FVector(Seat.x,Seat.y,Seat.z+1.2):FVector(Gate.x,Gate.y,Gate.z+2.4))*100., Eye=Pawn->Camera->GetComponentLocation();
        const double In=glass::Slide(glass::Id(871,i),FVector::DotProduct(At-Eye,Pawn->Camera->GetForwardVector())>50.?1.:0.,9.,0.); if(In<.03) continue;
        const FVector Flat=Canvas->Project(At); const double Hop=10.*FMath::Abs(FMath::Sin(Now*4.4)), X=FMath::Clamp(double(Flat.X/S),80.,W-80.), Y=FMath::Clamp(double(Flat.Y/S),190.,H-190.)-26.-Hop;
        Stamp(Dash::Glow,X,Y-30.,190.*In,190.*In,Faded(Lemon,.5*In)); Stamp(Dash::Nav,X,Y,58.*In,62.*In,Faded(White,In),180.); Stamp(Dash::Nav,X,Y-1.,44.*In,48.*In,Faded(Lemon,In),180.);
        Kid(M.Buddies[i].Face,i,X,Y-52.,66.*In,In); if(bWaits && Dock.waited>.2) Ring(X,Y-52.,92.*In,1.-Dock.waited/Park::Patience,In);
    }
    // ---- It stops for him: the wheel turns in its card until he can get in.
    if(const double On=glass::Slide(glass::Id(872),G.asks!=Park::None?1.:0.,9.,0.); On>.02) { const double Y=H-150.+60.*(1.-On); Card(X0,Y,250.,74.,Faded(Glass,On),30.); Mark(Dash::Play::Ferris,X0-78.,Y-2.,66.,66.,Now*70.,Faded(White,On)); for(int k=0;k<3;k++) Disc(X0+4.+k*34.,Y+4.*FMath::Sin(Now*6.-k*.8),17.,Faded(Lemon,On*(.45+.55*FMath::Max(0.,FMath::Sin(Now*6.-k*.8))))); }
    // ---- In his seat, and his friend comes running: his face runs along a track, and how long the ride waits.
    const double Left=G.Waits(); int Who=-1; { double Best=1.e9; if(Left>0.) for(int i=0;i<Park::Mates;i++) if(M.Buddies[i].bHere && G.mates[size_t(i)].on==Park::None) { const double D=FMath::Square(M.Buddies[i].Now.x-P.x)+FMath::Square(M.Buddies[i].Now.y-P.y); if(D<Best) { Best=D; Who=i; } } }
    static int Last=0; if(Who>=0) Last=Who;
    if(const double On=glass::Slide(glass::Id(873),Who>=0?1.:0.,10.,0.); On>.02) {
        const double Y=H-128.+90.*(1.-On), D=Who>=0?FMath::Clamp(1.-FMath::Sqrt(FMath::Square(M.Buddies[Who].Now.x-P.x)+FMath::Square(M.Buddies[Who].Now.y-P.y))/34.,0.,1.):1., Run=glass::Slide(glass::Id(874),D,6.);
        Card(X0,Y,430.,82.,Faded(Glass,On),36.); Plate(X0-14.,Y+22.,270.,8.,Faded(White,.35*On),4.); Mark(Dash::Play::Ferris,X0+160.,Y-3.,72.,72.,0.,Faded(White,On)); Ring(X0+160.,Y-1.,96.,Left/Park::Patience,On);
        Kid(M.Buddies[Last].Face,Last,X0-150.+230.*Run,Y-6.-9.*FMath::Abs(FMath::Sin(Now*9.)),58.,On);
    }
    // ---- Home again with the two of them: once more!
    const bool bAgain=G.Busy() && Park::Trains(G.on) && G.Asks() && !G.berths[Park::Dock(G.on,G.train)].wants;
    if(const double On=glass::Slide(glass::Id(875),bAgain?1.:0.,9.,0.); On>.02) { const double Y=H-146.+80.*(1.-On)+2.*Beat; Card(X0,Y,390.,70.,Faded(Mint,On),35.); Key(Pad?TEXT("A"):TEXT("Spatie"),X0-130.,Y,40.,On); Label(TEXT("Nog een keer!"),X0+18.,Y,23.,Faded(Navy,On),false,190.); Mark(Dash::Play::Again,X0+158.,Y-8.,74.,74.,Now*90.,Faded(White,On)); }
    // ---- The round on the floor: a ring that runs out, with a bumper car in it; in the rest it fills again.
    if(const double On=glass::Slide(glass::Id(876),G.on==Park::Bumpers && G.rink>0.?1.:0.,8.,0.); On>.02) { const double X=X0, Y=66.-110.*(1.-On); Coin(X,Y,86.,Faded(White,On)); Coin(X,Y,78.,Faded(G.RinkRests()?Ink(0xe2401c):Ink(0x173780),On)); Ring(X,Y,86.,G.RinkRests()?(G.rink-Park::RinkRound)/Park::RinkRest:1.-G.rink/Park::RinkRound,On); Mark(G.RinkRests()?Dash::Play::Again:Dash::Play::Ferris,X,Y-2.,56.,56.,G.RinkRests()?Now*160.:5.*Beat,Faded(White,On)); }
    // ---- The photograph of the two: it falls into the picture, lies there a little crooked, and goes.
    if(Set.Out<Stays && Set.Film) {
        const double T=Set.Out, Drop=FMath::Clamp(T/.45,0.,1.), Go=FMath::Clamp((T-Stays+.5)/.5,0.,1.), K=1.+.12*FMath::Sin(PI*FMath::Clamp((T-.3)/.35,0.,1.)), Wide1=330.*K, High1=Wide1*.5625, X=W-Wide1*.5-46.+(Wide1+90.)*FMath::SmoothStep(0.,1.,Go), Y=H*.36-(1.-FMath::InterpEaseOut(0.,1.,Drop,2.5))*420.;
        const float Spin=float(5.*(1.-Drop)*4.-4.+1.2*FMath::Sin(Now*1.6));
        const auto Sheet1=[&](double Dx,double Dy,double A,double B,FLinearColor C,UTexture* With) { const double Q=FMath::DegreesToRadians(double(Spin)), Px=X+Dx*FMath::Cos(Q)-Dy*FMath::Sin(Q), Py=Y+Dx*FMath::Sin(Q)+Dy*FMath::Cos(Q); Hud->DrawTexture(With?With:Sheet,(Px-A*.5)*S,(Py-B*.5)*S,A*S,B*S,With?0.f:(Dash::Body.X+Dash::Body.W*.5f)/Dash::Wide,With?0.f:(Dash::Body.Y+Dash::Body.H*.5f)/Dash::High,With?1.f:1.f/Dash::Wide,With?1.f:1.f/Dash::High,C,With?BLEND_Opaque:BLEND_Translucent,1.f,false,Spin,{.5f,.5f}); };
        Sheet1(7.,30.,Wide1+34.,High1+78.,Ink(0x030c24,.45f),nullptr); Sheet1(0.,22.,Wide1+26.,High1+70.,Ink(0xfffdf6),nullptr); Sheet1(0.,0.,Wide1,High1,FLinearColor::White,Set.Film.Get());
        const double Yk=Y+High1*.5+30.; if(Set.With>=0) { Kid(M.Link.face,M.Link.slot,X-34.,Yk,44.); Kid(M.Buddies[Set.With].Face,Set.With,X+34.,Yk,44.); Mark(Dash::Play::Hug,X,Yk-2.,30.,30.,4.*Beat); }
    }
}
