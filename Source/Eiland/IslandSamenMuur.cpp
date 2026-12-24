// The board on the wall of his trophy room: every sticker of "Samen gedaan" (IslandSamenBoek.h), large, with the two of them on it. It hangs
// there from the first one on and is always full: one sticker fills it, thirty stand in rows. Whatever is not done yet is not on it, and
// a new one is stuck on while he looks. Drawn by the same hand as the book on the screen, and only when something changed.
#include "IslandSamenGame.h"
#include "IslandPaint.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
using namespace island;

namespace samenmuur
{
// In metres from the house (Tools/house/upstairs.py, trophy()): between the golden star and the poster on the west wall.
const FVector At{-5.372,-12.05,7.10};
constexpr double Across=3.7, High=1.55, Lip=.09;
constexpr int Wide=1536, Tall=644;
}
using namespace samenmuur;

void AIslandPilot::SamenWall(double Dt)
{
    auto& M=Samen->Muur;
    const FVector Eye=Camera->GetComponentLocation()*.01-FVector(HomeX,HomeY,HomeZ);
    const int Many=SamenDeeds.All(); const bool bNear=Many>0 && FMath::Abs(Eye.X+1.5)<9. && FMath::Abs(Eye.Y+14.)<12. && Eye.Z>3. && Eye.Z<12.;
    if(!bNear) { if(M.bUp) { M.bUp=false; for(auto* One:M.Parts) if(One) One->SetVisibility(false); } return; }
    if(!M.Parts.Num()) {
        const auto Hang=[&](const TCHAR* Path,const FVector& Where,const FVector& Size) {
            auto* One=NewObject<UStaticMeshComponent>(this); One->SetupAttachment(GetRootComponent()); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            One->SetCastShadow(false); One->SetUsingAbsoluteLocation(true); One->SetUsingAbsoluteRotation(true); One->SetUsingAbsoluteScale(true);
            One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Path)); One->RegisterComponent();
            One->SetWorldLocationAndRotation((FVector(HomeX,HomeY,HomeZ)+Where)*100.,FRotator::ZeroRotator); One->SetWorldScale3D(Size); M.Parts.Add(One); return One;
        };
        auto* Sheet1=Hang(TEXT("/Game/House/SM_Foto.SM_Foto"),At,FVector(1.,Across,High)); M.Skin=Sheet1->CreateDynamicMaterialInstance(0);
        M.Cloth=TStrongObjectPtr<UTextureRenderTarget2D>(NewObject<UTextureRenderTarget2D>(this));
        M.Cloth->RenderTargetFormat=RTF_RGBA8_SRGB; M.Cloth->ClearColor=FLinearColor(.93f,.91f,.86f,1.f); M.Cloth->TargetGamma=1.f; M.Cloth->bAutoGenerateMips=true; M.Cloth->Filter=TF_Trilinear;
        M.Cloth->InitAutoFormat(Wide,Tall); M.Cloth->UpdateResourceImmediate(true); M.Shows=-1;
        if(M.Skin) M.Skin->SetTextureParameterValue(TEXT("Picture"),M.Cloth.Get());
    }
    if(!M.bUp) { M.bUp=true; for(auto* One:M.Parts) if(One) One->SetVisibility(true); }
    // Somebody comes in with something new: the board shows itself as it was, and then the new one is stuck on it.
    const bool bLooks=(Eye-At).Size()<7.5 && FVector::DotProduct(Camera->GetForwardVector(),(At-Eye).GetSafeNormal())>.55;
    if(M.Shows<0) { M.Shows=SamenDeeds.fresh && Many>1?Many-1:Many; M.Pop=9.; M.bWet=true; }
    if(M.Shows!=Many && bLooks && (M.Wait+=Dt)>.7) { M.Shows=Many; M.Pop=0.; M.Wait=0.; Sounds.Play(ESound::pop,.5,0.,.8); Sounds.Play(ESound::magic_sparkle,.3,0.,1.25); }
    if(M.Pop<1.2) { M.Pop+=Dt; M.bWet=true; }
    auto* Player=Cast<APlayerController>(GetController()); auto* Hud=Player?Cast<AIslandHUD>(Player->GetHUD()):nullptr;
    if(!M.bWet || !Hud || !Hud->Sheet) return;
    M.bWet=false;
    UCanvas* Cloth=nullptr; FVector2D Size; FDrawToRenderTargetContext Drawing;
    UKismetRenderingLibrary::ClearRenderTarget2D(this,M.Cloth.Get(),M.Cloth->ClearColor);
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,M.Cloth.Get(),Cloth,Size,Drawing);
    if(Cloth) { Hud->SetCanvas(Cloth,nullptr); FSketch(Hud,Cloth,this).SamenBoard(M.Shows,M.Pop); Hud->SetCanvas(nullptr,nullptr); }
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Drawing);
}

void FSketch::SamenBoard(int Shows,double Pop) const
{
    const auto& Book=Pawn->SamenDeeds;
    TArray<int> On; for(int i=0;i<Gedaan::Many;i++) if(Book.stickers[i].has) On.Add(i);
    On.Sort([&](int A,int B) { return Book.stickers[A].order<Book.stickers[B].order; });      // as they came, the newest last
    if(On.Num()>Shows) On.SetNum(FMath::Max(0,Shows));
    // A wooden edge, felt in the colour of the evening, and a string of little flags along the top.
    Rect(Ink(0x7a3b1d),0.,0.,W,H); Rect(Ink(0xa85a2c),6.,6.,W-12.,H-12.); Rect(Ink(0x1d4f9e),20.,20.,W-40.,H-40.); Stamp(Dash::Glow,X0,H*.5,W*1.1,H*1.3,Faded(Lemon,.22));
    static constexpr uint32 Flags[]={0xff5031,0xffd92e,0x5ec576,0x37b8f0,0xff9ecb};
    for(int i=0;i<24;i++) { const double T=(i+.5)/24.,X=20.+(W-40.)*T, Y=30.+14.*FMath::Sin(FMath::Fmod(T*4.,1.)*UE_DOUBLE_PI); Stamp(Dash::Nav,X,Y,30.,30.,Ink(Flags[i%5]),180.); }
    const int N=On.Num(); if(!N) return;
    // So many beside each other that they are as large as can be.
    const double Bw=W-70., Bh=H-104., Top=68.; int Row=1; double Cell=0.;
    for(int c=1;c<=N;c++) { const double Is=FMath::Min(Bw/c,Bh/FMath::DivideAndRoundUp(N,c)); if(Is>Cell+.01) { Cell=Is; Row=c; } }
    const int Rows=FMath::DivideAndRoundUp(N,Row); const double Cw=Bw/Row, Ch=Bh/Rows;
    for(int i=0;i<N;i++) {
        const int R=i/Row, In=FMath::Min(Row,N-R*Row), Seed=On[i]*37+11; const bool bNew=i==N-1 && Pop<1.2;
        const double X=X0+(i%Row-(In-1)*.5)*Cw+((Seed%7)-3)*Cell*.012, Y=Top+(R+.5)*Ch+((Seed%5)-2)*Cell*.014, D=Cell*.84*(bNew?FMath::Min(1.,Pop*5.)*(1.+.5*FMath::Exp(-Pop*6.)*FMath::Cos(Pop*20.)):1.);
        if(bNew) Stamp(Dash::Glow,X,Y,D*2.6,D*2.6,Faded(Lemon,.8*(1.-Pop/1.2)));
        Sticker(On[i],Book.stickers[On[i]],X,Y,D,true);
    }
}
