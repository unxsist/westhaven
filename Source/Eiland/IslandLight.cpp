#include "IslandGame.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

// The picture of the sky: what the dome and the clouds are told every frame. Where the sun, the moon and the
// winter lights stand, what colour the evening is, and how thick the clouds are. Nothing here changes a ride.
using namespace island;

namespace daylight {
double Rise(double A,double B,double X) { const double T=FMath::Clamp((X-A)/(B-A),0.,1.); return T*T*(3.-2.*T); }
FLinearColor Mix(const FLinearColor& A,const FLinearColor& B,double T) { return A+(B-A)*float(FMath::Clamp(T,0.,1.)); }
}

double IslandTune(const TCHAR* Key,double Value);

// How high the sun seems to stand, in radians. Around the golden hour it lingers above the horizon, so
// the evening he looks at lasts, with light that still reaches the ground.
double AIslandPilot::SunLift(double Height)
{
    using namespace daylight;
    const double Up=FMath::Asin(FMath::Clamp(Height,-1.,1.))*(52./90.);
    return Up+FMath::DegreesToRadians(IslandTune(TEXT("linger"),3.4))*Rise(.5,.08,Height)*Rise(-.22,-.03,Height);
}

// Lamps in every railway tunnel, left and right in turn, low beside the rails: they light the vault and not the roof
// of the train, which passes close under it. It was pitch dark in there.
const TArray<FRay>& AIslandPilot::TunnelLamps()
{
    static const TArray<FRay> All=[] {
        TArray<FRay> Out;
        for(const RailSpan& Each:RailSpans()) if(Each.on==Footing::Tunnel) {
            double Hand=1.;
            for(double S=Each.from+8.;S<Each.to-4.;S+=10.,Hand=-Hand) {
                const RailPoint P=RailAt(S); const double Sx=-FMath::Sin(P.yaw)*Hand, Sy=FMath::Cos(P.yaw)*Hand;
                const FVector At(P.x+Sx*3.3,P.y+Sy*3.3,P.z+.35);
                Out.Add(FRay(At,FVector(Sx*1.6,Sy*1.6,4.25)));
            }
        }
        return Out;
    }();
    return All;
}

