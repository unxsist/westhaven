// What lives here by itself, drawn (IslandDierenWild.cpp moves it), and the animals of whoever plays along with him.
#include "IslandGame.h"
#include "IslandDierenWild.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

using namespace island;

namespace dierenshow { const TCHAR* MeshOf(int Who); }      // IslandDierenShow.cpp: the model of each of his own animals

namespace wildshow
{
using Wild=Dieren::Wild; using N=ESound;
// One texture for all their bones: the wild ones first, then the animals of the others, then the birds. Two rows each: this picture and the one before.
constexpr int Wide=dino::MostBones*3, Each=Wide*4, Gasten=12, Vogel1=Wild::Meest+Gasten, Wezens=Vogel1+Wild::Vogels, High=Wezens*2;
enum ESoort { Vos, Welp, Bok, Hinde, Kalf, Otter, Pinguin, Kuiken, Uil, Ooievaar, Zebra, Giraf, Leeuw, Leeuwin, Leeuwwelp, Stokstaart, Konijn, Krokodil, Aap, Olifant, Eend, Eendje, Bruin, Rendier, Flamingo, Schimmel, Vospaard, Bruinpaard, Zeehond, Zeehondje, Toekan, Soorten };
struct FModel { const TCHAR* Name; float Far; };
const FModel Modellen[Soorten]={{TEXT("vos"),14000.f},{TEXT("welp"),11000.f},{TEXT("bok"),24000.f},{TEXT("hinde"),24000.f},{TEXT("kalf"),16000.f},{TEXT("otter"),11000.f},{TEXT("pinguin"),15000.f},{TEXT("kuiken"),11000.f},{TEXT("uil"),13000.f},{TEXT("ooievaar"),26000.f},
    {TEXT("zebra"),36000.f},{TEXT("giraf"),46000.f},{TEXT("leeuw"),30000.f},{TEXT("leeuwin"),30000.f},{TEXT("leeuwwelp"),14000.f},{TEXT("stokstaart"),12000.f},{TEXT("konijn"),12000.f},{TEXT("krokodil"),19000.f},{TEXT("aap"),15000.f},{TEXT("olifantwild"),46000.f},{TEXT("eend"),14000.f},{TEXT("eendje"),9000.f},{TEXT("bruin"),24000.f},{TEXT("rendier"),34000.f},{TEXT("flamingo"),30000.f},
    // The wild horses are those of the fields: one model, three coats that are in the game already.
    {TEXT("/Game/Generated/Farm/Meshes/SM_farm_horse_schimmel.SM_farm_horse_schimmel"),34000.f},{TEXT("/Game/Generated/Farm/Meshes/SM_farm_horse_vos.SM_farm_horse_vos"),34000.f},{TEXT("/Game/Generated/Farm/Meshes/SM_farm_horse_bruin.SM_farm_horse_bruin"),34000.f},{TEXT("zeehond"),20000.f},{TEXT("zeehondje"),13000.f},{TEXT("toekan"),13000.f}};
int SoortVan(const Wild::Wezen& W)
{
    switch(Wild::Volk(W.volk)) {
    case Wild::Volk::Vos: return W.rol?Welp:Vos;
    case Wild::Volk::Hert: return W.rol==0?Bok:W.rol>3?Kalf:Hinde;
    case Wild::Volk::Otter: return Otter;
    case Wild::Volk::Zebra: return Zebra;
    case Wild::Volk::Giraf: return Giraf;
    case Wild::Volk::Leeuw: return W.rol==0?Leeuw:W.rol==1?Leeuwin:Leeuwwelp;
    case Wild::Volk::Stokstaart: return Stokstaart;
    case Wild::Volk::Konijn: return Konijn;
    case Wild::Volk::Krokodil: return Krokodil;
    case Wild::Volk::Aap: return Aap;
    case Wild::Volk::Olifant: return Olifant;
    case Wild::Volk::Eend: return W.rol?Eendje:Eend;
    case Wild::Volk::Bruin: return Bruin;
    case Wild::Volk::Rendier: return Rendier;
    case Wild::Volk::Flamingo: return Flamingo;
    case Wild::Volk::Wildpaard: return W.rol==0?Schimmel:W.rol&1?Vospaard:Bruinpaard;
    case Wild::Volk::Zeehond: return W.rol>3?Zeehondje:Zeehond;
    default: return W.rol==8?Kuiken:Pinguin;
    }
}
// Their voices, and softly when he strokes them. Without a recording of their own: the stand-in, or nothing.
struct FStem { N Eigen,Leen; float Toon,Hard,Ver; bool bLeen; };
const FStem Roept[Wild::Volken]={{N::dier_vos,N::dino_peep,1.5f,.34f,60.f,true},{N::dier_hert,N::sheep_baa,1.5f,.22f,70.f,false},{N::dier_otter,N::dino_peep,1.3f,.32f,50.f,true},{N::dier_pinguin,N::horn_small,.72f,.30f,60.f,true},
    {N::dier_zebra,N::dier_paard_hinnik,1.18f,.40f,130.f,true},{N::dier_giraf,N::dier_lama,.62f,.26f,70.f,true},{N::dier_leeuw,N::dier_beer,.80f,.42f,150.f,true},{N::dier_stokstaart,N::dino_peep,1.55f,.28f,60.f,true},{N::dier_konijn,N::dino_peep,1.7f,.12f,20.f,false},{N::dier_krokodil,N::dier_schildpad,.8f,.30f,60.f,true},{N::dier_aap,N::dier_otter,.85f,.36f,90.f,true},{N::dier_olifant,N::dino_glad,.8f,.50f,200.f,true},
    {N::dier_eend,N::dino_chirp,.75f,.30f,60.f,true},{N::dier_beer,N::dino_glad,.8f,.40f,110.f,true},{N::dier_rendier,N::dier_hert,.72f,.30f,90.f,true},{N::dier_flamingo,N::horn_small,.62f,.24f,110.f,true},{N::dier_paard_hinnik,N::horse_whinny,.96f,.42f,170.f,true},{N::dier_zeehond,N::dier_otter,.62f,.40f,120.f,true}};
// The owl and the storks: they are no family, and they have a name of their own in Tell (Wilde + VogelStem and on).
const FStem Vogels[4]={{N::dier_uil,N::dino_peep,.5f,.34f,75.f,false},{N::dier_ooievaar,N::dino_chirp,.5f,.40f,140.f,false},{N::dier_toekan,N::dier_ooievaar,1.35f,.30f,90.f,true},{N::dier_vleugelklap,N::dier_uil,1.f,.42f,45.f,false}};
// His right hand in the pose with which he holds it up, from between his feet, metres.
constexpr double HandVoor=.17,HandRechts=.33,HandHoog=1.24;
const FTransform Gone(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
}

struct FWildShow
{
    UInstancedStaticMeshComponent* Body[wildshow::Soorten]{}; UInstancedStaticMeshComponent* Gast[wildshow::Gasten]{}; int GastSoort[wildshow::Gasten];
    TStrongObjectPtr<UTexture2D> Bones; TArray<float> Bent;
    int Slot[wildshow::Wezens]; int Model[wildshow::Wezens]; bool bWas[wildshow::Wezens]{}; FTransform Was[wildshow::Wezens];
    TArray<FTransform> Now[wildshow::Soorten],Then[wildshow::Soorten]; UInstancedStaticMeshComponent* Paal=nullptr; UInstancedStaticMeshComponent* Nest=nullptr; UInstancedStaticMeshComponent* Stal=nullptr; UInstancedStaticMeshComponent* Vijver=nullptr; bool bStaat=false;
    bool bTried=false,bAny=false,bSeen=false,bStil=false;
    UInstancedStaticMeshComponent* Bal=nullptr; bool bBal=false;
    UProceduralMeshComponent* Zwerm=nullptr; TArray<FVector> ZwermV,ZwermN; TArray<FLinearColor> ZwermC; bool bZwerm=false,bWit=false; double Ruis=0.;
};

// What stands on his meadow and has no bones.
UInstancedStaticMeshComponent* AIslandPilot::DierDing(const TCHAR* Id,float Cull)
{
    auto* Body=CastMesh(*FString::Printf(TEXT("/Game/Generated/Dieren/Meshes/SM_dier_%s.SM_dier_%s"),Id,Id),1,Cull); if(!Body) return nullptr;
    const float Row[7]={.3f,1.f,-1.f,-1.f,-1.f,-1.f,0.f}; for(int d=0;d<7;d++) Body->SetCustomDataValue(0,d,Row[d],false);
    Body->SetVisibility(false); Body->MarkRenderStateDirty(); return Body;
}

// One model with places for a number of animals; each reads its own two rows.
static void WildCoat(UInstancedStaticMeshComponent* Body,int Place,int Row,double Luck,UTexture2D* Bones,bool bFirst)
{
    const float Data[7]={float(Luck),1.f,float(2*Row),float(2*Row+1),float(2*Row),float(2*Row+1),0.f};
    for(int d=0;d<7;d++) Body->SetCustomDataValue(Place,d,Data[d],false);
    if(bFirst) for(int m=0;m<Body->GetNumMaterials();m++) if(auto* Coat=Body->CreateDynamicMaterialInstance(m)) Coat->SetTextureParameterValue(TEXT("Bones"),Bones);
    Body->MarkRenderStateDirty();
}

void AIslandPilot::AnimateWild(double Dt)
{
    using namespace wildshow; VlinderTijd(Dt); { const FVector Lens=Camera->GetComponentLocation()*.01; Game.dieren.Kijkt(Lens.X,Lens.Y,Lens.Z); }      // whatever flies stays out of the line from the lens to him
    if(!WildShow) WildShow=MakeShared<FWildShow>();
    auto& S=*WildShow; const auto& D=Game.dieren;
    // What samen heard of the others goes to the animals (IslandDieren.h, Dieren::Vriend).
    auto& Out=Game.dieren.vrienden; Out.clear();
    for(const auto& V:DierVrienden) if(V.Age<1.5) Out.push_back({V.Who,V.Soort,V.Vlag,V.At.X,V.At.Y,V.At.Z,V.Yaw,V.Speed,V.Pitch,V.Size});
    if(DierShow.Nep>=0 && DierShow.Nep<Dieren::Count && D.awake) {         // the films: a friend that is not there
        const Pose& P=Game.Player(); const double X=P.x-DierShow.NepOpzij*FMath::Sin(P.yaw),Y=P.y+DierShow.NepOpzij*FMath::Cos(P.yaw),V=D.Busy()?D.Onder().speed:P.speed;
        Out.push_back({7,DierShow.Nep,D.wild->Stoetcode()<<8,X,Y,Game.Floor(X,Y,P.z+1.),P.yaw,V,0.,Dieren::Van(DierShow.Nep).scale});
    }
    if(!S.bTried) {
        S.bTried=true;
        S.Bones.Reset(UTexture2D::CreateTransient(Wide,High,PF_A32B32G32R32F)); if(!S.Bones) return;
        S.Bones->SRGB=false; S.Bones->Filter=TF_Nearest; S.Bones->NeverStream=true; S.Bones->AddressX=S.Bones->AddressY=TA_Clamp; S.Bones->UpdateResource();
        S.Bent.SetNumZeroed(Each*High); int Count[Soorten]{};
        for(int i=0;i<Wild::Meest;i++) { Wild::Wezen W; for(int v=0;v<Wild::Volken;v++) if(i>=Wild::Eerste[v] && i<Wild::Eerste[v+1]) { W.volk=v; W.rol=i-Wild::Eerste[v]; } S.Model[i]=SoortVan(W); S.Slot[i]=Count[S.Model[i]]++; }
        for(int i=0;i<Wild::Vogels;i++) { const int R=Vogel1+i; S.Model[R]=i==Wild::Uil?Uil:i>=Wild::Toekan?Toekan:Ooievaar; S.Slot[R]=Count[S.Model[R]]++; }
        for(int k=0;k<Soorten;k++) {
            S.Body[k]=CastMesh(Modellen[k].Name[0]==TEXT('/')?Modellen[k].Name:*FString::Printf(TEXT("/Game/Generated/Dieren/Meshes/SM_dier_%s.SM_dier_%s"),Modellen[k].Name,Modellen[k].Name),Count[k],Modellen[k].Far);
            if(!S.Body[k]) { UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_DIER_MISSING %s"),Modellen[k].Name); continue; }
            S.bAny=true; bool bFirst=true; for(int i=0;i<Wezens;i++) if((i<Wild::Meest || i>=Vogel1) && S.Model[i]==k) { WildCoat(S.Body[k],S.Slot[i],i,FMath::Frac(.17+.37*i),S.Bones.Get(),bFirst); bFirst=false; }
        }
        for(int& G:S.GastSoort) G=-1;
        S.Paal=DierDing(TEXT("paal"),60000.f); S.Stal=DierDing(TEXT("stal"),60000.f); S.Vijver=DierDing(TEXT("vijver"),60000.f); S.Nest=DierDing(TEXT("nest"),90000.f);
    }
    if(!S.Bones || !S.Bones->GetResource() || (Dt<=0. && S.bStil)) return;
    S.bStil=Dt<=0.;                                    // once more in the pause: then everybody lies still, and nobody stays smeared
    const bool Show=D.awake && !bGarage && !bDress; const FVector Eye=Camera->GetComponentLocation()*.01;
    if(!Show) { if(S.bSeen) { for(auto* B:S.Body) if(B) B->SetVisibility(false); for(auto* B:S.Gast) if(B) B->SetVisibility(false); if(S.Zwerm) S.Zwerm->SetVisibility(false); S.bZwerm=false; S.bSeen=false; } FMemory::Memzero(S.bWas); return; }
    if(!S.bStaat && D.wild->paalZ>-.5) {
        S.bStaat=true; Game.dieren.wild->Bouw(Game); const auto Zet=[](UInstancedStaticMeshComponent* B,double X,double Y,double Z,double Yaw) { if(!B) return; B->UpdateInstanceTransform(0,FTransform(FRotator(0.,-90.+FMath::RadiansToDegrees(Yaw),0.),FVector(X,Y,Z)*100.),true,true,true); B->SetVisibility(true); };
        Zet(S.Paal,D.wild->paalX,D.wild->paalY,D.wild->paalZ,0.); if(double KX=0.,KY=0.,KZ=0.; island::Dieren::Wild::Kerk(KX,KY,KZ)) Zet(S.Nest,KX,KY,KZ,.6); Zet(S.Stal,D.wild->stalX,D.wild->stalY,D.wild->stalZ,PI*.5); Zet(S.Vijver,D.wild->vijverX,D.wild->vijverY,D.wild->vijverZ,PI*.5);
        // The water of the pond: a sheet with round corners, from the middle out.
        if(S.Vijver) {
            auto* Vel=NewObject<UProceduralMeshComponent>(this); Vel->SetupAttachment(GetRootComponent()); Vel->SetUsingAbsoluteLocation(true); Vel->SetUsingAbsoluteRotation(true); Vel->SetCollisionEnabled(ECollisionEnabled::NoCollision); Vel->SetCastShadow(false); Vel->SetCullDistance(60000.f); Vel->RegisterComponent(); Vel->SetWorldLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
            TArray<FVector> V,N; TArray<int32> I; TArray<FVector2D> UV; const double A=Wild::VijverHalfX-Wild::VijverRond,B=Wild::VijverHalfY-Wild::VijverRond,R=Wild::VijverRond-.06; constexpr int Rond=40,Ringen=5;
            for(int r=0;r<=Ringen;r++) for(int k=0;k<Rond;k++) { const double W=(k+.5)*2.*PI/Rond,C=FMath::Cos(W),Q=FMath::Sin(W),F=double(r)/Ringen,X=((C>0.?A:-A)+R*C)*F,Y=((Q>0.?B:-B)+R*Q)*F; V.Add(FVector(D.wild->vijverX+X,D.wild->vijverY+Y,D.wild->vijverZ+Wild::VijverDiep)*100.); N.Add(FVector::UpVector); UV.Add({X,Y}); }
            for(int r=0;r<Ringen;r++) for(int k=0;k<Rond;k++) { const int P=r*Rond+k,Q=r*Rond+(k+1)%Rond; I.Append({P,P+Rond,Q+Rond,P,Q+Rond,Q}); }
            Vel->CreateMeshSection_LinearColor(0,V,I,N,UV,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); if(auto* Nat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Pool.M_Pool"))) Vel->SetMaterial(0,Nat);
        }
    }
    S.bSeen=true; bool Any[Soorten]{},Vuil[Wezens]{};
    for(int k=0;k<Soorten;k++) { S.Now[k].Reset(); S.Then[k].Reset(); }
    const auto Bend=[&](int Row,const dino::Body& Body,const FTransform& Now) {
        float* To=S.Bent.GetData()+Row*2*Each; FMemory::Memcpy(To+Each,To,Each*sizeof(float)); Body.Export(To); Vuil[Row]=true;
        if(!S.bWas[Row] || FVector::DistSquared(Now.GetLocation(),S.Was[Row].GetLocation())>90000.) { FMemory::Memcpy(To+Each,To,Each*sizeof(float)); S.Was[Row]=Now; } };
    for(int i=0;i<Wild::Meest;i++) {
        const int K=S.Model[i]; if(!S.Body[K]) continue;
        const auto& W=D.wild->alle[size_t(i)]; const auto& At=W.body.Where();
        if(!W.is || i==D.wild->leen || FVector::Dist2D(FVector(W.x,W.y,0.),Eye)>Modellen[K].Far*.01) { S.Now[K].Add(Gone); S.Then[K].Add(Gone); S.bWas[i]=false; continue; }
        FTransform Now(FRotator(0.,-90.+FMath::RadiansToDegrees(At.yaw),0.),FVector(At.x,At.y,At.z)*100.,FVector(At.scale));
        if(W.mee) Now.AddToTranslation(DierOpDak());
        // An otter on its back: round its own middle.
        if(FMath::Abs(W.roll)>.01) { const FVector Mid(0.,0.,W.body.high*92.); Now=FTransform(-Mid)*FTransform(FQuat(FVector(0.,1.,0.),W.roll))*FTransform(Mid*.55)*Now; }
        Bend(i,W.body,Now); S.Now[K].Add(Now); S.Then[K].Add(S.Was[i]); S.Was[i]=Now; S.bWas[i]=true; Any[K]=true;
    }
    // The ball of the seals: the beach ball of the toys, small.
    if(const auto& B=D.wild->bal;B.is || S.bBal) {
        if(B.is && !S.Bal) if(auto* Toys=ToyMesh[int(Toy::Ball)];Toys && Toys->GetStaticMesh()) { S.Bal=CastMesh(*Toys->GetStaticMesh()->GetPathName(),1,16000.f); if(S.Bal) for(int m=0;m<Toys->GetNumMaterials();m++) S.Bal->SetMaterial(m,Toys->GetMaterial(m)); }
        if(S.Bal) { if(B.is) S.Bal->UpdateInstanceTransform(0,FTransform(FVector(0.,0.,-100.))*FTransform(FRotator(FMath::RadiansToDegrees(B.draai),30.,0.),FVector(B.x,B.y,B.z)*100.,FVector(Wild::BalStraal)),true,true,!S.bBal); if(S.bBal!=B.is) S.Bal->SetVisibility(B.is); S.bBal=B.is; }
    }
    // The first of the reindeer has a nose that gives light: red, and best seen in the dark.
    if(const auto& R=D.wild->alle[size_t(Wild::Eerste[int(Wild::Volk::Rendier)])];Dt>0. && R.is && S.bWas[Wild::Eerste[int(Wild::Volk::Rendier)]]) {
        const dino::V3 M=R.body.Mouth(); const double C=FMath::Cos(R.yaw),Q=FMath::Sin(R.yaw),K=.55+.45*FMath::Sin(D.Tijd()*2.2),Nacht=D.Nacht(); const FVector At(M.x+.05*C,M.y+.05*Q,M.z+.06);
        Effects.Emit(At,FVector::ZeroVector,FLinearColor(1.f,.10f,.06f,float(.55+.35*K)),EIslandMask::Halo,.05,.055,0.,0.); if(Nacht>.3) Effects.Emit(At,FVector::ZeroVector,FLinearColor(1.f,.16f,.08f,float(.22*K*Nacht)),EIslandMask::Halo,.05,.34,0.,0.);
    }
    // The reindeer that carries him through the air leaves a trail of stars.
    if(Dt>0. && D.mount==Dieren::Rendier && D.wild->zweef>0. && D.Onder().air) {
        const auto& B=D.Onder(); auto& R=Effects.Random; for(int n=0;n<3;n++) Effects.Emit(FVector(B.x-R.FRandRange(-.8f,.9f)*FMath::Cos(B.yaw)+R.FRandRange(-.35f,.35f),B.y-R.FRandRange(-.8f,.9f)*FMath::Sin(B.yaw)+R.FRandRange(-.35f,.35f),B.z+R.FRandRange(-.1f,.35f)),FVector(0.,0.,R.FRandRange(-.5f,.1f)),n%3?FLinearColor(1.f,.80f,.28f,1.f):FLinearColor(.75f,.90f,1.f,1.f),EIslandMask::Halo,R.FRandRange(.8f,1.9f),R.FRandRange(.03f,.09f),0.,.25);
    }
    for(int i=0;i<Wild::Vogels;i++) {
        const int Row=Vogel1+i,K=S.Model[Row]; if(!S.Body[K]) continue;
        const auto& U=D.wild->vogels[size_t(i)]; const auto& At=U.body.Where();
        if(!U.is || FVector::Dist2D(FVector(U.x,U.y,0.),Eye)>Modellen[K].Far*.01) { S.Now[K].Add(Gone); S.Then[K].Add(Gone); S.bWas[Row]=false; continue; }
        const FTransform Now(FRotator(0.,-90.+FMath::RadiansToDegrees(At.yaw),0.),FVector(At.x,At.y,At.z)*100.,FVector(At.scale));
        Bend(Row,U.body,Now); S.Now[K].Add(Now); S.Then[K].Add(S.Was[Row]); S.Was[Row]=Now; S.bWas[Row]=true; Any[K]=true;
    }
    for(int k=0;k<Soorten;k++) if(auto* B=S.Body[k]) { if(B->IsVisible()!=Any[k]) B->SetVisibility(Any[k]); if(Any[k]) B->BatchUpdateInstancesTransforms(0,S.Now[k],S.Then[k],true,false,true); }
    // The starlings of the evening: one mesh, four points a bird. Nothing at all when they are not there.
    {
        const auto& Z=D.wild->zwerm; const int Many=Z.Hoeveel(); const FVector Mid(Z.mid.x,Z.mid.y,Z.mid.z); const bool Here=Many>0 && FVector::Dist2D(Mid,Eye)<620.;
        if(Here) {
            const bool Fresh=!S.Zwerm;
            if(Fresh) {
                S.Zwerm=NewObject<UProceduralMeshComponent>(this); S.Zwerm->SetupAttachment(RootComponent); S.Zwerm->SetUsingAbsoluteLocation(true); S.Zwerm->SetUsingAbsoluteRotation(true); S.Zwerm->SetCollisionEnabled(ECollisionEnabled::NoCollision); S.Zwerm->SetCastShadow(false);
                S.Zwerm->bUseAsyncCooking=false; S.Zwerm->RegisterComponent(); S.Zwerm->SetWorldTransform(FTransform::Identity); S.ZwermV.SetNumZeroed(Many*4); S.ZwermN.Init(FVector::UpVector,Many*4); S.ZwermC.SetNumUninitialized(Many*4);
                S.bWit=true;
            }
            if(!Z.wit && S.bWit) for(int i=0;i<Many*4;i++) { const float L=.012f+.010f*FMath::Frac(i/4*.377f); S.ZwermC[i]=FLinearColor(L,L*.92f,L*1.15f,1.f); }
            S.bWit=Z.wit; const bool Dichtbij=FVector::Dist(Mid,Eye)<90.;
            for(int i=0;i<Many;i++) {
                dino::V3 At,Way; double Slag; Z.Vogel(i,At,Way,Slag); if(Dichtbij) D.Ruimt(At.x,At.y,At.z); const FVector P0(At.x,At.y,At.z),Ahead=FVector(Way.x,Way.y,Way.z).GetSafeNormal(1.e-9,FVector::ForwardVector),Side=FVector(-Ahead.Y,Ahead.X,0.).GetSafeNormal(1.e-9,FVector::RightVector); const double Big=.92+.2*FMath::Frac(i*.617);
                const FVector Up=FVector(0.,0.,Slag*.19*Big),Vlerk=Side*.27*Big*(1.-.25*FMath::Abs(Slag)); FVector* V=S.ZwermV.GetData()+i*4;
                V[0]=(P0+Ahead*.17*Big)*100.; V[1]=(P0-Ahead*.15*Big)*100.; V[2]=(P0+Vlerk+Up-Ahead*.05)*100.; V[3]=(P0-Vlerk+Up-Ahead*.05)*100.;
                // They all turn at once, and the whole cloud goes from white to dark and back: a wave that runs through it.
                if(Z.wit) { const double K=FMath::SmoothStep(-.35,.35,FMath::Sin(3.*FMath::Atan2(Ahead.Y,Ahead.X)+.35*FMath::Sin(i*1.7))); const float L=float(FMath::Lerp(.055,.86,K)); const FLinearColor C(L,L*.97f,L*.92f,1.f); for(int k=0;k<4;k++) S.ZwermC[i*4+k]=C; }
            }
            if(Fresh) { TArray<int32> I; I.Reserve(Many*6); for(int i=0;i<Many;i++) { const int B=i*4; I.Append({B,B+2,B+1,B,B+1,B+3}); } S.Zwerm->CreateMeshSection_LinearColor(0,S.ZwermV,I,S.ZwermN,TArray<FVector2D>(),S.ZwermC,TArray<FProcMeshTangent>(),false,false); S.Zwerm->SetMaterial(0,WingSkin); }
            else S.Zwerm->UpdateMeshSection_LinearColor(0,S.ZwermV,S.ZwermN,TArray<FVector2D>(),S.ZwermC,TArray<FProcMeshTangent>(),false);
            // When they pass over him he hears the wind of all those wings.
            S.Ruis-=Dt; const double Far=FVector::Dist(Mid,Eye); if(S.Ruis<=0. && Far<95.) { const bool Eigen=Sounds.Has(N::dier_spreeuwen); S.Ruis=(Eigen?2.1:1.1)+.5*FMath::Frac(D.Tijd()); const double K=.26*FMath::Square(1.-Far/95.)*(.5+FMath::Min(1.,Z.wend*1.5))*Z.aan; if(K>.012) Sounds.Play(Eigen?N::dier_spreeuwen:N::whoosh,Eigen?K*1.35:K,.6*FVector::DotProduct((Mid-Eye).GetSafeNormal(),Camera->GetRightVector()),(Eigen?.92:1.35)+.3*FMath::Frac(D.Tijd()*.37)); }
        }
        if(S.Zwerm && S.bZwerm!=Here) S.Zwerm->SetVisibility(Here); S.bZwerm=Here;
    }
    // The animals the others ride on, and their little ones. Those of the sea are drawn where the sea animals are.
    int G=0;
    for(const auto& A:D.wild->anderen) {
        if(G>=Gasten) break;
        const int Soort=int(A.dier.soort),Row=Wild::Meest+G; const TCHAR* Path=dierenshow::MeshOf(Soort); if(!Path) continue;
        if(S.GastSoort[G]!=Soort) { if(S.Gast[G]) S.Gast[G]->DestroyComponent(); S.Gast[G]=CastMesh(Path,1,0.f); S.GastSoort[G]=Soort; S.bWas[Row]=false; if(S.Gast[G]) WildCoat(S.Gast[G],0,Row,FMath::Frac(.55+.31*A.who),S.Bones.Get(),true); }
        auto* B=S.Gast[G++]; if(!B) continue;
        const auto& At=A.dier.body.Where(); const bool Here=FVector::Dist2D(FVector(At.x,At.y,0.),Eye)<900.; if(B->IsVisible()!=Here) B->SetVisibility(Here);
        if(!Here) { S.bWas[Row]=false; continue; }
        const FTransform Now(FRotator(0.,-90.+FMath::RadiansToDegrees(At.yaw),0.),FVector(At.x,At.y,At.z)*100.,FVector(At.scale));
        Bend(Row,A.dier.body,Now); B->BatchUpdateInstancesTransforms(0,TArray<FTransform>{Now},TArray<FTransform>{S.Was[Row]},true,false,true); S.Was[Row]=Now; S.bWas[Row]=true;
    }
    for(;G<Gasten;G++) if(S.Gast[G] && S.Gast[G]->IsVisible()) { S.Gast[G]->SetVisibility(false); S.bWas[Wild::Meest+G]=false; }
    // Only the rows of whoever is there go to the card, those beside each other in one go.
    for(int First=0,Last;First<Wezens;First=Last+1) {
        Last=First; if(!Vuil[First]) continue;
        while(Last+1<Wezens && Vuil[Last+1]) ++Last;
        const int From=First*2,Rows=(Last-First+1)*2,Size=Rows*Each; float* Copy=new float[size_t(Size)]; FMemory::Memcpy(Copy,S.Bent.GetData()+From*Each,Size*sizeof(float));
        auto* Part=new FUpdateTextureRegion2D(0,From,0,0,Wide,Rows);
        S.Bones->UpdateTextureRegions(0,1,Part,Wide*16,16,reinterpret_cast<uint8*>(Copy),[](uint8* Old,const FUpdateTextureRegion2D* Region) { delete[] reinterpret_cast<float*>(Old); delete Region; });
    }
}

// One of the wild ones lets itself be heard (DierenSounds hears it).
void AIslandPilot::WildStem(int Which,bool bSoft,const FVector& At)
{
    using namespace wildshow;
    const bool Vogel=Which>=Wild::VogelStem && Which<Wild::VogelStem+4; if(Which<0 || (Which>=Wild::Meest && !Vogel)) return;
    const auto& W=Game.dieren.wild->alle[size_t(Vogel?0:Which)]; const auto& V=Vogel?Vogels[Which-Wild::VogelStem]:Roept[FMath::Clamp(W.volk,0,Wild::Volken-1)]; const bool Eigen=Sounds.Has(V.Eigen); if(!Eigen && !V.bLeen) return;
    const FVector To=At-Camera->GetComponentLocation()*.01; const double Far=To.Size(),K=V.Hard*(bSoft?.6:1.)*FMath::Square(FMath::Clamp(1.06-Far/V.Ver,0.,1.)); if(K<.012) return;
    Sounds.Play(Eigen?V.Eigen:V.Leen,K,.75*FVector::DotProduct(To/FMath::Max(1.,Far),Camera->GetRightVector()),(Eigen?1.:double(V.Toon))*(Vogel?1.:(1.08-.2*W.luck)*(W.jong?1.32:W.scale<.8?1.2:1.)));
}

// Whoever stands still in the grass, by day and in dry weather, now and then gets a butterfly on his hand, and his dog one on its nose. A present, so it is
// rare: it sits there for some eight seconds, his hand goes down again, and for more than two minutes there is none. He moves: off it goes.
bool AIslandPilot::VlinderKomt() const { return DierShow.VlinderBij[0]>0. && DierShow.Vlinder[0]>.45 && Game.active==Foot; }
// Grass under his feet and all round him, the sky above him: no paving, deck, floor, sand, mud or snow.
bool AIslandPilot::VlinderPlek() const
{
    const Pose& P=Game.Player(); const auto& W=Game.weather;
    if(Game.dieren.Nacht()>.3 || W.now==Climate::Storm || W.wet>.3 || W.snow>.1 || W.white>.15 || Game.Roof(P.x,P.y,P.z)<P.z+9.) return false;
    const auto Gras=[&](double X,double Y) { const double Z=Game.Floor(X,Y,P.z+.8); double Drawn=0.,Soggy=0.; return FMath::Abs(Z-P.z)<1.2 && (!(GroundAt(X,Y)&3) || Tended(X,Y)) && SpoorGround(X,Y,Z,Drawn,Soggy)==FSporen::EGround::Grass; };
    if(!Gras(P.x,P.y)) return false;
    int Round=0; for(int i=0;i<8;i++) { const double A=i*UE_DOUBLE_PI/4.,R=i%2?3.4:1.8; Round+=Gras(P.x+R*FMath::Cos(A),P.y+R*FMath::Sin(A)); }
    return Round>=7;
}
void AIslandPilot::VlinderTijd(double Dt)
{
    auto& S=DierShow; const auto& H=Game.dieren.Hem(); const Pose& P=Game.Player(); const Pose Dog=Game.pet.World(Game); const double Dx=Dog.x-P.x,Dy=Dog.y-P.y;
    const bool Stil=Game.active==Foot && H.foot && !Game.dieren.Busy() && Game.dieren.petting<=0. && !Game.airborne && Game.pet.stroking<=0.;
    for(int Nth=0;Nth<2;Nth++) {
        const double Komt=Nth?4.5:3.2; double& Bij=S.VlinderBij[Nth]; double& Rust=S.VlinderRust[Nth]; S.VlinderDaar[Nth]+=Dt; Rust=FMath::Max(0.,Rust-Dt); S.VlinderKijk[Nth]-=Dt;
        const bool Goed=Stil && H.quiet>(Nth?9.:5.) && S.VlinderDaar[Nth]<.5 && (Nth==0 || (Dx*Dx+Dy*Dy<64. && FMath::Abs(Dog.speed)<.1));          // Daar: there is one flying about here at all
        if(Bij>0.) { Bij=Goed?Bij-Dt:0.; if(Bij<=0.) { Bij=0.; Rust=130.+110.*FMath::FRand(); } }
        else if(Goed && Rust<=0. && S.VlinderKijk[Nth]<=0.) { S.VlinderKijk[Nth]=.8; if(VlinderPlek()) Bij=Komt+7.+2.*FMath::FRand(); }
        S.Vlinder[Nth]=FMath::Clamp(S.Vlinder[Nth]+(Bij>0.?Dt/Komt:-Dt*1.1),0.,1.);
    }
}
void AIslandPilot::DierVlinder(int Nth,double Time,FVector& At,FVector& Ahead,double& Flap)
{
    Game.dieren.Ruimt(At.X,At.Y,At.Z);
    if(Nth>1) return;
    using namespace wildshow; auto& S=DierShow; const Pose& P=Game.Player(); const Pose Dog=Game.pet.World(Game); S.VlinderDaar[Nth]=0.;
    const double K=S.Vlinder[Nth]; if(K<=0.) return;
    // Where it wants to sit: his raised right hand; the tip of a wet nose.
    const double C=FMath::Cos(Nth?Dog.yaw:P.yaw),Q=FMath::Sin(Nth?Dog.yaw:P.yaw); const FVector Seat=Nth?FVector(Dog.x+.42*C,Dog.y+.42*Q,Dog.z+.50):FVector(P.x+HandVoor*C-HandRechts*Q,P.y+HandVoor*Q+HandRechts*C,P.z+HandHoog);
    const double E=FMath::SmoothStep(0.,1.,K),Loose=(1.-E)*E*1.6; const FVector Dance(FMath::Sin(Time*3.1)*Loose*.5,FMath::Cos(Time*2.6)*Loose*.5,FMath::Sin(Time*4.3)*Loose*.35);
    At=FMath::Lerp(At,Seat,E)+Dance; if(E>.97) { Ahead=FVector(-C,-Q,0.); Flap=.25+.95*FMath::Square(FMath::Sin(Time*1.15+Nth)); } else if(E>.3) { const FVector To=(Seat-At).GetSafeNormal2D(); if(!To.IsNearlyZero()) Ahead=To; }
}

// What the others have to know: 0 is the animal under him, 1 his little one when it walks near him.
bool AIslandPilot::DierVerteld(int Nth,FDierVriend& Mine) const
{
    const auto& D=Game.dieren; if(!D.awake) return false;
    if(Nth==0 && D.stap==Dieren::Stap::Mee) { const auto& P=Game.Player(); Mine={0,64+D.mee,128u,FVector(P.x,P.y,P.z),P.yaw,P.speed,0.,1.,0.}; return D.mee>=0; }      // he sits behind that friend
    if(Nth==0 && (!D.Busy() || D.mount<0)) return false;
    const auto& B=D.all[size_t(Nth==0?D.mount:Dieren::Klein)];
    if(Nth==1 && (D.mount==Dieren::Klein || !D.uit || FVector::Dist2D(FVector(B.x,B.y,0.),FVector(Game.Player().x,Game.Player().y,0.))>60.)) return false;
    if(Nth>1) return false;
    using Stap=Dieren::Stap; const bool Down=Nth==0 && (D.stap==Stap::Aai || D.stap==Stap::Sprong);
    Mine={0,(Nth==0?D.mount:Dieren::Klein+32),uint32((B.air?1:0)|(B.swims?2:0)|(Down || B.feel.lie>.5?4:0)|(B.call>.35 || B.vuur>0. || B.douche>0.?8:0)|(B.steigert>.35?16:0)|(B.buik>0.?32:0)|(B.joy>0.?64:0)|((B.what==Dieren::Doet::Mee && !B.air) || B.fontein>0.?128:0))|(Nth==0?D.wild->Stoetcode()<<8:0u),FVector(B.x,B.y,B.z),B.yaw,B.speed,B.pitch,B.scale,0.};
    return true;
}
// Where a friend sits: in front on his own animal, or behind on somebody else's (flag 128 with 64 and the number of that one).
bool AIslandPilot::DierZit(int Who,FTransform& Seat) const
{
    const auto& D=Game.dieren; Dieren::Seat Q; bool Found=false;
    const auto Take=[&](const Dieren::Dier& B,bool Second) { Q=Dieren::Op(int(B.soort),&B.body,B.x,B.y,B.z,B.yaw,B.pitch,B.bank*.8,B.scale,Second); if(B.fontein>0.) Dieren::Opgetild(Q,B,Second); Found=true; };
    for(const auto& V:DierVrienden) if(V.Who==Who && V.Soort>=64 && (V.Vlag&128u)) {
        const int Host=V.Soort-64; if(const auto* A=D.wild->Van(Host,false)) Take(A->dier,true); else if(D.Busy() && D.mount>=0) Take(D.Onder(),true);
        break; }
    if(!Found) if(const auto* A=D.wild->Van(Who,false)) Take(A->dier,false);
    if(Found) Seat=FTransform(FRotationMatrix::MakeFromXZ(FVector(Q.fx,Q.fy,Q.fz),FVector(Q.ux,Q.uy,Q.uz)).ToQuat(),FVector(Q.x,Q.y,Q.z)*100.);
    return Found;
}
bool AIslandPilot::DierAchterop(int Who) const { int Near=-1; return Game.dieren.Near(Game,&Near)==Dieren::Offer::Achter && Near==Who; }
