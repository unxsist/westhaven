// The three suits, drawn and heard: what comes out of his hands, what hangs between them, and the wind he makes. Game.heldpak moves him (IslandHeld.h); this only looks at it.
#include "IslandGame.h"
#include "IslandHeldKern.h"
#include "IslandHeldShow.h"
#include "IslandHero.inl"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

using namespace island;
using held::Pak; using held::Doet;

namespace heldshow
{
struct FSoort { const TCHAR* Mesh; int Count; float Cull; bool bShadow; };
constexpr FSoort Soorten[]={{TEXT("Draad"),120,40000.f,true},{TEXT("Knoop"),4,20000.f,false},{TEXT("Klauw"),1,20000.f,true},{TEXT("Zeil"),1,60000.f,true},{TEXT("Net"),1,20000.f,true},{TEXT("Mat"),14,40000.f,true},{TEXT("Blad"),6,20000.f,true}};
static_assert(UE_ARRAY_COUNT(Soorten)==FHeldShow::SoortCount);
const FTransform Ver_(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector Mtr(const held::V& A) { return FVector(A.x,A.y,A.z); }
}

bool AIslandPilot::DressHeld(FHeldShow& S)
{
    using namespace heldshow; if(S.bTried) return S.Rows[FHeldShow::Draad].Body!=nullptr;
    S.bTried=true;
    for(int k=0;k<FHeldShow::SoortCount;k++) {
        const auto& Wat=Soorten[k]; auto& Row=S.Rows[k]; Row.Body=CastMesh(*FString::Printf(TEXT("/Game/Island/Held/SM_Held%s.SM_Held%s"),Wat.Mesh,Wat.Mesh),Wat.Count,Wat.Cull);
        if(!Row.Body) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH Held/%s"),Wat.Mesh); continue; }
        Row.Body->SetCastShadow(Wat.bShadow); Row.Now.Init(Ver_,Wat.Count); Row.Was=Row.Now; Row.Verf.Init(FLinearColor::White,Wat.Count); Row.VerfWas.Init(FLinearColor(-1.f,0.f,0.f),Wat.Count);
    }
    return S.Rows[FHeldShow::Draad].Body!=nullptr;
}

// He himself, as the suit has him in this picture.
FHeldWie AIslandPilot::HeldIk() const
{
    using namespace heldshow; FHeldWie W; const auto* K=Game.heldpak.operator->(); const Pose& P=Game.Player(); W.Mark=HeldWorn&15; W.Pak=int(Game.heldpak.pak); W.Set=HeldWorn?HeldWorn>>4&15:W.Pak?HeldKeus.Kleur[W.Pak-1]:0;
    W.bSpiegel=bDress; W.bZit=Game.active!=Foot && !bDress; W.bBusy=Game.heldpak.Busy(); W.bDoet=W.bBusy || FMath::Abs(P.speed)>4.2 || Game.airborne; W.Lijf=Cast2.Hero.Body; W.Was=Cast2.Hero.Was; W.At=FVector(P.x,P.y,P.z); W.H.koers=P.yaw;
    if(K) { W.Aan=K->aan; W.H=K->Staat(Game); W.V=Mtr(K->v); if(W.bBusy) W.At=Mtr(K->at); W.bNet=K->net.vliegt; W.Net=Mtr(K->net.at); W.NetT=K->net.t; }
    return W;
}

void AIslandPilot::AnimateHeld(double Dt)
{
    const auto* Kern=Game.heldpak.operator->(); const Pak P=Game.heldpak.pak; if(!HeldShow && ((HeldWorn&15) || Kern)) HeldShow=MakeShared<FHeldShow>();
    if(HeldShow) {
        // What he wears of it, and the cupboard they come from (IslandHeldKleed.cpp); and what comes out of his hands.
        auto& S=*HeldShow; const FHeldWie W=HeldIk(); HeldStukken(W,S,Dt); const bool Shown=Kern && !bGarage && !bDress && (P!=Pak::Geen || !Kern->zeilen.empty() || Kern->net.vliegt || S.UitAge<1.);
        if(Shown || S.bShown) HeldTeken(W,S,Dt,Shown); else if(Kern) S.Heard=Kern->events;
    }
    HeldPoppen(); HeldAnderen(Dt);
}

void AIslandPilot::HeldTeken(const FHeldWie& Hij,FHeldShow& S,double Dt,bool Shown)
{
    using K=FHeldShow; using namespace heldshow; if(!DressHeld(S)) return;
    const bool New=Shown!=S.bShown; S.bShown=Shown; if(Dt<=0. && !New) return;
    for(auto& R:S.Rows) { for(auto& One:R.Now) One=Ver_; R.Vol=0; }
    const auto Zet=[&](int Kind,const FTransform& At,const FLinearColor& Verf) { auto& R=S.Rows[Kind]; if(R.Now.IsValidIndex(R.Vol)) { R.Now[R.Vol]=At; R.Verf[R.Vol]=Verf; } ++R.Vol; };
    // A line through these points (metres), so many centimetres thick.
    const FVector Oog=Camera->GetComponentLocation()*.01;
    const auto Lijn=[&](const FVector* A,int N,double Dik,const FLinearColor& Verf) { for(int i=0;i+1<N;i++) { const FVector D=A[i+1]-A[i]; const double L=D.Size(); if(L<.004) continue; // Close to the lens it is thin, and against the lens it is not there: else a thread that he let go lies as a beam over the whole picture.
        const double Ver=(FMath::ClosestPointOnSegment(Oog,A[i],A[i+1])-Oog).Size(),Dun=Dik*FMath::SmoothStep(.7,2.6,Ver); if(Dun<.02*Dik) continue;
        Zet(K::Draad,FTransform(FQuat::FindBetweenNormals(FVector::UpVector,D/L),A[i]*100.,FVector(Dun,Dun,L*1.01)),Verf); } };
    if(Shown) {
        const held::Houding& H=Hij.H; const FVector At=Hij.At,V=Hij.V; const FLinearColor Lint=HeldVerf(FMath::Max(1,Hij.Pak?Hij.Pak:S.Uit),S.Set,3); FVector Fist[2]; const bool bFists=HeldFists(Fist,Hij.Wie); if(!bFists) { Fist[0]=Fist[1]=(At+FVector(0.,0.,1.25))*100.; } for(FVector& F:Fist) F*=.01;
        const bool bDraagt=Hij.bBusy,bLijn=(bDraagt && (H.draad || H.touw)) || H.helpt; const int Side=HeldSide(Hij.Wie); S.Gooi+=Dt; S.Tril+=Dt; S.Haalt+=Dt;
        const FVector Hand=Fist[Side];
        if(S.bHad && (!bLijn || S.Turns!=H.beurt)) {
            // He let it go. A thread stays hanging and falls; the hook of the owl comes back to him.
            if(S.bRope) S.Haalt=0.; else { auto& L=S.Los[S.Beurt++%3]; L.Age=0.; L.Verf=Lint; L.Long=FVector::Dist(S.Haak,S.Hand)*1.02/(K::Punten-1); for(int i=0;i<K::Punten;i++) { const double W=double(i)/(K::Punten-1); L.P[i]=FMath::Lerp(S.Haak,S.Hand,W); L.V[i]=V*(.55*W*W); } }
            S.bHad=false;
        }
        if(bLijn) {
            const FVector Haak=At+Mtr(H.haak); if(!S.bHad) { S.bHad=true; S.bRope=H.touw; S.Gooi=0.; S.Strak=0.; S.Tril=9.; } S.Turns=H.beurt; S.Haak=Haak; S.Hand=Hand;
            const bool bTight=H.touw || H.strak || H.trekt>0.; if(bTight && S.Strak<.5) S.Tril=0.; S.Strak=FMath::Clamp(S.Strak+(bTight?Dt*9.:-Dt*3.),0.,1.);
            // It flies there in a wink; until it holds him it hangs in a bow, and when it comes tight it sings.
            const FVector D=Haak-Hand; const double Ver=FMath::Max(.2,D.Size()),Reis=FMath::Clamp(S.Gooi/(.05+Ver/230.),0.,1.),Hangt=.075*Ver*(1.-S.Strak)*Reis+.9*(1.-Reis),Golf=.10*FMath::Exp(-S.Tril*8.)*FMath::Sin(S.Tril*62.);
            const FVector Zij=FVector::CrossProduct(D,FVector::UpVector).GetSafeNormal(); constexpr int N=25; FVector Pt[N];
            for(int i=0;i<N;i++) { const double W=double(i)/(N-1); Pt[i]=Hand+D*(W*Reis)-FVector(0.,0.,Hangt*4.*W*(1.-W))+Zij*(Golf*FMath::Sin(PI*W)+(1.-Reis)*.25*FMath::Sin(W*21.+S.Gooi*60.)*W); }
            Lijn(Pt,N,H.touw?1.25:1.,Lint);
            const FVector Tip=Pt[N-1],Wijst=(Pt[N-1]-Pt[N-3]).GetSafeNormal(); const double Pop=Reis<1.?.6:1.+.5*FMath::Exp(-(S.Gooi)*9.);
            if(H.touw) Zet(K::Klauw,FTransform(FRotationMatrix::MakeFromX(Wijst).ToQuat(),Tip*100.),Lint); else Zet(K::Knoop,FTransform(FRotationMatrix::MakeFromX(Wijst).ToQuat(),Tip*100.,FVector(Pop)),Lint);
        }
        if(S.Haalt<.32) { const double W=FMath::SmoothStep(0.,1.,S.Haalt/.32); const FVector Tip=FMath::Lerp(S.Haak,Hand,W); constexpr int N=13; FVector Pt[N]; for(int i=0;i<N;i++) { const double Q=double(i)/(N-1); Pt[i]=FMath::Lerp(Hand,Tip,Q)-FVector(0.,0.,1.2*(1.-W)*W*4.*Q*(1.-Q)*2.); } Lijn(Pt,N,1.25,Lint); Zet(K::Klauw,FTransform(FRotationMatrix::MakeFromX((Tip-Hand).GetSafeNormal()).ToQuat(),Tip*100.),Lint); }
        // The threads he let go.
        for(auto& L:S.Los) if((L.Age+=Dt)<1.7) {
            const int Parts=FMath::Clamp(int(Dt*120.+.999),1,8); const double h=FMath::Min(Dt,.066)/Parts;
            for(int q=0;q<Parts;q++) { FVector Oud[K::Punten]; for(int i=0;i<K::Punten;i++) { Oud[i]=L.P[i]; if(i) { L.V[i].Z-=9.*h; L.V[i]*=1.-1.1*h; L.P[i]+=L.V[i]*h; } } for(int r=0;r<5;r++) for(int i=1;i<K::Punten;i++) { FVector D=L.P[i]-L.P[i-1]; const double X=D.Size(); if(X>L.Long && X>1.e-4) { D*=(X-L.Long)/X; if(i==1) L.P[i]-=D; else { L.P[i-1]+=D*.5; L.P[i]-=D*.5; } } } for(int i=1;i<K::Punten;i++) L.V[i]=(L.P[i]-Oud[i])/FMath::Max(1.e-5,h); }
            const double Dun=1.-FMath::SmoothStep(1.05,1.7,L.Age); Lijn(L.P,K::Punten,FMath::Max(.05,Dun),L.Verf); Zet(K::Knoop,FTransform(FRotationMatrix::MakeFromX((L.P[0]-L.P[1]).GetSafeNormal()).ToQuat(),L.P[0]*100.,FVector(FMath::Max(.05,Dun))),L.Verf);
        }
        // The sail between his hands: it opens with a clap, and leans into his bend.
        const bool bZeil=bDraagt && H.doet==int(Doet::Zeilt); S.Open=FMath::Clamp(S.Open+(bZeil?Dt/.24:-Dt/.14),0.,1.);
        if(S.Open>.01) {
            const double O=S.Open>=1.?1.:1.-FMath::Pow(1.-S.Open,3.)*FMath::Cos(S.Open*7.),Yaw=H.koers; const FVector Mid=(Fist[0]+Fist[1])*.5+FVector(0.,0.,.95); const double Leeft=.03*FMath::Sin(Game.time*11.)+.02*FMath::Sin(Game.time*17.3);
            const FQuat Q=FQuat(FVector::UpVector,Yaw)*FQuat(FVector::ForwardVector,H.bank*.55)*FQuat(FVector::RightVector,-.12+Leeft); const FTransform Doek(Q,Mid*100.,FVector(1.,FMath::Max(.03,O),FMath::Max(.15,O*(1.+Leeft)))); Zet(K::Zeil,Doek,Lint);
            for(int e=0;e<2;e++) for(double X:{.42,-.42}) { const FVector Pt[2]={Fist[e],Doek.TransformPosition(FVector(X,e?-1.12:1.12,-.05)*100.)*.01}; Lijn(Pt,2,.6,Lint); }
        }
        // His nets: a ball on its way, and what became of it.
        if(Hij.bNet) Zet(K::Net,FTransform(FRotator(Hij.NetT*900.,Hij.NetT*500.,0.),Hij.Net*100.),Lint);
        if(Hij.Wie<0 && Game.heldpak.operator->()) for(const auto& Z:Game.heldpak->zeilen) {      // also those of his friends, in their colours
            const FLinearColor Touw=HeldVerf(1,Z.kleur>=0?Z.kleur:HeldKeus.Kleur[0],3);
            const double In=FMath::Clamp(Z.oud/.22,0.,1.),Uit=1.-FMath::SmoothStep(238.5,240.,Z.oud),Groot=FMath::Max(.02,(In>=1.?1.:1.-FMath::Pow(1.-In,3.)*FMath::Cos(In*7.))*Uit),Veer=.30*FMath::Exp(-Z.veer*3.6)*FMath::Cos(Z.veer*17.); const FVector A=Mtr(Z.a),B=Mtr(Z.b);
            if(Z.rond) Zet(K::Mat,FTransform(FQuat::Identity,(A+FVector(0.,0.,.02))*100.,FVector(Z.half*Groot,Z.half*Groot,1.+Veer*3.)),Touw);
            else { const FVector D=B-A; const double L=FMath::Max(.5,D.Size()); Zet(K::Mat,FTransform(FRotationMatrix::MakeFromXZ(D/L,FVector::UpVector).ToQuat(),(A+B)*50.,FVector(L*.5*Groot,Z.half*Groot,1.+Veer*3.)),Touw); }
        }
        HeldVertoon(Hij,S,Dt,Zet,Lijn);                           // how it comes on
        if(Hij.Wie<0) HeldGeluid(Dt,Fist); else HeldHoort(Hij,S,Dt);
    }
    for(auto& R:S.Rows) if(R.Body) {
        for(int i=0;i<R.Now.Num();i++) { if(R.Was[i].GetLocation().Z<-80000. || FVector::DistSquared(R.Was[i].GetLocation(),R.Now[i].GetLocation())>FMath::Square(900.)) R.Was[i]=R.Now[i]; if(i<R.Vol && !R.Verf[i].Equals(R.VerfWas[i],.002f)) { R.VerfWas[i]=R.Verf[i]; R.Body->SetCustomDataValue(i,0,R.Verf[i].R,false); R.Body->SetCustomDataValue(i,1,R.Verf[i].G,false); R.Body->SetCustomDataValue(i,2,R.Verf[i].B,false); } }
        R.Body->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,false,false); R.Was=R.Now; const bool bSee=R.Vol>0; if(R.Body->IsVisible()!=bSee) R.Body->SetVisibility(bSee); if(bSee) R.Body->MarkRenderStateDirty();
    }
}

