// Draws what moves of the dressed islands (IslandKleedShow.h). The simulation of the little train is in IslandPendel.cpp.
#include "IslandGame.h"
#include "IslandStir.h"
#include "IslandSkate.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandWeather.cpp)
using namespace island;

namespace kleed
{
struct FKindOf { const TCHAR* Mesh; float Cull; };
constexpr FKindOf Kinds[]={{TEXT("PendelKop"),70000.f},{TEXT("PendelWagen"),70000.f},{TEXT("PendelStaart"),70000.f},{TEXT("Schroef"),60000.f},{TEXT("Boom"),40000.f},{TEXT("BoomLamp"),40000.f},{TEXT("Vlieger"),220000.f},{TEXT("PoortRad"),220000.f},{TEXT("Bal"),400000.f},{TEXT("LichtWit"),500000.f},{TEXT("LichtGroen"),500000.f},{TEXT("LichtRood"),500000.f},{TEXT("SkaterA"),30000.f},{TEXT("SkaterB"),30000.f},
    {TEXT("VeerBal"),160000.f},{TEXT("VeerRad"),160000.f},{TEXT("Spookkar"),30000.f},{TEXT("Geest"),16000.f},{TEXT("Spin"),9000.f},{TEXT("Spookdeur"),30000.f},{TEXT("Reus"),300000.f},{TEXT("PopLijf"),50000.f},{TEXT("PopArm"),50000.f},{TEXT("PopKop"),50000.f}};
static_assert(UE_ARRAY_COUNT(Kinds)==FKleedShow::KindCount);
const FTransform Away(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FTransform Stands(const werf::At& A) { return FTransform(FRotator(FMath::RadiansToDegrees(A.pitch),FMath::RadiansToDegrees(A.yaw),0.),FVector(A.x,A.y,A.z)*100.); }
}

bool FKleedShow::Dress(AIslandPilot& P)
{
    if(bTried) return Rows[Kop].Body!=nullptr;
    bTried=true;
    const int Trains=Pendel::Trains,Arms=Pendel::Arms*int(P.Game.werf.pendel.cross.size());
    int Lit[3]{}; for(const auto& B:Blinks) ++Lit[B.Tint];
    const int Many[KindCount]={Trains,Trains*(Pendel::Cars-1),Trains,Trains+Props.Num(),Arms,Arms*2,Signs.Num(),Stars.Num(),Balls.Num(),Lit[0],Lit[1],Lit[2],Skaters-1,1,veer::Boats[1],veer::Boats[0],spook::Trains*(1+spook::Cars),Ghosts,1,4,1,Dancers.Num()*PopParts,Dancers.Num()*PopArms,Dancers.Num()};
    for(int k=0;k<KindCount;k++) {
        if(!Many[k]) continue;
        auto& Row=Rows[k]; Row.Body=P.CastMesh(*FString::Printf(TEXT("/Game/Rail/SM_RailEil%s.SM_RailEil%s"),kleed::Kinds[k].Mesh,kleed::Kinds[k].Mesh),Many[k],kleed::Kinds[k].Cull);
        Row.Now.Init(kleed::Away,Many[k]); Row.Was=Row.Now;
    }
    return Rows[Kop].Body!=nullptr;
}

void FKleedShow::Step(AIslandPilot& P,double Dt)
{
    using namespace kleed;
    auto& W=P.Game.werf; if(!W.ready || !Dress(P)) return;
    const FVector Eye=P.Camera->GetComponentLocation()*.01; Time+=Dt;
    // For a photograph only (`oudesave=1` in its line): a made-up save from before the places moved, to see that what somebody built and drew there came along (IslandVerhuis.h).
    if(P.bTest && !bOld && IslandTune(TEXT("oudesave"),0.)>0.) { bOld=true; FString Text; if(FFileHelper::LoadFileToString(Text,*(FPaths::ProjectSavedDir()/TEXT("oud.sav"))) || FFileHelper::LoadFileToString(Text,*(FPaths::ProjectDir()/TEXT("Tests/oud.sav")))) { P.ReadProgress(Text); UE_LOG(LogTemp,Display,TEXT("ISLAND_VERHUIS %d things built, %d lines drawn"),int(P.Game.toybox.pieces.size()),int(P.Game.pencil.lines.size())); } }
    // For a film only (`kleedrit=1` the train of the airport, 2 and 4 the boats, 3 and 5 the ghost train): he stands in one that waits at a stop.
    // The film itself puts him back at its first spot when the tape starts: then he stands in it again, and the log says when (more than once in a film: he fell off).
    if(const int Rit=P.bTest?int(IslandTune(TEXT("kleedrit"),0.)):0;Rit>0 || Rit!=Rode) {
        if(Rit!=Rode) { Rode=Rit; Aboard=-1; for(size_t i=0;i<W.riders.size();i++) { const auto& R=W.riders[i]; if(R.what!=(Rit==1?werf::What::Pendel:Rit==3 || Rit==5?werf::What::Spook:werf::What::Veer) || (R.what==werf::What::Veer && R.colour/10!=(Rit==4))) continue; if(Aboard<0 || R.v<W.riders[size_t(Aboard)].v-.05) Aboard=int(i); } }
        if(Rit>0 && Aboard>=0 && size_t(Aboard)<W.riders.size()) {
            const auto A=W.riders[size_t(Aboard)].Pose(Rit%2); auto& Q=P.Game.fleet[size_t(Foot)];
            if(P.Game.active!=Foot || FMath::Square(Q.x-A.x)+FMath::Square(Q.y-A.y)>64. || FMath::Abs(Q.z-A.z)>6.) { P.Game.active=Foot; Q.x=A.x; Q.y=A.y; Q.z=A.z+1.; Q.yaw=A.yaw; UE_LOG(LogTemp,Display,TEXT("ISLAND_KLEEDRIT %d put aboard rider %d at %.1f s, %.1f %.1f, going %.1f m/s"),Rit,Aboard,Time,A.x,A.y,W.riders[size_t(Aboard)].v); }
        }
    }
    const bool Near=FVector::Dist2D(Eye,FVector(Pendel::X(950.),Pendel::Y(-1080.),0.))<900.,New=bNew || Near!=bNear; bNew=false; bNear=Near;
    if(Dt<=0. && !New) return;
    // ---- The little train: a nose, an open car and the car with the tail; its propeller turns with its speed.
    if(Near) {
        int n=0;
        for(const auto& R:W.riders) if(R.what==werf::What::Pendel && n<Pendel::Trains) {
            const FTransform Head=Stands(R.Pose()); Rows[Kop].Now[n]=Head;
            for(int w=1;w<=Pendel::Cars;w++) { const FTransform T=Stands(R.Pose(w)); if(w<Pendel::Cars) Rows[Wagen].Now[n*(Pendel::Cars-1)+w-1]=T; else Rows[Staart].Now[n]=T; }
            const double Turn=FMath::Fmod(R.s*95.+Time*140.,360.);
            Rows[Schroef].Now[n]=FTransform(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Turn)),FVector(212.,0.,84.),FVector(.32))*Head;
            ++n;
        }
        // Its barriers: the arms come down with a little bounce, and two lamps wink in turn as long as they are not up.
        int a=0; for(size_t c=0;c<W.pendel.cross.size();c++) for(int e=0;e<Pendel::Arms;e++,a++) {
            const auto B=W.pendel.Arm(int(c),e); const auto& C=W.pendel.cross[c]; const double Shut=FMath::SmoothStep(0.,1.,C.shut);
            const double Up=82.*(1.-Shut)+(C.closed>0. && C.closed<1.2?2.2*FMath::Exp(-4.*C.closed)*FMath::Abs(FMath::Sin(C.closed*9.)):0.);
            const FTransform Foot(FRotator(0.,FMath::RadiansToDegrees(B.yaw),0.),FVector(B.x,B.y,B.z)*100.);
            Rows[Boom].Now[a]=FTransform(FRotator(Up,0.,0.),FVector::ZeroVector)*Foot;
            for(int k=0;k<2;k++) { const bool On=(C.shut>.02 || C.want) && (int(Time*2.6)&1)==k; Rows[Lamp].Now[a*2+k]=On?FTransform(FRotator::ZeroRotator,FVector(k?28.:-28.,16.,154.))*Foot:Away; }
        }
    }
    // ---- The children in the bowl ride their round. Whoever stands in their way (he, his brother, another child) makes them brake and wait.
    const bool Bowl=FVector::Dist2D(Eye,FVector(skate::X,skate::Y,0.))<300.,Fresh=Bowl!=bBowl; bBowl=Bowl;
    if(Bowl) {
        const double All=skate::Long(); if(SkatePace[0]<=0. && Skate[1]<=0.) for(int i=0;i<Skaters;i++) { Skate[i]=All*i/6.+(i>1?2.:0.); SkatePace[i]=1.; }
        const Pose& Me=P.Game.Player(); const double Wide=P.Game.active==Foot?1.1:2.4;
        for(int i=0;i<Skaters;i++) {
            const auto Now_=skate::On(Skate[i]); double Want=1.;
            for(double D:{1.2,2.4,3.6,5.,6.4}) {
                const auto Q=skate::On(Skate[i]+D); const auto Near_=[&](double X,double Y,double R) { return FMath::Square(X-Q.x)+FMath::Square(Y-Q.y)<R*R; }; bool Shut=Near_(Me.x,Me.y,Wide);
                for(const auto& O:W.others) Shut|=Near_(O.x,O.y,1.4);
                for(int k=0;k<Skaters;k++) if(k!=i && (k<i || D<2.)) { const auto O=skate::On(Skate[k]); Shut|=Near_(O.x,O.y,1.1); }
                if(Shut) { Want=FMath::Clamp((D-1.6)/5.,0.,1.); break; }
            }
            SkatePace[i]+=(Want-SkatePace[i])*(1.-FMath::Exp(-Dt*(Want<SkatePace[i]?7.:1.6))); if(SkatePace[i]<.02) SkatePace[i]=.001; Skate[i]=FMath::Fmod(Skate[i]+Now_.v*SkatePace[i]*Dt,All);
            const auto A=skate::On(Skate[i]); const FTransform T(FRotator(FMath::RadiansToDegrees(A.pitch),FMath::RadiansToDegrees(A.yaw),FMath::RadiansToDegrees(A.roll)),FVector(A.x,A.y,A.z+.015)*100.);
            if(i<2) Rows[Plank].Now[i]=T; else Rows[Fiets].Now[0]=T;
        }
        if(Dt>0.) { const double Far=FVector::Dist(Eye,FVector(skate::X,skate::Y,skate::Floor)); if(Far<45.) P.Sounds.Hold(ESound::road_roll,.10*FMath::Square(1.-Far/45.)*SkatePace[0],1.5); }
    }
    Boats(P,Eye,Dt); const bool Fresh2=bHouse; House(P,Eye,Dt); const bool Woke=bHouse!=Fresh2, Stunt2=bStunt; Stunt(P,Eye,Dt); const bool Blown=bStunt!=Stunt2;
    // ---- Aeroplanes on a pole rock in the wind, with their propellers; the others stand still and only their propellers turn.
    for(int i=0;i<Signs.Num();i++) { const auto& S=Signs[i]; const double T=Time*.55+i*2.1; Rows[Vlieger].Now[i]=FTransform((S.Rot.Quaternion()*FRotator(2.6*FMath::Sin(T*1.3),3.*FMath::Sin(T*.7),7.*FMath::Sin(T)).Quaternion()).GetNormalized(),S.At*100.,FVector(S.Size)); }
    for(int i=0;i<Props.Num();i++) {
        const auto& S=Props[i]; const FTransform Own(FQuat(S.Rot)*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(FMath::Fmod(Time*S.Pace,360.))),S.At*100.,FVector(S.Size));
        Rows[Schroef].Now[Pendel::Trains+i]=S.On>=0 && S.On<Signs.Num()?Own*Rows[Vlieger].Now[S.On]:Own;
    }
    for(int i=0;i<Stars.Num();i++) { const auto& S=Stars[i]; Rows[Rad].Now[i]=FTransform(FQuat(S.Rot)*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(FMath::Fmod(Time*S.Pace,360.))),S.At*100.,FVector(S.Size)); }
    for(int i=0;i<Balls.Num();i++) { const auto& S=Balls[i]; Rows[Bal].Now[i]=FTransform(FRotator(12.*FMath::Sin(Time*.11+i),FMath::Fmod(Time*S.Pace+i*70.,360.),0.),S.At*100.,FVector(S.Size)); }
    // ---- Lights that wink: from far away they are drawn larger, as a real one shines further than its lamp is wide.
    int Nth[3]{}; for(const auto& B:Blinks) {
        const bool On=B.Every<=0. || FMath::Frac(Time/B.Every+B.Phase+100.)<B.Share; const double Far=FVector::Dist(Eye,B.At);
        Rows[Flits+B.Tint].Now[Nth[B.Tint]++]=On?FTransform(FQuat::Identity,B.At*100.,FVector(B.Size*FMath::Clamp(Far/85.,1.,16.))):Away;
    }
    for(int k=0;k<KindCount;k++) {
        auto& R=Rows[k]; if(!R.Body) continue;
        const bool Up=k<=Staart || k==Boom || k==Lamp?Near:k==Plank || k==Fiets?Bowl:k==SpookKar || (k>=Geest && k<=Klap)?bHouse:k>=PopLijf?bStunt:true; if(R.Body->IsVisible()!=Up) R.Body->SetVisibility(Up); if(!Up) continue;
        for(int i=0;i<R.Now.Num();i++) if(New || (Fresh && (k==Plank || k==Fiets)) || (Woke && k>=SpookKar && k<=Klap) || (Blown && k>=PopLijf) || FVector::DistSquared(R.Now[i].GetLocation(),R.Was[i].GetLocation())>160000.) R.Was[i]=R.Now[i];
        stir::Rows(R.Body,0,R.Now,R.Was); R.Was=R.Now;
    }
    // The bell of the crossing he stands at.
    if(Near && Dt>0.) for(const auto& C:W.pendel.cross) if(C.shut>.02) { const double Far=FVector::Dist(Eye,FVector(C.x,C.y,4.)),K=.55*FMath::Square(FMath::Clamp(1.04-Far/85.,0.,1.)); if(K>.01) P.Sounds.Hold(ESound::brug_klok,K,1.25); }
    // The two little trains: one hears the nearest hum along, faster is higher, and each whistles softly when it leaves.
    if(Dt>0.) {
        double Loud=0.,Pace=0.; int i=0; bool bGhost=false; for(const auto& R:W.riders) if(R.what==werf::What::Pendel || R.what==werf::What::Spook) {
            if(i>=16) break; const auto A=R.Pose(); const bool G=R.what==werf::What::Spook; const double Far=FVector::Dist(Eye,FVector(A.x,A.y,A.z+1.)),K=FMath::Square(FMath::Clamp(1.03-Far/(G?22.:52.),0.,1.))*FMath::Min(1.,R.v/2.);
            if(K>Loud) { Loud=K; Pace=R.v/R.top; bGhost=G; } if(TrainWas[i]<.1 && R.v>=.1 && Far<(G?16.:55.)) P.Sounds.PlayAt(ESound::treintje_fluit,G?.16:.32,FVector(A.x,A.y,A.z+1.5)-Eye,P.ViewYaw,16.,G?1.45:1.12); TrainWas[i++]=R.v;
        }
        if(Loud>.01) P.Sounds.Hold(bGhost?ESound::klein_trein:ESound::treintje_rijdt,(bGhost?.16:.26)*Loud,.70+.45*Pace);
    }
}

