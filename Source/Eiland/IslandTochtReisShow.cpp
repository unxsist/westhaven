// The journey round the volcano, drawn and heard: the snowball and the snowmen, the raft with its otter, the wings, the paraglider and the geese, the cannons, the ropes
// and swings between the trees, the lantern fish, the bubble, the great jellyfish and the great bird; and over every beginning a big arrow that nods. Game.tocht moves it
// all (IslandTochtReis.h); what stands still is put down in IslandTochtPlek.inl; the volcano itself is in IslandTochtShow.cpp.
#include "IslandGame.h"
#include "IslandTochtReisShow.h"
#include "IslandHero.inl"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"

using namespace island;
namespace hol=island::tocht::hol;
using island::tocht::Rit;

namespace reisshow
{
struct FSoort { const TCHAR* Mesh; int Count; float Cull; bool bShadow; };
constexpr int Spelers=5;      // he himself and four friends
// In the order of FTochtReisShow::ESoort.
constexpr FSoort Soorten[]={{TEXT("Vlot"),Spelers,60000.f,true},{TEXT("Peddel"),8,12000.f,true},{TEXT("OtterLijf"),Spelers,14000.f,true},{TEXT("OtterKop"),Spelers,14000.f,true},{TEXT("OtterArm"),Spelers*2,9000.f,true},
    {TEXT("Bal"),Spelers+1,60000.f,true},{TEXT("Pop"),24,40000.f,true},{TEXT("Hoed"),48,24000.f,true},{TEXT("VleugelR"),Spelers+1,90000.f,true},{TEXT("VleugelL"),Spelers+1,90000.f,true},{TEXT("Tuig"),Spelers+1,30000.f,true},{TEXT("Scherm"),Spelers+1,150000.f,true},
    {TEXT("GansLijf"),7,60000.f,true},{TEXT("GansR"),7,60000.f,true},{TEXT("GansL"),7,60000.f,true},{TEXT("VogelLijf"),Spelers,200000.f,true},{TEXT("VogelR"),Spelers,200000.f,true},{TEXT("VogelL"),Spelers,200000.f,true},{TEXT("VogelR2"),Spelers,200000.f,true},{TEXT("VogelL2"),Spelers,200000.f,true},
    {TEXT("KanonLoop"),2,60000.f,true},{TEXT("Zitje"),3+Spelers,30000.f,true},{TEXT("Schommel"),2,40000.f,true},{TEXT("Lichtvis"),1,30000.f,false},{TEXT("Bel"),Spelers,30000.f,false},
    {TEXT("Kwal"),1+Spelers,120000.f,false},{TEXT("KwalArm0"),1+Spelers,60000.f,false},{TEXT("KwalArm1"),1+Spelers,60000.f,false},{TEXT("KistDeksel"),1,20000.f,true},{TEXT("Pijl"),20,90000.f,false},{TEXT("Bril"),1,20000.f,true}};
static_assert(UE_ARRAY_COUNT(Soorten)==FTochtReisShow::SoortCount);
const FTransform Ver_(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector Mtr(const tocht::V& A) { return FVector(A.x,A.y,A.z); }
FQuat Draai(const FVector& Ahead,const FVector& Up) { return FRotationMatrix::MakeFromXZ(Ahead,Up).ToQuat(); }
FTransform Neer(const tocht::Punt& P,double Size=1.) { return FTransform(Draai(Mtr(P.ahead),Mtr(P.up)),Mtr(P.at)*100.,FVector(Size)); }
FTransform Bij(const FTransform& On,const FVector& At,const FQuat& Turn=FQuat::Identity,const FVector& Size=FVector::OneVector) { return FTransform(Turn,At*100.,Size)*On; }
FQuat Om(const FVector& As,double A) { return FQuat(As,A); }
const FVector X_(1.,0.,0.),Y_(0.,1.,0.),Z_(0.,0.,1.);
FLinearColor Vrolijk(int i) { static const FLinearColor C[]={{.86f,.03f,.02f},{1.f,.55f,.02f},{.03f,.36f,.82f},{.10f,.55f,.08f}}; return C[i&3]; }

// One who rides something: he himself or a friend, as the drawing needs it.
struct FWie { Rit On=Rit::Geen; tocht::Punt P; double V=0.,Rol=0.,Stuur=0.,Groot=0.; int Plaats=0,Baas=-1,Nr=0; bool bZelf=false; };
}

// Where friend `Friend` sits in one of these things; false: he does not. His whole figure, as it is drawn (it looks along +Y).
bool AIslandPilot::TochtZit(int Friend,FTransform& Seat) const
{
    using namespace reisshow; if(Friend<0 || Friend>=Words::Friends) return false;
    const auto& T=*Game.tocht; const auto& A=T.ander[size_t(Friend)]; if(!A.hier || A.on==Rit::Geen) return false;
    const double C=FMath::Cos(A.neus),S=FMath::Sin(A.neus); const FVector Ahead(FMath::Cos(A.koers)*C,FMath::Sin(A.koers)*C,S),Right(-FMath::Sin(A.koers),FMath::Cos(A.koers),0.),Up0=FVector::CrossProduct(Ahead,Right).GetSafeNormal(),Up=(Up0*FMath::Cos(A.rol)+Right*FMath::Sin(A.rol)).GetSafeNormal(); FVector At=Mtr(A.at); FQuat Turn=Draai(Ahead,Up);
    if(A.on==Rit::Vlot) { const int Q=A.plaats&3; if(T.on==Rit::Vlot && T.vlot.baas==A.baas) { const tocht::Zit Z=T.vlot.Zitten(Q); At=Mtr(Z.at); Turn=Draai(Mtr(Z.ahead),Mtr(Z.up)); } else At+=Turn.RotateVector(FVector(Q<2?.35:-.75,Q%2?.58:-.58,.62)); }
    else if(A.on==Rit::Bal) { At.Z+=A.r*.55; Turn=Draai(FVector(FMath::Cos(A.koers),FMath::Sin(A.koers),0.),FVector::UpVector)*Om(Y_,.35*FMath::Sin(T.klok*3.)); }      // out of the top of it, he runs on it like a bear in the circus
    else if(A.on==Rit::Schommel) { const auto& Q=tocht::Boom::Zwaai(A.plaats&1); const FVector V(FMath::Cos(Q.yaw),FMath::Sin(Q.yaw),0.),Touw=V*FMath::Sin(A.r)-FVector(0.,0.,FMath::Cos(A.r)); At=Mtr(Q.haak)+Touw*Q.lang; Turn=Draai(V*FMath::Cos(A.r)+FVector(0.,0.,FMath::Sin(A.r)),-Touw); }
    else if(A.on==Rit::Klim || A.on==Rit::Lift || A.on==Rit::Daal) At.Z+=IslandHero::SeatHeight*.01*.5;
    Seat=FTransform(Turn,At*100.); Seat.AddToTranslation(-Seat.GetUnitAxis(EAxis::Z)*IslandHero::SeatHeight); Seat=FTransform(FRotator(0.,-90.,0.))*Seat; return true;
}

bool AIslandPilot::DressReis()
{
    using namespace reisshow; if(!ReisShow) ReisShow=MakeShared<FTochtReisShow>(); auto& S=*ReisShow; if(S.bTried) return S.Rows[FTochtReisShow::Pijl].Body!=nullptr;
    S.bTried=true;
    for(int k=0;k<FTochtReisShow::SoortCount;k++) {
        const auto& Wat=Soorten[k]; auto& Row=S.Rows[k]; Row.Body=CastMesh(*FString::Printf(TEXT("/Game/Island/Tocht/SM_Tocht%s.SM_Tocht%s"),Wat.Mesh,Wat.Mesh),Wat.Count,Wat.Cull);
        if(!Row.Body) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH Tocht/%s"),Wat.Mesh); continue; }
        Row.Body->SetCastShadow(Wat.bShadow); Row.Now.Init(Ver_,Wat.Count); Row.Was=Row.Now; for(int i=0;i<Wat.Count;i++) for(int d=0;d<7;d++) Row.Body->SetCustomDataValue(i,d,d<3?1.f:d<6?-1.f:0.f,false);
    }
    if(auto* Hats=S.Rows[FTochtReisShow::Hoed].Body) { const auto& P=tocht::Bal::Poppen(); for(int i=0;i<24 && i<int(P.size());i++) { const FLinearColor C=Vrolijk(P[size_t(i)].hoed); for(int Row:{i,24+i}) { Hats->SetCustomDataValue(Row,0,C.R,false); Hats->SetCustomDataValue(Row,1,C.G,false); Hats->SetCustomDataValue(Row,2,C.B,false); } } }
    if(auto* Arrows=S.Rows[FTochtReisShow::Pijl].Body) for(int i=0;i<20;i++) { Arrows->SetCustomDataValue(i,0,1.f,false); Arrows->SetCustomDataValue(i,1,.62f,false); Arrows->SetCustomDataValue(i,2,.03f,false); Arrows->SetCustomDataValue(i,3,.03f,false); }
    for(auto& R:S.Rows) if(R.Body) R.Body->MarkRenderStateDirty();
    const auto Lamp=[&](const FLinearColor& Tint,double Reik) { auto* L=NewObject<UPointLightComponent>(this); L->SetupAttachment(GetRootComponent()); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetLightColor(Tint); L->SetCastShadows(false); L->SetAttenuationRadius(float(Reik*100.)); L->SetSourceRadius(20.f); L->SetVisibility(false); L->RegisterComponent(); return L; };
    S.Vislamp=Lamp(FLinearColor(1.f,.86f,.45f),26.); S.Zaallamp[0]=Lamp(FLinearColor(1.f,.80f,.48f),46.); S.Zaallamp[1]=Lamp(FLinearColor(.55f,.92f,1.f),40.); S.Zaallamp[2]=Lamp(FLinearColor(.95f,.60f,1.f),26.);
    return S.Rows[FTochtReisShow::Pijl].Body!=nullptr;
}

double IslandTune(const TCHAR* Key,double Value);
void AIslandPilot::AnimateReis(double Dt)
{
    using K=FTochtReisShow; using namespace reisshow; const auto& T=*Game.tocht; const FVector Eye=Camera->GetComponentLocation()*.01; const double Klok=T.klok;
    // Nobody rides and no beginning is near: nothing to do, nothing to pay.
    const auto& Begin=tocht::Kern::Beginnen(); double Dicht=1.e9; for(const auto& B:Begin) Dicht=FMath::Min(Dicht,FVector::DistSquared(Eye,Mtr(B.at))); bool Vriend=false; for(const auto& A:T.ander) Vriend=Vriend || (A.hier && A.on!=Rit::Geen && A.on!=Rit::Trein);
    const bool Shown=!bGarage && !bDress && (Dicht<FMath::Square(900.) || Vriend || (T.on!=Rit::Geen && T.on!=Rit::Trein) || T.diep.hier || T.lucht.vliegen); if(!Shown && (!ReisShow || !ReisShow->bShown)) { if(ReisShow) ReisShow->Heard=T.events; return; }
    if(!DressReis()) return;
    auto& S=*ReisShow; const bool New=Shown!=S.bShown; S.bShown=Shown; if(Dt<=0. && !New) return;
    for(auto& R:S.Rows) { for(auto& One:R.Now) One=Ver_; R.Vol=0; }
    const auto Zet=[&](int Kind,const FTransform& At) { auto& R=S.Rows[Kind]; if(R.Now.IsValidIndex(R.Vol)) R.Now[R.Vol]=At; ++R.Vol; };
    if(Shown) {
        // ---- The arrows: they nod, turn slowly, and the one that comes next is bigger.
        { auto& Row=S.Rows[K::Pijl]; for(int i=0;i<int(Begin.size()) && Row.Now.IsValidIndex(i);i++) {
            const auto& B=Begin[size_t(i)]; const FVector At=Mtr(B.at); const double Ver=FVector::Dist(Eye,At); if(Ver>800. || (T.on!=Rit::Geen && Ver<30.) || (InTunnel(At.X,At.Y,At.Z)!=InTunnel(Eye.X,Eye.Y,Eye.Z) && Ver<400.)) continue;
            const bool Na=B.na==0?T.gedaan==0u:(T.gedaan>>(B.na-1)&1u)!=0u; const double Groot=B.hoog*(Na?.78:.62)*FMath::Clamp(Ver/34.,.55,2.6)*FMath::SmoothStep(1.2,4.5,Ver),Nik=.5*FMath::Abs(FMath::Sin(Klok*2.6+i)); const double Kijkt=FMath::Atan2(Eye.Y-At.Y,Eye.X-At.X);
            Row.Now[i]=FTransform(FQuat(Z_,Kijkt+.35*FMath::Sin(Klok*1.3+i)),(At+FVector(0.,0.,Nik*Groot))*100.,FVector(FMath::Max(.0001,Groot*(1.+.05*FMath::Sin(Klok*5.2+i))))); } Row.Vol=Row.Now.Num(); }

        // ---- Who rides what.
        TArray<FWie,TInlineAllocator<8>> Alle; if(T.on!=Rit::Geen) { FWie W; W.bZelf=true; W.On=T.on; const tocht::Zit Q=T.Zitten(); W.P={Q.at,Q.ahead,Q.up}; W.Stuur=T.stuurt; W.Plaats=T.on==Rit::Vlot?T.vlot.plaats:0; W.Baas=T.vlot.baas; Alle.Add(W); }
        for(int i=0;i<Words::Friends && Alle.Num()<Spelers;i++) if(const auto& A=T.ander[size_t(i)];A.hier && A.on!=Rit::Geen && i!=Game.words.me) {
            FWie W; W.On=A.on; const double C=FMath::Cos(A.neus),Sn=FMath::Sin(A.neus); const FVector Ahead(FMath::Cos(A.koers)*C,FMath::Sin(A.koers)*C,Sn),Right(-FMath::Sin(A.koers),FMath::Cos(A.koers),0.),Up0=FVector::CrossProduct(Ahead,Right).GetSafeNormal(),Up=(Up0*FMath::Cos(A.rol)+Right*FMath::Sin(A.rol)).GetSafeNormal();
            W.P={A.at,{Ahead.X,Ahead.Y,Ahead.Z},{Up.X,Up.Y,Up.Z}}; W.Stuur=A.stuur; W.Plaats=A.plaats; W.Baas=A.baas; W.Groot=A.r; W.V=A.v; W.Nr=i+1; Alle.Add(W); }

        // ---- The raft; one lies at the jetty as long as nobody is on it there.
        TArray<int,TInlineAllocator<8>> Boten; bool Steiger=FVector::Dist2D(Eye,Mtr(tocht::Vlot::Steiger()))<600.; const auto Otter=[&](const FTransform& On,int Doet,double Fase) {
            // He sits in front: looks about, points at the fall, holds on with both paws, claps.
            const FTransform Zit=Bij(On,FVector(1.62,0.,.425),FQuat(Z_,.12*FMath::Sin(Fase*.9))); Zet(K::OtterLijf,Zit); const double Kijk=Doet==1?0.:Doet==3?2.6:.55*FMath::Sin(Fase*.7)*FMath::Max(0.,FMath::Sin(Fase*.23)),Knik=Doet==2?-.25:.08*FMath::Sin(Fase*2.1);
            Zet(K::OtterKop,Bij(Zit,FVector(0.,0.,.56),FQuat(Z_,Kijk)*FQuat(Y_,Knik))); for(double E:{1.,-1.}) { const double Hoog=Doet==1?(E>0.?.05+.15*FMath::Sin(Fase*9.):1.1):Doet==2?.75:Doet==3?-.25:.95+.05*FMath::Sin(Fase*2.),Zij=Doet==3?-E*(.35+.45*FMath::Abs(FMath::Sin(Fase*9.))):Doet==1?E*.15:E*.35; Zet(K::OtterArm,Bij(Zit,FVector(.02,.13*E,.45),FQuat(Z_,Zij)*FQuat(Y_,Hoog))); } };
        const auto Slaat=[&](const FTransform& On,int Plaats,int Nr,double Stuur,bool bMij) {
            // The paddle in his hands: every stroke goes in ahead of him and comes out behind.
            double& Slag=S.Slag[FMath::Clamp(Nr,0,8)]; double& Kant=S.Kant[FMath::Clamp(Nr,0,8)]; if(bMij) { Slag=T.vlot.slag; Kant+=(T.vlot.kant-Kant)*(1.-FMath::Exp(-Dt*14.)); } else { if(FMath::Abs(Stuur)>.3) { if((Slag-=Dt*1.7)<=0.) Slag=1.; } else Slag=FMath::Max(0.,Slag-Dt*1.7); Kant+=((Stuur>0.3?1.:Stuur<-.3?-1.:Kant>0.?1.:-1.)-Kant)*(1.-FMath::Exp(-Dt*10.)); }
            const double Zwaai=Slag>0.?FMath::Cos(Slag*PI)*.85:.15,Diepte=Slag>0.?FMath::Sin(Slag*PI):0.; const FVector Hand(Plaats<2?.72:-.38,(Plaats%2?.58:-.58)+.24*Kant,1.10-.12*Diepte); Zet(K::Peddel,Bij(On,Hand,FQuat(X_,-.62*Kant*(.6+.4*Diepte))*FQuat(Y_,Zwaai))); };
        for(const auto& W:Alle) if(W.On==Rit::Vlot) {
            const FTransform On=W.bZelf?Neer(T.vlot.Op()):W.Baas==T.vlot.baas && T.on==Rit::Vlot?Neer(T.vlot.Op()):Neer(W.P); if(FVector::Dist2D(On.GetLocation()*.01,Mtr(tocht::Vlot::Steiger()))<9.) Steiger=false;
            if(!Boten.Contains(W.Baas)) { Boten.Add(W.Baas); Zet(K::Vlot,On); Otter(On,W.bZelf || (T.on==Rit::Vlot && W.Baas==T.vlot.baas)?T.vlot.otterDoet:0,Klok+W.Baas*3.); } Slaat(On,W.Plaats&3,W.Nr,W.Stuur,W.bZelf); }
        if(Steiger) { tocht::Punt P=tocht::Vlot::Rivier().loop.Op(tocht::Vlot::Begin); P.at.z+=.22+.03*FMath::Sin(Klok*1.7); const FTransform On=Bij(Neer(P),FVector::ZeroVector,FQuat(X_,.025*FMath::Sin(Klok*1.1))*FQuat(Y_,.02*FMath::Sin(Klok*1.4))); Zet(K::Vlot,On); Otter(On,FVector::Dist(Eye,Mtr(P.at))<16. && FMath::Frac(Klok*.11)<.5?1:0,Klok); }

        // ---- The snowball, its snowmen and the hats that stuck to it. One lies ready at the top.
        const auto& Poppen=tocht::Bal::Poppen(); const bool Sneeuw=FVector::Dist2D(Eye,FVector(-1260.,-3060.,0.))<750.;
        if(Sneeuw) { auto& Men=S.Rows[K::Pop]; auto& Hats=S.Rows[K::Hoed]; for(int i=0;i<24 && i<int(Poppen.size());i++) if(T.bal.weg[size_t(i)]<=0. || T.bal.weg[size_t(i)]>45.) { const auto& P=Poppen[size_t(i)]; const double Wiegt=.05*FMath::Sin(Klok*2.+i*1.7),Yaw=i*2.4; const FTransform At(FQuat(Z_,Yaw)*FQuat(X_,Wiegt),FVector(P.x,P.y,P.z-.05)*100.); Men.Now[i]=At; Hats.Now[i]=Bij(At,FVector(0.,0.,1.63),FQuat(Y_,-.12)); } Men.Vol=24; Hats.Vol=48; }
        for(const auto& W:Alle) if(W.On==Rit::Bal) {
            if(W.bZelf) { const auto& B=T.bal; const FTransform At(Draai(Mtr(B.ax),Mtr(B.az)),FVector(B.x,B.y,B.z)*100.,FVector(B.r)); Zet(K::Bal,At);
                auto& Hats=S.Rows[K::Hoed]; for(int i=0;i<24;i++) if(B.mee>>i&1u) { const double H=i*2.39996,Zt=1.-2.*FMath::Frac(i*.618+.17)*.92; const FVector D(FMath::Cos(H)*FMath::Sqrt(FMath::Max(0.,1.-Zt*Zt)),FMath::Sin(H)*FMath::Sqrt(FMath::Max(0.,1.-Zt*Zt)),Zt); if(Hats.Now.IsValidIndex(24+i)) Hats.Now[24+i]=FTransform(FRotationMatrix::MakeFromZ(At.TransformVectorNoScale(D)).ToQuat(),At.TransformPosition(D*96.)); } }
            else { const double R=FMath::Max(.7,W.Groot); Zet(K::Bal,FTransform(FQuat(Z_,FMath::Atan2(W.P.ahead.y,W.P.ahead.x))*FQuat(Y_,FMath::Fmod(Klok*9./R,2.*PI)),Mtr(W.P.at)*100.,FVector(R))); } }
        if(Sneeuw && T.on!=Rit::Bal) { const tocht::V B=tocht::Bal::Start(); Zet(K::Bal,FTransform(FQuat(X_,.06*FMath::Sin(Klok*1.9)),FVector(B.x,B.y,B.z+.62)*100.,FVector(.7))); }

        // ---- Wings and canopies; on the summit one of each lies ready.
        const auto Vleugels=[&](const FTransform& Rug,double Slaan) { Zet(K::Tuig,Rug); Zet(K::VleugelR,Bij(Rug,FVector(0.,.02,0.),FQuat(X_,Slaan))); Zet(K::VleugelL,Bij(Rug,FVector(0.,-.02,0.),FQuat(X_,-Slaan))); };
        const auto Scherm=[&](const FTransform& Zit,double Bol) { Zet(K::Scherm,FTransform(Zit.GetRotation(),Zit.GetLocation(),FVector(1.,FMath::Max(.05,Bol),FMath::Max(.25,Bol)))); };
        for(const auto& W:Alle) if(W.On==Rit::Vlieg) {
            const bool Pak=W.bZelf?T.lucht.doek==tocht::Doek::Pak:W.Plaats==int(tocht::Doek::Pak); const FTransform At=Neer(W.P); const double In=W.bZelf?T.lucht.in:9.;
            if(Pak) Vleugels(Bij(At,FVector(-.14,0.,.42)),-.10+.05*FMath::Sin(Klok*7.)+.35*(W.bZelf?FMath::Clamp(T.lucht.vz/18.,-.6,.6):0.)+.9*FMath::Exp(-In*3.)); else { const double Open=W.bZelf?FMath::Clamp(T.since>0. && T.lucht.zucht>=0.?1.-FMath::Exp(-FMath::Min(In,9.)*2.2):1.,.1,1.):1.; const FVector Vooruit=Mtr(W.P.ahead); Scherm(FTransform(Draai(FVector(Vooruit.X,Vooruit.Y,Vooruit.Z*.35),Mtr(W.P.up)),Mtr(W.P.at)*100.),Open*(1.+.012*FMath::Sin(Klok*5.))); } }
        for(int d=0;d<2;d++) { const tocht::V A=tocht::Lucht::Start(d); if(FVector::Dist(Eye,Mtr(A))>500. || T.on==Rit::Vlieg) continue; const double Yaw=.9; if(!d) Vleugels(FTransform(FQuat(Z_,Yaw+PI),FVector(A.x,A.y,A.z+1.25+.06*FMath::Sin(Klok*1.6))*100.),.12*FMath::Sin(Klok*2.2)-.15); else Scherm(FTransform(FQuat(Z_,Yaw),FVector(A.x,A.y,A.z+.5)*100.),1.+.03*FMath::Sin(Klok*2.6)); }
        if(T.on==Rit::Vlieg && T.lucht.vliegen) for(const auto& G:T.lucht.gans) {
            const FTransform At(FQuat(Z_,G.koers)*FQuat(X_,G.rol)*FQuat(Y_,-.05),FVector(G.x,G.y,G.z)*100.,FVector(1.25)); const double Slag=FMath::Sin(G.slag),Op=.12+.62*Slag; Zet(K::GansLijf,Bij(At,FVector(0.,0.,-.05*Slag))); if(&G==&T.lucht.gans[0]) Zet(K::Bril,Bij(At,FVector(.665,0.,.115-.05*Slag)));      // the first one wears a flying cap
            Zet(K::GansR,Bij(At,FVector(.03,.10,.07),FQuat(X_,Op))); Zet(K::GansL,Bij(At,FVector(.03,-.10,.07),FQuat(X_,-Op))); }

        // ---- The great bird. Its wings beat slowly: up with bent elbows, down stretched; between two beats it sails.
        for(const auto& W:Alle) if(W.On==Rit::Vogel) {
            const double F=Klok*2.2+W.Nr,Zeilt=FMath::SmoothStep(-.2,.6,FMath::Sin(Klok*.42+W.Nr)),Slag=FMath::Sin(F)*(1.-.88*Zeilt),Na=FMath::Sin(F-1.1)*(1.-.88*Zeilt); const FTransform At=Bij(Neer(W.P),FVector(0.,0.,-.95-.16*Slag)); Zet(K::VogelLijf,Bij(At,FVector(0.,0.,.95)));
            for(double E:{1.,-1.}) { const FTransform Arm=Bij(At,FVector(.55,E*.92,.50),FQuat(X_,E*(.10+.46*Slag))); Zet(E>0.?K::VogelR:K::VogelL,Arm); Zet(E>0.?K::VogelR2:K::VogelL2,Bij(Arm,FVector(.35,E*4.35,0.),FQuat(X_,E*(-.10+.50*Na-.16*Slag)))); } }

        // ---- The cannons: the barrel rises as he sits in it, jumps back when it goes off.
        for(int i=0;i<tocht::Kanon::Stuks;i++) {
            const auto& P=tocht::Kanon::Van(i); const bool Mijn=T.on==Rit::Kogel && T.kanon.welk==i; double Op=.42; if(Mijn) Op=tocht::Kanon::Helling(i)*hol::Zacht(FMath::Min(T.kanon.tijd,tocht::Kanon::Lont)/1.6); else for(const auto& A:T.ander) if(A.hier && A.on==Rit::Kogel && A.plaats/2==i) Op=A.neus;
            if(!Mijn && T.kanon.knal[size_t(i)]>0. && T.kanon.knal[size_t(i)]<8.) Op=FMath::Lerp(tocht::Kanon::Helling(i),.42,FMath::SmoothStep(3.,8.,T.kanon.knal[size_t(i)])); const double Na=T.kanon.knal[size_t(i)],Terug=Na>0. && Na<1.6?.55*FMath::Exp(-Na*4.)*FMath::Cos(Na*9.):0.,Bol=Mijn && !T.kanon.los && T.kanon.tijd>2.?1.+.10*FMath::Sin((T.kanon.tijd-2.)*28.)*(T.kanon.tijd-2.):1.; FTransform At(FQuat(Z_,P.yaw)*FQuat(Y_,-Op),FVector(P.at.x,P.at.y,P.at.z+1.2)*100.,FVector(1./FMath::Sqrt(FMath::Max(.5,Bol)),Bol,Bol)); At.AddToTranslation(-At.GetUnitAxis(EAxis::X)*Terug*100.); Zet(K::KanonLoop,At); }

        // ---- Seats on the ropes, swings over the edge.
        if(Eye.X>1500. && FVector::Dist2D(Eye,FVector(2630.,2780.,0.))<700.) {
            const auto Hangt=[&](int i,double Op,double Wieg) { const tocht::V A=tocht::Boom::OpTouw(i,Op),B=tocht::Boom::OpTouw(i,FMath::Min(1.,Op+.02)),C=tocht::Boom::OpTouw(i,FMath::Max(0.,Op-.02)); const FVector V=(Mtr(B)-Mtr(C)).GetSafeNormal2D(); return FTransform(Draai(V,FVector(0.,0.,1.))*FQuat(X_,-Wieg),Mtr(A)*100.); };
            for(int i=0;i<tocht::Boom::Touwen;i++) if(!(T.on==Rit::Touw && T.boom.touw==i)) Zet(K::Zitje,Hangt(i,.004,.05*FMath::Sin(Klok*1.3+i))); if(T.on==Rit::Touw && T.boom.touw>=0) Zet(K::Zitje,Hangt(T.boom.touw,T.boom.t,T.boom.wieg));
            for(const auto& W:Alle) if(!W.bZelf && W.On==Rit::Touw) Zet(K::Zitje,FTransform(Draai(FVector(W.P.ahead.x,W.P.ahead.y,0.),Mtr(W.P.up)),(Mtr(W.P.at)+Mtr(W.P.up)*2.05)*100.));
            for(int i=0;i<tocht::Boom::Zwaaien;i++) { const auto& Q=tocht::Boom::Zwaai(i); double A=T.on==Rit::Schommel && T.boom.zwaai==i?T.boom.hoek:T.boom.vrij[size_t(i)]+.03*FMath::Sin(Klok*1.1+i); for(const auto& B:T.ander) if(B.hier && B.on==Rit::Schommel && (B.plaats&1)==i) A=B.r; Zet(K::Schommel,FTransform(FQuat(Z_,Q.yaw)*FQuat(Y_,-A),Mtr(Q.haak)*100.)); } }

        // ---- Under water.
        const auto& D=T.diep; if(D.hier) {
            if(!D.binnen || T.on==Rit::Kwal) { const double Zw=Klok*6.; Zet(K::Lichtvis,FTransform(FQuat(Z_,D.vk+.16*FMath::Sin(Zw))*FQuat(X_,.06*FMath::Sin(Klok*2.)),Mtr(D.vis)*100.,FVector(1.5+.05*FMath::Sin(Klok*3.)))); }
            const tocht::V Q=tocht::Diep::Kwal(); const auto Kwal=[&](const FVector& At,double Fase,double Yaw) { const double P=FMath::Sin(Fase),Q2=FMath::Sin(Fase-.9); Zet(K::Kwal,FTransform(FQuat(Z_,Yaw),At*100.,FVector(1.-.10*P,1.-.10*P,1.+.13*P))); Zet(K::KwalArm0,FTransform(FQuat(Z_,Yaw),At*100.,FVector(1.-.08*Q2,1.-.08*Q2,1.+.10*Q2))); Zet(K::KwalArm1,FTransform(FQuat(Z_,Yaw*1.3),At*100.,FVector(1.-.10*P,1.-.10*P,1.+.14*Q2))); };
            if(T.on!=Rit::Kwal) Kwal(FVector(Q.x,Q.y,Q.z+2.3+.25*FMath::Sin(Klok*.8)),Klok*1.8,Klok*.1);
            for(const auto& W:Alle) if(W.On==Rit::Kwal) Kwal(Mtr(W.P.at)-FVector(0.,0.,2.12),Klok*2.7+W.Nr,Klok*.1+W.Nr);
            const double Wil=D.kist>0.?1.:0.; S.Deksel+=(Wil-S.Deksel)*(1.-FMath::Exp(-Dt*3.)); const tocht::V Tr=tocht::Diep::Troon(); Zet(K::KistDeksel,FTransform(FQuat(X_,(1.9*S.Deksel+.03*FMath::Sin(Klok*3.)*(1.-Wil)+.02)),FVector(Tr.x,Tr.y+.05,hol::SchatVloer+1.24)*100.)); }
        for(const auto& W:Alle) if(W.On==Rit::Bel) { const double Tr=.05*FMath::Sin(Klok*5.+W.Nr); Zet(K::Bel,FTransform(FQuat(Z_,Klok*.6),(Mtr(W.P.at)+FVector(0.,0.,.45))*100.,FVector(1.45*(1.+Tr),1.45*(1.-Tr*.6),1.45*(1.-Tr*.6)))); }
    }
    for(int k=0;k<K::SoortCount;k++) {
        auto& R=S.Rows[k]; if(!R.Body) continue; bool Any=false; if(Shown) for(int i=0;i<FMath::Min(R.Vol,R.Now.Num());i++) Any=Any || R.Now[i].GetLocation().Z>-80000.;
        if(R.Body->IsVisible()!=Any) { R.Body->SetVisibility(Any); R.bNew=true; } if(!Any) continue;
        for(int i=0;i<R.Now.Num();i++) if(New || R.bNew || FVector::DistSquared(R.Now[i].GetLocation(),R.Was[i].GetLocation())>160000.) R.Was[i]=R.Now[i];
        R.bNew=false; R.Body->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true); R.Was=R.Now;
    }
    const auto Licht=[&](UPointLightComponent* L,bool On,const FVector& At,double Kracht) { if(!L) return; if(L->IsVisible()!=On) L->SetVisibility(On); if(On) { L->SetWorldLocation(At*100.); L->SetIntensity(float(Kracht)); } }; const auto& D=T.diep;
    Licht(S.Vislamp,Shown && D.hier && !D.binnen && FVector::Dist(Eye,Mtr(D.vis))<160.,Mtr(D.vis)+FVector(FMath::Cos(D.vk),FMath::Sin(D.vk),.55)*.9,IslandTune(TEXT("tochtvis"),900.)*(1.+.15*FMath::Sin(Klok*7.)+.8*FMath::Min(1.,D.blij)));
    const bool Zaal=Shown && D.hier && (D.binnen || ((T.on==Rit::Bel || T.on==Rit::Kwal) && Eye.Z<hol::SchatVloer+20.)); Licht(S.Zaallamp[0],Zaal,FVector(hol::SchatX,hol::SchatZ_+2.,hol::SchatVloer+10.5),IslandTune(TEXT("tochtschat"),2600.)); Licht(S.Zaallamp[1],Zaal,FVector(hol::SchatX,hol::SchatN-9.,hol::SchatVloer+8.),IslandTune(TEXT("tochtschat2"),1200.)); Licht(S.Zaallamp[2],Zaal,Mtr(tocht::Diep::Kwal())+FVector(0.,0.,3.4),IslandTune(TEXT("tochtkwal"),700.)*(1.+.25*FMath::Sin(Klok*1.8)));
    if(Dt<=0. || !Shown) { S.Heard=T.events; return; }
    ReisSpat(Dt); ReisGeluid(Dt);
}

