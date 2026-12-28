// The fair in motion: trains, horses, chairs and cabins stand where IslandPark.h says they are, children sit in them, and
// whoever is on a ride gets a picture of his own that goes along with it. Nothing here decides anything.
#include "IslandGame.h"
#include "IslandPotloodShow.h"
#include "IslandSpelLens.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace fairshow
{
FTransform Set(double X,double Y,double Z,double Fx,double Fy,double Fz,double Ux,double Uy,double Uz)
{
    return FTransform(FRotationMatrix::MakeFromXZ(FVector(Fx,Fy,Fz),FVector(Ux,Uy,Uz)).ToQuat(),FVector(X,Y,Z)*100.);
}
FTransform Set(const Perched& S) { return Set(S.x,S.y,S.z,S.fx,S.fy,S.fz,S.ux,S.uy,S.uz); }
void Put(USceneComponent* One,const FTransform& At) { if(One) One->SetWorldTransform(At); }
}

FTransform AIslandPilot::FairSeat(int Ride,int Which) const { return fairshow::Set(Game.fair.Place(Park::Ride(Ride),Which)); }

void AIslandPilot::AnimateFair(double Dt)
{
    using P=Park;
    using Mask=EIslandMask;
    using namespace fairshow;
    auto& F=Fair;
    const P& G=Game.fair;
    const double T=Game.time;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const double Far=FVector::Dist2D(Eye,FVector(at::KX(-590.),at::KY(135.),0.));
    AnimateTreats(Dt,Far);
    if(Far>1700. && Dt>0.) { static int Raced=0; Raced=Contest.Active()?3:FMath::Max(0,Raced-1); if((PenShow && PenShow->Crowd()) || Raced) DrawGuests(Dt,Far); return; }        // far from here: only those on his own lines
    auto& R=Effects.Random;
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };

    // ---- De Draak.
    for(int t=0;t<2;t++) {
        const CoasterTrain& Train=G.dragon.trains[t];
        for(int k=0;k<F.Train[t].Num();k++) {
            const TrackPoint Q=DragonAt(Train.Car(k));
            Put(F.Train[t][k],Set(Q.x-Q.ux*Dragon::Heart,Q.y-Q.uy*Dragon::Heart,Q.z-Q.uz*Dragon::Heart,Q.fx,Q.fy,Q.fz,Q.ux,Q.uy,Q.uz));
            if(auto* Bar=F.Bars[t][k]; Bar && F.BarWas[t]!=float(Train.bars)) Bar->SetRelativeRotation(FRotator(-78.*(1.-FMath::SmoothStep(0.,1.,Train.bars)),0.,0.));
        }
        F.BarWas[t]=float(Train.bars);
        // Arms up where it goes down, over or round.
        const Dragon::On Part=DragonPart(Train.s+4.);
        using On=Dragon::On;
        const bool Wild=Train.phase==CoasterTrain::Out && Train.v>9. && (Part==On::Drop || Part==On::Over || Part==On::Hill || Part==On::Loop || Part==On::Hop || Part==On::Cork || Part==On::Splash);
        F.Arms[t]=Approach(F.Arms[t],Wild || (G.on==P::Draak && G.train==t && G.cheer>0.)?1.:0.,Dt*2.6);
        // Through the water: two white wings beside the train, and a mist that stays hanging.
        if(Dt>0. && Far<700. && Part==On::Splash) for(int k=0;k<Dragon::Cars;k+=2) {
            const TrackPoint Q=DragonAt(Train.Car(k)+.6);
            if(Q.z>2.9 || Q.uz<.9 || Q.x<at::KX(-505.) || Q.x>at::KX(-466.)) continue;
            const double Hard=FMath::Clamp(Train.v/24.,.3,1.2);
            for(int i=0;i<(k?3:7);i++) for(double S:{-1.,1.}) {
                const FVector At(Q.x+Any(-1.2,1.2),Q.y+S*Any(.9,1.3),.15);
                const FVector Go(Q.fx*Train.v*Any(.18,.5),S*Any(3.,8.5)*Hard,Any(3.2,9.)*Hard);
                Effects.Emit(At,Go,FLinearColor(.93f,.98f,1.f,.62f),i%3?Mask::Spray:Mask::Foam,Any(.7,1.25),Any(.3,.6),Any(1.1,2.),9.5);
            }
        }
    }
    if(G.dragon.splashes!=F.Splashes) { F.Splashes=G.dragon.splashes; }
    if(G.dragon.flashes!=F.Flashes) {
        F.Flashes=G.dragon.flashes;
        const TrackPoint Q=DragonAt(G.dragon.trains[G.dragon.flashed].Car(0)+9.);
        if(FVector::Dist(Eye,FVector(Q.x,Q.y,Q.z))<160.) { if(G.on==P::Draak && G.dragon.flashed==G.train) F.Snap=1.; Flare(FVector(Q.x+Q.ux*1.5,Q.y+Q.uy*1.5,Q.z+Q.uz*1.5),FLinearColor(1.f,.98f,.94f),G.on==P::Draak?5200.:2600.,34.,.22); }
    }

    // His photograph: in front of the dragon and a little above it, looking back at the front row. The film needs a few
    // frames to get used to the light; the last one stays.
    if(F.Snap>0. && G.on==P::Draak) { F.Snap=0.; F.Rolls=5; F.bHis=true; }
    else if(Far<130. && Dt>0. && !F.bHis && F.Been<5.) {                        // until then: the dragon itself, and once more when all is loaded
        const double Was=F.Been; F.Been+=FMath::Min(Dt,.1);
        if(!F.Camera || (Was<4. && F.Been>=4.)) F.Rolls=8;
    }
    if(F.Rolls>0 && Dt>0. && (!F.bHis || G.on==P::Draak)) {
        F.Rolls--; F.Fresh=0.;
        if(F.bHis) {
            const FTransform His=FairSeat(P::Draak,0);
            const FVector Way=His.GetUnitAxis(EAxis::X),Up=His.GetUnitAxis(EAxis::Z),Side=His.GetUnitAxis(EAxis::Y),Here=His.GetLocation()*.01;
            TakePhoto(Here+Way*6.2+Up*3.1-Side*2.3,Here+Up*.35+Way*.6+Side*.4,44.);
        } else TakePhoto(FVector(at::KX(-606.),at::KY(118.),6.),FVector(at::KX(-580.),at::KY(162.),17.),68.);
    }
    // What a photo costs, for the log: the slowest frame while the camera works, and the slowest just before.
    static double Last=0.,Slowest=0.,Before=0.; static int Shots=0;
    const double Now=FPlatformTime::Seconds(),Took=Last>0.?(Now-Last)*1000.:0.;
    Last=Now;
    if(F.Rolls>0 || (Shots>0 && Shots<9)) { Slowest=FMath::Max(Slowest,Shots?Took:0.); Shots=F.Rolls>0?1:Shots+1; }
    else { if(Shots) UE_LOG(LogTemp,Display,TEXT("ISLAND_PHOTO %s slowest frame %.1f ms, before it %.1f ms"),F.bHis?TEXT("his"):TEXT("dragon"),Slowest,Before); Shots=0; Slowest=0.; Before=FMath::Max(Took,Before*.97); }
    F.Fresh+=Dt;

    // ---- The other rides.
    if(F.Rim) F.Rim->SetWorldRotation(FQuat(FVector::YAxisVector,G.angle[P::Wheel]));
    if(Far<1100. || Dt<=0.) {
        if(F.Turn) F.Turn->SetWorldRotation(FQuat(FVector::ZAxisVector,G.angle[P::Horses]));
        for(int i=0;i<F.Cabins.Num();i++) if(F.Cabins[i]) {
            const double A=i*2.*PI/P::Cabins-G.angle[P::Wheel];
            F.Cabins[i]->SetWorldLocationAndRotation(FVector(P::WheelX+P::WheelR*FMath::Cos(A),P::WheelY,P::Ground+P::WheelHub+P::WheelR*FMath::Sin(A))*100.,FRotator(1.6*FMath::Sin(T*1.1+i*1.7),0.,.8*FMath::Sin(T*.83+i)));
        }
        Put(F.Crown,FTransform(FRotator(1.4*G.rate[P::Swings]*FMath::Sin(T*.8),FMath::RadiansToDegrees(G.angle[P::Swings]),1.4*G.rate[P::Swings]*FMath::Cos(T*.8)),FVector(P::SwingX,P::SwingY,G.Crown())*100.));
        Put(F.Lift,FTransform(FRotator::ZeroRotator,FVector(P::TowerX,P::TowerY,P::Ground+G.high)*100.));
        const double Tip=G.angle[P::Ship];
        Put(F.Hull,Set(P::ShipX,P::ShipY,P::Ground+P::ShipPivot,0.,FMath::Cos(Tip),FMath::Sin(Tip),0.,-FMath::Sin(Tip),FMath::Cos(Tip)));
    }
    if(Far<420. || Dt<=0.) {
        for(int i=0;i<F.Horses.Num();i++) Put(F.Horses[i],Set(G.Place(P::Horses,i)));
        for(int i=0;i<F.Chairs.Num();i++) {
            FTransform At=Set(G.Place(P::Swings,i));
            At.AddToTranslation(At.GetUnitAxis(EAxis::Z)*P::SwingL*100.);
            Put(F.Chairs[i],At);
        }
        for(int i=0;i<F.Bumpers.Num();i++) {
            const Bumper& B=G.cars[size_t(i)];
            Put(F.Bumpers[i],FTransform(FRotator(0.,FMath::RadiansToDegrees(B.yaw),0.),FVector(B.x,B.y,P::Ground+.2)*100.));
            // At the top of its pole it crackles.
            if(Dt>0. && Far<130.) {
                const double Speed=FMath::Sqrt(B.vx*B.vx+B.vy*B.vy);
                const FVector Tip(B.x-.75*FMath::Cos(B.yaw),B.y-.75*FMath::Sin(B.yaw),P::Ground+4.83);
                if(R.FRand()<Dt*(B.spark>0.?70.:Speed>.6?3.:0.)) for(int k=0;k<(B.spark>0.?3:2);k++)
                    Effects.Emit(Tip,FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(-2.2,.2)),FLinearColor(.75f,.9f,1.f,1.f),Mask::Core,Any(.18,.42),Any(.018,.035),-.03,7.);
                if(B.spark>0. && R.FRand()<Dt*7.) Flare(Tip-FVector(0.,0.,.25),FLinearColor(.55f,.78f,1.f),420.,7.,.12);
            }
        }
    }
    // The log ride: three logs that rock a little, foam where they shoot down, and a wall of water on both sides where they land.
    for(int i=0;i<F.Logs.Num();i++) if(Far<700. || Dt<=0.) {
        const FlumeLog& L=G.stream.logs[i];
        const FlumeSpot Q=FlumeLogAt(L.s);
        const double Rock=.022*FMath::Sin(T*1.7+i*2.);
        const FVector Side(Q.uy*Q.fz-Q.uz*Q.fy,Q.uz*Q.fx-Q.ux*Q.fz,Q.ux*Q.fy-Q.uy*Q.fx);
        Put(F.Logs[i],Set(Q.x,Q.y,Q.z+.02*FMath::Sin(L.s*2.1+L.clock*1.7),Q.fx,Q.fy,Q.fz,Q.ux+Side.X*Rock,Q.uy+Side.Y*Rock,Q.uz+Side.Z*Rock));
        if(Dt>0. && Far<220. && L.v>4.5 && Q.fz<.05) for(double E:{-1.,1.}) if(R.FRand()<Dt*L.v*7.) {
            const bool Pool=L.s>FlumeMark(3)-1.5;
            const FVector Bow(Q.x+Q.fx*1.7+Side.X*E*.55,Q.y+Q.fy*1.7+Side.Y*E*.55,Q.z+.1);
            Effects.Emit(Bow,FVector(Q.fx*L.v*.55+Side.X*E*Any(1.,3.),Q.fy*L.v*.55+Side.Y*E*Any(1.,3.),(Pool?Any(1.5,4.):Q.fz*L.v*.6+Any(1.,2.6))),FLinearColor(.93f,.98f,1.f,.6f),R.FRand()<.5f?Mask::Spray:Mask::Foam,Any(.4,.8),Any(.12,.26),Any(.5,1.),9.);
        }
    }
    if(G.stream.splashes!=F.Dives) {
        F.Dives=G.stream.splashes;
        const FlumeLog& L=G.stream.logs[G.stream.splashed]; const FlumeSpot Q=FlumeAt(FlumeMark(3)+1.);
        if(Dt>0. && Far<260.) for(int i=0;i<64;i++) {
            const double E=i%2?1.:-1.,Hard=FMath::Clamp(L.v/11.,.4,1.1);
            const FVector From(Q.x+Any(-1.6,1.6),Q.y+E*Any(.6,1.1),P::Ground+.7);
            Effects.Emit(From,FVector(Q.fx*L.v*Any(.15,.7),E*Any(2.,6.5)*Hard,Any(3.,8.6)*Hard),FLinearColor(.93f,.98f,1.f,.65f),i%3?Mask::Spray:Mask::Foam,Any(.8,1.4),Any(.22,.5),Any(.9,1.7),9.5);
        }
        if(G.on==P::Logs && G.train==G.stream.splashed) Lore.Cheered++;
    }
    // Where the waterfall comes down it smokes.
    if(Dt>0. && Far<110. && R.FRand()<Dt*9.) Effects.Emit(FVector(at::KX(-534.7)+Any(-1.1,1.1),at::KY(96.8)+Any(-1.1,1.1),P::Ground+.4),FVector(Any(-.5,.3),Any(-.5,.3),Any(.4,1.3)),FLinearColor(.95f,.99f,1.f,.35f),Mask::Spray,Any(.8,1.4),Any(.2,.4),Any(.8,1.3),.4);
    for(int i=0;i<Flume::Logs;i++) F.Wave[i]=Approach(F.Wave[i],(G.stream.Falls(i) && G.stream.logs[i].v>2.) || (G.on==P::Logs && G.train==i && G.cheer>0.)?1.:0.,Dt*3.4);

    const bool Falls=G.lift==P::Fall && G.sink<-2.;
    F.Arms[2]=Approach(F.Arms[2],Falls || (G.on==P::Tower && G.cheer>0.)?1.:0.,Dt*4.);
    F.Arms[3]=Approach(F.Arms[3],G.cheer>0. && G.on>P::Draak && G.on!=P::Tower && G.on!=P::Logs?1.:0.,Dt*3.);

    // ---- Every now and then somebody lets go of a balloon.
    if(Far<500.) for(int i=0;i<F.Balloons.Num();i++) if(auto* One=F.Balloons[i]) {
        const double Round=46.,A=FMath::Fmod(T+i*Round/F.Balloons.Num(),Round);
        const FRandomStream Luck(i*977+int(T/Round+double(i)/F.Balloons.Num())*131);
        const double X=at::KX(-614.)+Luck.FRandRange(-1.f,28.f),Y=at::KY(80.)+Luck.FRandRange(-10.f,42.f);
        const bool Up=A<40.;
        if(One->IsVisible()!=Up) One->SetVisibility(Up);
        if(Up) One->SetWorldLocationAndRotation(FVector(X+.9*FMath::Sin(A*.5+i)+A*A*.012,Y+.7*FMath::Cos(A*.43),P::Ground+3.6+A*1.45)*100.,FRotator(5.*FMath::Sin(A*1.3),0.,5.*FMath::Cos(A*1.1)));
    }

    // ---- On the stage he dances as soon as he stands still, and everybody claps.
    F.Encore-=Dt;
    if(Game.active==Foot && Dt>0. && !Game.Hauled()) {
        const Pose& He=Game.fleet[Foot];
        const bool On=FMath::Abs(He.x-P::StageX)<4.6 && He.y<P::StageY+.1 && He.y>P::StageY-4.4 && He.z>P::Ground+.7 && He.z<P::Ground+2.2;
        F.Stage=On?F.Stage+Dt:0.;
        if(On && F.Stage>.25 && FMath::Abs(He.speed)<.4) Cast2.Dance=FMath::Max(Cast2.Dance,.35);
        if(On && F.Stage>.6 && F.Encore<=0.) { F.Encore=24.; Lore.Confetti=FMath::Max(Lore.Confetti,1.6); Lore.Cheered++; Sounds.Play(ESound::crowd_cheer,.6); Sounds.Play(ESound::applause_short,.55); Sounds.Play(ESound::drum_fill,.5); }
    }
    // ---- What he did, and what happens round him.
    if(G.boards!=F.Boards) { F.Boards=G.boards; }
    if(G.dragon.stops!=F.Stops) {
        F.Stops=G.dragon.stops;
        if(G.on==P::Draak) { Lore.Confetti=FMath::Max(Lore.Confetti,1.2); Lore.Cheered++; }
    }
    DrawGuests(Dt,Far);
}

