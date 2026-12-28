// What lives on the island of blocks, on the screen: he himself, his friends and their dogs as figures of blocks, and Bouwbot with his picture book. What Bouwbot does is in
// IslandBlokBot.cpp, how he stands in IslandBlokPop.cpp, what he can build in IslandBlokPlan.cpp.
#include "IslandBlokShow.h"
#include "IslandBlokBewaar.h"
#include "IslandBlokPop.h"
#include "IslandBlokVel.h"
#include "IslandBlokWereld.h"
#include "IslandGame.h"
#include "IslandHero.inl"
#include "IslandPaint.h"
#include "IslandSamenBank.h"
#include "IslandStir.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Tasks/Task.h"

using namespace island;

namespace
{
constexpr int Dozen1=48,Wolkjes=80,Los_=Dozen1+Wolkjes;                         // Bouwbot himself, and the blocks that are on their way
FVector Punt(double X,double Y,double Z) { return FVector(blok::HoekX+X,blok::HoekY+Y,Z)*100.; }
const FTransform Nergens(FQuat::Identity,FVector(105400.,101600.,-3000.),FVector(.0005));
int Vl(double V) { return FMath::FloorToInt32(V); }

// The kind of block whose colour is nearest to this one.
int Naaste(const FLinearColor& C)
{
    const FColor P=C.ToFColorSRGB(); int Best=blok::WolWit; double D=1.e9;
    for(int S=1;S<blok::Soorten;S++) { const blok::Aard& A=blok::Van(uint8_t(S)); if(A.vorm!=blok::Vorm::Vol || A.licht || !A.kies) continue; const double R=double(A.kruimel>>16&255)-P.R,G=double(A.kruimel>>8&255)-P.G,B=double(A.kruimel&255)-P.B,E=R*R*.9+G*G*1.2+B*B*.8; if(E<D) { D=E; Best=S; } }
    return Best;
}
// One block by itself, round its own middle.
FBlokHuidRef EenBlok(int Soort)
{
    auto Klein=MakeUnique<blok::Grond>(); static const blok::Schijnsel Donker; blok::Net N; Klein->Zet(8,8,24,uint8_t(Soort)); blok::Naai(*Klein,Donker,0,0,1,N);
    for(blok::Laag* L:{&N.vol,&N.gaten,&N.nat}) for(blok::Punt& P:L->punt) P.dag=255; return blokhuid::Maak(N,8.5,8.5,blok::Onder+24.5);
}
// A whole building, as its drawing says; the middle of the front edge of its floor is its zero.
FBlokHuidRef HeelHuis(int Wat)
{
    const blok::Tekening& T=blok::TekeningVan(Wat); auto G=MakeUnique<blok::Grond>(); static const blok::Schijnsel Donker; constexpr int I0=4,J0=24,K0=4; const blok::Plaats P{I0,J0,K0,0};
    for(int K=0;K<T.hoog;K++) for(int J=0;J<T.diep;J++) for(int I=0;I<T.breed;I++) if(const uint8_t S=T.At(I,J,K);S!=blok::Laat && S!=blok::Lucht) { const blok::Cel C=blok::Van(T,P,I,J,K); G->Zet(C.i,C.j,C.k,S); }
    blok::Laag Al; blok::Net N; for(int K=0;K<3;K++) for(int J=0;J<4;J++) for(int I=0;I<3;I++) { blok::Naai(*G,Donker,I,J,K,N); for(const blok::Laag* L:{&N.vol,&N.gaten,&N.nat}) { const int32 Van=int32(Al.punt.size()); Al.punt.insert(Al.punt.end(),L->punt.begin(),L->punt.end()); for(int32 H:L->hoek) Al.hoek.push_back(H+Van); } }
    // No bottom: it lies on the grass.
    return blokhuid::Maak(Al,I0+.5,J0+.5,blok::Onder+K0);
}
}

struct FBlokBoek { TArray<std::vector<uint32_t>> Punten; UE::Tasks::FTask Taak; bool bWeg=false; };

// ---------------------------------------------------------------- he himself, of blocks
bool UIslandBlokShow::Mens(int Wie,const FVector& M) { bool& Is=bMens[FMath::Clamp(Wie,0,17)]; Is=Pawn->Game.blokken.Blokmens(Is,M.X,M.Y,M.Z); return Is; }
UStaticMesh* UIslandBlokShow::Deel(const TCHAR* Mesh,bool bHoed)
{
    if(!Mesh) return nullptr;
    // /Game/Generated/Hero/Meshes/SM_head_short becomes SM_blokhead_short beside it, or SM_blokheadh_short under a hat; a suit without blocks of its own is the one of a hero.
    FString Pad,Naam; FString(Mesh).Split(TEXT("/SM_"),&Pad,&Naam,ESearchCase::CaseSensitive,ESearchDir::FromEnd); Naam=FPaths::GetBaseFilename(Naam); FString Soort,Welk; if(!Naam.Split(TEXT("_"),&Soort,&Welk)) return nullptr;
    const auto Haal=[&](const FString& N) { return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("%s/SM_%s.SM_%s"),*Pad,*N,*N),nullptr,LOAD_NoWarn|LOAD_Quiet); };
    if(Soort==TEXT("pet")) return Haal(TEXT("pet_blok_")+Welk);
    if(auto* Eigen=Haal(FString::Printf(TEXT("blok%s%s_%s"),*Soort,bHoed && Soort==TEXT("head")?TEXT("h"):TEXT(""),*Welk))) return Eigen;
    return Soort==TEXT("pak") && !Kaal(Mesh)?Haal(TEXT("blokoutfit_superhero")):nullptr;
}
// The hood of a suit is round and does not go over a head of blocks: there his own hair is to be seen.
bool UIslandBlokShow::Kaal(const TCHAR* Mesh) { if(!Mesh) return false; const FString M(Mesh); return M.Contains(TEXT("SM_pak_muts")) || M.Contains(TEXT("SM_pak_kap")) || M.Contains(TEXT("SM_pak_helm")); }
float UIslandBlokShow::HaarWeg(int Hoed) { return Hoed==int(IslandHero::EHat::Astronaut)?3.f:0.f; }

