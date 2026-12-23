// The net at the end of the pier, drawn and heard: the arm that swings, the rope that trembles, the boot that squirts, fish that hop back into the sea, a crab
// that runs, a chest, a bicycle without a rider, a duck to bounce on; and who lives below, with its six arms and its eyes on whoever is nearest. Where all of
// it is comes from Game.werf.vangst (IslandVangst.cpp), so two who play together see the same.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace vissershow
{
constexpr int Links=15;
const FTransform Away(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector Of(const Vangst::V& P) { return FVector(P.x,P.y,P.z); }
FTransform Of(const Vangst::Body& B,const FVector& Fat=FVector(1.)) { return FTransform(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(B.roll)),FVector(B.x,B.y,B.z)*100.,Fat*B.size); }
void See(UStaticMeshComponent* One,bool bUp) { if(One && One->IsVisible()!=bUp) One->SetVisibility(bUp); }
}

void AIslandPilot::AnimateVisser(double Dt)
{
    using namespace vissershow; using C=Vangst::Catch;
    auto& S=WerfShow.Visser; const auto& V=Game.werf.vangst; if(!S.Arm) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Mast(PierX,Vangst::MastY,Vangst::Deck); const double Far=FVector::Dist2D(Eye,Mast); const bool bUp=Far<900. && !bGarage && !bDress;
    if(!S.bTried) {
        S.bTried=true; const auto Row=[&](FVisserShow::FRow& R,const TCHAR* Name,int Count) { R.Body=CastMesh(Name,Count,0.f); if(!R.Body) return; for(int i=0;i<Count;i++) { const float Data[7]={1.f,1.f,1.f,-1.f,-1.f,-1.f,0.f}; for(int d=0;d<7;d++) R.Body->SetCustomDataValue(i,d,Data[d],false); } R.Body->MarkRenderStateDirty(); R.Now.Init(Away,Count); R.Was=R.Now; R.Body->SetVisibility(false); };
        Row(S.Fish,TEXT("/Game/Werf/SM_WerfVangstVis.SM_WerfVangstVis"),Vangst::Fishes); Row(S.Links,TEXT("/Game/Werf/SM_WerfOctoStuk.SM_WerfOctoStuk"),Vangst::Arms*Links);
    }
    // The boat house is deep and dark: its lamps burn by day as well, softer at night when the lanterns between them do the work.
    { const bool bShed=!bGarage && !bDress && FVector::Dist(Eye,FVector(-439.,111.,Ground+3.))<38.; for(auto* L:S.Shed) if(L) { if(L->IsVisible()!=bShed) L->SetVisibility(bShed); if(bShed) L->SetIntensity(float(210.-150.*Game.weather.Night())); } }
    const auto Send=[&](FVisserShow::FRow& R,bool bOn) {
        if(!R.Body) return; if(R.bUp!=bOn) { R.bUp=bOn; R.Body->SetVisibility(bOn); R.Was=R.Now; } if(!bOn) return;
        for(int i=0;i<R.Now.Num();i++) if(FVector::DistSquared(R.Now[i].GetLocation(),R.Was[i].GetLocation())>90000.) R.Was[i]=R.Now[i];
        R.Body->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true); R.Was=R.Now;
    };

    // ---- The crane: from far away as well, it is what one sees of the pier.
    const double Way=FMath::RadiansToDegrees(V.Yaw()),Tug=V.Tug();
    S.Arm->SetRelativeLocationAndRotation((Mast+FVector(0.,0.,Vangst::TurnHigh))*100.,FRotator(-1.2*Tug*(1.+.4*FMath::Sin(Game.time*23.)),Way,0.));
    for(int k=0;k<2;k++) if(S.Crank[k]) S.Crank[k]->SetRelativeLocationAndRotation(FVector(PierX+(k?Vangst::WinchX:-Vangst::WinchX),Vangst::WinchY-.46,Vangst::Deck+.92)*100.,FRotator(FMath::RadiansToDegrees(V.Handle(k)),0.,0.));
    const FVector Tip=Of(V.Tip()),Ring=Of(V.Ring()); const FVector Down=(Ring-Tip).GetSafeNormal(); const FQuat Hang=FQuat::FindBetweenNormals(FVector(0.,0.,-1.),Down),Half=FQuat::Slerp(FQuat::Identity,Hang,.7f)*FQuat(FVector::UpVector,FMath::DegreesToRadians(Way)+.3*FMath::Sin(Game.time*.8));
    See(S.Rope,bUp); if(S.Rope) S.Rope->SetRelativeTransform(FTransform(Hang,Tip*100.,FVector(1.,1.,FMath::Max(.05,FVector::Dist(Tip,Ring)))));
    const bool bWide=V.Open()>.5; See(S.Net,bUp && !bWide); See(S.Wide,bUp && bWide);
    const double Full=V.t>Vangst::Lift && V.t<Vangst::Over && V.kind!=C::Octopus?1.:0.,Fill=1.+.10*Full+.05*Tug*FMath::Sin(Game.time*21.);
    for(auto* One:{S.Net,S.Wide}) if(One) One->SetRelativeTransform(FTransform(Half,Ring*100.,FVector(Fill,Fill,1.+.05*Full)));

    // ---- What came up: in the net before it opens, then on the planks; and what was there before, on its way back.
    UStaticMeshComponent* Seen[]={S.Boot,S.Crab,S.Chest,S.Bike,S.Duck}; const C Which[]={C::Boot,C::Crab,C::Chest,C::Bike,C::Duck};
    for(int k=0;k<5;k++) {
        if(!Seen[k]) continue; const Vangst::Thing* One=V.now.kind==Which[k]?&V.now:V.old.kind==Which[k]?&V.old:nullptr;
        const bool Carried=!One && V.kind==Which[k] && V.t>Vangst::Lift && V.t<Vangst::Over; See(Seen[k],bUp && (One || Carried)); if(!bUp || !(One || Carried)) continue;
        if(Carried) { Seen[k]->SetRelativeTransform(FTransform(Half*FQuat(FVector::RightVector,k==3?1.1:.5),(Ring+Half.RotateVector(FVector(k==3?.2:0.,0.,k==3?-1.9:-2.0)))*100.,FVector(k==4?.95:k==3?.75:.9))); continue; }
        // Whatever is pushed or lands gives, and springs back.
        const double P=One->pressed*FMath::Cos(One->pressed*26.),Give=(Which[k]==C::Duck?.9:Which[k]==C::Boot?.55:.22)*P; FTransform At=Of(One->at,FVector(1.+Give*.5,1.+Give*.5,1.-Give));
        if(Which[k]==C::Duck) At.AddToTranslation(FVector(0.,0.,75.*One->at.size*(1.-Give)));
        if(Which[k]==C::Crab && One==&V.now) { const double Run=FMath::Min(1.,FVector2D(One->vx,One->vy).Size()*.3); At.ConcatenateRotation(FQuat(FVector::ForwardVector,.10*Run*FMath::Sin(Game.time*26.))); At.AddToTranslation(FVector(0.,0.,6.*Run*FMath::Abs(FMath::Sin(Game.time*26.)))); }
        Seen[k]->SetRelativeTransform(At);
    }
    See(S.Lid,S.Chest && S.Chest->IsVisible()); if(S.Lid && S.Chest) S.Lid->SetRelativeTransform(FTransform(FRotator(88.*V.Lid(),0.,0.),FVector(-40.,0.,62.))*S.Chest->GetRelativeTransform());
    const bool bShoal=bUp && (V.now.kind==C::Fish || (V.kind==C::Fish && V.t>Vangst::Lift && V.t<Vangst::Over));
    if(bShoal) for(int i=0;i<S.Fish.Now.Num();i++) {
        Vangst::Body B; if(V.now.kind==C::Fish) S.Fish.Now[i]=V.FishAt(i,V.now.age,V.now.count,B)?Of(B):Away;
        else { const double A=i*2.4,R=.25+.05*(i%6); S.Fish.Now[i]=FTransform(FRotator(40.*FMath::Sin(Game.time*17.+i),i*77.,i*31.),(Ring+Half.RotateVector(FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,-1.9+.09*(i%7))))*100.,FVector(1.7)); }
    }
    Send(S.Fish,bShoal);

    // ---- Who lives down there: a head as high as a door and a half, eyes that look at him, and arms strung together from pieces.
    const bool bOcto=bUp && V.Up()>.01; See(S.Head,bOcto);
    if(bOcto && S.Head) {
        const FVector H=Of(V.Head()); const double Squash=.05*FMath::Sin(Game.time*3.1)+.10*FMath::Clamp(-V.hopV*.12,-.6,.6); const double Turn=-90.+FMath::RadiansToDegrees(V.gaze)*.45,Big=Vangst::HeadSize;
        const FTransform At(FRotator(FMath::RadiansToDegrees(V.gazeUp)*.25-4.,Turn,4.*FMath::Sin(Game.time*1.3)),H*100.,FVector(Big*(1.+Squash*.5),Big*(1.+Squash*.5),Big*(1.-Squash))); S.Head->SetRelativeTransform(At);
        if((S.Wink-=Dt)<-.13) S.Wink=1.4+3.*FMath::FRand(); const double Shut=S.Wink<0.?.12:1.;
        for(int k=0;k<2;k++) if(S.Eye[k]) { const FVector Mid=At.TransformPosition(FVector(112.,k?62.:-62.,155.)); S.Eye[k]->SetRelativeTransform(FTransform(FRotator(FMath::RadiansToDegrees(V.gazeUp),-90.+FMath::RadiansToDegrees(V.gaze)+(k?-4.:4.),0.),Mid,FVector(Big,Big,Big*Shut))); }
        for(int a=0;a<Vangst::Arms;a++) {
            FVector Last=Of(V.Arm(a,0.)),Side(0.,.6,.8);
            for(int i=0;i<Links;i++) {
                const FVector Next=Of(V.Arm(a,double(i+1)/Links)),Way1=Next-Last; const double Long=Way1.Size(),Thick=FMath::Lerp(1.30,.30,double(i)/Links); const FVector Dir=Long>1e-4?Way1/Long:FVector::ForwardVector;
                Side=(Side-Dir*(Side|Dir)).GetSafeNormal(); S.Links.Now[a*Links+i]=FTransform(FRotationMatrix::MakeFromXZ(Dir,Side).ToQuat(),Last*100.,FVector(Long/.5*1.04,Thick,Thick)); Last=Next;
            }
        }
    }
    for(auto* One:S.Eye) See(One,bOcto);
    Send(S.Links,bOcto);

    // ---- Heard and splashed. knal's own effects do the rest (IslandToon.cpp).
    if(V.events-S.Heard>40 || S.Heard>V.events) S.Heard=V.events;
    using E=ESound; using W=Vangst::Say; const FVector Ear(Game.Player().x,Game.Player().y,Game.Player().z);
    // The ratchet of the winch, as fast as somebody turns it.
    { const double Now=V.Handle(V.by&1),Fast=Dt>0.?FMath::Min(14.,FMath::Abs(Now-S.Turned)/Dt):0.; S.Turned=Now; const double K=FMath::Clamp(1.15-FVector::Dist(Ear,FVector(PierX,Vangst::WinchY,Vangst::Deck))/60.,0.,1.); static const E Lier=KlankOf(TEXT("haven_lier")); if(Lier!=E::Count && Fast>.4 && K>.02) Sounds.Hold(Lier,.45*K,FMath::Clamp(.45+.11*Fast,.5,1.7)); }
    for(;S.Heard<V.events;S.Heard++) {
        const auto& N=V.ring[size_t(S.Heard%48)]; const FVector At(N.x,N.y,N.z); const double Gap=FVector::Dist(Ear,At),K=FMath::Clamp(1.15-Gap/70.,0.,1.); if(Gap>320. || Dt<=0.) continue;
        const auto Play=[&](E What,double Gain,double Rate=1.,double Late=0.) { if(K>.02) Sounds.Play(What,Gain*K,0.,Rate,Late); };
        switch(N.what) {
        case W::Crank: Play(E::coaster_clack,.6,1.2); break;
        case W::Plunge: Toon(EToon::Plons,At,1.5); Play(E::splash_big,.6,1.05); break;
        case W::Bubble: Toon(EToon::Bubbels,At,.8*N.size); Play(E::bubbles,.45,.9+.08*N.which); break;
        case W::Tug: Play(E::gate_creak,.4,1.4); Play(E::boing,.3,.6); break;
        case W::Rise: Toon(EToon::Plons,At,1.1); Play(E::splash_small,.7,.85); if(const E Net=KlankOf(TEXT("haven_net")); Net!=E::Count) Play(Net,.7); break;
        case W::Creak: Play(E::gate_creak,.45,.9); break;
        case W::Open: Toon(EToon::Pof,At,.5); Play(E::whoosh,.5,1.3); break;
        case W::Thud: Toon(EToon::Stofring,At,.7*N.size); Play(N.which==int(C::Duck)?E::boing:E::landing_thud,.7,N.which==int(C::Chest)?.8:1.15); break;
        case W::Squirt: for(int i=0;i<34;i++) Effects.Emit(At,FVector(Effects.Random.FRandRange(-1.4f,1.4f),Effects.Random.FRandRange(-1.4f,1.4f),Effects.Random.FRandRange(4.f,8.5f)*N.size),FLinearColor(.80f,.93f,1.f,.9f),EIslandMask::Drop,1.5,.07,.05,9.81); Play(E::splash_small,.6,1.3+.1*(N.which%3)); break;
        case W::Lid: Play(E::chest_open,.8); break;
        case W::Coins: Toon(EToon::Glitter,At,1.1*N.size); Play(E::coin_get,.7,1.+.08*(N.which%4)); Play(E::magic_sparkle,.35*N.size); break;
        case W::Bell: if(const E Bell=KlankOf(TEXT("haven_fietsbel")); Bell!=E::Count) Play(Bell,.75); else { Play(E::ding,.6,1.5); Play(E::ding,.5,1.6,.16); } break;
        case W::Click: if(const E Claw=KlankOf(TEXT("haven_krab")); Claw!=E::Count) Play(Claw,.6,1.+.06*(N.which%3)); else { Play(E::post_clang,.28,2.4+.2*N.which); Play(E::post_clang,.24,2.6,.11); } break;
        case W::Hop: Play(E::pop,.16*N.size,1.2+.05*(N.which%5)); break;
        case W::Plip: Toon(EToon::Plons,At,.35); Play(E::splash_small,.3,1.4+.04*(N.which%6)); break;
        case W::Splash: Toon(EToon::Plons,At,1.2*N.size); Play(E::splash_big,.5*N.size,1.1); break;
        case W::Squeak: Play(E::boing,.6,1.5+.12*(N.which%4)); Play(E::duck_quack,.35,1.3); break;
        case W::Scoop: Toon(EToon::Plons,At,1.8); Play(E::splash_big,.8); Play(E::kids_yay,.5); break;
        case W::Both: Toon(EToon::Hartjes,At,1.); Play(E::chime_star,.6); break;
        case W::OctoUp: Toon(EToon::Plons,At,3.2); Play(E::splash_big,1.,.75); Play(E::boing,.5,.55); break;
        case W::OctoLaugh: Toon(EToon::Bubbels,At,1.6); Play(E::bubbles,.7,1.3); if(const E Laugh=KlankOf(TEXT("haven_octopus")); Laugh!=E::Count) Play(Laugh,.9); else Play(E::dino_glad,.45,1.5); break;
        case W::OctoSpout: { const FVector Way1=(FVector(PierX,168.,Vangst::Deck+1.5)-At).GetSafeNormal(); for(int i=0;i<150;i++) Effects.Emit(At,Way1*Effects.Random.FRandRange(9.f,17.f)+FVector(Effects.Random.FRandRange(-2.2f,2.2f),Effects.Random.FRandRange(-1.f,1.f),Effects.Random.FRandRange(1.f,5.f)),i%5?FLinearColor(.78f,.93f,1.f,.9f):FLinearColor(1.f,.55f,.80f,.9f),EIslandMask::Drop,1.8,.10,.10,9.81); Play(E::water_hose,.7,1.2); Play(E::splash_big,.6,1.2,.35); break; }
        case W::Five: Toon(EToon::Vonken,At,.8); Toon(EToon::Hartjes,At,1.); Play(E::samen_highfive,.9,.9); break;
        case W::OctoClap: Toon(EToon::Plons,At,2.2); Play(E::splash_big,.8,.9); break;
        case W::OctoDown: Toon(EToon::Plons,At,2.6); Toon(EToon::Bubbels,At,2.); Play(E::splash_big,.8,.8); break;
        }
    }
    // The net drips when it comes up.
    if(bUp && V.t>Vangst::Lift+.4 && V.t<Vangst::Ready && Game.time>=S.NextDrip && Dt>0.) { S.NextDrip=Game.time+.03; Effects.Emit(Ring+FVector(Effects.Random.FRandRange(-.6f,.6f),Effects.Random.FRandRange(-.6f,.6f),-2.1),FVector::ZeroVector,FLinearColor(.80f,.93f,1.f,.85f),EIslandMask::Drop,1.2,.045,.02,9.81); }
}