// One photograph of the fair, for the golden frame at the station. It is made once, and then it hangs there.
void AIslandPilot::TakePhoto(const FVector& From,const FVector& To,double Wide,UTextureRenderTarget2D* Film1)
{
    auto& F=Fair;
    if(!F.Album) return;
    if(!F.Camera) {
        auto* Film=NewObject<UTextureRenderTarget2D>(this);
        Film->RenderTargetFormat=RTF_RGBA8_SRGB; Film->ClearColor=FLinearColor::Black;
        Film->InitAutoFormat(1024,576); Film->UpdateResourceImmediate(true);
        F.Camera=NewObject<USceneCaptureComponent2D>(this);
        F.Camera->bCaptureEveryFrame=false; F.Camera->bCaptureOnMovement=false; F.Camera->bAlwaysPersistRenderingState=true;
        F.Camera->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR; F.Camera->TextureTarget=Film;
        F.Camera->ShowFlags.SetLumenGlobalIllumination(false); F.Camera->ShowFlags.SetLumenReflections(false);
        F.Camera->ShowFlags.SetMotionBlur(false); F.Camera->ShowFlags.SetVolumetricFog(false); F.Camera->ShowFlags.SetDepthOfField(false);
        F.Camera->RegisterComponent();
        F.Album->SetTextureParameterValue(TEXT("Picture"),Film);
        F.Album->SetScalarParameterValue(TEXT("Day"),1.1f); F.Album->SetScalarParameterValue(TEXT("Dark"),.5f); F.Album->SetScalarParameterValue(TEXT("Rough"),.85f);       // a photo on paper: no lamp, no mirror
    }
    F.Camera->PostProcessSettings=Camera->PostProcessSettings; F.Camera->PostProcessBlendWeight=1.f;
    auto& Look=F.Camera->PostProcessSettings;
    Look.bOverride_AutoExposureSpeedUp=Look.bOverride_AutoExposureSpeedDown=true; Look.AutoExposureSpeedUp=Look.AutoExposureSpeedDown=60.f;
    Look.AutoExposureBias-=float(.9*Game.weather.Night()); Look.BloomIntensity*=.5f;
    // The capture does without bounced light, so its shadows get a little help.
    Look.bOverride_ColorGammaShadows=Look.bOverride_ColorCorrectionShadowsMax=true; Look.ColorGammaShadows=FVector4(1.,1.,1.,1.3); Look.ColorCorrectionShadowsMax=.35f;
    // On a film of its own (the two of them), or on the one that hangs in the golden frame.
    if(!F.Usual) F.Usual=F.Camera->TextureTarget;                 // the album material holds on to it
    F.Camera->TextureTarget=Film1?Film1:F.Usual;
    F.Camera->FOVAngle=float(Wide);
    F.Camera->SetWorldLocationAndRotation(From*100.,(To-From).Rotation());
    F.Camera->CaptureSceneDeferred();
}

