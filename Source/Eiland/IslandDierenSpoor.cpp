// What the feet of the animals leave behind: three toes of a dinosaur, a paw, a hoof, and the big round foot of an elephant, each where
// that foot really came down (dino::Body, falls). In the snow it is a bed with a rim, the way his own shoes make one (Tools/kerst/sporen.py);
// the shapes are made here, so there is nothing to import. On sand and earth the sheet with tracks takes it over (IslandSporen.cpp), if that is there.
#include "IslandGame.h"
#include "IslandDierenWild.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

using namespace island;
using DierWild=Dieren::Wild;

namespace dierspoor
{
enum Vorm { Klauw,Hoef,Gespleten,Rond,Drieteen,Vormen };
constexpr int Room=300, Eigen=Dieren::Count, Wezens=Eigen+DierWild::Meest+DierWild::Vogels;
struct FVoet { Vorm Hoe; double Lang; };            // which shape, and how long a foot is at its own size (metres); 0 leaves nothing
FVoet Van(dino::Breed B)
{
    using D=dino::Breed;
    switch(B) {
    case D::Rex: return {Drieteen,1.10};
    case D::Tric: return {Rond,.50};
    case D::Stego: return {Rond,.52};
    case D::Lang: return {Rond,1.05};
    case D::Klein: return {Drieteen,.25};
    case D::Baby: return {Drieteen,.20};
    case D::Paard: return {Hoef,.17};
    case D::Olifant: return {Rond,.44};
    case D::Beer: return {Klauw,.32};
    case D::Lama: return {Gespleten,.12};
    case D::Draak: return {Drieteen,.46};
    case D::Vos: return {Klauw,.085};
    case D::Hert: return {Gespleten,.11};
    case D::Otter: return {Klauw,.08};
    case D::Welp: return {Klauw,.05};
    case D::Kalf: return {Gespleten,.07};
    case D::Pinguin: return {Drieteen,.13};
    case D::Ooievaar: return {Drieteen,.15};
    case D::Zebra: return {Hoef,.15};
    case D::Giraf: return {Gespleten,.24};
    case D::Leeuw: case D::Leeuwin: return {Klauw,.18};
    case D::Leeuwwelp: return {Klauw,.10};
    case D::Konijn: return {Klauw,.05};
    case D::Krokodil: return {Klauw,.22};
    case D::Aap: return {Klauw,.10};
    case D::Eend: return {Drieteen,.08};
    case D::Flamingo: return {Drieteen,.12};
    case D::Toekan: return {Drieteen,.06};
    default: return {Klauw,0.};
    }
}

// One print, a metre long, its toes towards +x.
struct FKuil
{
    FMeshDescription Desc;
    FStaticMeshAttributes Parts{Desc};
    FPolygonGroupID Whole;
    explicit FKuil(FName Slot)
    {
        Parts.Register();
        Parts.GetVertexInstanceUVs().SetNumChannels(1);
        Whole=Desc.CreatePolygonGroup();
        Parts.GetPolygonGroupMaterialSlotNames()[Whole]=Slot;
    }
    void Punt(TArray<FVertexInstanceID>& Out,const FVector& At,const FVector& N,const FLinearColor& C)
    {
        const FVertexID Point=Desc.CreateVertex();
        Parts.GetVertexPositions()[Point]=FVector3f(At*100.);
        const FVertexInstanceID Id=Desc.CreateVertexInstance(Point);
        Parts.GetVertexInstanceNormals()[Id]=FVector3f(N);
        Parts.GetVertexInstanceTangents()[Id]=FVector3f(FVector::CrossProduct(FVector(.02,1.,.01),N).GetSafeNormal());
        Parts.GetVertexInstanceBinormalSigns()[Id]=1.f;
        Parts.GetVertexInstanceUVs().Set(Id,0,FVector2f(float(At.X),float(At.Y)));
        Parts.GetVertexInstanceColors()[Id]=FVector4f(C);
        Out.Add(Id);
    }
    // A bed inside an outline round `Mid`, with the snow that was pushed aside round it; its outer edge goes just under the ground.
    void Bed(const TArray<FVector2D>& Lijn,const FVector2D& Mid,double Draai,double Hoog,double Breed)
    {
        static const FLinearColor Diep(FColor(0x8e,0xa6,0xcf)),Wand(FColor(0xa9,0xbd,0xdd)),Rand(FColor(0xff,0xff,0xff)),Vlak(FColor(0xfb,0xfc,0xff));
        constexpr int Ringen=7; const double Laag=.018;
        const double Deel[Ringen]={.02,.62,.90,1.,1.,1.,1.},Meer[Ringen]={0.,0.,0.,.004*Breed,.022*Breed,.050*Breed,.098*Breed},Z[Ringen]={Laag,Laag,Laag+.003,Hoog*.62,Hoog,Hoog*.72,-.060};
        const FLinearColor Kleur[Ringen]={Diep,Diep,Diep,Wand,Rand,Rand,Vlak};
        const int N=Lijn.Num(); const double C=FMath::Cos(Draai),S=FMath::Sin(Draai);
        TArray<FVertexInstanceID> Id;
        const auto Op=[&](int i,int k) { const FVector2D P=Lijn[(i+N)%N],U=P.GetSafeNormal(),Q=P*Deel[k]+U*Meer[k]; return FVector(Mid.X+Q.X*C-Q.Y*S,Mid.Y+Q.X*S+Q.Y*C,Z[k]); };
        for(int i=0;i<N;i++) for(int k=0;k<Ringen;k++) {
            const FVector Uit=Op(i,FMath::Min(k+1,Ringen-1))-Op(i,FMath::Max(k-1,0)),Om=Op(i+1,k)-Op(i-1,k);
            FVector Nm=FVector::CrossProduct(Uit,Om).GetSafeNormal(); if(Nm.Z<0.) Nm=-Nm;
            Punt(Id,Op(i,k),Nm.IsNearlyZero()?FVector::UpVector:Nm,Kleur[k]);
        }
        const auto Drie=[&](int A,int B,int D) {
            const auto At=[&](int I) { return FVector(Parts.GetVertexPositions()[Desc.GetVertexInstanceVertex(Id[I])]); };
            FVertexInstanceID T[3]={Id[A],Id[B],Id[D]};
            if(FVector::CrossProduct(At(D)-At(A),At(B)-At(A)).Z<0.) Swap(T[1],T[2]);
            Desc.CreateTriangle(Whole,MakeArrayView(T,3));
        };
        for(int i=0;i<N;i++) for(int k=0;k+1<Ringen;k++) { const int A=i*Ringen+k,B=((i+1)%N)*Ringen+k; Drie(A,A+1,B+1); Drie(A,B+1,B); }
    }
};
// An egg: half as long as A, half as wide as B; `Spits` makes the front end pointed.
TArray<FVector2D> Ei(double A,double B,int N,double Spits=0.,double Hap=0.)
{
    TArray<FVector2D> Uit;
    for(int i=0;i<N;i++) { const double T=2.*PI*i/N,C=FMath::Cos(T),K=1.-Hap*FMath::Exp(-FMath::Square((T-PI)/.42)); Uit.Add(FVector2D(C*A*K,FMath::Sin(T)*B*(1.-Spits*FMath::Pow(FMath::Max(0.,C),2.)))); }
    return Uit;
}

UStaticMesh* Maak(int Welke,UMaterialInterface* Sneeuw)
{
    const FName Slot(TEXT("spoor")); FKuil K(Slot);
    switch(Welke) {
    case Klauw:
        K.Bed(Ei(.20,.29,16),FVector2D(-.20,0.),0.,.075,.55);
        for(double E:{-1.,1.}) { K.Bed(Ei(.135,.085,11,.35),FVector2D(.13,.29*E),.42*E,.050,.32); K.Bed(Ei(.15,.088,11,.35),FVector2D(.33,.105*E),.10*E,.050,.32); }
        break;
    case Hoef:
        K.Bed(Ei(.50,.46,22,0.,.36),FVector2D(0.,0.),0.,.10,.85);
        break;
    case Gespleten:
        for(double E:{-1.,1.}) K.Bed(Ei(.48,.155,15,.55),FVector2D(.02,.185*E),-.10*E,.085,.42);
        break;
    case Rond:
        K.Bed(Ei(.43,.42,24),FVector2D(-.07,0.),0.,.075,.80);
        for(int i=0;i<4;i++) { const double W=(i-1.5)*.46; K.Bed(Ei(.075,.085,9),FVector2D(-.07+.525*FMath::Cos(W),.52*FMath::Sin(W)),W,.045,.24); }
        break;
    default:
        K.Bed(Ei(.17,.155,14),FVector2D(-.30,0.),0.,.070,.50);
        K.Bed(Ei(.30,.090,16,.72),FVector2D(.20,0.),0.,.060,.38);
        for(double E:{-1.,1.}) K.Bed(Ei(.25,.080,15,.72),FVector2D(.07,.235*E),.62*E,.060,.36);
        break;
    }
    auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Mesh->NeverStream=true;
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Sneeuw,Slot)); Mesh->GetStaticMaterials().Last().UVChannelData=FMeshUVChannelInfo(1.f);      // or the engine complains at every start (StaticMesh.cpp 5282)
    UStaticMesh::FBuildMeshDescriptionsParams How;
    How.bFastBuild=true; How.bMarkPackageDirty=false; How.bBuildSimpleCollision=false; How.bCommitMeshDescription=false;
    Mesh->BuildFromMeshDescriptions({&K.Desc},How);
    return Mesh;
}
}

