// The mirrors in and on his ride show what is really behind him: the road, whoever drives there, and in the one in the middle
// his friend, his dog and his own face. One small picture at a time, without shadows or light that bounces about, a few times
// a second, and only of a glass that he can see at this moment. It is taken before the picture is brought to the brightness of
// the day, so the glass is as bright as the world around it. How far away everything is comes along (alpha): the surface
// (M_CabinSpiegel, Tools/ImportCabin.py) draws the dark inside of the car around the back window with it.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

using namespace island;

namespace mirrorshow
{
FVector Cm(const seat::Point& P) { return FVector(P.x,P.y,P.z)*100.; }
// Its axis points at who looks at it, up is up.
FQuat Facing(const FVector& Normal)
{
    const FVector N=Normal.GetSafeNormal(), R=(FVector::YAxisVector-N*(N|FVector::YAxisVector)).GetSafeNormal();
    return FMatrix(R,N^R,N,FVector::ZeroVector).ToQuat();
}
// How wide it looks (half, as a tangent), how far before the glass the lens stands, and which way: a little down, and on a door a little out.
struct FLens { double Half,Ahead,Down,Out; int Pixels; double Rate; };
constexpr FLens Lenses[2]={{.62,40.,.045,0.,640,12.},{.40,6.,.06,.13,320,6.}};
TAutoConsoleVariable<int32> MirrorsOn(TEXT("eiland.Spiegels"),1,TEXT("0: the mirrors keep their last picture, to measure what they cost"));
}

void AIslandPilot::MirrorBuild(USceneComponent* Frame,USceneComponent* Root)
{
    using namespace mirrorshow;
    auto& S=SeatShow;
    const seat::Cabin& C=OwnSeat.cabin;
    const auto Find=[&](const TCHAR* Name) -> UObject* { for(const auto& Each:SeatKeep) if(Each && Each->GetName()==Name) return Each.Get(); return nullptr; };
    auto* Skin=::Cast<UMaterialInterface>(Find(TEXT("M_CabinSpiegel")));
    auto* Sheet=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    S.bFace=false;
    static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("GeenSpiegels"));      // to measure what they cost
    if(!Skin || !Sheet || bOff) return;
    for(int k=0;k<3;k++) {
        const auto& G=C.mirror[k];
        if(G.wide<.02 || G.tall<.02) continue;
        const FLens& L=Lenses[G.side?1:0];
        auto* Eye=MirrorEye[k].Get();
        const int High=FMath::Clamp(8*FMath::RoundToInt(L.Pixels*G.tall/G.wide/8.),64,L.Pixels);
        if(!Eye) {
            Eye=NewObject<USceneCaptureComponent2D>(this);
            Eye->bCaptureEveryFrame=false; Eye->bCaptureOnMovement=false; Eye->bAlwaysPersistRenderingState=true;
            Eye->CaptureSource=ESceneCaptureSource::SCS_SceneColorSceneDepth;
            Eye->PostProcessBlendWeight=0.f; Eye->LODDistanceFactor=2.f;
            auto& Flags=Eye->ShowFlags;
            Flags.SetLumenGlobalIllumination(false); Flags.SetLumenReflections(false); Flags.SetDynamicShadows(false); Flags.SetVolumetricFog(false);
            Flags.SetAmbientOcclusion(false); Flags.SetScreenSpaceReflections(false); Flags.SetDistanceFieldAO(false); Flags.SetContactShadows(false);
            Flags.SetMotionBlur(false); Flags.SetDepthOfField(false); Flags.SetBloom(false); Flags.SetLensFlares(false); Flags.SetEyeAdaptation(false); Flags.SetTemporalAA(false); Flags.SetCloud(false);
            Eye->RegisterComponent();
            MirrorEye[k]=Eye;
        }
        if(!Eye->TextureTarget || Eye->TextureTarget->SizeX!=L.Pixels || Eye->TextureTarget->SizeY!=High) {
            auto* Film=NewObject<UTextureRenderTarget2D>(this);
            Film->RenderTargetFormat=RTF_RGBA16f; Film->ClearColor=FLinearColor::Black; Film->Filter=TF_Bilinear; Film->AddressX=TA_Clamp; Film->AddressY=TA_Clamp;
            Film->InitAutoFormat(L.Pixels,High); Film->UpdateResourceImmediate(true);
            Eye->TextureTarget=Film;
        }
        // His ride itself is not in the picture: the lens would sit in the middle of it. In a bus the one in the middle does show the inside:
        // without it all those people sat on their chairs in the air, over the road.
        const auto* Rows=!G.side && (S.Id==TEXT("LionsCity") || S.Id==TEXT("Schoolbus"))?S.In.Get():nullptr;
        Eye->HiddenComponents.Reset();
        for(USceneComponent* From:{Root,Frame}) if(From) {
            TArray<USceneComponent*> Under; From->GetChildrenComponents(true,Under); Under.Add(From);
            for(auto* Each:Under) if(auto* Part=::Cast<UPrimitiveComponent>(Each); Part && Part!=Rows) Eye->HiddenComponents.AddUnique(Part);
        }
        const FVector N=Cm(G.normal).GetSafeNormal();
        auto* Coat=UMaterialInstanceDynamic::Create(Skin,this); SeatKeep.Add(Coat);
        Coat->SetTextureParameterValue(TEXT("Picture"),Eye->TextureTarget);
        Coat->SetScalarParameterValue(TEXT("Shape"),float(G.wide/G.tall));
        Coat->SetScalarParameterValue(TEXT("Round"),G.side?.34f:.62f);
        Coat->SetScalarParameterValue(TEXT("Closed"),!G.side && C.hang.z>.01?1.f:0.f);
        if(G.housing) if(auto* Case=::Cast<UStaticMesh>(Find(TEXT("SM_Spiegel"))))        // and the lens stands behind it: a mirror never shows its own housing
            if(auto* Shell=SeatPiece(Frame,Case,FTransform(Facing(N),Cm(G.mid),FVector(G.wide/.22)))) { Shell->bHiddenInSceneCapture=true; Shell->MarkRenderStateDirty(); }
        if(auto* Glass=SeatPiece(Frame,Sheet,FTransform(Facing(N),Cm(G.mid)+N*.35,FVector(G.wide,G.tall,1.)))) {
            Glass->SetMaterial(0,Coat); Glass->SetCastShadow(false); Glass->bAffectDynamicIndirectLighting=false;
            Glass->bHiddenInSceneCapture=true; Glass->MarkRenderStateDirty();
            S.Mirror[k].Glass=Glass; S.Mirror[k].Since=9.;
            if(!G.side) S.bFace=true;
        }
    }
}