// What he got at a counter goes along in his hand, the balloon dances on its string, and the cans fly.
void AIslandPilot::CarryTreats(double Dt)
{
    using K=Treats;
    auto& F=Fair;
    const K& Q=Game.fair.treats;
    const double T=Game.time;
    const Pose& P=Game.fleet[Foot];
    const bool Shows=Game.active==Foot && !Game.Hauled() && !Game.Swimming() && !Game.chute && !Game.skydive && Game.riding<0 && !Game.space.Busy() && !bDress;
    const FVector Me(P.x,P.y,P.z),Way(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.),Side(-Way.Y,Way.X,0.);
    const double Turn=FMath::RadiansToDegrees(P.yaw),Pace=FMath::Abs(P.speed);
    FVector Grip=FVector::ZeroVector,Axis=FVector::UpVector; const bool bGrip=HeroGrip(Grip,Axis);        // his hand as it is drawn (IslandAlive.cpp)
    for(int i=1;i<K::Kinds;i++) if(auto* One=F.Held[i]) {
        const bool On=Shows && int(Q.holds)==i;
        if(One->IsVisible()!=On) One->SetVisibility(On);
        if(!On) continue;
        const double Swing=FMath::Sin(T*FMath::Clamp(3.+Pace*1.6,3.,13.))*FMath::Clamp(Pace*.012,.004,.05);
        if(i==K::Balloon) {
            if(F.Colours.Num()) if(UStaticMesh* Want=F.Colours[Q.shade%F.Colours.Num()]; One->GetStaticMesh()!=Want) One->SetStaticMesh(Want);
            // The wind of his walking pushes it back, and it is slow to follow.
            const FVector2D Aim(-Way.X*FMath::Min(.85,Pace*.10)+.07*FMath::Sin(T*.9),-Way.Y*FMath::Min(.85,Pace*.10)+.07*FMath::Cos(T*.7));
            F.Lean+=(Aim-F.Lean)*FMath::Min(1.,Dt*2.4);
            const FVector Up=FVector(F.Lean.X,F.Lean.Y,1.).GetSafeNormal();
            const FVector Hand=bGrip?Grip*.01:Me+Way*.10+Side*.30+FVector(0.,0.,.64+Swing);
            One->SetWorldLocationAndRotation((Hand+Up*1.35+FVector(0.,0.,.02*FMath::Sin(T*2.1)))*100.,FRotationMatrix::MakeFromZX(Up,Way).ToQuat());
        } else if(i==K::Teddy) {
            if(F.Plush.Num()) if(UStaticMesh* Want=F.Plush[FMath::Clamp(Q.shade,0,F.Plush.Num()-1)]; One->GetStaticMesh()!=Want) One->SetStaticMesh(Want);
            // On his back, looking over his shoulder at whoever walks behind him.
            One->SetWorldLocationAndRotation((Me-Way*.25+FVector(0.,0.,.50+Swing))*100.,FRotator(0.,Turn+180.,0.));
        } else {
            const double Up=F.Bite<.5?.20*FMath::Sin(F.Bite*2.*PI):0.;
            if(bGrip) One->SetWorldLocationAndRotation(Grip-(i==K::Duck?FVector::ZeroVector:Axis*(i==K::Sugar?9.:7.)),FRotationMatrix::MakeFromZX(Axis,Way).ToQuat());
            else One->SetWorldLocationAndRotation((Me+Way*.30+Side*.19+FVector(0.,0.,(i==K::Duck?.72:.66)+Swing+Up))*100.,FRotator(-14.,Turn,0.));
            const double Left=i==K::Duck?1.:.55+.45*Q.left;
            One->SetWorldScale3D(FVector(Left));
        }
    }
    // The ball is in his hand before it flies.
    if(F.Thrown && Q.flies) F.Thrown->SetWorldLocation(HeroBall(FVector(Q.ballX,Q.ballY,Q.ballZ)*100.));
}