void UIslandBlokShow::Wissel(const FVector& At,double Hoog,const TArray<FLinearColor>& Kleuren)
{
    auto& Lot=Pawn->Effects.Random; if(!Kleuren.Num() || !Bits.Num() || FVector::DistSquared(At,Pawn->Camera->GetComponentLocation())>FMath::Square(7000.)) return;
    TArray<int> Tegels; for(const FLinearColor& C:Kleuren) Tegels.Add(blok::Van(uint8_t(Naaste(C))).zij);
    // From his feet to his hair, each height in the colour of what he wears there, round and up.
    const int Hoeveel=FMath::Max(14,int(46*Pawn->Effects.Thrift));
    for(int N=0;N<Hoeveel;N++) {
        FKruim& K=Bits[Volgend]; const double H=(N+.5)/Hoeveel,A=Lot.FRandRange(0.f,float(2.*PI)),R=Lot.FRandRange(.16f,.40f); const FVector Uit(FMath::Cos(A),FMath::Sin(A),0.);
        K.P=At*.01+Uit*R+FVector(0.,0.,.1+H*Hoog); K.V=Uit*Lot.FRandRange(.7f,1.9f)+FVector(-Uit.Y,Uit.X,0.)*Lot.FRandRange(1.f,2.4f)+FVector(0.,0.,Lot.FRandRange(1.8f,3.6f)); K.R=FRotator(Lot.FRandRange(0.f,360.f),Lot.FRandRange(0.f,360.f),0.); K.W=FRotator(Lot.FRandRange(-300.f,300.f),Lot.FRandRange(-300.f,300.f),0.);
        K.Maat=Lot.FRandRange(.08f,.17f)*Hoog/1.5; K.Oud=0.; K.Leeft=Lot.FRandRange(.55f,1.f); const int T=Tegels[FMath::Min(Tegels.Num()-1,int(H*Tegels.Num()))]; Kruimels->SetCustomData(Volgend,TArray<float>{float(T),Lot.FRand()*.999f,1.f,.15f},false); Volgend=(Volgend+1)%Bits.Num(); bStil=false;
    }
    Pawn->Sounds.PlayAt(ESound::blok_mens,Hoog>1.?.62:.40,At,Pawn->ViewYaw,14.,Hoog>1.?Lot.FRandRange(.96f,1.05f):Lot.FRandRange(1.24f,1.36f));
}

// ---------------------------------------------------------------- Bouwbot: made once
void UIslandBlokShow::BotKlaar1()
{
    LosVerf=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Blok/M_BlokLos.M_BlokLos")); auto* One=NewObject<UInstancedStaticMeshComponent>(Pawn); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision); One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"))); One->SetMaterial(0,LosVerf);
    One->SetAffectDynamicIndirectLighting(false); One->bAffectDistanceFieldLighting=false; One->SetVisibleInRayTracing(false); One->SetHasPerInstancePrevTransforms(true); One->SetNumCustomDataFloats(4); LosWas.Init(Nergens,Los_); One->AddInstances(LosWas,false,true); One->SetWorldLocation(FVector::ZeroVector); One->RegisterComponent(); Losse=One; One->SetVisibility(false);
    Vliegt.SetNum(Wolkjes);
    BouwSpook=Nieuw(FVector::ZeroVector,false); BouwSpook->Kleed(Verf[6],Verf[6],Verf[6]); BouwSpook->SetVisibility(false); BotHand=Nieuw(FVector::ZeroVector,true); BotHand->SetVisibility(false);
    VolkKlaar();
    Prenten.SetNum(blok::Bouwsels); Boek=MakeShared<FBlokBoek,ESPMode::ThreadSafe>(); Boek->Punten.SetNum(blok::Bouwsels);
    Boek->Taak=UE::Tasks::Launch(TEXT("BlokBoek"),[B=Boek] { for(int N=0;N<blok::Bouwsels;N++) blok::Teken(N,B->Punten[N]); },UE::Tasks::ETaskPriority::BackgroundNormal);
    // What he built, in a file of its own: without it everything still stands, only the broom does not know what was there before.
    if(!Pawn->bTest) { BotKluis=MakeShared<FBlokKluis,ESPMode::ThreadSafe>(); BotKluis->K.map=TCHAR_TO_UTF8(*Map); BotKluis->K.naam="Bouwbot"; std::string Verteld; auto& W=Pawn->Game.blokken; BotKluis->K.Lees(spelers::Real(),spelers::Stamp(),[&W](const std::string& B) { return W.Echt().LeesLeven(B); },Verteld); if(W.in) BotBewaard=W.in->bot.stempel+W.in->volk.stempel; if(!Verteld.empty()) UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BLOKKEN Bouwbot: %s"),UTF8_TO_TCHAR(Verteld.c_str())); }
}

