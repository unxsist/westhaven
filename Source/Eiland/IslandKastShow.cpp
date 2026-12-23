// The two game boxes as he sees and hears them: one picture of 32 by 24 lights on both screens, drawn dot by dot (IslandKast.cpp), and what a friend at the other box
// tells of himself. The places are the ship's own (FDekView).
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace IslandKastShow
{
    const FVector Ship(LinerX,LinerY,0.);
    constexpr int Dot=6, Across=Kast::Wide*Dot, Down=Kast::High*Dot;                                     // a light is six by six points of the picture, with a dark seam
    constexpr int Steps[Kast::Goal]={0,2,4,7,9,12,14,16};
    double Up(int Half) { return FMath::Pow(2.,Half/12.); }
}

// A friend at a box: where his ride is, the clock of the world, and how far they are (message 5 of `speel`).
void AIslandPilot::KastHeard(const FTouch& What)
{
    Game.kast.Follow(int(What.Seed>>4&1u),What.At.X,What.At.Y,int(FMath::Clamp(What.At.Z,0.,1.e5)),int(FMath::Clamp(What.A,0.f,8.f)));
    if(What.B>.5f) Game.kast.Beam(int(What.Seed>>4&1u));
}

void AIslandPilot::AnimateKast(double Dt)
{
    using namespace IslandKastShow;
    FThuis::FKast& T=Thuiswerk->Kast; Kast& K=Game.kast;
    const double Now=Game.time;
    const int Counts[6]={K.catches,K.bonks,K.launches,K.hens,K.beams,K.world};
    const auto Heard=[&](int i) { return T.bKnown && Dt>0. && Counts[i]!=T.Was[i]; };
    const FVector Eye=Camera->GetComponentLocation()*.01-Ship, Box(K.On()?Kast::BoxX(K.mine):Kast::BoxX(K.lastBy),Kast::ScreenY,Kast::ScreenZ);
    const double Far=FVector::Dist(Eye,Box), Soft=K.On()?1.:K.Played()?.5*FMath::Clamp(1.-(Far-3.)/12.,0.,1.):0.;
    if(bTest) if(const int Which=int(IslandTune(TEXT("kast"),0.)),Want=Which+(K.On()?8:0); Which>0 && Want!=T.Set) { T.Set=Want; K.world=Which-1; K.tau=K.On()?0.:9.; }
    if(Soft>0.) {
        if(Heard(0)) { const int i=(K.caught+Kast::Goal-1)%Kast::Goal; Sounds.Play(ESound::piano_note,.62*Soft,0.,Up(Steps[i])); Sounds.Play(ESound::pop,.28*Soft,0.,1.3+.05*i); }
        if(Heard(3)) Sounds.Play(ESound::hen_cluck,.55*Soft,0.,1.35);
        if(Heard(1)) Sounds.Play(ESound::boing,.13*Soft,0.,1.7);
        if(Heard(4)) Sounds.Play(ESound::whoosh,.22*Soft,0.,2.);
        if(Heard(2)) {
            Sounds.Play(ESound::firework_launch,.4*Soft,0.,1.15); Sounds.Play(ESound::fanfare_hero,.42*Soft); Sounds.Play(ESound::kids_yay,.5*Soft);
            // It does not stay inside the box: the floor of light behind him goes along.
            if(auto& Ring=Game.speel.rings[size_t(K.launches%4)]; true) { Ring.x=Speel::FloorX; Ring.y=Speel::FloorY; Ring.age=0.; Ring.shade=K.world%7; }
            Thuiswerk->Speel.Glowed=1.; Thuiswerk->Speel.GlowAt=FVector(Speel::FloorX,Speel::FloorY,Speel::Ground+1.2); Thuiswerk->Speel.Tint=FLinearColor(1.f,.75f,.05f,1.f);
            if(K.On()) { Cast2.Cheer=1.6; Lore.Confetti=FMath::Max(Lore.Confetti,.9); if(K.launches%4==0) AlbumAsk(TEXT("vloer"),HomeOthers.Num()?0:-1,-1,.9); }
        }
    }
    // ---- What the friend has to know, five times a second, and at once when he reaches up.
    if(Dt>0. && K.On() && HomeOthers.Num() && HomeTold.Num()<16 && (Now>T.NextTell || T.NextTell>Now+1. || Heard(4))) {
        T.NextTell=Now+.2; const Kast::Crew& He=K.crew[size_t(K.mine)];
        HomeTold.Add({FName(TEXT("speel")),5u|uint32(K.mine)<<4,FVector(He.x,K.tau,double(K.world)),float(K.caught),Heard(4) && K.lastBy==K.mine?1.f:0.f});
    }
    FMemory::Memcpy(T.Was,Counts,sizeof(Counts)); T.bKnown=T.bKnown || Dt>0.;
    // ---- The picture: thirty times a second for who plays, less for who walks by.
    if(!T.Glass[0] || Far>22.) return;
    if(!T.Film.IsValid()) {
        auto* Film=UTexture2D::CreateTransient(Across,Down,PF_B8G8R8A8);
        if(!Film) return;
        Film->SRGB=true; Film->Filter=TF_Bilinear; Film->AddressX=Film->AddressY=TA_Clamp; Film->NeverStream=true; Film->UpdateResource();
        T.Film=TStrongObjectPtr<UTexture2D>(Film);
        for(auto* One:T.Glass) if(One) if(auto* Skin=One->CreateDynamicMaterialInstance(0)) Skin->SetTextureParameterValue(TEXT("Map"),Film);
        T.NextDraw=0.;
    }
    if(Dt>0. && Now<T.NextDraw && T.NextDraw<Now+1.) return;
    T.NextDraw=Now+(K.On()?1./30.:1./15.);
    K.Draw();
    auto* Data=static_cast<uint8*>(FMemory::Malloc(Across*Down*4));
    for(int y=0;y<Down;y++) for(int x=0;x<Across;x++) {
        const std::uint8_t* C=Kast::Paint[K.dots[size_t(y/Dot*Kast::Wide+x/Dot)]&15]; const bool bSeam=x%Dot==Dot-1 || y%Dot==Dot-1; const int Part=bSeam?120:256;
        uint8* To=Data+(y*Across+x)*4; To[0]=uint8(C[2]*Part>>8); To[1]=uint8(C[1]*Part>>8); To[2]=uint8(C[0]*Part>>8); To[3]=255;
    }
    auto* Region=new FUpdateTextureRegion2D(0,0,0,0,Across,Down);
    T.Film->UpdateTextureRegions(0,1,Region,Across*4,4,Data,[](uint8* Old,const FUpdateTextureRegion2D* Gone) { FMemory::Free(Old); delete Gone; });
}
