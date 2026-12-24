// What moves on the buildings with a face when he comes near: the doors of the fire brigade go up, glass doors slide open, the
// figures of the town hall dance while the clock strikes, the window cleaner waves, the dinosaur of the museum turns its head
// and says something, popcorn jumps out of its cart. IslandGevel.inl puts all of it down.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace
{
double Gentle(double T) { T=FMath::Clamp(T,0.,1.); return T*T*(3.-2.*T); }
// Vader Jacob, in half tones above the first note, and how many beats each lasts.
constexpr int Tune[]={0,2,4,0,0,2,4,0,4,5,7,4,5,7};
constexpr double Beat[]={1.,1.,1.,1.,1.,1.,1.,1.,1.,1.,2.,1.,1.,2.};
// What the radio plays, sixteen steps a round: Alle eendjes, a walking bass, Altijd is Kortjakje ziek, a dance. In half tones; -99 is a rest.
constexpr int Songs[4][32]={
    {0,2,4,5,7,-99,7,-99,9,9,9,9,7,-99,-99,-99,9,9,9,9,7,-99,-99,-99,5,5,5,5,4,-99,4,-99},
    {-12,-99,-12,-9,-99,-7,-99,-9,-12,-99,-12,-5,-99,-7,-9,-99,-12,-99,-12,-9,-99,-7,-99,-9,-12,-99,-2,-99,0,-99,-2,-5},
    {0,0,7,7,9,9,7,-99,5,5,4,4,2,2,0,-99,7,7,5,5,4,4,2,-99,7,7,5,5,4,4,2,-99},
    {0,-99,4,7,-99,7,4,-99,5,-99,9,12,-99,12,9,-99,7,-99,11,14,-99,14,11,-99,12,-99,7,4,0,-99,12,-99}};
constexpr double Pace[]={.22,.19,.22,.165};
// Happy birthday, in half tones, and how many beats each lasts.
constexpr int Party[]={0,0,2,0,5,4,0,0,2,0,7,5,0,0,12,9,5,4,2,10,10,9,5,7,5};
constexpr double PartyBeat[]={.75,.25,1.,1.,1.,2.,.75,.25,1.,1.,1.,2.,.75,.25,1.,1.,1.,1.,2.,.75,.25,1.,1.,1.,3.};
}

