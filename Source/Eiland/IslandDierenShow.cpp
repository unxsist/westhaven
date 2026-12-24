// The animals he rides on, drawn and heard (IslandDieren.cpp moves them). The land animals and the flyer go to the card the way
// the dinosaurs of Dino-eiland do: one small texture with their bones, two rows for each, this picture and the one before. The
// sea animals are the ones that already swim here (AnimateSealife in IslandCast.cpp): DierZee says where his own ones are.
// Also here: the egg, the dust and the water, the sounds, where he sits and his picture.
#include "IslandGame.h"
#include "IslandDierenWild.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StaticMeshResources.h"

using namespace island;

namespace dierenshow
{
constexpr int Wide=dino::MostBones*3, Each=Wide*4, High=Dieren::Count*2;
// The skeleton of each has its own model; who has none is drawn by somebody else, or is not there yet.
const TCHAR* MeshOf(int Who)
{
    if(Who==Dieren::Rendier) return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_rendier.SM_dier_rendier");            // the skeleton of the deer and of the snow bear, a coat of their own
    if(Who==Dieren::Mustang) return TEXT("/Game/Generated/Farm/Meshes/SM_farm_horse_schimmel.SM_farm_horse_schimmel");       // the white one that leads the wild herd
    if(Who==Dieren::Reus) return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_olifantwild.SM_dier_olifantwild");
    if(Who==Dieren::Bruin) return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_bruin.SM_dier_bruin");
    switch(Dieren::Van(Who).body) {
    case dino::Breed::Tric: return TEXT("/Game/Generated/Dino/Meshes/SM_dino_tric.SM_dino_tric");
    case dino::Breed::Lang: return TEXT("/Game/Generated/Dino/Meshes/SM_dino_lang.SM_dino_lang");
    case dino::Breed::Klein: return TEXT("/Game/Generated/Dino/Meshes/SM_dino_klein.SM_dino_klein");
    case dino::Breed::Ptero: return TEXT("/Game/Generated/Dino/Meshes/SM_dino_ptero.SM_dino_ptero");
    case dino::Breed::Baby: return TEXT("/Game/Generated/Dino/Meshes/SM_dino_baby.SM_dino_baby");
    case dino::Breed::Paard: return TEXT("/Game/Generated/Farm/Meshes/SM_farm_horse_vos.SM_farm_horse_vos");      // the horses of the fields: the same model
    case dino::Breed::Olifant: return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_olifant.SM_dier_olifant");
    case dino::Breed::Beer: return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_beer.SM_dier_beer");
    case dino::Breed::Lama: return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_lama.SM_dier_lama");
    case dino::Breed::Draak: return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_draak.SM_dier_draak");
    case dino::Breed::Leeuw: return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_leeuw.SM_dier_leeuw");
    case dino::Breed::Zebra: return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_zebra.SM_dier_zebra");
    case dino::Breed::Krokodil: return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_krokodil.SM_dier_krokodil");
    case dino::Breed::Giraf: return TEXT("/Game/Generated/Dieren/Meshes/SM_dier_giraf.SM_dier_giraf");
    default: return nullptr;
    }
}
// Their voices: glad, and softly when he strokes them. Until a recording of their own is there an old one stands in, at its own pitch.
struct FStem { ESound Eigen,Leen; float Toon,Hard,Ver; };
using N=ESound;
const FStem Roept[Dieren::Count]={
    {N::dino_bellow,N::dino_bellow,1.f,.85f,220.f},{N::dino_song,N::dino_song,1.f,.95f,320.f},{N::dier_renner,N::dino_chirp,.62f,.75f,130.f},{N::dino_screech,N::dino_screech,.85f,.62f,200.f},{N::dino_peep,N::dino_peep,1.f,.7f,80.f},
    {N::dolphin,N::dolphin,1.f,.7f,140.f},{N::whale_song,N::whale_song,1.f,.9f,420.f},{N::dier_manta,N::whale_song,1.7f,.35f,120.f},{N::dier_schildpad,N::dino_snort,1.35f,.5f,60.f},
    {N::dier_paard_hinnik,N::horse_whinny,1.f,.75f,190.f},{N::dier_olifant,N::elephant,1.f,.85f,320.f},{N::dier_beer,N::dino_glad,.62f,.8f,160.f},{N::dier_lama,N::dino_chirp,.78f,.6f,90.f},{N::dier_draak,N::dragon_puff,.8f,.9f,320.f},
    {N::dier_leeuw,N::dier_beer,.80f,.9f,260.f},{N::dier_zebra,N::dier_paard_hinnik,1.18f,.7f,180.f},{N::dier_rendier,N::dier_hert,.72f,.6f,140.f},{N::dier_krokodil,N::dier_schildpad,.8f,.6f,90.f},{N::dier_giraf,N::dier_lama,.62f,.55f,110.f},{N::dier_beer,N::dino_glad,.8f,.8f,160.f},{N::dier_olifant,N::elephant,.94f,.85f,320.f},{N::dier_paard_hinnik,N::horse_whinny,.94f,.75f,220.f}};
const FStem Zucht[Dieren::Count]={
    {N::dino_snort,N::dino_snort,1.f,.5f,80.f},{N::dino_glad,N::dino_glad,.8f,.5f,120.f},{N::dino_snort,N::dino_snort,1.3f,.5f,80.f},{N::dino_snort,N::dino_snort,1.f,.5f,80.f},{N::dino_peep,N::dino_peep,1.12f,.55f,55.f},
    {N::dolphin,N::dolphin,1.15f,.4f,60.f},{N::whale_song,N::whale_song,1.25f,.4f,200.f},{N::dolphin,N::dolphin,1.15f,.4f,60.f},{N::dino_snort,N::dino_snort,1.f,.5f,80.f},
    {N::dier_paard_snuif,N::dino_snort,1.35f,.5f,60.f},{N::dier_olifant_brom,N::dino_snort,.62f,.6f,120.f},{N::dino_snort,N::dino_snort,.72f,.55f,90.f},{N::dier_lama_nee,N::dino_burp,1.4f,.4f,60.f},{N::dragon_purr,N::dragon_purr,1.f,.6f,90.f},
    {N::dragon_purr,N::dragon_purr,1.25f,.6f,80.f},{N::dier_paard_snuif,N::dino_snort,1.5f,.45f,60.f},{N::dier_paard_snuif,N::dino_snort,1.2f,.45f,60.f},{N::dino_snort,N::dino_snort,.9f,.4f,60.f},{N::dier_paard_snuif,N::dino_snort,.8f,.45f,70.f},{N::dino_snort,N::dino_snort,.72f,.55f,90.f},{N::dier_olifant_brom,N::dino_snort,.58f,.6f,120.f},{N::dier_paard_snuif,N::dino_snort,1.3f,.5f,60.f}};
const FTransform Gone(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FTransform Put(double X,double Y,double Z,double Yaw,double Size=1.) { return FTransform(FRotator(0.,-90.+FMath::RadiansToDegrees(Yaw),0.),FVector(X,Y,Z)*100.,FVector(Size)); }
}

bool AIslandPilot::DressDieren()
{
    auto& S=DierShow;
    if(S.bTried) return S.bAny;
    S.bTried=true;
    DierenBones=UTexture2D::CreateTransient(dierenshow::Wide,dierenshow::High,PF_A32B32G32R32F);
    if(!DierenBones) return false;
    DierenBones->SRGB=false; DierenBones->Filter=TF_Nearest; DierenBones->NeverStream=true; DierenBones->AddressX=DierenBones->AddressY=TA_Clamp;
    DierenBones->UpdateResource();
    for(int i=0;i<Dieren::Count;i++) {
        const TCHAR* Path=dierenshow::MeshOf(i);
        if(!Path) continue;
        auto* Body=S.Body[i]=CastMesh(Path,1,i==Dieren::Lang?0.f:i==Dieren::Klein?30000.f:i==Dieren::Draak?120000.f:60000.f);
        if(!Body) { UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_DIER_MISSING %s"),Path); continue; }
        S.bAny=true;
        const float Luck=float(FMath::Frac(.29+.41*i)),Data[7]={Luck,1.f,float(2*i),float(2*i+1),float(2*i),float(2*i+1),0.f};
        for(int d=0;d<7;d++) Body->SetCustomDataValue(0,d,Data[d],false);
        Body->MarkRenderStateDirty();
        for(int m=0;m<Body->GetNumMaterials();m++) if(auto* Coat=Body->CreateDynamicMaterialInstance(m)) Coat->SetTextureParameterValue(TEXT("Bones"),DierenBones);
    }
    const TCHAR* Eggs[]={TEXT("egg"),TEXT("crack"),TEXT("shell"),TEXT("cap")};
    for(int k=0;k<UE_ARRAY_COUNT(Eggs);k++) S.Egg[k]=DinoThing(Eggs[k],1,14000.f);
    S.Bent.SetNumZeroed(dierenshow::Each*dierenshow::High);
    return S.bAny;
}

void AIslandPilot::AnimateDieren(double Dt)
{
    auto& S=DierShow; auto& All=Game.dieren;
    if(!DressDieren()) return;
    const bool Show=All.awake && !bGarage && !bDress;
    if(!Show) {
        if(S.bSeen) { for(auto* B:S.Body) if(B) B->SetVisibility(false); for(auto* B:S.Egg) if(B) B->SetVisibility(false); S.bSeen=false; }
        S.Heard=All.events; S.Bent0=All.geknikt; S.bNew=true;
        return;
    }
    if(!DierenBones || !DierenBones->GetResource()) return;
    const bool New=S.bNew || !S.bSeen; S.bNew=false;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    // In the pause everything is written once more, as it stands: a row keeps its last movement until it is told that it lies still, and would stay smeared.
    if(Dt>0. || New || !S.bStil) { S.bStil=Dt<=0.;
        bool Any=false;
        for(int i=0;i<Dieren::Count;i++) {
            auto* Body=S.Body[i]; if(!Body) continue;
            const auto& B=All.all[size_t(i)]; const auto& W=B.body.Where();
            const bool Here=(Dieren::Er(i) || i==All.mount) && B.what!=Dieren::Doet::Ei && B.what!=Dieren::Doet::Hand && FVector::Dist2D(FVector(W.x,W.y,0.),Eye)<(i==Dieren::Lang?1400.:520.);
            if(Body->IsVisible()!=Here) Body->SetVisibility(Here);
            if(!Here) { S.bWas[i]=false; continue; }
            Any=true;
            float* Row=S.Bent.GetData()+i*2*dierenshow::Each;
            FMemory::Memcpy(Row+dierenshow::Each,Row,dierenshow::Each*sizeof(float));
            B.body.Export(Row);
            FTransform Now=dierenshow::Put(W.x,W.y,W.z,W.yaw,W.scale);
            if(B.what==Dieren::Doet::Mee) Now.AddToTranslation(DierOpDak());
            // One that turned up somewhere else does not smear over the picture.
            if(New || !S.bWas[i] || FVector::DistSquared(Now.GetLocation(),S.Was[i].GetLocation())>90000.) { FMemory::Memcpy(Row+dierenshow::Each,Row,dierenshow::Each*sizeof(float)); S.Was[i]=Now; }
            Body->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Now},TArray<FTransform>{S.Was[i]},true,false,true);
            S.Was[i]=Now; S.bWas[i]=true;
        }
        if(Any) {
            const int Size=S.Bent.Num(); float* Copy=new float[size_t(Size)]; FMemory::Memcpy(Copy,S.Bent.GetData(),Size*sizeof(float));
            auto* Part=new FUpdateTextureRegion2D(0,0,0,0,dierenshow::Wide,dierenshow::High);
            DierenBones->UpdateTextureRegions(0,1,Part,dierenshow::Wide*16,16,reinterpret_cast<uint8*>(Copy),[](uint8* Old,const FUpdateTextureRegion2D* Region) { delete[] reinterpret_cast<float*>(Old); delete Region; });
        }
        DierenEgg(New);
    }
    S.bSeen=true;
    // What bends goes to the pictures of the crash system: that draws a lamp where its frail says.
    for(;S.Bent0<All.geknikt;++S.Bent0) if(All.geknikt-S.Bent0<=16) Wreck.Fallen.AddUnique(All.nieuw[size_t(S.Bent0&15)]);
    if(Dt>0.) DierenSounds(Dt);
}

