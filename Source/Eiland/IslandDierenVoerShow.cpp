// The crate with apples beside the stable, and the apple he takes out of it: in his hand, through the air, on the grass, and for a moment in the
// mouth of whoever got it (IslandDierenVoer.cpp says where). Models: Tools/dieren/spullen.py.
#include "IslandGame.h"
#include "IslandDierenWild.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

using namespace island;

struct FDierAppel
{
    UInstancedStaticMeshComponent *Kist=nullptr,*Appel=nullptr; bool bTried=false,bStaat=false,bWas=false,bStil=false; int Gegeten=0; double Bek=9.,Draai=0.,KX=0.,KY=0.; FTransform Was;
};

void AIslandPilot::DierenAppel(double Dt)
{
    if(!DierAppel) DierAppel=MakeShared<FDierAppel>();
    auto& S=*DierAppel; const auto& D=Game.dieren;
    if(!S.bTried) { if(!D.awake) return; S.bTried=true; S.Kist=DierDing(TEXT("krat"),40000.f); S.Appel=DierDing(TEXT("appel"),16000.f); S.Gegeten=D.gegeten; }
    if(Dt<=0. && S.bStil) return;
    S.bStil=Dt<=0.;                                    // once more in the pause: then it lies still and does not stay smeared
    if(S.Kist) { double X=0.,Y=0.,Z=0.,Yaw=0.; if(D.Kist(X,Y,Z,&Yaw) && (!S.bStaat || FMath::Abs(X-S.KX)+FMath::Abs(Y-S.KY)>.1)) { S.bStaat=true; S.KX=X; S.KY=Y; S.Kist->UpdateInstanceTransform(0,FTransform(FRotator(0.,FMath::RadiansToDegrees(Yaw),0.),FVector(X,Y,Z)*100.),true,true,true); S.Kist->SetVisibility(true); } }
    if(!S.Appel) return;
    // Where is it? In the air or in the grass; in his hand; or between the teeth of the last one that got it.
    S.Bek+=Dt; if(D.gegeten!=S.Gegeten) { S.Gegeten=D.gegeten; S.Bek=0.; }
    FTransform Nu; bool bShow=false; const Pose& P=Game.fleet[Foot];
    const bool bAap=D.laatst>=Dieren::Wilde && D.wild->alle[size_t(D.laatst-Dieren::Wilde)].volk==int(Dieren::Wild::Volk::Aap);
    if(D.worp.er) {
        S.Draai+=D.worp.ligt?0.:Dt*520.; Nu=FTransform(FRotator(D.worp.ligt?74.:S.Draai,35.,0.),FVector(D.worp.x,D.worp.y,D.worp.z)*100.); bShow=true;
    } else if(D.laatst>=0 && S.Bek<(bAap?4.2:.75)) {
        const dino::V3 M=D.laatst>=Dieren::Wilde?D.wild->alle[size_t(D.laatst-Dieren::Wilde)].body.Mouth():D.all[size_t(D.laatst)].body.Mouth(); const double Heel=bAap?FMath::Clamp(1.4-S.Bek*.3,.25,1.):1.-.5*S.Bek/.75;
        Nu=FTransform(FRotator(20.,40.,0.),FVector(M.x,M.y,M.z)*100.,FVector(Heel)); bShow=D.laatst>=Dieren::Wilde || Dieren::Van(D.laatst).body!=dino::Breed::Count;
    } else if(const auto& H=D.wild->hapje;H.maat>0.) {                     // a toucan throws it up and catches it
        S.Draai+=Dt*300.; Nu=FTransform(FRotator(S.Draai,20.,0.),FVector(H.x,H.y,H.z)*100.,FVector(.62*H.maat)); bShow=true;
    } else if(D.appel>0. && Game.active==Foot && !bDress && !bGarage && !D.Busy()) {
        const FVector Voor(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.),Zij(-Voor.Y,Voor.X,0.); const double V=FMath::Abs(P.speed),Zwaai=FMath::Sin(Game.time*FMath::Clamp(3.+V*1.6,3.,13.))*FMath::Clamp(V*.012,.004,.05);
        if(D.Reikt()) { const dino::V3 H=D.Hand(); Nu.SetLocation(FVector(H.x,H.y,H.z)*100.); } else Nu.SetLocation((FVector(P.x,P.y,P.z)+Voor*.30+Zij*.19+FVector(0.,0.,.70+Zwaai))*100.);
        if(FVector Grip,Axis; HeroGrip(Grip,Axis)) Nu.SetLocation(Grip+Axis*3.6);          // on the palm that is drawn
        Nu.SetRotation(FRotator(0.,FMath::RadiansToDegrees(P.yaw),8.).Quaternion()); Nu.SetScale3D(FVector(.62+.38*D.appel)); bShow=true;
    }
    if(S.Appel->IsVisible()!=bShow) S.Appel->SetVisibility(bShow);
    if(!bShow) { S.bWas=false; return; }
    if(S.bWas && !D.worp.er) { const FVector Er=S.Was.GetLocation(),Heen=Nu.GetLocation(); if(FVector::DistSquared(Er,Heen)<14400.) Nu.SetLocation(FMath::Lerp(Er,Heen,1.-FMath::Exp(-22.*Dt))); }        // from the walk into his outstretched hand, and into the mouth, without a jump
    if(!S.bWas) S.Was=Nu;
    S.Appel->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Nu},TArray<FTransform>{S.Was},true,false,true); S.Was=Nu; S.bWas=true;
}
