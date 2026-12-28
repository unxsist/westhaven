#include "IslandGame.h"
#include "IslandPotloodShow.h"
#include "IslandCityPlaces.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"
#include "RHI.h"
#include "DynamicRHI.h"

using namespace island;

namespace {
double Ease(double A,double B,double X)
{
    const double T=FMath::Clamp((X-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}
FLinearColor Blend(const FLinearColor& A,const FLinearColor& B,double T) { return A+(B-A)*float(FMath::Clamp(T,0.,1.)); }
// Numbers that a list of test pictures may change, to compare settings side by side.
TMap<FString,double> Tuned;
double Tune(const TCHAR* Key,double Value) { const double* Other=Tuned.Num()?Tuned.Find(Key):nullptr; return Other?*Other:Value; }
// A steady number between 0 and 1 for every index: raindrops need no memory this way.
double Scatter(uint32 V)
{
    V^=V>>16; V*=0x7feb352dU; V^=V>>15; V*=0x846ca68bU; V^=V>>16;
    return (V>>8)*(1./16777216.);
}
FVector Compass(double Turn,double Rise)
{
    return FVector(FMath::Cos(Turn)*FMath::Cos(Rise),FMath::Sin(Turn)*FMath::Cos(Rise),FMath::Sin(Rise));
}
}

// For the other files that let a list of pictures turn a dial.
double IslandTune(const TCHAR* Key,double Value) { return Tune(Key,Value); }

void AIslandPilot::UpdateWeather(double Dt)
{
    using Mask=EIslandMask;
    auto& H=Heavens;
    if(!H.Sun) return;
    const Weather& W=Game.weather;
    const double Day=W.Daylight(), Dark=W.Night(), Height=FMath::Clamp(W.Sun(),-1.,1.);
    const double T=Game.time;
    const FVector Eye=Camera->GetComponentLocation();
    const FVector EyeM=Eye*.01;
    UpdateLawn(EyeM);
    const FVector Right=Camera->GetRightVector(), Up=Camera->GetUpVector();
    if(!H.Rain.Panel) {
        H.Rain.Init(this,1500,false); H.Shine.Init(this,2800,true); H.Flakes.Init(this,2600,false);
        // Snow and rain have their own material, laid over the picture after it has been smoothed: the smoothing takes small things that
        // move for flicker, and at sixty pictures a second hardly a drop was left.
        if(auto* Own=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Kerst/MI_flake.MI_flake"))) { H.Flakes.Panel->SetMaterial(0,Own); H.Flakes.Rows=2; }
    }

    // The sun climbs to 52 degrees in the south and the full moon follows the opposite path.
    const double Rise=6.25, Set=18.75;
    const bool Daytime=W.hour>=Rise && W.hour<=Set;
    const double Late=W.hour>Set?W.hour-Set:W.hour+24.-Set;
    const double Turn=FMath::DegreesToRadians(Daytime?-112.+184.*(W.hour-Rise)/(Set-Rise):72.+176.*Late/(24.-Set+Rise));
    const double SunUp=SunLift(Height);
    const double MoonUp=-FMath::Asin(Height);
    const FVector ToSun=Compass(Turn,SunUp), ToMoon=Compass(Turn+PI,MoonUp);
    const double Shade=Ease(.5,1.,W.cover);
    const double Low=Ease(.34,.0,Height)*Ease(-.12,.02,Height);   // the golden hour around sunrise and sunset
    const double Dusk=Ease(-.4,-.12,Height)*(1.-Ease(.02,.34,Height));   // and the blue one after it
    // Whoever turns the sun has every shadow on the island drawn again. The clock runs fast here, so that was every single
    // picture, for nothing: it now goes on in steps too small to see (a shadow's edge is softer than that).
    const double Step=FMath::Cos(FMath::DegreesToRadians(Tune(TEXT("sunstep"),.045)));
    const auto Turned=[&](FVector& Held,const FVector& Want) { if(Dt>0. && FVector::DotProduct(Held,Want)>Step) return false; Held=Want; return true; };
    if(Turned(H.SunHeld,ToSun)) H.Sun->SetWorldRotation((-ToSun).Rotation());
    // It stays lit a good while below the horizon: that is what makes the dusk blue and gold instead of black.
    H.Sun->SetIntensity(float(Tune(TEXT("sun"),11.6)*(1.+Tune(TEXT("lowsun"),.3)*Ease(.42,.05,Height))*Ease(Tune(TEXT("dusk"),-.42),Tune(TEXT("dusk"),-.42)+.3,Height)*(1.-.3*W.rain)*(1.-Tune(TEXT("mistsun"),.3)*W.mist)));
    // The air takes most of the green and blue out of low sunlight. Give part of it back: gold on the walls instead of red.
    const double Gild=Tune(TEXT("gild"),1.)*Ease(.42,.05,Height);
    H.Sun->SetLightColor(Blend(FLinearColor(1.f,float(Tune(TEXT("sung"),.945)),float(Tune(TEXT("sunb"),.83))),FLinearColor(1.f,1.32f,1.75f),Gild));
    // Once it is under the horizon it must not light the haze from below: that turned the whole dusk to brown milk.
    H.Sun->SetVolumetricScatteringIntensity(float(FMath::GridSnap(1.6*Ease(-.035,.06,Height),.04)));
    H.Sun->SetSpecularScale(float(FMath::GridSnap(Ease(-.045,.0,Height),.02)));
    H.Sun->SetBloomScale(float(Tune(TEXT("rays"),.006)*(1.+2.2*Gild)*(1.-.8*Shade)*Ease(-.1,.02,Height)));
    // Moonlight takes over while the last of the sunset fades, and falls from higher up than the moon itself stands:
    // a moon on the horizon would leave every road and field black just after dark.
    const double Moonrise=Ease(Tune(TEXT("moonrise"),.01),Tune(TEXT("moonrise"),.01)+.2,-Height);
    if(const FVector High=Compass(Turn+PI,FMath::Max(MoonUp,Tune(TEXT("moonlift"),.75))); Turned(H.MoonHeld,High)) H.Moonlight->SetWorldRotation((-High).Rotation());
    H.Moonlight->SetIntensity(float((Tune(TEXT("moon"),2.)*Moonrise*(1.-.45*Shade)+9.*W.flash*W.flash*Dark)));
    // Only the one that is up casts shadows.
    const bool SunShadow=Height>-.04;
    if(SunShadow!=H.bSunShadow) { H.bSunShadow=SunShadow; H.Sun->SetCastShadows(SunShadow); }
    if(!SunShadow!=H.bMoonShadow) { H.bMoonShadow=!SunShadow; H.Moonlight->SetCastShadows(!SunShadow); }
    // The captured sky lights the shade. At night it is lifted so he can still see the world.
    H.Ambient->SetIntensity(float((Tune(TEXT("sky"),1.45)*(1.-Dark)+Tune(TEXT("nightsky"),2.9)*Dark)*(1.+Tune(TEXT("duskfill"),.5)*Dusk+Tune(TEXT("lowfill"),1.75)*Ease(.85,.2,Height)*(1.-Dark))*(1.+5.*W.flash*W.flash)*(1.+Tune(TEXT("mistsky"),.4)*W.mist*Day)*(Game.werf.aarde.Inside()?Tune(TEXT("aardehemel"),.05):1.)));                    // no sky shines right through the earth
    const double Blue=Tune(TEXT("moonblue"),1.);
    H.Moonlight->SetLightColor(Blend(FLinearColor(.5f,.68f,1.f),FLinearColor(.26f,.5f,1.f),Blue*Ease(.9,.1,-Height)));
    // Purple light from the evening sky would paint the grass brown and the pavements mauve: what lights the land is held neutral.
    H.Ambient->SetLightColor(Blend(FLinearColor(1.f,1.f,1.f),FLinearColor(float(Tune(TEXT("fillr"),.93)),float(Tune(TEXT("fillg"),1.)),float(Tune(TEXT("fillb"),.8))),FMath::Max(Low,Dusk*Ease(-.45,-.2,Height)))
        *Blend(FLinearColor(1.f,1.f,1.f),FLinearColor(.45f,.68f,1.f),Ease(.6,1.,Dark)*(1.-Dusk)));
    const FLinearColor Bounce=FLinearColor(.1f,.115f,.065f)*float(Day*(1.-.5*Shade)+.02);
    if(!H.Ambient->LowerHemisphereColor.Equals(Bounce,.004f)) H.Ambient->SetLowerHemisphereColor(Bounce);

    Firmament(Dt,ToSun,ToMoon,Day,Dark,Low);
    if(H.Clouds) {
        // On a fine day clouds far away only show as dark smudges on the horizon. A grey sky reaches all the way down.
        const float Reach=float(FMath::GridSnap(Tune(TEXT("reach"),60.)+240.*Ease(.3,.6,W.cover),2.));
        H.Clouds->SetTracingStartMaxDistance(Reach);
    }
    // The air takes its colour from the sky itself. What is added here is the white of
    // mist and the flash of lightning.
    // A thunderstorm is no fog: the air is clear and dark blue under heavy clouds, and you see it come from afar.
    const double Gale=Ease(.68,1.,W.rain);
    const double Thick=1.+Tune(TEXT("mistthick"),4.5)*W.mist*W.mist*(1.-.8*Gale)+(Tune(TEXT("rainhaze"),2.)-1.*Gale)*W.rain+.2*Dark;
    // Mist is a morning haze that lies low: white and a little blue, with the island still there a kilometre on and the blue sky above it.
    // It used to be four times as thick and as high as the clouds: from the deck of the ship there was nothing left but white.
    FLinearColor Air=Blend(FLinearColor(.4f,.43f,.47f),FLinearColor(float(Tune(TEXT("mistr"),.40)),float(Tune(TEXT("mistg"),.52)),float(Tune(TEXT("mistb"),.66))),W.mist)*float((.03+.5*Day)*FMath::Max(Shade*.35*W.rain,W.mist*Tune(TEXT("mistair"),1.6))*(1.-.65*Gale));
    Air+=FLinearColor(.5f,.56f,.75f)*float(W.flash*W.flash*.5);
    H.Haze->SetFogInscatteringColor(Air);
    // The glow towards the sun: golden on a clear evening, plain white in mist, gone under cloud.
    H.Haze->SetDirectionalInscatteringColor(Blend(FLinearColor(.3f,.24f,.13f),FLinearColor(.2f,.21f,.22f),FMath::Max(W.mist,Shade))
        *float(Day*(1.-.7*Shade)*(1.-.55*W.mist)));
    // Mist also whitens the sky itself, so the horizon does not end in a hard line.
    // Ozone turns the sky blue once the sun is down. While it still shines there is only a little: with more of it all the land turned purple.
    H.Air->SetOtherAbsorptionScale(float(.00188*(1.+Tune(TEXT("ozone"),1.2)*Low+Tune(TEXT("blauw"),1.6)*Ease(.0,-.13,Height))));
    // The blue of a holiday: deeper and less grey than the air is by itself, on a clear day.
    H.Air->SetSkyAndAerialPerspectiveLuminanceFactor(Blend(FLinearColor(1.f,1.f,1.f),FLinearColor(float(Tune(TEXT("airr"),.62)),float(Tune(TEXT("airg"),.9)),float(Tune(TEXT("airb"),1.2))),Ease(.0,.45,Height)*FMath::Max((1.-Shade)*(1.-.35*W.mist),.8*W.mist*(1.-W.rain))      // in mist too: thick air by itself makes a yellow green sky (mooi)
        // And the blue hour: what is left of the light up there is blue, with the gold only low above the sea.
        )+(FLinearColor(float(Tune(TEXT("duskr"),.2)),float(Tune(TEXT("duskg"),.5)),float(Tune(TEXT("duskb"),1.35)))-FLinearColor(1.f,1.f,1.f))*float(Ease(.05,-.12,Height)*Ease(-.6,-.3,Height)*(1.-.8*Shade)));
    // Mist that lies in the low places: thick in the early morning, a breath of it in the evening and after rain.
    const double Early=Ease(5.,6.2,W.hour)*Ease(9.6,7.2,W.hour), Valley=Tune(TEXT("valley"),1.)*(1.-SpaceSky)*(.018*Early+.0012*Low+.006*W.wet*(1.-W.rain)*Day+.012*W.mist*(1.-.85*Gale));
    H.Haze->SetSecondFogDensity(float(Valley)); H.Haze->SetSecondFogHeightFalloff(float(Tune(TEXT("valleyfall"),1.5)));
    H.Air->SetMieScatteringScale(float(.004+(Tune(TEXT("mistmie"),.006)*W.mist+.012*W.rain)*(1.-.6*Gale)));
    H.Haze->SetFogDensity(float(Tune(TEXT("haze"),.0032)*Thick*(1.-SpaceSky)));
    H.Haze->SetFogHeightFalloff(float(.065+Tune(TEXT("mistlow"),.24)*W.mist*(1.-Gale)*(1.-FMath::Min(1.,2.*W.rain))));
    // On the trip to space the blue drains out of the sky above him and the stars come out, even by day.
    H.Air->SetRayleighScatteringScale(float(.0331*(1.-.9*SpaceSky)));
    H.Haze->SetStartDistance(float(9000./(1.+W.mist*9.+W.rain*1.5)));
    // Beams show best in thin night air, after rain and early in the morning.
    H.Haze->SetVolumetricFogExtinctionScale(float(1.+1.5*Dark+.7*Low));
    VerteLucht(Dt,Day,Dark,Low);      // IslandVerte.cpp
    Grade(Dt,Day,Dark,Low*(1.-Shade),Dusk);
    if(H.Dials) if(auto* Set3=GetWorld()->GetParameterCollectionInstance(H.Dials)) {
        Set3->SetScalarParameterValue(TEXT("Snow"),float(Tune(TEXT("white"),W.white)));
        H.Eve=Tune(TEXT("eve"),1.)*Ease(.26,.03,Height)*Ease(12.,13.,W.hour);
        Set3->SetScalarParameterValue(TEXT("Night"),float(FMath::Max(Dark,.45*H.Eve)));
        Set3->SetScalarParameterValue(TEXT("Wet"),float(W.wet));
        Set3->SetScalarParameterValue(TEXT("Rain"),float(W.rain));
        Set3->SetScalarParameterValue(TEXT("Wind"),float(W.wind));
        Set3->SetScalarParameterValue(TEXT("Stars"),float(FMath::Max(SpaceSky,Dark*Dark*(1.-.92*Ease(.3,.85,W.cover))*(1.-W.mist))));
    }
    // The library's own dials: how old and wet its walls look, and snow on its roofs.
    if(H.Library) if(auto* Dial=GetWorld()->GetParameterCollectionInstance(H.Library)) {
        Dial->SetScalarParameterValue(TEXT("WxAgeOverride"),.2f);
        Dial->SetScalarParameterValue(TEXT("WxSootOverride"),.02f);
        Dial->SetScalarParameterValue(TEXT("WxYear"),1995.f);
        Dial->SetScalarParameterValue(TEXT("WxDampGlobal"),float(.7*W.wet));
    }
    if(H.Seasons) if(auto* Dial=GetWorld()->GetParameterCollectionInstance(H.Seasons)) {
        // Roofs turn white when he comes up into the snow.
        H.Frost=FMath::Lerp(H.Frost,Snowfield(EyeM.X,EyeM.Y,FMath::Max(Terrain(EyeM.X,EyeM.Y),FMath::Min(EyeM.Z,260.))),Dt<=0.?1.:FMath::Min(1.,Dt*.8));
        Dial->SetScalarParameterValue(TEXT("Snow"),float(FMath::Max(H.Frost,Tune(TEXT("white"),W.white))));
        Dial->SetScalarParameterValue(TEXT("WindTime"),float(T));
    }
    const bool MoonOut=MoonUp>-.07 && Dark>.02;
    H.Moon->SetVisibility(MoonOut);
    if(MoonOut) H.Moon->SetWorldTransform(FTransform(Eye+ToMoon*9.6e7));

    // The rainbow stands opposite the sun. With the sun high it would hide below the
    // horizon, so it is drawn as if the sun were never more than a third of the way up.
    const double Glow=W.bow*Day*.4;
    H.Bow->SetVisibility(Glow>.004);
    if(Glow>.004) {
        H.Bow->SetWorldLocationAndRotation(Eye,(-Compass(Turn,FMath::Min(SunUp,.42))).Rotation());
        H.BowGlow->SetScalarParameterValue(TEXT("Glow"),float(Glow));
    }

    // Lightning: a new crooked path for every strike, bright for a moment, with one flicker.
    if(W.bolts!=H.Bolts) {
        H.Bolts=W.bolts;
        H.Bolt.Reset();
        FRandomStream Luck(W.bolts*7919+13);
        FVector At(W.boltX,W.boltY,2050.);
        const double Floor=FMath::Max(0.,Terrain(W.boltX,W.boltY));
        const int Steps=22;
        for(int k=0;k<Steps;k++) {
            const double Drop=(At.Z-Floor)/(Steps-k);
            const FVector Next=k==Steps-1?FVector(W.boltX,W.boltY,Floor):
                At+FVector(Luck.FRandRange(-46.,46.),Luck.FRandRange(-46.,46.),-Drop);
            H.Bolt.Add(At); H.Bolt.Add(Next);
            if(k%6==3) {
                // A side branch that fades out in the air.
                FVector Twig=At;
                const FVector Lean(Luck.FRandRange(-60.,60.),Luck.FRandRange(-60.,60.),-55.);
                for(int j=0;j<5;j++) {
                    const FVector Tip=Twig+Lean+FVector(Luck.FRandRange(-25.,25.),Luck.FRandRange(-25.,25.),Luck.FRandRange(-20.,10.));
                    H.Bolt.Add(Twig); H.Bolt.Add(Tip);
                    Twig=Tip;
                }
            }
            At=Next;
        }
        H.Distance=FVector::Dist2D(EyeM,FVector(W.boltX,W.boltY,0.));
    }
    const double Strike=W.flash>.18?(W.flash>.52 && W.flash<.66?.25:Ease(.18,.8,W.flash)):0.;
    if(Strike>0.) for(int k=0;k+1<H.Bolt.Num();k+=2) {
        const FVector A=H.Bolt[k],B=H.Bolt[k+1];
        const double Far=FVector::Dist(EyeM,A);
        const bool Main=k<44 || FVector::DistSquared2D(A,FVector(W.boltX,W.boltY,0.))<1.;
        const FVector Across=FVector::CrossProduct(B-A,EyeM-A).GetSafeNormal()*(1.6+Far*.0042)*(Main?1.:.55);
        const FLinearColor Hot(.62f,.74f,1.f,float(Strike));
        H.Shine.Quad(A-Across,A+Across,B+Across,B-Across,Hot,Hot,Mask::Trail);
    }

    // Rain: streaks in a box that travels with the camera. Each drop falls on its own
    // line and wraps round, and the faster he goes the more the rain rushes at him.
    FVector Drift=(EyeM-H.LastEye)/FMath::Max(Dt,.001);
    if(Dt<=0. || Drift.SizeSquared()>160.*160.) Drift=FVector::ZeroVector;
    H.LastEye=EyeM;
    const FVector Fall(3.5*W.wind,7.5*W.wind,-15.5);
    // Rain falls out of the clouds: none above them, and none in space.
    const int Drops=Drowned(EyeM)?0:FMath::Min(1100,int(1100.*W.rain*(1.-Ease(1200.,1800.,EyeM.Z))*(1.-SpaceSky)));
    if(Drops>0) {
        const FVector Room(42.,42.,26.);
        const FVector Corner=EyeM+Camera->GetForwardVector()*9.-Room*.5;
        const FVector Seen=Fall-Drift;
        const FVector Trace=Seen*FMath::Min(Tune(TEXT("rainlong"),.058),3.4/FMath::Max(1.,Seen.Size()));      // fine and long: they were white splinters as thick as a finger (mooi)
        const float Tone=float(.34+.5*Day+.6*W.flash);
        for(int i=0;i<Drops;i++) {
            FVector Q(Scatter(i*3+1)*Room.X,Scatter(i*3+2)*Room.Y,Scatter(i*3+3)*Room.Z);
            Q+=Fall*T*(.82+.36*Scatter(i*3+4))-Corner;
            Q.X=FMath::Fmod(Q.X,Room.X); if(Q.X<0.) Q.X+=Room.X;
            Q.Y=FMath::Fmod(Q.Y,Room.Y); if(Q.Y<0.) Q.Y+=Room.Y;
            Q.Z=FMath::Fmod(Q.Z,Room.Z); if(Q.Z<0.) Q.Z+=Room.Z;
            const FVector Head=Corner+Q, Tail=Head-Trace;
            const double Far=FVector::Dist(Head,EyeM);
            if(Far<.6 || (Head.Z<.05 && Terrain(Head.X,Head.Y)<0.) || Covered(Head,EyeM.Z)) continue;       // not in a room, and not through the water
            const FVector Across=FVector::CrossProduct(Trace,Head-EyeM).GetSafeNormal()*(Tune(TEXT("rainfat"),.0032)+Far*.0008);
            const FLinearColor Wet(.74f*Tone,.8f*Tone,.9f*Tone,float(Tune(TEXT("rainsee"),.42)*FMath::Min(1.,Far*.5)*FMath::Min(1.,W.rain*2.)));
            H.Flakes.Quad(Tail-Across,Tail+Across,Head+Across,Head-Across,Wet.CopyWithNewOpacity(Wet.A*.3f),Wet.CopyWithNewOpacity(FMath::Min(1.f,Wet.A*1.5f)),Mask::Core);
        }
        // Where drops land: little bursts on whatever is underneath, roads and roofs alike.
        const int Splashes=int(70.*W.rain);
        for(int j=0;j<Splashes;j++) {
            const double Clock=T/.3+Scatter(j*7+5);
            const uint32 Round=uint32(j*131+uint32(FMath::FloorToDouble(Clock))*977);
            const double Phase=FMath::Frac(Clock);
            const double X=EyeM.X+Camera->GetForwardVector().X*12.+(Scatter(Round)-.5)*46.;
            const double Y=EyeM.Y+Camera->GetForwardVector().Y*12.+(Scatter(Round+1)-.5)*46.;
            const FVector Deck=OnDeck({X,Y,EyeM.Z+2.}); const double Lift=EyeM.Z+2.-Deck.Z;
            const double Z=FMath::Max(Afloat,Game.Floor(Deck.X,Deck.Y,Deck.Z)+Lift)+.04;
            if(Covered(FVector(X,Y,Z),EyeM.Z)) continue;
            const double Size=.1+.34*Phase;
            const FLinearColor Burst(.8f,.88f,.97f,float(.7*(1.-Phase)));
            H.Rain.Quad(FVector(X-Size,Y-Size,Z),FVector(X-Size,Y+Size,Z),FVector(X+Size,Y+Size,Z),FVector(X+Size,Y-Size,Z),
                Burst,Burst,Mask::Spray);
        }
    }

    SnowFall(T,EyeM,Drift,Day);       // IslandKerst.cpp
    WonderSky(EyeM,Day);              // IslandWonders.cpp

    // After dark: every street lamp glows, the nearest ones really light the road, cars
    // show white in front and red behind, and the ride he is in has headlights.
    const auto Spark=[&](const FVector& At,double Size,const FLinearColor& Tint) {
        const FVector X=Right*Size,Y=Up*Size;
        H.Shine.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Tint,Tint,Mask::Halo);
    };
    // The lamps and the windows go on while the sun is still going down (H.Eve): between six and seven the towns lay there without any light.
    const double Lit=FMath::Max3(Dark,.55*Ease(.5,1.,W.cover)*Ease(.3,.8,W.rain+W.mist),.8*H.Eve);
    const Pose& Me=Game.Player();
    const FVector Self(Me.x,Me.y,Me.z);
    UpdateLights(Dt,Lit);
    if(Lit>.02) {
        for(int i=0;i<Lanterns.Num();i++) {
            if(Wreck.Unlit(i)) continue;
            const FLantern& Post=Lanterns[i];
            const double Far=FVector::Dist(Post.At,EyeM);
            if(Far>1500.) continue;
            FLinearColor Tint=Post.Tint;
            Tint.A=float(Lit*.62*Ease(1500.,900.,Far));
            if(Post.Size>=0.f) Spark(Post.At,Post.Size+Far*.0042,Tint);      // below zero: only its light, nothing to see where it hangs (IslandBruggen.inl)
        }
        VerteLichten(EyeM,Lit);      // and the lights of the towns on the other shore (IslandVerte.cpp)
        if(BigWheel && FVector::Dist(BigWheel->GetComponentLocation()*.01,EyeM)<1600.) {
            // The lamps round the big wheel.
            const FTransform Hub=BigWheel->GetComponentTransform();
            static const FLinearColor Party[]={{1.f,.2f,.15f},{1.f,.75f,.1f},{.2f,.5f,1.f},{.15f,.9f,.35f},{1.f,.5f,.1f},{.75f,.3f,1.f}};
            for(int k=0;k<24;k++) {
                const double A=k*PI/12.;
                const FVector At=Hub.TransformPosition(FVector(FMath::Cos(A)*2120.,-205.,FMath::Sin(A)*2120.))*.01;
                FLinearColor Tint=k%2?FLinearColor(1.f,.85f,.4f):Party[(k/2)%6];
                Tint.A=float(Lit*.75);
                Spark(At,.8+FVector::Dist(At,EyeM)*.004,Tint);
            }
        }
        for(const FAuto& Car:Cars) {
            if(Car.Driver<0 || !Car.Root) continue;
            const FTransform Frame=Car.Root->GetComponentTransform();
            // Measured from the body itself: the models differ in length and in where their origin lies.
            FVector Middle=Frame.GetLocation()*.01+FVector(0.,0.,.68);
            double Long=2.05, Wide=.66;
            if(Car.Shell && Car.Shell->GetStaticMesh()) {
                FVector Least,Most;
                Car.Shell->GetLocalBounds(Least,Most);
                const FVector Size=(Most-Least)*Car.Shell->GetComponentScale()*.01;
                Long=FMath::Max(Size.X,Size.Y)*.5-.04; Wide=FMath::Min(Size.X,Size.Y)*.36;
                Middle=Car.Shell->Bounds.Origin*.01;
                Middle.Z+=FMath::Min(.7,Size.Z*.45)-Size.Z*.5;
            }
            const double Far=FVector::Dist(Middle,EyeM);
            if(Far>430. || Far<2.) continue;
            const FVector Ahead=Frame.GetUnitAxis(EAxis::X), Side=Frame.GetUnitAxis(EAxis::Y);
            const bool Coming=FVector::DotProduct(Ahead,EyeM-Middle)>0.;
            const FLinearColor Tint=Coming?FLinearColor(1.f,.92f,.72f,float(Lit*.8)):FLinearColor(1.f,.05f,.03f,float(Lit*.6));
            const FVector Nose=Middle+Ahead*(Coming?Long:-Long);
            for(double S:{-Wide,Wide}) Spark(Nose+Side*S,(Coming?.2:.15)+Far*.0036,Tint);
        }
    }
    // The trains, the signals and the switches with their lamps (IslandRailShow.cpp); a signal burns by day too.
    RailSparks([&](const FVector& At,double Size,const FLinearColor& Tint) { Spark(At,Size,Tint); },EyeM,Lit);
    // The crossings: while a gate is shut its two red lamps flash in turn, by day as well as at night.
    {
        const int Stroke=int(FMath::FloorToDouble(T/BellBeat));
        for(const FRailLamp& L:RailLamps) {
            if(!Game.rail.shut[FMath::Clamp(L.Gate,0,CrossingCount-1)] || (Stroke+L.Side)%2) continue;
            const double Far=FVector::Dist(L.At,EyeM);
            if(Far>700.) continue;
            const double Facing=FVector::DotProduct(L.Facing,(EyeM-L.At).GetSafeNormal());
            Spark(L.At,.32+Far*.003,FLinearColor(1.f,.1f,.04f,float((.55+.4*Lit)*Ease(-.3,.3,Facing))));
        }
    }
    // The lighthouse sweeps two beams over the harbour whenever it is dark or misty.
    const double Sweep2=FMath::Max3(Lit,W.mist*.8,Plek.Flash*.9);
    if(Sweep2>.05) {
        const FVector Lamp(-247.,382.,33.4);
        const double Far=FVector::Dist(Lamp,EyeM);
        if(Far<2600.) for(int k=0;k<2;k++) {
            const double Angle=T*.62+k*PI;
            const FVector Out(FMath::Cos(Angle),FMath::Sin(Angle),-.012);
            const FVector End=Lamp+Out*460.;
            const FVector Across=FVector::CrossProduct(Out,EyeM-Lamp).GetSafeNormal();
            const double Along=FMath::Clamp(FVector::DotProduct(EyeM-Lamp,Out),0.,460.);
            const double Beside=FVector::Dist(EyeM,Lamp+Out*Along);
            const float Strength=float(Sweep2*(.034+.12*W.mist)*Ease(12.,70.,Beside));
            H.Shine.Quad(Lamp-Across*.7,Lamp+Across*.7,End+Across*8.,End-Across*8.,
                FLinearColor(1.f,.93f,.74f,Strength),FLinearColor(1.f,.93f,.74f,0.f),Mask::Trail);
            // A flare when a beam swings past the camera.
            const double Facing=FVector::DotProduct(Out,(EyeM-Lamp).GetSafeNormal());
            if(Facing>.9) Spark(Lamp,(2.+Far*.02)*Ease(.9,1.,Facing),FLinearColor(1.f,.92f,.7f,float(Sweep2*.9)));
        }
        Spark(Lamp,1.6+Far*.006,FLinearColor(1.f,.85f,.5f,float(Sweep2*.7)));
    }

    // Falling stars on clear nights, and glow-worms that come to him.
    NightWonders(Dt,Dark*(1.-Ease(.3,.7,W.cover)));

    // Fireworks have a place of their own: IslandVuurwerk.cpp.
    AnimateVuurwerk(Dt,Dark);

    // The volcano smokes all day and glows at night, and the platform burns off its flame.
    {
        VulkaanLeeft(Dt,Dark);      // IslandVulkaan.cpp
        // The waterfall: white water racing down, and spray where it lands.
        const double Lip=FMath::Max(0.,Terrain(FallX+6.,FallY));
        const FVector Brink(FallX-4.,FallY,Lip-1.), Pool(FallX-18.,FallY,0.);
        if(FVector::Dist(Brink,EyeM)<2400.) {
            for(int i=0;i<30;i++) {
                const double Life=FMath::Frac(T*.62+Scatter(uint32(i)*11u+5u));
                const double Drop=Life*Life;
                const FVector At=FMath::Lerp(Brink,Pool,Drop)+FVector(-5.*FMath::Sin(Life*PI)*(1.-Life),(Scatter(uint32(i)*11u+6u)-.5)*9.,0.);
                const float Bright=float(.75+.25*Day);
                const FLinearColor Foam(Bright,Bright,Bright,float(.30*FMath::Min(1.,Life*6.)*FMath::Min(1.,(1.-Life)*3.)));
                const FVector X=Right*(1.6+Life*1.4), Y=Up*(2.6+Life*3.);
                H.Rain.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Foam,Foam,Mask::Smoke);
            }
            for(int i=0;i<10;i++) {
                const double Life=FMath::Frac(T*.21+i/10.);
                const double Swing=Scatter(uint32(i)*13u+2u)*2.*PI;
                const FVector At=Pool+FVector(-2.-5.*Life*FMath::Abs(FMath::Cos(Swing)),FMath::Sin(Swing)*(4.+6.*Life),.6+Life*8.);
                const float Bright=float(.7+.3*Day);
                const FLinearColor Spray(Bright,Bright,Bright,float(.15*FMath::Sin(Life*PI)));
                const FVector X=Right*(3.+Life*6.), Y=Up*(3.+Life*6.);
                H.Rain.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Spray,Spray,Mask::Smoke);
            }
        }
        const FVector Flame(RigX-12.3,RigY-8.8,RigDeck+24.4); const double Tall=Game.werf.redding.Flame();
        const double Off=FVector::Dist(Flame,EyeM);
        if(Off<3600.) {
            const double Flicker=.8+.2*FMath::Sin(T*23.)+.1*FMath::Sin(T*41.);
            Spark(Flame,(3.2+Off*.006)*Flicker*(.5+.5*Tall),FLinearColor(1.f,.6f,.14f,float(.55+.4*Dark)));
            Spark(Flame+FVector(0.,0.,3.*Tall),(1.8+Off*.003)*Flicker*(.5+.5*Tall),FLinearColor(1.f,.9f,.5f,.8f));
        }
    }
    H.Rain.Flush();
    H.Shine.Flush();
}

