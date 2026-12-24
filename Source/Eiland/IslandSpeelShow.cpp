// The arcade of his ship as he sees and hears it: animals of light that swim over the floor, a tower that fills up, two claws, eight cuddly toys that go home
// with him, and a booth that takes four real pictures. The rules are in IslandSpeel.cpp, the model in Tools/ship/speel.py. All of it counts in the ship's own
// places (FDekView).
#include "IslandGame.h"
#include "IslandAlbum.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace IslandSpeelShow
{
    const FVector Ship(LinerX,LinerY,0.);
    const FLinearColor Tints[7]={{1.f,.06f,.06f,1.f},{1.f,.32f,.02f,1.f},{1.f,.75f,.05f,1.f},{.06f,.72f,.12f,1.f},{.03f,.46f,1.f,1.f},{.24f,.12f,1.f,1.f},{1.f,.14f,.56f,1.f}};
    constexpr int Ladder[8]={0,2,4,5,7,9,11,12};
    double Higher(int Half) { return FMath::Pow(2.,Half/12.); }
    // Where the toys sit in his room: on the bench under the window, one of each kind, and in what place in the row.
    FVector Bench(int Kind) { return FVector(13.62+(Kind%2?.0:.10),11.42+Kind*.37,5.+.535); }
}

void AIslandPilot::SpeelHeard(int Who,const FTouch& What)
{
    Speel& S=Game.speel;
    const int Sort=int(What.Seed&15u);
    if(Sort==1) S.Follow(FMath::Clamp(What.At.Z,0.,1.e6),int(What.Seed>>4),What.At.X,What.At.Y,FMath::Clamp(double(What.A),-9.,9.),FMath::Clamp(double(What.B),-9.,9.),What.C,What.D);
    else if(Sort==2) S.Far(int(What.Seed>>4&1u),What.A,What.B);
    else if(Sort==5) KastHeard(What);
    else if(Sort==7) KofferHeard(What);
    else if(Sort==8) BakKnock(1+Who%80,What.At);
    else if(Sort==9) PaddoHeard(1+Who%80,What);
    else if(Sort==10) WereldPress(1+Who%80,What.At);
    else if(Sort==6) Thuiswerk->Koortje.K.Friend(int(What.Seed>>4&15u),What.B>.5f,What.A+.15/Koor::Beat);
    else if(Sort==3) { Thuiswerk->Speel.Flash=1.; if(FVector::Dist(FVector(LinerX+Speel::BoothX,LinerY+Speel::BoothY,Speel::Ground),EyeIn(true)*1.)<30.) Sounds.Play(ESound::camera_flash,.3); }
}

