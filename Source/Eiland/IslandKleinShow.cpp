// Tiny and gigantic, drawn and heard: the bottles, the change itself, his own figure on every size, the lens on mouse height and on tower height.
// Game.klein (IslandKlein.cpp) moves it all.
#include "IslandGame.h"
#include "IslandKleinShow.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "IslandHero.inl"

using namespace island;

namespace kleinshow
{
struct FSoort { const TCHAR* Mesh; int Count; float Cull; };
// In the order of FKleinShow::EKind.
constexpr FSoort Soorten[]={{TEXT("FlesBlauw"),8,0.f},{TEXT("FlesRood"),10,0.f},{TEXT("FlesGroen"),8,0.f},{TEXT("Paraplu"),2,0.f},
    {TEXT("AutoRood"),2,4000.f},{TEXT("AutoBlauw"),2,4000.f},{TEXT("AutoGeel"),2,4000.f},{TEXT("AutoGroen"),2,4000.f},{TEXT("Wiel"),32,4000.f},{TEXT("Sleutel"),8,3000.f},{TEXT("Suiker"),64,3000.f},{TEXT("Toets"),52,3000.f},
    {TEXT("Beer"),2,3000.f},{TEXT("Eend"),2,3000.f},{TEXT("Robot"),2,3000.f},{TEXT("Poort"),1,0.f},{TEXT("LampRood"),3,0.f},{TEXT("LampGroen"),3,0.f},
    {TEXT("BaanSlaapkamer"),1,0.f},{TEXT("BaanOverloop"),1,0.f},{TEXT("BaanLichter"),1,0.f},{TEXT("BaanWoonkamer"),1,0.f},{TEXT("BaanPiano"),1,0.f},{TEXT("BaanTafel"),1,0.f},{TEXT("BaanKeuken"),1,0.f},{TEXT("BaanHal"),1,0.f},{TEXT("BaanTrap"),1,0.f},{TEXT("BaanTerug"),1,0.f},{TEXT("BaanLus"),1,0.f},
    {TEXT("Lieveheer"),12,3000.f},{TEXT("DekL"),12,3000.f},{TEXT("DekR"),12,3000.f},{TEXT("Neushoorn"),8,3000.f},{TEXT("Poot"),120,2000.f},{TEXT("VleugelL"),12,2000.f},{TEXT("VleugelR"),12,2000.f},{TEXT("VlagRood"),90,16000.f},{TEXT("VlagGeel"),90,16000.f},
    {TEXT("AutoGoud"),1,4000.f},{TEXT("Knoop"),12,2500.f},{TEXT("DradenBoven"),1,0.f},{TEXT("DradenHal"),1,0.f},{TEXT("Jojo"),2,3000.f},{TEXT("Pan"),1,0.f},{TEXT("Notendop"),2,5000.f},{TEXT("Strohoed"),1,0.f},
    {TEXT("Paddo"),14,8000.f},{TEXT("PaddoGeel"),12,8000.f},{TEXT("Paddohuis"),1,0.f},{TEXT("Pluis"),12,4000.f},{TEXT("Pluisbol"),12,4000.f},{TEXT("Dauw"),40,1500.f},{TEXT("Halm"),40,1500.f},{TEXT("Slak"),1,4000.f},{TEXT("Mier"),36,900.f},{TEXT("Muisje"),1,0.f},{TEXT("MuisPoot"),4,0.f}};
// The pieces of the course that stand on the upper floor: from there they rise.
constexpr bool Boven1[]={true,true,false,false,false,false,false,false,false,true,true};
FQuat Stand1(const klein::P3& Ahead,const klein::P3& Up) { return FRotationMatrix::MakeFromXZ(FVector(Ahead.x,Ahead.y,Ahead.z),FVector(Up.x,Up.y,Up.z)).ToQuat(); }
static_assert(UE_ARRAY_COUNT(Soorten)==FKleinShow::KindCount);
const FTransform Weg(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector Naar(const klein::P3& A) { return FVector(A.x,A.y,A.z); }
void Draaiknop(const TCHAR* Name,float Value) { if(IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(Name)) Var->Set(Value,ECVF_SetByCode); }
}

FKleinShow& AIslandPilot::KleinShow1() { if(!KleinShow) KleinShow=MakeShared<FKleinShow>(); return *KleinShow; }

// What E does here, "" while there is nothing to press, nullptr: nothing of ours.
const TCHAR* AIslandPilot::KleinWords() const
{
    if(const int Fles=klein::Bij(Game); Fles>=0) switch(klein::Fles1(Game,Fles).soort) {
        case klein::Fles::Klein: return TEXT("Klein worden!");
        case klein::Fles::Groot: return TEXT("Reus worden!");
        default: return TEXT("Weer gewoon!");
    }
    if(Game.klein.in && !Game.klein.in->wissel.bezig) {       // with somebody else: in his hand, or he in mine
        const auto& W2=Game.klein.in->samen; if(W2.bij>=0) return W2.til>.9?TEXT("Eraf!"):TEXT("");
        if(W2.houdt>=0) return TEXT("Neerzetten");
        if(W2.Bij(Game)>=0 && W2.gevraagd<=0.) return TEXT("Op mijn hand!");
    }
    if(Game.klein.Muisje() && Game.klein.in && !Game.klein.in->wissel.bezig) {
        const auto& R=Game.klein.in->rit; const Pose& P=Game.Player(); const klein::P3 Hier{P.x,P.y,P.z};
        if(R.in>=0) return FMath::Abs(R.autos[0].v)<.25 && R.race.stand==klein::Race1::Vrij?TEXT("Uitstappen"):TEXT("");
        if(R.lijn>=0) return TEXT("");
        const auto& W1=*Game.klein.in; if(W1.zit.op!=klein::Zit1::Niets) return W1.zit.v<.4?TEXT("Eraf"):TEXT("");
        if(W1.hond.Dicht(Game,Hier)) return TEXT("Op zijn neus!");
        if(klein::Tuin1::Hier(Hier)) { if(W1.tuin.BijSlak(Hier)) return TEXT("Opstappen!"); if(W1.tuin.BijPluis(Hier)>=0) return TEXT("Vliegen!"); if(W1.tuin.BijDeur(Hier) && W1.tuin.deur>2.) return TEXT("Klop klop!"); }
        if(W1.huis.BijTrein(Hier)) return TEXT("Instappen!");
        if(W1.huis.BijBoot(Hier)>=0) return TEXT("Varen!");
        if(!W1.beesten.vers && W1.beesten.Bij(Hier)>=0) return TEXT("Opstappen!");
        if(!R.vers && R.Bij(Hier)>=0) return TEXT("Racen!");
        if(!R.vers && R.BijLijn(Hier)>=0) return TEXT("Vastpakken!");
    }
    if(Game.klein.Reus() && Game.klein.in && !Game.klein.in->wissel.bezig) {
        const auto& R=Game.klein.in->reus;
        if(R.wagen>=0) return R.los>0. || R.omlaag || R.til<.99?TEXT(""):TEXT("Neerzetten");
        if(R.Bij(Game)>=0) return TEXT("Optillen!");
        if(!R.zit && Game.klein.in->lijf.stil>1.5 && Game.klein.in->lijf.grond && Game.klein.in->lijf.doet==klein::Doet::Loopt) return TEXT("Gaan zitten");
    }
    return Game.klein.on?TEXT(""):nullptr;
}

// How big he is drawn: his father is a bigger mouse too.
double AIslandPilot::KleinTall() const { return Game.klein.size*(Saga.look.grown?1.28:1.); }

void AIslandPilot::AnimateKlein(double Dt)
{
    using K=FKleinShow; using namespace kleinshow; using N=ESound;
    const auto& Me=Game.klein; const Pose& P=Game.Player(); const FVector Eye=Camera->GetComponentLocation()*.01;
    // In his kitchen there are bottles, whatever his size. Far from all of them and on his own size this costs nothing.
    const auto& All=klein::Dranken(); bool Near=Me.on; if(Me.in) Me.in->groei=FMath::Clamp(HeroTall/FMath::Max(.01,Me.size),.7,1.6);
    if(!Near) for(const auto& D:All) if(FVector::DistSquared(Naar(D.waar.Echt()),Eye)<55.*55.) { Near=true; break; }
    if(!Near && (!KleinShow || KleinShow->bLeeg)) return;
    auto& S=KleinShow1();
    if(!S.bTried && Near) {
        S.bTried=true;
        for(int k=0;k<K::KindCount;k++) {
            S.Rows[k].Body=CastMesh(*FString::Printf(TEXT("/Game/Klein/SM_Klein%s.SM_Klein%s"),Soorten[k].Mesh,Soorten[k].Mesh),Soorten[k].Count,Soorten[k].Cull);
            S.Rows[k].Now.Init(Weg,Soorten[k].Count); S.Rows[k].Was=S.Rows[k].Now;
        }
    }
    const bool Shown=Near && !bGarage && !bDress; const double T=Game.time;
    for(auto& R:S.Rows) for(auto& One:R.Now) One=Weg;
    if(Shown) {
        int n[3]={}; const int Bij=klein::Bij(Game);
        for(int i=0;i<klein::Flessen(Game);i++) {
            const auto& D=klein::Fles1(Game,i); const int Kind=int(D.soort)==0?K::FlesBlauw:int(D.soort)==1?K::FlesRood:K::FlesGroen; int& At=n[int(D.soort)]; if(At>=Soorten[Kind].Count) continue;
            const FVector Q=Naar(D.waar.Echt()); if(FVector::DistSquared(Q,Eye)>FMath::Square(60.*FMath::Max(1.,D.maat))) continue;
            // It hops a little when he stands beside it, and shines all the time.
            const double Wil=i==Bij?1.:0.,Hop=Wil*FMath::Abs(FMath::Sin(T*5.2))*.05*D.maat,Knijp=1.+Wil*.10*FMath::Sin(T*10.4+1.);
            S.Rows[Kind].Now[At++]=FTransform(FRotator(0.,14.*FMath::Sin(T*.8+i),4.*Wil*FMath::Sin(T*5.2)),(Q+FVector(0.,0.,Hop))*100.,FVector(D.maat*(2.-Knijp),D.maat*(2.-Knijp),D.maat*Knijp));
            if(Dt>0. && Effects.Random.FRand()<Dt*(2.+7.*Wil)) {
                const FLinearColor Kleur=int(D.soort)==0?FLinearColor(.25f,.7f,1.f,1.f):int(D.soort)==1?FLinearColor(1.f,.45f,.15f,1.f):FLinearColor(.35f,1.f,.4f,1.f); const double A=Effects.Random.FRand()*2.*PI,R=.07*D.maat;
                Effects.Emit(Q+FVector(R*FMath::Cos(A),R*FMath::Sin(A),(.05+.2*Effects.Random.FRand())*D.maat),FVector(0.,0.,.16*D.maat),Kleur,EIslandMask::Glint,.9,.018*D.maat,0.,0.);
            }
        }
    }
    KleinBaan(Dt); KleinDieren(Dt); KleinHuis(Dt); KleinTuin(Dt); if(Shown) KleinReus(Dt);
    // ---- What happens to him.
    const double Big=Me.size; const FVector Voet(P.x,P.y,P.z);
    if(Me.on && Me.in) {
        const auto& W=Me.in->wissel; const auto& L=Me.in->lijf; const bool Muis=Me.doel<.5;
        if(S.Wissels!=Me.wissels) {
            S.Wissels=Me.wissels;
            if(W.bezig) { S.Slok=0; Sounds.Play(Sounds.Or(KlankOf(TEXT("klein_slok"),N::slurp),N::slurp),.8); Sounds.Play(W.naar==1.?KlankOf(TEXT("klein_terug"),N::pop):W.naar<W.van?KlankOf(TEXT("klein_krimp"),N::magic_sparkle):KlankOf(TEXT("klein_groei"),N::level_up),.75,0.,1.,.35); }
        }
        if(W.bezig && W.slok!=S.Slok) {
            S.Slok=W.slok;
            if(W.knip && W.slok<4) { Sounds.Play(KlankOf(TEXT("klein_hik"),N::dino_hiccup),.7,0.,1.25-.12*W.slok); Toon(EToon::Bubbels,Voet+FVector(0.,0.,1.1),.35); }
            else { Toon(EToon::Glitter,Voet+FVector(0.,0.,.6*Big),FMath::Clamp(Big,.05,6.)); if(W.knip) { Toon(EToon::Stofring,Voet,4.); Rumble=.7; } else if(W.naar>1.) Rumble=.25*W.slok; }
        }
        // A new body counts from nothing: that is no step and no landing (it was the thud of a giant in his bedroom).
        if(L.stappen<S.Stappen || (W.bezig && Me.doel==1.)) S.Stappen=L.stappen;
        if(L.klappen<S.Klappen || (W.bezig && Me.doel==1.)) S.Klappen=L.klappen;
        if(L.stappen!=S.Stappen) {
            S.Stappen=L.stappen;
            if(Muis) { if(Sounds.Has(KlankOf(TEXT("klein_tik"),N::Count))) Sounds.Play(KlankOf(TEXT("klein_tik")),.22,0.,.9+.2*Effects.Random.FRand()); }
            else if(Big>2. && L.doet==klein::Doet::Loopt) {
                const bool Nat=klein::Water(Game,P.x,P.y)>P.z+.5; const double Hard=FMath::Clamp(.3+.09*L.v,.3,1.);
                Sounds.Play(Nat?KlankOf(TEXT("reus_plons"),N::splash_big):KlankOf(TEXT("reus_stap"),N::dino_step),(Nat?.5:.62)*Hard,0.,.62+.08*Effects.Random.FRand()); Rumble=FMath::Max(Rumble,.22+.3*Hard);
                const double Kant=(L.stappen&1?1.:-1.)*.12*Big; const FVector Zool=Voet+FVector(-FMath::Sin(P.yaw)*Kant,FMath::Cos(P.yaw)*Kant,0.);
                Toon(Nat?EToon::Plons:EToon::Stofring,Nat?FVector(Zool.X,Zool.Y,0.):Zool,Nat?3.4:2.2);
            }
        }
        if(L.klappen!=S.Klappen) { S.Klappen=L.klappen; if(Muis) Sounds.Play(N::landing_thud,.10,0.,2.); else if(Big<=2.) Sounds.Play(N::landing_thud,.25,0.,1.2); else { Sounds.Play(N::boom_big,.55,0.,.8); Rumble=1.; Toon(EToon::Stofring,Voet,5.); } }
        S.Tik=0.;
    } else S.Wissels=Me.wissels;
    const bool Gehaald=Me.on && Me.in && Me.in->rit.in>=0 && Me.in->rit.zweef>0.;       // carried back to the road, car and all
    if(Me.on && Me.in && (Gehaald || Me.in->lijf.doet==klein::Doet::Zweeft)) {
        S.Open=FMath::Min(1.,S.Open+Dt*5.); const double Zwaai=.12*FMath::Sin(T*3.3),Uit=S.Open*(1.+.18*FMath::Sin(S.Open*PI));
        S.Rows[K::Paraplu].Now[0]=FTransform(FQuat(FVector::ForwardVector,Zwaai)*FQuat(FVector::RightVector,.10*FMath::Sin(T*2.6)),(Voet+FVector(0.,0.,(Gehaald?.9:1.18)*KleinTall()))*100.,FVector(KleinTall()*(Gehaald?1.7:1.)*FMath::Max(.02,Uit)));
    } else S.Open=0.;
    S.bLeeg=true;
    for(auto& R:S.Rows) if(R.Body) {
        bool Moved=false,Any=false; for(int i=0;i<R.Now.Num();i++) { Moved|=!R.Now[i].Equals(R.Was[i],.0001); Any|=R.Now[i].GetLocation().Z>-80000.; }
        // Whatever was not there a moment ago does not come flying in: then its last place is where it is now.
        if(Moved || R.bSeen!=Any) { for(int i=0;i<R.Now.Num();i++) if(R.Was[i].GetLocation().Z<-80000. || FVector::DistSquared(R.Was[i].GetLocation(),R.Now[i].GetLocation())>FMath::Square(400.)) R.Was[i]=R.Now[i]; R.Body->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,false); R.Was=R.Now; }
        if(R.bSeen!=Any) { R.bSeen=Any; R.Body->SetVisibility(Any); }
        if(Any) S.bLeeg=false;
    }
    // The shadows of the sun are made of tiles that are finest round his own feet: for a mouse three steps finer.
    if(const bool Fine=Me.on && Me.size<.4; Fine!=S.bFine) { S.bFine=Fine; Draaiknop(TEXT("r.Shadow.Virtual.Clipmap.FirstLevel"),Fine?2.f:6.f); }
}