// Whoever sits on his car goes along with how it is drawn: a little higher on its springs than the sums have it.
FVector AIslandPilot::DierOpDak() const
{
    if(Game.active==Foot || !Rides[Game.active]) return FVector::ZeroVector;
    const FVector Off=Rides[Game.active]->GetComponentLocation()-WorldPoint(Game.Player()); return Off.SizeSquared()<250000.?Off:FVector::ZeroVector;
}
// For tests only (film channel `dierdak`): how high the roof of every car is, over its middle; the best place to sit goes to IslandDierenDak.inl.
void AIslandPilot::DierDaken() const
{
#if WITH_EDITOR
    for(int V=0;V<Stock.Num();V++) {
        const auto& Rig=Stock[V]; if(!Rig.Root) continue; const Model& M=ModelAt(V); if(M.kind==Kind::Plane || M.kind==Kind::Heli) continue;
        TArray<USceneComponent*> Parts; Rig.Root->GetChildrenComponents(true,Parts); Parts.Add(Rig.Root); const FTransform Frame=Rig.Root->GetComponentTransform();
        constexpr int Long=61; double High[Long][3]; for(auto& Row:High) for(double& Z:Row) Z=-1.; const auto Along=[](int i) { return (i-40)*.15; };       // from 6 m behind the middle to 3 m before it
        for(auto* Each:Parts) {
            const auto* Mesh=Cast<UStaticMeshComponent>(Each); if(!Mesh || !Mesh->IsVisible() || !Mesh->GetStaticMesh() || !Mesh->GetStaticMesh()->GetRenderData() || Mesh->GetStaticMesh()->GetRenderData()->LODResources.Num()==0) continue;
            const auto& Lod=Mesh->GetStaticMesh()->GetRenderData()->LODResources[0]; const auto& Points=Lod.VertexBuffers.PositionVertexBuffer; const FIndexArrayView Index=Lod.IndexBuffer.GetArrayView(); if(Points.GetNumVertices()==0 || !Points.GetVertexData()) continue;
            const FTransform To=Mesh->GetComponentTransform().GetRelativeTransform(Frame);
            for(int t=0;t+2<Index.Num();t+=3) {
                FVector P[3]; for(int k=0;k<3;k++) P[k]=To.TransformPosition(FVector(Points.VertexPosition(Index[t+k])))*.01;
                const double Low=FMath::Min3(P[0].X,P[1].X,P[2].X),Top=FMath::Max3(P[0].X,P[1].X,P[2].X),D=(P[1].X-P[0].X)*(P[2].Y-P[0].Y)-(P[2].X-P[0].X)*(P[1].Y-P[0].Y); if(FMath::Abs(D)<1.e-7) continue;
                for(int i=FMath::Max(0,FMath::CeilToInt(Low/.15)+40);i<Long && Along(i)<=Top;i++) for(int j=0;j<3;j++) {
                    const double X=Along(i),Y=(j-1)*.22,A=((P[1].X-X)*(P[2].Y-Y)-(P[2].X-X)*(P[1].Y-Y))/D,B=((P[2].X-X)*(P[0].Y-Y)-(P[0].X-X)*(P[2].Y-Y))/D,C=1.-A-B; if(A<-1.e-4 || B<-1.e-4 || C<-1.e-4) continue;
                    High[i][j]=FMath::Max(High[i][j],A*P[0].Z+B*P[1].Z+C*P[2].Z);
                }
            }
        }
        // The highest level piece of .6 by .45 m that is not a lamp or an aerial, rather near the middle than at the back.
        int Best=-1; double Most=-1.e9; for(int i=2;i+2<Long;i++) { double Lo=1.e9,Hi=-1.e9; for(int k=i-2;k<=i+2;k++) for(double Z:High[k]) { Lo=FMath::Min(Lo,Z); Hi=FMath::Max(Hi,Z); } if(Lo<.2) continue; const double Score=Hi-7.*FMath::Max(0.,Hi-Lo-.05)-.10*FMath::Abs(Along(i)+.3); if(Score>Most) { Most=Score; Best=i; } }
        FString Line; for(int i=0;i<Long;i+=2) Line+=FString::Printf(TEXT(" %.2f"),High[i][1]);
        if(Best>=0) UE_LOG(LogTemp,Display,TEXT("ISLAND_DAK     {\"%s\",%.2f,%.2f},"),UTF8_TO_TCHAR(M.id),Along(Best),FMath::Max3(High[Best][0],High[Best][1],High[Best][2]));
        UE_LOG(LogTemp,Display,TEXT("ISLAND_DAKLIJN %s%s"),UTF8_TO_TCHAR(M.id),*Line);
    }
#endif
}

