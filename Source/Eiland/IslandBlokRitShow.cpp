// The block car, the block robot and their road on the screen. See IslandBlokRitShow.h.
#include "IslandBlokRitShow.h"
#include "IslandBlokShow.h"
#include "IslandBlokWereld.h"
#include "IslandGame.h"
#include "IslandStir.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

using namespace island;
namespace robot=island::blok::robot;

namespace
{
constexpr int PerRij=500,Rijtal=blok::Weg::Meest/PerRij;                      // a row is written as a whole, so no row is long
constexpr double Komt=.24;                                                    // seconds in which a block comes up
const FTransform Nergens(FQuat::Identity,FVector(0.,0.,-9000.),FVector(.0005));
int HoeVeel(double A) { return FMath::Max(1,FMath::RoundToInt32(A)); }
}

bool UIslandBlokRitShow::Van(const char* Id) { return Id && (!FCStringAnsi::Strcmp(Id,blok::Rit::Robot) || !FCStringAnsi::Strcmp(Id,blok::Rit::Wagen)); }

void UIslandBlokRitShow::Ready(AIslandPilot* Owner)
{
    Pawn=Owner; Stond.SetNum(blok::Weg::Meest); Rijen.SetNum(Rijtal);
    Los=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Blok/M_BlokLos.M_BlokLos"));
    if(!Los) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_BLOK_MISSING Los"));
}
UMaterialInterface* UIslandBlokRitShow::Lak(const char* Id)
{
    if(!Van(Id)) return nullptr;
    static UMaterialInterface* Verf=nullptr; if(!Verf) { Verf=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Blok/M_BlokLak.M_BlokLak")); if(Verf) Verf->AddToRoot(); else UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_BLOK_MISSING Lak")); }
    return Verf;
}

// ---------------------------------------------------------------- his hands
void UIslandBlokRitShow::Read(Control& C,APlayerController* PC,double Dt)
{
    const auto& Rit=Pawn->Game.blokken.rit; if(!Rit.Mijn() || !PC) { Op=0.; return; }
    // Up when he looks up, down when he looks down, for as long as he holds the road; or the stick, as in his planes: pulled back is up.
    const double Hand=Pawn->Chase.handY; static thread_local double Was=0.; const double Ging=Hand-Was; Was=Hand;
    if(Rit.knop || Rit.robot) Op=FMath::Clamp(Op+(FMath::Abs(Ging)<.5?Ging:0.),-.30,.30)*(Rit.robot?FMath::Exp(-Dt*.9):1.); else Op=0.;
    const auto Vrij=[](double V,double Dood,double Vol) { return FMath::Sign(V)*FMath::Clamp((FMath::Abs(V)-Dood)/(Vol-Dood),0.,1.); };
    const double Stok=-double(PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY)); C.blok.op=Vrij(Op,.07,.24); if(FMath::Abs(Stok)>.35 && Rit.wagen) C.blok.op=Vrij(Stok,.35,.9);
}
bool UIslandBlokRitShow::FilmStep(const FString& C,double Value)
{
    if(C==TEXT("los")) { bFilm=bFilmDoe=false; Film=0.; return false; }
    if(C==TEXT("op")) { bFilm=true; Film=Value; } else if(C==TEXT("doe")) { bFilm=true; bFilmDoe=Value>0.; } else return false;
    return true;
}
void UIslandBlokRitShow::FilmDraw(Control& Input) { if(bFilm) { Input.blok.op=Film; Input.blok.doe=bFilmDoe; } }

int UIslandBlokRitShow::Wenk() const
{
    const auto& R=Pawn->Game.blokken.rit; if(!R.Mijn() || R.Bezig() || R.erin<1.2) return 0;
    // One after the other, each for a while, and only what he did not do yet.
    int Nog[3],N=0; if(R.wagen) { if(!(R.weet&2)) Nog[N++]=2; if(!(R.weet&1)) Nog[N++]=1; } else { const auto& P=Pawn->Game.Player(); if(!(R.weet&4)) Nog[N++]=blok::Eiland::Boven(P.x,P.y,-2.)?4:5; if(!(R.weet&8)) Nog[N++]=6; if(R.gevouwen<2) Nog[N++]=3; }
    const int Beurt=int((R.erin-1.2)/6.5); return N && Beurt<2*N+1?Nog[Beurt%N]:0;
}

