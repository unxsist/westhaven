// The pillow fight as he sees and hears it: the pillow in his hand and over his head, the feathers, the penguin that rocks, and the pillows of his friends.
// The rules are in IslandKussen.cpp, the models in Tools/house/tuimel.py, the swing of his arms in IslandAlive.cpp. Drawn after he himself is drawn.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;
double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

// What a friend tells: 1 = he has a pillow or no longer, 2 = it came down here (Seed bit 4: it burst), 3 = how the penguin goes (Seed from 4: which one).
void AIslandPilot::KussenHeard(int Who,const FTouch& What)
{
    auto& T=Thuiswerk->Fight; Kussen& K=Game.kussen; const int Kind=int(What.Seed&15u);
    if(Kind==3) { K.Heard(int(What.Seed>>4&1u),What.A,What.B,What.C,What.D,What.At.X,What.At.Y); return; }
    FThuis::FFight::FMate* Seat=nullptr;
    for(auto& M:T.Mates) if(M.Who==Who) Seat=&M;
    if(!Seat) for(auto& M:T.Mates) if(M.Who<0 || Game.time-M.Heard>9. || M.Heard>Game.time) { Seat=&M; break; }
    if(!Seat) return;
    Seat->Who=Who; Seat->Heard=Game.time; Seat->bHolds=Kind==2 || (What.Seed>>4&1u);
    if(Kind!=2) { if(What.Seed>>5&1u) Seat->Swing=Game.time; return; }
    const double Soft=FMath::Clamp(1.15-FVector::Dist(What.At,EyeIn(Game.aboard))/26.,0.,1.);
    const bool bMe=K.Struck(Game,What.At.X,What.At.Y,What.At.Z,What.A,What.B), bBurst=What.Seed>>4&1u;
    KussenPoof(What.At,What.A,bBurst?3.:bMe?1.6:.7,Soft);
}

void AIslandPilot::KussenPoof(const FVector& At,double Yaw,double Big,double Loud)
{
    if(Loud<=0.) return;
    const ESound Whump=Klank(TEXT("kussen"),ESound::landing_thud);
    Sounds.Play(Whump,FMath::Min(1.,.45+.25*Big)*Loud,0.,Whump==ESound::landing_thud?1.75:1.25-.12*Big); Sounds.Play(ESound::leaf_burst,.22*Big*Loud,0.,1.5);
    const FVector Way=bVaart && Game.aboard?Vaart.TransformVectorNoScale(FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),.35)):FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),.35);
    Toon(EToon::Veren,AanM(At,Game.aboard),.8*Big,Way*(1.2+.5*Big));
    if(Big>2.5) { Toon(EToon::Pof,AanM(At,Game.aboard),1.); Sounds.Play(ESound::pop,.7*Loud,0.,.6); }
}