// Spray, snow, feathers, bubbles: what flies about while he rides.
void AIslandPilot::ReisSpat(double Dt)
{
    using Mask=EIslandMask; using namespace reisshow; const auto& T=*Game.tocht; auto& S=*ReisShow; auto& R=Effects.Random; const FVector Eye=Camera->GetComponentLocation()*.01; const double Klok=T.klok; const auto Any=[&](double A,double Z) { return double(R.FRandRange(float(A),float(Z))); }; const auto Kans=[&](double PerSec) { return R.FRand()<Dt*PerSec; };
    if(T.feest>0. && Kans(2.6)) { const FVector P=Mtr(T.hij.at)+FVector(Any(-14.,14.),Any(-14.,14.),Any(6.,15.)); Toon(R.FRand()<.5?EToon::Confetti:EToon::Vonken,P,Any(1.6,3.)); }      // the whole ring round
    if(T.on==Rit::Vlot && T.vlot.vertrek<=0.) {
        const auto& V=T.vlot; const FTransform On=Neer(V.Op()); const FVector Vaart=On.GetUnitAxis(EAxis::X)*V.v; const double Wild=FMath::Clamp((V.v-3.)/9.,0.,1.);
        if(!V.lucht) for(double E:{1.,-1.}) for(int i=0;i<2;i++) if(Kans(16.+44.*Wild)) { const FVector P=On.TransformPosition(FVector(Any(-1.2,2.2),E*1.5,-.12)*100.)*.01; Effects.Emit(P,Vaart*Any(.3,.8)+On.GetUnitAxis(EAxis::Y)*E*Any(.4,2.4)*(1.+Wild)+FVector(0.,0.,Any(.4,2.6)*(.4+Wild)),FLinearColor(.92f,.97f,1.f,.75f),i?Mask::Spray:Mask::Drop,Any(.35,.9),i?.28+.3*Wild:.07,i?.7:0.,1.f); }
        if(!V.lucht && Kans(20.*Wild)) Effects.Emit(On.TransformPosition(FVector(2.4,Any(-1.1,1.1),0.)*100.)*.01,Vaart*.5+FVector(Any(-1.,1.),Any(-1.,1.),Any(1.5,4.)),FLinearColor(.95f,.98f,1.f,.6f),Mask::Splash,Any(.4,.8),.5,.9,.9f);
        if(V.kolk>0.) for(int i=0;i<3;i++) if(Kans(40.)) { const double A=Any(-PI,PI),Q=Any(1.6,3.2); Effects.Emit(On.GetLocation()*.01+FVector(FMath::Cos(A)*Q,FMath::Sin(A)*Q,-.15),FVector(-FMath::Sin(A),FMath::Cos(A),.10)*Any(2.,4.),FLinearColor(1.f,1.f,1.f,.7f),Mask::Foam,Any(.5,.9),.35,.3,0.f); }
    }
    if(T.on==Rit::Bal) { const auto& B=T.bal; const double V=FMath::Sqrt(B.vx*B.vx+B.vy*B.vy); if(!B.lucht) for(int i=0;i<3;i++) if(Kans(V*3.2)) Effects.Emit(FVector(B.x-B.vx*.05+Any(-.6,.6)*B.r,B.y-B.vy*.05+Any(-.6,.6)*B.r,B.z-B.r*.9),FVector(-B.vx*Any(.0,.25)+Any(-1.6,1.6),-B.vy*Any(.0,.25)+Any(-1.6,1.6),Any(1.,4.)),FLinearColor(1.f,1.f,1.f,.75f),i?Mask::Smoke:Mask::Drop,Any(.5,1.2),i?.35:.07,i?.9:0.,i?.25f:1.f); }
    if(T.on==Rit::Vlieg) {
        const auto& L=T.lucht; const tocht::Zit Z=T.Zitten(); const FTransform At=Neer({Z.at,Z.ahead,Z.up}); if(L.doek==tocht::Doek::Pak) for(double E:{1.,-1.}) if(Kans(34.)) Effects.Emit(At.TransformPosition(FVector(-.3,E*2.5,.7)*100.)*.01,FVector::ZeroVector,FLinearColor(1.f,1.f,1.f,.32f),Mask::Trail,.7,.10,.12,0.f);
        if(L.warm>.2) for(int i=0;i<2;i++) if(Kans(14.*L.warm)) { const double A=Any(-PI,PI),Q=Any(3.,11.); Effects.Emit(FVector(L.x+FMath::Cos(A)*Q+FMath::Cos(L.koers)*L.v*.7,L.y+FMath::Sin(A)*Q+FMath::Sin(L.koers)*L.v*.7,L.z+Any(-6.,2.)),FVector(-FMath::Sin(A)*3.,FMath::Cos(A)*3.,Any(5.,9.)),i?FLinearColor(1.f,.85f,.25f,.9f):FLinearColor(.45f,.75f,.15f,.95f),i?Mask::Glint:Mask::Leaf,Any(1.4,2.6),i?.08:.16,0.,-.05f); } }
    // Warm air can be seen from afar: a turning column of leaves and gold, where he flies.
    if(T.on==Rit::Vlieg) for(const auto& B:tocht::Lucht::Warmte()) if(FVector2D(B.x-T.lucht.x,B.y-T.lucht.y).Size()<520.) for(int i=0;i<2;i++) if(Kans(26.)) { const double H=Any(FMath::Max(0.,Terrain(B.x,B.y)),B.top),A=Klok*.5+H*.03+Any(-.5,.5)+(i?PI:0.),Q=B.r*(.28+.14*FMath::Sin(H*.05)); Effects.Emit(FVector(B.x+FMath::Cos(A)*Q,B.y+FMath::Sin(A)*Q,H),FVector(-FMath::Sin(A)*7.,FMath::Cos(A)*7.,8.),FLinearColor(1.f,.80f,.30f,.75f),Mask::Glint,Any(2.,3.4),.75,0.,0.f); }
    if(T.on==Rit::Vogel && Kans(1.2)) Effects.Emit(FVector(T.lucht.x,T.lucht.y,T.lucht.z-.8),FVector(Any(-1.,1.),Any(-1.,1.),Any(-.6,.2)),FLinearColor(.55f,.80f,1.f,.95f),Mask::Leaf,Any(2.,3.5),.22,0.,.05f);
    if(T.on==Rit::Kogel) { if(!T.kanon.los && T.kanon.tijd>.8) { const auto& P=tocht::Kanon::Van(T.kanon.welk); const double Q=(T.kanon.tijd-.8)/2.1; const FVector At(P.at.x-FMath::Cos(P.yaw)*(1.5-.6*Q),P.at.y-FMath::Sin(P.yaw)*(1.5-.6*Q),P.at.z+1.75); for(int i=0;i<2;i++) if(Kans(70.)) Effects.Emit(At,FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(.4,3.)),FLinearColor(1.f,Any(.6,.95),.25f,1.f),Mask::Glint,Any(.2,.5),.07,0.,1.f).bHot=true; } else if(T.kanon.los) for(int i=0;i<2;i++) if(Kans(50.)) Effects.Emit(Mtr(T.Zitten().at),FVector(Any(-.8,.8),Any(-.8,.8),Any(-.8,.8)),i?FLinearColor(1.f,1.f,1.f,.4f):FLinearColor(Any(.3,1.),Any(.3,1.),Any(.3,1.),1.f),i?Mask::Smoke:Mask::Paper,Any(1.,2.),i?.5:.13,i?1.2:0.,i?0.f:.12f); }
    if(T.on==Rit::Bel || (T.on==Rit::Kwal && T.Zitten().at.z<0.)) for(int i=0;i<2;i++) if(Kans(16.)) Effects.Emit(Mtr(T.Zitten().at)+FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(-2.5,0.)),FVector(Any(-.2,.2),Any(-.2,.2),Any(.6,1.6)),FLinearColor(.80f,.96f,1.f,.55f),Mask::Halo,Any(.8,1.8),Any(.05,.16),0.,0.f);
    if(T.on==Rit::Kwal && T.Zitten().at.z>1.) for(int i=0;i<2;i++) if(Kans(30.)) Effects.Emit(Mtr(T.Zitten().at)+FVector(Any(-2.2,2.2),Any(-2.2,2.2),Any(-8.,-2.)),FVector(0.,0.,Any(-1.,0.)),FLinearColor(1.f,.70f,1.f,.8f),i?Mask::Glint:Mask::Drop,Any(.8,1.6),.09,0.,i?0.f:.6f);
    if(T.diep.hier && !T.diep.binnen && Kans(5.) && FVector::Dist(Eye,Mtr(T.diep.vis))<90.) Effects.Emit(Mtr(T.diep.vis)+FVector(0.,0.,.4),FVector(Any(-.2,.2),Any(-.2,.2),Any(.3,.9)),FLinearColor(1.f,.92f,.55f,.8f),Mask::Glint,Any(.8,1.6),.10,0.,0.f);
    if(T.diep.binnen && Kans(4.)) { const auto& B=tocht::Diep::Bergen[R.RandRange(0,2)]; const double A=Any(-PI,PI),Q=FMath::Sqrt(Any(0.,1.))*B.r*.8; Effects.Emit(FVector(B.x+FMath::Cos(A)*Q,B.y+FMath::Sin(A)*Q,hol::SchatVloer+B.hoog*(1.-hol::Zacht(Q/B.r))+.1),FVector(0.,0.,.1),FLinearColor(1.f,.95f,.70f,1.f),Mask::Glint,Any(.4,.8),.22,-.1,0.f); }
    (void)S;
}

