// The lawn before his house as a jungle, drawn and heard: the village of toadstools, dandelions, dew, the snail, a row of ants. Game.klein.in->tuin moves it (IslandKleinTuin.cpp).
#include "IslandGame.h"
#include "IslandKleinShow.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"

using namespace island;

void AIslandPilot::KleinTuin(double Dt)
{
    using K=FKleinShow; using N=ESound; auto& S=KleinShow1(); const auto& Me=Game.klein; if(!Me.in || bGarage || bDress) return;
    const Pose& P=Game.Player(); const FVector Hij(P.x,P.y,P.z); const auto Naar=[](const klein::P3& A) { return FVector(A.x,A.y,A.z); }; const FVector Dorp=Naar(klein::Dorpje()),Eye=Camera->GetComponentLocation()*.01;
    if(S.Op<=0. || FVector::DistSquared(Dorp,Eye)>45.*45.) { S.Tuin=0.; return; }
    const auto& T1=Me.in->tuin; const auto& Zit=Me.in->zit; const double T=Game.time; auto& Luck=Effects.Random;
    S.Tuin=FMath::Min(1.,S.Tuin+Dt/2.4); const auto Groeit=[&](double Na) { const double U=FMath::Clamp((FMath::Min(S.Tuin,S.Op)-Na)/.45,0.,1.); return U<=0.?.001:U>=1.?1.:1.-FMath::Exp(-5.*U)*FMath::Cos(10.*U)*(1.-U); };
    // ---- They shoot up out of the ground, one after the other; a cap that has just thrown him up still sways.
    const auto& Kappen=klein::Paddos(); int Rood=0,Geel=0;
    for(size_t i=0;i<Kappen.size();i++) {
        const auto& C=Kappen[i]; int& At=C.soort?Geel:Rood; if(At>=(C.soort?12:14)) continue;
        const double G=Groeit(.02*i),V=i<T1.veer.size()?double(T1.veer[i]):0.,Deuk=V*FMath::Sin(V*26.)*.22,Wieg=.012*FMath::Sin(T*1.1+i*1.7);
        S.Rows[C.soort?K::PaddoGeel:K::Paddo].Now[At++]=FTransform(FQuat(FVector(FMath::Cos(i*2.1),FMath::Sin(i*2.1),0.),Wieg)*FQuat(FVector::UpVector,i*1.9),Naar(C.at)*100.,FVector(C.r*G*(1.-.4*Deuk),C.r*G*(1.-.4*Deuk),C.hoog*G*(1.+Deuk)));
    }
    S.Rows[K::Paddohuis].Now[0]=FTransform(FQuat::Identity,Dorp*100.,FVector(Groeit(0.)));
    if(Dt>0. && Luck.FRand()<Dt*5.) Effects.Emit(Dorp+FVector(-.12,.10,.67),FVector(.02,Luck.FRandRange(-.02f,.02f),.10),FLinearColor(1.f,1.f,1.f,.35f),EIslandMask::Smoke,2.2,.012,.028,0.);
    // Fireflies round the village, also by day: here it is always a little dark between the blades.
    if(Dt>0. && Luck.FRand()<Dt*7.) { const double A=Luck.FRand()*2.*PI,R=.4+1.8*Luck.FRand(); Effects.Emit(Dorp+FVector(R*FMath::Cos(A),R*FMath::Sin(A),.05+.35*Luck.FRand()),FVector(Luck.FRandRange(-.05f,.05f),Luck.FRandRange(-.05f,.05f),.03),FLinearColor(1.f,.95f,.45f,1.f),EIslandMask::Halo,2.4,.010,0.,0.); }
    // ---- Dandelions: the ball lets go, and there he hangs. Its fluff drifts after him.
    const auto& Pluizen=klein::Pluizen(); for(size_t i=0;i<Pluizen.size() && i<12;i++) {
        const double G=Groeit(.1+.03*i),Weg1=double(T1.pluis[i]),Zwaai=.05*FMath::Sin(T*1.3+i*1.1); const FQuat Q=FQuat(FVector(FMath::Cos(i*1.3),FMath::Sin(i*1.3),0.),Zwaai)*FQuat(FVector::UpVector,i*2.3); const FVector At=Naar(Pluizen[i])*100.;
        S.Rows[K::Pluis].Now[int(i)]=FTransform(Q,At,FVector(G)); const double Nieuw=Weg1>6.?0.:1.-Weg1/6.;
        if(Nieuw>.01) S.Rows[K::Pluisbol].Now[int(i)]=FTransform(Q*FQuat(FVector::UpVector,.2*T),At+Q.RotateVector(FVector(0.,0.,36.8*G)),FVector(FMath::Max(.001,G*Nieuw)));
    }
    if(T1.gevlogen!=S.Pluis1) { S.Pluis1=T1.gevlogen; Sounds.Play(KlankOf(TEXT("klein_pluis"),N::whoosh),.40,0.,1.35); Sounds.Play(N::magic_sparkle,.4,0.,1.1,.1); for(int i=0;i<34;i++) { const FVector Uit(Luck.FRandRange(-1.f,1.f),Luck.FRandRange(-1.f,1.f),Luck.FRandRange(-.4f,1.f)); Effects.Emit(Hij+FVector(0.,0.,.10)+Uit*.05,Uit*.18+FVector(0.,0.,.12),FLinearColor(1.f,1.f,.95f,.9f),EIslandMask::Glint,2.6,.013,0.,-.03); } }
    // ---- Drops of dew on their blades. Each is a note; a row is a scale.
    const auto& Dauw=klein::Dauw(); for(size_t i=0;i<Dauw.size() && i<40;i++) {
        const double G=Groeit(.2+.008*i),Weg1=double(T1.dauw[i]),Nieuw=Weg1>4.?0.:1.-Weg1/4.,Sinds=45.-Weg1,Veer=Weg1>0.?.45*FMath::Exp(-3.*Sinds)*FMath::Sin(Sinds*18.):.03*FMath::Sin(T*1.7+i); const FQuat Q=FQuat(FVector::UpVector,i*2.399)*FQuat(FVector::RightVector,Veer); const FVector At=Naar(Dauw[i])*100.;
        S.Rows[K::Halm].Now[int(i)]=FTransform(Q,At-FVector(0.,0.,1.9),FVector(1.,1.,G*FMath::Max(.3,(Dauw[i].z-Dorp.Z)/.082))); const double Tril=1.+.05*FMath::Sin(T*5.+i);
        if(Nieuw>.01) S.Rows[K::Dauw].Now[int(i)]=FTransform(FQuat::Identity,At+Q.RotateVector(FVector(0.,0.,.2)),FVector(G*Nieuw*Tril,G*Nieuw*Tril,G*Nieuw*(2.-Tril)));
        if(Nieuw>.9 && Dt>0. && Luck.FRand()<Dt*.35) Effects.Emit(At*.01+FVector(0.,0.,.012),FVector::ZeroVector,FLinearColor(1.f,1.f,1.f,1.f),EIslandMask::Glint,.5,.020,0.,0.);
    }
    if(T1.gebarsten!=S.Druppels) {
        S.Druppels=T1.gebarsten; const int I=FMath::Max(0,T1.laatst); static constexpr int Trap[8]={0,2,4,7,9,12,14,16}; Sounds.Play(KlankOf(TEXT("klein_dauw"),N::ding),.42,0.,FMath::Pow(2.,(Trap[I%8]-3)/12.)); Sounds.Play(N::splash_small,.10,0.,2.1);
        const FVector At=Naar(Dauw[size_t(FMath::Min(I,39))]); for(int i=0;i<16;i++) { const double A=i*.393+Luck.FRand(); Effects.Emit(At,FVector(.22*FMath::Cos(A),.22*FMath::Sin(A),.18+.22*Luck.FRand()),FLinearColor(.75f,.93f,1.f,.95f),EIslandMask::Drop,.55,.009,0.,1.2); }
    }
    if(T1.gesprongen!=S.Veert) { S.Veert=T1.gesprongen; Sounds.Play(N::boing,.42,0.,1.15+.25*Luck.FRand()); Toon(EToon::Stofring,Hij,.07); }
    // ---- He knocks: the lamps blink, somebody inside laughs, a heart comes out of the chimney.
    if(T1.geklopt!=S.Klopt) { S.Klopt=T1.geklopt; for(int i=0;i<3;i++) Sounds.Play(KlankOf(TEXT("klein_klop"),N::samen_tik),.4,0.,1.,.14*i); Sounds.Play(N::kids_yay,.30,0.,1.65,.75); Toon(EToon::Hartjes,Dorp+FVector(-.12,.10,.70),.14); }
    // ---- The bus: it stretches and shrinks as it creeps, and leaves a thread of light behind it.
    {
        double Yaw; const auto Q=T1.Rups(T1.slak,Yaw); const double Golf=.045*FMath::Sin(T1.kroop*42.)*FMath::Min(1.,T1.vaart*6.); S.Rows[K::Slak].Now[0]=FTransform(FQuat(FVector::UpVector,Yaw)*FQuat(FVector::ForwardVector,.03*FMath::Sin(T1.kroop*21.)),Naar(Q)*100.,FVector((1.+Golf)*Groeit(.1),(1.-.5*Golf)*Groeit(.1),(1.-.5*Golf)*Groeit(.1)));
        if(Dt>0. && Luck.FRand()<Dt*T1.vaart*45.) Effects.Emit(Naar(Q)+FVector(-.15*FMath::Cos(Yaw)+Luck.FRandRange(-.02f,.02f),-.15*FMath::Sin(Yaw)+Luck.FRandRange(-.02f,.02f),.008),FVector::ZeroVector,FLinearColor(.85f,.97f,1.f,.8f),EIslandMask::Glint,3.2,.012,0.,0.);
        if(Zit.op==klein::Zit1::Slak && T1.vaart>.02) Sounds.Hold(KlankOf(TEXT("klein_slak"),N::slide_water),.045,.55+.3*T1.vaart);
    }
    // ---- Piep, the mouse with the red scarf. Her body goes up about her hips when she stands; a paw waves; a turn of joy.
    if(const auto& M=T1.piep; M.Hier()) {
        const double In=M.doet==klein::Piep1::Komt?FMath::Clamp(M.t/.35,0.,1.):M.doet==klein::Piep1::Thuis?FMath::Clamp((FVector::Dist2D(Naar(M.at),Dorp+FVector(.24,0.,0.))-.03)/.10,.001,1.):1.,Op=FMath::SmoothStep(0.,1.,M.staat),Rent=FMath::Clamp(M.v/.5,0.,1.)*(M.lucht?0.:1.);
        const double Fase=M.poot*2.*PI/.066,Hup=.0045*Rent*FMath::Abs(FMath::Sin(Fase*.5)),Rek=M.lucht?FMath::Clamp(M.vz*.35,-.16,.20):.05*Rent*FMath::Sin(Fase),Adem=.018*FMath::Sin(T*5.2),Pirouet=M.draai>0.?2.*PI*FMath::SmoothStep(0.,1.,1.-M.draai):0.;
        const FQuat Weg1=FQuat(FVector::UpVector,M.yaw+Pirouet),Romp=Weg1*FQuat(FVector::RightVector,-(1.02*Op+(M.lucht?FMath::Clamp(M.vz*.7,-.5,.6):.07*Rent*FMath::Cos(Fase))))*FQuat(FVector::ForwardVector,.05*Op*FMath::Sin(T*2.1)); const FVector Voet=Naar(M.at)+FVector(0.,0.,Hup),Heup=Voet+Weg1.RotateVector(FVector(-.018+.014*Op,0.,.016));
        const FVector Maat=FVector(1.+Rek,1.-.5*Rek+Adem,1.-.5*Rek+Adem)*In;
        const auto Op1=[&](const FVector& Lokaal) { return Heup+Romp.RotateVector((Lokaal-FVector(-.018,0.,.016))*Maat); };
        S.Rows[K::Muisje].Now[0]=FTransform(Romp,Op1(FVector::ZeroVector)*100.,Maat); int Np=0;
        for(const int Kant:{-1,1}) {
            const double Loopt=(1.-Op)*Rent*.85*FMath::Sin(Fase+(Kant>0?0.:.9)),Zweef=M.lucht?.7:0.;
            // behind: they stay under her; before: they hang from her chest, and one waves
            S.Rows[K::MuisPoot].Now[Np++]=FTransform(Weg1*FQuat(FVector::RightVector,Loopt+Zweef),(Heup+Weg1.RotateVector(FVector(0.,Kant*.0110,-.003))*In)*100.,FVector(In));
            const double Wuif=Kant>0?M.zwaai:0.; S.Rows[K::MuisPoot].Now[Np++]=FTransform(Romp*FQuat(FVector::ForwardVector,-Kant*(.25*Op+Wuif*(1.5+.55*FMath::Sin(T*13.))))*FQuat(FVector::RightVector,-FMath::Sin(Fase+PI+(Kant>0?0.:.9))*(1.-Op)*Rent*.85-Zweef+.55*Op),Op1(FVector(.0120,Kant*.0110,.0150))*100.,FVector(In*(1.-.15*Op)));
        }
        const auto Piept=[&](float Hoog1,double Na) { Sounds.Play(KlankOf(TEXT("klein_piep"),N::dino_chirp),.24,0.,Hoog1*(.94+.12*Luck.FRand()),Na); };
        if(M.piept!=S.Piept) { S.Piept=M.piept; Piept(2.2f,0.); Piept(2.6f,.16); if(M.doet==klein::Piep1::Komt) Toon(EToon::Hartjes,Voet+FVector(0.,0.,.09),.09); }
        if(M.danst!=S.Danst) { S.Danst=M.danst; Piept(2.7f,.1); Toon(EToon::Glitter,Voet+FVector(0.,0.,.10),.08); }
        if(M.springt!=S.Springt) { S.Springt=M.springt; Sounds.Play(N::boing,.18,0.,1.9); }
        // Where she points: a ring of light round it, so that he sees it from far.
        if(M.gids>0. && Dt>0. && Luck.FRand()<Dt*16.) { const double A=Luck.FRand()*2.*PI; Effects.Emit(Naar(M.daar)+FVector(.07*FMath::Cos(A),.07*FMath::Sin(A),.02),FVector(0.,0.,.22),FLinearColor(1.f,.92f,.45f,1.f),EIslandMask::Glint,1.1,.020,0.,0.); }
    }
    // ---- Ants, one behind the other, from the village to the edge of the lawn, each with a crumb.
    for(int i=0;i<36;i++) {
        const double U=FMath::Fmod(T*.012+i/36.,1.),X=.35+4.9*U,Y=-.16-.55*U+.22*FMath::Sin(X*2.1),Dx=1.,Dy=-.55/4.9+.22*2.1*FMath::Cos(X*2.1),In=FMath::Min(1.,FMath::Min(U,1.-U)*25.); if(FMath::Square(Dorp.X+X-Eye.X)+FMath::Square(Dorp.Y+Y-Eye.Y)>36.) continue;
        S.Rows[K::Mier].Now[i]=FTransform(FQuat(FVector::UpVector,FMath::Atan2(Dy,Dx)+.10*FMath::Sin(T*17.+i))*FQuat(FVector::ForwardVector,.10*FMath::Sin(T*21.+i*2.)),(Dorp+FVector(X,Y,.001))*100.,FVector(FMath::Max(.001,In*Groeit(.3))));
    }
}