// ---- The great course and the toy cars. It stands there only while he is small: then it folds up out of the floor, one piece after the other.
void AIslandPilot::KleinBaan(double Dt)
{
    using K=FKleinShow; using namespace kleinshow; using N=ESound; auto& S=KleinShow1(); const auto& Me=Game.klein; const bool Er=Me.in && !bGarage && !bDress && klein::OpKaart(Game.Player().x,Game.Player().y) && (Me.Muisje() || (!Me.on && Game.words.on && Me.in->samen.Muizen(Game)));      // his father sees it too
    S.Op=Er?FMath::Min(1.,S.Op+Dt/2.6):FMath::Max(0.,S.Op-Dt/.7); if(S.Op<=0.) { S.Stand=0; return; }
    const FVector Huis(HomeX*100.,HomeY*100.,HomeZ*100.); const double T=Game.time;
    for(int i=0;i<=K::BaanLus-K::BaanSlaapkamer;i++) {
        const double U=FMath::Clamp(S.Op*1.9-i*.085,0.,1.); if(U<=.002) continue;
        const double Hoog=U>=1.?1.:1.-FMath::Exp(-5.*U)*FMath::Cos(9.*U)*(1.-U),Vloer=Boven1[i]?500.:0.;
        S.Rows[K::BaanSlaapkamer+i].Now[0]=FTransform(FQuat::Identity,Huis+FVector(0.,0.,Vloer*(1.-Hoog)),FVector(1.,1.,FMath::Max(.01,Hoog)));
    }
    if(!Me.in) return;
    const auto& R=Me.in->rit; const auto& Baan=klein::Huisbaan(); if(R.vers) return; const FVector Eye=Camera->GetComponentLocation()*.01; const auto& Race=R.race;
    // ---- The cars, their wheels and the key that turns.
    const bool Goud=Me.knopen+1u==1u<<klein::Knopen().size();          // all the golden buttons: his car is of gold
    int Wielen=0,Sleutels=0,Vol[4]={}; S.Draaien+=Dt*(1.+3.*FMath::Abs(R.autos[0].v));
    for(int i=0;i<klein::Autos;i++) {
        const auto& A=R.autos[size_t(i)]; const FQuat Q=Stand1(A.ahead,A.up); const double Klein1=FMath::SmoothStep(0.,1.,FMath::Clamp(S.Op*3.-1.,0.,1.));
        // On its springs: it dips when it lands or bumps, and trembles a hair when it goes.
        const double Veer=-.006*FMath::Max(0.,A.klap)*FMath::Sin(A.klap*40.)+.0007*FMath::Sin(T*47.+i)*FMath::Min(1.,FMath::Abs(A.v)); const FVector At=Naar(A.at)*100.; const FQuat Kast=Q*FQuat(FVector::ForwardVector,A.stuur*A.v*.05)*FQuat(FVector::RightVector,-FMath::Clamp(A.turbo,0.,1.)*.035);
        const int Kind=K::AutoRood+FMath::Clamp(A.kleur,0,3); if(i==0 && Goud) S.Rows[K::AutoGoud].Now[0]=FTransform(Kast,At+Q.RotateVector(FVector(0.,0.,Veer*100.)),FVector(Klein1)); else if(Vol[A.kleur&3]<2) S.Rows[Kind].Now[Vol[A.kleur&3]++]=FTransform(Kast,At+Q.RotateVector(FVector(0.,0.,Veer*100.)),FVector(Klein1));
        for(const double X:{9.3,-9.2}) for(const double Y:{-6.6,6.6}) if(Wielen<Soorten[K::Wiel].Count) {
            const FQuat Zij(FVector::UpVector,(X>0.?A.stuur*.38:0.)+(Y<0.?PI:0.)); S.Rows[K::Wiel].Now[Wielen++]=FTransform(Q*Zij*FQuat(FVector::RightVector,FMath::Fmod(A.wiel*(Y<0.?-1.:1.),2.*PI)),At+Q.RotateVector(FVector(X,Y,3.4)*Klein1),FVector(Klein1));
        }
        S.Rows[K::Sleutel].Now[Sleutels++]=FTransform(Kast*FQuat(FVector::ForwardVector,FMath::Fmod(A.wiel*.35+T*(A.v>.05?2.:0.),2.*PI)),At+Q.RotateVector(FVector(-13.6,0.,6.6)*Klein1),FVector(Klein1));
        if(i>0 && !A.los && i!=R.ander) S.Rows[i==1?K::Beer:i==2?K::Eend:K::Robot].Now[0]=FTransform(Kast*FQuat(FVector::ForwardVector,.12*FMath::Sin(T*3.1+i*2.)),At+Q.RotateVector(FVector(-1.4,0.,5.0)),FVector(1.));
        // A tail of light behind whoever has just been pushed.
        if(A.turbo>.05 && Dt>0. && Effects.Random.FRand()<Dt*70.) { const FVector Uit=(At+Q.RotateVector(FVector(-16.,Effects.Random.FRandRange(-3.f,3.f),4.4)))*.01; Effects.Emit(Uit,Q.RotateVector(FVector(-.5,0.,.1)),FLinearColor(1.f,.62f+.3f*Effects.Random.FRand(),.12f,1.f),EIslandMask::Glint,.35,.022,0.,0.); }
    }
    // ---- Sugar on the road, and the keys that have just been driven over.
    if(S.Op>.8) {
        const auto& Lumps=klein::Snoepjes(); for(size_t i=0;i<Lumps.size() && i<64;i++) if(R.suiker>>i&1u) { const auto Q=Baan.On(Lumps[i].s); const FVector Up=Naar(Q.up),Right=FVector::CrossProduct(Up,Naar(Q.ahead)),At=Naar(Q.at)+Right*Lumps[i].w+Up*(.042+.008*FMath::Sin(T*3.+i)); if(FVector::DistSquared(At,Eye)<12.*12.) { S.Rows[K::Suiker].Now[int(i)]=FTransform(Stand1(Q.ahead,Q.up)*FQuat(FVector::UpVector,FMath::Fmod(T*1.6+i,2.*PI))*FQuat(FVector::ForwardVector,.5),At*100.); if(Dt>0. && Effects.Random.FRand()<Dt*1.2) Effects.Emit(At+FVector(0.,0.,.02),FVector(0.,0.,.05),FLinearColor(1.f,.97f,.8f,1.f),EIslandMask::Glint,.5,.012,0.,0.); } }
        for(int i=0;i<52;i++) if(const double Licht=R.lampen[size_t(i)];Licht>.02) S.Rows[K::Toets].Now[i]=FTransform(FQuat::Identity,Huis+FVector(976.5,-470.+65.-(i+.5)*2.5,71.62-.4*Licht),FVector(1.,FMath::Clamp(Licht*2.,.05,1.),1.));
    }
    // ---- The gate and its lamps, a little ahead of where he waits.
    if(S.Op>.55) {
        double Start=0.; static double Stond=-1.; if(Stond<0.) { for(Start=0.;Start<Baan.Long();Start+=Baan.stap) if(Baan.On(Start).soort&klein::Meet) break; Stond=Start+3.*Baan.stap+.95; }
        const auto Q=Baan.On(Stond); const double Op=FMath::Clamp((S.Op-.55)/.25,0.,1.),Hoog=Op*(1.+.3*FMath::Sin(Op*PI)); const FQuat D=Stand1(Q.ahead,klein::P3{0.,0.,1.}); const FVector At=(Naar(Q.at)-FVector(0.,0.,.022))*100.;
        S.Rows[K::Poort].Now[0]=FTransform(D,At,FVector(1.,1.,FMath::Max(.02,Hoog)));
        const bool Telt=Race.stand==klein::Race1::Telt,Weg1=Race.stand==klein::Race1::Loopt1 && Race.t<1.6; const int Aan=Telt?FMath::Clamp(int(Race.t/.8),0,3):0;
        for(int i=0;i<3;i++) if(Weg1 || i<Aan) S.Rows[Weg1?K::LampGroen:K::LampRood].Now[i]=FTransform(D*FQuat(FVector::RightVector,-PI/2.),At+D.RotateVector(FVector(-3.5,(i-1)*7.,53.2)),FVector(1.+.12*FMath::Sin(T*30.)*FMath::Exp(-4.*FMath::Fmod(Race.t,.8))));
        if(Telt && Aan!=S.Tel && Aan>0) Sounds.Play(N::start_lamp,.7,0.,1.); S.Tel=Aan;
        if(S.Stand!=int(Race.stand)) {
            if(Race.stand==klein::Race1::Loopt1) { Sounds.Play(N::start_lamp,.8,0.,2.); Sounds.Play(N::crowd_cheer,.35); }
            if(Race.stand==klein::Race1::Feest) { Sounds.Play(N::level_up,.9); Sounds.Play(N::crowd_cheer,.7,0.,1.15); const FVector Hier=Naar(R.autos[0].at); for(int i=0;i<4;i++) Toon(EToon::Confetti,Hier+FVector(FMath::Cos(i*1.6)*.3,FMath::Sin(i*1.6)*.3,.35),.16); }
            S.Stand=int(Race.stand); S.Ronde=Race.ronde;
        }
        if(Race.ronde!=S.Ronde) { S.Ronde=Race.ronde; if(Race.stand==klein::Race1::Loopt1) { Sounds.Play(N::magic_sparkle,.6); Sounds.Play(N::crowd_cheer,.35,0.,1.2); } }
    }
    // ---- What his own car says.
    const auto& A=R.autos[0]; const bool Rijdt=R.in>=0; const double V=FMath::Abs(A.v);
    if(Rijdt) {
        const N Motor=KlankOf(TEXT("klein_auto"),N::engine_electric),Rol=KlankOf(TEXT("klein_baan"),N::road_roll);
        Sounds.Hold(Motor,.16+.16*FMath::Min(1.,V/2.),.75+.42*V+(A.turbo>0.?.2:0.)); if(!A.los && A.hop<=0.) Sounds.Hold(Rol,.10*FMath::Min(1.,V/1.6),1.1+.3*V);
        if(A.botst!=S.Botst) Sounds.Play(N::pop,.5,0.,.7+.2*Effects.Random.FRand());
        if(A.landt!=S.Landt) { Sounds.Play(N::landing_thud,.3,0.,1.9); Toon(EToon::Stofring,Naar(A.at),.10); }
        if(A.zoet!=S.Zoet) { Sounds.Play(N::whoosh,.4,0.,1.5); Rumble=FMath::Max(Rumble,.10); }
        if(R.snoep!=S.Snoep) { Sounds.Play(N::pop,.5,0.,1.5); Sounds.Play(N::magic_sparkle,.4,0.,1.35); Toon(EToon::Glitter,Naar(A.at)+FVector(0.,0.,.08),.10); }
        const bool Lus=!A.los && Baan.On(A.s).soort&klein::Lus; if(Lus && !S.bLus) Sounds.Play(KlankOf(TEXT("klein_lus"),N::whoosh),.6,0.,.9); S.bLus=Lus;
    }
    if(R.toetsen!=S.Toetsen && R.toets>=0) {      // a scale down the piano: white keys only
        static constexpr int Wit[7]={0,2,4,5,7,9,11}; const int Key=51-R.toets,Note=12*(Key/7)+Wit[Key%7]-27; Sounds.Play(N::piano_note,.62*R.luid,0.,FMath::Pow(2.,FMath::Clamp(Note,-26,26)/12.));
    }
    if(R.gered!=S.Gered) { S.Gered=R.gered; Sounds.Play(N::whoosh,.4,0.,1.3); Sounds.Play(N::magic_sparkle,.5,0.,1.2); Toon(EToon::Glitter,Naar(A.at)+FVector(0.,0.,.06),.12); }
    S.Botst=A.botst; S.Landt=A.landt; S.Zoet=A.zoet; S.Snoep=R.snoep; S.Toetsen=R.toetsen;
}

