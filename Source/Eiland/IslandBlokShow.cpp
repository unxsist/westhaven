// The island of blocks on the screen. See IslandBlokShow.h; what it all does is in IslandBlokWereld.cpp, what a piece looks like in IslandBlokNet.cpp and Tools/BlokArt.py.
//
// The drawing of a piece is prepared on another thread by a weaver with an island of its own: he gets what changed, works out the light and the faces of the pieces that look different by
// it, and hands them over together, so that there is never a hole for one picture. Everything else here costs next to nothing.
#include "IslandBlokShow.h"
#include "IslandBlokBewaar.h"
#include "IslandBlokVel.h"
#include "IslandBlokWereld.h"
#include "IslandGame.h"
#include "IslandPaint.h"
#include "IslandSamenBank.h"
#include "IslandStir.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Tasks/Task.h"

using namespace island;

namespace
{
constexpr float KaartRij=1.f/float((blok::Soorten+9)/10);                          // the picture of all kinds: ten in a row, so many rows (Tools/blok/plaatjes.py)
UE::Tasks::FPipe Bewaarpijp{TEXT("BlokkenSave")};
constexpr int Zij=blok::Breed/blok::Stuk,Lagen=blok::Hoog/blok::Stuk,Alle=Zij*Zij*Lagen,Bij=280;      // pieces, and as many crumbs as there can be
enum { VVol,VGaten,VNat,VKruim,VPoort,VLijn,VSpook,VWolk,VAantal };
FVector Punt(double X,double Y,double Z) { return FVector(blok::HoekX+X,blok::HoekY+Y,Z)*100.; }
double Zeebed(double X,double Y) { return Game::Bed(X,Y); }
int Vl(double V) { return FMath::FloorToInt32(V); }

ESound Weggeluid(blok::Klank K)
{
    static const ESound All[]={ESound::blok_gras_weg,ESound::blok_aarde_weg,ESound::blok_steen_weg,ESound::blok_zand_weg,ESound::blok_sneeuw_weg,ESound::blok_hout_weg,ESound::blok_glas_weg,ESound::blok_kristal_weg,ESound::blok_blad_weg,ESound::blok_zacht_weg,ESound::blok_water_weg};
    static_assert(UE_ARRAY_COUNT(All)==int(blok::Klank::Count)); return All[int(K)];
}
ESound Zetgeluid(blok::Klank K)
{
    static const ESound All[]={ESound::blok_gras_zet,ESound::blok_aarde_zet,ESound::blok_steen_zet,ESound::blok_zand_zet,ESound::blok_sneeuw_zet,ESound::blok_hout_zet,ESound::blok_glas_zet,ESound::blok_kristal_zet,ESound::blok_blad_zet,ESound::blok_zacht_zet,ESound::blok_water_zet};
    static_assert(UE_ARRAY_COUNT(All)==int(blok::Klank::Count)); return All[int(K)];
}
}

// The weaver. One order at a time; between two orders everything in it belongs to the game.
struct FBlokWever
{
    struct FKlaar { int Nr; FBlokHuidRef Huid; }; struct FVast { FBlokHuidRef Huid; FVector At; bool bSchaduw; };
    // His own, never touched by the game after the first order.
    blok::Grond G; blok::Schijnsel S; std::vector<bool> Vuil,Ooit; bool bBegonnen=false;
    // The order.
    std::vector<blok::Ruil> Log; std::shared_ptr<const std::vector<uint8_t>> Heel; double X=0.,Y=0.,Z=0.; int Hoeveel=12; bool bPlaat=false;
    // What came of it.
    TArray<FKlaar> Klaar; TArray<FVast> Vast; std::vector<uint32_t> Plaat; int Rest=Alle; double Duur=0.;
    // Kept by the game.
    UE::Tasks::FTask Taak; size_t Gezien=0; unsigned Welk=0;

    void Een(int Nr)
    {
        static thread_local blok::Net N; const int I=Nr%Zij,J=Nr/Zij%Zij,K=Nr/(Zij*Zij); blok::Naai(G,S,I,J,K,N);
        Klaar.Add({Nr,blokhuid::Maak(N,I*blok::Stuk,J*blok::Stuk,blok::Onder+K*blok::Stuk)}); Vuil[size_t(Nr)]=false; Ooit[size_t(Nr)]=true;
    }
    void Werk()
    {
        const double T0=FPlatformTime::Seconds(); Klaar.Reset(); Vast.Reset();
        if(!bBegonnen || Heel) {
            G.Alles()=Heel?*Heel:blok::Basis().Alles(); S.Alles(G); Vuil.assign(size_t(Alle),true); if(!bBegonnen) Ooit.assign(size_t(Alle),false); Heel.reset();
            if(!bBegonnen) { bBegonnen=true; Begin(); }
        }
        if(!Log.empty()) {
            // What he did in one picture lies together. What lies far apart is done one by one.
            blok::Cel Van{blok::Breed,blok::Breed,blok::Hoog},Tot{0,0,0}; for(const blok::Ruil& R:Log) { G.Alles()[size_t(R.plek)]=R.nieuw; const blok::Cel C=blok::Uit(R.plek); Van={FMath::Min(Van.i,C.i),FMath::Min(Van.j,C.j),FMath::Min(Van.k,C.k)}; Tot={FMath::Max(Tot.i,C.i),FMath::Max(Tot.j,C.j),FMath::Max(Tot.k,C.k)}; }
            if(Tot.i-Van.i<24 && Tot.j-Van.j<24) S.Rond(G,Van,Tot,Vuil);
            else if(Log.size()<40) for(const blok::Ruil& R:Log) { const blok::Cel C=blok::Uit(R.plek); S.Rond(G,C,C,Vuil); }
            else { S.Alles(G); Vuil.assign(size_t(Alle),true); }
            Log.clear(); for(int N=0;N<Alle;N++) if(Vuil[size_t(N)] && Ooit[size_t(N)]) Een(N);
        }
        // And those that were never drawn: what is near him first.
        const auto Ver=[&](int N) { const double A=(N%Zij+.5)*blok::Stuk-X,B=(N/Zij%Zij+.5)*blok::Stuk-Y,C=blok::Onder+(N/(Zij*Zij)+.5)*blok::Stuk-Z; return A*A+B*B+C*C; };
        for(int N=Klaar.Num();N<Hoeveel;N++) { int Best=-1; double D=1.e18; for(int K=0;K<Alle;K++) if(Vuil[size_t(K)]) if(const double E=Ver(K);E<D) { D=E; Best=K; } if(Best<0) break; Een(Best); }
        if(bPlaat) { blok::Plattegrond(G,Plaat); bPlaat=false; }
        Rest=0; for(int N=0;N<Alle;N++) Rest+=Vuil[size_t(N)]; Duur=FPlatformTime::Seconds()-T0;
    }
    // What never changes: under the island, and the gate in his garden: a small rainbow of the same blocks as the large one here.
    void Begin()
    {
        blok::Laag Rand; blok::Rok(Rand.punt,Rand.hoek,G,&Zeebed,blok::HoekX,blok::HoekY); Vast.Add({blokhuid::Maak(Rand,0.,0.,0.),Punt(0.,0.,0.),false});
        auto Klein=MakeUnique<blok::Grond>(); auto Licht=MakeUnique<blok::Schijnsel>(); constexpr int I0=24,J0=24,K0=20; const uint8_t Stijl[5]={blok::GlimPaars,blok::GlimPaars,blok::GlimBlauw,blok::GlimGroen,blok::GlimGeel};
        for(int K=0;K<5;K++) for(int J:{-3,3}) Klein->Zet(I0,J0+J,K0+K,Stijl[K]);
        for(int J=-2;J<=2;J++) Klein->Zet(I0,J0+J,K0+5,blok::GlimOranje); for(int J=-1;J<=1;J++) Klein->Zet(I0,J0+J,K0+6,blok::GlimRood); Licht->Alles(*Klein);
        const blok::Doorgang& D=blok::Tuin(); blok::Net N;
        for(int J=(J0-3)/blok::Stuk;J<=(J0+3)/blok::Stuk;J++) for(int K=K0/blok::Stuk;K<=(K0+6)/blok::Stuk;K++) { blok::Naai(*Klein,*Licht,I0/blok::Stuk,J,K,N); if(!N.vol.hoek.empty()) Vast.Add({blokhuid::Maak(N,I0+.5,J0+.5,blok::Onder+K0),FVector(D.x,D.y,D.z)*100.,true}); }
    }
};