// ---------------------------------------------------------------- how it stands
bool UIslandBlokRitShow::Wakker(const char* Id,const FVector& Here) const
{
    const auto& P=Pawn->Game.Player(); return Id && !FCStringAnsi::Strcmp(Id,blok::Rit::Robot) && FMath::Square(P.x-Here.X)+FMath::Square(P.y-Here.Y)<FMath::Square(70.);
}
const robot::Plaats* UIslandBlokRitShow::Staat(const USceneComponent* Root,const char* Id,bool bMine,double Speed,double Dt,const wagen::Show* Told)
{
    if(!Van(Id)) return nullptr;
    const bool bRobot=!FCStringAnsi::Strcmp(Id,blok::Rit::Robot); auto& Rit=Pawn->Game.blokken.rit;
    if(bMine) { if(bRobot==Rit.robot) return Rit.deel; }
    FAnder& A=Anderen.FindOrAdd(Root); auto& S=A.S; const double T=FPlatformTime::Seconds(); const bool bNieuw=A.bRobot!=bRobot || T-A.Gezien>3. || T<A.Gezien; if(bNieuw) { A=FAnder(); S=robot::Stand{}; S.vouw=bRobot?(Told?0.:1.):0.; A.bRobot=bRobot; } A.Gezien=T;
    if(!bRobot) { S.vouw=0.; robot::Houding(S,A.D); return A.D; }
    const auto Naar=[Dt](double& V,double Doel,double Tempo) { V+=(Doel-V)*(1.-FMath::Exp(-Dt*Tempo)); };
    S.tijd+=Dt; A.V+=(Speed-A.V)*(1.-FMath::Exp(-Dt*9.)); S.snel=A.V; S.fase=FMath::Fmod(S.fase+robot::Pas(A.V)*Dt+1.,1.);
    if(Told) {
        // A friend's: how far it has unfolded, whether it dances, and whether it is in the air (IslandBlokRit.cpp, Vertel).
        S.vouw=FMath::FInterpConstantTo(S.vouw,Told->open,Dt,1.1); const int Doet=FMath::RoundToInt32(Told->boom*4.); Naar(S.dans,Doet==1?1.:0.,5.); Naar(S.zwaai,Doet==2?1.:0.,6.); Naar(S.los,Doet==3?1.:0.,10.); Naar(S.draagt,Doet==4?1.:0.,6.); S.maat+=Dt*2.05;
        if(Dt<=0. && Pawn->bGarage) { S.vouw=Told->open; }      // for its portrait time stands still (IslandPortraits.cpp): then it stands there at once (and does not wave: the hand hangs before its eyes)
    } else {
        // It stands and waits: it breathes, turns its head to him when he comes near, and waves at him now and then.
        const auto& P=Pawn->Game.Player(); const FTransform At=Root->GetComponentTransform(); const FVector Daar=At.InverseTransformPosition(FVector(P.x,P.y,P.z)*100.)*.01; const double Ver=Daar.Size2D(); const bool bZiet=Ver<16. && Ver>1.5 && Pawn->Game.active!=Garage;
        const double Heen=FMath::Atan2(Daar.Y,Daar.X); Naar(S.kijk,bZiet?FMath::Clamp(Heen,-.95,.95):.35*FMath::Sin(S.tijd*.31)*FMath::Sin(S.tijd*.17+1.),3.); Naar(S.knik,bZiet?.22:0.,3.);
        A.Wacht-=Dt; if(bZiet && Ver<13. && A.Wacht<-9.) { A.Wacht=2.4; Pawn->Sounds.PlayAt(ESound::robot_hoi,.5,At.GetLocation()+FVector(0.,0.,450.),Pawn->ViewYaw,8.); } Naar(S.zwaai,A.Wacht>0.?1.:0.,6.);
    }
    robot::Houding(S,A.D); return A.D;
}
bool UIslandBlokRitShow::Hoofd(const USceneComponent* Root,const char* Id,bool bMine,FTransform& Uit) const
{
    if(!Van(Id)) return false;
    const bool bRobot=!FCStringAnsi::Strcmp(Id,blok::Rit::Robot); const auto& Rit=Pawn->Game.blokken.rit; const robot::Plaats* D=nullptr; if(bMine && bRobot==Rit.robot) D=Rit.deel; else if(const FAnder* A=Anderen.Find(Root)) D=A->D;
    if(!D) return false;
    static robot::Plaats Rust[2][robot::Delen]; static bool bKlaar=false; if(!bKlaar) { robot::Stand S; S.vouw=0.; robot::Houding(S,Rust[0]); robot::Recht(Rust[1]); bKlaar=true; }
    const robot::Plaats &K=D[robot::Kop],&H=Rust[bRobot?1:0][robot::Kop]; Uit=FTransform(FVector(-H.x,-H.y,-H.z)*100.)*FTransform(FQuat(K.q[0],K.q[1],K.q[2],K.q[3]),FVector(K.x,K.y,K.z)*100.); return true;
}