// The boats between the islands: they nod a little on the waves, throw foam when they go fast, and call when they leave.
void FKleedShow::Boats(AIslandPilot& P,const FVector& Eye,double Dt)
{
    using namespace kleed; using Mask=EIslandMask; int n[2]{},Nth=0;
    for(const auto& R:P.Game.werf.riders) if(R.what==werf::What::Veer) {
        const int Line=R.colour/10,Kind=Line?BootBal:BootRad; if(n[Line]>=Rows[Kind].Now.Num() || Nth>=8) continue;
        const auto A=R.Pose(); const double T=Time*.9+Nth*1.7,Quick=FMath::Clamp(R.v/12.,0.,1.); const FVector At(A.x,A.y,.02*FMath::Sin(T)); const double Far=FVector::Dist2D(Eye,At);
        Rows[Kind].Now[n[Line]++]=FTransform(FRotator(.5*FMath::Sin(T*1.1)+1.1*Quick,FMath::RadiansToDegrees(A.yaw),.7*FMath::Sin(T*.8+1.)),At*100.);
        if(Dt>0. && Far<150.) {
            const FVector Way(FMath::Cos(A.yaw),FMath::Sin(A.yaw),0.),Right(-Way.Y,Way.X,0.); const auto Any=[](double Lo,double Hi) { return FMath::FRandRange(Lo,Hi); };
            P.Sounds.Hold(ESound::boat_motor,.16*FMath::Square(1.-Far/150.)*(.35+.65*Quick),.62+.25*Quick);
            if(Quick>.15) for(double S:{-1.,1.}) if(FMath::FRand()<Dt*34.*Quick) {
                P.Effects.Emit(FVector(At.X,At.Y,.08)+Way*4.9+Right*S*1.0,Right*S*Any(1.2,2.6)*Quick+Way*R.v*.35+FVector(0.,0.,Any(.5,1.6)*Quick),FLinearColor(.95f,.98f,1.f,.7f),Mask::Foam,Any(.6,1.1),Any(.18,.34),.7f,3.f);
                P.Effects.Emit(FVector(At.X,At.Y,.05)-Way*5.8+Right*S*Any(.1,1.3),Right*S*Any(.2,.8)+FVector(0.,0.,Any(.05,.5)),FLinearColor(.95f,.98f,1.f,.55f),Mask::Foam,Any(1.4,2.6),Any(.3,.55),.8f,.6f);
            }
            if(BoatWas[Nth]<.2 && R.v>=.2 && Far<110.) P.Sounds.PlayAt(ESound::horn_boat,.45,FVector(At.X,At.Y,3.)-Eye,P.ViewYaw,170.*.4,Line?1.12:1.28);
        }
        BoatWas[Nth++]=R.v;
    }
}

