// Ringing the bell: he walks up to a front door, it goes ding-dong, the door swings open and somebody is at home. Every house has
// its own secret behind the door (a cat on a robot vacuum cleaner, a very long dachshund, a hall full of balls, an eye as big as the
// door, a yeti in pyjamas ...), and in between simply the people who live there. Leaves and figures: Tools/gevel/bezoek.py; the
// doors are hung by IslandGevel.inl from the table that comes out of the models.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "IslandStir.h"
#include "IslandTownsfolk.inl"

using namespace island;

namespace gevelbel
{
enum EGuest : uint8 { Family, Cat, Penguin, Foam, Ghost, Trunk, Balloons, Balls, Peeper, Nest, Chicks, Party, Dachshund, Yeti, Guests };
constexpr double Lasts[Guests]={5.4,10.,8.6,7.6,6.6,7.6,4.6,6.,7.6,8.6,10.5,7.6,13.5,7.6};
constexpr int Rowed=9, Many=40;
double Ease(double T) { T=FMath::Clamp(T,0.,1.); return T*T*(3.-2.*T); }
double Span(double T,double A,double B) { return Ease((T-A)/FMath::Max(1.e-4,B-A)); }
// In between A and B it is there, with a soft beginning and end of `K` seconds.
double Stay(double T,double A,double B,double K) { return Span(T,A,A+K)*(1.-Span(T,B-K,B)); }
uint32 Mix(uint32 X) { X^=X>>16; X*=0x7feb352dU; X^=X>>15; X*=0x846ca68bU; return X^(X>>16); }
const FTransform Gone(FQuat::Identity,FVector(0.,0.,-9000.),FVector(.001));
using IslandTown::EDo;
}
using namespace gevelbel;

// Somebody in the doorway: one of the people of the town, drawn by himself.
void AIslandPilot::GevelPerson(int Slot,int Who,int Do,double Frame,const FTransform* At)
{
    auto& One=Gevel.Persons[Slot];
    if(!At) { if(One.Body && One.Body->IsVisible()) One.Body->SetVisibility(false); return; }
    Who=FMath::Clamp(Who,0,TownCount()-1);
    if(!One.Body) {
        One.Body=NewObject<UInstancedStaticMeshComponent>(this);
        One.Body->SetupAttachment(GetRootComponent()); One.Body->SetMobility(EComponentMobility::Movable);
        One.Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); One.Body->SetNumCustomDataFloats(Rowed);
        One.Body->SetHasPerInstancePrevTransforms(true); One.Body->bAffectDistanceFieldLighting=false;
        One.Body->AddInstance(Gone,true); One.Body->RegisterComponent(); One.Who=-1;
    }
    if(One.Who!=Who) {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*TownMesh(Who)); if(!Mesh) return;
        One.Body->SetStaticMesh(Mesh); One.Who=Who; One.Was=*At; One.Row=-1.f;
    }
    if(!One.Body->IsVisible()) { One.Body->SetVisibility(true); One.Was=*At; One.Row=-1.f; }
    const auto& R=IslandTown::Rows[IslandTown::People[Who].Rig][Do];
    const float Row=float(R.First+FMath::Fmod(FMath::Max(0.,Frame),double(FMath::Max<int>(1,R.Frames))));
    const float Old=One.Row>=0.f && FMath::Abs(Row-One.Row)<4.f?One.Row:Row;
    const float C[Rowed]={.5f,1.f,Row,Old,Row,Old,0.f,0.f,0.f};
    for(int k=0;k<Rowed;k++) One.Body->SetCustomDataValue(0,k,C[k],false);
    One.Body->BatchUpdateInstancesTransforms(0,{*At},{One.Was},true,true,false);
    One.Was=*At; One.Row=Row;
}

// Somebody else rang (a friend in another game): the same door opens here, with the same surprise.
void AIslandPilot::GevelRing(const FVector& At,int What)
{
    if(What>=1000) { HamletHeard(At,What-1000); return; }                 // a gong or a horn on the square of a hamlet (IslandHamletShow.cpp)
    int Best=-1; double Least=4.;
    for(int k=0;k<Gevel.Bells.Num();k++) { const double D=FVector::DistSquared(Gevel.Bells[k].At,At); if(D<Least) { Least=D; Best=k; } }
    if(Best>=0) GevelOpen(Best,FMath::Clamp(What,0,int(Guests)-1),false);
}

bool AIslandPilot::GevelOpen(int Which,int What,bool bTell)
{
    auto& G=Gevel;
    for(const auto& V:G.Visits) if(V.Bell==Which) return false;
    auto& B=G.Bells[Which];
    auto* V=G.Visits; while(V<G.Visits+UE_ARRAY_COUNT(G.Visits) && V->Bell>=0) V++;
    if(V==G.Visits+UE_ARRAY_COUNT(G.Visits)) return false;
    const uint32 Luck=Mix(B.Seed+977U*uint32(B.Count));
    if(What<0) {
        // The secret of this house first, then who lives there, then a secret of somebody else, and so on.
        const int Own=1+int(B.Seed%uint32(Guests-1));
        What=B.Count%2?int(Family):B.Count%4==0?Own:1+int(Luck%uint32(Guests-1));
        for(int Try=0;Try<Guests && What!=Family;Try++) {
            bool bBusy=What==G.Last; for(const auto& O:G.Visits) bBusy|=O.Bell>=0 && O.What==What;
            if(!bBusy) break;
            What=1+What%(Guests-1);
        }
    }
    B.Count++;
    for(const auto& O:G.Visits) if(O.Bell>=0 && O.What==What && What!=Family) return false;
    *V=FGevel::FVisit(); V->Bell=Which; V->What=What; V->Luck=Luck; V->bMine=bTell; G.Last=What;
    if(bTell) G.Told.Add(FVector4(B.At.X,B.At.Y,B.At.Z,double(What)));
    return true;
}