// ---------------------------------------------------------------- the road
void UIslandBlokRitShow::Weg(double Dt)
{
    auto& W=Pawn->Game.blokken.rit.weg; if(W.Leeg() && !Zichtbaar) return;
    if(!Los) return;
    const int Aantal=int(W.steen.size()); Zichtbaar=0;
    for(int R=0;R<Rijtal;R++) {
        int Eerste=-1,Laatste=-1; TArray<FTransform,TInlineAllocator<32>> Leeg; bool bIets=false;
        for(int K=0;K<PerRij;K++) {
            const int N=R*PerRij+K; FSteen& Was=Stond[N]; FVector P=FVector::ZeroVector; double Maat=0.; const blok::WegSteen* S=N<Aantal && W.steen[size_t(N)].is?&W.steen[size_t(N)]:nullptr;
            if(S) {
                // It comes up out of nothing a little too large and settles; it goes the same way, sinking.
                const double In=FMath::Min(1.,S->oud/Komt),Uit=S->weg<0.?0.:FMath::Min(1.,S->weg/blok::Weg::Smelt); Maat=(1.-FMath::Pow(1.-In,3.)+.35*FMath::Sin(PI*In)*(1.-In))*(1.-Uit*Uit); if(S->los) Maat=FMath::Min(Maat,1.);
                P=FVector(S->i+.5,S->j+.5,S->z-.5-(1.-FMath::Min(1.,Maat))*.35-Uit*.5); if(Maat<.02) Maat=0.;
            }
            const bool bIs=Maat>0.; bIets|=bIs; Zichtbaar+=bIs; if(bIs==Was.bIs && (!bIs || (Was.P.Equals(P,.0005) && FMath::IsNearlyEqual(Was.Maat,Maat,.0005) && Was.Soort==S->soort))) continue;
            if(Eerste<0) Eerste=K; Laatste=K;
        }
        if(Eerste<0) continue;
        UInstancedStaticMeshComponent* Rij=Rijen[R]; bool bVers=false;
        if(!Rij) {
            auto* One=NewObject<UInstancedStaticMeshComponent>(Pawn); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision); One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"))); One->SetMaterial(0,Los);
            One->SetAffectDynamicIndirectLighting(false); One->bAffectDistanceFieldLighting=false; One->SetVisibleInRayTracing(false); One->SetHasPerInstancePrevTransforms(true); One->SetNumCustomDataFloats(4);
            TArray<FTransform> Weg_; Weg_.Init(Nergens,PerRij); One->AddInstances(Weg_,false,true); One->SetWorldLocation(FVector::ZeroVector); One->RegisterComponent(); Rijen[R]=Rij=One; bVers=true;
        }
        if(Rij->IsVisible()!=bIets) Rij->SetVisibility(bIets);
        TArray<FTransform> Nu,Toen; Nu.Reserve(Laatste-Eerste+1); Toen.Reserve(Laatste-Eerste+1);
        const auto Zo=[](const FSteen& S) { return S.bIs?FTransform(FQuat::Identity,S.P*100.,FVector(S.Maat*1.003)):Nergens; };
        for(int K=Eerste;K<=Laatste;K++) {
            const int N=R*PerRij+K; FSteen& Was=Stond[N]; const FTransform Oud=Zo(Was); const blok::WegSteen* S=N<Aantal && W.steen[size_t(N)].is?&W.steen[size_t(N)]:nullptr; FSteen Nieuw;
            if(S) { const double In=FMath::Min(1.,S->oud/Komt),Uit=S->weg<0.?0.:FMath::Min(1.,S->weg/blok::Weg::Smelt); Nieuw.Maat=(1.-FMath::Pow(1.-In,3.)+.35*FMath::Sin(PI*In)*(1.-In))*(1.-Uit*Uit); if(S->los) Nieuw.Maat=FMath::Min(Nieuw.Maat,1.);
                Nieuw.P=FVector(S->i+.5,S->j+.5,S->z-.5-(1.-FMath::Min(1.,Nieuw.Maat))*.35-Uit*.5); Nieuw.bIs=Nieuw.Maat>=.02; Nieuw.Soort=S->soort; }
            if(Nieuw.bIs && (Nieuw.Soort!=Was.Soort || bVers)) {
                // The red and white edge and the yellow line shine a little at night: he sees where his road goes.
                const blok::Aard& A=blok::Van(uint8_t(Nieuw.Soort)); const float Schijn=Nieuw.Soort==blok::SteenGlad || S->los?0.f:1.f; Rij->SetCustomData(K,TArray<float>{float(A.boven),float(A.zij),float((S->i*7+S->j*13)%16)/16.f,Schijn},false);
            }
            const FTransform Straks=Zo(Nieuw); Nu.Add(Straks); Toen.Add(Was.bIs && Nieuw.bIs?Oud:Straks); const int Soort=Nieuw.bIs?Nieuw.Soort:-1; Was=Nieuw; Was.Soort=Soort;
        }
        stir::Rows(Rij,Eerste,Nu,Toen);
    }
    for(auto& S:W.steen) S.nieuw=false;
}