void AIslandPilot::AnimateKussen(double Dt)
{
    if(!Thuiswerk || !Thuiswerk->Fight.Pillows || !Game.kussen.ready) return;
    auto& T=Thuiswerk->Fight; Kussen& K=Game.kussen; const double Now=Game.time;
    const Pose& P=Game.Player(); const FVector Me(P.x,P.y,P.z), Way(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.), Side(-Way.Y,Way.X,0.);
    const bool bAboard=Game.aboard;
    // For the films (kussen= in a list of pictures): he has one already.
    if(!bTest || IslandTune(TEXT("kussen"),0.)<.5) T.bGave=false; else if(!T.bGave && Dt>0.) { T.bGave=true; if(!K.holds) K.Begin(Game,"kussens"); }
    // ---- The penguins roll on their round foot.
    for(int i=0;i<2;i++) if(auto* Body=T.Pops[i]) {
        const auto& Q=K.pops[size_t(i)]; const bool bNear=FVector::Dist(EyeIn(Q.deck),FVector(Q.x,Q.y,Q.z))<70.;
        if(bNear!=T.bSeen[i] || Dt==0.) { T.bSeen[i]=bNear; Body->SetVisibility(bNear); }
        if(!bNear) continue;
        const double Lean=FMath::Sqrt(Q.ax*Q.ax+Q.ay*Q.ay), S=Lean>1.e-6?FMath::Sin(Lean)/Lean:1.;
        const FQuat Tip=FQuat::FindBetweenNormals(FVector::UpVector,FVector(Q.ax*S,Q.ay*S,FMath::Cos(Lean)).GetSafeNormal());
        const FVector Ball(Q.x+Kussen::Round*Q.ax,Q.y+Kussen::Round*Q.ay,Q.z+Kussen::Round);
        const double Hit=.10*FMath::Exp(-T.Since[i]*7.)*FMath::Cos(T.Since[i]*24.); T.Since[i]+=Dt;
        Body->SetRelativeTransform(FTransform(Tip*FQuat(FVector::UpVector,Q.turn),(Ball-Tip.RotateVector(FVector(0.,0.,Kussen::Round)))*100.,FVector(1.+Hit*.6,1.+Hit*.6,1.-Hit)));
        const FVector At(Q.x,Q.y,Q.z+.9); const double Soft=FMath::Clamp(1.12-FVector::Dist(EyeIn(Q.deck),At)/24.,0.,1.);
        if(T.bKnown && Dt>0. && Soft>0.) {
            if(Q.knocks!=T.Knocks[i]) {
                T.Since[i]=0.; const double Hard=FMath::Clamp(Q.hard,.2,1.5);
                Sounds.Play(ESound::boing,.30*Hard*Soft,0.,1.35-.25*Hard);
                if(Now>T.NextCry || T.NextCry>Now+3.) { T.NextCry=Now+.6; Sounds.Play(Klank(TEXT("pinguin"),ESound::duck_quack),(.30+.25*Hard)*Soft,0.,Effects.Random.FRandRange(1.05f,1.35f)); }
            }
            if(Q.floors!=T.Floors[i]) { Sounds.Play(ESound::landing_thud,.35*Q.hard*Soft,0.,1.4); Sounds.Play(ESound::boing,.3*Soft,0.,.7); Toon(EToon::Stofring,AanM(FVector(Q.x+1.2*Q.ax,Q.y+1.2*Q.ay,Q.z+.05),Q.deck),.35); }
            if(Q.bounces!=T.Bounces[i]) { Sounds.Play(Klank(TEXT("trampoline"),ESound::boing),.6*Soft,0.,1.1); Sounds.Play(ESound::kids_yay,.35*Soft,0.,1.2); AlbumAsk(TEXT("kussen"),-1,-1,.35); }
        }
        T.Knocks[i]=Q.knocks; T.Floors[i]=Q.floors; T.Bounces[i]=Q.bounces;
        // Mine is told once for every knock: from there on it goes the same way in both games.
        if(Q.mine!=T.Mine[i]) { T.Mine[i]=Q.mine; if(T.bKnown && HomeOthers.Num() && HomeTold.Num()<16) { FTouch Tell; Tell.Nook=FName(TEXT("kussen")); Tell.Seed=3u|uint32(i)<<4; Tell.At=FVector(Q.turn,Q.spin,0.); Tell.A=float(Q.ax); Tell.B=float(Q.ay); Tell.C=float(Q.vx); Tell.D=float(Q.vy); HomeTold.Add(Tell); } }
    }
    // ---- His own blows.
    if(T.bKnown && Dt>0.) {
        if(K.swings!=T.Swings) { Sounds.Play(ESound::whoosh,.30,0.,1.45); if(K.swings%5==0) Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.35,0.,1.1); }
        if(K.blows!=T.Blows) {
            const bool bHit=K.hits!=T.Hits, bBurst=K.bursts!=T.Bursts; const FVector At(K.blowX,K.blowY,K.blowZ);
            bool bMate=false; for(const FOther& Mate:HomeOthers) if(Mate.bFoot && FVector::Dist2D(Mate.At,At)<1.05 && FMath::Abs(Mate.At.Z+.75-At.Z)<1.3) { bMate=true; T.Friends++; }
            if(bHit || bMate) { KussenPoof(At,K.blowYaw,bBurst?3.:.9+.1*K.row,1.); Wreck.Jolt=FMath::Max(Wreck.Jolt,bBurst?.05:.022); }
            else Toon(EToon::Veren,AanM(At,bAboard),.12,Way*1.5);
            if(bBurst) { Sounds.Play(ESound::kids_yay,.6,0.,1.05); Lore.Confetti=FMath::Max(Lore.Confetti,.6); AlbumAsk(TEXT("kussen"),HomeOthers.Num()?0:-1,-1,.12); }
            else if(bMate) { Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.4,0.,1.); if(T.Friends%4==1) AlbumAsk(TEXT("kussen"),0,-1,.1); }
            if(HomeOthers.Num() && HomeTold.Num()<16) { FTouch Tell; Tell.Nook=FName(TEXT("kussen")); Tell.Seed=2u|(bBurst?16u:0u); Tell.At=At; Tell.A=float(K.blowYaw); Tell.B=float(K.power); HomeTold.Add(Tell); }
        }
        if(K.struck!=T.Struck) { Sounds.Play(Klank(TEXT("samen_giechel"),ESound::kids_yay),.6,0.,1.2); Wreck.Jolt=FMath::Max(Wreck.Jolt,.05); }
        if(K.holds!=T.bHeld) Sounds.Play(ESound::pop,.35,0.,K.holds?1.1:.8);
        // Whether he has one, at every change, with every swing, and now and then.
        const uint32 State=(K.holds?16u:0u)|(K.swings!=T.Swings?32u:0u);
        if(HomeOthers.Num() && HomeTold.Num()<16 && (K.holds!=T.bHeld || K.swings!=T.Swings || (K.holds && (Now>T.NextTell || T.NextTell>Now+4.)))) { T.NextTell=Now+3.; HomeTold.Add({FName(TEXT("kussen")),1u|State,Me}); }
    }
    T.bKnown=true; T.Swings=K.swings; T.Blows=K.blows; T.Hits=K.hits; T.Bursts=K.bursts; T.Struck=K.struck; T.bHeld=K.holds;
    // ---- The pillows. One hangs from his hand; in a blow it stands on both his hands, away from his chest.
    TArray<FTransform> Row; constexpr int Room=FThuis::FFight::Room;
    const auto Lay=[&](const FVector& Mid,const FVector& Along,const FVector& Flat,double Big) { Row.Add(FTransform(FRotationMatrix::MakeFromXZ(Along.GetSafeNormal(),Flat).ToQuat(),Mid,FVector(Big))); };
    if(K.holds && Game.active==Foot && !bDress) {
        FVector Hand,Axis; double At=9.;
        const FTransform Sail=bVaart && bAboard?Vaart:FTransform::Identity;
        const FVector Ahead=Sail.TransformVectorNoScale(Way), Right=Sail.TransformVectorNoScale(Side), Chest=Sail.TransformPosition((Me+FVector(0.,0.,.78*HeroTall))*100.);
        const double Fresh=K.empty>0.?FMath::Clamp((.35-K.empty)*4.,.001,1.):1.;
        T.Swell=Dt==0.?Fresh:FMath::FInterpTo(T.Swell,Fresh,Dt,Fresh<T.Swell?30.:11.);
        FVector Along,Mid,Flat;
        if(HeroBoth(Hand,At)) {
            const double In=FMath::SmoothStep(0.,.10,At)*(1.-FMath::SmoothStep(.66,.84,At));
            Along=(Hand-Chest).GetSafeNormal(); Mid=Hand+Along*30.*HeroTall; Flat=(Along^Right).GetSafeNormal();
            FVector Low,Up; if(In<1. && HeroGrip(Low,Up)) { Mid=FMath::Lerp(Low-Up*8.+Ahead*6.,Mid,In); Along=FMath::Lerp(Up,Along,In); }
        } else if(HeroGrip(Hand,Axis)) { Along=(Axis+Ahead*.35-Right*.25).GetSafeNormal(); Mid=Hand+Along*16.*HeroTall+FVector(0.,0.,1.2*FMath::Sin(Now*2.2)); Flat=Right; }
        else { Along=Ahead; Mid=Chest+Ahead*34.-FVector(0.,0.,10.); Flat=FVector::UpVector; }
        if(T.Swell>.01) Lay(Mid,Along,Flat,HeroTall*T.Swell);
    }
    for(auto& M:T.Mates) if(M.Who>=0 && M.bHolds && Now-M.Heard<9. && M.Heard<=Now) for(const FOther& Mate:HomeOthers) if(Mate.Who==M.Who && Mate.bFoot && Row.Num()<Room) {
        const FVector Ahead(FMath::Cos(Mate.Yaw),FMath::Sin(Mate.Yaw),0.), Right(-Ahead.Y,Ahead.X,0.); const double S=Now-M.Swing;
        FVector Along=(FVector::UpVector+Ahead*.35).GetSafeNormal(), Mid=Mate.At+Ahead*.32+Right*.26+FVector(0.,0.,.98);
        if(S>=0. && S<Kussen::Long) {      // over his head and down before him
            const double A=S<.2?FMath::Lerp(1.2,2.3,S/.2):S<.42?FMath::Lerp(2.3,-.15,FMath::Square((S-.2)/.22)):FMath::Lerp(-.15,1.2,FMath::SmoothStep(.42,Kussen::Long,S));
            Along=Ahead*FMath::Cos(A)+FVector::UpVector*FMath::Sin(A); Mid=Mate.At+FVector(0.,0.,.95)+Along*.66;
        }
        const FTransform One=Aan(FTransform(FRotationMatrix::MakeFromXZ(Along,Right).ToQuat(),Mid*100.,FVector(1.)),bAboard); Row.Add(One);
    }
    const bool bShow=Row.Num()>0; if(bShow!=T.Pillows->IsVisible()) T.Pillows->SetVisibility(bShow);
    if(bShow) { const FVector There=Row[0].GetLocation(); while(Row.Num()<Room) Row.Add(FTransform(FQuat::Identity,There,FVector(.0005))); T.Pillows->BatchUpdateInstancesTransforms(0,Row,true,true,false); }
}
