// The oil rig, drawn and heard: the lifeboat that shoots down its slide into the sea and is fetched back by the trolley, who rides along on its roof, the three
// lamps, the spray, and the flame that answers its two valves. Where the boat is comes from Game.werf.redding, so two who play together see the same.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace reddingshow
{
FVector Of(const Redding::V& P) { return FVector(P.x,P.y,P.z); }
FTransform Of(const Redding::Body& B) { return FTransform(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(B.roll)),Of(B.at)*100.); }
void See(UStaticMeshComponent* One,bool bUp) { if(One && One->IsVisible()!=bUp) One->SetVisibility(bUp); }
const FLinearColor Fires[]={FLinearColor(1.f,.45f,.07f),FLinearColor(.30f,.62f,1.f),FLinearColor(.25f,1.f,.42f),FLinearColor(1.f,.32f,.72f),FLinearColor(.66f,.40f,1.f),FLinearColor(1.f,.86f,.22f)};
}

// The flame of the plant: always there; higher and in his colour after a turn at a valve, as high as the tower in all colours when two turn together.
void AIslandPilot::RigFlame(const FVector& Fire,double Far)
{
    using namespace reddingshow; using Mask=EIslandMask;
    const auto& R=Game.werf.redding; auto& Dice=Effects.Random; const double High=R.Flame(),T=Game.time; const bool bTwo=High>2.6;
    const auto Any=[&](double A,double B) { return A+(B-A)*Dice.FRand(); };
    for(int k=0;k<(bTwo?4:High>1.2?2:1);k++) {
        const FLinearColor C=bTwo?Fires[(int(T*9.)+k)%6]:Fires[FMath::Clamp(R.colour,0,5)]; const double Hot=Any(.75,1.15);
        Effects.Emit(Fire+FVector(Any(-.3,.3),Any(-.3,.3),0.),FVector(Any(.3,1.4),Any(-.5,.5),Any(4.5,7.5)*(.5+.5*High)),FLinearColor(float(C.R*Hot),float(C.G*Hot),float(C.B*Hot),.75f),Mask::Core,Any(.5,.95)*(.7+.3*High),Any(1.3,2.1)*(.75+.25*High),-.9,0.,Any(-2.,2.));
    }
    if(Dice.FRand()<.22) Effects.Emit(Fire+FVector(.8,0.,4.+High),FVector(Any(1.,2.2),Any(-.5,.5),Any(2.4,3.6)*High),FLinearColor(.2f,.19f,.18f,.3f),Mask::Smoke,Any(3.5,6.),Any(1.2,1.9),1.1,0.,Any(-.3,.3));
    if(Far<700. && (Dice.FRand()<.3 || High>1.3)) Flare(Fire+FVector(0.,0.,2.*High),bTwo?Fires[int(T*9.)%6]:Fires[FMath::Clamp(R.colour,0,5)],float(5200.*High),float(70.*(.6+.4*High)),.3);
}