// The animals and the people: one batch of boxes, and every one of them its own row in it.
constexpr int Trillers=16;
void UIslandBlokShow::VolkKlaar()
{
    auto* One=NewObject<UInstancedStaticMeshComponent>(Pawn); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision); One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"))); One->SetMaterial(0,LosVerf);
    One->SetAffectDynamicIndirectLighting(false); One->bAffectDistanceFieldLighting=false; One->SetVisibleInRayTracing(false); One->SetHasPerInstancePrevTransforms(true); One->SetNumCustomDataFloats(4); Levend=One;
    // How many boxes each of them has is known beforehand: the number never changes with what it does.
    static const blok::Volk Voorbeeld=[] { blok::Volk V; V.Lees("VOLK1"); return V; }(); std::vector<blok::Doos> D; int Tel=0; Beesten.Reset();
    for(blok::Wezen W:Voorbeeld.wie) { W.is=true; W.maat=1.; D.clear(); blok::WezenDozen(W,D); FBeest B; B.Van=Tel; B.Veel=int(D.size()); B.Was.Init(Nergens,B.Veel); Tel+=B.Veel; Beesten.Add(MoveTemp(B)); }
    KarVan=Tel; D.clear(); { blok::Kar K; K.is=true; K.maat=1.; blok::KarDozen(K,D); } KarVeel=int(D.size()); KarWas.Init(Nergens,KarVeel); Tel+=KarVeel; const std::vector<blok::Doos> Karretje=D;
    TrilVan=Tel; TArray<FTransform> Leeg; Leeg.Init(Nergens,Tel+Trillers); One->AddInstances(Leeg,false,true); const blok::Aard& A=blok::Van(blok::Boemblok); for(int N=0;N<Trillers;N++) One->SetCustomData(TrilVan+N,TArray<float>{float(A.boven),float(A.zij),.5f,.3f},false);
    for(int N=0;N<KarVeel;N++) { const blok::Doos& E=Karretje[size_t(N)]; One->SetCustomData(KarVan+N,TArray<float>{float(E.boven),float(E.zij),E.tint,E.schijn},false); }
    One->SetWorldLocation(FVector::ZeroVector); One->RegisterComponent();
}
void UIslandBlokShow::VolkTeken(double Dt)
{
    if(!Levend) return; const blok::Wereld* W=Pawn->Game.blokken.in.get(); static std::vector<blok::Doos> D; const FVector Oog=Pawn->Camera->GetComponentLocation(); bool bEen=false;
    for(int N=0;N<Beesten.Num();N++) {
        FBeest& B=Beesten[N]; const blok::Wezen* Q=W && N<int(W->volk.wie.size())?&W->volk.wie[size_t(N)]:nullptr; const double Ver=Q?FVector::Dist(Punt(Q->x,Q->y,Q->z),Oog)*.01:1.e9; bool bZiet=Q && Q->is && Q->maat>.01 && Ver<(Q->dier==blok::Dier::Bij?42.:Q->dier==blok::Dier::Kip || Q->dier==blok::Dier::Kat?70.:110.)*(B.bWas?1.05:1.);
        if(bZiet && Pawn->InLens(Punt(Q->x,Q->y,Q->z)*.01,blok::Lengte(Q->dier),blok::Straal(Q->dier),B.bWas?0.:.2)) bZiet=false;
        if(!bZiet) { if(B.bWas) { B.bWas=false; TArray<FTransform> Weg; Weg.Init(Nergens,B.Veel); stir::Rows(Levend,B.Van,Weg,Weg); B.Was=MoveTemp(Weg); } continue; }
        D.clear(); blok::WezenDozen(*Q,D); if(int(D.size())!=B.Veel) continue; bEen=true;
        if(B.Kleur!=Q->kleur) { B.Kleur=Q->kleur; for(int K=0;K<B.Veel;K++) Levend->SetCustomData(B.Van+K,TArray<float>{float(D[size_t(K)].boven),float(D[size_t(K)].zij),D[size_t(K)].tint,D[size_t(K)].schijn},false); }
        TArray<FTransform> Nu; Nu.Reserve(B.Veel); for(const blok::Doos& E:D) Nu.Add(FTransform(FQuat(E.q[0],E.q[1],E.q[2],E.q[3]),Punt(E.p[0],E.p[1],E.p[2]),FVector(E.s[0],E.s[1],E.s[2])));
        TArray<FTransform> Was=B.Was; if(!B.bWas || FVector::DistSquared(Was[0].GetLocation(),Nu[0].GetLocation())>FMath::Square(200.)) Was=Nu; else for(int K=0;K<B.Veel;K++) if(Was[K].GetScale3D().GetMin()<.002 || Nu[K].GetScale3D().GetMin()<.002) Was[K]=Nu[K];
        stir::Rows(Levend,B.Van,Nu,Was); B.Was=MoveTemp(Nu); B.bWas=true;
    }
    // The mine cart.
    if(const bool bKar=W && W->kar.is && FVector::DistSquared(Punt(W->kar.x,W->kar.y,W->kar.z),Oog)<FMath::Square(11000.);bKar || bKarWas) {
        TArray<FTransform> Nu; if(bKar) { D.clear(); blok::KarDozen(W->kar,D); for(const blok::Doos& E:D) Nu.Add(FTransform(FQuat(E.q[0],E.q[1],E.q[2],E.q[3]),Punt(E.p[0],E.p[1],E.p[2]),FVector(E.s[0],E.s[1],E.s[2]))); bEen=true; } else Nu.Init(Nergens,KarVeel);
        if(!bKarWas || !bKar || FVector::DistSquared(KarWas[0].GetLocation(),Nu[0].GetLocation())>FMath::Square(200.)) KarWas=Nu; stir::Rows(Levend,KarVan,Nu,KarWas); KarWas=MoveTemp(Nu); bKarWas=bKar;
    }
    // What is about to go boom swells and shivers, faster and faster.
    const int Tril=W?FMath::Min<int>(Trillers,int(W->boem.size())):0; if(Tril || bTrilde) {
        TArray<FTransform> Nu; for(int N=0;N<Trillers;N++) { if(N>=Tril) { Nu.Add(Nergens); continue; } const blok::Boem& B=W->boem[size_t(N)]; const blok::Cel C=blok::Uit(B.plek); const double T=B.tijd/B.duur,F=.5+.5*FMath::Sin(T*T*46.),M=1.03+.10*F*(.4+T)+.22*T*T; Nu.Add(FTransform(FRotator(3.*FMath::Sin(T*61.)*T,0.,3.*FMath::Cos(T*53.)*T),Punt(C.i+.5,C.j+.5,blok::Onder+C.k+.5*M),FVector(M))); bEen=true; }
        stir::Rows(Levend,TrilVan,Nu,Nu); bTrilde=Tril>0;
    }
    if(Levend->IsVisible()!=bEen) Levend->SetVisibility(bEen);
    // Golden sparks run ahead along the way that somebody pointed out.
    if(W && W->volk.wees!=Gewezen) { Gewezen=W->volk.wees; WijsTijd=0.; WijsVer=1.; }
    if(W && WijsTijd<6. && WijsVer<FMath::Min(54.,double(W->volk.wijs.size())-1.)) { WijsTijd+=Dt; const double Naar1=WijsVer+Dt*11.; for(int K=int(WijsVer)+1;K<=int(Naar1) && K<int(W->volk.wijs.size());K++) { const blok::Cel& C=W->volk.wijs[size_t(K)]; Spat(Punt(C.i+.5,C.j+.5,blok::Onder+C.k+.55),2,.22,.085,blok::Van(blok::Goud).zij,1.); } WijsVer=Naar1; }
}

