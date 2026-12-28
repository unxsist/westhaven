// The giant, drawn and heard: people with flags, trees that spring back, the car in his hand, the ship that is his bath toy. Game.klein moves it (IslandKleinReus.cpp).
#include "IslandGame.h"
#include "IslandKleinShow.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "IslandHero.inl"

using namespace island;

// Whoever would still stand under his feet, however quickly he came, stands beside them.
void AIslandPilot::KleinWijk(FTransform& Who)
{
    FVector At=Who.GetLocation()*.01; if(!Game.klein.Wijk(Game,At.X,At.Y,At.Z,.35,0.)) return;
    Who.SetLocation(At*100.);
}

// Does this one (-1: he himself) carry something on his open hand? Then his right arm holds it, whatever his legs do.
bool AIslandPilot::KleinHoudt(int Who) const
{
    if(!Game.klein.in) return false;
    const auto& W=*Game.klein.in; if(Who<0) return !Game.klein.Muisje() && !W.wissel.bezig && ((W.reus.wagen>=0 && W.reus.los<=0.) || W.samen.houdt>=0);
    if(Who>=8 || !W.samen.al[size_t(Who)].is || W.samen.al[size_t(Who)].maat<.5) return false;
    if(W.samen.bij==Who) return true;
    for(int i=0;i<8;i++) if(i!=Who && W.samen.al[size_t(i)].is && W.samen.al[size_t(i)].bij==Who) return true;
    return false;
}

// Whoever sits in my own hand is drawn in my hand, not where his message says he was a moment ago.
void AIslandPilot::KleinInHand(int Friend,FTransform& Place) const
{
    if(!Game.klein.in) return;
    // In his toy car, on a beetle, on the bus: just as he sits there over there, also upside down.
    if(const auto& V1=Game.klein.in->samen.al[size_t(Friend)]; V1.is && V1.wat && V1.maat<.5) {
        const FQuat Q=FRotationMatrix::MakeFromXZ(FVector(V1.ahead.x,V1.ahead.y,V1.ahead.z),FVector(V1.up.x,V1.up.y,V1.up.z)).ToQuat(); const FVector Maat=Place.GetScale3D(); klein::P3 Zit=V1.at; Game.klein.in->samen.Zetel(Game,Friend,Zit);
        Place=FTransform(FRotator(0.,-90.,0.))*FTransform(Q,FVector(Zit.x,Zit.y,Zit.z)*100.-(V1.wat==klein::OpLijn?FVector::ZeroVector:Q.GetUpVector()*(IslandHero::SeatHeight*Maat.X))); Place.SetScale3D(Maat);
    }
    if(Game.klein.in->samen.houdt!=Friend) return;
    const auto& V=Game.klein.in->samen.al[size_t(Friend)]; const auto H=Game.klein.in->reus.Hand(Game); const double K=FMath::SmoothStep(0.,1.,V.til);
    // As the hand is drawn, with every step he takes. He himself is drawn after his friends, so that hand is one picture old: what he went since then is added.
    static FVector Was=FVector::ZeroVector; static uint64 Toen=0; const FVector Hier=FVector(H.x,H.y,H.z)*100.; FVector Palm=Hier,Grip,Axis;
    if(HeroGrip(Grip,Axis)) { if(GFrameCounter==Toen+1) Grip+=Hier-Was; if(FVector::Dist(Grip,Palm)<FMath::Max(40.,24.*HeroTall)) Palm=Grip; }
    Was=Hier; Toen=GFrameCounter;
    Place.SetLocation(FMath::Lerp(Place.GetLocation(),Palm,K));
}

// The ship at her berth, pushed: everything that sails along with her goes along.
void AIslandPilot::KleinDuwt(bool& bGoes,FTransform& Ship)
{
    if(!Game.klein.in) return;
    const auto& S=Game.klein.in->reus.schip; if(!S.Weg()) return;
    const FVector Middle(LinerX*100.,LinerY*100.,0.); const FQuat Turn=FQuat(FVector::UpVector,S.yaw)*FQuat(FVector::RightVector,S.helt);
    const FTransform Push(Turn,Middle+FVector(S.x,S.y,0.)*100.-Turn.RotateVector(Middle));
    Ship=Push*Ship; bGoes=true;
}

// His father on his own size with a mouse in his hand: when he stands still he looks at him from near by. A giant has that in his own lens.
void AIslandPilot::KleinPalm(double Dt)
{
    if(Game.klein.on || !Game.klein.in || bPhoto) return;
    auto& V=KleinShow1().View; if(Game.klein.in->samen.houdt<0 && V.palm<=0.) return;
    const FVector At=Camera->GetComponentLocation()*.01,Way=Camera->GetForwardVector(); V.x=At.X; V.y=At.Y; V.z=At.Z; V.kijk={Way.X,Way.Y,Way.Z}; V.fov=Camera->FieldOfView; V.clip=ViewClip;
    V.InHand(Game,Dt); if(V.palm<=0.) return;
    Camera->SetWorldLocationAndRotation(FVector(V.x,V.y,V.z)*100.,FRotationMatrix::MakeFromXZ(FVector(V.kijk.x,V.kijk.y,V.kijk.z),FVector::UpVector).ToQuat()); Camera->SetFieldOfView(float(V.fov)); ViewClip=V.clip; ClipEye=Camera->GetComponentLocation();
}