void AIslandPilot::AnimateTreats(double Dt,double Far)
{
    using K=Treats;
    using S=ESound;
    auto& F=Fair;
    const K& Q=Game.fair.treats;
    F.Bite+=Dt; F.Won+=Dt;
    const int Now[6]={Q.gifts,Q.bites,Q.throws,Q.clangs,Q.wins,Q.homes};
    const bool Known=F.Given[0]>=0;
    const auto Told=[&](int k) { return Known && Now[k]!=F.Given[k]; };
    if(Told(0)) { Sounds.Play(Q.holds==K::Duck?S::duck_quack:S::magic_sparkle,.4); Sounds.Play(S::pop,.3); }
    if(Told(1)) { F.Bite=0.; if(Sounds.Has(S::hap)) Sounds.Play(S::hap,.5); else Sounds.Play(S::crunch_small,.10,0.,1.9); }
    if(Told(2)) Sounds.Play(S::whoosh,.35,0.,1.3);
    if(Told(3)) { Sounds.Play(S::metal_clank,.55,0.,1.35+.1*(Now[3]%4)); Sounds.Play(S::pins_strike,.22,0.,1.7); }
    if(Told(4)) { F.Won=0.; Sounds.Play(S::fanfare_hero,.45); Sounds.Play(S::kids_yay,.5); Lore.Confetti=FMath::Max(Lore.Confetti,1.6); Lore.Cheered++; Voice.Say(TEXT("kermis_beer"),60.,4.); }
    if(Told(5)) Sounds.Play(S::magic_sparkle,.5);
    FMemory::Memcpy(F.Given,Now,sizeof(Now));

    // The bears he won live in his room.
    if(F.BearsSeen!=Q.bears && Q.holds!=K::Teddy) { F.BearsSeen=Q.bears; for(int i=0;i<F.Bears.Num();i++) if(F.Bears[i]) F.Bears[i]->SetVisibility(i<Q.bears); }

    if(Far>160. && Dt>0.) return;
    if(F.Thrown) {
        if(F.Thrown->IsVisible()!=Q.flies) F.Thrown->SetVisibility(Q.flies);
        if(Q.flies) F.Thrown->SetWorldLocation(FVector(Q.ballX,Q.ballY,Q.ballZ)*100.);
    }
    const int Up=Q.Standing();
    const bool Moves=Up<K::CanCount;
    if(F.Cans && (Moves || F.bCansMove || F.CansSeen<0)) {
        F.CansSeen=Up; F.bCansMove=Moves;
        TArray<FTransform> At; At.Reserve(K::CanCount);
        for(const K::Can& C:Q.cans) At.Add(FTransform(FQuat(FVector(FMath::Cos(C.turn),FMath::Sin(C.turn),0.),C.tip),FVector(C.x,C.y,C.z)*100.));
        F.Cans->BatchUpdateInstancesTransforms(0,At,true,true,true);
    }
}