void UIslandBlokShow::BotStop() { if(Boek && Boek->Taak.IsValid()) Boek->Taak.Wait(); }

// ---------------------------------------------------------------- what is to be heard of him
bool UIslandBlokShow::BotHoor(const blok::Gebeurd& G,const FVector& At)
{
    auto& Lot=Pawn->Effects.Random; const blok::Aard& A=blok::Van(FMath::Min<uint8_t>(G.soort,blok::Soorten-1)); const auto Klink=[&](ESound S,double Hard,double Snel=1.) { Pawn->Sounds.PlayAt(S,Hard,At,Pawn->ViewYaw,16.,Snel*Lot.FRandRange(.97f,1.03f)); };
    switch(G.wat) {
    case blok::Wat::BotGooi: case blok::Wat::BotHaal: { FWolkje& V=Vliegt[VliegtNa]; VliegtNa=(VliegtNa+1)%Wolkjes; V.bTerug=G.wat==blok::Wat::BotHaal; V.Naar=FVector(G.x,G.y,G.z); V.Oud=0.; V.Soort=G.soort; V.Van=FVector::ZeroVector;
        if(V.bTerug) { if(BotTik>.07) { BotTik=0.; Klink(ESound::pop,.24,1.45-.5*Pawn->Game.blokken.in->bot.Deel()); } if(++BotTel%3==0) Spat(At,1,.5,.09,A.zij,0.); } return true; }
    case blok::Wat::BotZet: if(BotTik>.062) { BotTik=0.; const auto& Bot=Pawn->Game.blokken.in->bot; static const ESound Al[]={ESound::blok_gras_zet,ESound::blok_aarde_zet,ESound::blok_steen_zet,ESound::blok_zand_zet,ESound::blok_sneeuw_zet,ESound::blok_hout_zet,ESound::blok_glas_zet,ESound::blok_kristal_zet,ESound::blok_blad_zet,ESound::blok_zacht_zet,ESound::blok_water_zet}; Klink(Al[int(A.klank)],.42,.92+.42*Bot.Deel()); } if(++BotTel%4==0) Spat(At,1,.6,.08,A.zij,A.licht?1.:0.); return true;
    case blok::Wat::BotWeg: if(BotTik>.09) { BotTik=0.; Klink(ESound::blok_blad_weg,.26,1.1); } if(++BotTel%3==0) Spat(At,2,.8,.10,A.zij,0.); return true;
    case blok::Wat::BotKlaar: Klink(ESound::bot_klaar,.75); for(int S:{blok::WolRood,blok::WolGeel,blok::WolBlauw,blok::WolRoze,blok::WolLimoen}) Spat(At+FVector(0.,0.,60.),7,1.7,.085,blok::Van(uint8_t(S)).zij,.4); return true;
    case blok::Wat::BotBloem: Klink(ESound::bot_bloem,.60); Spat(At,9,.7,.07,blok::Van(blok::WolRoze).zij,.5); Spat(At,5,.7,.06,A.zij,.5); return true;
    case blok::Wat::BotHoi: Klink(ESound::bot_hoi,.55); return true;
    case blok::Wat::BotNee: Klink(ESound::bot_nee,.50); return true;
    case blok::Wat::BotJa: Klink(ESound::bot_ja,.55); return true;
    case blok::Wat::Dier: { const ESound S[]={ESound::sheep_baa,ESound::blok_knor,ESound::cow_moo,ESound::dorp_kip,ESound::zoef_bij,ESound::cat_meow,ESound::blok_hoi}; Klink(S[FMath::Min<int>(G.soort,6)],.34); return true; }
    case blok::Wat::Aai: { const ESound S[]={ESound::sheep_baa,ESound::blok_knor,ESound::cow_moo,ESound::dorp_kip,ESound::zoef_bij,ESound::cat_meow,ESound::blok_hoi}; Klink(S[FMath::Min<int>(G.soort,6)],.46,1.08); Klink(ESound::bot_bloem,.26,1.3); Spat(At,8,.8,.075,blok::Van(blok::WolRoze).zij,.6); Spat(At,4,.7,.06,blok::Van(blok::WolRood).zij,.5); return true; }
    case blok::Wat::Hoi: case blok::Wat::Ja: { static constexpr float Hoog[]={.88f,.96f,.80f,1.42f,.76f,1.06f,1.16f,.92f,.84f}; Klink(G.wat==blok::Wat::Hoi?ESound::blok_hoi:ESound::blok_ja,.42,Hoog[G.soort%9]); return true; }
    case blok::Wat::KarKomt: Klink(ESound::pop,.34,.9); Spat(At,8,.7,.08,blok::Van(blok::Plank).zij,.2); return true;
    case blok::Wat::KarIn: Klink(ESound::blok_hout_zet,.5,.9); Klink(ESound::kar_bel,.42); return true;
    case blok::Wat::KarBel: Klink(ESound::kar_bel,.42); return true;
    case blok::Wat::KarUit: Klink(ESound::blok_hout_zet,.5,1.1); return true;
    case blok::Wat::KarRolt: { const auto& K=Pawn->Game.blokken.in->kar; Klink(ESound::kar_rol,.16+.22*FMath::Min(1.,FMath::Abs(K.v)/9.),.80+.045*FMath::Abs(K.v)); return true; }
    case blok::Wat::KarStoot: Klink(ESound::kar_stoot,.55); Spat(At,5,.7,.06,blok::Van(blok::Goud).zij,.9); return true;
    case blok::Wat::Wijs: Klink(ESound::bot_bloem,.30,.9); return true;
    case blok::Wat::Tril: Klink(ESound::blok_tril,.55); return true;
    case blok::Wat::Boem: { Klink(ESound::blok_boem,.85); int N=0; for(int S:{blok::WolRood,blok::WolGeel,blok::WolBlauw,blok::WolRoze,blok::WolLimoen,blok::WolHemel,blok::WolOranje,blok::WolPaars}) { Spat(At+FVector(0.,0.,40.),N%2?9:12,2.4+.35*(N%3),.10,blok::Van(uint8_t(S)).zij,.45); ++N; } Spat(At,14,1.6,.22,blok::Van(blok::WolWit).zij,.3); return true; }
    case blok::Wat::Boek: Pawn->Sounds.Click(ESound::blok_tik,.35,G.soort?1.25:.85); if(G.soort==2) Klink(ESound::bot_ja,.40,1.1); return true;
    default: return false;
    }
}