void AIslandPilot::Flare(const FVector& At,const FLinearColor& Tint,double Power,double Reach,double Life)
{
    auto& Pool=Heavens.Flares;
    if(Pool.Num()>=Heavens.Sparks) Pool.RemoveAt(0);
    Pool.Add({At,Tint,Game.time,Life,Power*Tune(TEXT("flare"),.35),Reach});
}

// The colours of the whole picture follow the hour: crisp by day, golden in the evening,
// deep blue at night, with the exposure of an eye that got used to the dark.
void AIslandPilot::Grade(double Dt,double Day,double Dark,double Low,double Dusk)
{
    auto& Look=Camera->PostProcessSettings;
    const Weather& W=Game.weather;
    const double Dull=FMath::Max(W.rain,W.mist);
    // The camera is a good one: bright things keep their texture, the shaded side keeps its colour, and what is
    // left of the contrast is laid on softly. Day, evening and night each have their own hand.
    const double Hazy=FMath::Max(W.mist,.7*W.rain);
    Look.ColorContrast=FVector4(1.,1.,1.,Tune(TEXT("contrast"),1.06)+.03*Hazy+.05*Ease(.68,1.,W.rain)-.03*Dark);
    Look.ColorSaturation=FVector4(1.,1.,1.,Tune(TEXT("colour"),1.2)-.1*Dull-.1*Dark);
    const FLinearColor Gain=Blend(Blend(FLinearColor(1.015f,1.f,.985f),FLinearColor(1.05f,1.f,.93f),Low),FLinearColor(.98f,1.f,1.05f),Dark);
    Look.ColorGain=FVector4(Gain.R,Gain.G,Gain.B,1.);
    Look.ColorOffsetShadows=FVector4(0.,.0008,.0035+.003*Dark,0.);
    Look.BloomIntensity=float(Tune(TEXT("bloom"),.42)+.3*Dark+.16*Low);
    Look.VignetteIntensity=float(.16+.1*Dark);
    Look.LensFlareIntensity=0.f;
    Look.LocalExposureHighlightContrastScale=float(Tune(TEXT("holdhigh"),.72)-.06*Dark);
    Look.LocalExposureShadowContrastScale=float(FMath::Lerp(Tune(TEXT("holdlow"),.74),Tune(TEXT("holdnight"),.92),Dark));
    Look.LocalExposureDetailStrength=float(Tune(TEXT("holdfine"),1.12));
    Look.FilmSlope=float(Tune(TEXT("slope"),.88)); Look.FilmToe=float(Tune(TEXT("toe"),.52)); Look.FilmShoulder=float(Tune(TEXT("shoulder"),.29)); Look.FilmWhiteClip=float(Tune(TEXT("whiteclip"),.04));
    Look.LumenSkylightLeaking=float(Tune(TEXT("leak"),.5));
    Look.LumenDiffuseColorBoost=float(Tune(TEXT("boost"),1.6));
    Look.AutoExposureBias=float((Tune(TEXT("day"),.0)-.24*FMath::Max(Heavens.Frost,W.white)*Day)*(1.-Dark)+Tune(TEXT("night"),.05)*Dark+.12*Dull*Day+Tune(TEXT("rainbias"),.55)*W.rain*(1.-Ease(.68,1.,W.rain))*Day+Tune(TEXT("duskbias"),-.15)*Dusk+Tune(TEXT("gapbias"),-.1)*Ease(.08,-.04,W.Sun())*Ease(-.24,-.1,W.Sun())+Tune(TEXT("lowbias"),.1)*Low+Tune(TEXT("gale"),-.42)*Ease(.68,1.,W.rain)*Day+Tune(TEXT("mistbias"),.2)*W.mist*Day+Tune(TEXT("borebias"),.7)*Heavens.Bore);
}