// In the dark De Draak lights the rails in front of it with its eyes. The other rides have lamps enough.
double AIslandPilot::FairBeam(int Which,FVector& At,FVector& Aim) const
{
    if(Game.fair.on==Park::Logs) return Which?0.:260.;                  // his own lamp shines on the water before him
    if(Game.fair.on!=Park::Draak) return 0.;
    const auto& Train=Fair.Train[Game.fair.train];
    if(!Train.Num() || !Train[0]) return 0.;
    const FTransform Frame=Train[0]->GetComponentTransform();
    At=Frame.TransformPosition(FVector(470.,Which?24.:-24.,120.));
    Aim=Frame.TransformVectorNoScale(FVector(1.,Which?.06:-.06,-.08));
    return 1700.;
}

// The picture while he rides: IslandPark.cpp says where it is taken from, his hand turns it, and it flows in from where the
// camera behind him stood. Getting out goes back the same way (ChaseCamera).
void AIslandPilot::FairCamera(double Dt,const FTransform& Before,double Angle)
{
    auto& F=Fair;
    const bool Fresh=!F.bRiding || F.Seated!=Game.fair.boards;
    if(Fresh) {
        F.bRiding=true; F.Seated=Game.fair.boards; F.In=0.;
        F.From=Before.GetLocation(); F.FromTurn=Before.GetRotation(); F.FromFov=Angle;
        F.HandX=Chase.handX; F.HandY=Chase.handY;
    }
    F.View.Step(Game.fair,Chase.handX-F.HandX,Chase.handY-F.HandY,0,Dt,Fresh);
    F.HandX=Chase.handX; F.HandY=Chase.handY;
    F.In=FMath::Min(1.,F.In+Dt/1.3);
    const double K=F.In*F.In*F.In*(F.In*(F.In*6.-15.)+10.);
    const FVector At=FVector(F.View.x,F.View.y,F.View.z)*100.;
    const FQuat Turn=FRotator(FMath::RadiansToDegrees(F.View.pitch),FMath::RadiansToDegrees(F.View.yaw),FMath::RadiansToDegrees(F.View.roll)).Quaternion();
    Camera->SetWorldLocationAndRotation(FMath::Lerp(F.From,At,K),FQuat::Slerp(F.FromTurn,Turn,K));
    Camera->SetFieldOfView(float(FMath::Lerp(F.FromFov,HalfLens(*this,F.View.fov),K)));
    Camera->PostProcessSettings.MotionBlurAmount=float(.10+.16*FMath::SmoothStep(8.,26.,Game.fair.Pace()));
    ViewYaw=F.View.yaw; ViewPitch=FMath::Clamp(F.View.pitch,-.5,.2);
}

