// What reacts to him in the towns. A floor with spouts that come up where he walks, a piano in the pavement that sounds
// under his feet, trampolines, swings and a car wash. IslandStreets.inl puts them down.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace
{
// The place of `P` seen from something that stands at `At` and looks along `Yaw`: X ahead, Y to its right-hand side.
FVector2D Local(const Pose& P,const FVector& At,double Yaw)
{
    const double Dx=P.x-At.X,Dy=P.y-At.Y,C=FMath::Cos(Yaw),S=FMath::Sin(Yaw);
    return {Dx*C+Dy*S,Dx*S-Dy*C};
}
constexpr int Octave[]={0,2,4,5,7,9,11,12};
}

void AIslandPilot::AnimateTown(double Dt)
{
    const Pose& P=Game.Player();
    const double T=Game.time;
    const bool bWalks=Game.active==Foot, bRides=Game.Driving();
    const FVector Eye=Camera->GetComponentLocation()*.01, Me(P.x,P.y,P.z);
    auto& Dice=Effects.Random;

    // ---- The windmill of the old town turns with the wind, and the clocks of the church tell the time of the island.
    for(auto& M:Town.Mills) if(M.Sails) {
        // Whoever comes close is given a little show: then they go faster.
        M.Pace=FMath::FInterpTo(M.Pace,FVector::DistSquared2D(Me,M.Sails->GetComponentLocation()*.01)<34.*34.?74.:14.+26.*Game.weather.wind,Dt,.6);
        M.Turned=FMath::Fmod(M.Turned+Dt*M.Pace,360.);
        if(FVector::DistSquared2D(Eye,M.Sails->GetComponentLocation()*.01)<1600.*1600.) M.Sails->SetRelativeRotation(FQuat(FRotator(0.,M.Yaw,0.))*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(M.Turned)));
    }
    for(auto& D:Town.Dials) if(D.Hand[0] && FVector::DistSquared2D(Eye,D.At)<700.*700.) {
        const double Hour=FMath::Fmod(Game.weather.hour,12.);
        for(int k=0;k<2;k++) D.Hand[k]->SetRelativeRotation(FQuat(FRotator(0.,D.Yaw,0.))*FQuat(FVector::ForwardVector,(k?FMath::Fmod(Hour,1.)*TWO_PI:Hour/12.*TWO_PI)));
    }

    // ---- The bells of the church ring when he comes to its door.
    if(Town.Bells.Num()) {
        if(bWalks && T>Town.Tolled+15. && FVector::DistSquared(Me,Town.Porch)<5.5*5.5) { Town.Tolled=T; Town.Strokes=0; Town.Toll=T+.5; }
        if(Town.Strokes<7 && T>=Town.Toll) { Sounds.Play(ESound::church_bell,.55,0.,Town.Strokes%2?.84:1.); Town.Strokes++; Town.Toll=T+1.05; }
        const double Since=T-Town.Tolled;
        if(Since<16. && FVector::DistSquared2D(Eye,Town.Porch)<500.*500.) {
            const double Wild=FMath::Clamp(Since/.8,0.,1.)*FMath::Clamp(1.-(Since-7.5)/6.,0.,1.);
            for(auto& B:Town.Bells) if(B.Pin) B.Pin->SetRelativeRotation(FQuat(FRotator(0.,B.Yaw,0.))*FQuat(FVector::ForwardVector,.62*Wild*FMath::Sin(Since*2.99+B.Late)));
        }
    }
    // ---- The sightseeing boats greet him with their horn.
    if(T>Town.Toot) for(int k=island::CanalBoat;k<island::SeaCount;k++) {
        const Pose B=island::SeaTraffic(k,T).pose;
        if(FMath::Square(B.x-P.x)+FMath::Square(B.y-P.y)<19.*19. && P.z<9.) { Sounds.Play(ESound::horn_boat,.3,0.,1.45); Town.Toot=T+32.; break; }
    }
    // ---- The glass lift waits on his floor and goes along with him.
    for(auto& C:Town.Cages) if(C.Body && FVector::DistSquared2D(Eye,C.At)<900.*900.) {
        const bool bIn=Game.riding>=0 && C.Lift==FName(Game.chutes[Game.riding].id);
        double Above=0.; const bool bHim=!bIn && SamenLift(C.Lift,Above);          // or with a friend who is in it
        const double Goal=bIn?Me.Z-C.At.Z:bHim?Me.Z+Above-C.At.Z:FMath::Abs(Me.Z-C.At.Z)<FMath::Abs(Me.Z-C.At.Z-C.Up)?0.:C.Up;
        C.Now=bIn || (bHim && FMath::Abs(Goal-C.Now)<1.5)?Goal:FMath::FInterpConstantTo(C.Now,Goal,Dt,30.);
        C.Body->SetRelativeLocation((C.At+FVector(0.,0.,C.Now))*100.);
    }
    // ---- The market: flowers in the morning, fruit and balloons in the afternoon, lanterns in the evening, and nothing at night.
    if(Town.Hours.Num()) {
        const bool bFar=FVector::DistSquared2D(Eye,Town.Market)>260.*260.;
        for(auto& H:Town.Hours) if(H.Root) {
            const double Clock=Game.weather.hour;
            const int Show=!bFar && Clock>=H.From && Clock<H.To;
            if(Show!=H.Shown) { H.Shown=Show; H.Root->SetVisibility(Show!=0,true); }
        }
    }

    // ---- The spouts: asleep until somebody comes, then they rise one after the other, and highest right beside him.
    for(auto& S:Town.Spouts) {
        const double Away=FVector::Dist2D(Me,S.At);
        const bool bNear=Away<S.Reach && FMath::Abs(P.z-S.At.Z)<(S.Tall>1.5?16.:6.) && !Game.Flying();
        S.Up=FMath::FInterpTo(S.Up,bNear?1.:0.,Dt,bNear?1.6:.8);
        const bool bShow=S.Up>.02 && FVector::DistSquared2D(Eye,S.At)<FMath::Square(127.+S.Reach);
        for(int k=0;k<S.Jets.Num();k++) {
            auto* Jet=S.Jets[k];
            if(!bShow) { Jet->SetVisibility(false); continue; }
            const double Close=FMath::Clamp(1.-FVector::Dist2D(Me,S.Feet[k])/3.2,0.,1.);
            const double Beat=.5+.5*FMath::Sin(T*2.1-k*.75), High=S.Up*(k==0?2.6:k<6?.9+1.1*Beat:.7+.9*(1.-Beat))*(1.+Close*.55)*S.Tall;
            Jet->SetVisibility(true);
            Jet->SetRelativeLocation((S.Feet[k]+FVector(0.,0.,High*.5))*100.);
            Jet->SetRelativeScale3D(FVector(.085*(.6+.4*S.Tall),.085*(.6+.4*S.Tall),High));
            // Drops all the way up; at the top they spread and fall back.
            for(int n=0;n<2;n++) if(Dt>0. && Dice.FRand()<Dt*(n?46.:24.)) {
                const double A=Dice.FRandRange(0.f,6.283f), Up=n?1.:FMath::Sqrt(Dice.FRand()), Go=n?Dice.FRandRange(.25f,1.05f):.25;
                Effects.Emit(S.Feet[k]+FVector(FMath::Cos(A)*.03,FMath::Sin(A)*.03,High*Up),{FMath::Cos(A)*Go,FMath::Sin(A)*Go,n?Dice.FRandRange(.4f,1.9f):.6},FLinearColor(.90f,.97f,1.f,.9f),EIslandMask::Drop,n?FMath::Min(1.2,.25+FMath::Sqrt(High*.21)):.5,n?Dice.FRandRange(.022f,.050f):.026,-.01,9.);
            }
            // And a breath of mist round the top.
            if(Dt>0. && Dice.FRand()<Dt*3.) Effects.Emit(S.Feet[k]+FVector(0.,0.,High*.92),{Dice.FRandRange(-.3f,.3f),Dice.FRandRange(-.3f,.3f),.1},FLinearColor(.92f,.97f,1.f,.16f),EIslandMask::Smoke2,1.1,.16,.42,.5);
        }
        if(bNear && !S.bSeen) Sounds.Play(ESound::surface_up,.45,0.,1.25);
        S.bSeen=bNear || (S.bSeen && Away<S.Reach+7.);
        if(bShow && Away<34.) Sounds.Hold(ESound::slide_water,.34*S.Up/(1.+FMath::Square(Away/11.)),1.25);
        // Through a spout: a splash.
        if(bNear && T>S.Next) for(const FVector& Foot_:S.Feet) if(FVector::Dist2D(Me,Foot_)<(bWalks?.55:1.5)) {
            S.Next=T+.5;
            Sounds.Play(ESound::splash_small,.55,0.,Dice.FRandRange(1.1f,1.5f));
            for(int n=0;n<18;n++) { const double A=Dice.FRandRange(0.f,6.283f); Effects.Emit(Me+FVector(0.,0.,.9),{FMath::Cos(A)*1.8,FMath::Sin(A)*1.8,Dice.FRandRange(1.5f,3.6f)},FLinearColor(.88f,.96f,1.f,.85f),EIslandMask::Spray,.8,.12,.25,9.); }
            break;
        }
        if(S.Next>T+1.) S.Next=T;
    }

    // ---- The piano: whoever stands or rolls on a key plays it. The low octave to the left of who looks at the shops.
    for(auto& S:Town.Pianos) {
        if(FVector::DistSquared2D(Eye,S.At)>90.*90.) continue;
        const FVector2D Q=Local(P,S.At,S.Yaw);
        int Key=-1;
        if((bWalks || bRides) && !Game.airborne && FMath::Abs(Q.X)<1.05 && FMath::Abs(P.z-S.At.Z)<1.) {
            const double Along=Q.Y+7.35;
            if(Along>0. && Along<14.7) Key=FMath::Clamp(Along<7.35?int(Along/.919):8+int((Along-7.35)/.919),0,15);
        }
        if(Key>=0 && Key!=S.Last) {
            const int Tone=Octave[Key%8]+(Key>7?12:0);
            Sounds.Play(ESound::piano_note,.8,0.,FMath::Pow(2.,(Tone-5)/12.));
            S.Till[Key]=T+.55;
            const FVector2D Out(FMath::Cos(S.Yaw),FMath::Sin(S.Yaw));
            for(int n=0;n<5;n++) Effects.Emit(Me+FVector(Dice.FRandRange(-.4f,.4f),Dice.FRandRange(-.4f,.4f),.15),{Dice.FRandRange(-.5f,.5f),Dice.FRandRange(-.5f,.5f),Dice.FRandRange(1.2f,2.2f)},
                FLinearColor::MakeFromHSV8(uint8((Key%8)*30),190,255),EIslandMask::Core,.7,.05,.02,1.4);
        }
        S.Last=Key;
        for(int k=0;k<S.Lit.Num();k++) S.Lit[k]->SetVisibility(k==Key || (T<S.Till[k] && S.Till[k]<T+2.));
    }

    // ---- A race through the streets: people cheer at the line.
    if(Contest.City()>=0) {
        const auto Line=Contest.Line().At(0.);
        Sounds.Hold(ESound::crowd_stadium,.42/(1.+(FMath::Square(P.x-Line.x)+FMath::Square(P.y-Line.y))/2500.));
    }
    // ---- The great duck in the harbour bobs on the water, turns its head to him and quacks as deep as it is big.
    for(auto& S:Town.Giants) if(S.Mesh) {
        const double Away=FVector::Dist2D(Me,S.At);
        if(FVector::DistSquared2D(Eye,S.At)>900.*900.) continue;
        const bool bSees=Away<70. && !Game.Flying();
        const double Goal=FMath::RadiansToDegrees(FMath::Atan2(P.y-S.At.Y,P.x-S.At.X));
        if(bSees) S.Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(S.Yaw,Goal),-38.*Dt,38.*Dt);
        if(S.Next>T+20.) S.Next=0.;
        if(Away<44. && !Game.Flying() && T>S.Next && FMath::Abs(FMath::FindDeltaAngleDegrees(S.Yaw,Goal))<25.) {
            S.Next=T+(S.bSaw?11.:4.); S.bSaw=true; S.Nod=1.;
            Sounds.Play(ESound::duck_quack,.75/(1.+FMath::Square(Away/34.)),0.,.42);
            for(int n=0;n<26;n++) { const double A=n*.2417; Effects.Emit(S.At+FVector(FMath::Cos(A)*3.4,FMath::Sin(A)*2.9,1.2),{FMath::Cos(A)*2.2,FMath::Sin(A)*2.2,Dice.FRandRange(1.f,2.6f)},FLinearColor(.88f,.96f,1.f,.85f),EIslandMask::Spray,.9,.16,.3,7.); }
        }
        if(Away>90.) S.bSaw=false;
        S.Nod=FMath::Max(0.,S.Nod-Dt*.9);
        const double Swell=1.+Game.weather.wind*.8, Dip=FMath::Sin((1.-S.Nod)*2.*TWO_PI)*S.Nod*9.;
        S.Mesh->SetRelativeLocationAndRotation((S.At+FVector(0.,0.,.10*Swell*FMath::Sin(T*.9)+.12*S.Nod))*100.,FRotator(1.6*Swell*FMath::Sin(T*.73)-Dip,S.Yaw,2.1*Swell*FMath::Sin(T*.61+1.)));
    }
    // ---- The singing stairs: every step has its note, higher and higher, two octaves and then from below again.
    for(auto& S:Town.Stairs) {
        if(!bWalks || Game.airborne || FVector::DistSquared(Me,S.Mid)>S.Round*S.Round) { S.Last=-1; continue; }
        int Here=-1; double Best=FMath::Square(S.Half+.6);
        for(int k=0;k<S.Treads.Num();k++) if(FMath::Abs(S.Treads[k].Z-P.z)<1.) { const double Far=FVector::DistSquared2D(Me,S.Treads[k]); if(Far<Best) { Best=Far; Here=k; } }
        if(S.Next>T+1.) S.Next=0.;
        if(Here<0 || Here==S.Last || T<S.Next) continue;
        S.Last=Here; S.Next=T+.085;
        const int Rung=Here%14, Tone=Octave[Rung%7]+(Rung>6?12:0);
        Sounds.Play(ESound::piano_note,.62,0.,FMath::Pow(2.,(Tone-5)/12.));
        for(int n=0;n<5;n++) Effects.Emit(Me+FVector(Dice.FRandRange(-.5f,.5f),Dice.FRandRange(-.5f,.5f),.12),{Dice.FRandRange(-.5f,.5f),Dice.FRandRange(-.5f,.5f),Dice.FRandRange(1.f,2.f)},
            FLinearColor::MakeFromHSV8(uint8(double(Here)/S.Treads.Num()*205.),190,255),EIslandMask::Core,.7,.055,.02,1.2);
    }

    // ---- The pinwheels turn with the wind; whoever comes past makes them whirl, the faster he goes the more.
    {
        bool bWhirls=false;
        for(auto& S:Town.Vanes) if(S.Pin && FVector::DistSquared2D(Eye,S.At)<270.*270.) {
            const double Away=FVector::Dist2D(Me,S.At),Close=Game.Flying()?0.:FMath::Clamp(1.-(Away-4.)/20.,0.,1.);
            const double Goal=26.+130.*Game.weather.wind+Close*(170.+FMath::Min(620.,FMath::Abs(P.speed)*46.));
            S.Pace=FMath::FInterpTo(S.Pace,Goal,Dt,Goal>S.Pace?2.6:.55);
            S.Turned=FMath::Fmod(S.Turned+Dt*S.Pace,360.);
            S.Pin->SetRelativeRotation(FQuat(FRotator(0.,S.Yaw,0.))*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(S.Turned)));
            bWhirls|=S.Pace>330. && Close>.3;
            if(S.Pace>330. && Close>.1 && Dt>0. && Dice.FRand()<Dt*7.) { const double A=Dice.FRandRange(0.f,6.283f); Effects.Emit(S.At+FVector(.1,FMath::Cos(A)*.8,FMath::Sin(A)*.8),{Dice.FRandRange(.2f,.8f),-FMath::Sin(A)*2.2,FMath::Cos(A)*2.2},FLinearColor::MakeFromHSV8(uint8(Dice.RandRange(0,255)),170,255),EIslandMask::Core,.9,.06,.02,.3); }
        }
        if(Town.Whirr>T+9.) Town.Whirr=0.;
        if(bWhirls && T>Town.Whirr) { Town.Whirr=T+4.; Sounds.Play(ESound::whoosh,.3,0.,1.35); }
    }
    // ---- The hiding places in the courts: whoever creeps in hears three soft notes, and lights dance round him.
    for(auto& S:Town.Dens) {
        const bool bNow=bWalks && !Game.airborne && FVector::DistSquared2D(Me,S.At)<1. && FMath::Abs(P.z-S.At.Z)<1.;
        if(S.Next>T+20.) S.Next=0.;
        if(bNow && !S.bIn && T>S.Next) {
            S.Next=T+6.;
            for(int k=0;k<3;k++) Sounds.Play(ESound::piano_note,.34,0.,FMath::Pow(2.,(k*4-k/2)/12.),.13*k);
            for(int n=0;n<16;n++) { const double A=Dice.FRandRange(0.f,6.283f); Effects.Emit(S.At+FVector(FMath::Cos(A)*.7,FMath::Sin(A)*.7,Dice.FRandRange(.2f,1.3f)),{-FMath::Sin(A)*.35,FMath::Cos(A)*.35,Dice.FRandRange(.15f,.5f)},FLinearColor(1.f,.82f,.36f),EIslandMask::Core,2.2,.05,.02,.05); }
        }
        S.bIn=bNow;
    }
    // ---- The street of lights: they come on beside him, one after the other, and go out behind him. Up the street the notes go up.
    for(auto& S:Town.Glows) {
        const bool bHere=FVector::DistSquared2D(Me,S.Mid)<S.Round*S.Round && !Game.Flying();
        bool bSeen=bHere;
        if(!bHere) for(auto* Lamp:S.Lit) bSeen|=Lamp->IsVisible();
        if(!bSeen) continue;
        if(S.Next>T+1.) { S.Next=0.; for(double& Till:S.Till) Till=-9.; }
        bool bOn[24]={};
        for(int k=0;k<S.At.Num();k++) {
            if(bHere && FMath::Abs(S.At[k].Z-P.z)<1.6 && FVector::DistSquared2D(Me,S.At[k])<(bWalks?3.4*3.4:6.8*6.8)) {
                if(S.Till[k]<T) {
                    if(T>S.Next) {
                        const int Rung=(k/2)%15,Tone=Octave[Rung%7]+(Rung/7)*12;
                        Sounds.Play(ESound::piano_note,.42,0.,FMath::Pow(2.,(Tone-5)/12.)); S.Next=T+.11;
                    }
                    for(int n=0;n<4;n++) Effects.Emit(S.At[k]+FVector(Dice.FRandRange(-.2f,.2f),Dice.FRandRange(-.2f,.2f),.2),{Dice.FRandRange(-.3f,.3f),Dice.FRandRange(-.3f,.3f),Dice.FRandRange(1.f,2.2f)},FLinearColor::MakeFromHSV8(uint8((k/2%8)*32),185,255),EIslandMask::Core,.8,.055,.02,.9);
                }
                S.Till[k]=T+2.3;
            }
            if(S.Till[k]<=T) continue;
            // Of its colour the lamp that is still free.
            for(int n=0;n<3;n++) if(const int Lamp=k/2%8+n*8;!bOn[Lamp]) {
                bOn[Lamp]=true;
                const double Glow=FMath::Min(1.,(S.Till[k]-T)*1.6);
                S.Lit[Lamp]->SetRelativeLocation(S.At[k]*100.); S.Lit[Lamp]->SetRelativeScale3D(FVector(.62*(.4+.6*Glow),.62*(.4+.6*Glow),.26*Glow));
                break;
            }
        }
        for(int k=0;k<S.Lit.Num();k++) if(S.Lit[k]->IsVisible()!=bOn[k]) S.Lit[k]->SetVisibility(bOn[k]);
    }

    // ---- Who plays in the street: old tunes that every child knows, for as long as he is near, and livelier when he comes to listen.
    {
        struct FNote { int8 Tone; int8 Beats; };                          // in halves of a beat
        static const FNote Jacob[]={{0,2},{2,2},{4,2},{0,2},{0,2},{2,2},{4,2},{0,2},{4,2},{5,2},{7,4},{4,2},{5,2},{7,4},{7,1},{9,1},{7,1},{5,1},{4,2},{0,2},{7,1},{9,1},{7,1},{5,1},{4,2},{0,2},{0,2},{-5,2},{0,4},{0,2},{-5,2},{0,8}};
        static const FNote Star_[]={{0,2},{0,2},{7,2},{7,2},{9,2},{9,2},{7,4},{5,2},{5,2},{4,2},{4,2},{2,2},{2,2},{0,4},{7,2},{7,2},{5,2},{5,2},{4,2},{4,2},{2,4},{7,2},{7,2},{5,2},{5,2},{4,2},{4,2},{2,4},{0,2},{0,2},{7,2},{7,2},{9,2},{9,2},{7,4},{5,2},{5,2},{4,2},{4,2},{2,2},{2,2},{0,8}};
        static const FNote Joy[]={{4,2},{4,2},{5,2},{7,2},{7,2},{5,2},{4,2},{2,2},{0,2},{0,2},{2,2},{4,2},{4,3},{2,1},{2,4},{4,2},{4,2},{5,2},{7,2},{7,2},{5,2},{4,2},{2,2},{0,2},{0,2},{2,2},{4,2},{2,3},{0,1},{0,8}};
        static const struct { const FNote* Notes; int Many; } Tunes[]={{Jacob,UE_ARRAY_COUNT(Jacob)},{Star_,UE_ARRAY_COUNT(Star_)},{Joy,UE_ARRAY_COUNT(Joy)}};
        for(auto& S:Town.Bands) {
            const double Away=FVector::Dist2D(Me,S.At);
            const bool bHears=Away<(S.bPlays?30.:24.) && FMath::Abs(P.z-S.At.Z)<8. && !Game.Flying();
            if(!bHears) { S.bPlays=false; continue; }
            if(!S.bPlays || S.Next>T+6.) { S.bPlays=true; S.Note=0; S.Next=T+.3; }
            if(T<S.Next) continue;
            const auto& Tune=Tunes[S.Tune%UE_ARRAY_COUNT(Tunes)];
            const FNote Now=Tune.Notes[S.Note];
            const bool bClose=bWalks && Away<6.;
            Sounds.Play(ESound::piano_note,.46/(1.+FMath::Square(Away/9.)),0.,FMath::Pow(2.,(Now.Tone-3)/12.));
            if(bClose && S.Note%2==0) Sounds.Play(ESound::piano_note,.26/(1.+FMath::Square(Away/9.)),0.,FMath::Pow(2.,(Now.Tone-15)/12.));
            Effects.Emit(S.At+FVector(Dice.FRandRange(-.4f,.4f),Dice.FRandRange(-.4f,.4f),1.25),{Dice.FRandRange(-.3f,.3f),Dice.FRandRange(-.3f,.3f),1.1},FLinearColor::MakeFromHSV8(uint8((Now.Tone*21+160)%256),175,255),EIslandMask::Core,1.3,.07,.03,.1);
            S.Next=T+Now.Beats*(bClose?.145:.18);
            if(++S.Note>=Tune.Many) { S.Note=0; S.Tune++; S.Next+=1.2; }
        }
    }

    // ---- The bell of a shop door: every shop rings its own note when he comes to its window, so a street is a tune.
    if(Town.Rang>T) Town.Rang=0.;
    if(bWalks && T>Town.Rang+.3) for(auto& S:Town.Doors) {
        if(FMath::Abs(P.x-S.At.X)>2.6 || FMath::Abs(P.y-S.At.Y)>2.6 || FMath::Abs(P.z-S.At.Z)>1.) continue;
        const FVector2D Q=Local(P,S.At,S.Yaw);
        if(Q.X>1.7 || Q.X<-.6 || FMath::Abs(Q.Y)>2.) continue;
        if(S.Next>T && S.Next<T+9.) { S.Next=T+6.; continue; }
        S.Next=T+6.; Town.Rang=T;
        Sounds.Play(ESound::ding,.32,0.,FMath::Pow(2.,(Octave[S.Sells%8]-3)/12.));
        for(int n=0;n<7;n++) Effects.Emit(S.At+FVector(FMath::Cos(S.Yaw)*.3+FMath::Sin(S.Yaw)*Dice.FRandRange(-1.f,1.f),FMath::Sin(S.Yaw)*.3-FMath::Cos(S.Yaw)*Dice.FRandRange(-1.f,1.f),Dice.FRandRange(1.8f,2.6f)),
            {FMath::Cos(S.Yaw)*.5,FMath::Sin(S.Yaw)*.5,Dice.FRandRange(.3f,.9f)},FLinearColor::MakeFromHSV8(uint8((S.Sells*47+n*9)%256),165,255),EIslandMask::Core,.9,.07,.02,.4);
        break;
    }

    // ---- The trampolines: every bounce goes a little higher, just like the one at home.
    if(bWalks && !Game.airborne && Game.riding<0) for(auto& S:Town.Bounces) {
        if(FVector::DistSquared2D(Me,S.At)>1.75*1.75 || FMath::Abs(P.z-S.At.Z)>.35) continue;
        S.Boing=T-S.Last<2.8 && T>S.Last?FMath::Min(1.,S.Boing+.2):.15;
        S.Last=T;
        Game.fleet[Foot].vz=6.2+5.4*S.Boing;
        Game.airborne=true;
        Sounds.Play(ESound::boing,.7,0.,.85+.3*S.Boing);
        for(int n=0;n<10;n++) { const double A=n*.628; Effects.Emit(S.At+FVector(FMath::Cos(A)*1.5,FMath::Sin(A)*1.5,.1),{FMath::Cos(A),FMath::Sin(A),1.4},FLinearColor::MakeFromHSV8(uint8(n*25),170,255),EIslandMask::Core,.6,.06,.02,2.); }
        break;
    }

    // ---- The swings hang still or move a little; when he walks into one it goes.
    for(auto& S:Town.Swings) {
        if(FVector::DistSquared2D(Eye,S.At)>110.*110.) continue;
        const FVector2D Q=Local(P,S.At,FMath::DegreesToRadians(S.Yaw+90.));
        const double Low=FMath::Sin(FMath::DegreesToRadians(S.Angle))*1.9;
        if(bWalks && FMath::Abs(Q.Y)<.5 && FMath::Abs(Q.X-Low)<.55 && P.z-S.At.Z<.8) {
            const double Push=(Q.X<Low?1.:-1.)*(1.4+FMath::Min(5.,FMath::Abs(P.speed))*.55);
            if(FMath::Abs(S.Speed)<FMath::Abs(Push) || S.Speed*Push<0.) { if(FMath::Abs(S.Speed-Push)>1.6) Sounds.Play(ESound::metal_clank,.1,0.,1.7); S.Speed=Push; }
        }
        // He sits on it: the seat goes with him, and every time it comes through the bottom the air rushes past.
        if(Game.Swinging()) {
            const Waypoint& Bar=Game.chutes[Game.riding].line[1];
            if(FMath::Abs(Bar.x-S.At.X)+FMath::Abs(Bar.y-S.At.Y)<.4) {
                const double Was=S.Speed, Goal=FMath::RadiansToDegrees(Game.ridden);
                S.Angle=FMath::Abs(Goal-S.Angle)<4.?Goal:FMath::FInterpTo(S.Angle,Goal,Dt,16.); S.Speed=Game.rideSpeed;
                if(Was*S.Speed<0. && FMath::Abs(S.Angle)>22.) {
                    Sounds.Play(ESound::whoosh,.10+.006*FMath::Abs(S.Angle),0.,.75);
                    for(int n=0;n<6;n++) Effects.Emit(Me+FVector(Dice.FRandRange(-.4f,.4f),Dice.FRandRange(-.4f,.4f),Dice.FRandRange(.2f,1.1f)),{Dice.FRandRange(-.4f,.4f),Dice.FRandRange(-.4f,.4f),Dice.FRandRange(.3f,1.f)},
                        FLinearColor::MakeFromHSV8(uint8(Dice.RandRange(0,255)),150,255),EIslandMask::Core,.8,.06,.02,.6);
                }
                if(S.Seat) S.Seat->SetRelativeRotation(FRotator(0.,S.Yaw,-S.Angle));
                continue;
            }
        }
        for(double Left=FMath::Min(Dt,.1);Left>0.;Left-=1./120.) {
            const double H=FMath::Min(Left,1./120.);
            S.Speed-=(9.81/1.9*FMath::Sin(FMath::DegreesToRadians(S.Angle))+S.Speed*.10)*H;
            S.Angle=FMath::Clamp(S.Angle+FMath::RadiansToDegrees(S.Speed)*H,-68.,68.);
        }
        if(S.Seat) S.Seat->SetRelativeRotation(FRotator(0.,S.Yaw,-S.Angle));
    }

    // ---- The ducks on a spring: they bend away from him or his ride, quack, and wag to and fro.
    for(auto& S:Town.Ducks) {
        if(FVector::DistSquared2D(Eye,S.At)>110.*110.) continue;
        const FVector2D Off(S.At.X-P.x,S.At.Y-P.y);
        const double Reach=Game.active==Foot?.62:1.7, Far=FMath::Max(.05,Off.Size());
        if(Far<Reach && FMath::Abs(P.z-S.At.Z)<1.2 && !Game.Flying()) {
            const FVector2D Dir=Off/Far;
            const double Goal=(Reach-Far)/Reach*1.25, Now=FVector2D::DotProduct(S.Tip,Dir);
            if(Now<Goal) { S.Tip+=Dir*((Goal-Now)*FMath::Min(1.,Dt*16.)); S.Rate+=Dir*(Dt*14.); }
            if(T>S.Quack || T<S.Quack-9.) { S.Quack=T+1.6; Sounds.Play(ESound::duck_quack,.55,0.,Dice.FRandRange(1.05f,1.3f)); Sounds.Play(ESound::boing,.22,0.,1.5); }
        }
        for(double Left=FMath::Min(Dt,.1);Left>0.;Left-=1./120.) {
            const double H=FMath::Min(Left,1./120.);
            S.Rate-=(S.Tip*150.+S.Rate*1.5)*H;
            S.Tip+=S.Rate*H;
        }
        const double Bend=FMath::Min(1.3,S.Tip.Size());
        if(S.Mesh && (Bend>.0005 || S.bBent)) {
            S.bBent=Bend>.0005;
            const FVector2D Dir=S.Tip.GetSafeNormal();
            S.Mesh->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,FVector(Dir.X*FMath::Sin(Bend),Dir.Y*FMath::Sin(Bend),FMath::Cos(Bend)))*FQuat(FVector::UpVector,FMath::DegreesToRadians(S.Yaw)));
        }
    }

    // ---- The car wash: water when he drives in, brushes that hug his ride, foam, and it comes out twinkling.
    for(auto& S:Town.Washes) {
        const FVector2D Q=Local(P,S.At,S.Yaw);
        const bool bWas=S.bIn;
        S.bIn=FMath::Abs(Q.Y)<2.8 && FMath::Abs(Q.X)<8.2 && FMath::Abs(P.z-S.At.Z)<3. && !Game.Flying();
        S.Spin=FMath::FInterpTo(S.Spin,S.bIn?1.:0.,Dt,2.2);
        if(S.bIn && !bWas) { Sounds.Play(ESound::surface_up,.5,0.,.9); S.Foam=0.; }
        if(S.bIn) {
            S.Foam+=Dt;
            Sounds.Hold(ESound::slide_water,.5,.95); Sounds.Hold(ESound::bubbles,.35,1.1);
            for(int n=0;n<2;n++) if(Dice.FRand()<Dt*20.) {
                const double A=S.Yaw, V=Dice.FRandRange(-2.4f,2.4f), U=Dice.FRandRange(-1.3f,1.3f);
                const FVector Spot(P.x+FMath::Cos(A)*V+FMath::Sin(A)*U,P.y+FMath::Sin(A)*V-FMath::Cos(A)*U,P.z+Dice.FRandRange(.6f,1.7f));
                Effects.Emit(Spot,{Dice.FRandRange(-.5f,.5f),Dice.FRandRange(-.5f,.5f),Dice.FRandRange(.1f,.8f)},FLinearColor(.95f,.98f,1.f,.9f),n?EIslandMask::Foam:EIslandMask::Drop,1.1,n?.13:.10,.07,.6);
                const double G=(int(Dice.FRandRange(0.f,3.f))-1)*4.4;
                Effects.Emit(S.At+FVector(FMath::Cos(A)*G+FMath::Sin(A)*U*1.6,FMath::Sin(A)*G-FMath::Cos(A)*U*1.6,3.8),{0.,0.,-3.5},FLinearColor(.8f,.93f,1.f,.6f),EIslandMask::Spray,.8,.12,.3,5.);
            }
        }
        if(bWas && !S.bIn && S.Foam>.8) { Town.Shine=4.; Sounds.Play(ESound::chime_star,.55,0.,1.1); Sounds.Play(ESound::magic_sparkle,.5); }
        const bool bShow=FVector::DistSquared2D(Eye,S.At)<150.*150.;
        if(!bShow || (S.Spin<.004 && !S.bIn)) continue;
        S.Turn=FMath::Fmod(S.Turn+Dt*S.Spin*420.,360.);
        const double C=FMath::Cos(S.Yaw),D=FMath::Sin(S.Yaw), Wide=bWalks?.4:Game.Ride().width*.5;
        for(int k=0;k<S.Brushes.Num();k++) {
            // They lean towards his ride while it is beside them, but never through it.
            const FVector2D B=FVector2D((S.Home[k].X-S.At.X)*C+(S.Home[k].Y-S.At.Y)*D,0.);
            const double Beside=FMath::Clamp(1.-(FMath::Abs(Q.X-B.X)-1.8)/2.,0.,1.)*S.Spin;
            const double U=S.Side[k]*FMath::Lerp(1.95,FMath::Clamp(Wide+.5+S.Side[k]*Q.Y,1.05,2.05),Beside);
            const FVector At(S.At.X+C*B.X+D*U,S.At.Y+D*B.X-C*U,S.Home[k].Z);
            S.Brushes[k]->SetRelativeLocationAndRotation(At*100.,FRotator(0.,S.Turn*S.Side[k]+k*40.,0.));
        }
        if(S.Roll) {
            const double Over=FMath::Clamp(1.-(FMath::Abs(Q.X+5.)-1.5)/2.5,0.,1.)*S.Spin, High=bWalks?2.6:FMath::Clamp(Game.Ride().wheel*2.+1.45,2.1,3.3);
            const FVector At(S.RollAt.X,S.RollAt.Y,FMath::Lerp(S.RollAt.Z,FMath::Min(S.RollAt.Z,S.At.Z+High),Over));
            S.Roll->SetRelativeLocationAndRotation(At*100.,FQuat(FRotator(0.,FMath::RadiansToDegrees(S.Yaw)-90.,0.))*FQuat(FVector(1.,0.,0.),FMath::DegreesToRadians(S.Turn)));
        }
    }
    if(Town.Shine>0.) {
        Town.Shine-=Dt;
        if(Dice.FRand()<Dt*22.) Effects.Emit(Me+FVector(Dice.FRandRange(-1.6f,1.6f),Dice.FRandRange(-1.6f,1.6f),Dice.FRandRange(.3f,1.5f)),{0.,0.,.5},FLinearColor(1.f,.95f,.7f),EIslandMask::Core,.6,.09,.02,0.);
    }
}
