// The hopscotch on his roof as he sees and hears it: the plate under his foot sinks and lights, stars jump out of it in its colour, every square a note higher, and the sun
// throws him up with a somersault. The rules are in IslandHinkel.cpp, the plates in Tools/house/hinkel.py.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

using namespace island;

namespace IslandHinkelShow
{
    const FLinearColor Tints[Hinkel::Squares]={{.81f,.05f,.03f},{.92f,.22f,.01f},{1.f,.62f,.03f},{.09f,.48f,.06f},{.01f,.39f,.36f},{.03f,.33f,.74f},{.07f,.12f,.67f},{.25f,.09f,.58f},{.69f,.09f,.35f},{1.f,.54f,.01f}};
}

void AIslandPilot::AnimateHinkel(double Dt)
{
    using namespace IslandHinkelShow;
    auto& T=*Thuiswerk; auto& Z=T.Hink; Hinkel& H=Z.H;
    if(!Z.Plates[0] || Dt<=0.) return;
    const FVector Eye=Camera->GetComponentLocation()*.01-T.Base;
    if(FVector::Dist2D(Eye,FVector(Hinkel::X,Hinkel::Y0+3.5,0.))>45.) return;
    std::vector<std::array<double,4>> Others;
    for(const FOther& Mate:HomeOthers) if(Mate.bFoot) Others.push_back({double(1+Mate.Who),Mate.At.X-T.Base.X,Mate.At.Y-T.Base.Y,Mate.At.Z-T.Base.Z});
    if(Game.pet.Visible()) { const Pose D=Game.pet.World(Game); Others.push_back({99.,D.x-T.Base.X,D.y-T.Base.Y,D.z-T.Base.Z}); }
    H.Friends(Others);
    const int Throws=H.throws,Rounds=H.rounds,Feasts=H.feasts;
    H.Around(Game,Dt);
    // ---- Every step a note and stars in the colour of its square.
    for(const auto& S:H.steps) {
        const double Loud=S.who==0?.6:S.who==99?.25:.4; const auto& Q=Hinkel::At[S.square]; const FVector At=T.Base+FVector(Q.x,Q.y,Hinkel::Floor);
        Sounds.Play(ESound::piano_note,Loud,0.,FMath::Pow(2.,S.half/12.)); if(S.right) Sounds.Play(Klank(TEXT("speeldoos"),ESound::piano_note),Loud*.4,0.,FMath::Pow(2.,S.half/12.));
        const FLinearColor Tint=Tints[S.square], Pale(FMath::Lerp(Tint.R,1.f,.3f),FMath::Lerp(Tint.G,1.f,.3f),FMath::Lerp(Tint.B,1.f,.3f),1.f);
        for(int i=0;i<12;i++) { const double A=i*PI/6.+Effects.Random.FRandRange(-.2f,.2f); Effects.Emit(At+FVector(FMath::Cos(A)*.44,FMath::Sin(A)*.44,.04),FVector(FMath::Cos(A)*.7,FMath::Sin(A)*.7,1.5+1.1*Effects.Random.FRand()),Pale,EIslandMask::Core,.75,.045,0.,3.4); }
        T.KeyGlow->SetLightColor(Pale); T.KeyGlow->SetRelativeLocation((At+FVector(0.,0.,.7))*100.); T.Glow=1.;
    }
    // ---- The sun.
    if(H.throws!=Throws) {
        const bool bHis=H.by==0; const double Loud=bHis?1.:.6; const auto& Q=Hinkel::At[Hinkel::Squares-1]; const FVector At=T.Base+FVector(Q.x,Q.y,Hinkel::Floor+.1);
        Sounds.Play(ESound::boing,.5*Loud,0.,H.whole?.85:1.1); Z.Bounce=0.;
        if(H.rounds!=Rounds) {
            Sounds.Play(ESound::chime_star,.4*Loud); Sounds.Play(ESound::kids_yay,.5*Loud,0.,1.1); Toon(EToon::Glitter,At+FVector(0.,0.,.5),1.1);
            for(int i=0;i<40;i++) { const double A=i*2.39996,Out=.4+1.5*Effects.Random.FRand(); const FLinearColor C=Tints[i%Hinkel::Squares]; Effects.Emit(At,FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,4.+3.4*Effects.Random.FRand()),FLinearColor(FMath::Lerp(C.R,1.f,.25f),FMath::Lerp(C.G,1.f,.25f),FMath::Lerp(C.B,1.f,.25f),1.f),EIslandMask::Core,1.5,.06,.1,6.4); }
            if(bHis) AlbumAsk(TEXT("hinkel"),HomeOthers.Num()?0:-1,-1,.55);
        }
        if(H.feasts!=Feasts) { Lore.Confetti=FMath::Max(Lore.Confetti,1.2); Cast2.Cheer=1.6; Sounds.Play(ESound::chime_win,.5); }
    }
    Z.Bounce+=Dt;
    // ---- The plates: lit by a foot, or for a moment by the light that runs over them.
    for(int i=0;i<Hinkel::Squares;i++) if(auto* One=Z.Plates[i]) {
        const double Foot=H.lit[size_t(i)], Runs=H.wave>=0.?FMath::Max(0.,1.-FMath::Abs(H.wave*Hinkel::Squares-i-.5)*.9):0.;
        const bool bOn=Foot>.12 || Runs>.35;
        if(bOn!=Z.bOn[i]) { Z.bOn[i]=bOn; if(Z.Slot[i]>=0) One->SetMaterial(Z.Slot[i],bOn?T.Bright.Get():T.Dull.Get()); }
        double Deep=-.010*Foot, Big=1.+.05*Foot+.03*Runs; if(i==Hinkel::Squares-1) { const double B=FMath::Exp(-Z.Bounce*4.)*FMath::Cos(Z.Bounce*19.); Big+=.14*B; }
        if(FMath::Abs(Big-Z.Big[i])>.0005) { Z.Big[i]=Big; const auto& Q=Hinkel::At[i]; One->SetRelativeLocation((T.Base+FVector(Q.x,Q.y,Hinkel::Floor+Deep))*100.); One->SetRelativeScale3D(FVector(Big,Big,1.)); }
    }
}