// The ghost house of the fair. A ghost comes out when a car of the train is close by, or whoever walks through; the large one on the roof waves at everybody.
namespace kleed
{
enum EDoes : uint8 { Chest,Dance,Tea,Bed,Wave,Fly,Peep };
struct FGhost { double X,Y,Z,Yaw,Size; uint8 Does; double Tx,Ty,Reach; };
constexpr FGhost Ghost[FKleedShow::Ghosts]={
    {12.5,18.35,.15,-115.,.95,Chest,10.2,14.6,5.4},
    {0.,1.6,.80,0.,.50,Dance,2.4,4.,6.5},{0.,1.6,.80,90.,.50,Dance,2.4,4.,6.5},{0.,1.6,.80,180.,.50,Dance,2.4,4.,6.5},{0.,1.6,.80,270.,.50,Dance,2.4,4.,6.5},
    {-6.15,9.0,.30,20.,.85,Tea,-3.4,9.,4.2},{-6.15,11.4,.30,-20.,.85,Tea,-3.4,10.5,4.2},{-5.15,12.0,.30,-60.,.80,Tea,-3.4,12.,4.2},
    {-12.45,9.9,.88,0.,.90,Bed,-10.2,10.5,4.6},{-13.0,1.9,.25,25.,1.05,Wave,-10.2,5.5,5.2},{-7.5,1.9,.25,155.,1.05,Wave,-10.2,5.5,5.2},
    {12.9,8.4,2.5,180.,.80,Fly,10.2,6.2,3.4},{7.4,18.9,.10,-60.,.80,Peep,6.4,17.,4.4},{16.2,-3.4,.35,-100.,1.2,Peep,8.,-8.,14.},
};
}
void FKleedShow::House(AIslandPilot& P,const FVector& Eye,double Dt)
{
    using namespace kleed; const FVector Home(spook::X,spook::Y,spook::Z); const double Away_=FVector::Dist2D(Eye,Home+FVector(0.,8.,0.));
    bHouse=Away_<170.; auto& W=P.Game.werf; const Pose& Me=P.Game.Player(); const double Soft=Dt>0.?1.:0.;
    {   // The large one leans out of the roof; whoever stands before the house is greeted.
        const bool Greets=FVector::Dist2D(FVector(Me.x,Me.y,0.),FVector(Home.X,Home.Y-12.,0.))<34.; Rise+=((Greets?1.:0.)-Rise)*Soft*(1.-FMath::Exp(-Dt*1.6));
        Rows[Reus].Now[0]=FTransform(FRotator(3.*FMath::Sin(Time*.7)-5.*Rise,-90.+9.*FMath::Sin(Time*.41),(4.+5.*Rise)*FMath::Sin(Time*(1.1+.9*0.))),(Home+FVector(6.7,3.6,6.9+.28*FMath::Sin(Time*.9)+.9*Rise))*100.);
    }
    if(!bHouse) return;
    // Where somebody is: the cars, he, his friends. In the measures of the house.
    TArray<FVector2D,TInlineAllocator<16>> Who; int Car=0; double Door[2]{0.,0.}; const auto Doors=[&](double X,double Y,double Near_) { for(int d=0;d<2;d++) Door[d]=FMath::Max(Door[d],FMath::Clamp(1.6-FVector2D(X-(d?-10.2:10.2),(Y-.1)*(Y*(d?-1.:1.)<0.?1.:.72)).Size()/Near_,0.,1.)); };
    for(const auto& R:W.riders) if(R.what==werf::What::Spook) for(int w=0;w<=R.wagons;w++) { const auto A=R.Pose(w); if(Car<Rows[SpookKar].Now.Num()) Rows[SpookKar].Now[Car++]=Stands(A); const FVector2D Q(A.x-Home.X,A.y-Home.Y); if(!w) Who.Add(Q); Doors(Q.X,Q.Y,3.1); }
    const auto Walks=[&](double X,double Y,double Z) { if(FMath::Abs(Z-Home.Z)<4.) { const FVector2D Q(X-Home.X,Y-Home.Y); Who.Add(Q); Doors(Q.X,Q.Y,2.0); } }; if(P.Game.active==Foot) Walks(Me.x,Me.y,Me.z); for(const auto& O:W.others) Walks(O.x,O.y,O.z);
    const double Ear=FMath::Clamp(1.1-Away_/40.,0.,1.);
    for(int i=0;i<Ghosts;i++) {
        const FGhost& S=Ghost[i]; double Best=1.e9; FVector2D At(S.Tx,S.Ty); for(const FVector2D& Q:Who) { const double D=FVector2D::Distance(Q,FVector2D(S.Tx,S.Ty)); if(D<Best) { Best=D; At=Q; } }
        const bool Out=Best<(Said[i]?S.Reach+1.2:S.Reach); Pop[i]+=((Out?1.:0.)-Pop[i])*Soft*(1.-FMath::Exp(-Dt*(Out?5.5:2.2)));
        if(Out!=Said[i] && Dt>0.) { Said[i]=Out; if(Out && Ear>0. && i!=2 && i!=3 && i!=4) { static const ESound Voice[]={ESound::samen_giechel,ESound::tocht_giechel,ESound::boem_giechel,ESound::draak_giechel,ESound::dorp_bloemlach}; P.Sounds.PlayAt(Voice[(i*3+int(Time))%5],.55,Home+FVector(S.X,S.Y,S.Z+.6)-Eye,P.ViewYaw,30.*.4,1.15+.05*(i%4)); if(S.Does==Chest) P.Sounds.PlayAt(ESound::boing,.4,Home+FVector(S.X,S.Y,1.)-Eye,P.ViewYaw,30.*.4,1.1); } }
        const double K=Pop[i],T=Time*(2.+.13*i)+i*1.9; double X=S.X,Y=S.Y,Z=S.Z,Yaw=S.Yaw,Roll=5.*FMath::Sin(T*.9),Tall=1.; const double To=FMath::RadiansToDegrees(FMath::Atan2(At.Y-S.Y,At.X-S.X));
        const auto Looks=[&](double Share) { Yaw+=FRotator::NormalizeAxis(To-Yaw)*Share; };
        switch(S.Does) {
        case Chest: Z+=.95*K+.10*K*FMath::Sin(T*1.6); Tall=.75+.25*K+.12*FMath::Sin(K*PI)*(1.-K); Looks(K); break;
        case Dance: { const double A=Time*(1.1+.5*K)+(i-1)*PI*.5; X+=1.12*FMath::Cos(A); Y+=.46*FMath::Sin(A); Z+=.16*FMath::Abs(FMath::Sin(T*1.3))*(.5+K); Yaw=FMath::RadiansToDegrees(A)+90.; Roll=9.*FMath::Sin(T*1.3); break; }
        case Tea: Z+=.06*FMath::Sin(T)+.42*K*FMath::Abs(FMath::Sin(T*1.4)); Looks(K*.9); Roll*=1.+K; break;
        case Bed: Z+=(.45+.55*K)*FMath::Abs(FMath::Sin(Time*(2.6+.4*K))); Looks(.35+.5*K); Roll=12.*FMath::Sin(Time*1.3); break;
        case Wave: X+=(S.X<-10.2?-1.:1.)*.5*(1.-K); Z+=.12*FMath::Sin(T)+.35*K; Looks(K); Roll=14.*K*FMath::Sin(Time*5.+i); break;
        case Fly: { const double A=FMath::Fmod(Time*.35,1.)*2.*PI; X=10.2+3.0*FMath::Cos(A); Y=9.2+5.6*FMath::Sin(A); Z=2.75+.25*FMath::Sin(T); Yaw=FMath::RadiansToDegrees(FMath::Atan2(5.6*FMath::Cos(A),-3.0*FMath::Sin(A))); break; }
        default: Z+=.10*FMath::Sin(T)+.30*K*FMath::Abs(FMath::Sin(T*1.2)); Looks(.3+.7*K); Roll=8.*FMath::Sin(T*1.1); break;
        }
        Rows[Geest].Now[i]=FTransform(FRotator(0.,Yaw,Roll),(Home+FVector(X,Y,Z))*100.,FVector(S.Size,S.Size,S.Size*Tall));
    }
    // The spider comes down on its thread beside the track, looks who is there, and goes up again.
    {
        double Best=1.e9; FVector2D At(-3.4,13.); for(const FVector2D& Q:Who) { const double D=FVector2D::Distance(Q,FVector2D(-3.4,12.4)); if(D<Best) { Best=D; At=Q; } } const bool Down=Best<5.; Drop+=((Down?1.:0.)-Drop)*Soft*(1.-FMath::Exp(-Dt*(Down?3.2:1.1)));
        if(Down!=bDropped && Dt>0.) { bDropped=Down; if(Down && Ear>0.) P.Sounds.PlayAt(ESound::spel_twang,.4,Home+FVector(-1.6,13.4,3.)-Eye,P.ViewYaw,30.*.4,.9); }
        Rows[Spin].Now[0]=FTransform(FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(At.Y-13.4,At.X+1.6))+14.*FMath::Sin(Time*.8),6.*FMath::Sin(Time*1.4)),(Home+FVector(-1.6,13.4,5.1-2.9*Drop+.10*Drop*FMath::Sin(Time*3.1)))*100.);
    }
    // Two pairs of doors: open for whatever comes, and shut again behind it.
    for(int d=0;d<2;d++) {
        const double Want=FMath::SmoothStep(0.,1.,Door[d]),Was_=Leaf[d]; Leaf[d]+=(Want-Leaf[d])*Soft*(1.-FMath::Exp(-Dt*(Want>Leaf[d]?7.:2.6))); if(Dt>0. && Was_<.15 && Leaf[d]>=.15 && Ear>0.) P.Sounds.PlayAt(ESound::gate_creak,.35,Home+FVector(d?-10.2:10.2,0.,1.5)-Eye,P.ViewYaw,30.*.4,1.25);
        const double Swing=92.*Leaf[d]*(d?-1.:1.); for(int k=0;k<2;k++) Rows[Klap].Now[d*2+k]=FTransform(FRotator(0.,k?90.-Swing:-90.+Swing,0.),(Home+FVector((d?-10.2:10.2)+(k?1.69:-1.69),.16,0.))*100.);
    }
}