void AIslandPilot::AnimateSpeel(double Dt)
{
    using namespace IslandSpeelShow;
    if(!Thuiswerk || !Thuiswerk->Speel.bBuilt) return;
    FThuis::FSpeel& T=Thuiswerk->Speel;
    Speel& S=Game.speel;
    auto& Luck=Effects.Random;
    const double Now=Game.time;
    const FVector Eye=Camera->GetComponentLocation()*.01-Ship;
    if(bTest) if(const int Got=int(IslandTune(TEXT("knuffels"),0.))) S.have=(1u<<FMath::Clamp(Got,0,8))-1u;
    // ---- At home they sit in a row; a new one there gets a kiss of sparks when he comes in.
    for(int k=0;k<8;k++) if(auto* Pal=T.Home[k]) {
        const FVector Room=Eye+Ship-Thuiswerk->Base; const bool bHere=(S.have>>k&1u) && FMath::Abs(Room.X)<60. && FMath::Abs(Room.Y)<60. && Room.Z<40.;
        if(bHere!=Pal->IsVisible()) Pal->SetVisibility(bHere);
    }
    const bool bNear=Eye.X>-60. && Eye.X<40. && Eye.Y>-60. && Eye.Y<40. && Eye.Z>4. && Eye.Z<20.4;
    if(bNear!=T.bSeen || Dt==0.) {
        T.bSeen=bNear;
        for(auto* Row:T.All) if(Row) Row->SetVisibility(bNear);
        for(auto* Ring:T.Tower) if(Ring) Ring->SetVisibility(false);
        T.Towered=-1;
        for(int k=0;k<8;k++) if(T.Berth[k]) T.Berth[k]->SetVisibility(bNear && (S.have>>k&1u));
        if(!bNear) for(auto* Lampje:{T.Glow,T.Bulb}) if(Lampje) Lampje->SetVisibility(false);
    }
    // ---- Who else walks over the floor.
    std::vector<std::array<double,4>> Others;
    for(const FOther& Mate:HomeOthers) if(Mate.bFoot) Others.push_back({double(1+Mate.Who%80),Mate.At.X-LinerX,Mate.At.Y-LinerY,Mate.At.Z});
    if(Game.aboard || !bVaart) { const Pose Dog=Game.pet.World(Game); Others.push_back({95.,Dog.x-LinerX,Dog.y-LinerY,Dog.z}); }
    S.Friends(Others);
    const int Counts[14]={S.steps,S.catches,S.parties,S.giggles,S.drops,S.grabs,S.misses,S.wins,S.slips,S.flash,S.beeps,S.strips,S.fresh,S.fish[0].sort*8+S.fish[0].taps};
    const auto Heard=[&](int k) { return T.bKnown && Counts[k]!=T.Was[k] && Dt>0.; };
    const auto Burst=[&](const FVector& At,const FLinearColor& Tint,int Many,double Pace,double Up,double Size=.07) {
        for(int i=0;i<Many;i++) { const double A=Luck.FRand()*2.*PI, V=Pace*Luck.FRandRange(.4f,1.f); Effects.Emit(Ship+At,FVector(FMath::Cos(A)*V,FMath::Sin(A)*V,Up*Luck.FRandRange(.4f,1.f)),Tint,EIslandMask::Halo,Luck.FRandRange(.5f,1.f),Size,0.,1.6); }
    };
    if(bNear || S.On()) {
        // ---- The floor sings: a soft note under every step, and the ladder goes up with every catch.
        if(Heard(0) && S.lastTile>=0) Sounds.Play(ESound::piano_note,.24,0.,.5*Higher(Ladder[(S.lastTile%6+S.lastTile/6)%8]));
        if(Heard(1)) {
            const int k=(S.catches+7)%8; const FLinearColor Tint=Tints[(S.catches+6)%7];
            Sounds.Play(ESound::piano_note,.75,0.,Higher(Ladder[k])); Sounds.Play(ESound::chime_win,.32,0.,.9+.06*k); Sounds.Play(ESound::pop,.4,0.,1.2);
            Burst(FVector(S.lastX,S.lastY,Speel::Ground+.06),Tint,34,2.6,2.6); T.Glowed=1.; T.GlowAt=FVector(S.lastX,S.lastY,Speel::Ground+.7); T.Tint=Tint;
            Burst(FVector(-14.6,-12.3,Speel::Ground+.34+.36*((S.caught+7)%8)),Tint,16,1.4,.6);
        }
        if(Heard(3)) { Sounds.Play(ESound::boing,.4,0.,1.5); Sounds.Play(ESound::kids_yay,.18,0.,1.35); Burst(FVector(S.lastX,S.lastY,Speel::Ground+.06),Tints[3],14,1.8,1.6); }
        if(Heard(2)) { Sounds.Play(ESound::fanfare_hero,.55); Sounds.Play(ESound::crowd_cheer,.45); Sounds.Play(ESound::kids_yay,.6); if(S.walkers[0].who>=0) { Lore.Confetti=FMath::Max(Lore.Confetti,2.2); Cast2.Cheer=1.6; AlbumAsk(TEXT("vloer"),HomeOthers.Num()?0:-1,-1,1.2); } T.NextTune=Now; T.Tune=0; }
        if(S.party>0. && Dt>0. && (Now>T.NextTune || T.NextTune>Now+2.)) {
            // The floor plays a dance of its own while it dances.
            static constexpr int Tune[16]={0,4,7,12,7,4,9,7,5,9,12,14,12,9,7,-5};
            Sounds.Play(ESound::piano_note,.42,0.,Higher(Tune[T.Tune%16])); if(T.Tune%2==0) Sounds.Play(ESound::pop,.35,0.,.55); if(T.Tune%4==2) Sounds.Play(ESound::ding,.2,0.,2.);
            T.Tune++; T.NextTune=Now+.21; const double A=Luck.FRand()*2.*PI;
            Burst(FVector(Speel::FloorX+2.6*FMath::Cos(A),Speel::FloorY+2.6*FMath::Sin(A),Speel::Ground+.1),Tints[T.Tune%7],10,1.2,4.2);
        }
        // ---- The claw: it hums while it moves, whistles down, and what comes out is cheered.
        if(S.machine>=0) {
            const Speel::Claw& C=S.claws[size_t(S.machine)]; const double Runs=C.phase==Speel::Free?std::hypot(C.vu,C.vv):C.phase==Speel::Close || C.phase==Speel::Out?0.:.5;
            if(Runs>.08 && Dt>0. && (Now>T.NextHum || T.NextHum>Now+1.)) { T.NextHum=Now+.11; Sounds.Play(ESound::ding,.045,-.1+C.u*.5,C.phase==Speel::Down?1.1-.4*(C.t):C.phase==Speel::Up?.7+.4*C.t:.8); }
        }
        if(Heard(4)) Sounds.Play(ESound::whoosh,.3,0.,.8);
        if(Heard(5)) { Sounds.Play(ESound::metal_clank,.3,0.,1.6); Sounds.Play(ESound::magic_sparkle,.35,0.,1.2); }
        if(Heard(6)) { Sounds.Play(ESound::metal_clank,.25,0.,1.3); Sounds.Play(ESound::boing,.3,0.,1.2); Sounds.Play(ESound::kids_scream,.12,0.,1.5); }
        if(Heard(8)) { Sounds.Play(ESound::boing,.4,0.,.9); Sounds.Play(ESound::kids_scream,.16,0.,1.25); }
        if(Heard(7) && S.machine>=0) {
            const bool bNew=Heard(12);
            Sounds.Play(ESound::pop,.6,0.,.8); Sounds.Play(bNew?ESound::fanfare_hero:ESound::chime_win,.55); Sounds.Play(ESound::kids_yay,.5); Cast2.Cheer=2.4; Lore.Confetti=FMath::Max(Lore.Confetti,bNew?1.4:.6);
            if(bNew) AlbumAsk(TEXT("knuffel"),-1,-1,.7);
        }
        // ---- The booth: three beeps, four flashes.
        if(Heard(10) && S.booth>=0. && S.beeps>0) Sounds.Play(ESound::radio_beep,.35,0.,.9+.25*S.beeps);
        if(Heard(9) && S.booth>=0. && S.flash>0) {
            T.Flash=1.; Sounds.Play(ESound::camera_flash,.75); BoothShoot(S.flash-1);
            if(HomeTold.Num()<16) HomeTold.Add({FName(TEXT("speel")),3u|uint32(S.flash)<<4});
            if(S.flash==4) AlbumAsk(TEXT("hokje"),HomeOthers.Num()?0:-1,-1,.12);
        }
        if(Heard(11)) { Sounds.Play(ESound::whoosh,.25,0.,1.9); Sounds.Play(ESound::ding,.4,0.,1.5); Sounds.Play(ESound::kids_yay,.4); T.Strip=0.; }
    }
    T.bKnown=T.bKnown || Dt>0.;
    // ---- What a friend has to know: where the fish are, five times a second while he is on the floor, and at once when one is caught; and his claw.
    const bool bPlays=S.walkers[0].who>=0;
    if(Dt>0. && HomeOthers.Num() && HomeTold.Num()<16) {
        if((bPlays && (Now>T.NextTell || T.NextTell>Now+1.)) || S.tell) {
            T.NextTell=Now+.2; S.tell=false;
            HomeTold.Add({FName(TEXT("speel")),1u|uint32(S.Mix())<<4,FVector(S.fish[0].x,S.fish[0].y,FMath::Min(S.since,1.e5)),float(S.fish[0].vx),float(S.fish[0].vy),float(S.fish[1].x),float(S.fish[1].y)});
        }
        if(Heard(4) && S.machine>=0) HomeTold.Add({FName(TEXT("speel")),2u|uint32(S.machine)<<4,FVector::ZeroVector,float(S.claws[size_t(S.machine)].u),float(S.claws[size_t(S.machine)].v)});
    }
    S.tell=false;
    FMemory::Memcpy(T.Was,Counts,sizeof(Counts));
    T.Flash=FMath::Max(0.,T.Flash-Dt*5.); T.Glowed=FMath::Max(0.,T.Glowed-Dt*1.7); T.Strip+=Dt;
    BoothPrint();
    if(!bNear) return;
    for(int k=0;k<8;k++) if(auto* Pal=T.Berth[k]; Pal && Pal->IsVisible()!=bool(S.have>>k&1u)) Pal->SetVisibility(bool(S.have>>k&1u));
    HapShow(Dt,Others); AnimateKast(Dt);
    // ---- The tiles, and the animals that swim over them.
    const FTransform Away(FQuat::Identity,(Ship+FVector(-14.6,-17.8,8.))*100.,FVector(.0005));
    const auto Fill=[&](UInstancedStaticMeshComponent* Row,TArray<FTransform>& What) { if(!Row) return; const int Room=Row->GetInstanceCount(); What.SetNum(FMath::Min(What.Num(),Room)); while(What.Num()<Room) What.Add(Away); Row->BatchUpdateInstancesTransforms(0,What,false,true,false); };
    // With nobody on it the floor calls: a wave of colours, a face that winks, a heart that beats.
    const double Calls=S.party>0.?0.:FMath::Clamp((S.quiet-1.2)*.6,0.,1.); const int Show=int(Now/7.)%4; const double In=FMath::Min(1.,FMath::Min(FMath::Fmod(Now,7.),7.-FMath::Fmod(Now,7.))*1.6);
    {
        TArray<FTransform> Tiles[7],Beasts[5];
        for(int t=0;t<Speel::Tiles;t++) {
            const double X=Speel::FloorX+(t%6-2.5)*Speel::Tile, Y=Speel::FloorY+(t/6-2.5)*Speel::Tile;
            double Lit=S.glow[size_t(t)]; int Shade=S.shade[size_t(t)]%7;
            for(const auto& R:S.rings) if(R.age>=0.) { const double Off=FMath::Abs(FMath::Sqrt(FMath::Square(X-R.x)+FMath::Square(Y-R.y))-R.age*4.6); const double k=(1.-Off/.75)*(1.-R.age/1.6); if(k>Lit) { Lit=k; Shade=R.shade%7; } }
            if(Calls>.02) {
                static constexpr const TCHAR* Drawn[3]={TEXT(".......1..1..1..1.1....1.1111......."),TEXT("..........1.11..1.1....1.1111......."),TEXT(".1..1.111111111111.1111...11........")};
                const int Down=t%6, Along=5-t/6; double Glow=0.; int Hue=(Down+Along)%7;
                if(Show==0 || Show==2) { const double Wave=FMath::Sin((Show?FMath::Sqrt(FMath::Square(Down-2.5)+FMath::Square(Along-2.5))*1.5:(Down+Along)*.95)-Now*2.3); Glow=.22+.50*FMath::Square(FMath::Max(0.,Wave)); Hue=(Hue+int(Now*.7))%7; }
                else { const bool bHeart=Show==3, bWink=!bHeart && FMath::Fmod(Now,3.)>2.55; const bool bOn=Drawn[bHeart?2:bWink?1:0][Down*6+Along]==TEXT('1'); Glow=bOn?.62+(bHeart?.16*FMath::Sin(Now*5.):0.):.10; Hue=bOn?(bHeart?6:2):5; }
                Glow*=Calls*In; if(Glow>Lit) { Lit=Glow; Shade=Hue; }
            }
            if(Lit>.03) Tiles[Shade].Add(FTransform(FQuat::Identity,(Ship+FVector(X,Y,Speel::Ground+.0145))*100.,FVector(FMath::SmoothStep(0.,.75,Lit),FMath::SmoothStep(0.,.75,Lit),1.)));
        }
        for(const auto& F:S.fish) if(F.on) {
            const bool bGone=F.gone>=0.; const double Pop=bGone?1.+3.*F.gone:FMath::Min(1.,F.born*3.)*(1.+.05*FMath::Sin(F.phase*3.)), Hop=F.sort==3 && !bGone?.45*FMath::Max(0.,1.-F.phase*1.6)*F.phase*4.:0.;
            const double Wag=F.sort==0?8.*FMath::Sin(F.phase*4.):F.sort==1?6.*FMath::Sin(F.phase*7.):F.sort==4?5.*FMath::Sin(F.phase*3.):0., Long=F.sort==2?1.+.22*FMath::Sin(F.phase*2.):1.;
            const double Thin=bGone?FMath::Max(.01,1.-F.gone*2.2):1.;
            Beasts[F.sort].Add(FTransform(FRotator(0.,FMath::RadiansToDegrees(F.sort==3?Now*.9:F.way)+Wag,0.),(Ship+FVector(F.x,F.y,Speel::Ground+.024+Hop+(bGone?F.gone*2.2:0.)))*100.,FVector(1.25*Pop*Long*Thin,1.25*Pop/Long*Thin,1.)));
        }
        // While it dances they all swim round him.
        if(S.party>0.) for(int i=0;i<10;i++) { const double A=i*.6283+Now*1.5, R=1.2+1.1*(i%2)+.3*FMath::Sin(Now*3.+i); Beasts[i%5].Add(FTransform(FRotator(0.,FMath::RadiansToDegrees(A)+90.,0.),(Ship+FVector(Speel::FloorX+R*FMath::Cos(A),Speel::FloorY+R*FMath::Sin(A),Speel::Ground+.026+.001*i))*100.,FVector(1.05*FMath::Min(1.,S.party)))); }
        for(int k=0;k<7;k++) Fill(T.Tiles[k],Tiles[k]);
        for(int k=0;k<5;k++) Fill(T.Beasts[k],Beasts[k]);
    }
    const int Lit=S.party>0.?(int(Now*9.)%2?8:int(Now*13.)%9):S.caught;
    if(Lit!=T.Towered) { T.Towered=Lit; for(int k=0;k<8;k++) if(T.Tower[k]) T.Tower[k]->SetVisibility(k<Lit); }
    if(T.Glow) {
        const bool bCalls=S.party<=0. && T.Glowed<.2 && Calls>.02; const double Strong=S.party>0.?1.:bCalls?FMath::Max(T.Glowed,.22*Calls):T.Glowed;
        if((Strong>.02)!=T.Glow->IsVisible()) T.Glow->SetVisibility(Strong>.02);
        if(Strong>.02) { T.Glow->SetIntensity(float(60.*Strong)); T.Glow->SetLightColor(S.party>0.?Tints[int(Now*4.)%7]:bCalls?FMath::Lerp(Tints[int(Now*.7)%7],Tints[(int(Now*.7)+1)%7],float(FMath::Frac(Now*.7))):T.Tint); T.Glow->SetRelativeLocation((Ship+(S.party>0. || bCalls?FVector(Speel::FloorX,Speel::FloorY,Speel::Ground+1.4):T.GlowAt))*100.); }
    }
    if(T.Bulb) { const double B=FMath::Max(T.Flash,S.booth>=0.?.05:0.); if((B>.01)!=T.Bulb->IsVisible()) T.Bulb->SetVisibility(B>.01); if(B>.01) T.Bulb->SetIntensity(float(260.*B)); }
    // ---- The machines. Across (u) is to his right, deep (v) away from him: he looks west.
    TArray<FTransform> ClawCarts,Cables,Heads,Fingers,Pals[8];
    const auto Place=[&](int m,double u,double v,double h) { return Ship+FVector(Speel::BoxX-v,Speel::BoxY(m)-u,Speel::Ground+h); };
    for(int m=0;m<Speel::Machines;m++) {
        const Speel::Claw& C=S.claws[size_t(m)];
        const FVector Rail=Place(m,C.u,C.v,Speel::Rail+.03); const double Long=Speel::Rail+.03-C.h-.06;
        const FQuat Hang(FRotator(0.,0.,FMath::RadiansToDegrees(C.sway))); const FVector Head=Rail+Hang.RotateVector(FVector(0.,0.,-FMath::Max(.02,Long)));
        ClawCarts.Add(FTransform(FQuat::Identity,Rail*100.)); Cables.Add(FTransform(Hang,Rail*100.,FVector(1.,1.,FMath::Max(.02,Long-.05)))); Heads.Add(FTransform(Hang,Head*100.));
        for(int i=0;i<3;i++) { const FQuat Turn=Hang*FQuat(FRotator(0.,120.*i+30.,0.)); Fingers.Add(FTransform(Turn*FQuat(FVector(0.,1.,0.),-.52*C.open+.10),(Head+Turn.RotateVector(FVector(.045,0.,-.012)))*100.)); }
        for(int i=0;i<Speel::InBox;i++) {
            const auto& Toy=C.toys[size_t(i)];
            if(Toy.up<-.75) continue;                                                // it is in the hatch now
            const bool bShakes=C.phase==Speel::Close && C.has==i;
            Pals[Toy.kind%8].Add(FTransform(FRotator(Toy.held?12.*FMath::Sin(Now*5.):0.,-FMath::RadiansToDegrees(Toy.turn),FMath::RadiansToDegrees(Toy.held?C.sway:Toy.tip*FMath::Exp(-Toy.up*2.))+(bShakes?4.*FMath::Sin(Now*40.):0.)),Place(m,Toy.u,Toy.v,Speel::Heap-.03+Toy.up)*100.));
        }
    }
    // Won: up in the air with it, then in his arms.
    if(S.won>=0. && S.prize>=0 && S.machine>=0) {
        const Pose& P=Game.fleet[Foot]; const double K=FMath::Clamp(S.won*4.,0.,1.), End=FMath::Clamp((2.6-S.won)*5.,.01,1.);
        const FVector Way(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), From=Place(S.machine,-.35,-.55,.4), To=FVector(P.x,P.y,P.z)+Way*.26+FVector(0.,0.,1.02+.05*FMath::Sin(Now*9.));
        Pals[S.prize%8].Add(FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw)+14.*FMath::Sin(Now*6.),8.*FMath::Sin(Now*4.)),(FMath::Lerp(From,To,FMath::SmoothStep(0.,1.,K))+FVector(0.,0.,.5*FMath::Sin(PI*K)))*100.,FVector((1.+.9*K)*End)));
        if(S.won<.1 && Dt>0.) Burst(From-Ship,Tints[S.prize%7],8,1.6,1.6);
        if(Luck.FRand()<Dt*24.) Effects.Emit(To+FVector(Luck.FRandRange(-.3f,.3f),Luck.FRandRange(-.3f,.3f),Luck.FRandRange(0.f,.4f)),FVector(0.,0.,.5),Tints[Luck.RandRange(0,6)],EIslandMask::Halo,.7,.05,0.,0.);
    }
    Fill(T.Car,ClawCarts); Fill(T.Cable,Cables); Fill(T.Head,Heads); Fill(T.Finger,Fingers);
    for(int k=0;k<8;k++) Fill(T.Pals[k],Pals[k]);
    for(auto* Row:T.All) if(Row) Row->MarkRenderStateDirty();
}