// What is heard of it, and the dust, drops and wind that go with it.
void AIslandPilot::HeldGeluid(double Dt,const FVector* Fist)
{
    using Zeg=held::Zeg; using N=ESound; using Mask=EIslandMask; auto& S=*HeldShow; const auto& T=*Game.heldpak.operator->(); auto& R=Effects.Random; const FVector Eye=Camera->GetComponentLocation()*.01,Side=Camera->GetRightVector();
    const auto Any=[&](double A,double Z) { return double(R.FRandRange(float(A),float(Z))); }; const auto Kans=[&](double PerSec) { return R.FRand()<Dt*PerSec; };
    const auto Klinkt=[&](N Which,const FVector& At,double Gain,double Reach,double Rate=1.,double Late=0.) { const FVector To=At-Eye; const double Q=Gain*FMath::Square(FMath::Clamp(1.06-To.Size()/Reach,0.,1.)); if(Q>.012) Sounds.Play(Which,Q,.6*FVector::DotProduct(To/FMath::Max(1.,To.Size()),Side),Rate,Late); };
    if(T.events-S.Heard>60 || T.events<S.Heard) S.Heard=FMath::Max(0,T.events-60);
    for(;S.Heard<T.events;++S.Heard) {
        const auto& E=T.ring[size_t(S.Heard%64)]; const FVector At(E.at.x,E.at.y,E.at.z),Hier(T.at.x,T.at.y,T.at.z+1.); const double Var=Any(.95,1.06);
        switch(E.what) {
        case Zeg::Aan: Klinkt(N::kleren,Hier,.6,40.); Klinkt(N::magic_sparkle,Hier,.4,60.,1.1,.2); Klinkt(N::level_up,Hier,.35,60.,1.1,1.1); break;
        case Zeg::Uit: Klinkt(N::kleren,Hier,.5,40.,.9); break;
        case Zeg::Sprong: Klinkt(N::whoosh,Hier,.30*E.size,50.,1.25*Var); break;
        case Zeg::Draad: Klinkt(N::spel_elastiek,Hier,.42,50.,1.35*Var); Klinkt(N::whoosh,Hier,.25,50.,1.9*Var); break;
        case Zeg::Los: Klinkt(N::spel_twang,Hier,.20,50.,1.2*Var); break;
        case Zeg::Veer: Klinkt(N::whoosh,Hier,.45*E.size,60.,.85*Var); break;
        case Zeg::Reus: Klinkt(N::trampoline,Hier,.5,70.,.8*Var); Klinkt(N::boost_whoosh,Hier,.35,70.,1.1); if(E.nr) MakeSplash(At,.8,FVector::ZeroVector); else Toon(EToon::Stofring,At,1.3); break;
        case Zeg::Muur: Klinkt(N::noord_steen_wiebel,Hier,.16,30.,1.5*Var); break;
        case Zeg::Over: case Zeg::Rand: Klinkt(N::zuid_blad,Hier,.22,30.,1.1*Var); break;
        case Zeg::Plof: Klinkt(N::landing_thud,Hier,.30*E.size,50.,1.15*Var); Toon(EToon::Stofring,At,.5+.5*E.size); break;
        case Zeg::Knie: Klinkt(N::landing_thud,Hier,.75,90.,.8); Klinkt(N::reus_stap,Hier,.25,90.,1.4); Toon(EToon::Stofring,At,2.2); Rumble=FMath::Max(Rumble,.18); break;
        case Zeg::Zit: Klinkt(N::blok_hout,Hier,.15,24.,1.5*Var); break;
        case Zeg::Hang: Klinkt(N::noord_steen_wiebel,Hier,.16,30.,1.3*Var); break;
        case Zeg::Net: Klinkt(N::spel_elastiek,Hier,.5,50.,.9*Var); Klinkt(N::whoosh,Hier,.4,50.,1.4*Var); break;
        case Zeg::Zeil: Klinkt(N::haven_net,At,.5,60.,1.2*Var); Klinkt(N::pop,At,.35,60.,.8); Toon(EToon::Glitter,At+FVector(0.,0.,.4),.8); break;
        case Zeg::Vang: Klinkt(N::trampoline,At,.6*E.size,70.,1.1*Var); break;
        case Zeg::Cape: Klinkt(N::wagen_zeil_wapper,Hier,.35,50.,1.2*Var); Klinkt(N::whoosh,Hier,.35,50.,.7*Var); break;
        case Zeg::Dicht: Klinkt(N::kleren,Hier,.3,30.,1.3*Var); break;
        case Zeg::Klap: Klinkt(N::dier_vleugelklap,Hier,.5,60.,.8*Var); break;
        case Zeg::Haak: Klinkt(N::haven_lier,Hier,.3,50.,1.6*Var); Klinkt(N::whoosh,Hier,.35,50.,1.6); break;
        case Zeg::Op: Klinkt(N::boost_whoosh,Hier,.5,90.,.9*Var); Toon(EToon::Stofring,FVector(At.X,At.Y,At.Z),1.4); break;
        case Zeg::Stil: Klinkt(N::hydrauliek,Hier,.2,40.,1.4*Var); break;
        case Zeg::Snel: Klinkt(N::boost_whoosh,Hier,.6,120.,1.1*Var); break;
        case Zeg::Stuk: Klinkt(N::metal_clank,Hier,.45,50.,1.2+.04*E.nr); Klinkt(N::blok_klik,Hier,.4,40.,.9+.03*E.nr); break;
        case Zeg::Stap: Klinkt(N::noord_steen_wiebel,Hier,.06,20.,1.8*Var); break;
        default: break;
        }
    }
    if(!Game.heldpak.Busy()) return;
    // The wind of his own speed; and the suit of iron that hums and blows.
    const FVector V(T.v.x,T.v.y,T.v.z); const double Hard=V.Size(),Wind=FMath::Clamp((Hard-7.)/30.,0.,1.); if(Wind>0.) Sounds.Hold(N::wind_fast,.05+.42*Wind,.8+.45*Wind);
    if(T.pak==Pak::IJzerpak && T.doet==Doet::Hangt) {
        const double Duwt=FMath::Clamp(.35+Hard/40.+FMath::Max(0.,V.Z)*.04,0.,1.3); Sounds.Hold(N::wagen_hover,.10+.16*Duwt,.8+.35*Duwt);
        const FVector Voor(FMath::Cos(T.koers),FMath::Sin(T.koers),0.),Zij(-Voor.Y,Voor.X,0.); for(double E:{1.,-1.}) if(Kans(46.)) { const FVector Uit=FVector(T.at.x,T.at.y,T.at.z)+FVector(0.,0.,1.05)-Voor*.26+Zij*E*.17; Effects.Emit(Uit,V*.55+FVector(Any(-.5,.5),Any(-.5,.5),-5.5-2.*Duwt)-Voor*Hard*.12,FLinearColor(.72f,.93f,1.f,.34f),Mask::Smoke,Any(.22,.42),.10,1.1,0.f); }
    }
    if(Hard>22. && (T.doet==Doet::Zweeft || T.doet==Doet::Hangt)) for(int e=0;e<2;e++) if(Kans(34.)) Effects.Emit(Fist[e],FVector::ZeroVector,FLinearColor(1.f,1.f,1.f,float(.10+.25*FMath::Clamp((Hard-22.)/25.,0.,1.))),Mask::Trail,.55,.06,.10,0.f);
}
