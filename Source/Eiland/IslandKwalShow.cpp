// The roof of the terminal as he sees and hears it: a jellyfish sinks in under him, throws bubbles in its own colour and sings its note; all five in one go and they dance;
// two in one beat and it is a chord. And the sea dragon: she giggles when somebody slides over her tongue. The rules are in IslandKwal.cpp, the models in Tools/ship/dak.py.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace IslandKwalShow
{
    const FLinearColor Tints[Kwal::Many]={{1.f,.18f,.42f},{1.f,.38f,.06f},{.30f,.78f,.09f},{.06f,.52f,1.f},{.42f,.20f,.95f}};
    FLinearColor Pale(const FLinearColor& C,float K) { return FLinearColor(FMath::Lerp(C.R,1.f,K),FMath::Lerp(C.G,1.f,K),FMath::Lerp(C.B,1.f,K),1.f); }
}

void AIslandPilot::AnimateKwal(double Dt)
{
    using namespace IslandKwalShow;
    auto& T=*Thuiswerk; auto& Z=T.Kwal; Kwal& K=Z.K;
    if(HomeLife.Kwallen.Num()!=Kwal::Many || Dt<=0.) return;
    const FVector Base(LinerX,LinerY,0.), Eye=Camera->GetComponentLocation()*.01-Base; const auto& Bells=Kwal::Bells();
    // ---- The dragon: who goes over her tongue tickles her.
    const bool bTongue=Game.riding>=0 && !FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"draaktong"); const Pose& P=Game.Player();
    if(bTongue && !Z.bTongue) { Sounds.Play(Klank(TEXT("draak_giechel"),ESound::dino_glad),.6,0.,1.15); Z.Tickle=1.1; if(!HomeOthers.Num()) News.Bravo=0.; }
    if(bTongue) {
        if((Z.Tickle-=Dt)<=0.) { Z.Tickle=1.5+Effects.Random.FRand(); Sounds.Play(ESound::dino_hiccup,.34,0.,1.2+.3*Effects.Random.FRand()); }
        // Bubbles come out of her nose as long as she laughs.
        if((Z.Puff-=Dt)<=0.) { Z.Puff=.11; const double S=Effects.Random.FRand()<.5?-1.:1.; const FVector Nose=Base+FVector(47.95,27.+S*.78,21.5);
            Effects.Emit(Nose,FVector(-1.2-Effects.Random.FRand(),S*.4,1.3+Effects.Random.FRand()),FLinearColor(.85f,1.f,.97f,.8f),EIslandMask::Halo,1.7,.10,.10,-.5); }
    } else if(Z.bTongue) { Sounds.Play(ESound::pop,.35,0.,.8); Toon(EToon::Bubbels,FVector(P.x,P.y,P.z+.3),1.); AlbumAsk(TEXT("draaktong"),HomeOthers.Num()?0:-1,-1,.5); }
    Z.bTongue=bTongue;
    if(FVector::Dist2D(Eye,FVector(Bells[2].x,Bells[2].y,0.))>150. || Eye.Z>140.) return;
    // ---- Who jumps.
    std::vector<std::array<double,4>> Others;
    for(const FOther& Mate:HomeOthers) if(Mate.bFoot) Others.push_back({double(1+Mate.Who),Mate.At.X-Base.X,Mate.At.Y-Base.Y,Mate.At.Z-Base.Z});
    if(Game.pet.Visible()) { const Pose D=Game.pet.World(Game); Others.push_back({99.,D.x-Base.X,D.y-Base.Y,D.z-Base.Z}); }
    K.Friends(Others);
    const int Dances=K.dances,Duets=K.duets;
    K.Around(Game,Dt);
    for(const auto& H:K.hits) {
        const double Loud=(H.who==0?.55:.38)*(.55+.45*H.hard); const auto& B=Bells[size_t(H.bell)]; const FVector At=Base+FVector(B.x,B.y,B.top); const FLinearColor C=Pale(Tints[H.bell],.25f);
        const double Tone=FMath::Pow(2.,H.half/12.);
        Sounds.Play(Klank(TEXT("kwal"),ESound::piano_note),Loud,0.,Tone); Sounds.Play(Klank(TEXT("speeldoos"),ESound::piano_note),Loud*.5,0.,Tone*2.); if(H.hard>.5) Sounds.Play(ESound::bubbles,.16*Loud,0.,1.3);
        if(H.who!=0) Sounds.Play(ESound::boing,.18*H.hard,0.,1.1);
        const int Much=H.hard>.6?20:10;
        for(int i=0;i<Much;i++) { const double A=i*2.*PI/Much+Effects.Random.FRandRange(-.2f,.2f), Out=1.55+.2*Effects.Random.FRand();
            Effects.Emit(At+FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,-.25),FVector(FMath::Cos(A)*(.9+H.hard),FMath::Sin(A)*(.9+H.hard),1.2+2.2*H.hard*Effects.Random.FRand()),i%3?C:FLinearColor(.92f,1.f,1.f,.85f),i%3?EIslandMask::Core:EIslandMask::Halo,1.15,i%3?.06:.13,.05,i%3?3.2:-.4); }
        T.KeyGlow->SetLightColor(C); T.KeyGlow->SetRelativeLocation((At+FVector(0.,0.,1.1))*100.); T.Glow=1.;
    }
    if(K.duets!=Duets) for(double Up:{1.,1.2599,1.4983}) Sounds.Play(Klank(TEXT("speeldoos"),ESound::piano_note),.28,0.,Up);
    if(K.dances!=Dances) {
        Sounds.Play(ESound::chime_win,.5); Sounds.Play(ESound::kids_yay,.45); News.Bravo=0.; if(HomeOthers.Num()) { Lore.Confetti=FMath::Max(Lore.Confetti,1.2); Cast2.Cheer=1.6; }
        for(int i=0;i<Kwal::Many;i++) Toon(EToon::Bubbels,Base+FVector(Bells[size_t(i)].x,Bells[size_t(i)].y,Bells[size_t(i)].top+.4),1.6);
        if(K.by==0) AlbumAsk(TEXT("kwallen"),HomeOthers.Num()?0:-1,-1,.7); Z.Next=0.; Z.Step=0;
    }
    // ---- As long as they dance they sing it back, a round of five.
    if(K.dancing>0. && (Z.Next-=Dt)<=0.) { Z.Next=.22; static const int Song[]={0,2,4,2,7,4,9,7,4,2,0,4,7,9,12,9}; Sounds.Play(Klank(TEXT("speeldoos"),ESound::piano_note),.24*FMath::Min(1.,K.dancing),0.,FMath::Pow(2.,Song[Z.Step++%int(UE_ARRAY_COUNT(Song))]/12.)); }
    // ---- What they look like: pressed in and wider, and always breathing a little.
    for(int i=0;i<Kwal::Many;i++) if(auto* One=HomeLife.Kwallen[i].Get()) {
        const auto n=size_t(i); const double Hop=K.wave>=0.?FMath::Max(0.,1.-FMath::Abs(K.wave*Kwal::Many-i-.5)*1.1):0., In=K.deep[n]+.05*FMath::Sin(Game.time*1.7+i*1.3)-.40*Hop;
        const double Tall=FMath::Clamp(1.-.48*In,.42,1.7), Wide=1.+.09*In;
        if(FMath::Abs(Tall-Z.Tall[i])>.002) { Z.Tall[i]=Tall; One->SetRelativeScale3D(FVector(Wide,Wide,Tall)); }
        if(Hop>.9 && !(Z.Hopped&(1<<i))) { Z.Hopped|=1<<i; Sounds.Play(ESound::bubbles,.05,0.,1.2+.1*i); Effects.Emit(Base+FVector(Bells[n].x,Bells[n].y,Bells[n].top+.2),FVector(0.,0.,1.1),Pale(Tints[i],.3f),EIslandMask::Halo,1.4,.16,.12,-.3); }
    }
    if(K.wave<0.) Z.Hopped=0;
}