// ---------------------------------------------------------------- made once, behind the curtain
UIslandBlokVel* UIslandBlokShow::Nieuw(const FVector& At,bool bSchaduw)
{
    auto* One=NewObject<UIslandBlokVel>(Pawn); One->SetMobility(EComponentMobility::Movable); One->SetWorldLocation(At); One->SetCastShadow(bSchaduw); One->Kleed(Verf[VVol],Verf[VGaten],Verf[VNat]);
    One->SetCachedMaxDrawDistance(420000.f); One->RegisterComponent(); return One;
}

void UIslandBlokShow::Ready(AIslandPilot* Owner)
{
    Pawn=Owner; Rit=NewObject<UIslandBlokRitShow>(Pawn); Rit->RegisterComponent(); Rit->Ready(Pawn);
    static const TCHAR* Namen[VAantal]={TEXT("Vol"),TEXT("Gaten"),TEXT("Nat"),TEXT("Kruim"),TEXT("Poort"),TEXT("Lijn"),TEXT("Spook"),TEXT("Wolk")};
    for(const TCHAR* Each:Namen) { const FString Naam=FString::Printf(TEXT("/Game/Blok/M_Blok%s.M_Blok%s"),Each,Each); Verf.Add(LoadObject<UMaterialInterface>(nullptr,*Naam)); if(!Verf.Last()) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_BLOK_MISSING %s"),Each); }
    Kaart=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Blok/T_BlokKaart.T_BlokKaart"));
    auto* Kubus=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")); auto* Vlak=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    Stukken.SetNum(Alle);
    const auto Rijtje=[&](UMaterialInterface* Skin,int Floats,bool bSchaduw) {
        auto* One=NewObject<UInstancedStaticMeshComponent>(Pawn); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision); One->SetStaticMesh(Kubus); One->SetMaterial(0,Skin);
        One->SetAffectDynamicIndirectLighting(false); One->bAffectDistanceFieldLighting=false; One->SetVisibleInRayTracing(false); One->SetCastShadow(bSchaduw); One->SetHasPerInstancePrevTransforms(true); One->SetNumCustomDataFloats(Floats); return One;
    };
    Kruimels=Rijtje(Verf[VKruim],4,true); { TArray<FTransform> Weg; Weg.Init(FTransform(FQuat::Identity,Punt(0.,0.,-20.),FVector(.0005)),Bij); Kruimels->AddInstances(Weg,false,true); } Kruimels->SetWorldLocation(FVector::ZeroVector); Kruimels->RegisterComponent(); Bits.SetNum(Bij);
    // The clouds: a few flat blocks each, as large as a house, all at their own height so that no two sides lie in one plane.
    Wolken=Rijtje(Verf[VWolk],0,false); FRandomStream Lot(2712);
    for(int N=0;N<26;N++) {
        const FVector Mid(Lot.FRandRange(-270.f,270.f),Lot.FRandRange(-270.f,270.f),Lot.FRandRange(84.f,103.f)); const int Hoeveel=2+Lot.RandRange(0,3);
        for(int K=0;K<Hoeveel;K++) { const double A=4.*Lot.RandRange(2,6),B=4.*Lot.RandRange(2,5); Dozen.Add({Mid+FVector(4.*Lot.RandRange(-3,3),4.*Lot.RandRange(-2,2),K*.7+.11*N*.13),FVector(A,B,3.6+K*.5)}); }
    }
    { TArray<FTransform> Eerst; for(const FDoos& D:Dozen) Eerst.Add(FTransform(FQuat::Identity,Punt(96.+D.At.X,96.+D.At.Y,D.At.Z),D.Maat)); Wolken->AddInstances(Eerst,false,true); } Wolken->SetCullDistances(330000,420000); Wolken->RegisterComponent();
    // The line round the block he points at: twelve thin bars.
    Lijn=NewObject<UProceduralMeshComponent>(Pawn); Lijn->SetMobility(EComponentMobility::Movable); Lijn->SetCollisionEnabled(ECollisionEnabled::NoCollision); Lijn->SetCastShadow(false); Lijn->SetAffectDynamicIndirectLighting(false); Lijn->bAffectDistanceFieldLighting=false; Lijn->SetVisibleInRayTracing(false);
    {
        TArray<FVector> P,Uit; TArray<int32> I; const double E=50.7,T=1.5;       // Uit: away from the middle of its bar, so that the material can make it thinner close by
        for(int As=0;As<3;As++) for(int A:{-1,1}) for(int B:{-1,1}) {
            const int U=(As+1)%3,W=(As+2)%3,N0=P.Num(); for(int C=0;C<8;C++) { FVector Q; Q[As]=(C&1?1:-1)*(E+T); Q[U]=A*E+(C&2?T:-T); Q[W]=B*E+(C&4?T:-T); P.Add(Q); FVector D=FVector::ZeroVector; D[U]=C&2?1.:-1.; D[W]=C&4?1.:-1.; Uit.Add(D.GetSafeNormal()); }
            static constexpr int Zes[6][4]={{0,2,6,4},{1,5,7,3},{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6}}; for(const auto& F:Zes) I.Append({N0+F[0],N0+F[1],N0+F[2],N0+F[0],N0+F[2],N0+F[3]});
        }
        Lijn->CreateMeshSection_LinearColor(0,P,I,Uit,{},{},{},false,false); Lijn->SetMaterial(0,Verf[VLijn]);
    }
    Lijn->SetVisibility(false); Lijn->RegisterComponent();
    // The shimmer: a sheet in each gate.
    const auto Glinster=[&](const FVector& Mid,double Yaw,double Breed_,double Hoog_) {
        auto* One=NewObject<UStaticMeshComponent>(Pawn); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision); One->SetStaticMesh(Vlak); One->SetCastShadow(false); One->SetAffectDynamicIndirectLighting(false); One->bAffectDistanceFieldLighting=false; One->SetVisibleInRayTracing(false);
        auto* Eigen=UMaterialInstanceDynamic::Create(Verf[VPoort],this); One->SetMaterial(0,Eigen); SchijnVerf.Add(Eigen);
        One->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(FVector(-FMath::Sin(Yaw),FMath::Cos(Yaw),0.),FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.)).ToQuat(),Mid*100.,FVector(Breed_,Hoog_,1.))); One->SetCullDistance(60000.f); One->RegisterComponent(); Schijn.Add(One);
    };
    const blok::Doorgang &Thuis=blok::Tuin(),&Hier=blok::Hier();
    Glinster(FVector(Thuis.x,Thuis.y,Thuis.z+Thuis.hoog*.5),Thuis.yaw,Thuis.half*2.+.04,Thuis.hoog+.02); Glinster(FVector(Hier.x,Hier.y,Hier.z+Hier.hoog*.5),Hier.yaw,Hier.half*2.+.04,Hier.hoog);
    Spook=Nieuw(FVector::ZeroVector,false); Spook->Kleed(Verf[VSpook],Verf[VSpook],Verf[VSpook]); Spook->SetVisibility(false);
    InHand=Nieuw(FVector::ZeroVector,true); InHand->SetVisibility(false);
    Wever=MakeShared<FBlokWever>(); Kluis=MakeShared<FBlokKluis,ESPMode::ThreadSafe>();
    // What he built.
    if(!Pawn->bTest) {
        Map=FPaths::ConvertRelativePathToFull(bank::Folder()); FPaths::NormalizeDirectoryName(Map); Kluis->K.map=TCHAR_TO_UTF8(*Map); std::string Verteld;
        const bool bHad=Kluis->K.Lees(spelers::Real(),spelers::Stamp(),[this](const std::string& B) { return Pawn->Game.blokken.Lees(B); },Verteld); Bewaard=Pawn->Game.blokken.Stempel();
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BLOKKEN %s%s"),bHad?TEXT("he built here before"):TEXT("new"),UTF8_TO_TCHAR(Verteld.c_str()));
    }
    BotKlaar1(); Weef();
}

