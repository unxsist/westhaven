// The blow-up animals as he sees and hears them: they bob, lean and squeak, each with a voice of its own, and throw water when somebody bounces on them.
// The rules are in IslandDrijf.cpp, the models in Tools/house/drijf.py.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

// What a friend tells: 1 = where an animal is (Seed: toy, somebody on it, leaps).
void AIslandPilot::DrijfHeard(int Who,const FTouch& What)
{
    const int Toy=int(What.Seed&15u); const bool bRides=What.Seed>>4&1u;
    Game.drijf.Heard(Game,Toy,Who,bRides,What.At.X,What.At.Y,What.At.Z,What.A,What.B,What.C,int(What.Seed>>5&3u),FMath::Clamp(double(What.D),0.,1.e5));
}

void AIslandPilot::AnimateDrijf(double Dt,bool bShip)
{
    if(!Thuiswerk || !Game.drijf.ready) return;
    Drijf& D=Game.drijf; auto& T=Thuiswerk->Toys; auto& Luck=Effects.Random;
    const double Now=Game.time; const int From=bShip?Drijf::AtHome:0, To=bShip?Drijf::Many:Drijf::AtHome;
    const Basin& Pool=Game.basins[size_t(D.toys[size_t(From)].pool)];
    const FVector Eye=Camera->GetComponentLocation()*.01, Mid(Pool.x,Pool.y,Pool.level);
    const bool bNear=FVector::Dist(Eye,Mid)<220.;
    if(bNear!=T.bSeen[bShip] || Dt==0.) { T.bSeen[bShip]=bNear; for(int i=From;i<To;i++) if(T.Body[i]) T.Body[i]->SetVisibility(bNear); }
    if(!bNear) return;
    for(int i=From;i<To;i++) if(auto* Body=T.Body[i]) {
        const auto& One=D.toys[size_t(i)];
        // The small waves of a pool, and it sinks in a little under whoever sits on it.
        const bool bSat=D.mine==i || One.who>=0;
        T.Load[i]+=((bSat?1.:0.)-T.Load[i])*FMath::Min(1.,Dt*7.);
        const double Bob=.022*FMath::Sin(Now*1.7+i*2.1)+.012*FMath::Sin(Now*2.9+i), Hit=FMath::Clamp(FMath::Abs(One.vup)*.030,0.,.16);
        const FRotator Turn(FMath::RadiansToDegrees(One.nod)+2.2*FMath::Sin(Now*1.5+i*1.3),FMath::RadiansToDegrees(One.yaw),FMath::RadiansToDegrees(One.lean)+2.6*FMath::Sin(Now*1.2+i*.9));
        Body->SetRelativeTransform(FTransform(Turn,FVector(One.x,One.y,Pool.level+One.up+Bob-.05*T.Load[i])*100.,FVector(1.+Hit*.35,1.+Hit*.35,1.-Hit*(One.vup<0.?1.:-.8))));
    }
    // ---- Sounds and water.
    const auto Loud=[&](int Toy) { const auto& O=D.toys[size_t(Toy)]; return FMath::Clamp(1.12-FVector::Dist(Eye,FVector(O.x,O.y,Pool.level))/38.,0.,1.); };
    const auto Ours=[&](int Toy) { return Toy>=From && Toy<To; };
    const auto Voice1=[&](int Toy,double Gain,double High) {
        static constexpr ESound Cry[Drijf::Sorts]={ESound::duck_quack,ESound::parrot,ESound::boing,ESound::dino_snort,ESound::horse_whinny}; static constexpr double Rate[Drijf::Sorts]={1.25,1.35,1.25,1.55,1.4};
        const int Kind=D.toys[size_t(Toy)].kind; Sounds.Play(Cry[Kind],Gain*Loud(Toy)*(Kind==Drijf::Donut?.8:1.),0.,Rate[Kind]*High*Luck.FRandRange(.94f,1.07f));
        if(Kind==Drijf::Eenhoorn) Sounds.Play(ESound::magic_sparkle,.3*Gain*Loud(Toy),0.,1.3);
    };
    const auto Water=[&](const FVector& At,int Much,double Hard) {
        for(int i=0;i<Much;i++) { const double A=Luck.FRand()*2.*PI, Out=Luck.FRandRange(.7f,1.6f)*Hard; Effects.Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),0.)*.72,FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,Luck.FRandRange(.8f,1.7f)*Hard),{.86f,.96f,1.f,.85f},i%3?EIslandMask::Drop:EIslandMask::Spray,.7+.14*Hard,i%3?.035:.11,i%3?0.:.25,8.); } };
    if(T.bKnown[bShip] && Dt>0.) {
        if(D.mounts!=T.Was[bShip][0] && Ours(D.bumpA) && D.mine==D.bumpA) { Sounds.Play(ESound::boing,.4,0.,.85); Sounds.Play(ESound::splash_small,.4,0.,1.1); Voice1(D.bumpA,.55,1.); Water(FVector(D.toys[size_t(D.bumpA)].x,D.toys[size_t(D.bumpA)].y,Pool.level),12,1.6); if(D.mounts%4==1) AlbumAsk(TEXT("zwemdier"),-1,-1,1.6); }
        if(D.bumps!=T.Was[bShip][1] && Ours(D.bumpA) && Now>T.NextBump) {
            T.NextBump=Now+.09; const double Hard=FMath::Clamp(D.bumped/3.,.15,1.);
            Sounds.Play(ESound::boing,.42*Hard*Loud(D.bumpA),0.,1.5-.45*Hard); Sounds.Play(ESound::ball_kick,.22*Hard*Loud(D.bumpA),0.,.8);
            if(D.bumpB>=0 && Hard>.3 && Now>T.NextCry) { T.NextCry=Now+.7; Voice1(D.mine==D.bumpA?D.bumpB:D.bumpA,.4+.3*Hard,1.12); const auto &A=D.toys[size_t(D.bumpA)],&B=D.toys[size_t(D.bumpB)]; Water(FVector((A.x+B.x)*.5,(A.y+B.y)*.5,Pool.level),8,1.8*Hard+.6); if(A.who>=0 || B.who>=0) Sounds.Play(ESound::kids_yay,.35*Loud(D.bumpA),0.,1.15); }
        }
        if(D.splashes!=T.Was[bShip][2] && Ours(D.wet)) {
            const double Hard=FMath::Clamp(D.splashed/5.5,.2,1.); const auto& O=D.toys[size_t(D.wet)];
            Sounds.Play(Hard>.75?ESound::splash_big:ESound::splash_small,.5*Hard*Loud(D.wet),0.,1.25-.3*Hard); Water(FVector(O.x,O.y,Pool.level+.05),int(10+26*Hard),1.4+2.2*Hard);
        }
        if(D.leaps!=T.Was[bShip][3] && D.mine>=0 && Ours(D.mine)) { Sounds.Play(ESound::boing,.4,0.,.95+.14*D.row); if(D.row==0) { Sounds.Play(ESound::whoosh,.35,0.,1.3); Sounds.Play(ESound::kids_yay,.45,0.,1.1); Voice1(D.mine,.6,1.2); } }
        if(D.throws!=T.Was[bShip][4] && Ours(D.bumpA)) { Sounds.Play(Klank(TEXT("trampoline"),ESound::boing),.6,0.,.75); Voice1(D.bumpA,.7,1.3); Water(FVector(D.toys[size_t(D.bumpA)].x,D.toys[size_t(D.bumpA)].y,Pool.level),30,3.2); }
        if(D.strokes!=T.Was[bShip][5] && D.mine>=0 && Ours(D.mine)) { Sounds.Play(ESound::swim_stroke,.22,0.,1.15+.1*(D.strokes&1)); const auto& O=D.toys[size_t(D.mine)]; const double Side=D.strokes&1?.62:-.62; Water(FVector(O.x-FMath::Sin(O.yaw)*Side,O.y+FMath::Cos(O.yaw)*Side,Pool.level),3,1.); }
    }
    T.bKnown[bShip]=true; const int Is[6]={D.mounts,D.bumps,D.splashes,D.leaps,D.throws,D.strokes}; for(int i=0;i<6;i++) T.Was[bShip][i]=Is[i];
    // ---- For the others: my animal eight times a second; those that I pushed by turns, so that it never becomes more than ten a second.
    if(Dt>0. && HomeOthers.Num() && (Now>T.NextTell[bShip] || T.NextTell[bShip]>Now+1.)) {
        T.NextTell[bShip]=Now+.125; const int Beat=++T.Beat, Many=To-From;
        int Push=-1; if(D.mine<0 || !(Beat&3)) for(int k=0;k<Many && Push<0;k++) { const int i=From+(Beat+k)%Many; if(D.toys[size_t(i)].pushed>0. && D.toys[size_t(i)].who<0 && D.mine!=i) Push=i; }
        for(int i=From;i<To;i++) {
            const auto& O=D.toys[size_t(i)]; const bool bMine=D.mine==i, bLeft=T.bMine[i] && !bMine;
            if(HomeTold.Num()<16 && (bMine || bLeft || i==Push)) { FTouch Tell; Tell.Nook=FName(TEXT("drijf")); Tell.Seed=uint32(i)|(bMine?16u:0u)|uint32(O.hops&3)<<5; Tell.At=FVector(O.x,O.y,O.yaw); Tell.A=float(O.vx); Tell.B=float(O.vy); Tell.C=float(O.w); Tell.D=float(bMine?D.at:0.); HomeTold.Add(Tell); }
            T.bMine[i]=bMine;
        }
    }
}
