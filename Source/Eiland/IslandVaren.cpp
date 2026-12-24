// The voyage of the cruise ship as he sees and hears it. The rules are in IslandReis.h: on board everything counts in the places of the ship at her
// berth. Here all of that is drawn moved along with her, and the sea, the horn, the birds and the wake are made.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

using namespace island;

namespace IslandVaren
{
    // The movement of the whole ship as one: three points of her say where she is.
    FTransform Moved(const Voyage& V)
    {
        if(!V.Away()) return FTransform::Identity;
        const auto At=[&](double X,double Y,double Z) { V.Out(X,Y,Z); return FVector(X,Y,Z); };
        const FVector O=At(LinerX,LinerY,0.), X=At(LinerX+1.,LinerY,0.)-O, Y=At(LinerX,LinerY+1.,0.)-O, Z=At(LinerX,LinerY,1.)-O;
        const FQuat Turn=FMatrix(X.GetSafeNormal(),Y.GetSafeNormal(),Z.GetSafeNormal(),FVector::ZeroVector).ToQuat().GetNormalized();
        return FTransform(Turn,(O-Turn.RotateVector(FVector(LinerX,LinerY,0.)))*100.);
    }
}

bool AIslandPilot::OfShip(double X,double Y,double Z)
{
    return FMath::Abs(X-LinerX)<31. && FMath::Abs(Y-LinerY)<188. && Z>-10. && Z<110. && (X<LinerX+24.2 || Z>19.);
}

Pose AIslandPilot::HimIn(bool bOnBoard) const
{
    Pose P=Game.Player();
    if(!bVaart || bOnBoard==Game.aboard) return P;
    if(!bOnBoard) return Game.Out(P);
    Game.voyage.In(P.x,P.y,P.z); P.yaw=Wrap(P.yaw-Game.voyage.yaw);
    return P;
}

FVector AIslandPilot::OnDeck(const FVector& World) const
{
    if(!bVaart || Game.berth.deep==1) return World;
    const FVector At=Vaart.InverseTransformPosition(World*100.)*.01;
    return OfShip(At.X,At.Y,At.Z)?At:World;
}

FVector AIslandPilot::EyeIn(bool bOnBoard) const
{
    const FVector Eye=Camera->GetComponentLocation();
    if(!bVaart || !bOnBoard) return Eye*.01;
    return Vaart.InverseTransformPosition(Eye)*.01;
}

AIslandPilot::FDekView::FDekView(AIslandPilot& Pilot,bool bWanted) : A(Pilot),bOn(bWanted && Pilot.bVaart && !Pilot.Effects.bDek)
{
    if(!bOn) return;
    bAboard=A.Game.aboard; Was=A.Game.fleet[A.Game.active];
    if(!bAboard) { A.Game.fleet[A.Game.active]=A.HimIn(true); A.Game.aboard=true; }
    A.Effects.bDek=true;
    A.Camera->SetWorldTransform(A.Camera->GetComponentTransform().GetRelativeTransform(A.Vaart));
}
AIslandPilot::FDekView::~FDekView()
{
    if(!bOn) return;
    A.Effects.bDek=false;
    if(!bAboard) { A.Game.fleet[A.Game.active]=Was; A.Game.aboard=false; }
    A.Camera->SetWorldTransform(A.Camera->GetComponentTransform()*A.Vaart);
}
AIslandPilot::FZeeView::FZeeView(AIslandPilot& Pilot) : A(Pilot),bOn(Pilot.bVaart && Pilot.Game.aboard)
{
    if(!bOn) return;
    Was=A.Game.fleet[A.Game.active]; A.Game.fleet[A.Game.active]=A.Game.Out(Was); A.Game.aboard=false;
    Look=A.ViewYaw; A.ViewYaw=Wrap(Look+A.Game.voyage.yaw);
}
AIslandPilot::FZeeView::~FZeeView()
{
    if(!bOn) return;
    A.Game.fleet[A.Game.active]=Was; A.Game.aboard=true; A.ViewYaw=Look;
}