struct FDierSpoor
{
    UInstancedStaticMeshComponent* Rij[dierspoor::Vormen]{}; int Volgend[dierspoor::Vormen]{}; int Passen[dierspoor::Wezens]; bool bOn=false, bMis=false;
    FDierSpoor() { for(int& P:Passen) P=-1; }
};

void AIslandPilot::DierenSpoor(double Dt)
{
    using namespace dierspoor;
    if(!DierSpoor) DierSpoor=MakeShared<FDierSpoor>();
    auto& S=*DierSpoor; const auto& D=Game.dieren;
    if(Dt<=0. || S.bMis) return;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    // The snow is gone, and so are the prints. High up in the mountains it always lies.
    const bool bAll=D.awake && !bGarage && !bDress,bAny=bAll && FMath::Max(Game.weather.white,Snowfield(Eye.X,Eye.Y,Eye.Z-2.))>.3;
    if(bAny!=S.bOn) {
        S.bOn=bAny; for(int& P:S.Passen) P=-1;
        for(int k=0;k<Vormen;k++) if(S.Rij[k]) { S.Rij[k]->SetVisibility(bAny); if(!bAny) { S.Rij[k]->ClearInstances(); S.Volgend[k]=0; } }
    }
    if(!bAll) { for(int& P:S.Passen) P=-1; return; }
    const auto Stap=[&](int Wie,const dino::Body& B,bool bHere) {
        int& Was=S.Passen[Wie];
        if(!bHere) { Was=-1; return; }
        if(Was<0 || Was>B.falls) { Was=B.falls; return; }
        const FVoet F=Van(B.breed); const auto& W=B.Where();
        for(int f=FMath::Max(Was,B.falls-4);f<B.falls;f++) {
            const dino::V3 Q=B.fallAt[f&3]; const double Lang=F.Lang*W.scale;
            if(Lang<.02 || Q.z<-.05 || Q.z>Surface(Q.x,Q.y)+.6 || OnIce(Q.x,Q.y,Q.z)) continue;
            if(FMath::Max(Game.weather.white,Snowfield(Q.x,Q.y,Q.z))<.4) {
                // No snow: on sand and mud it goes on the sheet his own shoes are on (IslandSporen.cpp). Grass and streets stay as they are.
                double Drawn=0.,Soggy=0.; const auto On=SpoorGround(Q.x,Q.y,Q.z,Drawn,Soggy); if(On!=FSporen::EGround::Sand && On!=FSporen::EGround::Earth) continue;
                const bool bZand=On==FSporen::EGround::Sand,bHoef=F.Hoe==Hoef || F.Hoe==Gespleten; const float Nat=float(FMath::Clamp(Soggy,0.,1.));
                const FLinearColor Kleur=bZand?FMath::Lerp(FLinearColor(.40f,.29f,.18f),FLinearColor(.15f,.105f,.062f),Nat):FLinearColor(.050f,.034f,.019f); const double Diep=bZand?.74:.80,Glans=bZand?.55*Nat:.72,Blijft=Lang>.4?240.:130.,Draai=W.yaw+((f&1)?.09:-.09);
                if(Lang>=.18 && (F.Hoe==Drieteen || F.Hoe==Rond)) {
                    // The sheet knows shoes, paws and hoofs. Three toes with a claw, and the big round foot of an elephant, are laid from pieces of its soft rut that run to a point.
                    const double Vloer=Game.Floor(Q.x,Q.y,Q.z+.4),Vak=.13*((f*5)&7);
                    const auto Op=[&](double X,double Y) { const double c=FMath::Cos(Draai),s=FMath::Sin(Draai); FVector P(Q.x+(X*c-Y*s)*Lang,Q.y+(X*s+Y*c)*Lang,0.); P.Z=Drawn+FMath::Clamp(Game.Floor(P.X,P.Y,Q.z+.4)-Vloer,-.3*Lang,.3*Lang); return P; };
                    // From (X0,Y0), so wide, to (X1,Y1), so wide; a power at either end.
                    const auto Stuk=[&](double X0,double Y0,double B0,double X1,double Y1,double B1,double P0,double P1) {
                        const double L=FMath::Max(1.e-6,FMath::Sqrt((X1-X0)*(X1-X0)+(Y1-Y0)*(Y1-Y0))),Nx=-(Y1-Y0)/L*.5,Ny=(X1-X0)/L*.5;
                        SpoorPiece(FSporen::Rut,Op(X0-Nx*B0,Y0-Ny*B0),Op(X0+Nx*B0,Y0+Ny*B0),Op(X1+Nx*B1,Y1+Ny*B1),Op(X1-Nx*B1,Y1-Ny*B1),Vak,Vak+.10*L*Lang,Kleur,P0*Diep,P1*Diep,Glans,Blijft,false); };
                    if(F.Hoe==Drieteen) {
                        for(const double Teen:{-.56,0.,.56}) { const double Ver=Teen==0.?.62:.50,Tc=FMath::Cos(Teen),Ts=FMath::Sin(Teen); Stuk(-.10,.10*Ts,.34,-.10+Ver*.62*Tc,.10*Ts+Ver*.62*Ts,.32,.55,1.); Stuk(-.10+Ver*.62*Tc,.10*Ts+Ver*.62*Ts,.32,-.10+Ver*1.15*Tc,.10*Ts+Ver*1.15*Ts,.08,1.,.80); }
                        Stuk(-.46,0.,.34,-.06,0.,.46,.45,.9);
                    } else { Stuk(-.58,0.,1.25,-.32,0.,1.5,0.,1.); Stuk(-.32,0.,1.5,.32,0.,1.5,1.,1.); Stuk(.32,0.,1.5,.58,0.,1.25,1.,0.); }
                } else SpoorPrint(bHoef?FSporen::Hoof:FSporen::Paw,FVector(Q.x,Q.y,Drawn),Draai,Lang*(F.Hoe==Rond?.92:.60),(f&1)!=0,Kleur,Diep,Glans,Blijft);
                if(Lang>.3 && B.fallHard[f&3]>.4) for(int i=0;i<6;i++) {          // a big foot blows the dust away
                    const double A=Effects.Random.FRandRange(0.f,6.283f),V=Effects.Random.FRandRange(.5f,1.2f)*(.5+Lang);
                    Effects.Emit(FVector(Q.x,Q.y,Q.z)+FVector(FMath::Cos(A),FMath::Sin(A),.08)*(Lang*.45),FVector(FMath::Cos(A)*V,FMath::Sin(A)*V,V*.8),bZand?FLinearColor(.62f,.50f,.34f,.45f):FLinearColor(.16f,.12f,.08f,.5f),EIslandMask::Spray,Effects.Random.FRandRange(.4f,.8f),.14+.16*Lang,.30+.25*Lang,bZand?1.2:4.);
                }
                continue;
            }
            if(Q.z<.15 || Game.Roof(Q.x,Q.y,Q.z)<Q.z+9.) continue;
            auto*& Rij=S.Rij[F.Hoe];
            if(!Rij) {
                auto* Voorbeeld=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kerst/SM_KerstPootje.SM_KerstPootje")); if(!Voorbeeld) { S.bMis=true; return; }
                Rij=NewObject<UInstancedStaticMeshComponent>(this); Rij->SetupAttachment(GetRootComponent()); Rij->SetMobility(EComponentMobility::Movable);
                Rij->SetUsingAbsoluteLocation(true); Rij->SetUsingAbsoluteRotation(true); Rij->SetCollisionEnabled(ECollisionEnabled::NoCollision); Rij->SetStaticMesh(Maak(F.Hoe,Voorbeeld->GetMaterial(0)));
                Rij->SetCastShadow(false); Rij->SetAffectDynamicIndirectLighting(false); Rij->SetAffectDistanceFieldLighting(false); Rij->SetCullDistances(9000,12000); Rij->RegisterComponent();
            }
            // It lies along the slope, on top of the snow of a road where there is one.
            const double Yaw=W.yaw+((f&1)?.09:-.09); const FVector Go(FMath::Cos(Yaw),FMath::Sin(Yaw),0.),Side(-Go.Y,Go.X,0.),At(Q.x,Q.y,Q.z+FMath::Max(.004,RoadDeck.Rise(Q.x,Q.y,Q.z)+.004));
            const double R=FMath::Max(.3,Lang*.6); const auto High=[&](const FVector& P) { return FMath::Clamp(Game.Floor(P.X,P.Y,Q.z+.4),Q.z-.4*R,Q.z+.4*R); };
            const double Climb=(High(At+Go*R)-High(At-Go*R))/(2.*R),Tilt=(High(At+Side*R)-High(At-Side*R))/(2.*R);
            const FTransform Hier(FRotationMatrix::MakeFromXY(FVector(Go.X,Go.Y,Climb),FVector(Side.X,Side.Y,Tilt)).ToQuat(),At*100.,FVector(Lang));
            if(Rij->GetInstanceCount()<Room) Rij->AddInstance(Hier,true); else Rij->UpdateInstanceTransform(S.Volgend[F.Hoe]%Room,Hier,true,true,true);
            S.Volgend[F.Hoe]++;
            // A big foot throws up powder, and so does a fast one.
            if(Lang>.16 && B.fallHard[f&3]>.4) for(int i=0;i<(Lang>.4?7:3);i++) {
                const double A=Effects.Random.FRandRange(0.f,6.283f),V=Effects.Random.FRandRange(.5f,1.3f)*(.6+Lang);
                Effects.Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),.1)*(Lang*.45),FVector(FMath::Cos(A)*V,FMath::Sin(A)*V,V*1.1),FLinearColor(.95f,.98f,1.f,.75f),i%2?EIslandMask::Core:EIslandMask::Spray,Effects.Random.FRandRange(.35f,.7f),i%2?.03:.10+.12*Lang,i%2?0.:.35,4.5);
            }
        }
        Was=B.falls;
    };
    const auto Dichtbij=[&](const dino::Body& B) { const auto& W=B.Where(); return FVector::DistSquared(FVector(W.x,W.y,W.z),Eye)<110.*110.; };
    for(int i=0;i<Eigen;i++) { const auto& B=D.all[size_t(i)]; const bool bHere=(Dieren::Er(i) || i==D.mount) && B.what!=Dieren::Doet::Ei && B.what!=Dieren::Doet::Hand && B.what!=Dieren::Doet::Mee && !B.air && !B.swims; Stap(i,B.body,bHere && Dichtbij(B.body)); }
    for(int i=0;i<DierWild::Meest;i++) { const auto& W=D.wild->alle[size_t(i)]; Stap(Eigen+i,W.body,W.is && !W.air && !W.swims && !W.vliegt && !W.mee && !W.buik && W.duik<.05 && Dichtbij(W.body)); }
    for(int i=0;i<DierWild::Vogels;i++) { const auto& U=D.wild->vogels[size_t(i)]; Stap(Eigen+DierWild::Meest+i,U.body,U.is && U.doet==DierWild::Vlucht::Wei && Dichtbij(U.body)); }
}