void UIslandBlokShow::EndPlay(const EEndPlayReason::Type Why) { if(Wever && Wever->Taak.IsValid()) Wever->Taak.Wait(); BotStop(); Super::EndPlay(Why); }
bool UIslandBlokShow::Open() const { return Pawn && Pawn->Game.blokken.loopt && (Pawn->Game.blokken.in->muur || Pawn->Game.blokken.in->bot.boek); }
bool UIslandBlokShow::Op() const { return Pawn && Pawn->Game.blokken.loopt; }
int UIslandBlokShow::Nog() const { return Wever?Wever->Rest:Alle; }
FString UIslandBlokShow::Tel() const { int N=0; for(const auto& Each:Stukken) N+=Each && !Each->Bloot(); return FString::Printf(TEXT("%d pieces drawn, %d to go, the last order %.2f ms beside the game; in the game %.3f ms a picture, %.2f at most"),N,Nog(),Wever?Wever->Duur*1000.:0.,Beelden?Kost/Beelden*1000.:0.,Meest*1000.); }
const TCHAR* UIslandBlokShow::Woord() const { if(!Op()) return nullptr; const auto& W=*Pawn->Game.blokken.in; switch(W.Knop()) { case 1: return TEXT("Openmaken!"); case 2: return TEXT("Bouwen!"); case 4: return W.kar.zit?TEXT("Uitstappen!"):TEXT("Instappen!"); case 3: return W.volk.wie[size_t(W.volk.bij)].dier==blok::Dier::Mens?TEXT("Praten!"):TEXT("Aaien!"); default: return nullptr; } }

// ---------------------------------------------------------------- the pieces
void UIslandBlokShow::Weef()
{
    FBlokWever& W=*Wever; auto& B=Pawn->Game.blokken;
    if(W.Taak.IsValid()) {
        if(!W.Taak.IsCompleted()) return;
        W.Taak={};
        for(auto& Each:W.Klaar) {
            auto& One=Stukken[Each.Nr]; if(!One && !Each.Huid) continue;
            if(!One) One=Nieuw(Punt(Each.Nr%Zij*blok::Stuk,Each.Nr/Zij%Zij*blok::Stuk,blok::Onder+Each.Nr/(Zij*Zij)*blok::Stuk));
            One->Draag(MoveTemp(Each.Huid));
        }
        for(auto& Each:W.Vast) if(Each.Huid) { auto* One=Nieuw(Each.At,Each.bSchaduw); One->Draag(MoveTemp(Each.Huid)); Vaste.Add(One); }
        W.Klaar.Reset(); W.Vast.Reset();
        if(!W.Plaat.empty()) {
            if(!Boven) { Boven=UTexture2D::CreateTransient(blok::Plaat,blok::Plaat,PF_B8G8R8A8); Boven->SRGB=true; Boven->AddressX=Boven->AddressY=TA_Clamp; Boven->Filter=TF_Bilinear; Boven->NeverStream=true; Boven->UpdateResource(); }
            auto* Punten=new std::vector<uint32_t>(MoveTemp(W.Plaat)); W.Plaat.clear(); auto* Deel=new FUpdateTextureRegion2D(0,0,0,0,blok::Plaat,blok::Plaat);
            Boven->UpdateTextureRegions(0,1,Deel,blok::Plaat*4,4,reinterpret_cast<uint8*>(Punten->data()),[Punten](uint8*,const FUpdateTextureRegion2D* Oud) { delete Punten; delete Oud; });
        }
    }
    // The next order: what he changed, another island altogether, or just the rest.
    bool bWerk=!W.bBegonnen || W.Rest>0;
    if(B.in) {
        const blok::Wereld& Hij=*B.in; const size_t Tot=Hij.eerder+Hij.log.size();
        if(W.Welk!=Hij.heel || W.Gezien<Hij.eerder) { if(W.Welk || Hij.heel>1) { W.Heel=std::make_shared<const std::vector<uint8_t>>(Hij.g.Alles()); bWerk=true; W.Log.clear(); } else W.Log=Hij.log; W.Welk=Hij.heel; W.Gezien=Tot; bWerk|=!W.Log.empty(); }
        else if(W.Gezien<Tot) { W.Log.assign(Hij.log.begin()+ptrdiff_t(W.Gezien-Hij.eerder),Hij.log.end()); W.Gezien=Tot; bWerk=true; }
    }
    // The picture from above for the map: once everything stands, and after that a second after he changed something.
    bPlaat|=bWerk; if(bPlaat && W.Rest==0 && W.bBegonnen && PlaatOud>1.) { W.bPlaat=bWerk=true; bPlaat=false; PlaatOud=0.; }
    if(!bWerk) return;
    const Pose& P=Pawn->Game.Player(); W.X=FMath::Clamp(P.x-blok::HoekX,0.,double(blok::Breed)); W.Y=FMath::Clamp(P.y-blok::HoekY,0.,double(blok::Breed)); W.Z=P.z; W.Hoeveel=Pawn->bWaking || Pawn->bTest?48:12;
    W.Taak=UE::Tasks::Launch(TEXT("Blokken"),[Zelf=Wever] { Zelf->Werk(); },UE::Tasks::ETaskPriority::High);
}