void AIslandPilot::AnimateGevel(double Dt)
{
    const Pose& P=Game.Player();
    const double T=Game.time;
    const FVector Eye=Camera->GetComponentLocation()*.01,Me(P.x,P.y,P.z);
    auto& Dice=Effects.Random;
    const bool bFlies=Game.Flying();
    const auto Seen=[&](const FVector& At,double Far) { return FVector::DistSquared2D(Eye,At)<Far*Far; };
    const auto Loud=[&](const FVector& At,double Far) { return FMath::Square(FMath::Clamp(1.-FVector::Dist(Eye,At)/Far,0.,1.)); };
    const auto Side=[](double Yaw) { return FVector(FMath::Sin(Yaw),-FMath::Cos(Yaw),0.); };
    const auto Out=[](double Yaw) { return FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.); };

    AnimateBells(Dt); AnimateHalls(Dt);
    // Who is nearest to a place: he, or a friend.
    const auto Nearest=[&](const FVector& At) { FVector Best=Me; double Least=FVector::DistSquared2D(Me,At); if(bFlies) Least=1.e12; for(const FVector& O:Gevel.Others) if(const double D=FVector::DistSquared2D(O,At);D<Least) { Least=D; Best=O; } return Best; };
    const bool bSomebody=!bFlies || Gevel.Others.Num()>0;
    // ---- Doors: they open for him, whatever he comes in, and close behind him.
    for(auto& D:Gevel.Leaves) {
        const FVector Who=Nearest(D.At); const double Away=FVector::Dist2D(Who,D.At);
        const double Goal=D.Want>=0.?D.Want:Away<D.Reach+(D.Goal>0.?2.:0.) && FMath::Abs(Who.Z-D.At.Z)<7. && bSomebody?1.:0.;
        if(Goal==D.Goal && D.Open==Goal) continue;
        if((Goal>0.)!=(D.Goal>0.)) {
            const double Near=Loud(D.At,45.);
            if(Near>.01) { if(D.bUp) { Sounds.Play(ESound::gate_creak,.30*Near,0.,.8+.06*D.Nth); Sounds.Play(ESound::lift_hum,.35*Near,0.,1.25); } else Sounds.Play(ESound::door_slide,.45*Near,0.,1.); }
        }
        D.Goal=Goal;
        D.Open=FMath::FInterpConstantTo(D.Open,Goal,Dt,D.bUp?.62:1.7);
        const double E=Gentle(D.Open);
        if(D.bUp) { if(D.Leaf[0]) D.Leaf[0]->SetRelativeLocation((D.At+FVector(0.,0.,5.35*E))*100.); }
        else for(int k=0;k<2;k++) if(D.Leaf[k]) D.Leaf[k]->SetRelativeLocation((D.At+Side(D.Yaw)*((k?1.:-1.)*(D.Half+1.87*D.Half*E))-Out(D.Yaw)*(.05*E))*100.);
        if(D.Block>=0 && Game.walls.size()>size_t(D.Block)) Game.walls[size_t(D.Block)].top=D.Open>.42?-1.e4:D.Top;
    }

    // ---- The window cleaner: up and down his building, a stop now and then, and a wave with his wiper for who comes by.
    for(auto& C:Gevel.Cleaners) if(C.Cradle && Seen(C.At,300.)) {
        const FVector Here=C.At+FVector(0.,0.,C.Now);
        const bool bNear=FVector::DistSquared2D(Nearest(C.At),C.At)<26.*26. && bSomebody;
        C.Hail=FMath::FInterpTo(C.Hail,bNear?1.:0.,Dt,3.);
        if(!bNear) {
            if(C.Rest>0.) C.Rest-=Dt;
            else {
                C.Now+=C.Way*Dt*.55;
                if(C.Now>C.High) { C.Now=C.High; C.Way=-1.; C.Rest=4.; } else if(C.Now<C.Low) { C.Now=C.Low; C.Way=1.; C.Rest=5.; }
                if(FMath::Fmod(C.Now,3.4)<Dt*.55) C.Rest=3.5;
            }
        } else if(C.Now>C.Low+2.) C.Now-=Dt*.8;                      // he comes down to have a look
        C.Cradle->SetRelativeLocation((Here+Side(C.Yaw)*(.03*FMath::Sin(T*.9)))*100.);
        // Wiping the glass behind him, or waving at the street.
        if(C.Arm) {
            const FQuat Wipe=FQuat(FVector::ForwardVector,-1.05)*FQuat(FVector::RightVector,.55*FMath::Sin(T*2.1));
            const FQuat Greet=FQuat(FVector::ForwardVector,.16)*FQuat(FVector::RightVector,-.35+.62*FMath::Sin(T*6.2));
            C.Arm->SetRelativeRotation(FQuat::Slerp(Wipe,Greet,float(C.Hail)));
        }
        if(bNear && T>C.Next) {                                       // foam out of his bucket
            C.Next=T+Dice.FRandRange(.25f,.6f);
            Effects.Emit(Here+Side(C.Yaw)*1.25+Out(C.Yaw)*.75+FVector(0.,0.,.4),{Dice.FRandRange(-.4f,.4f),Dice.FRandRange(-.4f,.4f),Dice.FRandRange(.5f,1.2f)},FLinearColor(.82f,.94f,1.f,.7f),EIslandMask::Halo,2.6,.10,.03,.5);
        }
    }

    // ---- The dinosaur in the wall of the museum: it follows him with its head. When he comes close it has something to say.
    for(auto& R:Gevel.Rexes) if(R.Head && Seen(R.At,260.)) {
        const FVector D=Nearest(R.At)+FVector(0.,0.,1.2)-R.At;
        const double Away=D.Size2D(),U=FVector::DotProduct(D,Side(R.Yaw)),V=FVector::DotProduct(D,Out(R.Yaw));
        const bool bLooks=Away<48. && V>0.;
        const double Turn=bLooks?FMath::Clamp(FMath::Atan2(V,U),-.15,1.15):.22+.18*FMath::Sin(T*.37),Nod=bLooks?FMath::Clamp(FMath::Atan2(-D.Z,FMath::Max(3.,Away)),-.3,.62):.06*FMath::Sin(T*.53);
        R.Turn=FMath::FInterpTo(R.Turn,Turn,Dt,2.2); R.Nod=FMath::FInterpTo(R.Nod,Nod,Dt,2.);
        if(R.Said>T) R.Said=-99.;
        if(Away<17. && bSomebody && T>R.Said+9.) {
            static const ESound Words[]={ESound::dino_glad,ESound::dino_burp,ESound::dino_song,ESound::dino_hiccup,ESound::dino_snort};
            static const double Lasts[]={1.5,1.1,2.6,.5,1.};
            R.Said=T; R.Long=Lasts[R.Word%5]; Sounds.Play(Words[R.Word%5],.6*FMath::Max(.3,Loud(R.At,70.)),0.,.8); R.Word++;
            const FVector Mouth=R.At+(Side(R.Yaw)*FMath::Cos(R.Turn)+Out(R.Yaw)*FMath::Sin(R.Turn))*2.6-FVector(0.,0.,.5);
            for(int n=0;n<16;n++) Effects.Emit(Mouth,(Side(R.Yaw)*FMath::Cos(R.Turn)+Out(R.Yaw)*FMath::Sin(R.Turn))*Dice.FRandRange(1.f,3.f)+FVector(Dice.FRandRange(-.7f,.7f),Dice.FRandRange(-.7f,.7f),Dice.FRandRange(-.2f,1.f)),
                FLinearColor::MakeFromHSV8(uint8(n*16),150,255),EIslandMask::Core,1.4,.09,.05,.4);
        }
        const double Since=T-R.Said,Wide=Since<R.Long?.18+.34*FMath::Abs(FMath::Sin(Since*(R.Long>2.?5.:3.)*PI/2.)):bLooks && Away<17.?.10+.03*FMath::Sin(T*2.):.03;
        R.Open=FMath::FInterpTo(R.Open,Wide,Dt,9.);
        R.Head->SetRelativeRotation(FQuat(FRotator(0.,FMath::RadiansToDegrees(R.Yaw)-90.,0.))*FQuat(FVector::UpVector,R.Turn)*FQuat(FVector::RightVector,R.Nod));
        if(R.Jaw) R.Jaw->SetRelativeRotation(FQuat(FVector::RightVector,R.Open));
    }

    // ---- The town hall: three strokes of the clock, then the figures on the balcony go round to a tune.
    for(auto& C:Gevel.Chimes) {
        if(C.Since>T) { C.Since=-99.; C.Note=99; }
        if(const FVector Who=Nearest(C.Stand);T>C.Since+38. && FVector::DistSquared2D(Who,C.Stand)<17.*17. && FMath::Abs(Who.Z-C.Stand.Z)<6. && bSomebody) { C.Since=T; C.Note=-3; }
        const double Age=T-C.Since;
        if(C.Note<int(UE_ARRAY_COUNT(Tune))) {
            double When=0.; if(C.Note<0) When=(C.Note+3)*1.15; else { When=3.6; for(int k=0;k<C.Note;k++) When+=Beat[k]*.36; }
            if(Age>=When) {
                if(C.Note<0) Sounds.Play(ESound::church_bell,.45*FMath::Max(.25,Loud(C.At,120.)),0.,1.26);
                else {
                    Sounds.Play(ESound::piano_note,.42*FMath::Max(.2,Loud(C.At,90.)),0.,FMath::Pow(2.,(Tune[C.Note]+9)/12.));
                    for(int n=0;n<6;n++) Effects.Emit(C.At+FVector(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f),Dice.FRandRange(1.f,1.8f)),Out(FMath::DegreesToRadians(C.Yaw+90.))*Dice.FRandRange(.5f,2.f)+FVector(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f),Dice.FRandRange(1.f,2.6f)),
                        FLinearColor::MakeFromHSV8(uint8((Tune[C.Note]*31+n*20)%256),190,255),EIslandMask::Paper,3.2,.09,0.,1.1,Dice.FRandRange(-6.f,6.f));
                }
                C.Note++;
            }
        }
        if(C.Board && Seen(C.At,300.)) {
            const double Go=Gentle((Age-3.2)/.8)*(1.-Gentle((Age-11.)/2.));
            C.Turned=FMath::Fmod(C.Turned+Dt*(6.+95.*Go),360.);
            C.Board->SetRelativeRotation(FRotator(0.,C.Yaw+C.Turned,0.));
            C.Board->SetRelativeLocation((C.At+FVector(0.,0.,Go*.05*FMath::Abs(FMath::Sin(Age*8.7))))*100.);
        }
    }

    // ---- Popcorn: it jumps out of the cart of the cinema.
    for(auto& B:Gevel.Pops) {
        if(B.Since>T) B.Since=-99.;
        if(const FVector Who=Nearest(B.At);T>B.Since+11. && FVector::DistSquared2D(Who,B.At)<8.*8. && FMath::Abs(Who.Z-B.At.Z)<5.) { B.Since=T; B.Next=T; }
        if(T-B.Since<4.2 && T>=B.Next) {
            B.Next=T+.075; const double Mad=1.-FMath::Abs(T-B.Since-2.1)/2.6;
            if(Dice.FRand()<.6) Sounds.Play(ESound::pop,.17*Loud(B.At,40.)*(.5+Mad),0.,Dice.FRandRange(1.5f,2.6f));
            for(int n=0;n<3;n++) Effects.Emit(B.At+FVector(Dice.FRandRange(-.25f,.25f),Dice.FRandRange(-.25f,.25f),.1),FVector(B.Out*Dice.FRandRange(.1f,1.8f),0.)+FVector(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f),Dice.FRandRange(2.f,4.6f)*(.6+.5*Mad)),
                n%2?FLinearColor(1.f,.92f,.66f):FLinearColor(1.f,.98f,.9f),EIslandMask::Foam,1.5,.075,.01,7.5);
        }
    }

    // ---- The radio: it plays for who stands before it, its loudspeakers jump with the drum, and after his horn comes the next song.
    const bool bHorn=HornEcho>Gevel.HornWas+.5; Gevel.HornWas=HornEcho;
    for(auto& R:Gevel.Radios) {
        const FVector Who=Nearest(R.Stand); const double Away=FVector::Dist2D(Who,R.Stand);
        if(R.Next>T+5. || R.Quiet>T+60.) { R.Next=T; R.Quiet=0.; }
        if(Away>34. || !bSomebody) { if(R.Step>=0) { R.Step=-1; R.Song=(R.Song+1)%4; R.Quiet=T+2.; } }
        else if(bHorn && FVector::DistSquared2D(Me,R.Stand)<60.*60.) { R.Song=R.Step<0?R.Song:(R.Song+1)%4; R.Step=0; R.Next=T+.12; Sounds.Play(ESound::pop,.4,0.,.7); }
        else if(R.Step<0 && Away<20. && T>R.Quiet) { R.Step=0; R.Next=T; }
        if(R.Step>=0 && T>=R.Next) {
            const double Near=FMath::Max(.12,Loud(R.At,75.)); const int Tone=Songs[R.Song][R.Step%32];
            R.Next=FMath::Max(T-.05,R.Next)+Pace[R.Song];
            if(Tone>-90) Sounds.Play(ESound::piano_note,.36*Near,0.,FMath::Pow(2.,(Tone+3)/12.));
            if(R.Step%4==0 || (R.Song%2 && R.Step%8==6)) {
                Sounds.Play(ESound::ball_kick,.42*Near,0.,.62); R.Punch=1.;
                for(int n=0;n<2;n++) for(int k=0;k<5;k++) {                   // sparks of colour out of both cones
                    const double A=Dice.FRandRange(0.f,6.28f),Reach=Dice.FRandRange(.4f,1.7f);
                    Effects.Emit(R.Rest[n]+Side(R.Yaw)*(FMath::Cos(A)*Reach)+Out(R.Yaw)*.4+FVector(0.,0.,FMath::Sin(A)*Reach),Out(R.Yaw)*Dice.FRandRange(1.5f,4.f)+FVector(Dice.FRandRange(-.6f,.6f),Dice.FRandRange(-.6f,.6f),Dice.FRandRange(.2f,1.4f)),
                        FLinearColor::MakeFromHSV8(uint8((R.Step*24+k*18+n*70)%256),200,255),EIslandMask::Paper,2.4,.10,0.,1.6,Dice.FRandRange(-6.f,6.f));
                }
            } else if(R.Step%2) { Sounds.Play(ESound::pop,.10*Near,0.,2.7); R.Punch=FMath::Max(R.Punch,.45); }
            if(++R.Step>=64) { R.Step=-1; R.Song=(R.Song+1)%4; R.Quiet=T+7.; }
        }
        if(R.Punch>.002 && Seen(R.At,240.)) {
            R.Punch*=FMath::Exp(-Dt*9.);
            for(int n=0;n<2;n++) if(R.Cone[n]) R.Cone[n]->SetRelativeLocation((R.Rest[n]+Out(R.Yaw)*(.30*R.Punch*FMath::Cos((1.-R.Punch)*9.)))*100.);
        }
    }
    // ---- The robot lifts his hand and waves to whoever comes by, with three little words of his own.
    for(auto& R:Gevel.Robots) {
        if(!Seen(R.At,170.)) continue; if(R.Since>T) R.Since=-99.;
        const FVector Who=Nearest(R.Stand); const bool bNear=bSomebody && FVector::DistSquared2D(Who,R.Stand)<(R.bThere?44.*44.:36.*36.) && FMath::Abs(Who.Z-R.Stand.Z)<14.;
        if(bNear && !R.bThere && T>R.Since+25.) { R.Since=T; R.Said=0; } R.bThere=bNear;
        if(R.Said<4 && T>R.Since+.5+R.Said*.24) { static const double Word[4]={1.,1.5,1.25,2.}; Sounds.PlayAt(Sounds.Has(ESound::radio_beep)?ESound::radio_beep:ESound::ding,.40,R.At-Eye,ViewYaw,34.,Word[R.Said]*.8); Sounds.PlayAt(ESound::pop,.22,R.At-Eye,ViewYaw,34.,Word[R.Said]*1.2); if(!R.Said) Toon(EToon::Glitter,R.At+FVector(0.,0.,6.5),1.4); R.Said++; }
        const double Was=R.Up; R.Up=FMath::FInterpTo(R.Up,bNear?1.:0.,Dt,2.6); if(!bNear && R.Up<.002) { if(Was<=0.) continue; R.Up=0.; }
        R.Beat+=Dt*5.4*R.Up; if(R.Up<=0.) R.Beat=0.;
        if(R.Arm) R.Arm->SetRelativeRotation((FQuat(Out(R.Yaw),R.Up*(.36*FMath::Sin(R.Beat)-.26))*FRotator(0.,FMath::RadiansToDegrees(R.Yaw)-90.,0.).Quaternion()).Rotator());
    }
    // ---- The cake: whoever comes to it hears happy birthday on little bells, and with every note paper flies from between the candles.
    for(auto& C:Gevel.Cakes) {
        if(C.Since>T) { C.Since=-99.; C.Note=99; }
        if(const FVector Who=Nearest(C.Stand);T>C.Since+45. && FVector::DistSquared2D(Who,C.Stand)<20.*20. && FMath::Abs(Who.Z-C.Stand.Z)<8. && bSomebody) { C.Since=T; C.Note=0; }
        if(C.Note>=int(UE_ARRAY_COUNT(Party))) continue;
        double When=.4; for(int k=0;k<C.Note;k++) When+=PartyBeat[k]*.42;
        if(T-C.Since<When) continue;
        const double Near=FMath::Max(.12,Loud(C.At,95.)); Sounds.Play(ESound::piano_note,.42*Near,0.,FMath::Pow(2.,(Party[C.Note]+3)/12.)); Sounds.Play(ESound::ding,.12*Near,0.,FMath::Pow(2.,Party[C.Note]/12.));
        const bool bLast=C.Note==int(UE_ARRAY_COUNT(Party))-1;
        for(int n=0;n<(bLast?60:9);n++) {
            const double X=Dice.FRandRange(-10.f,10.f); FLinearColor Paper=FLinearColor::MakeFromHSV8(uint8((Party[C.Note]*23+n*29)%256),190,255);
            auto& E=Effects.Emit(C.At+Side(C.Yaw)*X+FVector(0.,0.,Dice.FRandRange(0.f,3.f)),Out(C.Yaw)*Dice.FRandRange(1.f,4.5f)+FVector(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f),Dice.FRandRange(2.f,5.5f)),Paper,EIslandMask::Paper,Dice.FRandRange(5.f,8.f),Dice.FRandRange(.10f,.17f),0.,1.1,Dice.FRandRange(-6.f,6.f)); E.Drag=1.1; E.Wind=.5;
        }
        if(bLast) { for(double E:{-8.,0.,8.}) Toon(EToon::Confetti,C.At+Side(C.Yaw)*E+FVector(0.,0.,1.),2.); Sounds.Play(ESound::kids_yay,.5*Near,0.,1.05); }
        C.Note++;
    }
    // ---- The aquarium bubbles, mice call out of the holes of the cheese, and before the toy blocks every step sideways is a tone: two together make a tune.
    for(auto& L:Gevel.Lively) {
        if(!Seen(L.At,60.)) { L.bThere=false; continue; } if(L.Since>T || L.Next>T+60.) { L.Since=-99.; L.Next=0.; }
        const FVector Front=Out(L.Yaw),Along=Side(L.Yaw),Who=Nearest(L.At+Front*5.); const bool bNear=bSomebody && FVector::DistSquared2D(Who,L.At+Front*5.)<(L.bThere?22.*22.:17.*17.) && FMath::Abs(Who.Z-L.At.Z)<8.;
        const bool bNew=bNear && !L.bThere && T>L.Since+14.; L.bThere=bNear; if(bNew) L.Since=T;
        const auto Ring=[&](ESound Which,ESound Else,double Gain,const FVector& Where,double Rate,double Far) { Sounds.PlayAt(Sounds.Has(Which)?Which:Else,Gain,Where-Eye,ViewYaw,Far,Rate); };
        if(L.What==0) {
            if(bNew) Ring(ESound::whale_song,ESound::bubbles,.38,L.At+FVector(0.,0.,9.),1.5,26.);
            if(bNear && T>=L.Next) { L.Next=T+.42; const FVector Where=L.At+Along*Dice.FRandRange(-3.4f,3.4f)+Front*.5+FVector(0.,0.,Dice.FRandRange(5.2f,14.f)); Toon(EToon::Bubbels,Where,Dice.FRandRange(.7f,1.2f)); if(Dice.FRand()<.3) Ring(ESound::bubbles,ESound::pop,.26,Where,Dice.FRandRange(.9f,1.5f),14.); }
        } else if(L.What==1) {
            if(bNear && (bNew || (L.Left<=0 && T>L.Since+13.))) { L.Since=T; L.Left=5; L.Next=T+.3; }
            if(L.Left>0 && T>=L.Next) {                       // one answers the other, each out of a hole of its own
                L.Next=T+Dice.FRandRange(.16f,.42f); L.Left--; const FVector Where=L.At+Along*((Dice.RandRange(0,3)-1.5)*3.85)+Front*.4+FVector(0.,0.,6.2+3.3*Dice.RandRange(0,3));
                Ring(ESound::maan_piep,ESound::ding,.24,Where,Dice.FRandRange(1.7f,2.4f),20.);
                for(int n=0;n<7;n++) { auto& E=Effects.Emit(Where,Front*Dice.FRandRange(.8f,2.4f)+FVector(Dice.FRandRange(-.9f,.9f),Dice.FRandRange(-.9f,.9f),Dice.FRandRange(.6f,2.2f)),FLinearColor(1.f,.62f,.06f),EIslandMask::Paper,Dice.FRandRange(1.8f,3.f),Dice.FRandRange(.06f,.11f),0.,3.2,Dice.FRandRange(-6.f,6.f)); E.Drag=.8; }
                if(!L.Left) Toon(EToon::Hartjes,Where+Front*.6,.8);
            }
        } else {
            static const int Scale[8]={0,2,4,7,9,12,14,16}; static const FLinearColor Tint[8]={{.86f,.05f,.03f},{.93f,.28f,.02f},{.95f,.50f,.02f},{.10f,.50f,.07f},{.03f,.42f,.55f},{.03f,.19f,.68f},{.36f,.06f,.58f},{.90f,.22f,.50f}};
            for(int N=0;N<=FMath::Min(9,Gevel.Others.Num());N++) {
                const FVector P2=(N?Gevel.Others[N-1]:Me)-L.At; const double U=FVector::DotProduct(P2,Along),V=FVector::DotProduct(P2,Front);
                const int Zone=V>-.5 && V<7.5 && FMath::Abs(U)<7.7 && FMath::Abs(P2.Z)<3. && (N || !bFlies)?FMath::Clamp(int((U+7.7)/1.925),0,7):-1;
                if(Zone==L.Zone[N]) continue; L.Zone[N]=Zone; if(Zone<0) continue;
                const FVector Where=L.At+Along*(-7.7+1.925*(Zone+.5))+Front*.6+FVector(0.,0.,6.1);
                Ring(ESound::blok_hout,ESound::ding,.42,Where,FMath::Pow(2.,(Scale[Zone]-4)/12.),18.); Ring(ESound::piano_note,ESound::ding,.30,Where,FMath::Pow(2.,(Scale[Zone]+3)/12.),18.);
                for(int F=0;F<5;F++) for(int n=0;n<3;n++) { auto& E=Effects.Emit(Where+FVector(0.,0.,F*3.3),Front*Dice.FRandRange(1.f,2.6f)+FVector(Dice.FRandRange(-.8f,.8f),Dice.FRandRange(-.8f,.8f),Dice.FRandRange(.5f,2.f)),Tint[Zone],n?EIslandMask::Paper:EIslandMask::Core,Dice.FRandRange(1.f,2.f),Dice.FRandRange(.08f,.15f),0.,2.,Dice.FRandRange(-6.f,6.f)); E.Drag=.9; }
            }
        }
    }
    // ---- The paintings on the side walls answer who comes and stands before one, and his horn: the first time a little, then more, the third time all of it.
    for(auto& P:Gevel.Paints) {
        const double Far=FVector::DistSquared2D(Me,P.Stand); if(Far>120.*120. && !P.bWas && T>P.Since+4.) continue;
        if(P.Since>T) P.Since=-99.;
        const bool bNear=bSomebody && FVector::DistSquared2D(Nearest(P.Stand),P.Stand)<6.5*6.5,bCalled=bHorn && Far<45.*45.;
        if((bCalled && T>P.Since+1.4) || (bNear && !P.bWas && T>P.Since+16.)) {
            P.Since=T+(bCalled?.35:.1); P.Next=P.Since; P.Turn++;
            static const ESound Voices[]={ESound::whale_song,ESound::crop_rustle,ESound::bubbles,ESound::kids_yay,ESound::dier_vos,ESound::parrot,ESound::rocket_roar,ESound::slurp};
            Sounds.Play(Voices[P.What&7],.5*FMath::Max(.15,Loud(P.At,60.)),0.,1.+.12*(P.Turn%3));
        }
        P.bWas=bNear;
        const int Third=P.Turn<0?0:P.Turn%3; const double Age=T-P.Since; if(Age<0. || Age>1.3+.7*Third || T<P.Next || !Seen(P.At,220.)) continue;
        P.Next=T+(Third==2?.16:.26);
        static const EToon Does[]={EToon::Plons,EToon::Bladeren,EToon::Bubbels,EToon::Hartjes,EToon::Hartjes,EToon::Veren,EToon::Vonken,EToon::Plons};
        const FVector Go(P.Out.X*(P.What==6?.5:1.6),P.Out.Y*(P.What==6?.5:1.6),P.What==0?5.:P.What==6?-4.:P.What==7?-2.5:1.2);
        Toon(Does[P.What&7],P.At+FVector(0.,0.,P.What==0?.15*P.Size*FMath::Sin(Age*9.):0.),(.55+.25*Third)*FMath::Clamp(P.Size,.8,1.4),Go);
        if(Third==2 && Dice.FRand()<.5f) Toon(EToon::Glitter,P.At+FVector(P.Out.Y,-P.Out.X,0.)*Dice.FRandRange(-1.6f,1.6f)*P.Size+FVector(0.,0.,Dice.FRandRange(-1.f,1.f)*P.Size),.7);
    }
    // ---- The steamer: a deep horn and clouds out of its funnel when he comes by, every time a little different; it answers his horn as well.
    for(auto& B:Gevel.Steams) {
        if(B.Since>T) { B.Since=-99.; B.Toot=99; }
        const bool bNear=FVector::DistSquared2D(Nearest(B.Stand),B.Stand)<18.*18. && bSomebody;
        const bool bCalled=bHorn && FVector::DistSquared2D(Me,B.Stand)<60.*60.;
        if((bCalled && T>B.Since+1.2) || (bNear && !B.bWas && T>B.Since+25.)) { B.Since=T+(bCalled?.55:0.); B.Toot=0; B.Turn++; }
        B.bWas=bNear;
        const int Many=B.Turn%3==0?4:B.Turn%3==1?1:2; const double Gap=Many==4?.32:1.1;
        if(B.Toot<Many && T>=B.Since+B.Toot*Gap) { Sounds.Play(ESound::horn_boat,.55*FMath::Max(.2,Loud(B.At,130.)),0.,Many==4?1.35+.12*B.Toot:.72+.1*B.Toot); B.Toot++; B.Next=T; }
        const double Age=T-B.Since;
        if(Age>=0. && Age<Many*Gap+.5 && T>=B.Next && Seen(B.At,300.)) {
            B.Next=T+.06;
            for(int n=0;n<2;n++) Effects.Emit(B.At+FVector(Dice.FRandRange(-.3f,.3f),Dice.FRandRange(-.3f,.3f),.1),{Dice.FRandRange(-.4f,.9f),Dice.FRandRange(-.5f,.5f),Dice.FRandRange(2.6f,4.4f)},
                B.Turn%3==0?FLinearColor::MakeFromHSV8(uint8(int(T*300.)%256),90,255):FLinearColor(.95f,.96f,1.f),EIslandMask::Smoke,2.8,.55,1.7,-.25);
        }
    }

    // ---- The bell of the school, and everybody who shouts in the yard behind it.
    for(auto& S:Gevel.Schools) {
        if(S.Since>T) { S.Since=-99.; S.Stroke=99; }
        if(const FVector Who=Nearest(S.Stand);T>S.Since+45. && FVector::DistSquared2D(Who,S.Stand)<14.*14. && FMath::Abs(Who.Z-S.Stand.Z)<5. && bSomebody) { S.Since=T; S.Stroke=0; }
        if(S.Stroke<6 && T-S.Since>=S.Stroke*.42) { Sounds.Play(ESound::church_bell,.20*FMath::Max(.3,Loud(S.At,80.)),0.,S.Stroke%2?2.1:2.35); if(++S.Stroke==6) Sounds.Play(ESound::kids_yay,.35,0.,1.); }
    }
}