void AIslandPilot::AnimateBells(double Dt)
{
    auto& G=Gevel;
    if(!G.Bells.Num()) return;
    const Pose& P=Game.Player();
    const FVector Me(P.x,P.y,P.z),Eye=Camera->GetComponentLocation()*.01;
    const bool bFoot=Game.active==Foot && !Game.space.aboard && !Game.Swimming();
    const double T=Game.time;
    auto& Dice=Effects.Random;

    // ---- Who stands at a door? He himself rings; what a friend does comes in through GevelRing.
    if(bFoot && Dt>0.) {
        for(int k=0;k<G.Bells.Num();k++) {
            auto& B=G.Bells[k];
            const double X=Me.X-B.At.X,Y=Me.Y-B.At.Y,Far=X*X+Y*Y;
            if(Far>5.*5.) { if(B.bStood && Far>7.*7.) B.bStood=false; continue; }
            const double Out=X*FMath::Cos(B.Yaw)+Y*FMath::Sin(B.Yaw),Side=FMath::Abs(X*FMath::Sin(B.Yaw)-Y*FMath::Cos(B.Yaw));
            const bool bAt=Out>-.6 && Out<1.25 && Side<B.Wide*.5+.45 && FMath::Abs(Me.Z-B.At.Z)<1.3;
            if(!bAt) { if(Out>2.3 || Side>B.Wide*.5+1.4) B.bStood=false; continue; }
            // A second time without going away: he jumps before the door, or waits a while.
            const bool bAgain=B.bStood && T>B.Shut+.4 && (News.Jump<=Dt || T>B.Shut+9.);
            if((!B.bStood || bAgain) && T>B.Shut+.4 && GevelOpen(k,-1,true)) B.bStood=true;
        }
    }
    // The horn of a car before a house does it as well: the nearest door in front of him.
    if(!bFoot && News.Horn<=Dt && Dt>0. && !Game.Flying()) {
        int Best=-1; double Least=FMath::Square(17.);
        for(int k=0;k<G.Bells.Num();k++) {
            const auto& B=G.Bells[k]; const double Far=FVector::DistSquared2D(B.At,Me);
            if(Far<Least && FMath::Abs(B.At.Z-Me.Z)<4. && (Me.X-B.At.X)*FMath::Cos(B.Yaw)+(Me.Y-B.At.Y)*FMath::Sin(B.Yaw)>1.) { Least=Far; Best=k; }
        }
        if(Best>=0 && T>G.Bells[Best].Shut+.4) GevelOpen(Best,-1,true);
    }

    for(int v=0;v<int(UE_ARRAY_COUNT(G.Visits));v++) {
        auto& V=G.Visits[v];
        auto* Lamp=G.Lamps[v];
        if(V.Bell<0) continue;
        auto& B=G.Bells[V.Bell];
        const double Was=V.T; V.T+=Dt;
        const FVector2D Out(FMath::Cos(B.Yaw),FMath::Sin(B.Yaw)),Side(Out.Y,-Out.X);
        const auto On=[&](double X,double Y,double Up) { return FVector(B.At.X+Side.X*X+Out.X*Y,B.At.Y+Side.Y*X+Out.Y*Y,B.At.Z+Up); };
        const double Near=FMath::Square(FMath::Clamp(1.-FVector::Dist(Eye,B.At)/45.,0.,1.));
        const auto Beat=[&](double When) { return Was<When && V.T>=When; };
        const auto Hear=[&](double When,ESound What,double Gain,double Rate=1.) { if(Beat(When) && Near>.004) Sounds.Play(What,Gain*Near,0.,Rate); };
        const double Heading=FMath::RadiansToDegrees(B.Yaw)-90.;
        // Where he stands, seen from the door: to the side and out of it.
        const FVector2D Rel(Me.X-B.At.X,Me.Y-B.At.Y);
        const double Mx=Rel.X*Side.X+Rel.Y*Side.Y,My=Rel.X*Out.X+Rel.Y*Out.Y;
        const double Far=FMath::Sqrt(FVector::DistSquared2D(Me,B.At));

        // ---- Ding-dong, and the door.
        constexpr double Rung=.85,Swing=.55;
        const double S=V.T-Rung,L=Lasts[V.What];
        Hear(.02,ESound::ding,.55,1.12); Hear(.36,ESound::ding,.55,.84);
        Hear(Rung,ESound::gate_creak,.16,1.9); Hear(Rung+L-.1,ESound::gate_creak,.12,2.2); Hear(Rung+L+.42,ESound::crash_boxes,.05,1.7);
        const double Open=Span(S,0.,Swing)*(1.-Span(S,L-.05,L+.5));
        if(FMath::Abs(Open-B.Open)>1.e-4 || B.Open>0.) {
            B.Open=Open;
            for(int n=0;n<B.Leaves;n++) if(B.Body && B.Index[n]>=0) {
                FTransform Now=B.Hung[n]; Now.SetRotation(FQuat(FVector::UpVector,(n?1.:-1.)*1.50*Open*(1.+.04*FMath::Sin(S*9.)*FMath::Exp(-FMath::Max(0.,S)*2.5)))*B.Hung[n].GetRotation());
                B.Body->UpdateInstanceTransform(B.Index[n],Now,true,true,false);
            }
        }
        FLinearColor Glow(1.f,.80f,.52f); double Lit_=16.*Open;

        // ---- Whoever it is.
        const auto Body=[&](const TCHAR* Name) -> UStaticMeshComponent* { auto** Found=G.Cast.Find(FName(Name)); return Found?*Found:nullptr; };
        const auto Put=[&](const TCHAR* Name,const FVector& At,double Turn,const FVector& Size=FVector(1.),const FQuat& Tilt=FQuat::Identity) {
            auto* C=Body(Name); if(!C) return;
            if(!C->IsVisible()) { C->SetVisibility(true); C->ResetSceneVelocity(); }
            C->SetWorldTransform(FTransform(FQuat(FRotator(0.,Heading+Turn,0.))*Tilt,At*100.,Size));
        };
        const auto Hide=[&](std::initializer_list<const TCHAR*> Names) { for(const TCHAR* N:Names) if(auto* C=Body(N)) if(C->IsVisible()) C->SetVisibility(false); };
        const auto Spray_=[&](const FVector& At,const FVector& Way,const FLinearColor& Tint,EIslandMask Mask,double Life,double R,double Grow,double Fall,double Spin=0.) { if(Near>.02) Effects.Emit(At,Way,Tint,Mask,Life,R,Grow,Fall,Spin); };
        const auto Under=[&](double X,double Y,double From) { const FVector W=On(X,Y,From); return Y<.02?0.:FloorDrawn(W.X,W.Y,W.Z+.32)-B.At.Z; };
        const bool bEnd=S>=L+.55;
        // A tour out of the door, once round him and back in: distance along it to a place and a heading (degrees from straight out).
        if(!V.bSet) { V.bSet=true; V.Mx=FMath::Clamp(Mx,-1.1,1.1); V.My=FMath::Clamp(My,1.15,2.3); if(Far>6.) { V.Mx=0.; V.My=1.9; } }
        const auto Tour=[&](double D,double R,double& X,double& Y,double& Turn) {
            // straight to the circle, all round it, and home
            const double Cx=V.Mx,Cy=FMath::Max(V.My,R+.25),Ay=Cy-R,Round=TWO_PI*R;
            const FVector2D A(0.,-1.5),K(0.,.05),J(Cx,Ay);
            const double L0=1.55,L1=FVector2D::Distance(K,J);
            const auto Line=[&](const FVector2D& From,const FVector2D& To,double U) { X=FMath::Lerp(From.X,To.X,U); Y=FMath::Lerp(From.Y,To.Y,U); Turn=FMath::RadiansToDegrees(FMath::Atan2(-(To.X-From.X),To.Y-From.Y)); };
            if(D<L0) Line(A,K,D/L0);
            else if(D<L0+L1) Line(K,J,L1>.001?(D-L0)/L1:0.);
            else if(D<L0+L1+Round) { const double W=(D-L0-L1)/R; X=Cx+R*FMath::Sin(W); Y=Cy-R*FMath::Cos(W); Turn=FMath::RadiansToDegrees(W)-90.; }
            else if(D<L0+2.*L1+Round) Line(J,K,L1>.001?(D-L0-L1-Round)/L1:0.);
            else Line(K,A,FMath::Min(1.,(D-L0-2.*L1-Round)/L0));
            return 2.*(L0+L1)+Round;
        };
        const auto Someone=[&](int Slot,int Who,int Do,double X,double Y,double Turn,double Up=0.) {
            const FTransform At(FRotator(0.,Heading+Turn,0.),On(X,Y,Under(X,Y,.1)+Up)*100.,FVector(1.));
            GevelPerson(v*2+Slot,Who,Do,S*30.,&At);
        };
        // Who lives here: grown-ups and children of the town, never the ones with a trade of their own.
        const auto Lives=[&](int Nth) { static const int All[]={0,16,7,1,10,17,2,8,18,3,11,24,4,12,6}; return All[(B.Seed+uint32(Nth)*4U)%UE_ARRAY_COUNT(All)]; };
        const double Look=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(-Mx,FMath::Max(.6,My))),-55.,55.);

        switch(V.What) {
        case Family: {
            const int Who=Lives(B.Count/2); const bool Child=IslandTown::People[FMath::Clamp(Who,0,TownCount()-1)].Rig==2;
            static const EDo Big[]={EDo::Wave,EDo::Clap,EDo::Dance,EDo::Cheer},Small[]={EDo::Hop,EDo::Cheer,EDo::Dance,EDo::Wave};
            const double In=Span(S,.15,1.15),Back=Span(S,4.35,5.2),Y=FMath::Lerp(-1.25,-.02,In)-1.23*Back;
            const bool bWalks=S<1.15 || S>4.35;
            Someone(0,Who,int(bWalks?EDo::Walk:S<2.1?EDo::Wave:S<3.5?(Child?Small:Big)[V.Luck%4]:EDo::Wave),0.,Y,S>4.35?180.*Span(S,4.2,4.6):Look*In);
            if(Beat(Rung+1.2)) { if(Child) Sounds.Play(ESound::kids_yay,.22*Near,0.,1.1); for(int n=0;n<14;n++) Spray_(On(Dice.FRandRange(-.4f,.4f),.1,1.9),{Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f),Dice.FRandRange(.6f,2.f)},FLinearColor::MakeFromHSV8(uint8(n*18),150,255),EIslandMask::Paper,2.,.05,0.,1.6,Dice.FRandRange(-6.f,6.f)); }
            break; }
        case Cat: {
            double X,Y,Turn; const double Total=Tour(0.,.85,X,Y,Turn),D=Total*FMath::Clamp((S-.3)/8.6,0.,1.);
            Tour(D,.85,X,Y,Turn);
            V.Z=FMath::FInterpTo(V.Z,Under(X,Y,V.Z+.05),Dt,14.);
            Put(TEXT("Stofkat"),On(X,Y,V.Z+.004*FMath::Sin(S*40.)),Turn,FVector(1.15),FQuat(FVector::ForwardVector,.03*FMath::Sin(S*5.)));
            if(S>.2 && S<9.2 && Near>.02) Sounds.Hold(ESound::lift_hum,.10*Near,2.1);
            Hear(Rung+1.1,ESound::cat_meow,.5,1.); Hear(Rung+5.4,ESound::cat_meow,.42,1.18);
            if(S>.5 && S<8.6 && T>V.Next) { V.Next=T+.09; Spray_(On(X,Y,V.Z+.05),{Dice.FRandRange(-.2f,.2f),Dice.FRandRange(-.2f,.2f),.25},FLinearColor(.75f,.95f,1.f,.7f),EIslandMask::Halo,.7,.03,.05,-.2); }
            if(bEnd) Hide({TEXT("Stofkat")});
            break; }
        case Penguin: {
            Glow=FLinearColor(.62f,.86f,1.f);
            const double In=Span(S,.2,2.1),Slide=Span(S,6.4,7.3);
            V.Zs[0]=FMath::FInterpTo(V.Zs[0],FMath::Clamp(My-.85,-.20,.35),Dt,5.);      // in front of him, not in him
            const double Y=FMath::Lerp(-1.3,V.Zs[0],In)-2.*Slide,Waddle=S<2.1?1.:S>5.2 && S<6.?.6:0.,Hop=.16*FMath::Abs(FMath::Sin((S-2.9)*6.3))*Stay(S,2.9,4.9,.15);
            const double Turn=(S>5.2?180.*Span(S,5.2,6.):Look*In)+8.*Waddle*FMath::Sin(S*9.);
            const double Belly=Span(S,6.05,6.4);
            const FQuat Tilt=FQuat(FVector::RightVector,.22*Waddle*FMath::Sin(S*9.))*FQuat(FVector::ForwardVector,-1.45*Belly);
            const double Z=Under(0.,Y,.1)+Hop+.16*Belly;
            Put(TEXT("Pinguin"),On(0.,Y,Z),Turn,FVector(1.),Tilt);
            const FQuat Whole=FQuat(FRotator(0.,Heading+Turn,0.))*Tilt;
            for(int k=0;k<2;k++) {
                const double E=k?1.:-1.,Flap=(.25+.9*Stay(S,2.7,5.,.3)*(.5+.5*FMath::Sin(S*22.))+1.1*Belly);
                const FVector At=On(0.,Y,Z)+Whole.RotateVector({E*.195,0.,.50});
                if(auto* C=Body(k?TEXT("Vlerk"):TEXT("Vlerk2"))) { if(!C->IsVisible()) C->SetVisibility(true); C->SetWorldTransform(FTransform(Whole*FQuat(FVector::RightVector,-E*Flap),At*100.)); }
            }
            Hear(Rung+2.4,ESound::duck_quack,.45,.72); Hear(Rung+3.6,ESound::duck_quack,.45,.80); Hear(Rung+6.35,ESound::whoosh,.35,1.4);
            if(S>0. && S<7.4 && T>V.Next) { V.Next=T+.035; Spray_(On(Dice.FRandRange(-.4f,.4f),-.2,Dice.FRandRange(.1f,1.9f)),{Out.X*Dice.FRandRange(.3f,1.2f),Out.Y*Dice.FRandRange(.3f,1.2f),Dice.FRandRange(-.4f,.2f)},FLinearColor(.93f,.97f,1.f,.9f),Dice.FRand()<.7?EIslandMask::Halo:EIslandMask::Smoke,1.6,Dice.FRandRange(.02f,.05f),.02,.5); }
            if(bEnd) Hide({TEXT("Pinguin"),TEXT("Vlerk"),TEXT("Vlerk2")});
            break; }
        case Foam: {
            Glow=FLinearColor(.70f,.92f,1.f);
            const double Up=Span(S,.1,1.3)*(1.-Span(S,6.2,7.4)),W=B.Wide/1.12;
            Put(TEXT("Schuim"),On(0.,-1.0+.72*Up,-.02),0.,FVector(W*(.8+.2*Up),1.+.05*FMath::Sin(S*3.),FMath::Max(.05,Up*(1.05+.03*FMath::Sin(S*4.3)))));
            const double Rock=FMath::Sin(S*2.6);
            Put(TEXT("Eend"),On(.10*FMath::Sin(S*1.3),-.62+.80*Up,-.1+1.30*Up+.05*FMath::Sin(S*4.3)),Look*.7+12.*Rock,FVector(1.25),FQuat(FVector::RightVector,.12*Rock)*FQuat(FVector::ForwardVector,.10*FMath::Sin(S*3.4)));
            Hear(Rung+.2,ESound::bubbles,.6,1.); Hear(Rung+2.,ESound::duck_quack,.5,1.35); Hear(Rung+2.5,ESound::duck_quack,.5,1.55); Hear(Rung+5.,ESound::duck_quack,.4,1.2);
            if(Up>.3 && T>V.Next) { V.Next=T+.05; const double Hue=Dice.FRand(); Spray_(On(Dice.FRandRange(-.5f,.5f),-.1,Dice.FRandRange(.4f,1.5f)),{Out.X*Dice.FRandRange(.2f,1.f)+Dice.FRandRange(-.3f,.3f),Out.Y*Dice.FRandRange(.2f,1.f)+Dice.FRandRange(-.3f,.3f),Dice.FRandRange(.3f,1.1f)},FLinearColor::MakeFromHSV8(uint8(Hue*255.),50,255)*FLinearColor(1.f,1.f,1.f,.75f),EIslandMask::Halo,4.,Dice.FRandRange(.03f,.09f),.01,-.15); }
            if(bEnd) Hide({TEXT("Schuim"),TEXT("Eend")});
            break; }
        case Ghost: {
            V.Zs[0]=FMath::FInterpTo(V.Zs[0],FMath::Clamp(My-.80,-.25,.12),Dt,5.);
            const double In=Span(S,.45,.8),Back=Span(S,5.3,6.2),Hop=.12*FMath::Abs(FMath::Sin(S*7.5))*Stay(S,.8,6.2,.2),Turn=S>5.2?180.*Span(S,5.1,5.5):Look*In+360.*Span(S,3.,3.9);
            const double Tall=1.+.14*FMath::Exp(-FMath::Max(0.,S-.8)*4.)*FMath::Sin((S-.8)*22.);
            Put(TEXT("Spook"),On(0.,FMath::Lerp(-1.3,V.Zs[0],In)-1.4*Back,Hop),Turn,FVector(1./FMath::Sqrt(Tall),1./FMath::Sqrt(Tall),Tall),FQuat(FVector::RightVector,.10*FMath::Sin(S*7.5)));
            Hear(Rung+.5,ESound::poof_new,.5,.9); Hear(Rung+.75,ESound::boing,.45,.7); Hear(Rung+1.7,ESound::kids_yay,.30,1.35); Hear(Rung+3.1,ESound::whoosh,.25,1.5);
            Glow=FLinearColor(.80f,.72f,1.f);
            if(bEnd) Hide({TEXT("Spook")});
            break; }
        case Trunk: {
            const double Come=Span(S,.3,1.8)*(1.-Span(S,6.4,7.4)),Lift=Stay(S,3.4,6.2,.5);
            const FVector Root=On(0.,-1.5,1.25);
            const double Px=FMath::Clamp(Mx,-.7,.7)*.7;
            FVector Tip=FMath::Lerp(On(0.,-1.2,1.0),On(Px+.16*FMath::Sin(S*2.3),.42+.10*FMath::Sin(S*3.1),.92+.16*FMath::Sin(S*2.7)),Come);
            Tip=FMath::Lerp(Tip,On(Px*.5+.05*FMath::Sin(S*17.)*Lift,.18,1.90),Lift);
            const FVector Mid=FMath::Lerp(Root,Tip,.55)+FVector(0.,0.,-.42*Come*(1.-Lift*.4)+.0)-FVector(Out*.05,0.);
            constexpr int Rings=14; FVector Line[Rings+1];
            for(int k=0;k<=Rings;k++) { const double U=double(k)/Rings; Line[k]=Root*FMath::Square(1.-U)+Mid*(2.*U*(1.-U))+Tip*U*U; }
            for(int k=0;k<=Rings;k++) {
                const FString Name=k<Rings?FString::Printf(TEXT("Slurf%d"),k):FString(TEXT("Slurftip"));
                auto* C=Body(*Name); if(!C) continue;
                if(!C->IsVisible()) C->SetVisibility(true);
                const FVector A=k<Rings?Line[k]:Line[Rings],D=(k<Rings?Line[k+1]-Line[k]:Line[Rings]-Line[Rings-1]);
                const double Thick=FMath::Lerp(.245,.092,FMath::Pow(double(k)/Rings,.75)),Long=k<Rings?D.Size():Thick;
                C->SetWorldTransform(FTransform(FRotationMatrix::MakeFromYZ(D.GetSafeNormal(),FVector::UpVector).ToQuat(),A*100.,FVector(Thick,FMath::Max(.02,Long),Thick)));
            }
            Hear(Rung+3.5,ESound::elephant,.75,1.1); Hear(Rung+1.6,ESound::dino_snort,.35,1.4); Hear(Rung+4.5,ESound::splash_small,.5,1.2);
            if(S>4.4 && S<5.7) for(int n=0;n<5;n++) { const FVector W=(FVector(Out,0.)*Dice.FRandRange(1.2f,2.6f)+FVector(Side,0.)*(Px*1.2+Dice.FRandRange(-.5f,.5f))+FVector(0.,0.,Dice.FRandRange(1.f,2.4f))); Spray_(Tip,W,FLinearColor(.72f,.9f,1.f,.85f),n%2?EIslandMask::Drop:EIslandMask::Spray,1.2,Dice.FRandRange(.02f,.05f),.05,6.); }
            if(bEnd) { for(int k=0;k<Rings;k++) Hide({*FString::Printf(TEXT("Slurf%d"),k)}); Hide({TEXT("Slurftip")}); }
            break; }
        case Balloons: {
            // A child with too many balloons: hop, there they go.
            static const int Kids[]={0,1,2,3,4,6}; const int Who=Kids[V.Luck%6];
            const double In=Span(S,.15,1.2),Back=Span(S,3.7,4.5),Free=FMath::Max(0.,S-1.7),Y=FMath::Lerp(-1.25,-.05,In)-1.2*Back;
            if(S<L) Someone(0,Who,int(S<1.2 || S>3.6?EDo::Walk:S<2.6?EDo::Hop:EDo::Wave),-.12,Y,S>3.6?180.*Span(S,3.5,3.9):Look*In); else GevelPerson(v*2,0,0,0.,nullptr);
            const double Rise=.35*Free*Free/(1.+.28*Free);
            Put(TEXT("Ballonnen"),On(.24+.35*FMath::Sin(Free*.8),FMath::Min(Y+.22,.17)+.42*Free,1.02+Rise+.03*FMath::Sin(S*3.)),40.*FMath::Sin(Free*.6),FVector(FMath::Lerp(.55,1.,Span(Free,0.,1.2))),FQuat(FVector::RightVector,.10*FMath::Sin(S*1.7)));
            Hear(Rung+1.3,ESound::kids_yay,.3,1.05); Hear(Rung+1.75,ESound::whoosh,.22,1.7);
            break; }
        case Balls: {
            if(Beat(Rung+.12) && G.Balls) {
                for(int n=0;n<Many;n++) {
                    auto& K=G.Ball[n]; K.At=On(Dice.FRandRange(-.5f,.5f)*(B.Wide-.45),-.35-1.0*Dice.FRand(),.2+1.7*n/Many); K.Go=FVector(Out,0.)*Dice.FRandRange(.8f,3.6f)*(1.-.4*n/Many)+FVector(Side,0.)*Dice.FRandRange(-.9f,.9f)+FVector(0.,0.,Dice.FRandRange(-.2f,1.2f));
                    K.Turn=FQuat(FRotator(Dice.FRandRange(-180.f,180.f),Dice.FRandRange(-180.f,180.f),0.)); K.R=Dice.FRandRange(.15f,.21f); K.Left=20.+6.*Dice.FRand(); K.Door=V.Bell;
                    const FLinearColor C=FLinearColor::MakeFromHSV8(uint8((n*37)%256),205,255); const float D[4]={C.R,C.G,C.B,0.f}; for(int c=0;c<4;c++) G.Balls->SetCustomDataValue(n,c,D[c],false);
                    stir::Put(G.Balls,n,FTransform(K.Turn,K.At*100.,FVector(K.R/.2)),true,false);
                }
                G.BallsLive=true; G.Balls->SetVisibility(true); G.Balls->MarkRenderStateDirty();
                Sounds.Play(ESound::pins_strike,.35*Near,0.,1.35); Sounds.Play(ESound::kids_yay,.25*Near,0.,1.2);
            }
            break; }
        case Peeper: {
            Glow=FLinearColor(.75f,1.f,.55f);
            const double K=FMath::Max(B.Wide*.66,B.High/3.3),Zm=B.High*.5+.06,Y=-.30-.9*(1.-Span(S,.0,.5))-.9*Span(S,6.9,7.5);
            double Lid=.12+.88*Span(S,.9,1.5); for(double At:{2.6,2.95,5.1}) Lid*=1.-Stay(S,At,At+.24,.1); Lid*=1.-Span(S,6.4,6.8);
            const double Bx=S<2.4?.42*FMath::Sin((S-1.4)*3.2)*Stay(S,1.4,2.5,.2):0.,Follow=Span(S,2.3,2.7);
            const double Yaw2=FMath::Clamp(FMath::Atan2(-Mx,FMath::Max(.7,My-Y)),-.5,.5)*Follow+Bx,Dip=FMath::Clamp(FMath::Atan2(1.25-Zm-.0,FMath::Max(.8,My-Y)),-.35,.35)*Follow;
            Put(TEXT("Oogvel"),On(0.,Y,Zm),0.,FVector(K)); Put(TEXT("Oog"),On(0.,Y-.42*K,Zm),FMath::RadiansToDegrees(Yaw2),FVector(K),FQuat(FVector::ForwardVector,Dip));
            Put(TEXT("Ooglid"),On(0.,Y-.42*K,Zm),0.,FVector(K),FQuat(FVector::ForwardVector,1.02*Lid)); Put(TEXT("Ooglid2"),On(0.,Y-.42*K,Zm),0.,FVector(K),FQuat(FVector::ForwardVector,-.72*Lid)*FQuat(FVector::RightVector,PI));
            Hear(Rung+.6,ESound::dino_snort,.6,.62); Hear(Rung+2.6,ESound::pop,.3,.8); Hear(Rung+2.95,ESound::pop,.3,.9); Hear(Rung+4.,ESound::dino_glad,.6,.7); Hear(Rung+5.1,ESound::pop,.3,.8);
            if(bEnd) Hide({TEXT("Oogvel"),TEXT("Oog"),TEXT("Ooglid"),TEXT("Ooglid2")});
            break; }
        case Nest: {
            // A door behind the door, and a door behind that one; and then a mouse.
            const double K=B.Wide/.98,K2=K*.50,A1=Span(S,1.,1.5)*(1.-Span(S,7.5,7.9)),A2=Span(S,2.,2.5)*(1.-Span(S,6.9,7.3));
            Put(TEXT("Deurmuur"),On(0.,-.34,0.),0.,FVector(K,1.,FMath::Max(K,B.High/2.5))); Put(TEXT("Deurmuur2"),On(0.,-.62,0.),0.,FVector(K2,1.,K2));
            const double High=1.32*FMath::Max(K,B.High/2.5);
            Put(TEXT("Blad1"),On(-.30*K,-.37,0.),-88.*A1,FVector(.60*K,1.,High/2.2)); Put(TEXT("Blad3"),On(-.30*K2,-.65,0.),-88.*A2,FVector(.60*K2,.7,1.32*K2/2.2));
            Hear(Rung+.75,ESound::ding,.4,1.5); Hear(Rung+1.75,ESound::ding,.34,2.1); Hear(Rung+3.3,ESound::dino_peep,.4,1.7); Hear(Rung+4.6,ESound::dino_peep,.4,1.9); Hear(Rung+7.4,ESound::pop,.2,1.5);
            const double Run=Span(S,2.6,3.2),Home=Span(S,6.1,6.8),My2=FMath::Lerp(-1.,.05,Run)-1.05*Home,Hop=.10*FMath::Abs(FMath::Sin(S*8.))*Stay(S,3.2,5.8,.2);
            Put(TEXT("Muis"),On(0.,My2,Hop+.02*FMath::Abs(FMath::Sin(S*24.))*(Run<1. || Home>0.?1.:0.)),S>6.?180.*Span(S,5.9,6.1):Look*Run,FVector(1.),FQuat(FVector::RightVector,.16*FMath::Sin(S*8.)*Stay(S,3.2,5.8,.2)));
            if(bEnd) Hide({TEXT("Deurmuur"),TEXT("Deurmuur2"),TEXT("Blad1"),TEXT("Blad3"),TEXT("Muis")});
            break; }
        case Chicks: {
            double X,Y,Turn; const double Total=Tour(0.,1.0,X,Y,Turn);
            for(int k=0;k<7;k++) {
                Tour(FMath::Clamp((S-.35)/8.6,0.,1.)*(Total+1.8)-.30*k,1.0,X,Y,Turn); if((S-.35)/8.6*(Total+1.8)-.30*k<0.) { X=0.; Y=-1.5; Turn=0.; }
                const double Hop=.045*FMath::Abs(FMath::Sin(S*11.+k*1.7));
                V.Zs[k]=FMath::FInterpTo(V.Zs[k],Under(X,Y,V.Zs[k]+.05),Dt,11.);
                Put(*FString::Printf(TEXT("Kuiken%d"),k),On(X,Y,V.Zs[k]+Hop),Turn,FVector(k?1.:1.35),FQuat(FVector::RightVector,.16*FMath::Sin(S*11.+k*1.7)));
                if(bEnd) Hide({*FString::Printf(TEXT("Kuiken%d"),k)});
            }
            for(int n=0;n<9;n++) Hear(Rung+.7+n*.95+.2*(n%2),n%3?ESound::dino_peep:ESound::hen_cluck,.24,n%3?2.+.1*(n%4):2.2);
            break; }
        case Party: {
            const double Go=Stay(S,.2,7.3,.3);
            Glow=FLinearColor::MakeFromHSV8(uint8(FMath::Fmod(S*150.,256.)),225,255); Lit_=60.*Go;
            const int A=Lives(1),C=Lives(2);
            Someone(0,A,int(EDo::Dance),-.24,-.62+.45*Span(S,.4,1.2),Look*.5+18.); Someone(1,C,int(EDo::Dance),.30,-1.05+.3*Span(S,.4,1.2),Look*.5-20.);
            static const int8 Notes[]={0,4,7,4,5,9,7,4,0,4,7,12,11,7,4,2};
            const int N=FMath::FloorToInt(S/.22),Old=FMath::FloorToInt((S-Dt)/.22);
            if(N!=Old && S>.3 && S<7.) {
                if(Near>.01) { Sounds.Play(ESound::piano_note,.34*Near,0.,FMath::Pow(2.,(Notes[N%16]+5)/12.)); if(N%2==0) Sounds.Play(ESound::pop,.30*Near,0.,N%4?1.5:.6); }
                for(int n=0;n<5;n++) Spray_(On(Dice.FRandRange(-.4f,.4f),-.1,Dice.FRandRange(1.f,2.f)),{Out.X*Dice.FRandRange(.5f,2.2f)+Dice.FRandRange(-.6f,.6f),Out.Y*Dice.FRandRange(.5f,2.2f)+Dice.FRandRange(-.6f,.6f),Dice.FRandRange(.6f,2.2f)},FLinearColor::MakeFromHSV8(uint8((N*41+n*50)%256),190,255),EIslandMask::Paper,3.,.055,0.,1.5,Dice.FRandRange(-7.f,7.f));
            }
            Hear(Rung+.2,ESound::kids_yay,.35,1.); Hear(Rung+6.6,ESound::drum_fill,.35,1.2);
            break; }
        case Dachshund: {
            // It goes on, and on, and on.
            constexpr int Parts=13; constexpr double Piece=.30;
            double X,Y,Turn; const double Total=Tour(0.,1.05,X,Y,Turn)+Piece*(Parts+2),D0=FMath::Clamp((S-.25)/12.4,0.,1.)*Total;
            const auto Lay=[&](const FString& Name,double D,int k,bool bLegs) {
                if(D<0.) { X=0.; Y=-1.5; Turn=0.; } else Tour(D,1.05,X,Y,Turn);
                double& Z=V.Zs[k]; Z=FMath::FInterpTo(Z,Under(X,Y,Z+.05),Dt,12.);
                const double Bob=.012*FMath::Sin(S*14.-k*.9);
                const bool bIn=D<.05 || D>Total-Piece*(Parts+2)-.05;
                Put(*Name,On(X,Y,Z+Bob),Turn,FVector(bIn?.001:1.));
                if(bLegs) for(int e=0;e<2;e++) {
                    const FQuat Q(FRotator(0.,Heading+Turn,0.)); const FVector Hip=On(X,Y,Z+Bob)+Q.RotateVector({e?.095:-.095,k?-.03:.06,.21});
                    if(auto* C=Body(*FString::Printf(TEXT("Poot%d"),V.Leg++))) { if(!C->IsVisible()) C->SetVisibility(true); C->SetWorldTransform(FTransform(Q*FQuat(FVector::ForwardVector,.62*FMath::Sin(S*14.+e*PI+k)),Hip*100.,FVector(bIn?.001:1.))); }
                }
            };
            V.Leg=0;
            Lay(TEXT("Teckelkop"),D0,0,true);
            for(int k=0;k<Parts;k++) Lay(FString::Printf(TEXT("Teckellijf%d"),k),D0-Piece*(k+1),k+1,k==4 || k==8);
            Lay(TEXT("Teckelkont"),D0-Piece*(Parts+1),Parts+1,true);
            Hear(Rung+1.,ESound::dog_bark,.45,1.5); Hear(Rung+4.2,ESound::dog_bark,.45,1.6); Hear(Rung+8.4,ESound::dog_bark,.4,1.45); Hear(Rung+12.2,ESound::boing,.3,1.3);
            if(bEnd) { Hide({TEXT("Teckelkop"),TEXT("Teckelkont")}); for(int k=0;k<Parts;k++) Hide({*FString::Printf(TEXT("Teckellijf%d"),k)}); for(int k=0;k<8;k++) Hide({*FString::Printf(TEXT("Poot%d"),k)}); }
            break; }
        case Yeti: {
            Glow=FLinearColor(.70f,.88f,1.f);
            const double In=Span(S,.35,1.5),Back=Span(S,6.2,7.2),Y=FMath::Lerp(-1.45,-.10,In)-1.35*Back,K=FMath::Min(1.05,(B.High-.10)/2.10)*FMath::Min(1.,B.Wide/.95);
            const double Yawn=Stay(S,1.6,3.,.4),Greet=Stay(S,3.2,6.1,.35),Sway=.05*FMath::Sin(S*3.2),Turn=Look*.6*In;
            const double Z=.02*FMath::Abs(FMath::Sin(S*6.))*(In<1. || Back>0.?1.:0.);
            const FQuat Tilt=FQuat(FVector::ForwardVector,.12*Yawn)*FQuat(FVector::RightVector,Sway);
            Put(TEXT("Yeti"),On(0.,Y,Z),Turn,FVector(K*(1.-.05*Yawn),K,K*(1.+.03*Yawn-.05*(1.-In))),Tilt);
            if(auto* C=Body(TEXT("Yetiarm"))) {
                if(!C->IsVisible()) C->SetVisibility(true);
                const FQuat Whole=FQuat(FRotator(0.,Heading+Turn,0.))*Tilt;
                C->SetWorldTransform(FTransform(Whole*FQuat(FVector::RightVector,2.5*(1.-Greet)-.35+.42*FMath::Sin(S*8.)*Greet)*FQuat(FVector::ForwardVector,-.35),(On(0.,Y,Z)+Whole.RotateVector(FVector(.36,.10,1.30)*K))*100.,FVector(K)));
            }
            Hear(Rung+1.7,ESound::dragon_snore,.55,1.5); Hear(Rung+3.3,ESound::dino_glad,.5,.8); Hear(Rung+4.8,ESound::dino_burp,.3,1.2);
            if(S>.2 && S<6.6 && T>V.Next) { V.Next=T+.08; Spray_(On(Dice.FRandRange(-.5f,.5f),0.,Dice.FRandRange(1.2f,2.1f)),{Out.X*.4+Dice.FRandRange(-.3f,.3f),Out.Y*.4+Dice.FRandRange(-.3f,.3f),-.3},FLinearColor(.94f,.98f,1.f,.95f),EIslandMask::Halo,2.6,Dice.FRandRange(.02f,.04f),0.,.12); }
            if(bEnd) Hide({TEXT("Yeti"),TEXT("Yetiarm")});
            break; }
        default: break;
        }
        // ---- The lamp in the hall.
        if(Lamp) {
            const bool bLit=Lit_>.2 && Near>.01;
            if(Lamp->IsVisible()!=bLit) Lamp->SetVisibility(bLit);
            if(bLit) { Lamp->SetWorldLocation(On(0.,V.What==Peeper?.15:-.45,FMath::Min(1.9,B.High-.3))*100.); Lamp->SetLightColor(Glow); Lamp->SetIntensity(float(Lit_)); }
        }
        // ---- The end: the door is shut, and he may ring again. Balloons go on for a while.
        if(V.What==Balloons && S<12.) { if(S>=L+.55) B.Shut=FMath::Min(B.Shut<T-20.?T:B.Shut,T); if(S<12. && !(S>=L+.55 && B.Open>0.)) continue; }
        if(bEnd) {
            for(int n=0;n<B.Leaves;n++) if(B.Body && B.Index[n]>=0) B.Body->UpdateInstanceTransform(B.Index[n],B.Hung[n],true,true,false);
            B.Open=0.; B.Shut=T;
            if(V.What==Balloons && S<12.) continue;
            if(V.What==Balloons) Hide({TEXT("Ballonnen")});
            GevelPerson(v*2,0,0,0.,nullptr); GevelPerson(v*2+1,0,0,0.,nullptr);
            if(Lamp) Lamp->SetVisibility(false);
            V.Bell=-1;
        }
    }

    // ---- The balls that fell out of a hall: they bounce down the steps, and he can kick them all over the street.
    if(G.BallsLive && G.Balls && Dt>0.) {
        const double H=FMath::Min(Dt,1./30.); bool bAny=false; int Loud=0; TArray<FTransform> BallAt,BallWas; BallAt.Init(Gone,Many); BallWas.Init(Gone,Many);
        const FVector2D Runs(FMath::Cos(P.yaw)*P.speed,FMath::Sin(P.yaw)*P.speed);
        const double Reach=bFoot?.34:1.35;
        for(int n=0;n<Many;n++) {
            auto& K=G.Ball[n]; if(K.Left<=0.) continue;
            G.Balls->GetInstanceTransform(n,BallWas[n],true);
            bAny=true; K.Left-=H;
            K.Go.Z-=11.*H; FVector Next=K.At+K.Go*H;
            const auto& B=G.Bells[FMath::Clamp(K.Door,0,G.Bells.Num()-1)];
            const FVector2D Out(FMath::Cos(B.Yaw),FMath::Sin(B.Yaw)),Side(Out.Y,-Out.X),Rel(Next.X-B.At.X,Next.Y-B.At.Y);
            double X=Rel.X*Side.X+Rel.Y*Side.Y,Y=Rel.X*Out.X+Rel.Y*Out.Y;
            const bool bIn=K.Door>=0 && Y<.05 && Y>-2.2 && FMath::Abs(X)<B.Wide;
            double Low;
            if(bIn) {
                // still in the hall: its walls, its back and its floor
                const double Half=FMath::Max(.05,B.Wide*.5-K.R-.03); const double Cx=FMath::Clamp(X,-Half,Half),Cy=FMath::Max(Y,-1.55+K.R);
                if(Cx!=X || Cy!=Y) { const double Sx=K.Go.X*Side.X+K.Go.Y*Side.Y,Sy=K.Go.X*Out.X+K.Go.Y*Out.Y; const double Nx=Cx!=X?-.5*Sx:Sx,Ny=Cy!=Y?-.5*Sy:Sy; K.Go.X=Side.X*Nx+Out.X*Ny; K.Go.Y=Side.Y*Nx+Out.Y*Ny; }
                Next.X=B.At.X+Side.X*Cx+Out.X*Cy; Next.Y=B.At.Y+Side.Y*Cx+Out.Y*Cy; Low=B.At.Z;
                K.Go.X+=Out.X*2.2*H; K.Go.Y+=Out.Y*2.2*H;
            } else {
                if(Game.Obstructed(Next.X,Next.Y,K.At.Z-K.R+.12,K.R*.8,K.R*1.4)) { Next.X=K.At.X; Next.Y=K.At.Y; K.Go.X*=-.45; K.Go.Y*=-.45; }
                Low=FloorDrawn(Next.X,Next.Y,K.At.Z+.05);
            }
            if(Next.Z<Low+K.R) {
                Next.Z=Low+K.R;
                if(K.Go.Z<-1.4 && Loud<2) { const double Near=FMath::Square(FMath::Clamp(1.-FVector::Dist(Eye,K.At)/30.,0.,1.)); if(Near>.02) { Loud++; Sounds.Play(ESound::ball_kick,FMath::Min(.16,-K.Go.Z*.03)*Near,0.,1.5+.5*Dice.FRand()); } }
                K.Go.Z=K.Go.Z<-.7?-K.Go.Z*.62:0.; const double Drag=FMath::Exp(-H*.75); K.Go.X*=Drag; K.Go.Y*=Drag;
                // it rolls down a street that slopes
                const double Sx=Surface(Next.X+.4,Next.Y)-Surface(Next.X-.4,Next.Y),Sy=Surface(Next.X,Next.Y+.4)-Surface(Next.X,Next.Y-.4);
                if(FMath::Abs(Sx)<.5 && FMath::Abs(Sy)<.5) { K.Go.X-=Sx*7.*H; K.Go.Y-=Sy*7.*H; }
            }
            // him, or his car
            const double Dx=Next.X-Me.X,Dy=Next.Y-Me.Y,D=FMath::Sqrt(Dx*Dx+Dy*Dy);
            if(D<Reach+K.R && Next.Z-Me.Z>-.4 && Next.Z-Me.Z<1.6 && D>1.e-3) {
                const FVector2D Nn(Dx/D,Dy/D); const double In=(Runs.X-K.Go.X)*Nn.X+(Runs.Y-K.Go.Y)*Nn.Y;
                Next.X=Me.X+Nn.X*(Reach+K.R); Next.Y=Me.Y+Nn.Y*(Reach+K.R);
                if(In>0.) { K.Go.X+=Nn.X*In*1.45; K.Go.Y+=Nn.Y*In*1.45; K.Go.Z+=FMath::Min(4.,In*.55); if(In>1.5 && Loud<2) { Loud++; Sounds.Play(ESound::ball_kick,.26,0.,1.25+.4*Dice.FRand()); } }
            }
            for(int m=n+1;m<Many;m++) {
                auto& O=G.Ball[m]; if(O.Left<=0.) continue;
                const FVector Gap=O.At-Next; const double R=K.R+O.R,D2=Gap.SizeSquared();
                if(D2<R*R && D2>1.e-6) { const double Dd=FMath::Sqrt(D2); const FVector Nn=Gap/Dd; const double Push=(R-Dd)*.5; Next-=Nn*Push; O.At+=Nn*Push; const double In=FVector::DotProduct(K.Go-O.Go,Nn); if(In>0.) { K.Go-=Nn*In*.8; O.Go+=Nn*In*.8; } }
            }
            const FVector Went=Next-K.At; const double Flat=Went.Size2D();
            if(Flat>1.e-5) K.Turn=FQuat(FVector(-Went.Y,Went.X,0.)/Flat,Flat/K.R)*K.Turn;
            K.At=Next;
            const double Big=K.R/.2*(K.Left<.25?FMath::Max(.001,K.Left/.25):1.);
            if(K.Left<=0.) { const FLinearColor C=FLinearColor::MakeFromHSV8(uint8((n*37)%256),205,255); if(FVector::DistSquared(Eye,K.At)<900.) { Sounds.Play(ESound::pop,.12,0.,1.4+.5*Dice.FRand()); for(int q=0;q<6;q++) Effects.Emit(K.At,{Dice.FRandRange(-1.5f,1.5f),Dice.FRandRange(-1.5f,1.5f),Dice.FRandRange(.4f,2.2f)},C,EIslandMask::Paper,.9,.045,0.,3.,Dice.FRandRange(-8.f,8.f)); } }
            BallAt[n]=K.Left>0.?FTransform(K.Turn,K.At*100.,FVector(Big)):Gone; if(K.Left<=0.) BallWas[n]=Gone;
        }
        G.Balls->BatchUpdateInstancesTransforms(0,BallAt,BallWas,true,true,false);
        if(!bAny) { G.BallsLive=false; G.Balls->SetVisibility(false); }
    }
}