// A small pool of real lights goes to whatever is nearest. Every light fades out before
// it is handed on, so none of them ever blinks.
void AIslandPilot::UpdateLights(double Dt,double Lit)
{
    auto& H=Heavens;
    const double T=Game.time;
    const FVector EyeM=Camera->GetComponentLocation()*.01, Ahead=Camera->GetForwardVector();
    // The camera opens up after sunset. Lamps step back as much, or white cars would burn out under them.
    const double Soft=FMath::Min(1.,FMath::Pow(2.,.2-double(Camera->PostProcessSettings.AutoExposureBias)));
    // What matters is what he looks at: places behind the camera count as further away.
    const auto Weight=[&](const FVector& At) {
        const FVector To=At-EyeM;
        const double Far=To.Size();
        return Far*(1.35-.35*FVector::DotProduct(To,Ahead)/FMath::Max(1.,Far));
    };
    struct FNear { double Range; int Index; };
    TArray<FNear> Near;
    const auto Pick=[&](int Want,double& Edge) {
        Near.Sort([](const FNear& A,const FNear& B) { return A.Range<B.Range; });
        Edge=Near.Num()>Want?Near[Want].Range:1.e9;
        if(Near.Num()>Want) Near.SetNum(Want,EAllowShrinking::No);
    };
    double Edge=0.;
    for(int i=0;i<Lanterns.Num();i++) {
        if((Lit<=.02 && !Lanterns[i].bDay) || Lanterns[i].Power<=0.f || Wreck.Unlit(i)) continue;
        const double Range=Weight(Lanterns[i].At);
        if(Range<(Lit>.02?420.:130.)) Near.Add({Range,i});
    }
    // In a railway tunnel hang lamps of its own, day and night (IslandLight.cpp). They have an index below zero.
    const TArray<FRay>& Under=TunnelLamps();
    if(H.Bore>.01) for(int i=0;i<Under.Num();i++) if(const double Range=Weight(Under[i].Origin); Range<130.) Near.Add({Range,-1-i});
    // The first few throw shadows. Not in a tunnel: there the train would throw its own over the vault, a new one at every lamp.
    const int Skip=H.Bore>.01 || Lit<=.02?H.Shadowed:0;       // nor by day, when only the lamps in the road tunnels burn
    Pick(H.StreetLights-Skip,Edge);
    Edge=FMath::Min(Edge,420.);
    for(int k=0;k<H.StreetLights;k++) {
        const bool On=k>=Skip && k-Skip<Near.Num();
        H.Street[k]->SetVisibility(On);
        if(!On) continue;
        const int Who=Near[k-Skip].Index; const double Range=Near[k-Skip].Range;
        const FLantern Post=Who<0?FLantern{Under[-1-Who].Origin+FVector(0.,0.,.5),FLinearColor(1.f,.72f,.42f),float(Tune(TEXT("bore"),420.)),.4f}:Lanterns[Who];
        const double Burn=Who<0?H.Bore*Ease(130.,95.,Range):Post.bDay?FMath::Max(Lit,Ease(130.,95.,Range)):Lit;
        H.Street[k]->SetWorldLocationAndRotation((Post.At-FVector(0.,0.,.5))*100.,Who<0?Under[-1-Who].Direction.Rotation():Post.Way.IsZero()?FRotator(-90.,0.,0.):Post.Way.Rotation());
        // White street lamps give warm pools of light: that is what makes the blue of the night around them.
        H.Street[k]->SetLightColor(Post.Tint.B>.72f && Post.Tint.R>.8f?Post.Tint*FLinearColor(1.f,.8f,.54f):Post.Tint);
        H.Street[k]->SetIntensity(float(Tune(TEXT("lamp"),1.)*Post.Power*Burn*Soft*Ease(Edge,Edge*.8,Range)));
    }
    // The beams of the traffic around him.
    Near.Reset();
    if(Lit>.05) for(int i=0;i<Cars.Num();i++) {
        if(Cars[i].Driver<0 || !Cars[i].Root) continue;
        const double Range=Weight(Cars[i].Root->GetComponentLocation()*.01);
        if(Range<260.) Near.Add({Range,i});
    }
    // The engines of the trains light the line ahead of them too (an index below zero is a train).
    const double Glow=FMath::Max(Lit,H.Bore);
    if(Glow>.05) for(int t=0;t<int(Game.rail.trains.size());t++) {
        const Pose C=Game.rail.CarPose(t,0);
        const double Range=Weight(FVector(C.x,C.y,C.z));
        if(Range<320.) Near.Add({Range,-1-t});
    }
    Pick(H.CarLights,Edge);
    Edge=FMath::Min(Edge,320.);
    for(int k=0;k<H.CarLights;k++) {
        const bool On=k<Near.Num();
        H.CarBeam[k]->SetVisibility(On);
        if(!On) continue;
        const int Who=Near[k].Index;
        FTransform Frame;
        FVector At;
        double Power=1100.;
        if(Who<0) {
            const Pose C=Game.rail.CarPose(-1-Who,0);
            Frame=FTransform(FRotator(FMath::RadiansToDegrees(C.pitch),FMath::RadiansToDegrees(C.yaw),0.),FVector(C.x,C.y,C.z)*100.);
            At=Frame.TransformPosition(RailBeam(-1-Who)*100.);
            Power=2600.;
        } else {
            Frame=Cars[Who].Root->GetComponentTransform();
            At=Frame.TransformPosition(FVector(230.,0.,75.));
        }
        H.CarBeam[k]->SetWorldLocationAndRotation(At,Frame.TransformVectorNoScale(FVector(1.,0.,-.11)).Rotation());
        // Whoever drives towards him dips his lights.
        const double Dazzle=Ease(.2,.9,FVector::DotProduct(Frame.GetUnitAxis(EAxis::X),(EyeM-At*.01).GetSafeNormal()));
        // And whoever stands right behind him or in front of him does not burn the picture white: close by the lamps are only parking lights.
        const FVector Gap=FVector(Game.Player().x,Game.Player().y,Game.Player().z+1.)-At*.01;
        const double Close=(Who<0 || (Gap|Frame.GetUnitAxis(EAxis::X))<-3.)?1.:FMath::Lerp(.10,1.,FMath::SmoothStep(5.,16.,Gap.Size()));
        H.CarBeam[k]->SetIntensity(float(Power*Close*(1.-.6*Dazzle)*(Who<0?Glow:Lit)*Soft*Ease(Edge,Edge*.75,Near[k].Range)));
    }
    // His own ride: bright, and the only lamps that throw long moving shadows.
    const bool Deep=Game.Submerged();                 // the submarine has its lamps on by day too: it is dark down there
    const bool Beams=(Lit>.05 || Deep) && !bGarage;
    const Model& Ride=Game.Ride();
    const USceneComponent* Body=Rides[Game.active];
    // For people in front of the car he dips his lights: otherwise they burn white, and at night there is nothing of them left to see.
    if(Beams && Body && Game.active!=Foot && !Game.Aloft() && !Deep) {
        const Pose& Own=Game.Player(); const FVector2D Way(FMath::Cos(Own.yaw),FMath::Sin(Own.yaw)); double Clear=Game.stadion.OnPitch(Own.x,Own.y)?.3:1.;            // under the lamps of the stadium he needs no light of his own: it burned the players white
        for(const FFolk& One:Folk) {
            const FVector2D Off=One.Spot-FVector2D(Own.x,Own.y); if(Off.SizeSquared()>484.) continue;
            const double Along=Off|Way,Side=FMath::Abs(Off^Way),Gap=Along-Ride.length*.5;
            if(Gap>0. && Side<1.4+.55*Gap && FMath::Abs(One.Height-Own.z)<4.) Clear=FMath::Min(Clear,FMath::Lerp(.05,1.,FMath::Square(FMath::Clamp((Gap-.5)/17.,0.,1.))));
        }
        H.Dipped=FMath::FInterpTo(H.Dipped,Clear,Dt,Clear<H.Dipped?7.:2.5); if(Dt<=0.) H.Dipped=Clear;
    } else if(Beams && Body && Game.active==Foot) {
        // His own torch, close to a wall or a rock: it burned a white hole in it. The nearer, the softer (mooi).
        const Pose& Own=Game.Player(); double Room=3.6;      // on the pitch and on the square before the stadium the lamps do it: there his torch burned whoever stood before him white
        for(double D:{.5,.9,1.4,2.,2.7}) { const double X=Own.x+FMath::Cos(Own.yaw)*(D+.3),Y=Own.y+FMath::Sin(Own.yaw)*(D+.3),Z=Own.z+1.25-.2*D; if(Terrain(X,Y)>Z || Game.Hits(Own,X,Y,Z,.1)) { Room=D; break; } }
        const double Clear=FMath::Clamp(FMath::Square(Room/3.2),.07,Game.stadion.OnPitch(Own.x,Own.y)?.12:Own.x>at::SX(656.7) && Own.x<at::SX(681.6) && FMath::Abs(Own.y)<78.?.35:1.);
        H.Dipped=Dt<=0.?Clear:FMath::FInterpTo(H.Dipped,Clear,Dt,Clear<H.Dipped?7.:3.);
    } else H.Dipped=1.;
    for(int k=0;k<2;k++) {
        H.Headlight[k]->SetVisibility(Beams && Body);
        if(!Beams || !Body) continue;
        const bool Walking=Game.active==Foot;
        const FTransform Frame=Body->GetComponentTransform();
        const double Reach=Walking?.3:Ride.length*.5+.1, Out=Walking?.0:Ride.width*.3*(k?1.:-1.);
        const double Lift=Walking?1.25:Game.Aloft()?.3:Deep?1.5:.72;
        FVector At=Frame.TransformPosition(FVector(Reach,Out,Lift)*100.);
        FVector Aim=Frame.TransformVectorNoScale(FVector(1.,(k?.035:-.035),Walking?-.2:Game.Aloft()?-.3:Deep?-.22:-.06));
        double Glare=Walking?(k?0.:260.):Game.Aloft()?9000.:3400.;
        if(Game.fair.Busy()) Glare=FairBeam(k,At,Aim);           // on a ride of the fair: the eyes of the dragon, or nothing
        if(Game.pencil.Busy()) Glare=PenShow->Beam(k,At,Aim);
        H.Headlight[k]->SetWorldLocationAndRotation(At,Aim.Rotation());
        H.Headlight[k]->SetIntensity(Deep?26000.f:float(Glare*Lit*Soft*H.Dipped));
    }
    // Sirens light up the whole street, in the colour and the beat of the lamps on the roof (AnimateEffects).
    const bool Hosing=Game.active!=Foot && Game.Ride().trick==Trick::Hose;
    for(int k=0;k<2;k++) {
        const bool On=Game.siren && Body && !bGarage;
        H.Blue[k]->SetVisibility(On);
        if(!On) continue;
        const FTransform Frame=Body->GetComponentTransform();
        H.Blue[k]->SetWorldLocation(Frame.TransformPosition(FVector(0.,k?70.:-70.,float(Game.Aloft()?-60.:330.))));
        H.Blue[k]->SetLightColor(k && Hosing?FLinearColor(1.f,.06f,.04f):FLinearColor(.08f,.2f,1.f));
        const double Beat=FMath::Frac(Game.time*2.6+k*.5);
        H.Blue[k]->SetIntensity(float(FMath::Clamp((.46-Beat)*5.,0.,1.)*(240.+1500.*Lit)));
    }
    // Coloured lights of the fair and the squares.
    Near.Reset();
    if(Lit>.05) for(int i=0;i<Galas.Num();i++) {
        const double Range=Weight(Galas[i].At);
        if(Range<650.) Near.Add({Range,i});
    }
    Pick(H.Party,Edge);
    Edge=FMath::Min(Edge,650.);
    for(int k=0;k<H.Party;k++) {
        const bool On=k<Near.Num();
        H.Festive[k]->SetVisibility(On);
        if(!On) continue;
        const FGala& Gala=Galas[Near[k].Index];
        FLinearColor Tint=Gala.Tint;
        if(Gala.Beat) {
            // A party lamp: it slides from colour to colour.
            const double Hue=FMath::Frac(T*.13*Gala.Beat+Near[k].Index*.17);
            Tint=FLinearColor(float(Hue*360.),.85f,1.f).HSVToLinearRGB();
        }
        H.Festive[k]->SetWorldLocation(Gala.At*100.);
        H.Festive[k]->SetLightColor(Tint);
        H.Festive[k]->SetAttenuationRadius(Gala.Reach*100.f);
        H.Festive[k]->SetIntensity(float(Gala.Power*Lit*Soft*Ease(Edge,Edge*.8,Near[k].Range)));
    }
    const double Crater=FVector::Dist(EyeM,FVector(VolcanoX,VolcanoY,LavaHeight));
    H.Lava->SetVisibility(Crater<3000.);
    H.Lava->SetIntensity(float((2200.+9000.*Lit)*(.5+.6*Vuur.Berg.Glow)*(.9+.06*FMath::Sin(T*3.1)+.04*FMath::Sin(T*7.7))));
    // Bursts of light, brightest at the first moment.
    for(int k=H.Flares.Num()-1;k>=0;k--) if(T-H.Flares[k].Born>H.Flares[k].Life || T<H.Flares[k].Born) H.Flares.RemoveAt(k);
    for(int k=0;k<H.Sparks;k++) {
        const bool On=k<H.Flares.Num();
        H.Burst[k]->SetVisibility(On);
        if(!On) continue;
        const auto& F=H.Flares[k];
        const double Age=(T-F.Born)/F.Life;
        H.Burst[k]->SetWorldLocation(F.At*100.);
        H.Burst[k]->SetLightColor(F.Tint);
        H.Burst[k]->SetAttenuationRadius(float(F.Reach*100.));
        H.Burst[k]->SetIntensity(float(F.Power*FMath::Square(1.-Age)*FMath::Min(1.,.35+Age*14.)));
    }
}