// The hungry penguins. Whoever comes close is looked at, and a step nearer the head flies open: something goes in, it chews, and after a while it burps.
void AIslandPilot::HapShow(double Dt,const std::vector<std::array<double,4>>& Others)
{
    using namespace IslandSpeelShow;
    FThuis::FSpeel& T=Thuiswerk->Speel; auto& Luck=Effects.Random; const double Now=Game.time, Step=FMath::Min(Dt,.034);
    std::vector<std::array<double,4>> All(Others);
    if(Game.active==Foot && Game.riding<0) { const Pose& Me=Game.fleet[Foot]; All.push_back({0.,Me.x-LinerX,Me.y-LinerY,Me.z}); }
    for(auto& One:T.Hap) {
        if(!One.Body || !One.Head) continue;
        double Near=99.; FVector Who=FVector::ZeroVector;
        for(const auto& P:All) if(FMath::Abs(P[3]-9.)<1.4) if(const double D=std::hypot(P[1]-One.X,P[2]-One.Y); D<Near) { Near=D; Who=FVector(P[1],P[2],P[3]); }
        const double Soft=FMath::Clamp(1.-FMath::Max(0.,FVector::Dist2D(Camera->GetComponentLocation()*.01-Ship,FVector(One.X,One.Y,0.))-3.)/14.,0.,1.);
        const FVector Mouth(One.X,One.Y,9.72);
        // Where it looks: at him, and otherwise it dawdles.
        double Look=.35*FMath::Sin(Now*.6+One.X);
        if(Near<4.2) { Look=FMath::Atan2(Who.Y-One.Y,Who.X-One.X)-One.Yaw; Look=FMath::Atan2(FMath::Sin(Look),FMath::Cos(Look)); Look=FMath::Abs(Look)>2.4?0.:FMath::Clamp(Look,-1.25,1.25); }
        One.Turn+=(Look-One.Turn)*FMath::Min(1.,Step*6.);
        if(One.bReady && Near<1.45 && Dt>0.) {
            One.bReady=false; One.Since=0.; One.Step=0; One.Meals++;
            // What he throws in: a stick, a wrapper and a banana skin, in an arc into the beak.
            for(int i=0;i<3;i++) { const FVector From=Who+FVector(0.,0.,.85), Way=Mouth-From; const float Life=.34f+.05f*float(i); Effects.Emit(Ship+From,FVector(Way.X/Life,Way.Y/Life,Way.Z/Life+.5*4.*Life),Tints[(One.Meals*3+i*2)%7],EIslandMask::Halo,Life,.075f,0.f,4.f); }
            Sounds.Play(ESound::whoosh,.22*Soft,0.,1.7);
        }
        if(!One.bReady && Near>2.4 && One.Since>2.4) One.bReady=true;
        One.Since+=Dt;
        const double S=One.Since; double Wide=Near<2.6 && One.bReady?.10+.05*FMath::Sin(Now*7.):0.;
        if(S<.46) Wide=1.; else if(S<1.35) Wide=.16*FMath::Abs(FMath::Sin((S-.46)*13.)); else if(S>1.62 && S<1.95) Wide=.62;
        if(One.Step==0 && S>.46 && S<3.) { One.Step=1; Sounds.Play(Klank(TEXT("boem_hap"),ESound::hap),.5*Soft,0.,1.25); for(int i=0;i<5;i++) Effects.Emit(Ship+Mouth+FVector(.25*FMath::Cos(One.Yaw+One.Turn),.25*FMath::Sin(One.Yaw+One.Turn),.02),FVector(Luck.FRandRange(-.7f,.7f),Luck.FRandRange(-.7f,.7f),Luck.FRandRange(.5f,1.4f)),Tints[Luck.RandRange(0,6)],EIslandMask::Halo,.5f,.035f,0.f,5.f); }
        if(One.Step==1 && S>1.62 && S<4.) {
            One.Step=2; const bool bBig=One.Meals%3==0; Sounds.Play(Klank(TEXT("boem_boer"),ESound::dino_burp),(bBig?.62:.38)*Soft,0.,bBig?.95:1.5);
            const FVector Beak=Ship+Mouth+FVector(.40*FMath::Cos(One.Yaw+One.Turn),.40*FMath::Sin(One.Yaw+One.Turn),.06); Toon(bBig?EToon::Hartjes:EToon::Bubbels,Beak,bBig?.5:.3);
            if(bBig) Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.35*Soft,0.,1.2);
        }
        One.Pace+=((Wide-One.Open)*520.-One.Pace*26.)*Step; One.Open=FMath::Clamp(One.Open+One.Pace*Step,-.03,1.15);
        // A hop while it burps, and it gets a little fatter with what is inside.
        const double Hop=S>1.62 && S<2.02?.07*FMath::Sin((S-1.62)/.4*PI):0., Fat=S>.46 && S<1.7?.05*FMath::Abs(FMath::Sin((S-.46)*13.)):0.;
        const FVector Foot0=Ship+FVector(One.X,One.Y,9.+Hop); const FQuat Way(FRotator(0.,FMath::RadiansToDegrees(One.Yaw+One.Turn),0.)), Lift(FRotator(58.*One.Open,0.,0.));
        One.Body->SetRelativeTransform(FTransform(FRotator(0.,FMath::RadiansToDegrees(One.Yaw+.18*One.Turn),0.),Foot0*100.,FVector(1.+Fat,1.+Fat,1.-Fat)));
        One.Head->SetRelativeTransform(FTransform(Way*Lift,(Foot0+FVector(0.,0.,.66*(1.-Fat))+Way.RotateVector(FVector(-.235,0.,0.)+Lift.RotateVector(FVector(.235,0.,0.))))*100.,FVector(1.+.5*Fat)));
    }
}