void AIslandPilot::Firmament(double Dt,const FVector& ToSun,const FVector& ToMoon,double Day,double Dark,double Low)
{
    using namespace daylight;
    auto& H=Heavens;
    const Weather& W=Game.weather;
    const FVector EyeAt=Camera->GetComponentLocation()*.01;
    H.Bore=FMath::Lerp(H.Bore,InTunnel(EyeAt.X,EyeAt.Y,EyeAt.Z)?1.:0.,Dt<=0.?1.:FMath::Min(1.,Dt*1.6));
    const double T=Game.time, Height=W.Sun(), Grey=Rise(.45,.9,W.cover), Clear=(1.-Grey)*(1.-W.mist);
    const FVector Eye=Camera->GetComponentLocation()*.01;
    // Clouds sail on the wind, a little faster than a cyclist.
    const FVector2D Wind2(.42,.907);
    H.Sail+=Wind2*FMath::Min(Dt,.1)*(.011+.026*W.wind);
    if(H.Vapour) {
        H.Vapour->SetScalarParameterValue(TEXT("Cover"),float((IslandTune(TEXT("cloudlow"),-.01)+IslandTune(TEXT("cloudmore"),.86)*W.cover)*(1.-SpaceSky)));
        H.Vapour->SetScalarParameterValue(TEXT("Storm"),float(Rise(.72,1.,W.cover)));
        H.Vapour->SetVectorParameterValue(TEXT("Drift"),FLinearColor(float(-H.Sail.X),float(-H.Sail.Y),float(-T*.0006),0.f));
        for(const TCHAR* Key:{TEXT("Span"),TEXT("Grain"),TEXT("Eat"),TEXT("Thick"),TEXT("Puff"),TEXT("Warp"),TEXT("Dome")}) if(const double V=IslandTune(Key,-1.); V>=0.) H.Vapour->SetScalarParameterValue(Key,float(V));
    }
    // What smoke, spray and drops need to know to look lit: where the light comes from and what colour it has.
    if(H.Dials) if(auto* Set3=GetWorld()->GetParameterCollectionInstance(H.Dials)) {
        const bool Sunny=Height>-.06; const FVector Way=Sunny?ToSun:FVector(ToMoon.X,ToMoon.Y,FMath::Max(ToMoon.Z,.5)).GetSafeNormal();
        const double Warm=Rise(.42,.04,Height), Strong=Sunny?Rise(-.06,.3,Height)*(1.-.8*Grey)*(1.-.5*W.mist):.0;
        const FLinearColor Sun=Mix(FLinearColor(1.02f,.98f,.9f),FLinearColor(1.25f,.68f,.3f),Warm)*float(.95*Strong)+FLinearColor(.1f,.15f,.26f)*float(Dark*(1.-.6*Grey));
        const FLinearColor Sky=Mix(FLinearColor(.72f,.8f,.92f),FLinearColor(.62f,.5f,.52f),Warm*Clear)*float(.12+.88*Day)*float(1.-.12*Grey)*(1.f-float(Dark))+FLinearColor(.09f,.13f,.23f)*float(Dark)+FLinearColor(.5f,.55f,.7f)*float(W.flash*W.flash);
        Set3->SetVectorParameterValue(TEXT("SunWay"),FLinearColor(float(Way.X),float(Way.Y),float(Way.Z),float(Strong)));
        Set3->SetVectorParameterValue(TEXT("SunTint"),Sun);
        Set3->SetVectorParameterValue(TEXT("SkyTint"),Sky);
    }
    if(!H.Dome) return;
    auto& D=*H.Dome;
    const auto Four=[&](const TCHAR* Key,const FLinearColor& V) { D.SetVectorParameterValue(Key,V); };
    // Gold around the sun while it is low, rose beside it, a last violet above. Only on a clear evening.
    const double Late=Rise(.42,.02,Height)*Rise(-.34,-.08,Height)*Clear*(1.-SpaceSky), Morning=W.hour<12.?1.:0.;
    const double Gone=Rise(.02,-.14,Height);      // how far the sun is under
    Four(TEXT("Deep"),FLinearColor(float(IslandTune(TEXT("deepr"),.4)),float(IslandTune(TEXT("deepg"),.92)),float(IslandTune(TEXT("deepb"),1.95)),float(Rise(.34,-.1,Height)*Rise(-.75,-.4,Height)*Clear*(1.-SpaceSky)*IslandTune(TEXT("deep"),1.))));
    Four(TEXT("SunAt"),FLinearColor(float(ToSun.X),float(ToSun.Y),float(ToSun.Z),1.f));
    Four(TEXT("MoonAt"),FLinearColor(float(ToMoon.X),float(ToMoon.Y),float(ToMoon.Z),float(Rise(.02,.5,Dark)*(1.-.85*Grey)*(1.-.8*W.mist))));
    Four(TEXT("Gold"),FLinearColor(1.25f,.5f,.06f)*float(Late*IslandTune(TEXT("gold"),1.1)*(1.-.6*Gone)));
    Four(TEXT("Rose"),Mix(FLinearColor(.95f,.26f,.3f),FLinearColor(.85f,.34f,.42f),Morning)*float(Late*IslandTune(TEXT("rose"),1.3)*(1.-.5*Gone)));
    Four(TEXT("Violet"),FLinearColor(.16f,.1f,.5f)*float(Late*IslandTune(TEXT("violet"),.35)));
    const double Round=FMath::Lerp(.0105,.026,Late);
    Four(TEXT("Orb"),Mix(FLinearColor(1.f,.97f,.9f),FLinearColor(1.f,.62f,.3f),Late).CopyWithNewOpacity(float(Round))*FLinearColor(float(Clear),float(Clear),float(Clear),1.f));
    Four(TEXT("Ice"),FLinearColor(float(.85*(1.-Grey)*(1.-SpaceSky)),float(.34*(1.-Grey)*(1.-SpaceSky)),float(-H.Sail.X*.5),float(-H.Sail.Y*.5)));
    Four(TEXT("IceTone"),Mix(FLinearColor(1.f,1.f,1.f),FLinearColor(1.5f,.8f,.75f),Late));
    // Two airliners, far too high to hear, each with a white line behind it.
    const auto Jet=[&](double Phase,double Turn,double Side) {
        const double Along=-46.+FMath::Fmod(T*.23+Phase,150.);
        return FLinearColor(float(FMath::Cos(Turn)*Along-FMath::Sin(Turn)*Side),float(FMath::Sin(Turn)*Along+FMath::Cos(Turn)*Side),float(Turn),float(34.*(1.-Grey)*(1.-SpaceSky)));
    };
    Four(TEXT("JetA"),Jet(58.,.62,5.)); Four(TEXT("JetB"),Jet(120.,2.5,-7.));
    D.SetScalarParameterValue(TEXT("Turn"),float(W.hour*.09));
    D.SetScalarParameterValue(TEXT("MoonSize"),float(IslandTune(TEXT("moonsize"),.046)));
    // The winter lights: over the white mountains, and only just above the horizon from anywhere else.
    // In the far north they stand twice as bright on every clear night, over tundra and pack ice as well; in the south there is hardly a breath of them.
    const double North=Rise(-1500.,-3000.,Eye.Y);
    const double White=FMath::Max3(Snowfield(Eye.X,Eye.Y,FMath::Max(Terrain(Eye.X,Eye.Y),0.))*Rise(-600.,-1500.,Eye.Y),Rise(1500.,500.,FVector2D::Distance(FVector2D(Eye.X,Eye.Y),FVector2D(WinterX,WinterY))),North);
    H.Glory=Dt<=0.?White:FMath::FInterpTo(H.Glory,White,Dt,.4);
    D.SetScalarParameterValue(TEXT("Aurora"),float(Dark*Clear*(1.-SpaceSky)*IslandTune(TEXT("aurora"),1.)*(.05+.95*H.Glory)*(1.+North)));
    Four(TEXT("Home"),FLinearColor(float(WinterX*.001),float(WinterY*.001-IslandTune(TEXT("north"),5.)),0.f,0.f));
    for(const TCHAR* Key:{TEXT("StarPower"),TEXT("Milk"),TEXT("MoonBright"),TEXT("MoonHalo")}) if(const double V=IslandTune(Key,-1.); V>=0.) D.SetScalarParameterValue(Key,float(V));
}

