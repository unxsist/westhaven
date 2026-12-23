// Koepeldorp lives: domes that give way and sing, bells, sails, the cabin on its rope, boats that rock (IslandKoepel.cpp says when). IslandKoepel.inl puts them down.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;
using KDoes=koepel::Does;

void AIslandPilot::AnimateKoepel(double Dt)
{
    auto& V=Koepel; if(!V.Domes[0] || Dt<=0.) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Mid(koepel::X-45.,koepel::Y,25.); const double Away=FVector::Dist2D(Eye,Mid);
    const double T=Game.time;
    // The sails turn for whoever sees them from the castle too.
    if(Away<1100.) for(int K=0;K<2 && K<int(koepel::Mills().size());K++) if(V.Sails[K]) V.Sails[K]->SetWorldRotation(FQuat(FVector::UpVector,koepel::Mills()[size_t(K)].yaw-PI*.5)*FQuat(FVector::RightVector,FMath::Fmod(T*(.42+.07*K),2.*PI)));
    if(Away>420.) return;
    // ---- The boats rock, each in its own time.
    for(int K=0;K<5 && K<int(koepel::Boats().size());K++) if(auto* One=V.Boats[K]) {
        const auto& B=koepel::Boats()[size_t(K)]; const double Big=B.half>3.?.6:1.;
        One->SetWorldLocationAndRotation(FVector(B.x,B.y,.05*Big*FMath::Sin(T*1.1+K*1.9)-.02)*100.,FRotator(1.5*Big*FMath::Sin(T*.93+K*2.3),FMath::RadiansToDegrees(B.yaw),2.6*Big*FMath::Sin(T*1.27+K*1.1)));
    }
    // ---- Who is there: he himself on foot, and the friends in this world.
    const Pose& Me=Game.Player(); const bool bWalks=Game.active==Foot && Game.riding<0;
    TArray<koepel::Someone,TInlineAllocator<9>> Who; Who.Add({Me.x,Me.y,Me.z,bWalks});
    for(int K=0;K<Gevel.Others.Num() && K<8;K++) { const FVector& O=Gevel.Others[K]; Who.Add({O.X,O.Y,O.Z,true}); }
    V.Out.clear(); V.Life.Step(FMath::Min(Dt,.1),std::span<const koepel::Someone>(Who.GetData(),size_t(Who.Num())),V.Out);
    const auto Sound=[&](ESound Which,double Gain,const FVector& At,double Rate,double Near=22.) { Sounds.PlayAt(Which,Gain,At-Eye,ViewYaw,Near,Rate); };
    constexpr int Tones[koepel::Rows-1]={0,2,4,5,7,9,11,12}; const auto Pitch=[&](int Semi) { return FMath::Pow(2.,Semi/12.); };
    const FVector Gate(koepel::X-koepel::PoortR,koepel::Y,koepel::Level(koepel::Rows-1)+5.);
    for(const koepel::Event& E:V.Out) {
        const auto& D=koepel::Domes()[size_t(E.dome)]; const FVector At(D.x,D.y,D.z+2.1); const int Tone=Tones[D.row];
        switch(E.what) {
        case KDoes::Note: Sound(ESound::piano_note,.8,At,Pitch(Tone),26.); Sound(ESound::boing,.32,At,.8*Pitch(Tone),18.); Toon(EToon::Glitter,At,.5+.08*E.count); break;
        case KDoes::Together: for(int S:{0,4,7,12}) Sound(ESound::piano_note,.6,At,Pitch(Tone+S),28.); Sound(ESound::boing,.4,At,.7,20.); Toon(EToon::Hartjes,At+FVector(0.,0.,.6),1.2); Toon(EToon::Glitter,At,1.2); break;
        case KDoes::Row: V.Wave=0.; Sound(ESound::kids_yay,.6,Mid,1.05,60.); Sound(ESound::chime_win,.5,At,1.,40.); for(const auto& O:koepel::Domes()) Toon(EToon::Confetti,FVector(O.x,O.y,O.z+2.6),1.1); break;
        }
    }
    // ---- The domes: pressed in under his feet and back again; after a whole row a wave runs up through the village. The one that waits for him breathes.
    if(V.Wave>=0.) { V.Wave+=Dt; if(V.Wave>4.) V.Wave=-1.; }
    const int Next=bWalks?V.Life.Next(0):-1;
    for(int K=0;K<16 && K<int(koepel::Domes().size());K++) if(auto* One=V.Domes[K]) {
        const auto& D=koepel::Domes()[size_t(K)]; double In=V.Life.Pressed(K);
        if(V.Wave>=0.) { const double U=V.Wave-D.row*.22; if(U>0. && U<1.6) In+=.7*FMath::Sin(U*11.)*FMath::Exp(-U*2.4); }
        if(K==Next) In+=.16*FMath::Sin(T*6.);
        if(FMath::Abs(In)<.002 && FMath::Abs(V.Shown[K])<.002) continue;
        V.Shown[K]=In; One->SetWorldScale3D(FVector(1.-.09*In,1.-.09*In,1.+.24*In));
    }
    if(Next>=0 && T>V.NextGlint) { V.NextGlint=T+.55; const auto& D=koepel::Domes()[size_t(Next)]; Toon(EToon::Glitter,FVector(D.x,D.y,D.z+2.3),.55); }
    // ---- The bells: all five for a whole row, and a quick run for whoever walks through the gate.
    if(bWalks && FMath::Abs(Me.x-Gate.X)<1.1 && FMath::Abs(Me.y-Gate.Y)<2.8 && Me.z>koepel::Level(koepel::Rows-1)-1.) { if(!V.bUnder) { V.bUnder=true; V.Run=0; V.NextBell=T; } } else V.bUnder=false;
    const bool bAll=V.Life.ringing>0.;
    if((bAll || V.Run<5) && T>=V.NextBell) {
        constexpr int Peal[8]={2,1,3,0,4,2,0,4},Bell[5]={0,4,7,9,12}; const int K=bAll?Peal[V.Beat++&7]:V.Run; if(!bAll) V.Run++; else V.Run=5;
        V.NextBell=T+(bAll?.30:.17); V.Hit[K]=1.; Sound(ESound::church_bell,bAll?.42:.30,Gate,1.25*Pitch(12-Bell[K]),bAll?60.:30.);
    }
    for(int K=0;K<5;K++) if(auto* One=V.Bells[K]; One && V.Hit[K]>.001) { V.Hit[K]=FMath::Max(0.,V.Hit[K]-Dt*.45); One->SetWorldRotation(FRotator(0.,-90.,FMath::RadiansToDegrees(.62*V.Hit[K]*FMath::Sin((1.-V.Hit[K])*30.)))); }
    // ---- The cabin: with whoever is in it; else it waits at the end where he is.
    if(V.Cabin) {
        const Waypoint Low=koepel::At(koepel::RopeLowR,koepel::RopeA,koepel::Level(0)+.06),High=koepel::At(koepel::RopeHighR,koepel::RopeA,koepel::Level(koepel::Rows-1)+.06);
        const FVector A(Low.x,Low.y,Low.z),B(High.x,High.y,High.z),Way=B-A; double Goal=-1.;
        const auto Along=[&](const FVector& P,double& U) { U=FVector::DotProduct(P-A,Way)/Way.SizeSquared(); return U>.004 && U<.996 && FVector::Dist(P,A+Way*U)<1.2; };
        double U; const FVector P(Me.x,Me.y,Me.z);
        if(Game.riding>=0 && !FCStringAnsi::Strcmp(Game.chutes[size_t(Game.riding)].id,"koepelcabine")) { Along(P,U); V.At=FMath::Clamp(U,0.,1.); Goal=V.At; }
        for(const FVector& O:Gevel.Others) if(Goal<0. && Along(O,U)) { V.At=FMath::Clamp(U,0.,1.); Goal=V.At; }
        if(Goal<0.) { Goal=FVector::Dist(P,A)<FVector::Dist(P,B)?0.:1.; const double Step=Dt*.22; V.At=FMath::Abs(Goal-V.At)<Step?Goal:V.At+FMath::Sign(Goal-V.At)*Step; }
        const bool bMoves=FMath::Abs(V.At-V.Was)>1.e-5; if(bMoves && T>V.NextClick) { V.NextClick=T+.42; Sound(ESound::coaster_clack,.07,A+Way*V.At,.8,14.); } V.Was=V.At;
        V.Cabin->SetWorldLocationAndRotation((A+Way*V.At)*100.,FRotator(bMoves?.8*FMath::Sin(T*2.1):0.,FMath::RadiansToDegrees(koepel::Around(koepel::RopeA))-90.,bMoves?1.1*FMath::Sin(T*1.6):0.));
    }
}