// ---- The beetles and the ladybirds of the garden, and what his dog says to somebody so small.
void AIslandPilot::KleinDieren(double Dt)
{
    using K=FKleinShow; using N=ESound; auto& S=KleinShow1(); const auto& Me=Game.klein; if(!Me.Muisje() || !Me.in || bGarage || bDress) return;
    const auto& B=Me.in->beesten; const auto& Zit=Me.in->zit; const Pose& P=Game.Player(); const double T=Game.time; if(B.vers) return;
    int Nl=0,Nn=0,Np=0;
    for(size_t i=0;i<B.all.size();i++) {
        const auto& One=B.all[i]; const bool Rood=One.soort==klein::Woning::Lieveheer; int& At=Rood?Nl:Nn; if(FMath::Square(One.at.x-P.x)+FMath::Square(One.at.y-P.y)>400. || At>=(Rood?12:8)) continue;
        const double Vliegt=One.vleugel,Slag=FMath::Sin(T*95.+i),Wiebel=(1.-Vliegt)*.03*FMath::Sin(One.poot*60.); const double Zweef=Vliegt*.006*FMath::Sin(T*4.1+i*1.3);
        const FQuat Q=FQuat(FRotator(0.,FMath::RadiansToDegrees(One.yaw),0.))*FQuat(FVector::ForwardVector,One.helt*Vliegt+Wiebel)*FQuat(FVector::RightVector,Vliegt*(.10-.12*One.v)); const FVector Hier=(kleinshow::Naar(One.at)+FVector(0.,0.,Zweef+.0015*FMath::Sin(T*2.3+i)))*100.;
        const auto Zet=[&](int Kind,int Which,const FVector& Off,const FQuat& Turn) { S.Rows[Kind].Now[Which]=FTransform(Q*Turn,Hier+Q.RotateVector(Off*100.)); };
        Zet(Rood?K::Lieveheer:K::Neushoorn,At,FVector::ZeroVector,FQuat::Identity);
        if(Rood) {
            // The cases of its wings swing open, and under them the wings buzz.
            const double Open=Vliegt*(.95+.04*Slag); for(const int Kant:{-1,1}) Zet(Kant<0?K::DekL:K::DekR,At,FVector(.048,0.,.036+.012*Vliegt),FQuat(FVector::UpVector,-Kant*Open)*FQuat(FVector::ForwardVector,-Kant*Open*.45));
            if(Vliegt>.25) for(const int Kant:{-1,1}) Zet(Kant<0?K::VleugelL:K::VleugelR,At,FVector(.010,Kant*.012,.066),FQuat(FVector::ForwardVector,Kant*(-.25-.75*Slag)));
        }
        // Six legs, three and three; in the air they hang.
        const double Stap=One.poot*2.*PI/.052; for(int k=0;k<6 && Np<120;k++) {
            const int Kant=k%2?1:-1,Rij=k/2; const double Fase=Stap+((Rij+(k%2))%2?PI:0.),Heen=(1.-Vliegt)*.42*FMath::Sin(Fase),Op=(1.-Vliegt)*FMath::Max(0.,FMath::Cos(Fase))*.30*FMath::Min(1.,One.v*6.)+Vliegt*.10;
            const FQuat Zij(FVector::UpVector,(Kant>0?0.:PI)+Kant*(Rij==0?-.45:Rij==1?0.:.45)-Kant*Heen); Zet(K::Poot,Np++,FVector((Rood?.030:.036)-(Rood?.028:.038)*Rij,Kant*(Rood?.026:.030),.032),Zij*FQuat(FVector::ForwardVector,Op-Vliegt*.5));
        }
        ++At;
        if(int(i)==Zit.nr && Zit.op==klein::Zit1::Beest) { if(One.vliegt) Sounds.Hold(KlankOf(TEXT("klein_zoem"),N::plane_prop),.10+.05*One.v,1.7+.25*FMath::Max(0.,One.vz)); if(One.gevlogen!=S.Gevlogen) { S.Gevlogen=One.gevlogen; Sounds.Play(N::magic_sparkle,.4,0.,1.3); Toon(EToon::Glitter,kleinshow::Naar(One.at),.12); } }
    }
    // The dog: breath like a warm wind, and hearts when he climbs on its nose.
    const auto& H=Me.in->hond; const FVector Neus=kleinshow::Naar(H.Neus(Game.pet));
    if(H.snuffels!=S.Snuffels) { S.Snuffels=H.snuffels; Sounds.Play(KlankOf(TEXT("klein_hond"),N::dino_snort),.35,0.,1.25); for(int i=0;i<6;i++) Effects.Emit(Neus,(FVector(P.x,P.y,P.z+.05)-Neus)*.8+FVector(Effects.Random.FRandRange(-.1f,.1f),Effects.Random.FRandRange(-.1f,.1f),.06),FLinearColor(1.f,1.f,1.f,.25f),EIslandMask::Smoke,1.1,.05,.10,0.); }
    if(int(Zit.op)!=S.Op1) { S.Op1=int(Zit.op); if(Zit.op==klein::Zit1::Hond) { Sounds.Play(N::kids_yay,.35,0.,1.25); Toon(EToon::Hartjes,Neus+FVector(0.,0.,.12),.16); } }
}

