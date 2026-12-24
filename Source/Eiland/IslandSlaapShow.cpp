// Good night, as he sees and hears it: the blanket over him, the cloud with his own photographs of today above his head, a lullaby, and the cock in the morning.
// The rules are in IslandSlaap.cpp, the models in Tools/house/droom.py, how he lies in IslandCast.cpp. Drawn after he himself is drawn.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "IslandAlbum.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;
double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace IslandSlaapShow
{
    // Brahms, Wiegenlied (opus 49, 1868): half tones from the ground note, and how many beats each one lasts.
    constexpr struct { int Tone; double Long; } Song[]={{4,.5},{4,.5},{7,1.5},{4,.5},{4,1.},{7,2.},{4,.5},{7,.5},{12,1.},{11,1.5},{9,.5},{9,1.},{7,1.},{2,.5},{4,.5},{5,1.},{2,1.},{2,.5},{4,.5},{5,2.},{2,.5},{5,.5},{11,.5},{9,.5},{7,1.},{11,1.},{12,3.}};
    constexpr double Beat=.56, Turns=2.2;                          // of the song, and how long a photograph stays
    constexpr int Newest=5;
    double Tone(int Half) { return FMath::Pow(2.,Half/12.); }
}

// What a friend tells: which bed he lies in (from 1), or 0 when he is out of it.
void AIslandPilot::SlaapHeard(int Who,const FTouch& What)
{
    auto& T=Thuiswerk->Night; FThuis::FNight::FMate* Seat=nullptr;
    for(auto& M:T.Mates) if(M.Who==Who) Seat=&M;
    if(!Seat) for(auto& M:T.Mates) if(M.Bed<0 || Game.time-M.Heard>9. || M.Heard>Game.time) { Seat=&M; break; }
    if(!Seat) return;
    Seat->Who=Who; Seat->Heard=Game.time; Seat->Bed=FMath::Clamp(int(What.Seed&15u),0,Slaap::Beds)-1;
}