// The egg: in the grass, in his hands, and open.
void AIslandPilot::DierenEgg(bool bNew)
{
    auto& S=DierShow; const auto& All=Game.dieren; const auto& B=All.all[size_t(Dieren::Klein)]; const double T=Game.time;
    FTransform Now[4]={dierenshow::Gone,dierenshow::Gone,dierenshow::Gone,dierenshow::Gone};
    const bool Lies=B.what==Dieren::Doet::Ei,Held=B.what==Dieren::Doet::Hand,Breaks=B.what==Dieren::Doet::Breekt;
    if(Lies || Held) {
        const double Shake=FMath::Clamp(B.shake/.7,0.,1.)*(.6+.8*All.warm),Size=Held?.62:.8;
        const FRotator Rock((Lies?6.:0.)+11.*Shake*FMath::Sin(T*23.),FMath::RadiansToDegrees(B.yaw)+40.,14.*Shake*FMath::Sin(T*19.+1.));
        const FTransform At(Rock,FVector(B.x,B.y,B.z+(Lies?.06:-.12)+.03*Shake*FMath::Abs(FMath::Sin(T*21.)))*100.,FVector(Size));
        Now[Held && All.warm>.55?1:0]=At;
    } else if(Breaks) {
        const Pose& P=Game.fleet[Foot]; const double X=P.x+.42*FMath::Cos(P.yaw),Y=P.y+.42*FMath::Sin(P.yaw),Z=P.z+.90,U=B.clock-.9;
        if(U<0.) Now[1]=FTransform(FRotator(9.*FMath::Sin(T*31.),FMath::RadiansToDegrees(P.yaw)+40.,9.*FMath::Sin(T*27.)),FVector(X,Y,Z)*100.,FVector(.62));
        else {
            if(U<1.5) Now[2]=FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw)+40.,0.),FVector(X,Y,Z)*100.,FVector(.62));
            const double F=FMath::Min(U,1.1),A=P.yaw+1.1,Lx=X+1.3*F*FMath::Cos(A),Ly=Y+1.3*F*FMath::Sin(A);
            Now[3]=FTransform(FRotator(F*330.,40.,40.*U),FVector(Lx,Ly,FMath::Max(Game.Floor(Lx,Ly,Z)+.08,Z+.35+2.6*U-4.9*U*U))*100.,FVector(.62));
        }
    }
    for(int k=0;k<4;k++) if(auto* Body=S.Egg[k]) {
        const bool Seen=Now[k].GetScale3D().X>.01; if(Body->IsVisible()!=Seen) Body->SetVisibility(Seen);
        if(!Seen) { S.EggWas[k]=Now[k]; continue; }
        if(bNew || FVector::DistSquared(S.EggWas[k].GetLocation(),Now[k].GetLocation())>90000.) S.EggWas[k]=Now[k];
        Body->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Now[k]},TArray<FTransform>{S.EggWas[k]},true,false,true); S.EggWas[k]=Now[k];
    }
}