void UIslandBlokShow::Update(double Dt)
{
    if(!Pawn || !Wever) return;
    const double T0=FPlatformTime::Seconds();
    PlaatOud+=Dt; Weef(); Hoor(Dt); BotTeken(Dt); VolkTeken(Dt); Rit->Update(Dt); Kruim(Dt); Wijs(Dt); if(InHand->IsVisible() && GFrameCounter>HandBeeld+2) InHand->SetVisibility(false); Lucht(Dt); Poorten(Dt); Wacht+=Dt; Keep(false);
    const double Took=FPlatformTime::Seconds()-T0; Kost+=Took; if(Nog()==0) Meest=FMath::Max(Meest,Took); Beelden++;
    if(Pawn->bTest && Beelden>=300 && blok::Eiland::Boven(Pawn->Game.Player().x,Pawn->Game.Player().y,60.)) { UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BLOKKEN_TEL %s"),*Tel()); Kost=Meest=0.; Beelden=0; }
}

// ---------------------------------------------------------------- what just happened
void UIslandBlokShow::Hoor(double Dt)
{
    auto& B=Pawn->Game.blokken; if(!B.in) return;
    // His feet: soft, and every kind has its own.
    if(const blok::Wereld& Hij=*B.in; B.loopt && !Hij.v.los && !Hij.v.zwemt) {
        const double Snel=FMath::Sqrt(Hij.v.vx*Hij.v.vx+Hij.v.vy*Hij.v.vy); Stapje+=Snel*Dt;
        if(Stapje>.78+.09*Snel) { Stapje=0.; const uint8_t S=Hij.g.At(Vl(Hij.v.x),Vl(Hij.v.y),Vl(Hij.v.grond-blok::Onder-.05)); if(S) Pawn->Sounds.Play(Zetgeluid(blok::Van(S).klank),FMath::Min(.17,.06+.017*Snel),0.,Pawn->Effects.Random.FRandRange(1.12f,1.42f)); }
    } else Stapje=.5;
    const blok::Wereld& W=*B.in; const size_t Tot=W.gebeurdEerder+W.gebeurd.size(); if(!bGeteld) { bGeteld=true; Gehoord=Tot; }
    if(Gehoord<W.gebeurdEerder) Gehoord=W.gebeurdEerder;
    int Geluid=0; auto& Lot=Pawn->Effects.Random;
    for(;Gehoord<Tot;Gehoord++) {
        const blok::Gebeurd& G=W.gebeurd[Gehoord-W.gebeurdEerder]; const blok::Aard& A=blok::Van(G.soort); const FVector At=Punt(G.x,G.y,G.z); const bool bHoor=Geluid<3; const double Toon=Lot.FRandRange(.94f,1.07f); if(BotHoor(G,At)) continue;
        const auto Spat=[&](int Hoeveel,double Hard,double Maat,int Tegel,double Glim) {
            double Licht=1.; for(int K=1;K<26;K++) if(blok::Van(W.g.At(Vl(G.x),Vl(G.y),Vl(G.z-blok::Onder)+K)).Dicht()) { Licht=.35; break; }
            this->Spat(At,Hoeveel,Hard,Maat,Tegel,Glim,Licht);
        };
        const auto Klink=[&](ESound S,double Hard,double Snel=1.) { if(bHoor) { Pawn->Sounds.PlayAt(S,Hard,At,Pawn->ViewYaw,14.,Snel*Toon); Geluid++; } };
        switch(G.wat) {
        case blok::Wat::Weg: Klink(Weggeluid(A.klank),.62); Spat(13,1.,.115,A.zij,A.licht?1.:0.); Schud=0.; ++Groef; SlagAt=At; break;
        case blok::Wat::Zet: Klink(Zetgeluid(A.klank),.60); Spat(4,.55,.07,A.zij,A.licht?1.:0.); Schud=0.; ++Bouwde; SlagAt=At; break;
        case blok::Wat::Terug: Klink(ESound::pop,.34,1.25); Spat(3,.6,.07,A.zij,0.); break;
        case blok::Wat::Kist: Klink(ESound::blok_kist,.85); Spat(26,1.5,.10,blok::Van(blok::Goud).zij,1.); Spat(12,1.2,.13,A.zij,1.); Schud=0.; break;
        case blok::Wat::Kan: Klink(ESound::blok_kan,.30); break;
        case blok::Wat::Heet: Klink(ESound::blok_sis,.70); Spat(18,1.6,.10,blok::Van(blok::Lava).zij,1.); break;
        case blok::Wat::Veer: Klink(ESound::blok_veer,.60); Spat(6,.8,.07,blok::Van(blok::Stuiter).zij,0.); break;
        case blok::Wat::Plons: Klink(ESound::splash_small,.55); Spat(16,1.3,.09,blok::Van(blok::Water).zij,0.); break;
        case blok::Wat::Poort: Pawn->Sounds.Play(ESound::blok_poort,.70); break;
        case blok::Wat::Hulp: Klink(ESound::pop,.40,.9); break;
        case blok::Wat::Rol: Pawn->Sounds.Play(ESound::blok_tik,.26,0.,.95+.03*W.vak); Schud=0.; break;
        default: break;
        }
    }
    if(W.sinds<.05) Pawn->CameraWait=FMath::Max(Pawn->CameraWait,1.6);            // as long as he digs and builds the view stays where he turned it
}

void UIslandBlokShow::Spat(const FVector& At,int Hoeveel,double Hard,double Maat,int Tegel,double Glim,double Licht)
{
    auto& Lot=Pawn->Effects.Random;
    for(int N=0;N<Hoeveel;N++) {
        FKruim& K=Bits[Volgend]; const FVector Uit(Lot.FRandRange(-1.f,1.f),Lot.FRandRange(-1.f,1.f),Lot.FRandRange(-.6f,1.f)); K.P=At*.01+Uit*.42; K.V=FVector(Uit.X*2.1,Uit.Y*2.1,2.1+Uit.Z*1.7)*Hard; K.R=FRotator(Lot.FRandRange(0.f,360.f),Lot.FRandRange(0.f,360.f),0.); K.W=FRotator(Lot.FRandRange(-420.f,420.f),Lot.FRandRange(-420.f,420.f),0.);
        K.Maat=Maat*Lot.FRandRange(.6f,1.35f); K.Oud=0.; K.Leeft=Lot.FRandRange(.55f,1.15f); Kruimels->SetCustomData(Volgend,TArray<float>{float(Tegel),Lot.FRand()*.999f,float(Licht),float(Glim)},false); Volgend=(Volgend+1)%Bij; bStil=false;
    }
}

void UIslandBlokShow::Kruim(double Dt)
{
    if(bStil || Dt<=0.) return;
    const auto& B=Pawn->Game.blokken; static const blok::Grond Leeg; const blok::Grond& G=B.in?B.in->g:Leeg; TArray<FTransform> Nu,Was; Nu.Reserve(Bij); Was.Reserve(Bij); bStil=true;
    for(FKruim& K:Bits) {
        const auto Maat=[&] { return FVector(FMath::Max(.0005,K.Maat*FMath::Min(1.,(K.Leeft-K.Oud)*5.))); };
        if(K.Oud>=K.Leeft) { const FTransform Weg(FQuat::Identity,Punt(0.,0.,-20.),FVector(.0005)); Nu.Add(Weg); Was.Add(Weg); continue; }
        Was.Add(FTransform(K.R,K.P*100.,Maat())); K.Oud+=Dt; K.V.Z-=13.*Dt; FVector N=K.P+K.V*Dt; K.R+=K.W*Dt;
        // It hops on the blocks and rolls to a halt.
        const int I=Vl(N.X-blok::HoekX),J=Vl(N.Y-blok::HoekY),H=Vl(N.Z-blok::Onder-K.Maat*.5);
        if(G.Vast(I,J,H)) { if(!G.Vast(I,J,Vl(K.P.Z-blok::Onder-K.Maat*.5))) { N.Z=blok::Onder+H+blok::Van(G.At(I,J,H)).Top()+K.Maat*.5; K.V=FVector(K.V.X*.55,K.V.Y*.55,FMath::Abs(K.V.Z)*.34); K.W*=.6; } else { N.X=K.P.X; N.Y=K.P.Y; K.V.X*=-.3; K.V.Y*=-.3; } }
        K.P=N; bStil=false; Nu.Add(FTransform(K.R,K.P*100.,Maat()));
    }
    stir::Rows(Kruimels,0,Nu,Was);
}

// ---------------------------------------------------------------- what he points at
void UIslandBlokShow::Wijs(double Dt)
{
    const auto& B=Pawn->Game.blokken; const bool bOp=Op() && !Pawn->InMenu() && !B.in->muur; const blok::Wereld* W=B.in.get();
    const bool bLijn=bOp && W->wijst; if(Lijn->IsVisible()!=bLijn) Lijn->SetVisibility(bLijn);
    if(bLijn) {
        // Round what is really there: a slab is half as high.
        const blok::Cel& C=W->raak.cel; const double Top=blok::Van(W->g.At(C)).Top()==.5?.5:1.; const FTransform At(FQuat::Identity,Punt(C.i+.5,C.j+.5,blok::Onder+C.k+Top*.5),FVector(1.,1.,Top));
        if(!Lijn->GetComponentTransform().Equals(At,.01)) { Lijn->SetWorldTransform(At,false,nullptr,ETeleportType::TeleportPhysics); Lijn->ResetSceneVelocity(); }
    }
    // Where his block would come: while he builds or chooses, or when he stands and looks. Not all the time while he walks about.
    Rust=bOp && FMath::Square(W->v.vx)+FMath::Square(W->v.vy)<1.?Rust+Dt:0.; const bool bSpook=bOp && W->kan && !W->toren && Schud>.12 && (Schud<4. || W->sinds<4. || Rust>.6); if(Spook->IsVisible()!=bSpook) Spook->SetVisibility(bSpook);
    if(!bSpook) return;
    if(SpookVan!=W->Hand()) {
        SpookVan=W->Hand(); auto Klein=MakeUnique<blok::Grond>(); static const blok::Schijnsel Donker; blok::Net N; Klein->Zet(8,8,24,uint8_t(SpookVan)); blok::Naai(*Klein,Donker,0,0,1,N); Spook->Draag(blokhuid::Maak(N,8.5,8.5,blok::Onder+24.5));
    }
    const FTransform At(FQuat::Identity,Punt(W->plek.i+.5,W->plek.j+.5,blok::Onder+W->plek.k+.5),FVector(.985));
    if(!Spook->GetComponentTransform().Equals(At,.01)) { Spook->SetWorldTransform(At,false,nullptr,ETeleportType::TeleportPhysics); Spook->ResetSceneVelocity(); }
}

// A little one of what he chose, in his hand.
void UIslandBlokShow::InZijnHand(const FVector& At,const FQuat& Turn)
{
    if(!Op() || !InHand || Pawn->Game.toybox.open || Pawn->Game.pencil.open) return;
    const blok::Wereld& W=*Pawn->Game.blokken.in; if(W.v.zwemt) return;
    bool bHemel=true; for(int K=Vl(W.v.z-blok::Onder)+2;K<blok::Hoog && bHemel;K++) bHemel=!blok::Van(W.g.At(Vl(W.v.x),Vl(W.v.y),K)).Dicht();
    if(const int Wil=W.Hand()*2+int(bHemel);Wil!=HandVan) {
        HandVan=Wil; auto Klein=MakeUnique<blok::Grond>(); static const blok::Schijnsel Donker; blok::Net N; Klein->Zet(8,8,24,uint8_t(W.Hand())); blok::Naai(*Klein,Donker,0,0,1,N);
        for(blok::Laag* L:{&N.vol,&N.gaten,&N.nat}) for(blok::Punt& P:L->punt) { P.dag=bHemel?255:150; P.rood=P.groen=P.blauw=uint8_t(bHemel?0:90); }
        InHand->Draag(blokhuid::Maak(N,8.5,8.5,blok::Onder+24.5));
    }
    InHand->SetWorldTransform(FTransform(Turn,At,FVector(.24))); HandBeeld=GFrameCounter; if(!InHand->IsVisible()) { InHand->SetVisibility(true); InHand->ResetSceneVelocity(); }
}

// ---------------------------------------------------------------- the clouds and the gates
void UIslandBlokShow::Lucht(double Dt)
{
    Drift+=Dt*1.1; WolkOud+=Dt; const Pose& P=Pawn->Game.Player(); const double Ver=FMath::Max(FMath::Abs(P.x-blok::HoekX-96.),FMath::Abs(P.y-blok::HoekY-96.));
    if(Ver>900.?WolkOud<1.:Ver>300.?WolkOud<.1:false) return;
    WolkOud=0.; static double Eerder=0.; const auto Waar=[&](const FDoos& D,double T) {
        const double X=FMath::Fmod(D.At.X+T+270.+54000.,540.)-270.,Rand=FMath::Clamp((270.-FMath::Abs(X))/36.,0.,1.); return FTransform(FQuat::Identity,Punt(96.+X,96.+D.At.Y,D.At.Z),(D.Maat*Rand).ComponentMax(FVector(.0005))); };
    TArray<FTransform> Nu,Was; Nu.Reserve(Dozen.Num()); Was.Reserve(Dozen.Num()); for(const FDoos& D:Dozen) { Was.Add(Waar(D,Eerder)); Nu.Add(Waar(D,Drift)); if(FMath::Abs(Nu.Last().GetLocation().X-Was.Last().GetLocation().X)>5000.) Was.Last()=Nu.Last(); }
    Eerder=Drift; stir::Rows(Wolken,0,Nu,Was);
}

void UIslandBlokShow::Poorten(double Dt)
{
    const Pose& P=Pawn->Game.Player(); const blok::Doorgang* D[2]={&blok::Tuin(),&blok::Hier()};
    for(int N=0;N<2 && N<SchijnVerf.Num();N++) { const double Ver=FMath::Sqrt(FMath::Square(P.x-D[N]->x)+FMath::Square(P.y-D[N]->y)); if(Ver<60. && SchijnVerf[N]) SchijnVerf[N]->SetScalarParameterValue(TEXT("Wakker"),float(FMath::Clamp((9.-Ver)/6.,0.,1.))); }
    // He has just come out of the gate in the garden and stands there as a robot of five metres: the arch hangs between the lens and him. Then it is not drawn, like everything else that stands loose
    // (IslandVeil.cpp); its shadow stays. As long as he can be seen through the opening it is.
    const blok::Doorgang& T=*D[0]; const FVector Oog_=Pawn->Camera->GetComponentLocation()*.01; const double C=FMath::Cos(T.yaw),S=FMath::Sin(T.yaw); const auto Langs=[&](double X,double Y) { return (X-T.x)*C+(Y-T.y)*S; }; const auto Opzij=[&](double X,double Y) { return (Y-T.y)*C-(X-T.x)*S; };
    const double A=Langs(Oog_.X,Oog_.Y),B=Langs(P.x,P.y); Achter-=Dt;
    if(A*B<0. && FMath::Abs(A)<40. && FMath::Abs(B)<40.) {
        const auto& R=Pawn->Game.blokken.rit; const double Top=Pawn->Game.active==Foot?1.7:R.robot?4.9:2.2,Half=Pawn->Game.active==Foot?.2:R.robot?1.:.9,F=A/(A-B),Oa=Opzij(Oog_.X,Oog_.Y),Ob=Opzij(P.x,P.y);
        for(double H:{.15,.5,.95}) for(double K:{-1.,0.,1.}) { const double O=FMath::Abs(FMath::Lerp(Oa,Ob+K*Half,F)),Z=FMath::Lerp(Oog_.Z,P.z+H*Top,F)-T.z; if((O>T.half-.1 && O<T.half+1.1 && Z<T.hoog+.1) || (O<T.half+1.1 && Z>T.hoog-.1 && Z<T.hoog+2.1)) Achter=.4; }
    }
    if(const bool bBoog=Achter<=0.;bBoog!=bBoogTe) { bBoogTe=bBoog; for(int N=1;N<Vaste.Num();N++) if(Vaste[N]) { Vaste[N]->bCastHiddenShadow=true; Vaste[N]->SetVisibility(bBoog); } if(Schijn.Num() && Schijn[0]) Schijn[0]->SetVisibility(bBoog); }
}

// ---------------------------------------------------------------- the picture
bool UIslandBlokShow::Lens(bool bMay) { return bMay && Op(); }
bool UIslandBlokShow::Verlaat() { const bool Was=bOns; bOns=false; return Was; }
bool UIslandBlokShow::Sprong()
{
    const auto& B=Pawn->Game.blokken; if(B.door==Deur) return false;
    Deur=B.door; Pawn->ViewYaw+=B.draaide; Oog.vers=true; bOns=false; bKnip=true; Pawn->CameraWait=FMath::Max(Pawn->CameraWait,1.2); return true;
}
void UIslandBlokShow::Kijk(double Dt,const FTransform& Before)
{
    const blok::Wereld& W=*Pawn->Game.blokken.in; const FVector Hoofd=Punt(W.v.x,W.v.y,W.v.z+1.45);
    if(!bOns) { bOns=true; Oog.vers=true; Van=Before.GetLocation(); VanDraai=Before.GetRotation(); Meng=bKnip || Dt<=0. || FVector::Dist(Van,Hoofd)>1500.?1.:0.; bKnip=false; }
    Oog.Stap(W.g,W.v.x,W.v.y,W.v.z,Pawn->ViewYaw,Pawn->ViewPitch,1.,Dt);
    FVector At=Punt(Oog.x,Oog.y,Oog.z); FQuat Draai=FRotator(FMath::RadiansToDegrees(Pawn->ViewPitch),FMath::RadiansToDegrees(Pawn->ViewYaw),0.).Quaternion();
    if(Meng<1.) { Meng=FMath::Min(1.,Meng+Dt/.7); const double T=Meng*Meng*(3.-2.*Meng); At=FMath::Lerp(Van,At,T); Draai=FQuat::Slerp(VanDraai,Draai,T); }      // it flows in from where the other picture stood
    Pawn->Camera->SetWorldLocationAndRotation(At,Draai); DichtBij=FVector::Dist(At,Hoofd)*.01;
}

// ---------------------------------------------------------------- his hands
void UIslandBlokShow::Read(Control& C,APlayerController* PC,double Dt)
{
    auto& B=Pawn->Game.blokken; auto& H=C.blok;
    const auto Key=[&](FKey K) { return PC->IsInputKeyDown(K); }; const auto Press=[&](FKey K) { return PC->WasInputKeyJustPressed(K); }; const auto As=[&](FKey K) { return double(PC->GetInputAnalogKeyState(K)); };
    Rit->Read(C,PC,Dt);
    if(!Op() || Pawn->Game.toybox.open || Pawn->Game.pencil.open) { bGraaf=bZet=bVierkant=false; return; }
    const blok::Wereld& W=*B.in; const bool Water=W.v.zwemt;
    {   // Where the picture looks.
        const FVector E=Pawn->Camera->GetComponentLocation()*.01,D=Pawn->Camera->GetForwardVector(); H.richt=true; H.oog[0]=E.X; H.oog[1]=E.Y; H.oog[2]=E.Z; H.lijn[0]=D.X; H.lijn[1]=D.Y; H.lijn[2]=D.Z;
    }
    if(BotRead(C,PC,Dt)) { Pawn->bMouseGo=Pawn->bMouseStop=false; if(!W.bot.boek) { const double Voor1=FMath::Max(0.,As(EKeys::Gamepad_LeftY)); C.go=Key(EKeys::W)||Key(EKeys::Up)?1.:Voor1>.12?Voor1:0.; C.jump=Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom); } return; }
    Pawn->bMouseGo=Pawn->bMouseStop=false;                                   // here the buttons of the mouse are his hands
    if(W.kar.zit) {                                                          // the mine cart drives like everything else with wheels: W and S, the mouse, the stick or R2 and L2
        const auto Duw1=[&](double Knop,FKey A,FKey Pijl,FKey Muis1,double Stok) { return FMath::Max3(Key(A)||Key(Pijl)||Key(Muis1)?1.:0.,Knop>.1?Knop:0.,Stok>.2?Stok:0.); }; const double Ly=As(EKeys::Gamepad_LeftY);
        C.go=Duw1(As(EKeys::Gamepad_RightTriggerAxis),EKeys::W,EKeys::Up,EKeys::LeftMouseButton,Ly); C.brake=Duw1(As(EKeys::Gamepad_LeftTriggerAxis),EKeys::S,EKeys::Down,EKeys::RightMouseButton,-Ly);
        C.steer=C.up=0.; C.jump=Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom); C.horn=Press(EKeys::H)||Press(EKeys::MiddleMouseButton)||Press(EKeys::Gamepad_LeftShoulder); C.build=false; bGraaf=bZet=bVierkant=false; return;
    }
    const double Voor=FMath::Max(0.,As(EKeys::Gamepad_LeftY)); C.go=Key(EKeys::W)||Key(EKeys::Up)?1.:Voor>.12?Voor:0.;
    C.jump=Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom); C.horn=Press(EKeys::H);
    if(!W.muur) C.up=double(Key(EKeys::SpaceBar)||(!Pawn->Fingers.Hush && Key(EKeys::Gamepad_FaceButton_Bottom)))-double(Water && (Key(EKeys::LeftControl)||Key(EKeys::RightControl)||Key(EKeys::C)||(!Pawn->Fingers.Hush && Key(EKeys::Gamepad_FaceButton_Right))));
    static const FKey Cijfers[blok::Vakken]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    const int Rol=int(Press(EKeys::MouseScrollDown)||Press(EKeys::Gamepad_RightShoulder))-int(Press(EKeys::MouseScrollUp)||Press(EKeys::Gamepad_LeftShoulder));
    const bool Muurknop=Press(EKeys::MiddleMouseButton)||(!Water && (Press(EKeys::C)||Press(EKeys::Gamepad_FaceButton_Right)));

    if(W.muur) {
        // The wall: pointing and clicking, or walking over it with the stick.
        C.go=C.brake=C.steer=C.up=0.; C.jump=C.use=C.build=C.whistle=C.horn=false; bGraaf=bZet=false;
        const int N=blok::Soorten; const auto Ernaast=[&](int Van1,int Stap) { for(int K=0;K<N;K++) { Van1=(Van1+Stap+N)%N; if(blok::Van(uint8_t(Van1)).kies) return Van1; } return Cursor; };
        const double Sx=FMath::Abs(As(EKeys::Gamepad_LeftX))>FMath::Abs(As(EKeys::Gamepad_RightX))?As(EKeys::Gamepad_LeftX):As(EKeys::Gamepad_RightX),Sy=FMath::Abs(As(EKeys::Gamepad_LeftY))>FMath::Abs(As(EKeys::Gamepad_RightY))?As(EKeys::Gamepad_LeftY):As(EKeys::Gamepad_RightY);
        int Dx=int(Press(EKeys::Gamepad_DPad_Right)||Press(EKeys::Right)||Press(EKeys::D))-int(Press(EKeys::Gamepad_DPad_Left)||Press(EKeys::Left)||Press(EKeys::A))+Rol,Dy=int(Press(EKeys::Gamepad_DPad_Down)||Press(EKeys::Down)||Press(EKeys::S))-int(Press(EKeys::Gamepad_DPad_Up)||Press(EKeys::Up)||Press(EKeys::W));
        Loop-=Dt; if(FMath::Abs(Sx)<.45 && FMath::Abs(Sy)<.45) Loop=0.; else if(Loop<=0.) { if(FMath::Abs(Sx)>=FMath::Abs(Sy)) Dx+=Sx>0.?1:-1; else Dy+=Sy>0.?-1:1; Loop=Loop<-.5?.30:.16; }
        // Above the first row stands Bouwbot: with him he goes to the picture book.
        int Eerder1=0; for(int S=1;S<Cursor;S++) Eerder1+=blok::Van(uint8_t(S)).kies; if(Cursor==0) { if(Dy>0||Dx) { Cursor=Ernaast(0,1); for(int K=0;Dy>0 && K<Groep/2;K++) Cursor=Ernaast(Cursor,1); } } else if(Dy<0 && Eerder1<Groep) Cursor=0; else {
            if(Dx) Cursor=Ernaast(Cursor,Dx>0?1:-1);
            for(int K=0;Dy && K<Groep;K++) Cursor=Ernaast(Cursor,Dy>0?1:-1); }
        if(Dx||Dy) Pawn->Sounds.Click(ESound::blok_tik,.2);
        const bool Klik=Press(EKeys::LeftMouseButton);
        if((Klik && Pawn->Target.Act==AIslandPilot::EAct::Blok && Pawn->Target.Value==2999) || (Cursor==0 && (Press(EKeys::Gamepad_FaceButton_Bottom)||Press(EKeys::Enter)||Press(EKeys::SpaceBar))) || Press(EKeys::B)) { H.muur=true; H.boek=true; Cursor=W.Hand(); }
        else if(Klik && Pawn->Target.Act==AIslandPilot::EAct::Blok) { if(Pawn->Target.Value>=1000) H.vak=Pawn->Target.Value-1000; else { H.kies=Pawn->Target.Value; H.muur=true; } }
        else if(Press(EKeys::Gamepad_FaceButton_Bottom)||Press(EKeys::Enter)||Press(EKeys::SpaceBar)) { H.kies=Cursor; H.muur=true; }
        else if(Muurknop||Press(EKeys::Escape)||Press(EKeys::RightMouseButton)||Press(EKeys::E)||Press(EKeys::Gamepad_FaceButton_Top)||Press(EKeys::Gamepad_FaceButton_Left)) H.muur=true;
        for(int K=0;K<blok::Vakken;K++) if(Press(Cijfers[K])) H.vak=K;
        return;
    }
    const bool Trek=As(EKeys::Gamepad_RightTriggerAxis)>.3,Duw=As(EKeys::Gamepad_LeftTriggerAxis)>.3;
    bGraaf=(bGraaf||Press(EKeys::LeftMouseButton)) && Key(EKeys::LeftMouseButton); bZet=(bZet||Press(EKeys::RightMouseButton)) && Key(EKeys::RightMouseButton);
    H.weg=bGraaf||Trek; H.zet=(bZet||Duw) && !H.weg; H.rol=Rol; for(int K=0;K<blok::Vakken;K++) if(Press(Cijfers[K])) H.vak=K;
    if(Muurknop) { H.muur=true; Cursor=W.Hand(); }
    if(Press(EKeys::B)) { H.boek=true; C.build=false; }                       // the B of building: on this island that is the book of Bouwbot
    // The square does what there is to do here; otherwise it takes the last block back.
    const bool Vierkant=Press(EKeys::Gamepad_FaceButton_Left); if(Vierkant && !Woord()) { bVierkant=true; C.use=false; C.grip=0; }
    bVierkant=bVierkant && Key(EKeys::Gamepad_FaceButton_Left); H.terug=Key(EKeys::Z)||bVierkant;
}