void AIslandPilot::ReisGeluid(double Dt)
{
    using Zeg=tocht::Zeg; using N=ESound; using namespace reisshow; auto& S=*ReisShow; const auto& T=*Game.tocht; auto& R=Effects.Random; const FVector Eye=Camera->GetComponentLocation()*.01,Side=Camera->GetRightVector(); (void)Dt;
    const auto Any=[&](double A,double Z) { return double(R.FRandRange(float(A),float(Z))); }; const auto Luid=[&](const FVector& At,double Reach) { return FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/Reach,0.,1.)); };
    const auto Klinkt=[&](N Which,const FVector& At,double Gain,double Reach,double Rate=1.,double Late=0.) { if(Which==N::Count) return; const FVector To=At-Eye; const double Q=Gain*Luid(At,Reach); if(Q>.012) Sounds.Play(Which,Q,.75*FVector::DotProduct(To/FMath::Max(1.,To.Size()),Side),Rate,Late); };
    if(T.events-S.Heard>80 || T.events<S.Heard) S.Heard=FMath::Max(0,T.events-80);
    for(;S.Heard<T.events;++S.Heard) {
        const auto& E=T.ring[size_t(S.Heard%96)]; const FVector At(E.x,E.y,E.z); const double Var=Any(.95,1.06);
        switch(E.what) {
        case Zeg::Slag: Klinkt(KlankOf(TEXT("tocht_peddel"),N::wagen_peddel),At,.4*E.size,40.,Var); MakeSplash(FVector(At.X,At.Y,At.Z-.75),.35,FVector::ZeroVector); break;
        case Zeg::Hup: Klinkt(KlankOf(TEXT("tocht_hup"),N::kids_yay),At,.5,60.,1.15); Toon(EToon::Glitter,At+FVector(0.,0.,1.2),1.2); break;
        case Zeg::Bonk: Klinkt(N::boing,At,.5*E.size,60.,.7*Var); Klinkt(N::blok_hout,At,.4,50.,.8); break;
        case Zeg::Lach: Klinkt(KlankOf(TEXT("tocht_lach"),N::samen_giechel),At,.55,60.,Var); break;
        case Zeg::Plons: Klinkt(E.size>1.2?N::splash_big:N::splash_small,At,FMath::Min(1.,.45*E.size),130.,Var); if(E.size>.6) MakeSplash(At,E.size,FVector::ZeroVector); if(E.size>1.) Toon(EToon::Plons,At,E.size); break;
        case Zeg::Kolk: Klinkt(KlankOf(TEXT("tocht_kolk"),N::boost_whoosh),At,.5,70.,.6); break;
        case Zeg::Otter: Klinkt(KlankOf(TEXT("tocht_otter"),N::samen_giechel),At,.45,40.,1.7); break;
        case Zeg::Bons: Klinkt(KlankOf(TEXT("tocht_sneeuw"),N::landing_thud),At,.5*E.size,90.,.8*Var); Toon(EToon::Sneeuw,At,E.size); break;
        case Zeg::Pop: Klinkt(N::pop,At,.6,70.,Var); Klinkt(N::boing,At,.3,60.,1.3*Var); Toon(EToon::Sneeuw,At,1.); break;
        case Zeg::Barst: Klinkt(KlankOf(TEXT("tocht_plof"),N::landing_thud),At,.9,150.,.6); Klinkt(N::whoosh,At,.6,100.,.7); Toon(EToon::Sneeuw,At,3.); Toon(EToon::Pof,At,3.4); Toon(EToon::Confetti,At+FVector(0.,0.,2.),1.4); break;
        case Zeg::Vleugels: Klinkt(N::whoosh,At,.7,80.,.8); Klinkt(N::boost_whoosh,At,.4,80.,1.2); break;
        case Zeg::Ganzen: Klinkt(KlankOf(TEXT("tocht_gans"),N::dier_eend),At,.6,160.); Klinkt(KlankOf(TEXT("tocht_gans"),N::dier_eend),At,.4,160.,1.15,.35); break;
        case Zeg::Gak: Klinkt(KlankOf(TEXT("tocht_gans"),N::dier_eend),At,.45,140.,Var); break;
        case Zeg::Wind: Klinkt(N::wind_gusts,At,.6,90.,1.1); Klinkt(N::magic_sparkle,At,.25,60.,.9); break;
        case Zeg::Scherm: Klinkt(KlankOf(TEXT("tocht_scherm"),N::whoosh),At,.8,90.,.65); break;
        case Zeg::Land: Klinkt(N::landing_thud,At,.4,60.,1.1); Toon(EToon::Stofring,At,1.); break;
        case Zeg::Vogel: Klinkt(KlankOf(TEXT("tocht_vogel"),N::whale_song),At,.5,240.,1.7*Var); break;
        case Zeg::Lont: Klinkt(KlankOf(TEXT("tocht_lont"),N::spoor_stoom_sis),At,.5,50.,1.4); break;
        case Zeg::Boem: Klinkt(N::boom_big,At,.7,500.,1.15); Klinkt(N::boost_whoosh,At,.6,160.); Rumble=FMath::Max(Rumble,.25*Luid(At,60.)); Toon(EToon::Pof,At,3.2); Toon(EToon::Confetti,At,2.6); Toon(EToon::Stofring,At-FVector(0.,0.,1.7),2.); break;
        case Zeg::Rol: Klinkt(KlankOf(TEXT("tocht_rol"),N::lijn_mijn),At,.3*E.size,50.,1.3*Var); break;
        case Zeg::Zwaai: Klinkt(N::whoosh,At,.25*E.size,30.,.9+.2*E.size); break;
        case Zeg::Piep: Klinkt(KlankOf(TEXT("tocht_piep"),N::Count),At,.25*E.size,34.,Var); break;
        case Zeg::Greep: Klinkt(N::blok_hout,At,.22,24.,1.3*Var); if(T.on==Rit::Klim && T.boom.rots) Toon(EToon::Steentjes,At,.35); break;
        case Zeg::Licht: Klinkt(N::magic_sparkle,At,.5,70.,1.2); Toon(EToon::Glitter,At,1.); break;
        case Zeg::Bel: Klinkt(KlankOf(TEXT("tocht_blub"),N::bubbles),At,.7,80.,.8); Toon(EToon::Bubbels,At,2.); break;
        case Zeg::Knap: Klinkt(N::pop,At,.8,60.,.8); Klinkt(N::splash_small,At,.4,50.); Toon(EToon::Bubbels,At,1.6); Toon(EToon::Glitter,At,1.6); break;
        case Zeg::Munt: Klinkt(KlankOf(TEXT("tocht_munt"),N::coin_get),At,.35,30.,Any(.8,1.3)); break;
        case Zeg::Feest: Klinkt(N::fanfare_hero,At,.6,200.); Klinkt(N::kids_yay,At,.6,200.); break;
        case Zeg::Schat: Klinkt(N::fanfare_hero,At,.45,80.); Klinkt(KlankOf(TEXT("tocht_munt"),N::coin_get),At,.6,60.,.9,.1); Toon(EToon::Glitter,At+FVector(0.,0.,1.),2.4); Toon(EToon::Confetti,At+FVector(0.,0.,1.4),1.6); break;
        default: break;      // the volcano: IslandTochtShow.cpp
        }
    }
    // What goes on: water, wind, rolling snow.
    if(T.on==Rit::Vlot) { const double V=FMath::Clamp(T.vlot.v/12.,0.,1.); Sounds.Hold(KlankOf(TEXT("tocht_rivier"),N::waterfall),.14+.45*V,.85+.3*V); if(T.vlot.lucht) Sounds.Hold(N::wind_fast,.35,1.); }
    if(T.on==Rit::Bal) { const double V=FMath::Clamp(FMath::Sqrt(T.bal.vx*T.bal.vx+T.bal.vy*T.bal.vy)/16.,0.,1.); if(!T.bal.lucht) Sounds.Hold(KlankOf(TEXT("tocht_rolbal"),N::volcano_rumble),.20+.30*V,1.3+.5*V); Sounds.Hold(N::wind_fast,.25*V,.9); }
    if(T.on==Rit::Vlieg) { const bool Pak=T.lucht.doek==tocht::Doek::Pak; Sounds.Hold(Pak?N::wind_fast:N::wind_gusts,Pak?.22+.30*FMath::Clamp((T.lucht.v-25.)/30.,0.,1.):.22,Pak?.9+T.lucht.v*.004:.9); }
    if(T.on==Rit::Vogel) Sounds.Hold(N::wind_gusts,.20+.15*FMath::Clamp(T.lucht.v/60.,0.,1.),1.);
    if(T.on==Rit::Kogel && T.kanon.los) Sounds.Hold(N::wind_fast,.5,1.15);
    if(T.on==Rit::Touw) Sounds.Hold(KlankOf(TEXT("tocht_rol"),N::lijn_mijn),.12+.30*FMath::Clamp(T.boom.v/14.,0.,1.),1.2+.04*T.boom.v);
    if(T.on==Rit::Schommel) Sounds.Hold(N::wind_gusts,.05+.22*FMath::Clamp(FMath::Abs(T.boom.vhoek),0.,1.),1.1);
    if(T.on==Rit::Kwal && T.Zitten().at.z>1.) Sounds.Hold(N::wind_gusts,.15,1.2);
}