// ---- He himself, on every size. All lengths below are centimetres of his own.
bool AIslandPilot::SeatAtKlein(double Dt)
{
    using namespace IslandHero;
    const auto& Me=Game.klein; if(!Me.on || !Me.in) return false;
    auto& C=Cast2; auto& S=KleinShow1(); const Pose& P=Game.Player(); const auto& L=Me.in->lijf; const auto& W=Me.in->wissel; const double Big=KleinTall();
    C.Time+=Dt;
    EClip Nu=EClip::Idle; double Frame=C.Time*30.,Fade=.2,Rise=0.,Lean=0.,About=0.,Spin=0.,Speed=-1.;
    if(W.bezig) {
        const double U=W.t/W.duur; const bool Hik=W.knip && U<.62;
        if(Hik) { Nu=EClip::Land; Frame=(.12+.22*FMath::Abs(FMath::Sin(U*18.)))*Clips[int(Nu)].Frames; }
        else if(W.naar==1.) { Nu=EClip::Air; Spin=360.*FMath::SmoothStep(0.,1.,FMath::Min(1.,U*1.25)); if(U>.8) Nu=EClip::Cheer; }
        else { Nu=U<.12?EClip::Wave:EClip::Cheer; Spin=W.naar<W.van?720.*FMath::SmoothStep(0.,1.,U):0.; }
        Fade=.18;
    } else switch(L.doet) {
        case klein::Doet::Klimt:
            // Up a wall: the front crawl, stood on end, reaches from hold to hold.
            Nu=EClip::Crawl; S.Klim+=Dt*klein::Tempo(Me.size)*L.v; Frame=S.Klim/1.02*Clips[int(Nu)].Frames; Lean=84.; About=BodyMiddle; Rise=100.-WaterLine-6.; Fade=.16; break;
        case klein::Doet::Zweeft: Nu=EClip::Chute; Fade=.2; break;
        case klein::Doet::Drijft: Nu=L.v>.5?EClip::Crawl:EClip::Tread; S.Zwem+=Dt*30.*FMath::Clamp(L.v*.6,.6,1.8); if(L.v>.5) { Frame=S.Zwem; About=BodyMiddle; } Rise=.72*klein::Hoog*100.-WaterLine; Fade=.3; break;
        default:
            if(!L.grond && L.lucht>.05) { Nu=L.vz>1. && L.lucht<.16?EClip::Jump:EClip::Air; if(Nu==EClip::Jump) Frame=JumpOff+L.lucht*20.; }
            else if(L.last>0. && L.v<1.6) { Nu=EClip::Land; Frame=(1.-FMath::Clamp(L.last/.28,0.,1.))*Clips[int(Nu)].Frames; Fade=.16; }
            else if(L.v>.12) { Nu=L.v<2.1?EClip::Walk:L.v<4.2?EClip::Run:EClip::Sprint; Speed=L.v; }
            break;
    }
    // A giant with a car in his hands, or sitting down with his feet in the lake, or clapping.
    if(!W.bezig && Me.size>2. && L.doet==klein::Doet::Loopt && L.grond) {
        const auto& R=Me.in->reus;
        if(R.zakt>0.) { Nu=EClip::Ride; Frame=C.Time*30.; Rise=-SeatHeight; Fade=.35; Speed=-1.; if(R.klap<.9) { Nu=EClip::Clap; } }
        else if(R.klap<.9 && Speed<=0.) { Nu=EClip::Clap; Frame=R.klap*30.; Fade=.12; }
    }
    // In his racing car, or with both hands on a thread: he goes the way that goes.
    if(!W.bezig && L.doet==klein::Doet::Zit && Me.in->zit.op!=klein::Zit1::Niets) {
        // On something alive: astride, on its place as it is drawn at this very moment.
        const auto& Z=Me.in->zit; klein::P3 Plek=Z.at; if(Z.op==klein::Zit1::Hond) { const auto Neus=Me.in->hond.Neus(Game.pet); const double Yaw=Game.pet.yaw; Plek={Neus.x-.035*FMath::Cos(Yaw),Neus.y-.035*FMath::Sin(Yaw),Neus.z+.055}; }
        // On somebody's hand: on the palm as it is drawn, that goes up and down with every step.
        if(FVector Palm; Z.op==klein::Zit1::Hand && MateGrip(Z.nr,Palm)) { const auto& Bij=Me.in->samen; const FVector H=kleinshow::Naar(Bij.al[size_t(FMath::Clamp(Z.nr,0,7))].hand)*100.; if(const double Reuze=Game.klein.Van(Z.nr); FVector::Dist(Palm,H)<FMath::Max(40.,24.*Reuze)) { const FVector Er=(Palm-H)*.01*FMath::SmoothStep(0.,1.,Bij.til); Plek={Plek.x+Er.X,Plek.y+Er.Y,Plek.z+Er.Z}; } }
        const FQuat Q=kleinshow::Stand1(Z.ahead,Z.up)*FQuat(FVector::ForwardVector,.05*FMath::Sin(C.Time*5.)*FMath::Min(1.,Z.v))*FQuat(FVector::RightVector,.04*FMath::Sin(C.Time*9.)*FMath::Min(1.,Z.v)); Nu=Z.staat?EClip::Idle:EClip::Ride;
        FTransform Hier=FTransform(FRotator(0.,-90.,0.))*FTransform(Q,kleinshow::Naar(Plek)*100.-Q.GetUpVector()*(Z.staat?0.:SeatHeight*Big)); Hier.SetScale3D(FVector(Big)); if(C.bAway || !C.Hero.bSeen) { Fade=0.; C.bAway=false; }
        S.Pose=S.Lean=0.; Perform(C.Hero,&Clips[int(Nu)],Frame,Dt,Fade); Enliven(C.Hero,int(Nu),Frame,-1.,Dt,Fade,Hier,false); Stand(C.Hero,Hier,true); return true;
    }
    if(!W.bezig && (L.doet==klein::Doet::Rijdt || L.doet==klein::Doet::Glijdt)) {
        const auto& R=Me.in->rit; const bool Rijdt=L.doet==klein::Doet::Rijdt; const auto& A=R.autos[0]; const bool Juicht=Rijdt && R.race.stand==klein::Race1::Feest && FMath::Fmod(R.race.t,2.4)<1.5 && FMath::Abs(A.v)<2.2;
        Nu=Rijdt?EClip::Drive:R.lijn>=0 && klein::Lijnen()[size_t(R.lijn)].soort==klein::Lijn1::Spaghetti?EClip::Ride:EClip::Chute; (void)Juicht;
        const FQuat Q=Rijdt?kleinshow::Stand1(A.ahead,A.up)*FQuat(FVector::ForwardVector,A.stuur*A.v*.05):FQuat(FRotator(0.,FMath::RadiansToDegrees(P.yaw),0.))*FQuat(FVector::ForwardVector,.10*FMath::Sin(C.Time*4.));
        const FVector Zit=FVector(P.x,P.y,P.z)*100.-(Nu==EClip::Chute?FVector::ZeroVector:Q.GetUpVector()*(SeatHeight*Big));
        FTransform Hier=FTransform(FRotator(0.,-90.,0.))*FTransform(Q,Zit); Hier.SetScale3D(FVector(Big)); if(C.bAway || !C.Hero.bSeen) { Fade=0.; C.bAway=false; }
        S.Pose=S.Lean=0.; Perform(C.Hero,&Clips[int(Nu)],Frame,Dt,Fade); Enliven(C.Hero,int(Nu),Frame,-1.,Dt,Fade,Hier,false); Stand(C.Hero,Hier,true); return true;
    }
    const FClip* Now=&Clips[int(Nu)]; const bool Goes=Speed>0.; if(Goes) Frame=FMath::Frac(Game.motion.stride);
    if(C.bAway || !C.Hero.bSeen) { Fade=0.; C.bAway=false; }
    // Higher, lower and over: softly.
    const double K=Dt<=0.?1.:1.-FMath::Exp(-Dt*14.); S.Pose+=(Rise-S.Pose)*K; S.Lean+=(Lean-S.Lean)*K;
    const FVector Middle(0.,0.,About*Big); const FRotator Turn(S.Lean,FMath::RadiansToDegrees(P.yaw)+Spin,0.);
    const FVector At=FVector(P.x,P.y,P.z)*100.+FVector(0.,0.,S.Pose*Big)+Middle-Turn.RotateVector(Middle);
    FTransform Place=FTransform(FRotator(0.,-90.,0.))*FTransform(Turn,At); Place.SetScale3D(FVector(Big));
    if(W.bezig && !W.knip) { const double Q=.10*FMath::Sin(W.t*21.)*FMath::Exp(-1.2*FMath::Frac(W.t/.6)); Place.SetScale3D(FVector(Big*(1.-.5*Q),Big*(1.-.5*Q),Big*(1.+Q))); }       // he squashes and stretches with every gulp
    Perform(C.Hero,Now,Goes?Frame*Now->Frames:Frame,Dt,Fade);
    const bool Away=S.View.soort==0 && S.View.arm<.35*Big && S.bRiding && !bPhoto;                          // the lens is right behind his head: then he is not in the way
    Enliven(C.Hero,int(Nu),Frame,Goes?Speed*Big:Nu==EClip::Idle?0.:-1.,Dt,Fade,Place,false);
    Stand(C.Hero,Place,!Away);
    return true;
}