uint8 AIslandPilot::GroundAt(double X,double Y) const
{
    const int I=int(X/CoverCell+CoverW/2), J=int(Y/CoverCell+CoverH/2);
    const uint8 C=I<0||J<0||I>=CoverW||J>=CoverH||Cover.IsEmpty()?0:Cover[J*CoverW+I];
    return C&8?C|3:C;
}
bool AIslandPilot::Tended(double X,double Y) const
{
    const int I=int(X/CoverCell+CoverW/2), J=int(Y/CoverCell+CoverH/2);
    return I>=0 && J>=0 && I<CoverW && J<CoverH && !Cover.IsEmpty() && (Cover[J*CoverW+I]&11)==8;
}

// Pictures of the sky at set times and in every kind of weather, for judging the look
// without playing for a quarter of an hour. Runs instead of the route with -IslandSkies.
bool AIslandPilot::TestSkies(Control& Input,bool First,double Frame)
{
    // How long a picture takes, for real: the clock on the wall, and the graphics card alone.
    static double Wall=0., Spent=0., Cards=0.; static int Frames=0;
    const double Tick=FPlatformTime::Seconds();
    if(First) { Spent=Cards=0.; Frames=0; }
    else if(TestTimer>1.2) { Spent+=Tick-Wall; Cards+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); Frames++; }
    Wall=Tick;
    const auto Pace=[&] { return FString::Printf(TEXT("frame %.1f ms card %.1f ms"),1000.*Spent/FMath::Max(1,Frames),Cards/FMath::Max(1,Frames)); };
    FString List;
    if(FParse::Value(FCommandLine::Get(),TEXT("IslandShots="),List)) {
        // Pictures from a list, one per line: name, hour, weather 0-4, eye x y z, aim x y z.
        // Heights are above the ground. Optional: the travel card to visit first, and seconds to wait.
        static TArray<FString> Lines;
        if(!Lines.Num()) FFileHelper::LoadFileToStringArray(Lines,*List);
        while(TestStage<Lines.Num() && Lines[TestStage].TrimStartAndEnd().IsEmpty()) TestStage++;
        if(TestStage>=Lines.Num()) {
            UE_LOG(LogTemp,Display,TEXT("ISLAND_SHOTS %d"),TestStage);
            FPlatformMisc::RequestExit(false);
            return true;
        }
        TArray<FString> Cells;
        Lines[TestStage].ParseIntoArray(Cells,TEXT(","),false);
        const auto Cell=[&](int i,double Else) { return Cells.IsValidIndex(i) && !Cells[i].Contains(TEXT("=")) && !Cells[i].TrimStartAndEnd().IsEmpty()?FCString::Atod(*Cells[i]):Else; };
        const double Hour=Cell(1,12.);
        const bool Keep=Lines[TestStage].Contains(TEXT("keep="));      // goes on where the line before it stopped
        if(First) {
            if(!Keep) Tuned.Reset();
            for(const FString& Each:Cells) { FString Key,Value; if(!Each.Split(TEXT("="),&Key,&Value)) continue;
                Tuned.Add(Key.TrimStartAndEnd(),FCString::Atod(*Value));
                if(auto* Dial=IConsoleManager::Get().FindConsoleVariable(*Key.TrimStartAndEnd())) Dial->Set(*Value,ECVF_SetByConsole); }
            VerteKnoppen(Tuned);
        }
        if(First && !Keep) {
            KerstCalendar();                                           // winter or not first: the snow that lies there goes with it
            Game.weather.Set(Climate(int(Cell(2,0.))),Hour);
            const FVector Eye(Cell(3,0.),Cell(4,0.),0.), Aim(Cell(6,0.),Cell(7,0.),0.);
            const auto Up=[](const FVector& At,double Z) { return FVector(At.X,At.Y,FMath::Max(0.,Surface(At.X,At.Y))+Z); };
            bPhoto=Cells.Num()>8 && !Cells[3].TrimStartAndEnd().IsEmpty();
            if(const int Card=int(Cell(9,-1.)); Card>=0) Game.Travel(Card);
            else {
                // He stands right behind the photographer, so the world around is awake.
                Game.active=Foot; Game.Recover();
                const FVector Back=(Eye-Aim).GetSafeNormal2D()*6.;
                Game.fleet[Foot]={Eye.X+Back.X,Eye.Y+Back.Y,FMath::Max(0.,Surface(Eye.X+Back.X,Eye.Y+Back.Y)),FMath::Atan2(-Back.Y,-Back.X)};
            }
            PhotoEye=Up(Eye,Cell(5,2.))*100.; PhotoAim=Up(Aim,Cell(8,2.))*100.;
            ViewYaw=Game.Player().yaw;
            UpdateWorld(0.);
            // garage=12 shows that ride in the showroom instead.
            if(bGarage) BrowseGarage(0.,0,0,false,false,true);
            if(const int Slot=int(Tune(TEXT("garage"),-1.)); Slot>=0 && Shelf.IsValidIndex(Slot)) { bPhoto=false; OpenGarage(); ShelfIndex=Slot; }
        }
        StageShot(Input,First,[](const TCHAR* Key,double Else) { return Tune(Key,Else); });
        // Straight from the project skins and ground are still being made when he arrives (black, or a chessboard): a picture waits for them.
        const auto Passes=[&](double T) { return TestTimer>=T && TestTimer-Frame<T; };
        if(Passes(.2) || (!Tuned.Contains(TEXT("act")) && Passes(1.))) Unmade();
        if(!bFilm && !Tuned.Contains(TEXT("clock"))) Game.weather.hour=Hour;      // clock=1: the sun goes on, as in the game
        if(Tuned.Contains(TEXT("bow"))) { Game.weather.bow=Tune(TEXT("bow"),1.); Game.weather.wet=FMath::Max(Game.weather.wet,.8); }      // just after the rain
        if(Tuned.Contains(TEXT("act"))) {
            // A strip of pictures of one manoeuvre instead of a single one.
            if(!FilmInput(Input,First,Cells)) { TestTimer=0.; TestStage++; }
            return true;
        }
        if(bGarage) BrowseGarage(1./60.,0,0,false,false,false);
        // profile=1 writes in the log what the card spends its time on in this picture.
        if(Tuned.Contains(TEXT("profile")) && TestTimer>2. && TestTimer-Frame<=2.) GEngine->Exec(GetWorld(),TEXT("ProfileGPU"));
        if(TestTimer>Cell(10,2.6)) {
            UE_LOG(LogTemp,Display,TEXT("ISLAND_SHOT %s %s"),*Cells[0],*Pace());
            if(Tuned.Contains(TEXT("summon"))) {
                const Pose& Here=Game.Player();
                UE_LOG(LogTemp,Display,TEXT("ISLAND_FRAMING %s at %.1f %.1f z%.1f boom %.2f of %.1f crane %.2f"),
                    *Cells[0],Here.x,Here.y,Here.z,Chase.arm,Chase.range,Chase.crane);
            }
            Capture(Cells[0]);
            TestTimer=0.; TestStage++;
        }
        return true;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("IslandTour"))) {
        // A tour of the far corners instead: each one on arrival and from the air.
        // `Trip` says where to go. With `Eye` set the picture is taken from there, looking at `Aim`, without the dashboard.
        struct FStop { const TCHAR* Name; int Trip; double Hour; FVector Eye, Aim; };
        const auto Up=[](double X,double Y,double Z) { return FVector(X,Y,FMath::Max(0.,Terrain(X,Y))+Z); };
        const FVector None=FVector::ZeroVector;
        constexpr auto Towers=island::wijk::Place("nieuw/hart"),Harbour=island::wijk::Place("oud/Markt"),Skid=island::wijk::Place("slippen");
        const FStop Stops[]={
            {TEXT("card-00"),0,10.,Up(at::VX(-530.),at::VY(-26.),9.),Up(at::VX(-430.),at::VY(0.),8.)},
            {TEXT("card-01"),1,10.,Up(at::VX(-110.),at::VY(44.),16.),Up(at::VX(-230.),at::VY(-30.),4.)},
            {TEXT("card-02"),2,11.,Up(-474.,112.,16.),Up(-398.,190.,3.)},
            {TEXT("card-03"),3,10.,Up(860.,-140.,22.),Up(1000.,-90.,14.)},
            {TEXT("card-04"),4,16.,Up(Towers.x-430.,Towers.y+360.,70.),Up(Towers.x,Towers.y,50.)},
            {TEXT("card-05"),5,10.,Up(FarmX-80.,FarmY-190.,30.),Up(FarmX-30.,FarmY-390.,40.)},
            {TEXT("card-06"),6,11.,Up(Lakes[0].x+34.,Lakes[0].y+402.,18.),Up(Lakes[0].x-14.,Lakes[0].y+290.,0.)},
            {TEXT("card-07"),7,11.,Up(Lakes[1].x+52.,Lakes[1].y-430.,18.),Up(Lakes[1].x-4.,Lakes[1].y-330.,0.)},
            {TEXT("card-08"),8,16.,Up(Harbour.x-190.,Harbour.y-260.,40.),Up(Harbour.x,Harbour.y,4.)},
            {TEXT("card-09"),9,10.,Up(at::SX(612.),at::SY(-46.),58.),Up(at::SX(772.),at::SY(4.),0.)},
            {TEXT("card-10"),10,11.,Up(Skid.x-10.,Skid.y-7.,2.6),Up(Skid.x,Skid.y,1.2)},
            {TEXT("tour-11-kermis"),11,11.,None,None},{TEXT("card-11"),11,11.,Up(at::KX(-585.),at::KY(6.),26.),Up(at::KX(-607.),at::KY(125.),15.)},
            {TEXT("tour-12-boerderij"),12,11.,None,None},{TEXT("card-12"),12,11.,Up(FarmX+150.,FarmY+178.,46.),Up(FarmX-30.,FarmY-30.,6.)},
            {TEXT("tour-13-strand"),13,14.,None,None},{TEXT("card-13"),13,14.,Up(BeachX-78.,BeachY+62.,26.),Up(BeachX+14.,BeachY+26.,2.)},
            {TEXT("tour-14-circuit"),14,10.,None,None},{TEXT("card-14"),14,10.,Up(CircuitX+105.,CircuitY+40.,34.),Up(CircuitX-28.,CircuitY+120.,5.)},
            {TEXT("tour-15-vulkaan"),15,16.,None,None},{TEXT("card-15"),15,16.,FVector(VolcanoX-430.,VolcanoY-390.,120.),FVector(VolcanoX,VolcanoY,62.)},
            {TEXT("tour-15-vulkaan-nacht"),15,22.5,FVector(VolcanoX-400.,VolcanoY-360.,150.),FVector(VolcanoX,VolcanoY,70.)},
            {TEXT("tour-16-schateiland"),16,12.,None,None},{TEXT("card-16"),16,12.,FVector(TreasureX+176.,TreasureY-34.,15.),FVector(TreasureX+126.,TreasureY+28.,13.)},
            {TEXT("tour-17-kasteel"),17,15.,None,None},{TEXT("card-17"),17,15.,FVector(CastleX+70.,CastleY-170.,48.),FVector(CastleX,CastleY,12.)},
            {TEXT("tour-18-booreiland"),18,13.,None,None},{TEXT("card-18"),18,13.,FVector(RigX+125.,RigY-105.,58.),FVector(RigX,RigY,34.)},
            {TEXT("tour-19-megasprong"),19,9.5,None,None},{TEXT("card-19"),19,9.5,Up(SummitX-100.,SummitY-36.,22.),Up(SummitX+20.,SummitY-2.,6.)},
            {TEXT("tour-20-dorp"),20,10.5,None,None},{TEXT("card-20"),20,10.5,Up(VillageX+82.,VillageY+112.,42.),Up(VillageX,VillageY,9.)},
            {TEXT("tour-20-dorp-kerk"),20,17.5,Up(VillageX-46.,VillageY+13.,3.4),Up(VillageX,VillageY,13.)},
            {TEXT("tour-20-dorp-nacht"),20,22.,Up(VillageX+22.,VillageY+30.,7.),Up(VillageX-3.,VillageY-2.,11.)},
            {TEXT("tour-20-dorp-trein"),20,10.5,FVector(0.,0.,-1.),None},
            {TEXT("tour-21-waterval"),21,13.,None,None},{TEXT("card-21"),21,13.,FVector(FallX-118.,FallY-98.,22.),FVector(FallX-12.,FallY+6.,31.)},
            {TEXT("tour-21-waterval-boven"),21,13.,Up(FallX+78.,FallY-20.,9.),Up(FallX,FallY,1.)},
            {TEXT("tour-22-raketbasis"),22,11.,None,None},{TEXT("card-22"),22,11.,Up(RocketX-150.,RocketY-78.,12.),Up(RocketX,RocketY,44.)},
            {TEXT("tour-22-raketbasis-nacht"),22,22.,Up(RocketX-186.,RocketY-104.,12.),Up(RocketX,RocketY,40.)},
            {TEXT("tour-23-haven"),23,11.,None,None},{TEXT("card-23"),23,11.,Up(PortX-146.,PortY-175.,50.),Up(PortX-20.,PortY,14.)},
            {TEXT("tour-23-haven-nacht"),23,22.,Up(PortX-146.,PortY-175.,50.),Up(PortX-20.,PortY,14.)},
            {TEXT("tour-24-oude-stad"),24,11.,None,None},{TEXT("card-24"),24,11.,Up(TownX+10.,TownY-35.,13.),Up(TownX,TownY+45.,13.)},
            {TEXT("tour-24-oude-stad-nacht"),24,21.5,Up(TownX+34.,TownY-18.,3.),Up(TownX-16.,TownY+14.,5.)},
            {TEXT("tour-25-goudstad"),25,14.,None,None},{TEXT("card-25"),25,14.,Up(WestX-124.,WestY-26.,22.),Up(WestX-30.,WestY+4.,6.)},
            {TEXT("tour-25-goudstad-nacht"),25,20.5,Up(WestX-70.,WestY+2.,3.),Up(WestX+20.,WestY+4.,5.)},
            {TEXT("tour-26-winterdorp"),26,12.,None,None},{TEXT("card-26"),26,21.5,Up(WinterX-4.,WinterY+74.,20.),Up(WinterX+4.,WinterY,9.)},
            {TEXT("tour-27-boemterrein"),27,12.,None,None},{TEXT("card-27"),27,12.,Up(BoomX+26.,BoomY-104.,20.),Up(BoomX-2.,BoomY-8.,5.)}};
        constexpr int Total=int(sizeof(Stops)/sizeof(Stops[0]));
        if(TestStage>=Total) {
            UE_LOG(LogTemp,Display,TEXT("ISLAND_TOUR %d"),TestStage);
            FPlatformMisc::RequestExit(false);
            return true;
        }
        const FStop& Stop=Stops[TestStage];
        if(First) {
            Game.weather.Set(Climate::Sunny,Stop.Hour);
            Game.Travel(Stop.Trip);
            if(Stop.Trip==22) { Game.space.stage=Spaceport::Waiting; Game.space.clock=60.; Game.space.height=Game.space.speed=0.; }
            ViewYaw=Game.Player().yaw;
            bPhoto=!Stop.Eye.IsZero();
            PhotoEye=Stop.Eye*100.; PhotoAim=Stop.Aim*100.;
            UpdateWorld(0.);
        }
        Game.weather.hour=Stop.Hour;
        if(TestTimer<1.2) Unmade();      // these pictures end up on the map: nothing grey on them
        if(Stop.Eye.Z<0. && Wagons.Num()>1) {
            // Beside the track, a little ahead of the train.
            PhotoAim=Wagons[1]->GetRelativeLocation()+FVector(0.,0.,160.);
            const FVector Out=(PhotoAim-FVector(VillageX,VillageY,0.)*100.).GetSafeNormal2D();
            PhotoEye=PhotoAim+Out*1400.+FVector(-Out.Y,Out.X,0.)*1100.+FVector(0.,0.,300.);
        }
        if(TestTimer>2.4) {
            const auto& Me=Game.Player();
            UE_LOG(LogTemp,Display,TEXT("ISLAND_STOP %s at %.0f %.0f %.1f ground %.1f %s"),Stop.Name,Me.x,Me.y,Me.z,Terrain(Me.x,Me.y),*Pace());
            Capture(Stop.Name);
            TestTimer=0.; TestStage++;
        }
        return true;
    }
    struct FView { const TCHAR* Name; Climate Kind; double Hour; int Spot; };
    static const FView Views[]={
        {TEXT("sky-01-ochtend"),Climate::Sunny,9.5,0},{TEXT("sky-02-middag"),Climate::Sunny,13.,1},
        {TEXT("sky-03-bewolkt"),Climate::Cloudy,14.,0},{TEXT("sky-04-regen"),Climate::Rain,15.,1},
        {TEXT("sky-05-onweer"),Climate::Storm,16.,0},{TEXT("sky-06-mist"),Climate::Mist,8.6,6},
        {TEXT("sky-07-zonsondergang"),Climate::Sunny,18.25,2},{TEXT("sky-08-schemer"),Climate::Cloudy,19.2,1},
        {TEXT("sky-09-nacht"),Climate::Sunny,23.,1},{TEXT("sky-10-nachtregen"),Climate::Rain,23.,0},
        {TEXT("sky-11-regenboog"),Climate::Sunny,13.9,5},{TEXT("sky-12-lucht"),Climate::Sunny,10.,3},
        {TEXT("sky-13-nachtvlucht"),Climate::Sunny,22.5,3},{TEXT("sky-14-stormvlucht"),Climate::Storm,15.,3},
        {TEXT("sky-15-kermis"),Climate::Sunny,1.,4},{TEXT("sky-16-ochtendgloren"),Climate::Sunny,6.6,3},
        {TEXT("sky-17-vuurwerk"),Climate::Sunny,22.,0},{TEXT("sky-18-mistweg"),Climate::Mist,11.,1},
        {TEXT("sky-19-kermis-dag"),Climate::Sunny,10.5,4},{TEXT("sky-20-regenvaart"),Climate::Rain,12.,6}};
    constexpr int Count=int(sizeof(Views)/sizeof(Views[0]));
    if(TestStage>=Count) {
        UE_LOG(LogTemp,Display,TEXT("ISLAND_SKIES %d"),TestStage);
        FPlatformMisc::RequestExit(false);
        return true;
    }
    const FView& View=Views[TestStage];
    Weather& W=Game.weather;
    if(First) {
        W.Set(View.Kind,View.Hour);
        if(TestStage==10) { W.wet=.7; W.bowTime=50.; W.bow=1.; W.bowShown=true; }
        if(TestStage==16) { Game.celebration=2.8; Heavens.NextShell=0.; }
        switch(View.Spot) {
        case 1: Game.active=Striker; Game.Recover(); { constexpr wijk::Stek K=wijk::Place("rijden/nieuw"); Game.fleet[Striker]={K.x,K.y,K.z,K.yaw}; ViewYaw=K.yaw; } break;
        case 2: Game.active=Launch; Game.Recover(); Game.fleet[Launch]={PierX+4.,236.,Afloat,1.5708}; ViewYaw=1.2; break;
        case 3: Game.active=Aircraft; Game.Recover(); Game.fleet[Aircraft]={-340.,-240.,190.,.55,0.,0.,58.,0.};
                Game.airborne=true; ViewYaw=.55; break;
        case 4: Game.active=Rally; Game.Recover(); Game.fleet[Rally]={at::VX(-505.),at::VY(-55.),Ground,2.84}; ViewYaw=2.84; break;
        case 6: Game.active=Launch; Game.Recover(); Game.fleet[Launch]={PierX+4.,236.,Afloat,1.5708}; ViewYaw=1.2; break;
        case 5: Game.active=Rally; Game.Recover(); Game.fleet[Rally]={at::VX(-560.),JumpY,Ground,PI}; ViewYaw=PI; break;
        default: Game.active=Rally; Game.Recover(); Game.fleet[Rally]={at::VX(-610.),JumpY,Ground,0.}; ViewYaw=0.; break;
        }
        UpdateWorld(0.);
    }
    Input.go=View.Spot==3?1.:View.Spot==4||View.Spot==6?0.:.5;
    W.hour=View.Hour;
    // Lightning on cue for the storm pictures.
    if(View.Kind==Climate::Storm && TestTimer>2.9 && TestTimer<=2.9+Frame) W.strike=0.;
    if(View.Kind==Climate::Storm && W.flash>.9 && Heavens.Distance>0.) {
        // Bring the strike in front of the camera for the picture.
        const auto& Me=Game.Player();
        W.boltX=Me.x+FMath::Cos(ViewYaw+.2)*520.; W.boltY=Me.y+FMath::Sin(ViewYaw+.2)*520.;
        Heavens.Bolts=-1; Heavens.Distance=0.;
    }
    if(TestTimer>3.) {
        UE_LOG(LogTemp,Display,TEXT("ISLAND_SKY %s hour %.1f cover %.2f rain %.2f light %.2f bolts %d %s"),
            View.Name,W.hour,W.cover,W.rain,W.Daylight(),W.bolts,*Pace());
        Capture(View.Name);
        TestTimer=0.; TestStage++;
    }
    return true;
}
