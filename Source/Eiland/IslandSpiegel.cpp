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
bool Off() { static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("GeenSpiegels")); return bOff; }      // to measure what they cost
}

// Without a ride (the waking, IslandReady.cpp): the lenses take their first pictures where the camera is now, behind the curtain, and the
// glass, the dials and the wipers of a cabin hang before it. The first picture a mirror ever took held up the whole game for fourteen
// seconds: it needs things of the card that nothing else on the island asks for, and those were only made at that moment.
void AIslandPilot::MirrorBuild(USceneComponent* Frame,USceneComponent* Root)
{
    using namespace mirrorshow;
    auto& S=SeatShow;
    const auto Lens=[&](int k,const FLens& L,int High) {
        auto* Eye=MirrorEye[k].Get();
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
        return Eye;
    };
    if(!Frame) {
        static TWeakObjectPtr<USceneComponent> Tray; static uint32 Laid=0;
        if(!bWaking || !Camera) {
            if(auto* Old=Tray.Get()) { TArray<USceneComponent*> Under; Old->GetChildrenComponents(true,Under); for(auto* Each:Under) if(IsValid(Each)) Each->DestroyComponent(); Old->DestroyComponent(); }
            Tray.Reset(); return;
        }
        if(!Off()) for(int k=0;k<2;k++) {
            auto* Eye=Lens(k,Lenses[k],k?256:192);
            Eye->FOVAngle=float(2.*FMath::RadiansToDegrees(FMath::Atan(Lenses[k].Half)));
            Eye->SetWorldLocationAndRotation(Camera->GetComponentLocation(),FRotator(0.,Camera->GetComponentRotation().Yaw+180.*k,0.).Quaternion());
            if(MirrorsOn.GetValueOnGameThread()) Eye->CaptureSceneDeferred();
        }
        if(!Tray.IsValid()) {
            auto* Holds=NewObject<USceneComponent>(this);
            Holds->SetupAttachment(Camera); Holds->SetMobility(EComponentMobility::Movable); Holds->SetRelativeLocation(FVector(130.,0.,-25.)); Holds->RegisterComponent();
            Tray=Holds;
        }
        struct FThing { const TCHAR *Shape,*Coat; };
        static const FThing Things[]={{TEXT("Plane"),TEXT("M_CabinGlass")},{TEXT("Plane"),TEXT("M_CabinDials")},{TEXT("Cube"),TEXT("M_CabinPlain")},{TEXT("Plane"),TEXT("M_CabinSpiegel")},
            {TEXT("SM_Spiegel"),nullptr},{TEXT("SM_Poppetje"),nullptr},{TEXT("SM_Klokhuis"),nullptr},{TEXT("SM_Botskussen"),nullptr}};
        const auto Fetched=[&](const TCHAR* Name) -> UObject* { for(const auto& Each:Cupboard) if(Each && Each->GetName()==Name) return Each.Get(); return nullptr; };
        for(int i=0;i<int(UE_ARRAY_COUNT(Things));i++) if(!(Laid&(1u<<i))) {
            const FThing& T=Things[i];
            auto* Shape=T.Coat?LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),T.Shape,T.Shape)): ::Cast<UStaticMesh>(Fetched(T.Shape));
            auto* Coat=T.Coat?::Cast<UMaterialInterface>(Fetched(T.Coat)):nullptr;
            if(!Shape || (T.Coat && !Coat)) continue;                                    // still on its way: the next picture then
            Laid|=1u<<i;
            const double Size=16./FMath::Max(1.,2.*double(Shape->GetBounds().SphereRadius));
            auto* Part=SeatPiece(Tray.Get(),Shape,FTransform(Facing(FVector(-1.,0.,.2)),FVector(0.,(i-3.5)*18.,0.),FVector(Size)));
            if(!Part) continue;
            if(Coat) {
                auto* Own=UMaterialInstanceDynamic::Create(Coat,this);
                if(i==3 && MirrorEye[0].IsValid()) Own->SetTextureParameterValue(TEXT("Picture"),MirrorEye[0]->TextureTarget);
                Part->SetMaterial(0,Own); Part->bHiddenInSceneCapture=true; Part->MarkRenderStateDirty();
            }
            Part->SetHiddenInGame(false);
        }
        return;
    }
    const seat::Cabin& C=OwnSeat.cabin;
    const auto Find=[&](const TCHAR* Name) -> UObject* { for(const auto& Each:SeatKeep) if(Each && Each->GetName()==Name) return Each.Get(); return nullptr; };
    auto* Skin=::Cast<UMaterialInterface>(Find(TEXT("M_CabinSpiegel")));
    auto* Sheet=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    S.bFace=false;
    if(!Skin || !Sheet || Off()) return;
    for(int k=0;k<3;k++) {
        const auto& G=C.mirror[k];
        if(G.wide<.02 || G.tall<.02) continue;
        const FLens& L=Lenses[G.side?1:0];
        auto* Eye=Lens(k,L,FMath::Clamp(8*FMath::RoundToInt(L.Pixels*G.tall/G.wide/8.),64,L.Pixels));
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