// One picture of the strip: through the eye of the booth, as the machine sees them.
void AIslandPilot::BoothShoot(int Which)
{
    using namespace IslandSpeelShow;
    FThuis::FSpeel& T=Thuiswerk->Speel;
    if(Which<0 || Which>3) return;
    if(!T.Kiek.IsValid()) {
        auto* Filmer=NewObject<USceneCaptureComponent2D>(this);
        Filmer->bCaptureEveryFrame=false; Filmer->bCaptureOnMovement=false; Filmer->bAlwaysPersistRenderingState=true;
        Filmer->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
        Filmer->ShowFlags.SetLumenGlobalIllumination(false); Filmer->ShowFlags.SetLumenReflections(false); Filmer->ShowFlags.SetMotionBlur(false); Filmer->ShowFlags.SetVolumetricFog(false); Filmer->ShowFlags.SetDepthOfField(false); Filmer->ShowFlags.SetTemporalAA(false);
        Filmer->RegisterComponent();
        T.Kiek=TStrongObjectPtr<USceneCaptureComponent2D>(Filmer);
        for(int i=0;i<4;i++) {
            auto* Film=NewObject<UTextureRenderTarget2D>(this); Film->RenderTargetFormat=RTF_RGBA8_SRGB; Film->ClearColor=FLinearColor::Black; Film->bAutoGenerateMips=false;
            Film->InitAutoFormat(480,360); Film->UpdateResourceImmediate(true); T.Film[i]=TStrongObjectPtr<UTextureRenderTarget2D>(Film);
            if(T.Print[i]) if(auto* Skin=T.Print[i]->CreateDynamicMaterialInstance(0)) Skin->SetTextureParameterValue(TEXT("Picture"),Film);
        }
    }
    auto* Kiek=T.Kiek.Get();
    Kiek->TextureTarget=T.Film[Which].Get();
    Kiek->PostProcessSettings=Camera->PostProcessSettings; Kiek->PostProcessBlendWeight=1.f;
    auto& Look=Kiek->PostProcessSettings;
    Look.bOverride_AutoExposureSpeedUp=Look.bOverride_AutoExposureSpeedDown=true; Look.AutoExposureSpeedUp=Look.AutoExposureSpeedDown=60.f; Look.AutoExposureBias-=.3f; Look.BloomIntensity*=.5f;
    // Never twice the same: a little closer, a little askew.
    static constexpr double Near[4]={0.,.35,.12,.55}, Askew[4]={0.,-7.,6.,0.}, Up[4]={.05,.02,.10,-.02};
    const FVector From=Ship+FVector(Speel::LensX-.06-Near[Which],Speel::BoothY+.10,Speel::LensZ+Up[Which]), To=Ship+FVector(Speel::BoothX,Speel::BoothY+.06,Speel::Ground+.86);
    Kiek->FOVAngle=50.f;
    FRotator Turn=(To-From).Rotation(); Turn.Roll=Askew[Which];
    Kiek->SetWorldTransform(Aan(FTransform(Turn,From*100.),Game.aboard));
    Kiek->CaptureSceneDeferred();
    T.Printed=Which+1;
}