// ---------------------------------------------------------------- how he is drawn
void UIslandBlokShow::BotTeken(double Dt)
{
    BotTik+=Dt; if(!Losse) return;
    if(Boek && !Boek->bWeg && Boek->Taak.IsCompleted()) {
        // The pictures of his book, one a picture.
        int N=0; while(N<blok::Bouwsels && Prenten[N]) N++;
        if(N==blok::Bouwsels) Boek->bWeg=true; else {
            auto* T=UTexture2D::CreateTransient(blok::Prent,blok::Prent,PF_B8G8R8A8); T->SRGB=true; T->AddressX=T->AddressY=TA_Clamp; T->Filter=TF_Bilinear; T->NeverStream=true; const auto& P=Boek->Punten[N];
            if(FTexture2DMipMap* Mip=T->GetPlatformData()?&T->GetPlatformData()->Mips[0]:nullptr) { FMemory::Memcpy(Mip->BulkData.Lock(LOCK_READ_WRITE),P.data(),P.size()*4); Mip->BulkData.Unlock(); } T->UpdateResource(); Prenten[N]=T;
        }
    }
    const blok::Wereld* W=Pawn->Game.blokken.in.get(); static const blok::Bot Niemand; const blok::Bot& B=W?W->bot:Niemand; static std::vector<blok::Doos> D;
    bool bZiet=B.is && B.maat>.01 && FVector::DistSquared(Punt(B.x,B.y,B.z),Pawn->Camera->GetComponentLocation())<FMath::Square(26000.); const FVector Voet=Punt(B.x,B.y,B.z)*.01; if(bZiet && Pawn->InLens(Voet,1.2,.45,bBotVan?0.:.2)) bZiet=false;
    if(bZiet) blok::BotDozen(B,D); else D.clear();
    bool bIets=false; for(FWolkje& V:Vliegt) if(V.Oud<1.) { V.Oud+=Dt/blok::Bot::Vlucht; bIets|=V.Oud<1.; }
    const bool bToon=bZiet || bIets; if(Losse->IsVisible()!=bToon) Losse->SetVisibility(bToon);
    if(bToon || LosTel) {
        TArray<FTransform> Nu; Nu.Reserve(Los_); for(int N=0;N<Dozen1;N++) {
            if(N>=int(D.size())) { Nu.Add(Nergens); continue; } const blok::Doos& Q=D[size_t(N)]; Nu.Add(FTransform(FQuat(Q.q[0],Q.q[1],Q.q[2],Q.q[3]),Punt(Q.p[0],Q.p[1],Q.p[2]),FVector(Q.s[0],Q.s[1],Q.s[2]))); if(!bBotVan || Losse->PerInstanceSMCustomData.IsValidIndex(N*4) && Losse->PerInstanceSMCustomData[N*4+1]!=float(Q.zij)) Losse->SetCustomData(N,TArray<float>{float(Q.boven),float(Q.zij),Q.tint,Q.schijn},false);
        }
        double Buik[3]={B.x,B.y,B.z+.5}; if(B.is) blok::BotHand(B,Buik); const FVector Vandaan(Buik[0],Buik[1],Buik[2]-.12);
        for(int N=0;N<Wolkjes;N++) {
            FWolkje& V=Vliegt[N]; if(V.Oud>=1.) { Nu.Add(Nergens); continue; } if(V.Van.IsZero()) { V.Van=Vandaan; const blok::Aard& A=blok::Van(uint8_t(V.Soort)); Losse->SetCustomData(Dozen1+N,TArray<float>{float(A.boven),float(A.zij),.5f,A.licht?1.f:0.f},false); LosWas[Dozen1+N]=Nergens; }
            const double T=V.bTerug?1.-V.Oud:V.Oud; const FVector P=FMath::Lerp(V.bTerug?Vandaan:V.Van,V.Naar,T)+FVector(0.,0.,FMath::Sin(T*PI)*FMath::Min(2.2,.25*FVector::Dist(V.Van,V.Naar))); const double M=FMath::Lerp(.16,.92,T*T); Nu.Add(FTransform(FRotator(T*360.*(N%2?1.:-1.),T*220.+N*37.,0.)*(1.-T),Punt(P.X,P.Y,P.Z),FVector(M)));
        }
        TArray<FTransform> Was=LosWas; for(int N=0;N<Los_;N++) if(Was[N].GetScale3D().X<.001 || Nu[N].GetScale3D().X<.001 || FVector::DistSquared(Was[N].GetLocation(),Nu[N].GetLocation())>FMath::Square(250.)) Was[N]=Nu[N];
        stir::Rows(Losse,0,Nu,Was); LosWas=MoveTemp(Nu); LosTel=bToon?2:LosTel-1;
    }
    bBotVan=bZiet;
    // The flower in his hands.
    const bool bBloem=bZiet && B.bloem && B.hand; if(BotHand->IsVisible()!=bBloem) { BotHand->SetVisibility(bBloem); BotHand->ResetSceneVelocity(); }
    if(bBloem) { if(BotVan!=B.hand) { BotVan=B.hand; BotHand->Draag(EenBlok(B.hand)); } double P[3]; blok::BotHand(B,P); BotHand->SetWorldTransform(FTransform(FRotator(0.,FMath::RadiansToDegrees(B.yaw),0.),Punt(P[0],P[1],P[2]+.16+.03*FMath::Sin(B.tijd*3.)),FVector(.52))); }
    // Where it would come: the whole building, see-through.
    const bool bHier=Op() && W && W->bot.kiest>=0 && W->bot.kan && !Pawn->InMenu(); if(BouwSpook->IsVisible()!=bHier) { BouwSpook->SetVisibility(bHier); BouwSpook->ResetSceneVelocity(); }
    if(bHier) {
        const int Wat=B.kiest==blok::Bot::Weghalen?int(B.werk[size_t(B.aan)].wat):B.kiest; if(BouwVan!=Wat) { BouwVan=Wat; BouwSpook->Draag(HeelHuis(Wat)); }
        const FTransform At(FRotator(0.,B.plek.draai*90.,0.),Punt(B.plek.i+.5,B.plek.j+.5,blok::Onder+B.plek.k+.02),FVector(B.kiest==blok::Bot::Weghalen?1.012:1.)); if(!BouwSpook->GetComponentTransform().Equals(At,.01)) { BouwSpook->SetWorldTransform(At,false,nullptr,ETeleportType::TeleportPhysics); BouwSpook->ResetSceneVelocity(); }
    }
}

