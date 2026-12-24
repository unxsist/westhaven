// The measuring giraffe by the stairs as he sees and hears it: two little birds that fly to where they jumped. The rules are in IslandMeet.h, the model in Tools/house/meet.py.
#include "IslandGame.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

// E before the giraffe: he jumps, just as with the space bar.
void AIslandPilot::MeetPress()
{
    if(Game.active!=Foot || Game.riding>=0 || Game.airborne || Game.swim) return;
    Game.fleet[Foot].vz=6.9; Game.airborne=true;
}

void AIslandPilot::AnimateMeet(double Dt)
{
    if(!Thuiswerk) return;
    auto& T=Thuiswerk->Giraf; Meetlat& M=T.M; if(!T.Birds[0] || !T.Birds[1]) return;
    const FVector Base=Thuiswerk->Base, Eye=Camera->GetComponentLocation()*.01-Base;
    const bool bNear=FMath::Abs(Eye.X-Meetlat::X)<26. && FMath::Abs(Eye.Y-Meetlat::Y)<26. && Eye.Z>-2. && Eye.Z<12.;
    if(bNear!=T.bSeen) { T.bSeen=bNear; for(auto* One:T.Birds) One->SetVisibility(bNear); }
    for(int S=0;S<2;S++) if(Game.meetBest[S]>M.sides[S].best+.005) M.sides[S].best=M.sides[S].at=FMath::Clamp(Game.meetBest[S],1.28,Meetlat::High);      // read back from what was saved
    if(!bNear) return;
    auto& Luck=Effects.Random; const Pose& P=Game.Player();
    std::vector<Meetlat::Child> All;
    if(Game.active==Foot && Game.riding<0) All.push_back({0,P.x-Base.X,P.y-Base.Y,P.z-Base.Z});
    for(const FOther& Mate:HomeOthers) if(Mate.bFoot) All.push_back({1+Mate.Who%80,Mate.At.X-Base.X,Mate.At.Y-Base.Y,Mate.At.Z-Base.Z});
    if(bTest) if(const double Ask=IslandTune(TEXT("meet"),0.); Ask>1.) { M.sides[0].best=Ask; M.sides[1].best=Ask-.3; }
    M.Step(All,Dt);
    const auto Perch=[&](int S) { return Base+FVector(Meetlat::X+(S?-.37:.37),Meetlat::Y-.115,M.sides[S].at); };
    for(const auto& E:M.events) {
        const double Rate=FMath::Pow(2.,FMath::Clamp((E.height-2.2)/1.4,0.,1.)); const FVector Up=Base+FVector(Meetlat::X+(E.side?-.37:.37),Meetlat::Y-.12,E.height);
        const FLinearColor Tint=E.side?FLinearColor(.05f,.42f,1.f,1.f):FLinearColor(1.f,.12f,.08f,1.f);
        switch(E.what) {
        case Meetlat::Event::Higher:
            Sounds.Play(Klank(TEXT("vogeltje"),ESound::ding),.45,0.,Rate); Sounds.Play(ESound::magic_sparkle,.22,0.,1.2);
            for(int I=0;I<14;I++) { const double A=Luck.FRand()*2.*PI; Effects.Emit(Up,FVector(FMath::Cos(A)*.8,-.35,FMath::Sin(A)*.8),I%2?Tint:FLinearColor(1.f,.86f,.3f,1.f),EIslandMask::Halo,Luck.FRandRange(.4f,.8f),.045,0.,1.4); }
            break;
        case Meetlat::Event::Again: Sounds.Play(Klank(TEXT("vogeltje"),ESound::ding),.22,0.,.8*Rate); break;
        case Meetlat::Event::Together: Sounds.Play(ESound::chime_win,.4,0.,1.1); break;
        case Meetlat::Event::Kiss:
            Sounds.Play(Klank(TEXT("giraf_kus"),ESound::pop),.55,0.,.8); Sounds.Play(ESound::kids_yay,.4); AlbumAsk(TEXT("giraf"),HomeOthers.Num()?0:-1,-1,.6);
            for(int I=0;I<22;I++) Effects.Emit(Base+FVector(Meetlat::X+Luck.FRandRange(-.2f,.2f),Meetlat::Y-.15,Meetlat::Nose-.05),FVector(Luck.FRandRange(-.8f,.8f),Luck.FRandRange(-1.2f,-.3f),Luck.FRandRange(-.2f,1.f)),{1.f,.25f,.42f,1.f},EIslandMask::Halo,Luck.FRandRange(.9f,1.7f),.07,.02,.6);
            break;
        }
    }
    M.events.clear();
    for(int S=0;S<2;S++) if(M.sides[S].best>1.601) Game.meetBest[S]=M.sides[S].best;
    // ---- They fly with little flaps, and when somebody stands there without jumping they hop: "come on!"
    for(int S=0;S<2;S++) {
        const auto& Me=M.sides[S]; const double Fly=FMath::Clamp(FMath::Abs(Me.pace)*.8,0.,1.), Calls=Me.here && !Me.air?FMath::Max(0.,FMath::Sin(M.time*7.+S*2.))*.05:0., Look=FMath::Clamp((P.x-Base.X-Meetlat::X)*24.,-34.,34.);
        const FQuat Lie=FQuat(FRotator(0.,Look*(1.-Fly),12.*Fly*FMath::Sin(M.time*31.)+(S?-6.:6.)*Me.flap*FMath::Sin(M.time*16.)));
        T.Birds[S]->SetWorldTransform(FTransform(Lie,(Perch(S)+FVector(0.,-.16*Fly,Calls+.03*Fly*FMath::Sin(M.time*23.)))*100.,FVector(1.+.10*Fly*FMath::Sin(M.time*31.),1.,1.-.10*Fly*FMath::Sin(M.time*31.))));
    }
}