void AIslandPilot::MirrorShow(double Dt)
{
    using namespace mirrorshow;
    auto& S=SeatShow;
    auto* Frame=S.Frame.Get();
    if(!Frame || !Camera) return;
    // What he can see of them now, with the lens of the picture before this one.
    FVector2D Screen(1720.,720.);
    if(GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Screen);
    const double Up=FMath::Tan(FMath::DegreesToRadians(double(Camera->FieldOfView)*.5))*9./16., Side=Up*(Screen.Y>1.?Screen.X/Screen.Y:16./9.);
    const FTransform Lens(Camera->GetComponentQuat(),Camera->GetComponentLocation());
    // Every picture of a mirror costs a part of the whole world once more: standing still, when little moves in it, they come half as often.
    const double Busy=FMath::Clamp(.5+FMath::Abs(Game.Player().speed)/12.,.5,1.);
    int Due=-1; double Longest=0.;
    for(int k=0;k<3;k++) {
        auto& M=S.Mirror[k];
        const auto* Glass=M.Glass.Get();
        if(!Glass) continue;
        M.Since+=Dt;
        const auto& G=OwnSeat.cabin.mirror[k];
        const FVector At=Lens.InverseTransformPosition(Glass->GetComponentLocation());
        const double Half=FMath::Max(G.wide,G.tall)*50.;
        if(At.X<5. || FMath::Abs(At.Y)-Half>At.X*Side*1.04 || FMath::Abs(At.Z)-Half>At.X*Up*1.04) continue;
        const double Late=M.Since*Lenses[G.side?1:0].Rate*Busy;
        if(Late>=1. && Late>Longest) { Longest=Late; Due=k; }
    }
    auto* Eye=Due<0?nullptr:MirrorEye[Due].Get();
    if(!Eye) return;
    const auto& G=OwnSeat.cabin.mirror[Due];
    const FLens& L=Lenses[G.side?1:0];
    S.Mirror[Due].Since=0.;
    const FTransform Ride=Frame->GetComponentTransform();
    const FVector From=Cm(G.mid)+FVector(L.Ahead,0.,0.), To(-1.,L.Out*G.side,-L.Down);
    Eye->FOVAngle=float(2.*FMath::RadiansToDegrees(FMath::Atan(L.Half)));
    Eye->SetWorldLocationAndRotation(Ride.TransformPosition(From),FRotationMatrix::MakeFromXZ(Ride.TransformVectorNoScale(To),Ride.TransformVectorNoScale(FVector::UpVector)).ToQuat());
    if(!MirrorsOn.GetValueOnGameThread()) return;
    Eye->CaptureSceneDeferred();
    MirrorShots++;
}
