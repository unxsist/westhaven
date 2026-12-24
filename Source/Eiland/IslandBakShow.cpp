// The great aquarium in the corner of the terminal as he sees and hears it: two schools that come along with him and make drawings when he knocks, a turtle that looks at him, a crab,
// coral and bubbles. Where they all swim is IslandBak.cpp, the water and the sand are Tools/ship/bak.py, the animals and the coral are those of the warm reef (natuur-zuid).
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "IslandBakRif.inl"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace IslandBakShow
{
    const FVector Ship(LinerX,LinerY,0.);
    constexpr int Ladder[8]={0,4,7,12,16,19,24,28};
    const TCHAR* const Models[Bak::Sorts]={TEXT("vis_goud"),TEXT("vis_blauw"),TEXT("vis_geel"),TEXT("vis_streep"),TEXT("vis_papegaai")};
    constexpr double Lengths[Bak::Sorts]={.30,.30,.40,.42,.66};      // metres from nose to tail
    const FTransform Nowhere(FQuat::Identity,(Ship+FVector(58.,-36.,2.))*100.,FVector(.0005));
}

// He knocks on the glass, or a friend does.
void AIslandPilot::BakKnock(int Who,const FVector& At)
{
    if(!Thuiswerk || !Thuiswerk->Zeeraam.bBuilt) return;
    double U,W; Bak::Of(At.X-LinerX,At.Y-LinerY,U,W); Thuiswerk->Zeeraam.B.Knock(Who,FMath::Clamp(U,0.,Bak::Long));
    if(Who==0 && HomeOthers.Num() && HomeTold.Num()<16) HomeTold.Add({FName(TEXT("speel")),8u,At,0.f,0.f});
}

void AIslandPilot::BuildBak()
{
    using namespace IslandBakShow;
    auto& T=Thuiswerk->Zeeraam; if(T.bBuilt || !LandModel(Models[0])) return;
    T.bBuilt=true;
    for(int K=0;K<Bak::Sorts;K++) if(auto* Mesh=LandModel(Models[K])) if(auto* Row=LandRow(Models[K],false,70.f)) {
        const int Many=Bak::First[K+1]-Bak::First[K]; T.Now[K].Init(Nowhere,Many); T.Was[K]=T.Now[K]; T.Size[K]=Lengths[K]*100./FMath::Max(1.,2.*Mesh->GetBounds().BoxExtent.X);
        Row->SetHasPerInstancePrevTransforms(true); Row->AddInstances(T.Now[K],false,true,false); T.Fish[K]=Row;
    }
    static const TCHAR* const Turtle[3]={TEXT("dier_schildpad_lijf"),TEXT("dier_schildpad_links"),TEXT("dier_schildpad_rechts")};
    for(int K=0;K<4;K++) { const TCHAR* Name=K<3?Turtle[K]:TEXT("dier_krab"); if(!LandModel(Name)) continue; if(auto* Row=LandRow(Name,false,70.f)) { Row->SetHasPerInstancePrevTransforms(true); Row->AddInstance(Nowhere,true); T.Beast[K]=Row; T.Last[K]=Nowhere; } }
    // The coral stands still: a row for every model.
    TMap<FString,TArray<FTransform>> Beds;
    for(const BakPlant& Q:BakPlants) {
        const auto S=Bak::At(Q.u,Q.w,Q.up); Beds.FindOrAdd(ANSI_TO_TCHAR(Q.model)).Add(FTransform(FRotator(0.,FMath::RadiansToDegrees(S.yaw+Q.yaw),0.),(Ship+FVector(S.x,S.y,S.z))*100.,FVector(Q.size)));
    }
    for(auto& Bed:Beds) if(LandModel(Bed.Key)) if(auto* Row=LandRow(Bed.Key,false,85.f)) { Row->AddInstances(Bed.Value,false,true,false); T.Coral.Add(Row); }
}

