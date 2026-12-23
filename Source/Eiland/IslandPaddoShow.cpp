// The singing toadstools in his garden as he sees and hears them: eight hats that look at him, sink in under his feet and sing. The one that hops and glitters is the next note of a
// song; when it is done they sing it back with fireflies all round. The rules are in IslandPaddo.h, the models in Tools/house/padden.py.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace IslandPaddoShow
{
    const FLinearColor Tints[Paddo::Many]={{1.f,.10f,.07f,1.f},{1.f,.32f,.03f,1.f},{1.f,.70f,.06f,1.f},{.18f,.85f,.12f,1.f},{.03f,.80f,.66f,1.f},{.05f,.42f,1.f,1.f},{.38f,.18f,1.f,1.f},{1.f,.14f,.52f,1.f}};
}

// Somebody landed on one: he himself (0) or a friend, who also says how far the song is.
void AIslandPilot::PaddoHeard(int Who,const FTouch& What)
{
    if(!Thuiswerk || !Thuiswerk->Padden.bBuilt) return;
    auto& R=Thuiswerk->Padden.R; const int K=int(What.Seed>>4&7u);
    R.Agree(int(What.A),int(What.B)); R.Bounce(K,Who);
}

void AIslandPilot::AnimatePadden(double Dt)
{
    using namespace IslandPaddoShow;
    if(!Thuiswerk) return;
    auto& T=Thuiswerk->Padden; Paddo& R=T.R; const FVector Base=Thuiswerk->Base, Eye=Camera->GetComponentLocation()*.01-Base;
    const bool bNear=FMath::Abs(Eye.X+2.)<75. && FMath::Abs(Eye.Y-33.)<75. && Eye.Z<60.;
    if(!T.bBuilt) return;
    if(bNear!=T.bSeen) { T.bSeen=bNear; for(auto* One:T.Body) if(One) One->SetVisibility(bNear); }
    if(!bNear) { T.Bounced=Game.bounced; return; }
    auto& Luck=Effects.Random; const Pose& P=Game.Player(); const double Night=Game.weather.Night();
    // ---- Who is there, and whether he landed on one.
    std::vector<Paddo::Child> All;
    const bool bWalks=Game.active==Foot && Game.riding<0;
    if(bWalks) All.push_back({0,P.x-Base.X,P.y-Base.Y,P.z-Base.Z,FMath::Abs(P.speed)});
    for(const FOther& Mate:HomeOthers) if(Mate.bFoot) All.push_back({1+Mate.Who%80,Mate.At.X-Base.X,Mate.At.Y-Base.Y,Mate.At.Z-Base.Z,1.});
    if(Game.bounced!=T.Bounced) {
        if(bWalks && Dt>0. && Game.bouncedOn==5) {
            int K=-1; double Far=1.6; for(int I=0;I<Paddo::Many;I++) if(const double D=FMath::Sqrt(FMath::Square(R.hats[I].x-P.x+Base.X)+FMath::Square(R.hats[I].y-P.y+Base.Y)); D<Far) { Far=D; K=I; }
            if(K>=0) { if(HomeOthers.Num() && HomeTold.Num()<16) HomeTold.Add({FName(TEXT("speel")),9u|uint32(K)<<4,FVector(P.x,P.y,P.z),float(R.song),float(R.at)}); R.Bounce(K,0); }
        }
        T.Bounced=Game.bounced;
    }
    if(bTest) if(const int Ask=int(IslandTune(TEXT("paddo"),0.)); Ask>0 && !T.bAsked && R.time>1.5) {       // for a photograph: paddo=1..4 that song is sung back now
        T.bAsked=true; R.Agree(Ask-1,99); R.Bounce(R.Calls(),0);
    }
    R.Step(All,Dt);
    const auto Top=[&](int K) { const auto& H=R.hats[K]; return Base+FVector(H.x,H.y,H.top+H.up); };
    const auto Ring=[&](int K,int Many,double Pace,double Up) {
        for(int I=0;I<Many;I++) { const double A=(I+Luck.FRand())/Many*2.*PI; const FVector Out(FMath::Cos(A),FMath::Sin(A),0.); Effects.Emit(Top(K)+Out*.5-FVector(0.,0.,.12),Out*Pace*Luck.FRandRange(.6f,1.f)+FVector(0.,0.,Up*Luck.FRandRange(.5f,1.f)),Tints[K],EIslandMask::Halo,Luck.FRandRange(.6f,1.1f),.07,0.,1.6); }
    };
    // A note goes up like a bubble of light.
    const auto Rises=[&](int K,double Size) { Effects.Emit(Top(K)+FVector(0.,0.,.15),FVector(Luck.FRandRange(-.12f,.12f),Luck.FRandRange(-.12f,.12f),1.1),Tints[K],EIslandMask::Halo,1.5,Size,.03,0.); };
    const FVector Ear=Eye;
    for(const auto& E:R.events) {
        const double Loud=E.k<0?1.:FMath::Clamp(1.2-FVector::Dist(Top(E.k)-Base,Ear)/26.,0.,1.);
        const auto Hear=[&](ESound Which,double Gain,double Rate) { if(Loud*Gain>.015) Sounds.Play(Which,Gain*Loud,0.,Rate); };
        const auto Voice2=[&](double Gain) { if(E.k>=0) Hear(Klank(TEXT("paddo"),ESound::piano_note),Gain,Paddo::Rate(E.k)); };
        switch(E.what) {
        case Paddo::Event::Hit: Voice2(.5); Hear(ESound::boing,.10,1.25); Ring(E.k,8,1.3,.8); break;
        case Paddo::Event::Right: Voice2(.62); Hear(ESound::boing,.08,1.4); Hear(ESound::magic_sparkle,.10,1.3); Ring(E.k,16,1.9,1.3); Rises(E.k,.16); break;
        case Paddo::Event::Touch: Voice2(.24); Rises(E.k,.07); break;
        case Paddo::Event::Together: Hear(ESound::chime_win,.36,1.1); for(int K=0;K<Paddo::Many;K++) Rises(K,.10); break;
        case Paddo::Event::Start: T.Fireflies=9.; break;
        case Paddo::Event::Sing: Voice2(.5); Rises(E.k,.18); Ring(E.k,6,.9,.6); break;
        case Paddo::Event::Done:
            Hear(ESound::kids_yay,.42,1.); Hear(ESound::chime_win,.4,1.); for(int K=0;K<Paddo::Many;K++) { R.hats[K].push-=2.8; Ring(K,8,1.6,1.8); }
            T.Fireflies=FMath::Max(T.Fireflies,7.); AlbumAsk(TEXT("padden"),HomeOthers.Num()?0:-1,-1,.5); break;
        }
    }
    R.events.clear();
    // ---- The one that calls glitters.
    if(const int K=R.Calls(); K>=0 && !All.empty() && Dt>0. && (T.NextSpark-=Dt)<=0.) {
        T.NextSpark=.11; double Far=99.; for(const auto& C:All) Far=FMath::Min(Far,FMath::Sqrt(FMath::Square(C.x-R.hats[K].x)+FMath::Square(C.y-R.hats[K].y)));
        if(Far<18.) { const double A=Luck.FRand()*2.*PI,D=Luck.FRandRange(.15f,.5f); Effects.Emit(Top(K)+FVector(FMath::Cos(A)*D,FMath::Sin(A)*D,.05),FVector(0.,0.,Luck.FRandRange(.5f,1.1f)),FMath::Lerp(Tints[K],FLinearColor(1.f,.95f,.7f,1.f),.45f),EIslandMask::Halo,Luck.FRandRange(.5f,1.f),Luck.FRandRange(.03f,.06f),0.,0.); }
    }
    // ---- Fireflies: a few on a warm night, many when they have sung.
    T.Fireflies=FMath::Max(0.,T.Fireflies-Dt);
    if(Dt>0. && (T.Fireflies>0. || Night>.4) && (T.NextFly-=Dt)<=0.) {
        T.NextFly=T.Fireflies>0.?.05:.45; const double U=Luck.FRand(); const FVector At=Base+FMath::Lerp(FVector(6.,31.,0.),FVector(-10.5,36.,0.),U)+FVector(Luck.FRandRange(-1.f,1.f),Luck.FRandRange(-2.2f,2.2f),Luck.FRandRange(.2f,1.8f));
        Effects.Emit(At,FVector(Luck.FRandRange(-.3f,.3f),Luck.FRandRange(-.3f,.3f),Luck.FRandRange(-.05f,.3f)),{.85f,1.f,.25f,1.f},EIslandMask::Halo,Luck.FRandRange(1.6f,3.f),.035,0.,0.);
    }
    // ---- How they stand: squeezed a little under his feet, leaning when he runs into them.
    for(int K=0;K<Paddo::Many;K++) if(auto* One=T.Body[K]) {
        const auto& H=R.hats[K]; const double Wide=1.+.45*H.squash; const FVector Way(FMath::Cos(H.tiltWay),FMath::Sin(H.tiltWay),0.);
        One->SetWorldTransform(FTransform(FQuat(FVector::CrossProduct(FVector::UpVector,Way),H.tilt)*FQuat(FVector::UpVector,H.yaw),(Base+FVector(H.x,H.y,T.Ground+H.up))*100.,FVector(Wide,Wide,1.-H.squash)));
    }
}