// ---- Two small wonders of the night. Glow-worms come to him when he stands still, dance round him and draw a star
// and a heart in the air; as soon as he runs or jumps they burst away. And now and then a big star falls right across the
// sky he looks at: if he jumps while it is there, he has made a wish, and it rains gold.
void AIslandPilot::NightWonders(double Dt,double Starry)
{
    using Mask=EIslandMask;
    auto& H=Heavens;
    auto& N=Wonder;
    const double T=Game.time;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01,Right=Camera->GetRightVector(),Up=Camera->GetUpVector();
    const auto Spark=[&](const FVector& At,double Size,const FLinearColor& Tint,Mask Shape) { const FVector X=Right*Size,Y=Up*Size; H.Shine.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Tint,Tint,Shape); };
    auto& Dice=Effects.Random;
    const double Speed=FMath::Abs(P.speed);
    const bool Afoot=Game.active==Foot && !Game.swim && !Ocean.bUnder && !InMenu() && !bHelp && !bPhoto;
    const bool Aloft=P.z>Game.Floor(P.x,P.y,P.z+.3)+.35;

    // ---- The glow-worms.
    const bool Mild=Game.weather.Night()>.45 && Game.weather.rain<.1 && Terrain(P.x,P.y)>.3 && Snowfield(P.x,P.y,P.z)<.4 && Game.Floor(P.x,P.y,P.z+40.)<P.z+2.;
    N.Quiet=Afoot && Mild && Speed<.35 && !Aloft?N.Quiet+Dt:0.;
    constexpr int Many=FWonder::Many;
    // When there are fireworks they make room: a star of little lamps in front of a star in the sky is one too many. After it they come back.
    const bool bShow=Vuur.Runs.ContainsByPredicate([&](const FVuurwerk::FRun& R) { return T>R.Start-.5 && FVector2D::Distance(FVector2D(R.At.X,R.At.Y),FVector2D(P.x,P.y))<1600.; });
    const bool Come=N.Quiet>IslandTune(TEXT("patience"),2.4) && !bShow;
    if(Come && !N.bHere && N.Gone<=0.) {
        N.bHere=true; N.Since=T;
        for(auto& W:N.Worms) { const double A=Dice.FRandRange(0.f,6.283f),R=Dice.FRandRange(7.f,15.f); W.At=FVector(P.x+FMath::Cos(A)*R,P.y+FMath::Sin(A)*R,P.z+Dice.FRandRange(.3f,2.6f)); W.Go=FVector::ZeroVector; W.Beat=Dice.FRandRange(0.f,6.283f); }
    }
    if(N.bHere && !Come) {
        // Away! Outward and up, each its own way.
        N.bHere=false; N.Gone=2.2;
        for(auto& W:N.Worms) W.Go=((W.At-FVector(P.x,P.y,P.z+.6)).GetSafeNormal()+Dice.VRand()*.6+FVector(0.,0.,.5))*Dice.FRandRange(4.f,9.f);
        Sounds.Play(ESound::magic_sparkle,.22,0.,1.35);
    }
    if(N.bHere || N.Gone>0.) {
        const double Here=T-N.Since;
        N.Gone=N.bHere?0.:FMath::Max(0.,N.Gone-Dt);
        const FVector Middle(P.x,P.y,P.z+1.05), Flat=FVector(Right.X,Right.Y,0.).GetSafeNormal();
        // First they circle. After a while: a star over his head, then a heart, then round and round again.
        const double Round=FMath::Fmod(FMath::Max(0.,Here-5.),21.); const int Figure=Here<5.?0:Round<6.?1:Round<8.?0:Round<14.?2:0;
        if(Figure!=N.Figure) { N.Figure=Figure; if(Figure) Sounds.Play(ESound::magic_sparkle,.2,0.,Figure==1?1.1:.95); }
        const double Fade=N.bHere?daylight::Rise(0.,1.6,Here):N.Gone/2.2;
        for(int i=0;i<Many;i++) {
            auto& W=N.Worms[i];
            if(N.bHere) {
                FVector Goal; const double U=double(i)/Many;
                if(Figure==0) { const double A=U*6.283*3.+T*(.55+.25*(i%3)),R=.95+.5*(i%4)*.45; Goal=Middle+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,-.55+1.5*FMath::Frac(U*7.3)+.16*FMath::Sin(T*1.9+i)); }
                else {
                    double X=0.,Y=0.;
                    if(Figure==1) { const double K=U*10.; const int J=int(K); const auto Corner=[](int C) { const double R=C%2?.42:1.,A=UE_PI*(.5+C*.2); return FVector2D(FMath::Cos(A)*R,FMath::Sin(A)*R); }; const FVector2D Q=FMath::Lerp(Corner(J),Corner(J+1),K-J); X=Q.X; Y=Q.Y; }
                    else { const double A=U*6.283; X=.0625*16.*FMath::Pow(FMath::Sin(A),3.); Y=.0625*(13.*FMath::Cos(A)-5.*FMath::Cos(2.*A)-2.*FMath::Cos(3.*A)-FMath::Cos(4.*A)); }
                    Goal=FVector(P.x,P.y,P.z+2.75)+Flat*(X*.95)+FVector(0.,0.,Y*.95)+FVector(FMath::Sin(T*2.+i),FMath::Cos(T*1.7+i*2.),FMath::Sin(T*2.3+i*3.))*.018;
                }
                W.Go+=((Goal-W.At)*(Figure?7.:3.2)-W.Go*(Figure?4.6:2.4))*Dt;
            } else W.Go*=FMath::Exp(-Dt*1.4);
            W.At+=W.Go*Dt;
            const double Beat=Figure?1.:.55+.45*FMath::Sin(T*3.1+W.Beat), Far=FVector::Dist(W.At,Eye);
            const FLinearColor Tint=Figure==1?FLinearColor(1.f,.78f,.18f,1.f):Figure==2?FLinearColor(1.f,.25f,.34f,1.f):Game.weather.white>.3?FLinearColor(1.f,.8f,.36f,1.f):FLinearColor(.66f,1.f,.16f,1.f);   // in the snow: golden stars
            N.Dye[i]=FMath::Lerp(N.Dye[i],Tint,float(FMath::Min(1.,Dt*3.)));
            FLinearColor C=N.Dye[i]; C.A=float(.95*Fade*Beat); Spark(W.At,.034+Far*.0016,C,Mask::Halo);
            C.A=float(.2*Fade*Beat); Spark(W.At,.2+Far*.002,C,Mask::Halo);
        }
    }

    // ---- Falling stars. The small ones come by themselves; the big one crosses the sky in front of him.
    const auto Streak=[&](const FVector& Head,const FVector& Along,double Long,double Wide,double Bright) {
        const FVector Across=FVector::CrossProduct(Along,Head-Eye).GetSafeNormal()*Wide, Tail=Head-Along*Long;
        H.Shine.Quad(Tail-Across*.15,Tail+Across*.15,Head+Across,Head-Across,FLinearColor(.45f,.7f,1.f,0.f),FLinearColor(.95f,.97f,1.f,float(Bright)),Mask::Trail);
        Spark(Head,Wide*3.4,FLinearColor(.8f,.9f,1.f,float(Bright)),Mask::Halo);
    };
    const auto SkyAbove=[&] { return !Game.werf.aarde.Falls() && Game.Roof(P.x,P.y,P.z+.2)>P.z+40.; };          // the sky above him: not in a room, a tunnel or the middle of the earth
    if(Starry>.5) {
        const double Slot=FMath::FloorToDouble(T/7.5), Age=T-Slot*7.5-1.-double(FMath::Frac(Slot*.618034))*5.;
        if(Age>0. && Age<.8) {
            const double A=FMath::Frac(Slot*.754877)*6.283, E=.35+.6*FMath::Frac(Slot*.569840), Way=A+1.4+FMath::Frac(Slot*.31);
            const FVector Along=FVector(FMath::Cos(Way),FMath::Sin(Way),-.35).GetSafeNormal();
            Streak(Eye+FVector(FMath::Cos(A)*FMath::Cos(E),FMath::Sin(A)*FMath::Cos(E),FMath::Sin(E))*21000.+Along*(Age*9000.),Along,2600.*FMath::Min(1.,Age*4.),30.,.8*Starry*FMath::Sin(Age/.8*UE_PI));
        }
        if(IslandTune(TEXT("wish"),0.)>0. && N.Star<-1.) N.Next=0.;
        if(N.Star<0. && T>N.Next && Dt>0. && !InMenu() && SkyAbove()) {
            N.Star=0.; N.Next=T+Dice.FRandRange(48.f,80.f); N.bWished=false;
            const double A=FMath::Atan2(Camera->GetForwardVector().Y,Camera->GetForwardVector().X)-.55, E=.5;
            N.From=FVector(FMath::Cos(A)*FMath::Cos(E),FMath::Sin(A)*FMath::Cos(E),FMath::Sin(E))*15000.; N.Way=(FVector(-FMath::Sin(A),FMath::Cos(A),0.)+FVector(0.,0.,-.3)).GetSafeNormal();
            Sounds.Play(ESound::magic_sparkle,.16,0.,.8);
        }
    }
    if(N.Star>=0.) {
        N.Star+=Dt;
        constexpr double Long=2.6;
        if(N.Star<Long) {
            const double U=N.Star/Long, Bright=FMath::Min(1.,U*7.)*daylight::Rise(1.,.72,U); const FVector Head=Eye+N.From+N.Way*(N.Star*5600.);
            Streak(Head,N.Way,4600.*FMath::Min(1.,U*3.),62.,Bright*FMath::Max(.6,Starry)); Spark(Head,420.,FLinearColor(.5f,.75f,1.f,float(.35*Bright)),Mask::Halo);
            for(int i=0;i<26;i++) { const double Back=i*.045+.02*FMath::Sin(i*7.),Then=N.Star-Back; if(Then<=0.) continue;
                const FVector At=Eye+N.From+N.Way*(Then*5600.)+FVector(FMath::Sin(i*3.1),FMath::Cos(i*5.3),FMath::Sin(i*1.7)-Back*2.)*110.*Back*2.; Spark(At,28.*(1.-Back/1.2),FLinearColor(1.f,.86f,.5f,float(Bright*(1.-Back/1.2)*(.5+.5*FMath::Sin(T*30.+i*2.)))),Mask::Halo); }
        }
        // A jump makes the wish, as long as it is in the air or only just gone.
        if(!N.bWished && N.Star<Long+3.5 && Afoot && Aloft && SkyAbove()) {
            N.bWished=true; N.Gold=4.5; Sounds.Play(ESound::magic_sparkle,.7); Sounds.Play(ESound::chime_win,.3);
            Banner(3,TEXT("Wens gedaan!"),TEXT("Een vallende ster"),0,3.);
        }
        if(N.Star>Long+3.5) N.Star=-2.;
    }
    if(N.Gold>0.) {
        N.Gold-=Dt; N.Rain+=Dt*70.;
        for(;N.Rain>1.;N.Rain-=1.) { const double A=Dice.FRandRange(0.f,6.283f),R=Dice.FRandRange(.2f,4.f);
            Effects.Emit(FVector(P.x+FMath::Cos(A)*R,P.y+FMath::Sin(A)*R,P.z+Dice.FRandRange(3.5f,5.5f)),FVector(Dice.FRandRange(-.3f,.3f),Dice.FRandRange(-.3f,.3f),-1.1),FLinearColor(1.f,Dice.FRandRange(.62f,.95f),.25f,.95f),EIslandMask::Halo,Dice.FRandRange(2.2f,3.6f),Dice.FRandRange(.03f,.075f),0.,.25); }
    }
}