void AIslandPilot::AnimateBak(double Dt)
{
    using namespace IslandBakShow;
    auto& T=Thuiswerk->Zeeraam; Bak& B=T.B; const FVector Eye=Camera->GetComponentLocation()*.01-Ship;
    // Only from the north and from the quay can anybody look in.
    const bool bNear=(Eye.X<Bak::WallX || Eye.Y<Bak::WallY) && Eye.X>-30. && Eye.X<130. && Eye.Y>-110. && Eye.Y<10. && Eye.Z<45.;
    if(!T.bBuilt) { if(!bNear) return; BuildBak(); if(!T.bBuilt) return; T.bSeen=true; }
    if(bNear!=T.bSeen) { T.bSeen=bNear; for(auto* Row:T.Fish) if(Row) Row->SetVisibility(bNear); for(auto* Row:T.Beast) if(Row) Row->SetVisibility(bNear); for(auto* Row:T.Coral) if(Row) Row->SetVisibility(bNear); }
    if(!bNear || Dt<=0.) return;
    auto& Luck=Effects.Random; const Pose& P=Game.Player(); const double Now=Game.time;
    std::vector<std::array<double,5>> All;
    if(Game.active==Foot && Game.riding<0) All.push_back({0.,P.x-Ship.X,P.y-Ship.Y,P.z,Game.airborne?FMath::Max(0.,P.z-Bak::Ground):0.});
    for(const FOther& Mate:HomeOthers) if(Mate.bFoot) All.push_back({double(1+Mate.Who%80),Mate.At.X-Ship.X,Mate.At.Y-Ship.Y,Mate.At.Z,FMath::Max(0.,Mate.At.Z-Bak::Ground-.04)});
    B.Friends(All,Dt);
    if(bTest) if(const int Ask=int(IslandTune(TEXT("bak"),0.)); Ask>0 && Ask<=Bak::Drawings+1 && !T.bAsked && B.time>2.) {      // for a photograph: the drawing of that number, one more is the heart of two
        T.bAsked=true; const double U=B.watchers.empty()?18.:B.watchers[0].u; if(Ask>Bak::Drawings) { B.Knock(0,U-1.); B.Knock(9,U+1.); } else { B.knocks=Ask-1; B.Knock(0,U); }
    }
    B.Step(Dt);
    const auto Where=[&](double U,double W,double Up) { const auto S=Bak::At(U,W,Up); return Ship+FVector(S.x,S.y,S.z); };
    const auto Bubble=[&](const FVector& At,double Size) { Effects.Emit(At,FVector(Luck.FRandRange(-.10f,.10f),Luck.FRandRange(-.10f,.10f),Luck.FRandRange(.7f,1.2f)),{.72f,.94f,1.f,.8f},EIslandMask::Halo,FMath::Clamp((8.5-At.Z)/1.05,.3,5.),Size,.006,0.); };
    for(const auto& E:B.events) {
        const FVector At=Where(E.u,Bak::Deep-.05,E.z); const double Loud=FMath::Clamp(1.15-FVector::Dist(At-Ship,Eye)/32.,0.,1.);
        const auto Hear=[&](ESound Which,double Gain,double Rate) { if(Loud*Gain>.015) Sounds.Play(Which,Gain*Loud,0.,Rate); };
        switch(E.what) {
        case Bak::Event::Knock:
            Hear(Klank(TEXT("ruit_tik"),ESound::ding),.45,.62); Hear(ESound::bubbles,.4,1.2);
            for(int i=0;i<14;i++) Bubble(Where(E.u+Luck.FRandRange(-.8f,.8f),Bak::Deep-Luck.FRandRange(.5f,1.4f),E.z+Luck.FRandRange(-.5f,.6f)),Luck.FRandRange(.02f,.05f));
            T.Note=0; T.NextNote=.55; break;
        case Bak::Event::Drawn: Hear(ESound::magic_sparkle,.4,1.15); if(E.kind==Bak::Smile) Hear(ESound::kids_yay,.18,1.2); if(E.kind==Bak::Car) Hear(ESound::horn_small,.16,1.3); break;
        case Bak::Event::Together: Hear(ESound::chime_win,.55,1.); Hear(ESound::kids_yay,.45,1.); T.Note=0; T.NextNote=.4; Lore.Confetti=FMath::Max(Lore.Confetti,.6); AlbumAsk(TEXT("zeeraam"),0,-1,2.6); break;
        case Bak::Event::Hello: Hear(Klank(TEXT("schildpad_hallo"),ESound::bubbles),.4,.7); for(int i=0;i<5;i++) Bubble(Where(E.u,Bak::Deep-.6,E.z+.05*i),.03); break;
        case Bak::Event::Hop: Hear(ESound::pop,.22,1.6); break;
        }
    }
    B.events.clear();
    // ---- While the drawing comes together, a little ladder of notes.
    if(T.NextNote>0. && (T.NextNote-=Dt)<=0. && T.Note<8) {
        const double Loud=B.watchers.empty()?0.:FMath::Clamp(1.2-B.watchers[0].far/9.,0.,1.); if(Loud>0.) Sounds.Play(Klank(TEXT("speeldoos"),ESound::piano_note),.20*Loud,0.,FMath::Pow(2.,Ladder[T.Note]/12.)); T.Note++; T.NextNote=T.Note<8?.19:0.;
    }
    // ---- Strings of bubbles from between the stones.
    if((T.NextBubble-=Dt)<=0.) { T.NextBubble=.13; const int K=int(Now/2.7)%7; static constexpr double Vents[7]={3.1,11.6,17.1,20.6,26.0,29.9,7.0}; if(FMath::Fmod(Now,2.7)<1.7) Bubble(Where(Vents[K]+.05*FMath::Sin(Now*9.),1.9,.5),Luck.FRandRange(.02f,.045f)); }
    if(!Sounds.Ears.Has(gehoor::aquarium) && !B.watchers.empty() && B.watchers[0].who==0) Sounds.Hold(Klank(TEXT("aquarium"),ESound::bubbles),.10,.8);
    // ---- Every fish: it swims with its tail and turns about a spot behind its head.
    for(int K=0;K<Bak::Sorts;K++) if(auto* Row=T.Fish[K]) {
        const FVector Ahead(5.,0.,0.); const double Big=T.Size[K];
        for(int I=Bak::First[K];I<Bak::First[K+1];I++) {
            const auto& F=B.fish[size_t(I)]; const auto S=Bak::At(F.u,F.w,F.z); const double Pace=FMath::Sqrt(F.vu*F.vu+F.vw*F.vw+F.vz*F.vz),Tail=FMath::Sin(F.beat)*(.10+.06*FMath::Min(Pace,2.5)),Own=Big*(.9+.2*F.c);
            const FQuat Lie(FRotator(FMath::RadiansToDegrees(F.pitch),FMath::RadiansToDegrees(S.yaw+F.yaw),0.)),Whole=Lie*FQuat(FVector::UpVector,Tail);
            T.Now[K][I-Bak::First[K]]=FTransform(Whole,(Ship+FVector(S.x,S.y,S.z))*100.+(Lie.RotateVector(Ahead)-Whole.RotateVector(Ahead))*Own,FVector(Own));
        }
        if(!T.bMoved) T.Was[K]=T.Now[K];
        Row->BatchUpdateInstancesTransforms(0,T.Now[K],T.Was[K],true,false,true); KeepRolled(Row); T.Was[K]=T.Now[K];
    }
    // ---- The turtle with its two paddles, and the crab.
    FTransform Beasts[4];
    {
        const auto& Q=B.turtle; const auto S=Bak::At(Q.u,Q.w,Q.z); const double Stroke=FMath::Sin(Q.beat)*34.,Lift=FMath::Cos(Q.beat)*13.;
        Beasts[0]=FTransform(FQuat(FRotator(FMath::RadiansToDegrees(Q.pitch),FMath::RadiansToDegrees(S.yaw+Q.yaw),4.*FMath::Sin(Q.beat*.5))),(Ship+FVector(S.x,S.y,S.z))*100.,FVector(1.1));
        Beasts[1]=FTransform(FQuat(FRotator(0.,Stroke,Lift)),FVector(30.,-30.,13.))*Beasts[0]; Beasts[2]=FTransform(FQuat(FRotator(0.,-Stroke,-Lift)),FVector(30.,30.,13.))*Beasts[0];
        const auto& C=B.crab; const auto G=Bak::At(C.u,Bak::Deep-.62,.21+C.up-.16*C.in); const double Waves=C.wave>=0. && FMath::Fmod(C.wave,3.)<1.1?FMath::Sin(C.wave*13.)*11.:0.,Walks=FMath::Min(1.,FMath::Abs(C.v));
        Beasts[3]=FTransform(FQuat(FRotator(0.,FMath::RadiansToDegrees(G.yaw)-90.+6.*Walks*FMath::Sin(Now*17.),Waves+5.*Walks*FMath::Sin(Now*21.))),(Ship+FVector(G.x,G.y,G.z+.015*Walks*FMath::Abs(FMath::Sin(Now*21.))))*100.,FVector(1.35));
    }
    for(int K=0;K<4;K++) if(auto* Row=T.Beast[K]) { if(!T.bMoved) T.Last[K]=Beasts[K]; const TArray<FTransform> One={Beasts[K]},Old={T.Last[K]}; Row->BatchUpdateInstancesTransforms(0,One,Old,true,false,true); KeepRolled(Row); T.Last[K]=Beasts[K]; }
    T.bMoved=true;
}