// The same hands, moved by a list.
bool UIslandBlokShow::FilmStep(const FString& Channel,double Value,double,Control& Input)
{
    if(!Channel.StartsWith(TEXT("blok"))) return false;
    const FString C=Channel.Mid(4); auto& H=Input.blok; if(Rit->FilmStep(C,Value)) return true;
    if(C==TEXT("weg")) Robot.weg=Value>0.; else if(C==TEXT("zet")) Robot.zet=Value>0.; else if(C==TEXT("terug")) Robot.terug=Value>0.;
    else if(C==TEXT("vak")) H.vak=int(Value); else if(C==TEXT("kies")) H.kies=int(Value); else if(C==TEXT("muur")) { H.muur=true; if(const auto* W=Pawn->Game.blokken.in.get()) Cursor=W->Hand(); }
    else if(C==TEXT("hoog")) { Robot.hoog=true; Robot.Hoog=Value; } else if(C==TEXT("draai")) { Robot.draai=true; Robot.Draai=Value; } else if(C==TEXT("los")) { Robot=FRobot(); if(auto* W=Pawn->Game.blokken.in.get()) W->muur=false; }
    else if(C==TEXT("boek")) H.boek=true; else if(C==TEXT("bouw")) { Blad=int(Value); H.bouw=Blad; } else if(C==TEXT("blad")) Blad=int(Value); else if(C==TEXT("hier")) H.bouwhier=true; else if(C==TEXT("af")) H.af=true; else if(C==TEXT("bloem")) { if(auto* W=Pawn->Game.blokken.in.get()) W->bot.Snel(); }
    else UE_LOG(LogTemp,Warning,TEXT("ISLAND_FILM does not know %s"),*Channel);
    return true;
}
void UIslandBlokShow::FilmDraw(Control& Input,double Dt)
{
    const double Mee=1.-FMath::Exp(-5.*Dt); if(Robot.hoog) Pawn->ViewPitch+=(Robot.Hoog-Pawn->ViewPitch)*Mee; if(Robot.draai) Pawn->ViewYaw+=FMath::FindDeltaAngleRadians(Pawn->ViewYaw,Robot.Draai)*Mee; if(Robot.hoog||Robot.draai) Pawn->CameraWait=1.35;
    Rit->FilmDraw(Input);
    if(!Op()) return;
    auto& H=Input.blok; const FVector E=Pawn->Camera->GetComponentLocation()*.01,D=Pawn->Camera->GetForwardVector();
    H.richt=true; H.oog[0]=E.X; H.oog[1]=E.Y; H.oog[2]=E.Z; H.lijn[0]=D.X; H.lijn[1]=D.Y; H.lijn[2]=D.Z; H.weg=Robot.weg; H.zet=Robot.zet && !Robot.weg; H.terug=Robot.terug;
}

