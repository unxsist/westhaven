// The lighthouse while he plays: the lamp that turns with its beams, and the horn on the gallery. Blow it and the lamp flares up, the
// ships in the harbour blow back one after another, and the gulls take off.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

void AIslandPilot::AnimateLight(double Dt)
{
    auto& S=Plek;
    if(!S.Lens) return;
    const FVector Lamp(LightX,LightY,33.4), Eye=Camera->GetComponentLocation()*.01;
    const double Far=FVector::Dist(Lamp,Eye);
    S.Flash=FMath::Max(0.,S.Flash-Dt*.28);
    // As fast as the beams of IslandWeather.cpp.
    if(Far<900.) S.Lens->SetRelativeRotation(FRotator(0.,FMath::RadiansToDegrees(Game.time*.62),0.));
    if(Game.used>=0 && Game.used<int(Game.spots.size()) && !FCStringAnsi::Strcmp(Game.spots[Game.used].id,"misthoorn") && S.HornAge>3.) {
        S.HornAge=0.; S.Flash=1.;
        if(Sounds.Has(ESound::foghorn)) Sounds.Play(ESound::foghorn,1.);
        else { Sounds.Play(ESound::horn_boat,1.,0.,.42); Sounds.Play(ESound::horn_boat,.8,0.,.53); }
        Wreck.Jolt=FMath::Max(Wreck.Jolt,.08);
    }
    const double Was=S.HornAge; S.HornAge+=Dt;
    const auto Past=[&](double At) { return Was<At && S.HornAge>=At; };
    // They answer: a big one far off, a small one, one on the other side.
    if(Past(1.7)) Sounds.Play(ESound::horn_boat,.42,-.7,.66);
    if(Past(2.5)) Sounds.Play(ESound::seagull,.6,.4,1.05);
    if(Past(2.9)) Sounds.Play(ESound::horn_small,.34,.6,.8);
    if(Past(3.5)) Sounds.Play(ESound::horn_boat,.36,.3,.88);
    if(Past(4.1)) { Sounds.Play(ESound::horn_small,.30,-.4,1.); Sounds.Play(ESound::harbour_bells,.35); }
    if(Past(1.2) && Far<120.) for(int i=0;i<4;i++) Heavens.Shells.Add({FVector(LightX-90.+i*52.,LightY+150.+i%2*30.,2.),Game.time+.6+i*.5,58.+i%3*9.,uint32(1+Effects.Random.RandRange(1,1<<28))});
    if(S.Flash>.02 && Far<900.) {
        // A glow round the lamp that everybody sees, by day as well.
        Effects.Emit(Lamp,FVector::ZeroVector,{1.f,.86f,.45f,float(.5*S.Flash)},EIslandMask::Core,.10,2.2+2.4*S.Flash,.1,0.,0.);
    }
}