void AIslandPilot::KleinReus(double Dt)
{
    using K=FKleinShow; using N=ESound; auto& S=KleinShow1(); const auto& Me=Game.klein; if(!Me.in) return;
    auto& R=Me.in->reus; const auto& L=Me.in->lijf; const Pose& P=Game.Player(); const double T=Game.time; auto& Luck=Effects.Random;
    // The ship creaks when she goes, bumps softly against her fenders, and calls once: she likes it.
    const auto& B=R.schip; const double Gaat=FMath::Sqrt(B.vx*B.vx+B.vy*B.vy);
    if(Gaat>.6 && Dt>0.) {
        S.Kraak-=Dt; if(S.Kraak<=0.) { S.Kraak=2.6+2.*Luck.FRand(); Sounds.Play(KlankOf(TEXT("reus_schip"),N::gate_creak),.34,0.,.42+.1*Luck.FRand()); if(Luck.FRand()<.4) Sounds.Play(N::horn_boat,.35,0.,.8,.4); }
        for(S.Schuim+=Dt*FMath::Min(90.,16.*Gaat);S.Schuim>=1.;S.Schuim-=1.) {
            const double Side=Luck.FRand()<.5?-1.:1.,V=(Luck.FRand()-.5)*.92*Voyage::Length,Half=24.*FMath::Sqrt(FMath::Clamp(1.-FMath::Square(FMath::Max(0.,FMath::Abs(V)/(Voyage::Length*.5)-.62)/.38),0.,1.)),C=FMath::Cos(B.yaw),D=FMath::Sin(B.yaw),U=Side*(Half+1.);
            Effects.Emit(FVector(LinerX+B.x+U*C-V*D,LinerY+B.y+U*D+V*C,.25),FVector(B.vx*.5+Side*.8,B.vy*.5,.5),FLinearColor(1.f,1.f,1.f,.55f),EIslandMask::Foam,2.6,1.6,2.2,0.);
        }
    }
    if(B.bots!=S.Bots) { S.Bots=B.bots; Sounds.Play(N::landing_thud,.45,0.,.45); }
    if(Me.size<1.6) return;
    const double Big=Me.size,Deel=Me.Voet()*(Me.in?Me.in->groei:1.),Cs=FMath::Cos(P.yaw),Sn=FMath::Sin(P.yaw); const FVector Voet(P.x,P.y,P.z);

    // ---- The people. Who sits on a terrace keeps his place: he steps round them. Whoever stands and looks waves a flag.
    S.Omkijk-=Dt; const bool Kijk=S.Omkijk<=0.; if(Kijk) { S.Omkijk=.25; R.stil.clear(); }
    int Vlag[2]={0,0};
    for(int i=0;i<Folk.Num();i++) {
        const FFolk& F=Folk[i]; if(F.bAway || F.Shy>0.) continue;
        const double Dx=F.Spot.X-P.x,Dy=F.Spot.Y-P.y,Far=Dx*Dx+Dy*Dy; if(Far>95.*95. || FMath::Abs(F.Height-P.z)>18.) continue;
        const bool Zit=F.Set==uint8(EFigure::Washing) || F.Set==uint8(EFigure::Seated) || (F.Person>=0 && TownSits(F));
        if(Zit) { if(Kijk && Far<30.*30. && R.stil.size()<60) R.stil.push_back({F.Spot.X,F.Spot.Y,F.Height}); }
        // How near was anybody ever to one of his feet? This is what the film test reads.
        double X=F.Spot.X,Y=F.Spot.Y; Me.Wijk(Game,X,Y,F.Height,.35,0.);
        if(L.grond && FMath::Abs(F.Height-P.z)<3.) { const double Lang=(X-P.x)*Cs+(Y-P.y)*Sn,Dwars=(Y-P.y)*Cs-(X-P.x)*Sn; S.Krap=FMath::Min(S.Krap,FMath::Max(FMath::Abs(Lang)-5.9*Deel,FMath::Abs(Dwars)-2.2*Deel)); }
        // Not the animals, nor whoever has his hands full, nor whoever runs.
        if(F.Beast>=0 || F.Set>=uint8(EFigure::Cow) || F.Holds!=255 || F.Rolls!=255 || F.Clip==2 || F.RunLeft>0. || F.Mate>=0) continue;
        const int Kleur=F.Luck<.5?0:1; if(Vlag[Kleur]>=90 || Deel<.5) continue;
        const double Op=FMath::Clamp((95.-FMath::Sqrt(Far))/12.,0.,1.),Kant=FMath::DegreesToRadians(F.Face),Zwaai=T*(5.4+1.6*F.Luck)+F.Luck*40.,Tall=(F.Set==uint8(EFigure::Kids)?1.2:1.62)*F.Size*(Zit?.72:1.);
        const FVector Hand(X+.30*FMath::Cos(Kant+1.1),Y+.30*FMath::Sin(Kant+1.1),F.Height+Tall+.62*FMath::Sin(PI*F.Hop)+.04*FMath::Sin(Zwaai*2.));
        S.Rows[Kleur?K::VlagGeel:K::VlagRood].Now[Vlag[Kleur]++]=FTransform(FQuat(FVector::UpVector,Kant+.5*FMath::Sin(Zwaai*.5))*FQuat(FVector::ForwardVector,.55*FMath::Sin(Zwaai)),Hand*100.,FVector(FMath::Max(.02,1.25*Op)));
    }

    if(S.Krap<S.KrapWas-.1) { S.KrapWas=S.Krap; UE_LOG(LogTemp,Display,TEXT("KLEIN_VOET nobody nearer to the edge of a foot than %.2f m"),S.Krap); }      // what the film test reads

    // ---- What he steps beside: trees bend away from him and spring back, and their leaves fly.
    if(L.stappen!=S.Zitten1 && L.doet==klein::Doet::Loopt && P.z>-1.) {
        S.Zitten1=L.stappen; double Near=13.*13.; const Frail* Boom=nullptr;
        Game.crash.Posts(P.x+4.*Cs,P.y+4.*Sn,13.,[&](int,const Frail& F) { if(F.kind!=Brittle::Tree || F.down) return; const double D=FMath::Square(F.x-P.x-4.*Cs)+FMath::Square(F.y-P.y-4.*Sn); if(D<Near) { Near=D; Boom=&F; } });
        if(Boom) {
            const double Way=FMath::Atan2(Boom->y-P.y,Boom->x-P.x); Tremble(Boom->x,Boom->y,Way,.75);
            for(int i=0;i<16;i++) { const double A=Luck.FRand()*TWO_PI,Q=1.6*FMath::Sqrt(Luck.FRand()); Effects.Emit(FVector(Boom->x+Q*FMath::Cos(A),Boom->y+Q*FMath::Sin(A),Boom->z+Boom->high*(.5+.5*Luck.FRand())),FVector(FMath::Cos(Way)*2.+FMath::Cos(A),FMath::Sin(Way)*2.+FMath::Sin(A),1.2*Luck.FRand()),FLinearColor(.20f,.42f,.08f,1.f),EIslandMask::Leaf,2.8,.10,0.,1.4); }
            Sounds.Play(N::leaf_burst,.34,0.,.75+.2*Luck.FRand());
        }
    }

    // ---- The car in his hand. The driver thinks it is wonderful.
    if(R.getild!=S.Getild) { S.Getild=R.getild; Sounds.Play(KlankOf(TEXT("reus_til"),N::magic_sparkle),.55,0.,.9); Sounds.Play(N::kids_yay,.45,0.,1.05,.5); Toon(EToon::Hartjes,Voet+FVector(7.*Cs,7.*Sn,3.5),1.4); }
    if(R.gezet!=S.Gezet) { S.Gezet=R.gezet; Sounds.Play(N::landing_thud,.30,0.,1.1); Sounds.Play(N::horn_car,.4,0.,1.15,.35); Toon(EToon::Stofring,FVector(R.van.x,R.van.y,R.van.z),1.3); Toon(EToon::Hartjes,FVector(R.van.x,R.van.y,R.van.z+2.4),1.4); }
    // His hands together: a clap that the whole town hears, and all birds go up.
    if(R.klappen!=S.Klapt) {
        S.Klapt=R.klappen; Sounds.Play(KlankOf(TEXT("reus_klap"),N::boom_near),.55,0.,1.5); Sounds.Play(N::crowd_cheer,.35,0.,1.,.35); Sounds.Play(N::seagull,.45,0.,1.,.25); const auto H=R.Hand(Game);
        Toon(EToon::Vonken,FVector(H.x,H.y,H.z),3.); Toon(EToon::Veren,FVector(H.x+10.*Cs,H.y+10.*Sn,H.z+3.),2.4); Rumble=FMath::Max(Rumble,.45);
    }
    if(R.schoppen!=S.Schop) { S.Schop=R.schoppen; Sounds.Play(N::landing_thud,.4,0.,1.7); Toon(EToon::Glitter,Voet+FVector(6.*Cs,6.*Sn,1.),1.6); }
    (void)Big;
}