// His own dolphin, whale, manta or turtle: where it is, and how far it is in its stroke (0 to 1).
bool AIslandPilot::DierZee(int Who,FTransform& At,double& Stroke) const
{
    if(!Game.dieren.awake || bGarage || bDress) return false;
    const bool Pod=Who>=100; if(Pod && !Game.dieren.wild->zwemt.is) return false;                      // the whales off the coast: 100 and further
    const auto& B=Pod?Game.dieren.wild->school[size_t(Who-100)]:Game.dieren.all[size_t(Who)]; const FVector Eye=Camera->GetComponentLocation()*.01;
    if(FVector::Dist2D(Eye,FVector(B.x,B.y,0.))>(Pod?900.:Who==Dieren::Walvis?700.:260.)) return false;
    const double Lean=B.bank*.8+(B.roll>0.?2.*PI*(1.-B.roll):0.);
    At=FTransform(FRotator(0.,-90.,0.))*FTransform(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(Lean)),FVector(B.x,B.y,B.z)*100.,FVector(B.scale));
    Stroke=FMath::Frac(B.swim); return true;
}

// Everything they tell: a sound from where it is, and what flies up there. What has no sound of its own yet has a stand-in.
void AIslandPilot::DierenSounds(double Dt)
{
    using Zeg=Dieren::Zeg; using N=ESound; using Mask=EIslandMask;
    auto& S=DierShow; auto& All=Game.dieren; auto& R=Effects.Random;
    const FVector Eye=Camera->GetComponentLocation()*.01,Side=Camera->GetRightVector(); const Pose& P=Game.Player();
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    const auto Sound=[&](N Which,const FVector& At,double Gain,double Reach,double Rate) {
        const FVector To=At-Eye; const double Far=To.Size(),K=Gain*FMath::Square(FMath::Clamp(1.06-Far/Reach,0.,1.)); if(K<.012 || !Sounds.Has(Which)) return;
        Sounds.Play(Which,K,.75*FVector::DotProduct(To/FMath::Max(1.,Far),Side),Rate); };
    const auto Dusts=[&](const FVector& At,double Size,int Count,FLinearColor Tint,double Lift) {
        for(int i=0;i<Count;i++) { const double A=(i+Any(0.,.8))*2.*PI/FMath::Max(1,Count); const FVector Go(FMath::Cos(A),FMath::Sin(A),0.); Effects.Emit(At+Go*Size*.45+FVector(0.,0.,.08),Go*Size*Any(1.1,1.9)+FVector(0.,0.,Lift*Any(.6,1.2)),Tint,Mask::Smoke,Any(.6,1.05),Size*Any(.26,.42),Size*Any(.5,.9),.25); } };
    // Water that is thrown up: drops, a soft white body, and foam that stays lying.
    const auto Splash=[&](const FVector& At,double Size) {
        const int Count=int(FMath::Clamp(26.*Size,8.,190.));
        for(int i=0;i<Count;i++) {
            const double A=Any(0.,2.*PI),Edge=FMath::Sqrt(Any(.02,1.)),Jet=(2.2+3.2*FMath::Sqrt(Size))*(1.1-.6*Edge)*Any(.45,1.); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.); const bool Soft=i%3==0;
            Effects.Emit(At+Out*Size*Edge*.6+FVector(0.,0.,.15),Out*Size*Any(.7,1.7)+FVector(0.,0.,Jet),FLinearColor(.95f,.98f,1.f,Soft?.42f:.92f),Soft?Mask::Spray:Mask::Drop,Any(.6,1.15)*(1.+.2*Size),Soft?Any(.18,.42)*(1.+.4*Size):Any(.03,.07)*(1.+.25*Size),Soft?.5:.02,9.8);
        }
        for(int i=0;i<int(6+5*Size);i++) { const double A=Any(0.,2.*PI); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.); Effects.Emit(At+Out*Size*Any(.2,.9)+FVector(0.,0.,.05),Out*Any(.3,1.1),FLinearColor(1.f,1.f,1.f,.34f),Mask::Foam,Any(1.4,2.8),Any(.3,.7)*FMath::Sqrt(Size+.3),.6,0.); } };
    const auto Hearts=[&](double X,double Y,double Z,int Count,double Wide) { for(int i=0;i<Count;i++) { auto& One=PetShow.Rising[PetShow.Next++%FPetShow::Most]; One.At=FVector(X+Any(-Wide,Wide),Y+Any(-Wide,Wide),Z+Any(-.1,.25)); One.Age=-.08*i; One.Lean=Any(-14.,14.); } };
    if(All.events-S.Heard>32 || All.events<S.Heard) S.Heard=FMath::Max(0,All.events-32);
    int Steps=0;
    for(;S.Heard<All.events;++S.Heard) {
        const auto& E=All.ring[size_t(S.Heard&31)]; const FVector At(E.x,E.y,E.z); const double Far=FVector::Dist(At,Eye),Var=Any(-.05,.05); const bool Close=Far<90.;
        const int W=E.who; const bool Mine=W>=0 && W==All.Wat();
        switch(E.what) {
        case Zeg::Stem:
            if(W>=Dieren::Wilde) { WildStem(W-Dieren::Wilde,false,At); break; }
            if(W>=0 && W<Dieren::Count) { const auto& V=dierenshow::Roept[W]; const bool Eigen=Sounds.Has(V.Eigen); Sound(Eigen?V.Eigen:V.Leen,At,V.Hard,V.Ver,(W==Dieren::Klein?FMath::Lerp(1.05,.62,All.groei):Eigen?1.:double(V.Toon))+Var*(W==Dieren::Lang || W==Dieren::Walvis?.5:1.)); }
            for(int i=0;i<6 && Close;i++) Effects.Emit(At+FVector(Any(-.3,.3),Any(-.3,.3),Any(0.,.4)),FVector(Any(-.6,.6),Any(-.6,.6),Any(.8,1.6)),FLinearColor(1.f,.86f,.35f,.9f),Mask::Halo,Any(.6,1.),Any(.03,.07),-.02,-.4);
            break;
        case Zeg::Zacht:
            if(W>=Dieren::Wilde) { WildStem(W-Dieren::Wilde,true,At); break; }
            if(W>=0 && W<Dieren::Count) { const auto& V=dierenshow::Zucht[W]; const bool Eigen=Sounds.Has(V.Eigen); Sound(Eigen?V.Eigen:V.Leen,At,V.Hard,V.Ver,(Eigen?1.:double(V.Toon))+Var); }
            break;
        case Zeg::Aai: Hearts(FMath::Lerp(P.x,E.x,.4),FMath::Lerp(P.y,E.y,.4),P.z+1.5,4,.4); break;
        case Zeg::Dans:
            for(int i=0;i<int(16*E.size) && Close;i++) { const double A=Any(0.,2.*PI); Effects.Emit(At+FVector(FMath::Cos(A)*.7,FMath::Sin(A)*.7,Any(-.2,.5)),FVector(FMath::Cos(A)*1.2,FMath::Sin(A)*1.2,Any(1.,2.6)),i%2?FLinearColor(1.f,.82f,.28f,1.f):FLinearColor(1.f,.45f,.55f,1.f),Mask::Halo,Any(.7,1.4),Any(.05,.11),-.02,-.2); }
            Hearts(E.x,E.y,E.z+.6,2+int(2*E.size),.5); if(E.size>1.5) Sound(N::kids_yay,At,.6,60.,1.05); break;
        case Zeg::Op: Sound(N::boing,At,.32,40.,.85+Var); break;
        case Zeg::Af: Sound(N::whoosh,At,.28,30.,1.2); break;
        case Zeg::Stap: {
            if(Far>130. || ++Steps>5) break;
            const double Hard=FMath::Clamp(E.size,.1,2.6); const bool Hoef=W==Dieren::Paard || W==Dieren::Lama,Steen=Hoef && (GroundAt(E.x,E.y)&1);
            const N Tik=Hoef?(Steen?N::dier_hoef_steen:N::dier_hoef_zand):N::dino_step; const bool Eigen=Sounds.Has(Tik);
            Sound(Eigen?Tik:N::dino_step,At,.13+.26*FMath::Min(1.5,Hard),36.+46.*Hard,(Hoef?(Eigen?1.:1.7):FMath::Clamp(1.25-.2*Hard,.75,1.4))+Var*(Hoef?2.:1.));
            if(Far<85. && Hard>.25) { if(Game.Water(E.x,E.y,E.z)>E.z+.1) Splash(At,.35+.2*Hard); else Dusts(At,.5+.4*Hard,4+int(3*FMath::Min(1.5,Hard)),FLinearColor(.66f,.58f,.46f,float(.13+.06*Hard)),.35); }
            break; }
        case Zeg::Plons: Sound(E.size>.7?N::splash_big:N::splash_small,At,.35+.35*FMath::Min(1.4,E.size),90.+70.*E.size,FMath::Clamp(1.15-.14*E.size,.65,1.2)+Var); if(Far<260.) Splash(At,E.size*1.1); break;
        case Zeg::Spuit: if(E.who==Dieren::Walvis) {              // the breath of a whale: a white plume, as high as a house, that one sees from the beach
                Sound(N::splash_small,At,.5,190.,.62+Var); if(Far>=900.) break;
                const double Up=7.5*FMath::Sqrt(E.size); const int Many=Far<160.?34:16; const FVector Wind(.8,1.7,0.);
                for(int i=0;i<Many;i++) { const double Part=double(i)/Many; Effects.Emit(At+FVector(Any(-.25,.25),Any(-.25,.25),.2)*E.size,FVector(Any(-.9,.9),Any(-.9,.9),Up*(.35+.75*Part)*Any(.9,1.08))+Wind*.3,FLinearColor(.95f,.98f,1.f,.55f),Mask::Spray,Any(1.3,2.3),Any(.30,.60)*E.size,.95,4.6,Any(-.4,.4)); }
                if(Far<160.) for(int i=0;i<26;i++) Effects.Emit(At,FVector(Any(-1.6,1.6),Any(-1.6,1.6),Up*Any(.5,1.05)),FLinearColor(.95f,.98f,1.f,.7f),Mask::Drop,Any(1.,1.8),Any(.03,.08),.02,8.);
                break; }
            Sound(N::splash_small,At,.2+.15*E.size,60.,1.1+Var); if(Far<240.) for(int i=0;i<int(16*E.size);i++) Effects.Emit(At,FVector(Any(-.6,.6),Any(-.6,.6),Any(3.,5.6))*FMath::Sqrt(E.size),FLinearColor(.95f,.98f,1.f,.6f),i%3?Mask::Drop:Mask::Spray,Any(.7,1.3),i%3?Any(.03,.06):Any(.2,.5),i%3?.02:.7,8.); break;
        case Zeg::Fontein: {                                     // a column of water as high as he is, that falls apart round him
            const double High=E.size; if(Sounds.Has(N::dier_olifant_spuit)?FMath::FRand()<.16:FMath::FRand()<.3) Sound(Sounds.Has(N::dier_olifant_spuit)?N::dier_olifant_spuit:N::splash_small,At,.34,90.,.62+Var);
            if(Far<320.) {
                const double Up=FMath::Sqrt(16.*High);
                for(int i=0;i<11;i++) Effects.Emit(At+FVector(Any(-.22,.22),Any(-.22,.22),0.),FVector(Any(-.55,.55),Any(-.55,.55),Up*Any(.80,1.06)),FLinearColor(.95f,.98f,1.f,.62f),i%3?Mask::Drop:Mask::Spray,Any(.75,1.05)*Up/8.*1.25,i%3?Any(.04,.08):Any(.28,.5),i%3?.02:.5,8.);
                for(int i=0;i<4;i++) { const double A=Any(0.,6.28),Wijd=Any(.9,2.); Effects.Emit(At+FVector(0.,0.,High*Any(.82,1.)),FVector(Wijd*FMath::Cos(A),Wijd*FMath::Sin(A),Any(.4,1.8)),FLinearColor(.96f,.99f,1.f,.55f),i%2?Mask::Drop:Mask::Spray,Any(.9,1.3),i%2?Any(.04,.07):Any(.3,.6),i%2?.02:.6,8.); }
                Effects.Emit(At+FVector(0.,0.,High*Any(.1,.9)),FVector(Any(-.2,.2),Any(-.2,.2),Up*.4),FLinearColor(.93f,.97f,1.f,.42f),Mask::Spray,.5,Any(.45,.75),.5,3.);
            }
            break; }
        case Zeg::Bonk: Sound(N::landing_thud,At,.5*FMath::Min(1.2,E.size+.2),60.,1.+Var); if(Close) { Dusts(At,.5+.3*E.size,6,FLinearColor(.72f,.66f,.55f,.22f),.5); for(int i=0;i<4;i++) Effects.Emit(At+FVector(0.,0.,.4),FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(1.,2.2)),FLinearColor(1.f,.9f,.3f,1.f),Mask::Halo,Any(.5,.8),.06,0.,2.); } break;
        case Zeg::Boing: Sound(N::boing,At,.34,70.,FMath::Clamp(1.35-.35*E.size,.75,1.4)+Var); break;
        case Zeg::Sprong: Sound(N::whoosh,At,Mine?.30:.2,60.,FMath::Clamp(1.2-.12*E.size,.7,1.3)+Var); break;
        case Zeg::Land: Sound(N::landing_thud,At,.22+.28*FMath::Min(1.6,E.size),70.,FMath::Clamp(1.12-.12*E.size,.75,1.1)); if(Close) Dusts(At,.6+.7*E.size,8+int(4*E.size),FLinearColor(.70f,.62f,.48f,.22f),.6); break;
        case Zeg::Vleugel: Sound(N::whoosh,At,.4,70.,.62+Var); if(Close) Dusts(At,1.1,7,FLinearColor(.8f,.78f,.7f,.16f),.3); break;
        case Zeg::Glij: Sound(N::kids_yay,At,.55,60.,1.12); break;
        case Zeg::Tik: if(E.who==Dieren::Klein && Sounds.Has(N::dier_ei) && (E.size==1.2 || FMath::FRand()<.3)) Sound(N::dier_ei,At,.5,30.,1.+Var);       // he knocks, and somebody inside answers
            else Sound(N::egg_crack,At,.2+.22*E.size,30.,1.4+Var); for(int i=0;i<4;i++) Effects.Emit(At+FVector(Any(-.2,.2),Any(-.2,.2),Any(.1,.4)),FVector(Any(-.2,.2),Any(-.2,.2),Any(.3,.8)),FLinearColor(1.f,.80f,.30f,.9f),Mask::Halo,Any(.8,1.4),Any(.03,.07),-.02,-.2); break;
        case Zeg::Breek: Sound(N::egg_crack,At,.85,45.,1.); for(int i=0;i<30;i++) Effects.Emit(At+FVector(Any(-.12,.12),Any(-.12,.12),Any(0.,.25)),FVector(Any(-1.3,1.3),Any(-1.3,1.3),Any(.8,2.6)),i%4==0?FLinearColor(1.f,.86f,.35f,1.f):FLinearColor(.97f,.93f,.80f,1.f),i%4==0?Mask::Halo:Mask::Paper,Any(.6,1.3),Any(.02,.05),0.,i%4==0?-.2:9.,Any(-9.,9.)); break;
        // The trunk: a bow of water forwards. The dragon: a breath of golden stars, of soap bubbles or of confetti, each time another one.
        case Zeg::Douche: {
            const bool Wildeman=W>=Dieren::Wilde && W<Dieren::Wilde+Dieren::Wild::Meest; double Yaw=0.,Vaart=0.,Ver=0.;
            if(Wildeman) Yaw=All.wild->alle[size_t(W-Dieren::Wilde)].yaw; else { const auto& B=W>=0 && W<Dieren::Count?All.all[size_t(W)]:All.Onder(); Yaw=B.yaw+B.mik; Vaart=B.speed; Ver=B.straal; }
            const FVector Ahead(FMath::Cos(Yaw),FMath::Sin(Yaw),0.),Across(-Ahead.Y,Ahead.X,0.);
            const bool Eigen=Sounds.Has(N::dier_olifant_spuit); Sounds.Hold(Eigen?N::dier_olifant_spuit:N::water_hose,.5*FMath::Clamp(1.1-Far/90.,0.,1.),1.);
            for(int i=0;i<16;i++) { const bool Soft=i%4==0; Effects.Emit(At,Ahead*(Ver>2.?FMath::Max(1.,Ver-2.)/1.35*Any(.9,1.1):Vaart+Any(5.5,8.5))+Across*Any(-1.2,1.2)+FVector(0.,0.,Any(4.2,6.4)),FLinearColor(.93f,.98f,1.f,Soft?.42f:.9f),Soft?Mask::Spray:Mask::Drop,Any(1.,1.6),Soft?Any(.16,.34):Any(.03,.075),Soft?.5:.02,9.8); }
            break; }
        case Zeg::Vuur: {
            const auto& B=W>=0 && W<Dieren::Count?All.all[size_t(W)]:All.Onder(); const double Up=B.air?B.pitch:.10; const FVector Ahead=FVector(FMath::Cos(B.yaw)*FMath::Cos(Up),FMath::Sin(B.yaw)*FMath::Cos(Up),FMath::Sin(Up)); const int Soort2=FMath::RoundToInt32(E.size);
            if(Sounds.Has(N::dier_draak_vuur)) { if((S.Breath++%28)==0) Sound(N::dier_draak_vuur,At,.8,160.,1.+Var); } else Sounds.Hold(N::fire_burn,.30*FMath::Clamp(1.1-Far/120.,0.,1.),1.25);
            for(int i=0;i<(Soort2==1?12:6);i++) {
                const FVector Go=Ahead*(B.speed+Any(8.,15.))+FVector(Any(-2.2,2.2),Any(-2.2,2.2),Any(-1.4,2.));
                if(Soort2==1) { const bool Warm=i%3!=0; Effects.Emit(At,Go*(Warm?1.:.7),Warm?FLinearColor(1.f,Any(.48,.80),.16f,.95f):FLinearColor(1.f,.92f,.62f,1.f),Mask::Halo,Any(.5,1.1),Warm?Any(.10,.26):Any(.03,.07),Warm?.5:0.,Warm?-2.:3.); }
                else if(Soort2==2) { static const FLinearColor Zacht[4]={{.55f,.95f,1.f,.9f},{.85f,.70f,1.f,.9f},{1.f,.75f,.88f,.9f},{.70f,1.f,.75f,.9f}}; Effects.Emit(At,Go*.5,Zacht[i%4],Mask::Halo,Any(1.6,3.2),Any(.05,.15),.01,-.45); }
                else { static const FLinearColor Kleur[5]={{1.f,.25f,.25f,1.f},{1.f,.8f,.2f,1.f},{.25f,.75f,1.f,1.f},{.45f,.9f,.35f,1.f},{.95f,.45f,.9f,1.f}}; Effects.Emit(At,Go*.7,Kleur[i%5],Mask::Paper,Any(1.6,3.),Any(.05,.09),0.,2.2,Any(-9.,9.)); }
            }
            break; }
        case Zeg::Buik: {
            // Snow, or grass and dust, thrown up at both sides of the bear.
            const bool Wit=W==Dieren::Beer; const auto& B=All.all[size_t(Dieren::Beer)]; const FVector Ahead(FMath::Cos(B.yaw),FMath::Sin(B.yaw),0.),Across(-Ahead.Y,Ahead.X,0.);
            if(Wit) Sound(N::snow_step,At,.25+.2*E.size,60.,.7+Var); else Sound(N::straw_burst,At,.18*E.size,50.,.8+Var);
            for(int i=0;i<int(10*E.size)+3;i++) { const double D=i%2?1.:-1.; Effects.Emit(At+Across*(D*.5),Ahead*B.speed*.45+Across*(D*Any(1.2,3.6)*E.size)+FVector(0.,0.,Any(.9,2.9)*E.size),Wit?FLinearColor(.96f,.98f,1.f,.62f):FLinearColor(.62f,.56f,.42f,.22f),Mask::Smoke,Any(.6,1.2),Any(.14,.34),.45,Wit?4.:.6); }
            break; }
        case Zeg::Trom: Sound(Sounds.Has(N::stadium_drum)?N::stadium_drum:N::drum_fill,At,.42*E.size,75.,1.); break;      // the parade: it walks to the drum
        case Zeg::Hap: {
            // A bite out of his hand: a big mouth sounds lower than a small one, and the pieces fly about.
            const float Toon=float(FMath::Clamp(1.32-.17*E.size,.72,1.32))+Var; if(Sounds.Has(N::dier_hap)) Sound(N::dier_hap,At,.62,50.,Toon); else Sound(N::dino_crunch,At,.45,50.,Toon);
            if(Close) { for(int i=0;i<7;i++) Effects.Emit(At,FVector(Any(-1.1,1.1),Any(-1.1,1.1),Any(.6,1.9)),i%3?FLinearColor(.97f,.93f,.74f,1.f):FLinearColor(.78f,.12f,.08f,1.f),Mask::Core,Any(.4,.7),Any(.012,.024),0.,8.); Hearts(At.X,At.Y,At.Z+.35,2,.3); }
            break; }
        default: break;
        }
    }
    // The pictures they take of him.
    S.Groet-=Dt;
    for(int i=S.Flits.Num()-1;i>=0;i--) { auto& Q=S.Flits[i]; if((Q.W-=Dt)>0.) continue; const FVector At(Q.X,Q.Y,Q.Z),To=(FVector(P.x,P.y,P.z+1.)-At).GetSafeNormal(); Effects.Emit(At+To*.35,FVector::ZeroVector,FLinearColor(1.f,1.f,1.f,1.f),Mask::Halo,.16,.55,.4,0.); Effects.Emit(At+To*.36,FVector::ZeroVector,FLinearColor(.85f,.93f,1.f,.9f),Mask::Halo,.30,.16,.8,0.); Sound(Sounds.Has(N::camera_flash)?N::camera_flash:N::pop,At,.34,45.,1.+Any(-.06,.06)); S.Flits.RemoveAtSwap(i); }
    // His meadow: by day bells and contented breathing, by night crickets and somebody huge who sleeps. Only on foot or on an animal, close by.
    { double Wx=Dieren::WeiX,Wy=Dieren::WeiY; Dieren::WeiPlek(Wx,Wy); const double Far=FMath::Sqrt(FMath::Square(Eye.X-Wx)+FMath::Square(Eye.Y-Wy)),K=FMath::Clamp(1.35-Far/70.,0.,1.); S.Wei+=(K-S.Wei)*FMath::Min(1.,Dt*1.5);
      if(S.Wei>.02) { const double Donker=All.Nacht(); if(Donker<.98 && Sounds.Has(N::dier_wei_dag)) Sounds.Hold(N::dier_wei_dag,.34*S.Wei*(1.-Donker),1.); if(Donker>.02 && Sounds.Has(N::dier_wei_nacht)) Sounds.Hold(N::dier_wei_nacht,.34*S.Wei*Donker,1.); } }
    if(All.hapt!=S.Snuffelt) { S.Snuffelt=All.hapt; if(S.Snuffelt>=0 && Sounds.Has(N::dier_snuffel)) { const dino::V3 H=All.Hand(); Sound(N::dier_snuffel,FVector(H.x,H.y,H.z),.5,25.,1.f+Any(-.1,.1)); } }      // a nose comes to his hand
    // Hearts as long as he strokes one. The dragon purrs.
    if(All.Strokes()) {
        const int W=All.Busy()?All.Wat():All.pats; if(W==Dieren::Draak && Sounds.Has(N::dier_draak_spin)) Sounds.Hold(N::dier_draak_spin,.6,1.);
        if(W>=0 && (S.Love-=Dt)<0.) { S.Love=.36; double High=1.; const dino::V3 B=All.Busy()?dino::V3{All.Onder().x,All.Onder().y,All.Onder().z}:All.Geaaid(&High); if(All.Busy()) High=Dieren::Van(W).tall*All.Onder().scale; const double L=FMath::Max(.1,FMath::Sqrt(FMath::Square(B.x-P.x)+FMath::Square(B.y-P.y))),D=FMath::Min(.8,L*.5); Hearts(P.x+(B.x-P.x)/L*D,P.y+(B.y-P.y)/L*D,P.z+(High<1.4?.9:1.6),1,.3); }
    } else S.Love=.12;
    // Wind past his ears, wings, and the water along a flank.
    if(All.Rides()) {
        const auto& B=All.Onder(); const double V=FMath::Abs(B.speed); const auto Where=Dieren::Van(All.Wat()).waar;
        if(V>3.) Sounds.Hold(N::wind_fast,(Where==Dieren::Waar::Lucht?.012:.010)*V,.75+.01*V);
        if(Where==Dieren::Waar::Lucht && B.air && B.body.beats!=S.Beats) { S.Beats=B.body.beats; if(B.flap>.3) if(Sounds.Has(N::dier_vleugel)) Sound(N::dier_vleugel,FVector(B.x,B.y,B.z+2.),.30+.35*B.flap,80.,(All.Wat()==Dieren::Draak?.88:1.1)+Any(-.05,.05)); else Sound(N::whoosh,FVector(B.x,B.y,B.z+2.),.12+.16*B.flap,60.,.55+.1*B.flap); }
        if((Where==Dieren::Waar::Zee && !B.air && B.deep<.8) || B.swims) {
            const double Zog=FMath::Clamp(V/12.,0.,1.); Sounds.Hold(N::slide_water,.16*Zog,.8+.3*Zog);
            if(V>1.5 && (S.NextWake-=Dt)<0.) {
                S.NextWake=.03; const auto& A=Dieren::Van(All.Wat()); const FVector Ahead(FMath::Cos(B.yaw),FMath::Sin(B.yaw),0.),Across(-Ahead.Y,Ahead.X,0.); const double Top=Game.Water(B.x,B.y,B.z);
                for(double D:{-1.,1.}) { const FVector From=FVector(B.x,B.y,Top+.05)+Ahead*(A.front*B.scale*.55)+Across*(D*A.half*B.scale*.9); Effects.Emit(From,Ahead*V*.3+Across*(D*Any(.8,2.2)*(.4+Zog))+FVector(0.,0.,Any(.6,2.2)*(.3+Zog)),FLinearColor(.95f,.98f,1.f,.5f),Mask::Spray,Any(.4,.7),.10+.22*A.half*B.scale,.8,9.); Effects.Emit(From-Ahead*A.front*B.scale,Across*(D*Any(.2,.7)),FLinearColor(1.f,1.f,1.f,.26f),Mask::Foam,Any(1.,2.),.2+.3*A.half*B.scale,.8,0.); }
            }
        }
    }
}