void AIslandPilot::AnimateSlaap(double Dt)
{
    using namespace IslandSlaapShow; using Mask=EIslandMask;
    if(!Thuiswerk || !Thuiswerk->Night.Sheets[0]) return;
    auto& T=Thuiswerk->Night; Slaap& S=Game.slaap; const double Now=Game.time;
    const Pose& P=Game.Player();
    // For the pictures (slaap= in a list): he lies there already, so many seconds.
    if(!bTest || IslandTune(TEXT("slaap"),0.)<.5) T.bGave=false;
    else if(Dt>0. && !S.On() && Game.hoist<=0. && S.Begin(Game,"bed")) { T.bGave=true; Game.hoist=.001; S.at=IslandTune(TEXT("slaap"),0.); }
    // And wek=1..4: the last game ended in that bed.
    if(const int Bed=bTest?int(IslandTune(TEXT("wek"),0.)):0; Bed<1) T.bRung=false; else if(!T.bRung && Dt>0.) { T.bRung=true; T.Early=FMath::Min(Bed,Slaap::Beds)-1; }
    // He put himself to bed when the last game ended: this one begins there, behind the title.
    if(T.Early>=0 && !bTitle && !bFilm && !bWaking) { if(S.Wake(Game,T.Early)) ViewYaw=Slaap::Bed(T.Early).yaw; T.Early=-1; }
    if(S.On()) { T.Slept=S.bed; T.SleptAt=Now; } else if(T.Slept>=0 && T.Early<0 && (Now-T.SleptAt>240. || T.SleptAt>Now)) T.Slept=-1;      // four minutes later he is up and about
    const bool bOn=S.On(), bLies=bOn && Game.hoist<=0.; const bool bShip=bOn && S.bed>=2;
    for(int b=0;b<Slaap::Beds;b++) { S.taken[b]=false; for(const auto& M:T.Mates) S.taken[b]|=M.Who>=0 && M.Bed==b && Now-M.Heard<9. && M.Heard<=Now; }
    // ---- What happens once.
    if(T.bKnown && Dt>0.) {
        if(S.lies!=T.Lies) {
            T.Note=0; T.NextNote=1.1; T.Shown=-1; T.NextSnore=4.4; T.Woken=S.mornings;
            Voice.Say(TEXT("huis_slaap"),5.,1.); Sounds.Play(ESound::whoosh,.18,0.,.8); Sounds.Play(ESound::leaf_burst,.22,0.,.8);
            bool bBoth=false; for(const auto& M:T.Mates) bBoth|=M.Who>=0 && M.Bed>=0 && M.Bed!=S.bed && (M.Bed<2)==(S.bed<2) && Now-M.Heard<9.;
            if(bBoth) Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.45,0.,1.1);
            // The stars on his ceiling come out.
            if(S.bed<2 && Thuiswerk->Lamplight!=1) { Thuiswerk->Lamplight=1; Thuiswerk->LampSince=0.; T.bLamp=true; Sounds.Play(ESound::magic_sparkle,.35,0.,.8); }
        }
        if(S.earlies!=T.Earlies) { T.Woken=S.mornings-1; Game.weather.Set(Game.weather.now,8.); Voice.Say(TEXT("huis_morgen"),3.,4.); Sounds.Play(ESound::rooster_crow,.45,0.,1.,.9); Sounds.Play(ESound::chime_star,.3,0.,1.,.3); }
        if(S.wriggles!=T.Wriggles) { T.Shimmy=0.; Sounds.Play(ESound::leaf_burst,.20,0.,.9); }
        if(S.mornings!=T.Mornings) {
            const bool bLate=Game.weather.Night()>.3 || Game.weather.hour>17.;
            Game.weather.Set(bLate?Climate::Sunny:Game.weather.now,bLate?8.:22.);
            Voice.Say(bLate?TEXT("huis_morgen"):TEXT("huis_avond"),3.,4.);
            if(bLate) { Sounds.Play(ESound::rooster_crow,.45); Sounds.Play(ESound::chime_star,.3); } else Sounds.Play(ESound::night_crickets,.4);
        }
        if(S.ups!=T.Ups) {
            Sounds.Play(ESound::boing,.35,0.,1.2); Sounds.Play(ESound::leaf_burst,.22,0.,1.2);
            if(S.mornings!=T.Woken) { ++Lore.Cheered; Sounds.Play(ESound::kids_yay,.4,0.,1.15); }
        }
    }
    T.bKnown=true; T.Lies=S.lies; T.Mornings=S.mornings; T.Ups=S.ups; T.Wriggles=S.wriggles; T.Earlies=S.earlies;
    if(!bOn && T.bLamp) { T.bLamp=false; Thuiswerk->Lamplight=0; }
    // ---- The friends know which bed.
    if(HomeOthers.Num() && HomeTold.Num()<16 && (S.bed!=T.Told || (bOn && (Now>T.NextTell || T.NextTell>Now+4.)))) { T.Told=S.bed; T.NextTell=Now+2.5; HomeTold.Add({FName(TEXT("slaap")),uint32(S.bed+1),FVector(P.x,P.y,P.z)}); }
    // ---- The blankets: drawn up from the foot of the bed, and they go up and down with his breath.
    T.Shimmy+=Dt;
    for(int b=0;b<Slaap::Beds;b++) if(auto* Sheet=T.Sheets[b]) {
        const Slaap::Place& Bed=Slaap::Bed(b); bool bUsed=bLies && S.bed==b && S.at<Slaap::Wakes-.15; const bool bMine=bUsed;
        if(!bUsed) for(const auto& M:T.Mates) if(M.Who>=0 && M.Bed==b && Now-M.Heard<9. && M.Heard<=Now)
            for(const FOther& Mate:HomeOthers) bUsed|=Mate.Who==M.Who && FVector::Dist2D(Mate.At,FVector(Bed.x,Bed.y,Bed.z))<.8 && FMath::Abs(Mate.At.Z-Bed.z)<1.;
        double& K=T.Cover[b]; const double Was=K; K=Dt<=0. || T.bGave?double(bUsed):FMath::Clamp(K+(bUsed?Dt/.55:-Dt/.28),0.,1.);
        // The bear makes room: with a little hop to the far side of the pillow, where he does not sit before the sleeper's face, and there he lies down as well.
        if(auto* Bear=b<2?T.Bears[b]:nullptr; Bear && (K>0. || Was>0.)) {
            const double Go=FMath::SmoothStep(0.,1.,K), Side=b?-1.:1., Rubs=bMine?FMath::Exp(-T.Shimmy*4.)*FMath::Abs(FMath::Sin(T.Shimmy*13.)):0.;
            const FVector Sits(HomeX+2.52,HomeY+(b?20.45:14.35),HomeZ+5.6), Lies(Bed.x-.36,Bed.y+Side*.40,HomeZ+5.70);
            Bear->SetWorldLocationAndRotation((FMath::Lerp(Sits,Lies,Go)+FVector(0.,0.,.26*FMath::Sin(PI*Go)+.07*Rubs))*100.,FQuat::Slerp(FRotator(0.,b?17.:9.,0.).Quaternion(),FRotator(58.,-Side*16.,Side*6.*FMath::Sin(Now*.9)).Quaternion(),Go));
        }
        if(K<=0.) { if(Was>0. || Dt==0.) Sheet->SetVisibility(false); continue; }
        if(!Sheet->IsVisible()) Sheet->SetVisibility(true);
        const double Up=FMath::SmoothStep(0.,1.,K), Tall=bMine?FMath::Clamp(HeroTall,.8,1.35):1., Breath=.02+.022*FMath::Sin(Now*2.*PI/3.6+b*1.7)+(bMine?.22*FMath::Abs(S.turn):0.), Rub=bMine?FMath::Exp(-T.Shimmy*5.)*FMath::Sin(T.Shimmy*34.):0.;
        const FVector Size((.30+.70*Up)*Tall,1.+.03*Rub,(.40+.60*Up)*(Tall+Breath)); const FVector At(Bed.x+.92*Tall-.92*Size.X,Bed.y+.018*Rub,Bed.z);
        Sheet->SetWorldTransform(Aan(FTransform(FRotator(0.,2.2*Rub,0.),At*100.,Size),b>=2));
    }
    // ---- The dream. The newest photographs, in the order in which it happened; without any it is whatever is on television.
    const double D=S.Dream(); const bool bDream=D>.01 && T.Cloud && T.Image && T.Puffs;
    if(bDream!=T.bDream || Dt==0.) { T.bDream=bDream; for(auto* Part:{T.Cloud,T.Image}) if(Part) Part->SetVisibility(bDream); if(T.Puffs) T.Puffs->SetVisibility(bDream); if(T.Glow) T.Glow->SetVisibility(bDream); if(bDream && Dt>0.) { Sounds.Play(ESound::magic_sparkle,.3,0.,1.1); Sounds.Play(ESound::pop,.3,0.,.55); } }
    if(bOn && Album && Album->All.Num() && T.Skin) {
        const int All=Album->All.Num(), Many=FMath::Min(All,Newest), Turn=FMath::Max(0,int((S.at-Slaap::Dreams-.4)/Turns)), Next=S.at<Slaap::Dreams?0:Turn+1;
        UTexture2D* Picture=AlbumPicture(All-Many+Turn%Many); if(Next!=Turn) AlbumPicture(All-Many+Next%Many);      // the next one is read already
        if(Picture && T.Shown!=Turn) {
            if(T.Shown>=0 && bDream && Dt>0.) { Sounds.Play(ESound::pop,.16,0.,1.1+.08*(Turn%5)); T.Pop=0.; }
            T.Shown=Turn; T.Skin->SetTextureParameterValue(TEXT("Picture"),Picture); T.Shape=double(Picture->GetSizeX())/FMath::Max(1,Picture->GetSizeY());
        }
    }
    T.Pop+=Dt;
    if(bDream) {
        const Slaap::Place& Bed=Slaap::Bed(S.bed); const double Big=Bed.big*(D+.16*FMath::Sin(PI*D)), Way=Bed.yaw+PI, Bob=.03*FMath::Sin(Now*1.1);
        const FVector Mid(Bed.cloudX,Bed.cloudY,Bed.cloudZ+Bob), Front(FMath::Cos(Way),FMath::Sin(Way),0.), Head(Bed.x-.44,Bed.y,Bed.z+.36);
        const FRotator Face(-8.,FMath::RadiansToDegrees(Way),1.6*FMath::Sin(Now*.7));
        T.Cloud->SetWorldTransform(Aan(FTransform(Face,Mid*100.,FVector(Big,Big*(1.+.012*FMath::Sin(Now*1.7)),Big*(1.+.02*FMath::Sin(Now*1.3)))),bShip));
        // The picture fills the hole; what sticks out hides behind the edge.
        const double High=FMath::Max(.68,1.30/FMath::Max(.5,T.Shape)), Wide=FMath::Min(High*T.Shape,1.66), Jump=Big*(1.+.10*FMath::Exp(-T.Pop*7.)*FMath::Cos(T.Pop*16.));
        T.Image->SetWorldTransform(Aan(FTransform(Face,(Mid-Front*.02*Big)*100.,FVector(1.,Wide*Jump,High*Jump)),bShip));
        TArray<FTransform> Row; const FVector To=Mid-FVector(0.,0.,.40*Bed.big);
        for(int i=0;i<3;i++) { const double K=FMath::Clamp(D*3.2-i*.7,0.,1.), A=.10+.29*i; Row.Add(Aan(FTransform(FRotator(0.,Now*20.+i*90.,0.),(FMath::Lerp(Head,To,A)+FVector(0.,0.,.015*FMath::Sin(Now*1.9+i)))*100.,FVector(FMath::Max(.001,(.45+.42*i)*Bed.big*K))),bShip)); }
        T.Puffs->BatchUpdateInstancesTransforms(0,Row,true,true,false);
        if(T.Glow) { T.Glow->SetWorldLocation(AanM(Mid+Front*.75*Bed.big-FVector(0.,0.,.25),bShip)*100.); T.Glow->SetIntensity(float(D*(3.2+.35*FMath::Sin(Now*2.3)+1.5*FMath::Exp(-T.Pop*5.)))); }
        // Now and then a star falls out of it.
        if(Dt>0. && Now>T.NextStar) { T.NextStar=Now+.35; const FVector From=AanM(Mid+FVector(0.,0.,-.2)+FVector(Front.Y,-Front.X,0.)*Effects.Random.FRandRange(-.8f,.8f)*Bed.big,bShip); Effects.Emit(From,FVector(0.,0.,-.12),FLinearColor(1.f,.86f,.45f,.8f),Mask::Halo,1.6,.05,0.,.05,0.); }
        if(T.NextStar>Now+2.) T.NextStar=0.;
    }
    // ---- The lullaby, softer and softer, and how he snores.
    if(T.Note>=0) {
        if(!bOn || S.at>=Slaap::Dims+.6 || T.Note>=UE_ARRAY_COUNT(Song)) T.Note=-1;
        else if(S.at>=T.NextNote && Dt>0.) { Sounds.Play(Klank(TEXT("speeldoos"),ESound::piano_note),.36-.16*S.at/Slaap::Night,0.,Tone(Song[T.Note].Tone+5)); T.NextNote+=Song[T.Note].Long*Beat; ++T.Note; }
    }
    if(bLies && Dt>0. && S.at>T.NextSnore && S.at<Slaap::Dims-1.) { T.NextSnore=S.at+3.6; Sounds.Play(ESound::dragon_snore,.13,0.,2.); }
    // ---- And the dark, in which the hour changes.
    const double Dark=S.Dark();
    if(Dark>0. || T.bDark) if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) {
        T.bDark=Dark>0.;
        if(T.bDark) PC->PlayerCameraManager->SetManualCameraFade(float(Dark),FLinearColor(.004f,.006f,.02f),false); else PC->PlayerCameraManager->StopCameraFade();
    }
}