// ---- For the films: klein 1 (a mouse), 2 (a giant), 0 (himself); kleinbaan <metres> <speed>: in his car on the course there, the others with him; kleinauto <n>: into car n where it stands.
bool AIslandPilot::KleinFilm(const FString& Word,double Value,double Second)
{
    if(!Word.StartsWith(TEXT("klein"))) return false;
    if(Word==TEXT("klein")) { Game.klein.Drink(Game,Value<.5?klein::Fles::Gewoon:Value<1.5?klein::Fles::Klein:klein::Fles::Groot); return true; }
    if(Word==TEXT("kleinmaat")) { Game.klein.Drink(Game,Value<1.?klein::Fles::Klein:klein::Fles::Groot); if(Game.klein.in) for(int i=0;i<700 && Game.klein.in->wissel.bezig;i++) Game.klein.Step(Game,Control{},1./120.); if(KleinShow) KleinShow->Op=1.; return true; }      // at once
    if(Word==TEXT("kleinpak") && Game.klein.size>2. && Game.crash.roads) {     // the giant behind the nearest car, and up it goes
        Pose& P=Game.fleet[Foot]; const Pose* Best=nullptr; double Near=700.; for(const auto& One:Game.crash.roads->Cars()) if(!One.loose && One.p.z>.5 && FMath::Abs(One.p.z-Surface(One.p.x,One.p.y))<.6) if(const double D=FMath::Sqrt(FMath::Square(One.p.x-P.x)+FMath::Square(One.p.y-P.y));D<Near) { Near=D; Best=&One.p; }
        if(Best) { P.x=Best->x-7.*FMath::Cos(P.yaw); P.y=Best->y-7.*FMath::Sin(P.yaw); P.z=Surface(P.x,P.y); Game.klein.in->reus.Use(Game); }
        CameraWait=1.35; return true;
    }
    if(!Game.klein.Muisje() || !Game.klein.in) return true;
    auto& R=Game.klein.in->rit; if(R.vers) R.Zet(Game);
    if(Word==TEXT("kleinauto")) R.Instap(Game,FMath::Clamp(int(Value),0,klein::Autos-1));
    if(Word==TEXT("kleinbaan")) {
        if(R.in<0) R.Instap(Game,0); R.race=klein::Race1{}; R.race.stand=klein::Race1::Loopt1; R.race.t=5.;
        for(int i=0;i<klein::Autos;i++) { auto& A=R.autos[size_t(i)]; A.los=false; A.s=Value+(i==0?0.:i==1?.55:i==2?-.05:1.1); A.w=i==0?-.05:i==1?.06:i==2?.08:-.04; A.e=A.hop=A.hv=0.; A.v=Second; }
    }
    if(Word==TEXT("kleinklaar")) {                           // in his car just before the start, no race yet: for the two of them (IslandKleinTwee.inl)
        R.Instap(Game,FMath::Clamp(int(Value),0,klein::Autos-1)); R.race=klein::Race1{}; auto& A=R.autos[0]; double Start=0.; while(Start<klein::Huisbaan().Long() && !(klein::Huisbaan().On(Start).soort&klein::Meet)) Start+=.05;
        A.los=false; A.s=Start-.45; A.w=0.; A.e=A.v=A.hop=A.hv=0.;
    }
    if(Word==TEXT("kleineraf")) { if(R.in==0) R.Uitstap(Game); Game.klein.in->zit=klein::Zit1{}; }
    if(Word==TEXT("kleinbeest")) { auto& W=*Game.klein.in; if(W.beesten.vers) W.beesten.Zet(Game); W.zit=klein::Zit1{}; W.zit.op=klein::Zit1::Beest; W.zit.nr=FMath::Clamp(int(Value),0,int(W.beesten.all.size())-1); const auto Q=W.beesten.Rug(W.zit.nr); Pose& P=Game.fleet[Foot]; P.x=Q.x; P.y=Q.y; P.z=Q.z; }
    if(Word==TEXT("kleintrein")) { auto& W=*Game.klein.in; W.zit=klein::Zit1{}; W.zit.op=klein::Zit1::Trein; W.huis.trein=Value; W.huis.pas=Second; }
    if(Word==TEXT("kleinboot")) { auto& W=*Game.klein.in; if(W.huis.vers) W.huis.Step(Game,Control{},R,W.zit,1./120.); W.zit=klein::Zit1{}; W.zit.op=klein::Zit1::Boot; W.zit.nr=FMath::Clamp(int(Value),0,1); W.huis.boten[size_t(W.zit.nr)].v=Second; }
    if(Word==TEXT("kleinslak")) { auto& W=*Game.klein.in; W.zit=klein::Zit1{}; W.zit.op=klein::Zit1::Slak; W.tuin.slak=Value; W.tuin.vaart=Second; double Yaw; const auto Q=W.tuin.Bank(Yaw); Pose& P=Game.fleet[Foot]; P.x=Q.x; P.y=Q.y; P.z=Q.z; }
    if(Word==TEXT("kleinpluis")) { auto& W=*Game.klein.in; const auto Q=klein::Pluizen()[size_t(FMath::Clamp(int(Value),0,11))]; Pose& P=Game.fleet[Foot]; P.x=Q.x+.03; P.y=Q.y; P.z=Q.z; W.tuin.Use(Game,W.lijf,W.zit); }
    if(Word==TEXT("kleinhond")) { auto& W=*Game.klein.in; W.zit=klein::Zit1{}; W.zit.op=klein::Zit1::Hond; }
    if(Word==TEXT("kleinlijn")) { R.lijn=FMath::Clamp(int(Value),0,int(klein::Lijnen().size())-1); R.ls=0.; R.lv=Second; Game.klein.in->lijf.doet=klein::Doet::Glijdt; }
    CameraWait=1.35; return true;
}