// Whoever stands in the street when he comes by on a dinosaur: one after the other they cheer, jump, wave, or hold up a camera, and that one flashes.
int AIslandPilot::DierGroet(const FFolk& F,double Dist,bool bChild)
{
    const auto& D=Game.dieren; auto& S=DierShow; if(!D.Rides() || S.Groet>0. || F.Greeted<11.) return 0;
    const auto& B=D.Onder(); const double Tall=Dieren::Van(D.Wat()).tall*B.scale; if(Dist>16.+5.*FMath::Min(6.,Tall) || Dist<2.) return 0;
    S.Groet=.10+.22*F.Luck; const double Pick=FMath::Frac(F.Luck*13.7+Game.time*.07);
    if(bChild) return Pick<.5?3:1;
    if(Pick<.38) { S.Flits.Add(FVector4(F.Spot.X,F.Spot.Y,F.Height+1.52*F.Size,.9+.8*F.Luck)); return 2; }
    return Pick<.62?1:4;
}

bool AIslandPilot::DierenSeat(FTransform& At) const
{
    if(!Game.dieren.Busy()) return false;
    const Dieren::Seat Q=Game.dieren.Sits();
    At=FTransform(FRotationMatrix::MakeFromXZ(FVector(Q.fx,Q.fy,Q.fz),FVector(Q.ux,Q.uy,Q.uz)).ToQuat(),FVector(Q.x,Q.y,Q.z)*100.);
    return true;
}

