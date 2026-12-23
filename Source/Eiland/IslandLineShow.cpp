// The lines over the streets come to life here: IslandLines.cpp says when one throws him up or lets the wash go, this file moves the ropes, lets shirts and socks
// sail down through the air and hangs the big spotted underpants over the nose of whatever flew through them. IslandLines.inl hangs all of it up.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

void AIslandPilot::AnimateLines(double Dt)
{
    auto& L=Lines; if(!L.Drawn.Num() || Dt<=0.) return;
    const double T=Game.time; const FVector Eye=Camera->GetComponentLocation()*.01; auto& Dice=Effects.Random;
    const auto Any=[&](double A,double B) { return A+(B-A)*Dice.FRand(); };
    const auto Ring=[&](ESound Which,double Gain,const FVector& At,double Rate) { Sounds.PlayAt(Which,Gain,At-Eye,ViewYaw,16.,Rate); };
    // ---- Who is in the air near them: he himself, on his feet or in a ride, and his friends.
    std::vector<lines::Body> There;
    const Pose& P=Game.Player(); const bool bFoot=Game.active==Foot; const FVector Me(P.x,P.y,P.z);
    const auto Size=[&] { return bFoot?.4:Game.Flying()?1.5:FMath::Clamp(Game.Ride(Game.active).length*.17,.6,1.9); }; const double Half=Size();
    if(Game.riding<0 && !Game.Swimming() && FVector::DistSquared(Me,L.Was)<900.) {
        lines::Body B; B.foot=bFoot; B.size=Half; const double Up=bFoot?0.:Half; B.x=Me.X; B.y=Me.Y; B.z=Me.Z+Up; B.wx=L.Was.X; B.wy=L.Was.Y; B.wz=L.Was.Z+Up; B.vz=bFoot && !Game.airborne?0.:P.vz; There.push_back(B);
    }
    L.Was=Me;
    if(L.Friends.Num()!=Gevel.Others.Num()) L.Friends=Gevel.Others;
    for(int K=0;K<Gevel.Others.Num() && K<8;K++) {
        const FVector Now=Gevel.Others[K],Old=L.Friends[K]; L.Friends[K]=Now; if(FVector::DistSquared(Now,Old)>900.) continue;
        const FVector Go=(Now-Old)/FMath::Max(Dt,.004); lines::Body B; B.foot=Go.Size2D()<8.; B.size=B.foot?.4:1.3; const double Up=B.foot?0.:1.3; B.x=Now.X; B.y=Now.Y; B.z=Now.Z+Up; B.wx=Old.X; B.wy=Old.Y; B.wz=Old.Z+Up; B.vz=Go.Z; B.who=K+1; There.push_back(B);
    }
    double Launch=0.; L.Out.clear(); L.Ropes.Step(FMath::Min(Dt,.05),There,L.Out,Launch);
    if(Launch>0. && bFoot && Game.riding<0 && !Game.Swimming()) { Game.fleet[Foot].vz=Launch; Game.airborne=true; Game.chute=Game.skydive=false; }
    // ---- What is heard and seen of it.
    const auto Loose=[&](const FVector& At,const FVector& Go,int Many) {
        for(int N=0;N<Many && L.Bits.Num();N++) {
            auto& B=L.Bits[L.Next++%L.Bits.Num()]; if(!B.Body) continue;
            B.At=At+FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(-.4,.3)); B.Go=Go*Any(.25,.7)+FVector(Any(-2.4,2.4),Any(-2.4,2.4),Any(1.5,4.5)); B.Left=Any(7.,10.); B.Phase=Any(0.,6.28); B.Turn=Any(0.,360.); B.bLies=false; B.Body->SetVisibility(true);
        } };
    for(const lines::Event& E:L.Out) {
        const FVector At(E.x,E.y,E.z); const lines::Line& Li=L.Ropes.lines[size_t(E.line)]; const bool bNear=FVector::DistSquared(At,Eye)<120.*120.;
        switch(E.what) {
        case lines::Does::Bounce: {
            const int Times=L.Ropes.states[size_t(E.line)].times; Ring(ESound::boing,.7,At,.85+.09*FMath::Min(Times,5)); Ring(ESound::whoosh,.25,At,1.3); if(!bNear) break;
            if(Times%3==2) { Ring(ESound::kids_yay,.3,At,1.08); Toon(EToon::Confetti,At+FVector(0.,0.,.5),.6); } else Toon(EToon::Pof,At,.4);
            break; }
        case lines::Does::Brush:
            Ring(ESound::whoosh,.4,At,1.2); if(Li.kind>=lines::Lampions) Ring(ESound::chime_star,.35,At,1.3); if(bNear) Toon(Li.kind>=lines::Lampions?EToon::Glitter:EToon::Confetti,At,.7);
            break;
        case lines::Does::Fly: {
            Ring(ESound::whoosh,.65,At,.85); Ring(ESound::pop,.5,At,.8); const FVector Go=E.who==0 && !bFoot?FVector(FMath::Cos(P.yaw)*P.speed,FMath::Sin(P.yaw)*P.speed,0.).GetClampedToMaxSize(22.):FVector::ZeroVector;
            if(bNear) { Loose(At,Go,bFoot?5:7); Toon(EToon::Pof,At,.6); }
            if(E.who==0 && !bFoot && L.Pants) { L.Wears=T+16.; L.Pants->SetVisibility(true); Ring(ESound::boing,.45,At,1.5); }
            break; }
        }
    }
    // ---- The underpants over the nose of his ride, flapping, until the wind takes them.
    if(L.Wears>-50. && L.Pants) {
        const double Left=L.Wears-T; const bool bOver=Left<=0. || Left>17. || Game.active==Foot;
        const auto& Spec=Game.Ride(Game.active); const FQuat Way(FRotator(FMath::RadiansToDegrees(P.pitch),FMath::RadiansToDegrees(P.yaw),0.));
        const FVector Nose=Me+Way.RotateVector(FVector(Spec.length*(Game.Flying()?.36:.24),0.,Game.Flying()?Half*.9:Half*1.55));
        if(bOver) { L.Wears=-99.; L.Pants->SetVisibility(false); if(!bFoot) Loose(Nose,FVector(0.,0.,4.),1); }
        else {
            const double Flap=FMath::Sin(T*19.)*.10+FMath::Sin(T*31.)*.05,Tight=FMath::Min(1.,FMath::Abs(P.speed)/14.);
            L.Pants->SetWorldLocationAndRotation(Nose*100.,Way*FQuat(FRotator(0.,90.,0.))*FQuat(FVector::ForwardVector,-.35-.75*Tight+Flap)); L.Pants->SetWorldScale3D(FVector(FMath::Clamp(Spec.width*.52,.7,1.6),1.,1.));
        }
    }
    // ---- Shirts and socks sail down like leaves, lie there a moment and are gone.
    for(auto& B:L.Bits) {
        if(B.Left<=0. || !B.Body) continue;
        B.Left-=Dt; if(B.Left<=0.) { B.Body->SetVisibility(false); continue; }
        if(!B.bLies) {
            B.Phase+=Dt*3.1; B.Go.Z=FMath::Max(-1.5,B.Go.Z-6.*Dt); B.Go.X-=B.Go.X*FMath::Min(1.,1.3*Dt); B.Go.Y-=B.Go.Y*FMath::Min(1.,1.3*Dt); B.Turn+=70.*Dt;
            B.At+=(B.Go+FVector(FMath::Cos(B.Phase),FMath::Sin(B.Phase*.8),0.)*1.1)*Dt; const double Floor=Game.Floor(B.At.X,B.At.Y,B.At.Z+.6);
            if(B.At.Z<Floor+.06) { B.At.Z=Floor+.05; B.bLies=true; B.Left=FMath::Min(B.Left,4.); }
        }
        const double Big=FMath::Min(1.,B.Left*1.8); const FQuat Q=B.bLies?FQuat(FRotator(0.,B.Turn,86.)):FQuat(FRotator(FMath::Sin(B.Phase)*38.,B.Turn,FMath::Cos(B.Phase*1.3)*46.));
        B.Body->SetWorldLocationAndRotation(B.At*100.,Q); B.Body->SetWorldScale3D(FVector(Big));
    }
    // ---- The ropes that still tremble, and the washing lines that are bare for a while.
    for(int32 K=0;K<L.Drawn.Num();K++) {
        auto& D=L.Drawn[K]; const lines::State& S=L.Ropes.states[size_t(K)]; const bool bAwake=L.Ropes.Awake(K),bBare=S.bare>L.Ropes.now; const double Back=S.bare<0.?1.:FMath::Clamp((L.Ropes.now-S.bare)*2.2,0.,1.);
        if(!bAwake && !D.bMoved && D.bBare==bBare) continue;
        D.bMoved=bAwake || (!bBare && Back<1.); D.bBare=bBare;
        FTransform At=D.Rest; At.AddToTranslation(FVector(0.,0.,-S.dip*62.)); const FVector Big=D.Rest.GetScale3D()*FVector(1.,1.,FMath::Clamp(1.+S.dip*.8,.5,1.8));
        FTransform Gone=At; Gone.SetScale3D(FVector(.001));
        if(D.Body && D.Index>=0) {
            FTransform Now=At; const double Pop=Back>=1.?1.:Back*(1.+.25*FMath::Sin(Back*PI)); Now.SetScale3D(FVector(Big.X,Big.Y*FMath::Max(.05,Pop),Big.Z*FMath::Max(.05,Pop)));
            D.Body->SetCustomDataValue(D.Index,0,float(S.kick)); D.Body->UpdateInstanceTransform(D.Index,bBare?Gone:Now,true,true,false); }
        if(D.Rope && D.RopeIndex>=0) { FTransform Now=At; Now.SetScale3D(Big); D.Rope->UpdateInstanceTransform(D.RopeIndex,bBare?Now:Gone,true,true,false); }
    }
}