// Before anything is drawn: where is she now, and did he just come on board or leave her?
void AIslandPilot::SailOut(double Dt)
{
    const Voyage& V=Game.voyage;
    const bool bWas=bVaart; const FTransform Old=Vaart;
    bVaart=V.Away(); Vaart=IslandVaren::Moved(V); KleinDuwt(bVaart,Vaart);          // the bath toy of a giant
    if(Dek && (bVaart || bWas)) Dek->SetRelativeTransform(Vaart);
    // Until now the lens stood in the world. The camera behind him thinks in his own places: tell it where it is in those.
    const int Crossed=Game.crossed!=0?Game.crossed:bVaart!=bWas && (Game.aboard || (!bVaart && VaartCrossed>0))?(bVaart?1:-1):0;
    if(Crossed) {
        VaartCrossed=Crossed>0?1:0;
        const FVector At=Crossed>0?(bVaart?Vaart:Old).InverseTransformPosition(Camera->GetComponentLocation())*.01:Camera->GetComponentLocation()*.01;
        const double Turn=FMath::DegreesToRadians(Camera->GetComponentRotation().Yaw)-(Crossed>0?V.yaw:0.), Tilt=FMath::DegreesToRadians(Camera->GetComponentRotation().Pitch);
        if(bVaart==bWas) Chase.Adopt({At.X,At.Y,At.Z},Turn,Tilt,Camera->FieldOfView);         // at the quay both are the same
    }
    if(!bVaart) VaartCrossed=0;
    if(!Thuiswerk) return;
    AnimateVaart(Dt);
}

// After everything is drawn: his own ride, and the helicopter on her bow, go along.
void AIslandPilot::SailOn()
{
    if(!bVaart) return;
    const auto Along=[&](int Which) { if(Rides[Which]) Rides[Which]->SetRelativeTransform(Rides[Which]->GetRelativeTransform()*Vaart); };
    if(Game.aboard) Along(int(Game.active));
    const int Chopper=Parked+66;
    if(Chopper<VehicleCount && !(Game.aboard && int(Game.active)==Chopper) && int(Game.active)!=Chopper) {
        const Pose& P=Game.fleet[Chopper];
        if(OfShip(P.x,P.y,P.z) && P.z>19.) Along(Chopper);
    }
}