void AIslandPilot::AnimateRedding(double Dt)
{
    using namespace reddingshow; using W=Redding::Say; using E=ESound; using Mask=EIslandMask;
    auto& S=WerfShow.Plons; const auto& R=Game.werf.redding; if(!S.Boat) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Deck(RigX,RigY,RigDeck); const double Far=FVector::Dist2D(Eye,Deck); const bool bUp=Far<1800. && !bGarage && !bDress;
    if(!bUp && !S.bUp) { S.Heard=R.events; return; }
    S.bUp=bUp; auto& Dice=Effects.Random; const auto Any=[&](double A,double B) { return A+(B-A)*Dice.FRand(); };
    const Redding::Body B=R.Now(); const FTransform At=Of(B);
    See(S.Boat,bUp); S.Boat->SetRelativeTransform(At);
    // The trolley runs along its beam, the hook hangs from it and holds the boat by its rings.
    const double Drop=R.Rope(R.t); const FVector Cat(RigX+R.Trolley(R.t),RigY+Redding::LieY,RigDeck+Redding::Beam); const FVector Hook=Cat-FVector(0.,0.,Drop);
    See(S.Cat,bUp); See(S.Hook,bUp && Far<900.); See(S.Rope,bUp && Far<900.);
    if(S.Cat) S.Cat->SetRelativeLocation(Cat*100.);
    if(S.Hook) S.Hook->SetRelativeTransform(FTransform(R.Hooked(R.t)?FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),0.):FRotator(0.,0.,1.5*FMath::Sin(Game.time*1.1)),Hook*100.));
    if(S.Rope) S.Rope->SetRelativeTransform(FTransform(FRotator::ZeroRotator,Hook*100.,FVector(.30,.45,FMath::Max(.1,Drop-.5))));
    const int Lit=R.Lit(); for(int k=0;k<3;k++) See(S.Glow[k],bUp && k<Lit);
    for(int k=0;k<2;k++) if(S.Wheel[k]) { See(S.Wheel[k],bUp && Far<400.); S.Wheel[k]->SetRelativeRotation(FRotator(0.,0.,FMath::RadiansToDegrees(R.wheel[k]))); }
    // Who climbed on board under water. They bob with it, look round, and jump off again when it is lifted.
    const bool bGuests=bUp && R.t>R.Under-.35 && R.t<R.Up+.8; const int Who=bGuests?R.Guest():0; const double Off=FMath::Clamp((R.t-R.Hangs-1.2)/1.2,0.,1.);
    const auto Rides=[&](UStaticMeshComponent* One,const FVector& Local,double Turn,double Size,double Nod) {
        if(!One) return; const double Up=3.2*Off*(1.-Off)*4.*.5-34.*Off*Off*Off; const FVector Side(0.,Local.Y>=0.?3.4*Off:-3.4*Off,0.); See(One,bGuests && Off<.98);
        One->SetRelativeTransform(FTransform(FRotator(Nod+Off*160.,Turn,0.),(Local+Side+FVector(0.,0.,Up))*100.,FVector(Size))*At);
    };
    const double Bop=FMath::Sin(Game.time*5.);
    for(int k=0;k<3;k++) { if(Who==1) Rides(S.Ducks[k],FVector(-2.4+k*1.05,(k-1)*.18,1.92-.10*FMath::Abs(k-1)),k==1?170.:10.*(k-1),.62,6.*Bop*(k%2?1.:-1.)); else See(S.Ducks[k],false); }
    if(Who==2 && S.Octo) {
        const double Squash=.05*FMath::Sin(Game.time*3.1); Rides(S.Octo,FVector(-1.5,0.,1.95+.4),90.-70.,.52*(1.+Squash),0.);
        for(int k=0;k<2;k++) if(S.OctoEye[k]) { S.OctoEye[k]->SetRelativeTransform(FTransform(FRotator(0.,0.,0.),FVector(112.,k?62.:-62.,155.))*S.Octo->GetRelativeTransform()); See(S.OctoEye[k],S.Octo->IsVisible()); }
    } else { See(S.Octo,false); for(auto* One:S.OctoEye) See(One,false); }
    if(Who==3) Rides(S.Crab,FVector(-1.5,.12*Bop,1.38),90.+25.*FMath::Sin(Game.time*1.3),.72,0.); else See(S.Crab,false);
    if(!bUp || Dt<=0.) return;

    // ---- What goes on as long as it lasts.
    const FVector Mid=Of(B.at); const double Sea=RigDeck+Redding::Deep,Near=FVector::Dist(Eye,Mid),K=FMath::Clamp(1.15-Near/420.,0.,1.); const bool bIn=Game.werf.on==Werf::Plons;
    const FVector Ahead=At.GetUnitAxis(EAxis::X);
    if(R.t>Redding::Waits && R.t<R.Slides) {                                                                        // sparks and a scream of steel down the slide
        const double V=(R.t-Redding::Waits)/(R.Slides-Redding::Waits); Sounds.Hold(E::coaster_roar,.75*K*V,.8+.5*V); Wreck.Jolt=FMath::Max(Wreck.Jolt,bIn?.05*V:0.);
        for(int k=0;k<3;k++) Effects.Emit(At.TransformPosition(FVector(Any(-300.,100.),k%2?100.:-100.,-124.))*.01,FVector(Any(-4.,-1.),Any(-1.5,1.5),Any(1.,4.)),FLinearColor(3.f,1.7f,.5f,1.f),Mask::Core,Any(.25,.5),.06,0.,9.8);
    } else if(R.t>=R.Slides && R.t<R.Falls) Sounds.Hold(E::wind_fast,.7*K,1.3);
    else if(R.t>R.Falls && R.t<R.Under) {
        if(bIn) { Sounds.Hold(E::under_water,.7,1.); }
        for(int k=0;k<4;k++) Effects.Emit(FVector(Mid.X+Any(-2.,1.),Mid.Y+Any(-1.4,1.4),Sea+.15),FVector(Any(-.6,.6),Any(-.6,.6),Any(.4,1.4)),FLinearColor(.90f,.97f,1.f,.6f),Mask::Foam,Any(.8,1.5),Any(.5,1.1),1.2,0.);
    } else if(R.t>R.Leaps && R.t<R.Hangs) {                                                                         // it chugs back by itself, with a white tail
        const double V=R.Speed(R.t); Sounds.Hold(E::boat_motor,.32*FMath::Clamp(1.2-Near/160.,0.,1.)*FMath::Min(1.,V/3.),.9+.05*V);
        if((S.NextWake-=Dt)<=0. && V>1.) { S.NextWake=.05; const FVector Tail=At.TransformPosition(FVector(-430.,Any(-60.,60.),0.))*.01; Effects.Emit(FVector(Tail.X,Tail.Y,Sea+.12),FVector(-Ahead.X*1.2+Any(-.4,.4),-Ahead.Y*1.2+Any(-.4,.4),.25),FLinearColor(.93f,.98f,1.f,.55f),Mask::Foam,2.2,.55,.7,0.); }
    } else if(R.t>R.Hangs && R.t<R.Home) {                                                                          // on the rope, dripping
        Sounds.Hold(E::lift_hum,.34*FMath::Clamp(1.2-Near/140.,0.,1.),.7);
        if(R.t<R.Up) for(int k=0;k<2;k++) Effects.Emit(At.TransformPosition(FVector(Any(-380.,330.),Any(-90.,90.),-110.))*.01,FVector(0.,0.,-.5),FLinearColor(.85f,.95f,1.f,.8f),Mask::Drop,1.4,.055,0.,9.8);
    }

    // ---- What happened.
    if(R.events-S.Heard>24 || R.events<S.Heard) S.Heard=FMath::Max(0,R.events-24);
    for(;S.Heard<R.events;++S.Heard) {
        const auto& N=R.ring[size_t(S.Heard&31)]; const FVector P(N.x,N.y,N.z); const double L=FMath::Clamp(1.15-FVector::Dist(Eye,P)/420.,0.,1.);
        const auto Play=[&](E What,double Gain,double Rate=1.,double Late=0.) { if(L>.02) Sounds.Play(What,Gain*L,0.,Rate,Late); };
        const auto Fountain=[&](int Many,double Up,double Wide) { for(int k=0;k<Many;k++) { const double A=Any(0.,2.*PI),Q=Any(.2,1.); Effects.Emit(P+FVector(FMath::Cos(A)*Any(.3,2.4),FMath::Sin(A)*Any(.3,1.6),.2),FVector(FMath::Cos(A)*Wide*Q+3.,FMath::Sin(A)*Wide*Q,Up*Any(.45,1.)*(1.2-.6*Q)),FLinearColor(.88f,.96f,1.f,.85f),k%3?Mask::Spray:Mask::Foam,Any(1.3,2.4),Any(.35,.9),1.2,9.8); } };
        switch(N.what) {
        case W::Aboard: Play(E::metal_clank,.6,.9); Play(E::door_slide,.5,.8); break;
        case W::Lamp: Play(E::start_lamp,.8,N.which==2?1.5:1.); break;
        case W::Go: Play(E::metal_clank,.9,.6); Play(E::horn_boat,.6,1.3); if(bIn || Near<80.) Play(E::kids_yay,.5,1.,.5); break;
        case W::Dive: Toon(EToon::Plons,P,6.); Fountain(150,17.,7.); Play(E::splash_big,1.,.7); Play(E::boom_water,.6,1.); Wreck.Jolt=FMath::Max(Wreck.Jolt,bIn?.45:.12*L); break;
        case W::Burst: Toon(EToon::Plons,P,4.4); Fountain(90,12.,5.); Play(E::splash_big,.9,.95); Play(E::whoosh,.5,1.2); if(bIn) Play(E::kids_yay,.7,1.05); if(N.which==1) for(int k=0;k<3;k++) Play(E::duck_quack,.5,1.1+.15*k,.4+.22*k); else if(N.which==2) Play(E::dino_glad,.5,1.5,.5); break;
        case W::Fall: Toon(EToon::Plons,P,4.); Fountain(70,9.,6.); Play(E::splash_big,.85,.85); Wreck.Jolt=FMath::Max(Wreck.Jolt,bIn?.2:0.); break;
        case W::Bob: Toon(EToon::Plons,P,1.6); Play(E::splash_small,.6,.8); break;
        case W::Hook: Play(E::post_clang,.6,.8); break;
        case W::Lift: Play(E::ding,.4,.9); break;
        case W::Dock: Play(E::landing_thud,.7,.8); Play(E::metal_clank,.7,.7); Play(E::chime_win,.4,1.,.3); Toon(EToon::Confetti,P+FVector(0.,0.,1.6),1.4); break;
        case W::Flame: Play(E::gate_creak,.5,1.2); Play(E::vuur_woesj,.7,.9+.05*N.which); Toon(EToon::Vonken,P+FVector(0.,0.,.4),.7); break;
        case W::Both: Play(E::gate_creak,.5,1.); Play(E::vuur_woesj,1.,.6); Play(E::rocket_roar,.5,1.4); Play(E::crowd_cheer,.5,1.,.7); Toon(EToon::Hartjes,P+FVector(0.,0.,.8),1.); Wreck.Jolt=FMath::Max(Wreck.Jolt,.12*L); break;
        case W::Toot: Play(E::horn_boat,.75,1.35); Play(E::horn_boat,.75,1.6,.32); Flare(P+FVector(0.,0.,2.2),FLinearColor(1.f,.55f,.12f),9000.f,26.f,.5); break;
        default: break;
        }
    }
}