// ---------------------------------------------------------------- his hands in the book. True: they are busy with it
bool UIslandBlokShow::BotRead(Control& C,APlayerController* PC,double Dt)
{
    const blok::Wereld& W=*Pawn->Game.blokken.in; const blok::Bot& B=W.bot; auto& H=C.blok; if(!B.boek && B.kiest<0) return false;
    const auto Key=[&](FKey K) { return PC->IsInputKeyDown(K); }; const auto Press=[&](FKey K) { return PC->WasInputKeyJustPressed(K); }; const auto As=[&](FKey K) { return double(PC->GetInputAnalogKeyState(K)); };
    const bool Terug=Press(EKeys::MiddleMouseButton)||Press(EKeys::C)||Press(EKeys::BackSpace)||Press(EKeys::Gamepad_FaceButton_Right);
    if(B.boek) {
        C.go=C.brake=C.steer=C.up=0.; C.jump=C.use=C.build=C.whistle=C.horn=false; bGraaf=bZet=false;
        const double Sx=FMath::Abs(As(EKeys::Gamepad_LeftX))>FMath::Abs(As(EKeys::Gamepad_RightX))?As(EKeys::Gamepad_LeftX):As(EKeys::Gamepad_RightX),Sy=FMath::Abs(As(EKeys::Gamepad_LeftY))>FMath::Abs(As(EKeys::Gamepad_RightY))?As(EKeys::Gamepad_LeftY):As(EKeys::Gamepad_RightY);
        int Dx=int(Press(EKeys::Gamepad_DPad_Right)||Press(EKeys::Right)||Press(EKeys::D)||Press(EKeys::MouseScrollDown)||Press(EKeys::Gamepad_RightShoulder))-int(Press(EKeys::Gamepad_DPad_Left)||Press(EKeys::Left)||Press(EKeys::A)||Press(EKeys::MouseScrollUp)||Press(EKeys::Gamepad_LeftShoulder)),Dy=int(Press(EKeys::Gamepad_DPad_Down)||Press(EKeys::Down)||Press(EKeys::S))-int(Press(EKeys::Gamepad_DPad_Up)||Press(EKeys::Up)||Press(EKeys::W));
        Blader-=Dt; if(FMath::Abs(Sx)<.45 && FMath::Abs(Sy)<.45) Blader=0.; else if(Blader<=0.) { if(FMath::Abs(Sx)>=FMath::Abs(Sy)) Dx+=Sx>0.?1:-1; else Dy+=Sy>0.?-1:1; Blader=Blader<-.5?.34:.20; }
        constexpr int Al=blok::Bot::Weghalen+1; if(Dx||Dy) { Blad=((Blad+Dx+3*Dy)%Al+Al)%Al; Pawn->Sounds.Click(ESound::blok_tik,.2); }
        static const FKey Cijfers[Al]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine}; for(int K=0;K<Al;K++) if(Press(Cijfers[K])) { Blad=K; H.bouw=K; }
        if(Press(EKeys::LeftMouseButton) && Pawn->Target.Act==AIslandPilot::EAct::Blok && Pawn->Target.Value>=2000 && Pawn->Target.Value<2000+Al) H.bouw=Blad=Pawn->Target.Value-2000;
        else if(Press(EKeys::Gamepad_FaceButton_Bottom)||Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::E)) H.bouw=Blad;
        else if(Terug||Press(EKeys::Escape)||Press(EKeys::RightMouseButton)||Press(EKeys::Gamepad_FaceButton_Left)||Press(EKeys::Gamepad_FaceButton_Top)) H.af=true;
        return true;
    }
    // Pointing at the place: he walks and looks about as always; either of his building buttons, or E, says here.
    bGraaf=(bGraaf||Press(EKeys::LeftMouseButton)) && Key(EKeys::LeftMouseButton); bZet=(bZet||Press(EKeys::RightMouseButton)) && Key(EKeys::RightMouseButton);
    H.weg=bGraaf||As(EKeys::Gamepad_RightTriggerAxis)>.3; H.zet=(bZet||As(EKeys::Gamepad_LeftTriggerAxis)>.3) && !H.weg; H.bouwhier=Press(EKeys::E)||Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Left); if(Terug) H.boek=true; C.use=C.build=false; C.grip=0; return true;
}