// The picture while one of them carries him: it goes on from where the camera behind him stood, and that one takes over again afterwards.
void AIslandPilot::DierenCamera(double Dt,const FTransform& Before,double Angle)
{
    auto& S=DierShow; const bool Fresh=!DinoShow.bRiding;
    if(Fresh) {
        DinoShow.bRiding=true; S.HandX=Chase.handX; S.HandY=Chase.handY; const FVector L=Before.GetLocation()*.01; const FRotator T=Before.Rotator();
        S.View.x=L.X; S.View.y=L.Y; S.View.z=L.Z; S.View.yaw=FMath::DegreesToRadians(T.Yaw); S.View.pitch=FMath::DegreesToRadians(T.Pitch); S.View.fov=Angle;
    }
    S.View.Step(Game,Game.dieren,Chase.handX-S.HandX,Chase.handY-S.HandY,Dt,Fresh); S.HandX=Chase.handX; S.HandY=Chase.handY;
    Camera->SetWorldLocationAndRotation(FVector(S.View.x,S.View.y,S.View.z)*100.,FRotator(FMath::RadiansToDegrees(S.View.pitch),FMath::RadiansToDegrees(S.View.yaw),0.));
    Camera->SetFieldOfView(float(S.View.fov));
    Camera->PostProcessSettings.MotionBlurAmount=float(.08+.12*FMath::SmoothStep(6.,26.,Game.dieren.Pace()));
    ViewYaw=S.View.yaw; ViewPitch=FMath::Clamp(S.View.pitch,-.5,.2);
#if __has_include("IslandSeat.h")
    // His own eyes, from the back of any of them (stuur).
    if(const auto& D=Game.dieren;D.Rides()) { const Dieren::Seat Q=D.Sits(); PerchCamera({300+D.Wat(),{Q.x,Q.y,Q.z},{Q.fx,Q.fy,Q.fz},{Q.ux,Q.uy,Q.uz},.62,Dieren::Van(D.Wat()).waar==Dieren::Waar::Land?1.:0.},1,Dt); }
#endif
}