// From behind and a little above, with the sky and the rig in it: it falls away from the picture and the picture comes after. Never under water: there is only
// the white of the sea to see for a moment, and then it leaps out of it, straight at him.
void AIslandPilot::ReddingCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov)
{
    auto& S=WerfShow.Plons; auto& L=WerfShow; const auto& R=Game.werf.redding; const Redding::Body B=R.Now(); const FVector Mid(B.at.x,B.at.y,B.at.z); const double Sea=RigDeck+Redding::Deep;
    // On the slide from the side of the landing; on the water behind it; on the rope from the sea, with the rig behind it.
    const double Sail=FMath::SmoothStep(R.Leaps,R.Turns,R.t),Rope=FMath::SmoothStep(R.Rocks,R.Turns+3.5,R.t);
    const double Way=.66*(1.-Sail)+PI*Rope*.86+L.LookX,Tilt=FMath::Clamp(-.16-.10*(1.-Sail)+L.LookY,-1.2,.5),Off=9.6+2.6*Sail;
    const FVector Ahead(FMath::Cos(Way)*FMath::Cos(Tilt),FMath::Sin(Way)*FMath::Cos(Tilt),FMath::Sin(Tilt)); FVector Goal=Mid-Ahead*Off+FVector(0.,0.,1.1);
    Goal.Z=FMath::Max(Goal.Z,Sea+1.6);
    if(bFresh || FVector::Dist(S.Eye,Goal)>90.) { S.Eye=Goal; S.EyeV=FVector::ZeroVector; }
    // A spring without a swing, taken in small steps so that it is the same at every frame rate.
    const double Hard=5.2; for(double Left=FMath::Min(.2,Dt);Left>1e-6;) { const double Q=FMath::Min(Left,1./120.); S.EyeV+=((Goal-S.Eye)*Hard*Hard-S.EyeV*2.*Hard)*Q; S.Eye+=S.EyeV*Q; Left-=Q; }
    S.Eye.Z=FMath::Max(S.Eye.Z,Sea+1.1);
    FVector Aim=Mid+FVector(0.,0.,.7); Aim.Z=FMath::Max(Aim.Z,Sea+.2);
    Eye=S.Eye*100.; Turn=(Aim-S.Eye).Rotation().Quaternion(); Fov=76.;
}