// ---------------------------------------------------------------- what is to be heard, and what flies about
void UIslandBlokRitShow::Hoor(double Dt)
{
    auto& B=Pawn->Game.blokken; auto& Rit=B.rit; auto& Lot=Pawn->Effects.Random; const size_t Tot=Rit.eerder+Rit.knal.size(); Tegel+=Dt;
    if(!bGeteld || Gehoord>Tot) { bGeteld=true; Gehoord=Tot; } if(Gehoord<Rit.eerder) Gehoord=Rit.eerder;
    const auto Klink=[&](ESound S,double Hard,const FVector& At,double Snel=1.) { Pawn->Sounds.PlayAt(S,Hard,At,Pawn->ViewYaw,16.,Snel*Lot.FRandRange(.95f,1.06f)); };
    const auto Stof=[&](const FVector& At,int Hoeveel,double Hard,double Groot) {
        // Dust along the ground: off the road and the blocks it is light, on the land it has the colour of sand.
        const double Dun=Pawn->Effects.Thrift; for(int N=0;N<HoeVeel(Hoeveel*Dun);N++) { const double A=Lot.FRandRange(0.f,float(2.*PI)); auto& M=Pawn->Effects.Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),0.)*.5*Groot+FVector(0.,0.,.12),FVector(FMath::Cos(A),FMath::Sin(A),.18)*Hard*Lot.FRandRange(.6f,1.3f),FLinearColor(.80f,.75f,.66f,.34f),EIslandMask::Dust,Lot.FRandRange(.5f,1.f),.26*Groot,.9*Groot,-.1,Lot.FRandRange(-1.f,1.f)); M.Drag=3.; M.Wind=.4; }
    };
    for(;Gehoord<Tot;Gehoord++) {
        const blok::Gehoord& G=Rit.knal[Gehoord-Rit.eerder]; const FVector M(G.x,G.y,G.z),At=M*100.; const blok::Aard& A=blok::Van(G.soort);
        const auto Spat=[&](int Hoeveel,double Hard,double Maat) { Pawn->BlokShow->Spat(At,HoeVeel(Hoeveel*Pawn->Effects.Thrift),Hard,Maat,A.zij,A.licht?1.:0.); };
        switch(G.wat) {
        case blok::Knal::Leg: if(Tegel>.085) { Tegel=0.; Klink(ESound::weg_leg,.30,At,1.+.05*(Stappen++%5)); } Spat(1,.4,.07); break;
        case blok::Knal::Smelt: Spat(1,.35,.10); break;
        case blok::Knal::Vouw: Pawn->Sounds.Play(G.soort?ESound::robot_vouw:ESound::robot_auto,.75); Stof(M-FVector(0.,0.,1.4),9,2.6,1.2); break;
        case blok::Knal::Klaar: Pawn->Toon(EToon::Glitter,M+FVector(0.,0.,1.2),1.5); if(!Rit.los) Stof(M-FVector(0.,0.,1.5),8,3.,1.2); break;
        case blok::Knal::Nee: Pawn->Sounds.Play(ESound::robot_nee,.70); break;
        case blok::Knal::Stap: Klink(ESound::robot_stap,.16+.022*FMath::Min(15.,FMath::Abs(Rit.v)),At); if(FMath::Abs(Rit.v)>5.) Stof(M,2,1.,.8); break;
        case blok::Knal::Spring: Pawn->Sounds.Play(ESound::robot_spring,.65); Stof(M,10,4.,1.2); break;
        case blok::Knal::Neer: Klink(ESound::robot_neer,.35+.55*G.hard,At,1.12-.2*G.hard); Stof(M,int(5+12*G.hard),2.+5.*G.hard,1.+.5*G.hard); if(G.hard>.5) Pawn->Toon(EToon::Stofring,M+FVector(0.,0.,.1),1.4); break;
        case blok::Knal::Zwaai: Pawn->Sounds.Play(ESound::robot_hoi,.55); break;
        case blok::Knal::Stomp: Klink(ESound::robot_stomp,.55,At); Stof(M,5,2.6,.9); break;
        case blok::Knal::Graaf: Klink(A.klank==blok::Klank::Steen?ESound::blok_steen_weg:A.klank==blok::Klank::Hout?ESound::blok_hout_weg:ESound::blok_aarde_weg,.75,At,.86); Spat(int(12+22*G.hard),1.5,.15); break;
        case blok::Knal::Pak: Klink(ESound::robot_pak,.55,At); if(G.soort) Pawn->Toon(EToon::Glitter,M,1.); break;
        case blok::Knal::Gooi: Klink(ESound::robot_gooi,.65,At); break;
        case blok::Knal::Dans: Pawn->Toon(EToon::Confetti,M+FVector(0.,0.,5.4),1.); break;
        case blok::Knal::Plons: Klink(ESound::splash_small,.45,At); Pawn->Toon(EToon::Plons,M,.7); break;
        }
    }
    // Its own tune, for as long as it dances.
    if(Rit.robot && Rit.stand.dans>.35 && Rit.wilDans) Pawn->Sounds.Hold(ESound::robot_dans,.62*FMath::Min(1.,Rit.stand.dans));
}

void UIslandBlokRitShow::Update(double Dt)
{
    if(!Pawn) return;
    Weg(Dt); Hoor(Dt);
    if(Anderen.Num()>40) { const double T=FPlatformTime::Seconds(); for(auto It=Anderen.CreateIterator();It;++It) if(T-It->Value.Gezien>30. || T<It->Value.Gezien) It.RemoveCurrent(); }
}