// ---- The lens. It flows in from where the last picture stood.
void AIslandPilot::KleinCamera(double Dt,const FTransform& Before,double Angle)
{
    auto& S=KleinShow1(); const Pose& P=Game.Player(); const bool Fresh=!S.bRiding;
    if(Fresh) { S.bRiding=true; S.In=0.; S.From=Before.GetLocation()-FVector(P.x,P.y,P.z)*100.; S.FromTurn=Before.GetRotation(); S.FromFov=Angle; S.HandX=Chase.handX; S.HandY=Chase.handY; }
    S.View.Step(Game,Chase.handX-S.HandX,Chase.handY-S.HandY,Dt,Fresh,ViewYaw);
    // Into the car, out of it, onto a thread: the picture flows on from where it stands.
    if(!Fresh && (S.View.soort==0)!=(S.Soort==0)) { S.In=0.; S.From=Before.GetLocation()-FVector(P.x,P.y,P.z)*100.; S.FromTurn=Before.GetRotation(); S.FromFov=Angle; }
    S.Soort=S.View.soort;
    S.HandX=Chase.handX; S.HandY=Chase.handY; S.In=FMath::Min(1.,S.In+Dt/.9);
    const double K=S.In*S.In*S.In*(S.In*(S.In*6.-15.)+10.); const FVector Voet=FVector(P.x,P.y,P.z)*100.;
    const FQuat Turn=kleinshow::Stand1(S.View.kijk,S.View.boven);
    // On the way in the place of the lens beside him is mixed, not the place in the world: he may have been put outside meanwhile.
    Camera->SetWorldLocationAndRotation(Voet+FMath::Lerp(S.From,FVector(S.View.x,S.View.y,S.View.z)*100.-Voet,K),FQuat::Slerp(S.FromTurn,Turn,K));
    Camera->SetFieldOfView(float(FMath::Lerp(S.FromFov,S.View.fov,K)));
    Camera->PostProcessSettings.MotionBlurAmount=.06f;
    ViewYaw=S.View.yaw; ViewPitch=FMath::Clamp(S.View.pitch,-.5,.2);
    ViewClip=S.View.clip; ClipEye=Camera->GetComponentLocation();
}