// ---------------------------------------------------------------- the pictures
void UIslandBlokShow::BotGezicht(FSketch& K,double X,double Y,double D,double Alpha) const
{
    K.Plate(X,Y+D*.03,D,D*.92,K.Faded(K.Navy,.8*Alpha),D*.13); K.Plate(X,Y,D*.94,D*.84,K.Faded(Ink(0xfccf34),Alpha),D*.10); K.Plate(X,Y+D*.03,D*.76,D*.58,K.Faded(Ink(0x2b2f3c),Alpha),D*.07);
    const bool bDicht=FMath::Fmod(K.Now,3.7)<.13; for(double N:{-1.,1.}) { K.Plate(X+N*D*.19,Y-D*.03,D*.13,bDicht?D*.03:D*.20,K.Faded(Ink(0x6fe0ff),Alpha),2.); K.Plate(X+N*D*.29,Y+D*.17,D*.09,D*.06,K.Faded(Ink(0xf583b8),Alpha),1.); }
    for(int N=-1;N<=1;N++) K.Plate(X+N*D*.085,Y+D*(N?.17:.205),D*.085,D*.05,K.Faded(Ink(0x6fe0ff),Alpha),1.); K.Plate(X,Y-D*.50,D*.05,D*.16,K.Faded(Ink(0x4c4a5c),Alpha),1.); K.Plate(X,Y-D*.60,D*.13,D*.13,K.Faded(Ink(0xffe08a),Alpha),2.);
}