// The last of the gates of the traffic is that of the little train: its arms stop the cars, and the train waits as long as somebody still stands on it.
void FKleedShow::Traffic(AIslandPilot& P)
{
    auto& W=P.Game.werf; if(!W.ready || P.Roads.gates.empty()) return;
    auto& C=W.pendel.cross[0]; auto& Gate=P.Roads.gates.back(); if(FMath::Abs(Gate.x-C.x)>.1 || FMath::Abs(Gate.y-C.y)>.1) return;
    Gate.shut=C.shut>.05; C.busy=false; if(!C.want && C.shut<=0.) return;
    const auto On=[&](const Pose& Q,double Long) { return FMath::Abs(Q.x-C.x)<3.4+Long*.5 && FMath::Abs(Q.y-C.y)<C.reach+1. && FMath::Abs(Q.z-4.)<6.; };
    for(const auto& Car:P.Roads.Cars()) if(On(Car.p,4.6)) { C.busy=true; return; }
    if(P.Game.active!=Foot && On(P.Game.Player(),P.Game.Ride().length)) C.busy=true;
}

// ---- The stunt park. The people on the stands look at him as those along the circuits do; when he flies they jump up, and the higher he was the louder they are when he lands.
void FKleedShow::Stunt(AIslandPilot& P,const FVector& Eye,double Dt)
{
    const Pose& Me=P.Game.Player(); const double Far=FVector::Dist2D(Eye,FVector(StuntX,StuntY,0.)); bStunt=Far<700.;
    if(!bStunt) { Flown=0.; return; }
    // The tubes: every piece leans a little on the one below it, and the wind that comes up through them runs from the foot to the head. Now and then one sags and jumps up again.
    for(int i=0;i<Dancers.Num();i++) {
        const auto& D=Dancers[i]; const double T=Time*(3.1+.23*i)+i*1.9,Sag=FMath::SmoothStep(.70,.98,FMath::Sin(Time*.41+i*2.2)); int Arm=i*PopArms;
        FTransform At(FRotator(0.,D.Yaw,0.),D.At*100.,FVector(D.Size));
        for(int k=0;k<PopParts;k++) {
            const double K=.25+.75*k/(PopParts-1.); At=FTransform(FRotator(12.*K*FMath::Sin(T-k*.62)-(k>1?15.*Sag:0.),0.,10.*K*FMath::Sin(T*.83-k*.5+1.1)))*At; Rows[PopLijf].Now[i*PopParts+k]=At;
            if(k==5) for(double S:{-1.,1.}) {
                FTransform A=FTransform(FQuat(FVector::ForwardVector,-S*(1.05+.35*FMath::Sin(T*1.1+S))),FVector(0.,S*36.,46.))*At;
                for(int m=0;m<PopArms/2;m++) { if(m) A=FTransform(FQuat(FVector::ForwardVector,-S*.55*FMath::Sin(T*1.7-m*.9+S*.8))*FQuat(FVector::RightVector,.35*FMath::Sin(T*1.3-m)),FVector(0.,0.,80.))*A; Rows[PopArm].Now[Arm++]=A; }
            }
            At=FTransform(FQuat::Identity,FVector(0.,0.,100.))*At;
        }
        Rows[PopKop].Now[i]=At;
    }
    const bool Here=FMath::Abs(Me.x-StuntX)<360. && Me.y>StuntY-90. && Me.y<StuntY+80., Rides=P.Game.active!=Foot; const double High=Me.z-Ground;
    if(Dt>0.) {
        Quiet=FMath::Max(0.,Quiet-Dt); if(Here && Rides && P.Game.airborne && High<90.) Flown=FMath::Max(Flown,High);
        else if(Flown>0.) {
            if(Flown>4.5 && Quiet<=0.) { const double K=FMath::Clamp((Flown-3.)/22.,.25,1.); P.Sounds.Play(ESound::crowd_cheer,.30+.40*K); if(Flown>9.) P.Sounds.Play(ESound::kids_yay,.35,0.,1.05,.35); Quiet=2.5; Joy=1.6+2.4*K; P.Toon(EToon::Confetti,FVector(Me.x,Me.y,Me.z+2.2),1.+1.4*K); }
            Flown=0.;
        }
        Joy=FMath::Max(Joy-Dt,Here && Flown>4.?1.:0.);
    }
    if(auto* Skin=P.Plek.RaceSkin[2]) {
        const bool Past=Here && High<60.; Skin->SetScalarParameterValue(TEXT("Joy"),float(FMath::Clamp(Joy,0.,1.))); Skin->SetScalarParameterValue(TEXT("Reach"),float(Rides?34.+FMath::Min(26.,FMath::Abs(Me.speed)*.6):20.));
        Skin->SetVectorParameterValue(TEXT("Him"),Past?FLinearColor(float(Me.x-StuntX),float(Me.y-StuntY),0.f,0.f):FLinearColor(9999.f,9999.f,0.f,0.f));
    }
}