// ---------------------------------------------------------------- the row and the wall
namespace
{
void Blokje(FSketch& K,UTexture2D* Kaart,int Soort,double X,double Y,double D,double Alpha=1.,double Spin=0.)
{
    if(!Kaart || Soort<=0) return;
    for(int Pas=0;Pas<2;Pas++) K.Hud->DrawTexture(Kaart,float((X-D*.5)*K.S),float((Y-D*.5+(Pas?0.:D*.05))*K.S),float(D*K.S),float(D*K.S),Soort%10*.1f,Soort/10*KaartRij,.1f,KaartRij,Pas?FLinearColor(1.f,1.f,1.f,float(Alpha)):FLinearColor(0.f,.01f,.04f,float(.45*Alpha)),BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
}
// A mouse with one of its buttons lit.
void Muis(FSketch& K,double X,double Y,double D,bool Rechts)
{
    K.Plate(X,Y,D*.72,D,K.Navy,D*.34); K.Plate(X,Y,D*.60,D*.88,K.White,D*.28); K.Plate(X+(Rechts?1.:-1.)*D*.15,Y-D*.22,D*.26,D*.40,K.Coral,D*.12); K.Plate(X,Y-D*.20,D*.05,D*.44,K.Navy,D*.02);
}
}

bool UIslandBlokShow::Embleem(FSketch& K,const FString& Naam,double X,double Y,double D,FLinearColor Tint) const
{
    if(Naam!=TEXT("Blokkeneiland") || !Kaart) return false;
    const int Soort=blok::KristalBlauw; K.Hud->DrawTexture(Kaart,float((X-D*.5)*K.S),float((Y-D*.5)*K.S),float(D*K.S),float(D*K.S),Soort%10*.1f,Soort/10*KaartRij,.1f,KaartRij,Tint,BLEND_Translucent); return true;
}
void UIslandBlokShow::Draw(FSketch& K)
{
    if(!Op() || Pawn->Game.pencil.open) { Rij=0.; return; }
    const blok::Wereld& W=*Pawn->Game.blokken.in; Rij=FMath::Min(1.,Rij+K.Dt*4.); Schud+=K.Dt; const double In1=1.-FMath::Square(1.-Rij);
    // The middle of the picture: a dot, so that he sees where he points.
    if(W.recht || W.wijst) { const double D=W.recht?7.:5.; K.Disc(K.X0,K.H*.5,D+4.,K.Faded(K.Navy,.55)); K.Disc(K.X0,K.H*.5,D,K.Faded(K.White,W.recht?.95:.55)); }
    if(W.bot.kiest>=0) { BotRij(K); return; }
    const double Stap=FMath::Min(66.,(K.W-150.)/(blok::Vakken+.4)),Y=K.H-Stap*.5-12.+(1.-In1)*110.; double X=K.X0-Stap*(blok::Vakken-1)*.5;
    K.Card(K.X0,Y,Stap*(blok::Vakken+.25),Stap+10.,K.Glass,20.);
    for(int I=0;I<blok::Vakken;I++,X+=Stap) {
        const bool Mijn=I==W.vak; const double Up=glass::Spring(glass::Id(77,I),Mijn?1.:0.,320.,19.),D=Stap*(.96+.20*Up),Pop=Mijn && Schud<.2?.10*FMath::Sin(PI*Schud/.2):0.;
        if(Up>.02) { K.Plate(X,Y-7.*Up,Stap*(.92+.12*Up)+6.,Stap*(.92+.12*Up)+6.,K.Faded(K.White,Up),17.); K.Plate(X,Y-7.*Up,Stap*(.92+.12*Up),Stap*(.92+.12*Up),K.Faded(K.Blue,Up),15.); }
        Blokje(K,Kaart,W.rij[size_t(I)],X,Y-8.*Up,D*(1.+Pop));
    }
    // To the wall with all the others: four little ones, and its key.
    const double Wx=K.X0+Stap*(blok::Vakken+.25)*.5+Stap*.56; K.Coin(Wx,Y,Stap*.98,K.White); K.Coin(Wx,Y,Stap*.88,Ink(0x1f74f5)); static const int Vier[4]={blok::WolRood,blok::KristalBlauw,blok::GlimGeel,blok::BladRoze};
    for(int N=0;N<4;N++) Blokje(K,Kaart,Vier[N],Wx+(N%2?1.:-1.)*Stap*.17,Y+(N/2?1.:-1.)*Stap*.16,Stap*.36);
    if(!W.v.zwemt) K.Key(K.Pad?TEXT("B"):TEXT("C"),Wx+Stap*.36,Y+Stap*.36,24.);      // in the water that key dives
    if(K.Pad) { const double E=Stap*(blok::Vakken+.25)*.5; K.Key(TEXT("LB"),K.X0-E-4.,Y-Stap*.46,24.); K.Key(TEXT("RB"),K.X0+E+4.,Y-Stap*.46,24.); }
    // Until he has done it a few times: which button takes one away, and which puts one down.
    const bool Vraagt=!Pawn->Prompt().IsEmpty();                              // the yellow card of the E key stands there now
    const auto Les=[&](bool Rechts,int Vaak) {
        if(Rechts?W.kan:W.wijst) Kon[Rechts]=K.Now;                                // only where there is something to take away, or a place to put one; a glance aside does not make it blink
        const double T=glass::Slide(glass::Id(78,Rechts),Vaak<4 && !Vraagt && K.Now-Kon[Rechts]<.6 && K.Now>=Kon[Rechts]?1.:0.,5.); if(T<.02) return; const double Lx=K.X0+FMath::Min(Stap*(blok::Vakken+.25)*.5-58.,K.W*.5-70.)-(Rechts?0.:124.),Ly=Y-Stap*.5-42.+2.*K.Beat*(Rechts?-1.:1.);      // side by side above the right end of the row: he himself walks left of the middle and stays free
        K.Card(Lx,Ly,116.,56.,K.Faded(K.Glass,T),20.,T); if(K.Pad) K.Key(Rechts?TEXT("LT"):TEXT("RT"),Lx-27.,Ly,34.,T); else if(T>.6) Muis(K,Lx-28.,Ly,42.,Rechts);
        const double Ga=FMath::Frac(K.Now*.8); const int Soort=Rechts?W.Hand():int(blok::Gras);
        if(Rechts) Blokje(K,Kaart,Soort,Lx+27.,Ly-16.*(1.-FMath::Min(1.,Ga*2.2)),42.,T*FMath::Min(1.,.45+Ga*3.));
        else if(Ga<.55) Blokje(K,Kaart,Soort,Lx+27.+(Ga>.3?1.6*FMath::Sin(Ga*90.):0.),Ly,42.,T); else for(int N=0;N<5;N++) { const double A=N*1.257+.5,R=(Ga-.55)*58.; Blokje(K,Kaart,Soort,Lx+27.+R*FMath::Cos(A),Ly+R*FMath::Sin(A)*.8+R*R*.012,13.,T*(1.-.6*(Ga-.55)/.45),A*57.); }
    };
    if(!W.v.zwemt) { Les(false,Groef); Les(true,Bouwde); }
}

void UIslandBlokShow::Wand(FSketch& K)
{
    if(Pawn->Game.blokken.in->bot.boek) { BotBoek(K); return; }
    const blok::Wereld& W=*Pawn->Game.blokken.in; Muur=glass::Slide(glass::Id(79,1),1.,10.,0.); constexpr double Kopje=78.; TArray<int> Al; for(int S=1;S<blok::Soorten;S++) if(blok::Van(uint8_t(S)).kies) Al.Add(S);
    const double B=K.W-56.,Hh=K.H-150.-Kopje; int Kol=12; double Vak1=0.; for(int N=6;N<=16;N++) { const int R=(Al.Num()+N-1)/N; const double E=FMath::Min(B/N,Hh/R); if(E>Vak1+.01) { Vak1=E; Kol=N; } } Vak1=FMath::Min(Vak1,92.); Groep=Kol;
    const int Rijen=(Al.Num()+Kol-1)/Kol; const double X0=K.X0-Vak1*(Kol-1)*.5,Y0=(K.H-96.+Kopje)*.5-Vak1*(Rijen-1)*.5+4.;
    K.Rect(Ink(0x030c24,.45f),0.,0.,K.W,K.H); K.Card(K.X0,(K.H-96.+Kopje)*.5+4.,Vak1*Kol+34.,Vak1*Rijen+34.,K.Glass,34.);
    {   // Bouwbot looks over the edge: to his picture book.
        const double Yb=Y0-Vak1*.5-17.-34.; const bool Over=K.Spot(AIslandPilot::EAct::Blok,2999,K.X0,Yb,150.,72.); if(Over) Cursor=0; const double Up=glass::Spring(glass::Id(80,0),Cursor==0?1.:0.,420.,22.);
        K.Card(K.X0,Yb+6.,136.+10.*Up,62.+6.*Up,Up>.5?K.Blue:K.Glass,22.); BotGezicht(K,K.X0-34.,Yb+6.,50.+8.*Up); if(Prenten.Num() && Prenten[0] && Prenten[0]->GetResource()) { const double D=62.+8.*Up; K.Hud->DrawTexture(Prenten[0],float((K.X0+32.-D*.5)*K.S),float((Yb+4.-D*.5)*K.S),float(D*K.S),float(D*K.S),0.f,0.f,1.f,1.f,FLinearColor::White,BLEND_Translucent); }
        if(!K.Pad) K.Key(TEXT("B"),K.X0+72.,Yb+30.,24.); }
    for(int N=0;N<Al.Num();N++) {
        const int S=Al[N]; const double X=X0+N%Kol*Vak1,Y=Y0+N/Kol*Vak1; const bool Over=K.Spot(AIslandPilot::EAct::Blok,S,X,Y,Vak1,Vak1); if(Over && Cursor!=S) { Cursor=S; }
        const bool Mijn=S==Cursor; const double Up=glass::Spring(glass::Id(80,S),Mijn?1.:0.,420.,22.),D=Vak1*(.98+.12*Up);
        if(Up>.02) { K.Plate(X,Y,Vak1*.97+4.,Vak1*.97+4.,K.Faded(K.Lemon,Up),18.); K.Plate(X,Y,Vak1*.97-3.,Vak1*.97-3.,K.Faded(K.Blue,Up),16.); }
        Blokje(K,Kaart,S,X,Y-2.*Up,D);
    }
    // His row below it: the place where it will come.
    const double Stap=FMath::Min(62.,(K.W-100.)/(blok::Vakken+.4)),Yr=K.H-Stap*.5-10.; double Xr=K.X0-Stap*(blok::Vakken-1)*.5; K.Card(K.X0,Yr,Stap*(blok::Vakken+.25),Stap+8.,K.Glass,20.);
    for(int I=0;I<blok::Vakken;I++,Xr+=Stap) { const bool Mijn=I==W.vak; K.Spot(AIslandPilot::EAct::Blok,1000+I,Xr,Yr,Stap,Stap); if(Mijn) { K.Plate(Xr,Yr,Stap+4.,Stap+4.,K.Lemon,17.); K.Plate(Xr,Yr,Stap-3.,Stap-3.,K.Blue,15.); } Blokje(K,Kaart,Mijn?Cursor:W.rij[size_t(I)],Xr,Yr,Stap*(Mijn?1.04+.03*K.Beat:.94)); }
    if(K.Pad) { K.Key(TEXT("A"),K.X0+Stap*5.4,Yr,34.); K.Key(TEXT("B"),K.W-44.,40.,34.); }
    K.Finger();
}

// The island on the maps, as it is now.
namespace { FLinearColor Schemer(double Night) { return FMath::Lerp(FLinearColor::White,FLinearColor(.24f,.29f,.50f),float(Night)); } }
void UIslandBlokShow::Kompas(const FSketch& K,const TArray<FVector2D>& Desk,const TArray<FVector2D>& World,int Rings,int Spokes,double Night) const
{
    if(!Boven || !Boven->GetResource() || !World.Num() || FMath::Max(FMath::Abs(World[0].X-blok::HoekX-96.),FMath::Abs(World[0].Y-blok::HoekY-96.))>2500.) return;
    TArray<FCanvasUVTri> Fan; Fan.Reserve(Rings*Spokes*2); const FLinearColor C=Schemer(Night); const auto Uv=[&](int N) { return FVector2D((World[N].X-blok::HoekX+4.)/blok::Plaat,(World[N].Y-blok::HoekY+4.)/blok::Plaat); };
    const auto Bij1=[&](int A,int B,int D) { FCanvasUVTri T; T.V0_Pos=Desk[A]; T.V1_Pos=Desk[B]; T.V2_Pos=Desk[D]; T.V0_UV=Uv(A); T.V1_UV=Uv(B); T.V2_UV=Uv(D); T.V0_Color=T.V1_Color=T.V2_Color=C; Fan.Add(T); };
    for(int N=0;N<Rings;N++) for(int I=0;I<Spokes;I++) { const int J=(I+1)%Spokes,A=N*Spokes; if(N) Bij1(A+I,A+J,A+Spokes+J); Bij1(A+I,A+Spokes+J,A+Spokes+I); }
    K.Triangles(Fan,Boven->GetResource());
}
void UIslandBlokShow::OpKaart(const FSketch& K,TFunctionRef<FVector2D(double,double)> On,double Left,double Right,double Night) const
{
    if(!Boven || !Boven->GetResource()) return;
    const FVector2D A=On(blok::HoekX-4.,blok::HoekY-4.),B=On(blok::HoekX+blok::Breed+4.,blok::HoekY+blok::Breed+4.); const double L=FMath::Max(A.X,Left),R=FMath::Min(B.X,Right); if(L>=R || B.Y<0. || A.Y>K.H) return;
    const auto U=[&](double X) { return (X-A.X)/(B.X-A.X); }; const FVector2D P[4]={{L,A.Y},{R,A.Y},{R,B.Y},{L,B.Y}},V[4]={{U(L),0.},{U(R),0.},{U(R),1.},{U(L),1.}};
    TArray<FCanvasUVTri> Two; for(int N=0;N<2;N++) { FCanvasUVTri T; T.V0_Pos=P[0]*K.S; T.V1_Pos=P[1+N]*K.S; T.V2_Pos=P[2+N]*K.S; T.V0_UV=V[0]; T.V1_UV=V[1+N]; T.V2_UV=V[2+N]; T.V0_Color=T.V1_Color=T.V2_Color=Schemer(Night); Two.Add(T); }
    K.Triangles(Two,Boven->GetResource());
}

// ---------------------------------------------------------------- kept
void UIslandBlokShow::Keep(bool bNow)
{
    if(!Pawn || Pawn->bTest || Map.IsEmpty() || !Kluis) return;
    const auto& B=Pawn->Game.blokken; if(!B.in || B.in->stempel==Bewaard || (!bNow && (Wacht<4. || B.in->sinds<.6))) { if(bNow) Bewaarpijp.WaitUntilEmpty(); return; }
    Wacht=0.; if(BotKluis && B.in->bot.stempel+B.in->volk.stempel!=BotBewaard) { BotBewaard=B.in->bot.stempel+B.in->volk.stempel; Bewaarpijp.Launch(TEXT("BouwbotSave"),[S=B.in->BewaarLeven(),K=BotKluis] { if(!K->K.Schrijf(spelers::Real(),spelers::Stamp(),S)) UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_BLOKKEN the list of Bouwbot was not written")); },UE::Tasks::ETaskPriority::BackgroundNormal); } Bewaard=B.in->stempel; const blok::Wereld& W=*B.in; auto G=MakeShared<blok::Grond,ESPMode::ThreadSafe>(W.g);          // a copy costs a fifth of a millisecond; packing it goes on the side
    Bewaarpijp.Launch(TEXT("BlokkenSave"),[G,Rij1=W.rij,Vak1=W.vak,Open1=W.open,K=Kluis] { if(!K->K.Schrijf(spelers::Real(),spelers::Stamp(),blok::Wereld::Bewaar(*G,Rij1,Vak1,Open1))) UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_BLOKKEN his island was not written")); },UE::Tasks::ETaskPriority::BackgroundNormal);
    if(bNow) Bewaarpijp.WaitUntilEmpty();
}