// What the fair sounds like, from where he is.
void AIslandPilot::FairSounds(const Pose& P)
{
    using S=ESound;
    auto& F=Fair;
    const Park& G=Game.fair;
    const FVector Me(P.x,P.y,P.z);
    const double Far=FVector::Dist2D(Me,FVector(at::KX(-590.),at::KY(130.),0.));
    const auto Have=[&](S Which,S Else) { return Sounds.Waves[int(Which)].Num()?Which:Else; };
    const bool Known=F.Heard[0]>=0;
    const double Dt=FMath::Clamp(Game.time-F.HeardAt,0.,.25);
    F.HeardAt=Game.time;
    const auto Pan=[&](double X,double Y) { return FMath::Clamp((Y-P.y)*FMath::Cos(ViewYaw)-(X-P.x)*FMath::Sin(ViewYaw),-40.,40.)/50.; };
    const auto Loud=[&](double X,double Y,double Z,double Reach) { return FMath::Square(FMath::Clamp(1.1-FVector::Dist(FVector(X,Y,Z),Me)/Reach,0.,1.)); };
    int Now[12]={G.dragon.chains,G.dragon.splashes,G.dragon.flashes,G.dragon.stops,G.dragon.leaves,G.boards,G.cheers,G.bangs,G.falls,G.hoots,G.stream.splashes,G.stream.stops};
    const auto Told=[&](int k) { return Known && Now[k]!=F.Heard[k]; };
    if(Far<700.) {
        double Roar=0.,Wind=0.,Pace=0.,Side=0.;
        for(int t=0;t<2;t++) {
            const CoasterTrain& Train=G.dragon.trains[t];
            const TrackPoint Q=DragonAt(Train.s);
            const bool His=G.on==Park::Draak && G.train==t;
            const double Near=His?1.:Loud(Q.x,Q.y,Q.z,130.), V=Train.v;
            const Dragon::On Part=DragonPart(Train.s);
            const double Rolls=Near*FMath::Clamp((V-1.5)/20.,0.,1.);
            if(Rolls>Roar) { Roar=Rolls; Pace=V; Side=His?0.:Pan(Q.x,Q.y); }
            if(His) Wind=FMath::Square(FMath::Clamp(V/27.,0.,1.2));
            // Clack, clack, clack: up the hill.
            if(Part==Dragon::On::Lift && V>.4 && Near>.02) {
                F.Clack[t]+=V*Dt;
                if(F.Clack[t]>.92) { F.Clack[t]=FMath::Fmod(F.Clack[t],.92); Sounds.Play(Have(S::coaster_clack,S::metal_clank),(His?.30:.34)*Near,His?0.:Pan(Q.x,Q.y),Have(S::coaster_clack,S::metal_clank)==S::coaster_clack?1.:1.9); }
            }
            // Children shriek with joy where it goes over the edge.
            const bool Over=Part==Dragon::On::Drop || Part==Dragon::On::Loop || Part==Dragon::On::Cork || Part==Dragon::On::Hill;
            if(Over && Part!=F.Was[t] && V>3. && Near>.02) Sounds.Play(Have(S::kids_scream,S::kids_yay),(His?.42:.55)*Near,His?.15:Pan(Q.x,Q.y),.96+.03*(int(Game.time)%4));
            F.Was[t]=Part;
        }
        if(Roar>.01) Sounds.Hold(Have(S::coaster_roar,S::road_roll),.62*Roar,.62+Pace*.017);
        if(Wind>.02) Sounds.Hold(S::wind_fast,.55*Wind,.85+.2*Wind);
        (void)Side;
        if(Told(1)) { const TrackPoint Q=DragonAt(G.dragon.trains[G.dragon.splashed].s); const bool His=G.on==Park::Draak && G.train==G.dragon.splashed; const double K=His?1.:Loud(Q.x,Q.y,Q.z,190.); if(K>.01) { Sounds.Play(S::splash_big,.75*K,His?0.:Pan(Q.x,Q.y)); Sounds.Play(S::slide_water,.3*K); } }
        if(Told(2)) { const bool His=G.on==Park::Draak && G.train==G.dragon.flashed; if(His) Sounds.Play(Have(S::camera_flash,S::pop),.5); }
        if(Told(3)) { const double K=G.on==Park::Draak?1.:Loud(at::KX(-611.),at::KY(142.),4.,60.); if(K>.02) { Sounds.Play(S::door_slide,.4*K); Sounds.Play(S::ding,.35*K,0.,1.2); Sounds.Play(S::applause_short,.3*K); if(G.on==Park::Draak) { Sounds.Play(S::kids_yay,.45); Voice.Say(TEXT("kermis_klaar"),60.,3.); } } }
        if(Told(4)) { const double K=G.on==Park::Draak?1.:Loud(at::KX(-611.),at::KY(142.),4.,60.); if(K>.02) Sounds.Play(Have(S::fair_bell,S::ding),.45*K,0.,.9); }
        if(Told(7)) { const double K=G.bangHis?1.:.45*Loud(G.bangX,G.bangY,3.,45.); if(K>.02) { const double Hard=FMath::Clamp(G.bangHard/5.,.25,1.); Sounds.Play(Have(S::bumper_bonk,S::landing_thud),(.35+.45*Hard)*K,G.bangHis?0.:Pan(G.bangX,G.bangY),1.25-.3*Hard); if(G.bangHis && G.bangHard>2.2) Sounds.Play(S::kids_yay,.22,.2,1.08); } }
        if(Told(8)) { const double K=G.on==Park::Tower?1.:Loud(Park::TowerX,Park::TowerY,25.,90.); if(K>.02) { Sounds.Play(S::whoosh,.6*K,0.,.8); Sounds.Play(Have(S::kids_scream,S::kids_yay),.45*K); } }
        // Motors that hum, for whoever is on or beside one.
        const double Hum=FMath::Max3(G.on==Park::Tower && G.lift==Park::Up?.5:0.,G.on==Park::Wheel?.22:0.,G.on==Park::Swings?.25:0.);
        if(Hum>0.) Sounds.Hold(S::lift_hum,Hum);
        if(G.on==Park::Swings || G.on==Park::Ship) Sounds.Hold(S::wind_fast,.22*FMath::Clamp(G.Pace()/9.,0.,1.),1.1);
        const double Rink=G.on==Park::Bumpers?1.:Loud(Park::RinkX,Park::RinkY,3.,40.);
        if(Rink>.02) Sounds.Hold(S::road_roll,.16*Rink,1.5+(G.on==Park::Bumpers?.12*G.Pace():0.));
        // The log ride: water that runs, a belt that hums, a shriek over the edge and one enormous splash.
        const double Brook=G.on==Park::Logs?1.:Loud(at::KX(-534.),at::KY(97.),4.,55.);
        if(Brook>.02) {
            Sounds.Hold(S::waterfall,.20*Brook,1.15);
            for(int i=0;i<Flume::Logs;i++) {
                const FlumeLog& L=G.stream.logs[i]; const bool His=G.on==Park::Logs && G.train==i; const FlumeSpot Q=FlumeAt(L.s); const double K=His?1.:.6*Loud(Q.x,Q.y,Q.z,60.);
                if(L.s>FlumeMark(0)-1. && L.s<FlumeMark(1) && His) Sounds.Hold(S::lift_hum,.35,1.2);
                const bool Over=G.stream.Falls(i) && L.v>1.5;
                if(Over && !F.Dive[i]) { Sounds.Play(Have(S::kids_scream,S::kids_yay),.42*K,His?0.:Pan(Q.x,Q.y),1.05); Sounds.Play(S::whoosh,.4*K); }
                F.Dive[i]=Over;
                if(His && L.v>2.5) Sounds.Hold(S::slide_water,.55*FMath::Clamp(L.v/9.,0.,1.),1.);
            }
        }
        if(Told(10)) { const bool His=G.on==Park::Logs && G.train==G.stream.splashed; const double K=His?1.:Loud(at::KX(-531.),at::KY(88.),4.,130.); if(K>.02) { Sounds.Play(S::splash_big,.8*K,His?0.:Pan(at::KX(-531.),at::KY(88.))); if(His) Sounds.Play(S::kids_yay,.4); } }
        if(Told(11) && G.on==Park::Logs) { Sounds.Play(S::ding,.35,0.,1.1); Sounds.Play(S::applause_short,.25); }
        if(Told(9)) { const Bumper& B=G.cars[size_t(FMath::Clamp(G.seat,0,Park::BumperCount-1))]; (void)B; Sounds.Play(S::horn_small,.4); }
        if(Told(6)) Sounds.Play(S::kids_yay,.4,0.,1.+.04*(Now[6]%3));
        if(Told(5)) {
            if(G.on==Park::Draak) { Sounds.Play(S::door_slide,.3); Voice.Say(TEXT("kermis_draak"),180.,3.); }
            else if(G.on==Park::Bumpers) Voice.Say(TEXT("kermis_botsauto"),300.,3.);
            else if(G.on==Park::Tower) Voice.Say(TEXT("kermis_toren"),300.,3.);
            else if(G.on==Park::Wheel) Voice.Say(TEXT("kermis_rad"),300.,3.);
            else if(G.on==Park::Logs) Voice.Say(TEXT("kermis_boomstam"),300.,3.);
        }
    }
    FMemory::Memcpy(F.Heard,Now,sizeof(Now));
}