void AIslandPilot::AnimateVaart(double Dt)
{
    FThuis& T=*Thuiswerk;
    const Voyage& V=Game.voyage;
    const double Now=Game.time;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const FVector She(V.x,V.y,0.);
    const Pose Me=HimIn(false);
    const double Off=FMath::Max(0.,FVector::Dist2D(FVector(Me.x,Me.y,0.),She)-150.), Near=Game.aboard?1.:FMath::Clamp(1.-Off/900.,0.,1.);
    // ---- The gangway rolls back from her side and the hatch goes down.
    if(FMath::Abs(V.gang-LastGang)>1.e-4 || Dt==0.) {
        if(LastGang>=1. && V.gang<1.) Sounds.Play(ESound::door_slide,.5*Near,.2,.5);
        if(LastGang<=0. && V.gang>0.) Sounds.Play(ESound::door_slide,.5*Near,.2,.5);
        LastGang=V.gang;
        for(USceneComponent* One:Loopplank) if(One) { FVector At=One->GetRelativeLocation(); At.X=(LinerX+2.8*(1.-V.gang))*100.; One->SetRelativeLocation(At); }
        if(Luik) { FVector At=Luik->GetRelativeLocation(); At.Y=(LinerY+64.5+5.5*V.gang)*100.; Luik->SetRelativeLocation(At); }          // rolls shut along the hull
    }
    // ---- Her horn: three times when she goes, once when she turns, once when she is home. Everybody aboard makes a party of it.
    if(V.horns!=HeardHorns2) {
        if(Dt>0. && V.horns>HeardHorns2) {
            T.Blast=0.; T.NextPaper=0.; HornEcho=FMath::Max(HornEcho,3.);
            T.HornWas=HornEcho;
            Sounds.Play(ESound::horn_boat,.62*FMath::Max(Near,.12),0.,.5);
            if(V.stage==Voyage::Casting) { T.HornsLeft=2; T.NextHorn=Now+2.1; }
        }
        HeardHorns2=V.horns;
    }
    if(T.HornsLeft>0 && Now>T.NextHorn) { --T.HornsLeft; T.NextHorn=Now+(T.HornsLeft?1.7:0.); Sounds.Play(ESound::horn_boat,.55*FMath::Max(Near,.12),0.,T.HornsLeft?.56:.5); }
    if(V.stage!=VaartStage) {
        VaartStage=V.stage;
        if(Dt>0.) {
            if(V.stage==Voyage::Casting) { Sounds.Play(ESound::harbour_bells,.45*Near); if(Near>.4) Sounds.Play(ESound::crowd_cheer,.5*Near); }
            if(V.stage==Voyage::Astern && Game.aboard) AlbumAsk(TEXT("reis"),-1,-1,9.);
            // In the dark she leaves with fireworks from her bow.
            if(V.stage==Voyage::Astern && Game.weather.Night()>.5) for(int i=0;i<7;i++) Heavens.Shells.Add({AanM(FVector(LinerX+(i%2?16.:-16.),LinerY-165.+i*3.,22.),true),Now+1.5+i*.6,62.+i%3*12.,uint32(1+Effects.Random.RandRange(1,1<<28))});
            if(V.stage==Voyage::Berthing) { Sounds.Play(ESound::harbour_bells,.4*Near); if(Near>.4) Sounds.Play(ESound::applause_short,.4*Near); }
        }
    }
    // ---- For two: whoever holds the wheel, or let her go, tells the others where she is, twice a second and at every change.
    if(Game.helming || (V.stage==Voyage::Casting && V.clock<.1 && NextReis<Now)) { if(Game.helming || !bCaptain) bCaptain=true; }
    if(!Game.voyage.Loose()) bCaptain=false;
    if(bCaptain && (Now>NextReis || NextReis>Now+2.) && HomeTold.Num()<16) {
        NextReis=Now+(Game.helming?.25:.6);
        const Voyage::Word W=V.Tell();
        HomeTold.Add({FName(TEXT("reis")),uint32(W.stage)|uint32(FMath::Clamp(W.wish,0.,1.)*1000.)<<4,FVector(W.s,W.speed,W.side),float(W.helm),float(W.clock)});
    }
    if(!bVaart) {
        if(BowFoam && BowFoam->IsVisible()) { BowFoam->SetVisibility(false); if(SternFoam) SternFoam->SetVisibility(false); if(PortFoam) PortFoam->SetVisibility(false); }
        return;
    }
    const double Speed=V.speed, Go=V.stage==Voyage::Astern?-1.:1., C=FMath::Cos(V.yaw), S=FMath::Sin(V.yaw);
    const auto Place=[&](double X,double Y) { return FVector(V.x+X*C-Y*S,V.y+X*S+Y*C,0.); };
    const FVector Ahead(S,-C,0.), Side(C,S,0.);
    const double Sight=FVector::Dist2D(Eye,She);
    // ---- White water: a curl from both sides of her bow, and a broad road of foam behind her.
    const double Rush=FMath::SmoothStep(1.,20.,Speed);
    const bool bFoam=Speed>.8 && Sight<2600.;
    for(auto* Foam:{BowFoam,PortFoam,SternFoam}) if(Foam && Foam->IsVisible()!=bFoam) Foam->SetVisibility(bFoam);
    if(bFoam && BowFoam && PortFoam && SternFoam) {
        const double Way=FMath::Atan2(Go*Ahead.Y,Go*Ahead.X), Front=Go>0.?-176.:178.;
        const FVector Bow=Place(0.,Front), Stern=Place(0.,-Front*.98);
        const double Open=.20+.1*Rush;
        const FVector A=Bow+Side*7.*Go, B=Bow-Side*7.*Go;
        LayFoam(BowFoam,A.X,A.Y,Way-Open,.6+3.*Rush,.25+.65*Rush); LayFoam(PortFoam,B.X,B.Y,Way+Open,.6+3.*Rush,.25+.65*Rush);
        LayFoam(SternFoam,Stern.X,Stern.Y,Way,1.+5.*Rush,1.6+1.5*Rush);
    }
    auto& Luck=Effects.Random;
    if(Speed>5. && Sight<700. && Dt>0. && (Now>NextBow || NextBow>Now+1.)) {
        NextBow=Now+.05;
        for(int s:{-1,1}) for(int i=0;i<1+int(2.*Rush);i++) {
            const FVector At=Place(s*(2.+Luck.FRandRange(0.f,9.f)),-181.+Luck.FRandRange(0.f,16.f))+FVector(0.,0.,.4);
            Effects.Emit(At,Side*s*Luck.FRandRange(2.f,7.f)*(.4+Rush)+Ahead*Speed*.35+FVector(0.,0.,Luck.FRandRange(1.5f,5.f)*(.3+Rush)),{.95f,.98f,1.f,.55f},EIslandMask::Spray,1.3,.6,2.2,6.);
        }
    }
    // ---- The sea answers his horn: a whale leaps three times beside her bow, now on this side and now on the other (IslandCast.cpp draws it).
    if(T.Answer>0. && Dt>0.) {
        T.Answer-=Dt;
        if(T.Answer<=0. && Game.kerst.now.what==Yule::Wonder::None) for(int Try=0;Try<6;Try++) {
            const double Aside=((T.Answers+Try)%2?-1.:1.)*(92.+22.*(Try/2)), Front=70.+FMath::Abs(Speed)*8.;
            const FVector At=She+Ahead*Go*Front+Side*Aside;
            bool bDeep=true; for(double K:{-60.,-24.,0.,24.,60.}) { const FVector Q=At+Ahead*K; bDeep&=Terrain(Q.X,Q.Y)<-7.; }
            if(!bDeep) continue;
            Yule::Happening Whale; Whale.what=Yule::Wonder::Whale; Whale.x=At.X; Whale.y=At.Y; Whale.yaw=FMath::Atan2(Go*Ahead.Y,Go*Ahead.X); Whale.span=26.; Whale.seed=T.Answers;
            Game.kerst.Start(Game,Whale); ++T.Answers;
            break;
        }
    }
    // ---- What it sounds like out there: the water along her side, wind on the upper decks, a deep hum below.
    if(Game.aboard) {
        const Pose& P=Game.Player();
        const bool bOut=Game.Roof(P.x,P.y,P.z)>P.z+12.; const double High=FMath::Clamp((P.z-9.)/34.,0.,1.);
        T.AtSea=Dt==0.?0.:FMath::FInterpTo(T.AtSea,bOut?1.:.28,Dt,2.5);
        if(!Sounds.Ears.Has(gehoor::bed_schip)) {               // his ears play the ship under him: her hum, the bow wave and the wind (IslandGehoor.cpp)
        Sounds.Hold(Klank(TEXT("boeggolf"),ESound::sea_waves),T.AtSea*(.10+.22*Rush)*(1.-.45*High),.8+.15*Rush);
        Sounds.Hold(ESound::wind_gusts,T.AtSea*(.05+.20*Rush)*(.35+.65*High),.85+.3*Rush);
        Sounds.Hold(ESound::boat_motor,.05+.05*Rush,.36+.14*Rush);
        }
    } else if(Sight<900.) Sounds.Hold(ESound::boat_motor,.20*FMath::Clamp(1.-(Sight-180.)/700.,0.,1.)*(.4+.6*Rush),.36+.12*Rush);
}