void UIslandBlokShow::BotBoek(FSketch& K)
{
    const blok::Wereld& W=*Pawn->Game.blokken.in; bool bBezem=false; for(const auto& Q:W.bot.werk) bBezem|=!Q.weg; const int Al=blok::Bot::Weghalen+1,Kol=3,Rijen=3;
    const double V=FMath::Min3((K.W-60.)/Kol,(K.H-150.)/Rijen,236.),X0=K.X0-V*(Kol-1)*.5,Ym=K.H*.5+22.,Y0=Ym-V*(Rijen-1)*.5; K.Rect(Ink(0x030c24,.45f),0.,0.,K.W,K.H); K.Card(K.X0,Ym,V*Kol+36.,V*Rijen+36.,K.Glass,36.); BotGezicht(K,K.X0,Ym-V*1.5-38.,74.+3.*K.Beat);
    for(int N=0;N<Al;N++) {
        const double X=X0+N%Kol*V,Y=Y0+N/Kol*V; if(K.Spot(AIslandPilot::EAct::Blok,2000+N,X,Y,V,V) && Blad!=N) Blad=N;
        const bool Mijn=N==Blad,Kan=N<blok::Bot::Weghalen || bBezem; const double Up=glass::Spring(glass::Id(81,N),Mijn?1.:0.,420.,22.),D=V*(.90+.10*Up),A=Kan?1.:.35;
        K.Plate(X,Y,V*.94,V*.94,K.Faded(Ink(0x9fd4ff),.55),24.); if(Up>.02) { K.Plate(X,Y,V*.96+6.,V*.96+6.,K.Faded(K.Lemon,Up),26.); K.Plate(X,Y,V*.96-4.,V*.96-4.,K.Faded(K.Blue,Up),22.); }
        if(N<blok::Bot::Weghalen) { if(Prenten[N] && Prenten[N]->GetResource()) for(int Pas=0;Pas<2;Pas++) K.Hud->DrawTexture(Prenten[N],float((X-D*.5)*K.S),float((Y-D*.5+(Pas?0.:D*.03))*K.S),float(D*K.S),float(D*K.S),0.f,0.f,1.f,1.f,Pas?FLinearColor::White:FLinearColor(0.f,.01f,.04f,.4f),BLEND_Translucent); }
        else {
            // The broom: a house that goes to pieces, and an arrow back.
            const int Laatst=bBezem?[&] { for(size_t M=W.bot.werk.size();M-->0;) if(!W.bot.werk[M].weg) return int(W.bot.werk[M].wat); return 0; }():0; const double Ga=Mijn && Kan?FMath::Frac(K.Now*.55):.35;
            if(Prenten[Laatst] && Prenten[Laatst]->GetResource()) for(int R=0;R<6;R++) for(int S=0;S<6;S++) { const double T=FMath::Clamp(Ga*2.2-(1.-R/6.)*.9,0.,1.),Q=D*.72/6.,Px=X+(S-2.5)*Q*(1.+T*.7),Py=Y+(R-2.5)*Q+T*T*D*.22-T*D*.10; K.Hud->DrawTexture(Prenten[Laatst],float((Px-Q*.5)*K.S),float((Py-Q*.5)*K.S),float(Q*K.S),float(Q*K.S),S/6.f,R/6.f,1.f/6.f,1.f/6.f,FLinearColor(1.f,1.f,1.f,float(A*(1.-T))),BLEND_Translucent,1.f,false,float(T*70.*(S%2?1.:-1.)),{.5f,.5f}); }
            K.Coin(X+V*.27,Y+V*.27,V*.30,Ink(0xff6a52),A); K.Plate(X+V*.27,Y+V*.27,V*.16,V*.045,K.Faded(K.White,A),3.);
        }
        if(!K.Pad && Kan) K.Key(FString::FromInt(N+1),X-V*.36,Y-V*.36,26.,.55+.45*Up);
    }
    if(K.Pad) { K.Key(TEXT("A"),X0+Blad%Kol*V+V*.36,Y0+Blad/Kol*V+V*.36,38.); K.Key(TEXT("B"),K.W-44.,40.,34.); }
    K.Finger();
}

// While he points at the place: what comes there, the button that says here, and the way back to the book.
void UIslandBlokShow::BotRij(FSketch& K)
{
    const blok::Bot& B=Pawn->Game.blokken.in->bot; const double Y=K.H-64.,D=96.; K.Card(K.X0,Y,322.,104.,K.Glass,30.); const bool bWeg=B.kiest==blok::Bot::Weghalen; const int Wat=bWeg?(B.kan?int(B.werk[size_t(B.aan)].wat):0):B.kiest;
    if(Prenten[Wat] && Prenten[Wat]->GetResource()) K.Hud->DrawTexture(Prenten[Wat],float((K.X0-104.-D*.5)*K.S),float((Y-D*.5)*K.S),float(D*K.S),float(D*K.S),0.f,0.f,1.f,1.f,FLinearColor(1.f,1.f,1.f,bWeg?.55f:1.f),BLEND_Translucent);
    if(bWeg) { K.Coin(K.X0-74.,Y+26.,36.,Ink(0xff6a52)); K.Plate(K.X0-74.,Y+26.,19.,6.,K.White,3.); }
    const double Hup=B.kan?1.+.06*K.Beat:.8; if(K.Pad) K.Key(TEXT("RT"),K.X0-10.,Y,58.*Hup,B.kan?1.:.4); else { const double M=70.*Hup; K.Plate(K.X0-10.,Y,M*.72,M,K.Navy,M*.34); K.Plate(K.X0-10.,Y,M*.60,M*.88,K.White,M*.28); K.Plate(K.X0-10.-M*.15,Y-M*.22,M*.26,M*.40,B.kan?K.Coral:K.Navy,M*.12); K.Plate(K.X0-10.,Y-M*.20,M*.05,M*.44,K.Navy,M*.02); }
    BotGezicht(K,K.X0+66.,Y+6.,52.,B.kan?1.:.6); K.Key(K.Pad?TEXT("B"):TEXT("C"),K.X0+126.,Y,34.);
}