// For the photographs and films of the tests: `tocht=2,ts=300` puts him in the middle of a ride: 1 mine train, 2 raft, 3 snowball, 4 wings and 5 paraglider from the
// summit, 6 wings and 7 paraglider from the crater, 8 on the great bird, 9 in the bubble, 10 on the jellyfish, 11 the dragon has to sneeze; ts = how far along, in metres.
void AIslandPilot::TochtProef(int Kind,double S)
{
    using namespace island::tocht; auto& T=*Game.tocht; const auto Vaart=[&](Doek D,int Nr) { const Punt Q=Lucht::Route(Nr).Op(S); T.lucht.Op(T,Game,D,Nr,Q.at,FMath::Atan2(Q.ahead.y,Q.ahead.x),D==Doek::Pak?38.:15.,0.); T.lucht.gs=S+30.; T.lucht.in=5.; };
    Game.active=Foot; switch(Kind) {
    case 1: T.berg.plaats=3; T.berg.trein.s=S; T.berg.trein.v=8.; T.berg.trein.rijdt=true; T.berg.trein.halte=S>hol::Rails().hal?1:0; T.Stap(Game,Rit::Trein); break;
    case 2: T.vlot.Los(9.); T.vlot.baas=0; T.vlot.kolkNr=-1; T.vlot.s=S; T.vlot.v=5.; T.vlot.z=Vlot::Rivier().loop.Op(S).at.z+.22; T.Stap(Game,Rit::Vlot); break;
    case 3: { const Punt Q=Bal::Pad().Op(S); T.bal=Bal(); T.bal.r=.7+S*.0028; T.bal.x=Q.at.x; T.bal.y=Q.at.y; T.bal.z=island::Terrain(Q.at.x,Q.at.y)+T.bal.r; T.bal.vx=Q.ahead.x*9.; T.bal.vy=Q.ahead.y*9.; T.bal.koers=FMath::Atan2(Q.ahead.y,Q.ahead.x); T.bal.s=S; T.Stap(Game,Rit::Bal); break; }
    case 4: Vaart(Doek::Pak,0); break; case 5: Vaart(Doek::Scherm,0); break; case 6: Vaart(Doek::Pak,1); break; case 7: Vaart(Doek::Scherm,1); break;
    case 8: { auto& L=T.lucht; const Punt Q=Lucht::Route(2).Op(S); L.route=2; L.gs=S; L.x=Q.at.x; L.y=Q.at.y; L.z=Q.at.z; L.koers=FMath::Atan2(Q.ahead.y,Q.ahead.x); L.v=30.; L.in=9.; L.vz=L.rol=L.neus=L.warm=L.wind=0.; T.Stap(Game,Rit::Vogel); break; }
    case 9: T.diep.vanaf={}; T.diep.s=S; T.diep.v=2.; T.Stap(Game,Rit::Bel); break; case 10: T.diep.s=S; T.diep.v=3.; T.Stap(Game,Rit::Kwal); break;
    case 11: T.berg.Nies(T,false); break; default: break; }
    if(T.on!=Rit::Geen) { const Zit Q=T.Zitten(); Pose& P=Game.fleet[size_t(Foot)]; P.x=Q.at.x; P.y=Q.at.y; P.z=Q.at.z; P.yaw=FMath::Atan2(Q.ahead.y,Q.ahead.x); ViewYaw=P.yaw; }
}