// The strip slides out of the slot beside the booth and hangs there until the next one.
void AIslandPilot::BoothPrint()
{
    FThuis::FSpeel& T=Thuiswerk->Speel;
    const bool bShow=T.bSeen && T.Printed>=4 && T.Strip<600. && Game.speel.booth<0.;
    for(int i=0;i<4;i++) if(T.Print[i]) {
        if(bShow!=T.Print[i]->IsVisible()) T.Print[i]->SetVisibility(bShow);
        if(bShow && T.Strip<3.) T.Print[i]->SetRelativeLocation((IslandSpeelShow::Ship+FVector(-13.125,-21.55+.034,Speel::Ground+1.74-.13+.262*(3-i)-.80*(1.-FMath::SmoothStep(0.,1.4,T.Strip))*0.-(FMath::SmoothStep(0.,1.4,T.Strip)*1.048)))*100.);
    }
}

// The same four, on the screen, for a few seconds: a strip with a white edge that comes up from below.
void AIslandPilot::DrawBooth(UCanvas* Canvas)
{
    if(!Thuiswerk || !Canvas) return;
    FThuis::FSpeel& T=Thuiswerk->Speel;
    const double W=Canvas->ClipX, H=Canvas->ClipY, S=H/720.;
    if(T.Flash>.02 && Game.speel.booth>=0.) { FCanvasTileItem White(FVector2D::ZeroVector,GWhiteTexture,FVector2D(W,H),FLinearColor(1.f,1.f,1.f,float(.75*T.Flash*T.Flash))); White.BlendMode=SE_BLEND_Translucent; Canvas->DrawItem(White); }
    if(T.Printed<4 || T.Strip>7.5 || !T.Film[3].IsValid()) return;
    const double Pw=150.*S, Ph=Pw*.75, Edge=9.*S, Tall=4.*Ph+5.*Edge, In=1.-FMath::Pow(1.-FMath::Clamp(T.Strip/.7,0.,1.),3.), Gone=FMath::Square(FMath::Clamp((T.Strip-6.7)/.7,0.,1.));
    const FVector2D Mid(W-Pw*.5-54.*S,H*.5+(1.-In+Gone)*(Tall+80.*S)); const double Tilt=5.-3.*In+1.2*FMath::Sin(T.Strip*2.);
    const auto Layer=[&](const FVector2D& Size,const FVector2D& Off,const FTexture* Skin,const FLinearColor& Tint,bool bSolid) {
        FCanvasTileItem Item(Mid+Off-Size*.5,Skin,Size,Tint); Item.BlendMode=bSolid?SE_BLEND_Opaque:SE_BLEND_Translucent;
        Item.PivotPoint=FVector2D(.5-Off.X/Size.X,.5-Off.Y/Size.Y); Item.Rotation=FRotator(0.,Tilt,0.); Canvas->DrawItem(Item);
    };
    Layer({Pw+Edge*2.+8.*S,Tall+8.*S},{4.*S,5.*S},GWhiteTexture,FLinearColor(0.f,0.f,0.f,.3f),false);
    Layer({Pw+Edge*2.,Tall},{0.,0.},GWhiteTexture,FLinearColor(.97f,.96f,.93f,1.f),false);
    for(int i=0;i<4;i++) if(auto* Film=T.Film[i].Get(); Film && Film->GetResource()) Layer({Pw,Ph},{0.,(i-1.5)*(Ph+Edge)},Film->GetResource(),FLinearColor::White,true);
}
