// The game room of his house: the hockey table (rules in IslandHockey.h), Bliep, the robot that plays against him with an arm that
// stretches, the football table, the drums, and the fridge next door. Models: Tools/house/samen.py. Called by AnimateThuis.
#include "IslandGame.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)
using namespace island;

// A sound that may only be there in the version with all new sounds: by its name, else the one that was always there.
ESound AIslandPilot::Klank(const TCHAR* Name,ESound Else) const
{
    static const TCHAR* const Names[]={
#define X(Each) TEXT(#Each),
        ISLAND_SOUNDS(X)
#undef X
    };
    for(int i=0;i<int(ESound::Count);i++) if(!FCString::Strcmp(Names[i],Name)) return Sounds.Has(ESound(i))?ESound(i):Else;
    return Else;
}

void AIslandPilot::ShowTafel(bool bSeen)
{
    FThuis& T=*Thuiswerk;
    for(auto* Part:{T.Bats[0],T.Bats[1],T.Puck,T.Robot[0],T.Robot[1],T.Robot[2],T.Arms[0],T.Arms[1],T.Palms[0],T.Palms[1],T.Football,T.Cymbals[0],T.Cymbals[1],T.Sticks[0],T.Sticks[1]}) if(Part) Part->SetVisibility(bSeen);
    for(auto* Part:{T.Robot[3],T.Robot[4]}) if(Part) Part->SetVisibility(false);
    for(auto* Part:T.Rods) if(Part) Part->SetVisibility(bSeen);
    if(T.Goals) T.Goals->SetVisibility(bSeen);
    if(!bSeen && T.ColdLight) T.ColdLight->SetVisibility(false);
}

void AIslandPilot::AnimateTafel(double Dt,const FVector& Eye)
{
    FThuis& T=*Thuiswerk;
    Hockey& H=Game.hockey;
    const double Now=Game.time;
    const Pose& P=Game.fleet[Foot];
    const FVector Me=FVector(P.x,P.y,P.z)-T.Base;
    const bool Below=Eye.Z<5.6, Zaal=Below && Eye.X>-6. && Eye.X<19. && Eye.Y>4. && Eye.Y<27.;
    const auto Place=[&](UStaticMeshComponent* Part,const FVector& At,const FQuat& Turn) { if(Part) Part->SetRelativeLocationAndRotation((T.Base+At)*100.,Turn); };
    const auto Loud=[&](double Gain) { return Gain*FMath::Clamp(1.2-FVector::Dist(Eye,FVector(Hockey::X,Hockey::Y,1.2))/22.,0.,1.); };

    if(bTest) {                                                                      // for the pictures
        if(IslandTune(TEXT("koel"),0.)>.5) T.Fridge=2.;
        if(IslandTune(TEXT("voet"),0.)>.5 && T.Kick<=0.) { T.Kick=2.4; T.KickWas=-1; }
        if(IslandTune(TEXT("drum"),0.)>.5 && T.Drum>1.8) T.Drum=0.;
        if(IslandTune(TEXT("hockey"),0.)>.5 && H.mine<0) H.Sit(0);
    }
    // ---- What was heard at the table in this step.
    const ESound Klik=Klank(TEXT("airhockey"),ESound::pop);
    for(int i=0;i<H.count;i++) {
        const auto& E=H.heard[i];
        const double Pan=FMath::Clamp((H.mine==1?-H.v:H.v)*1.4,-.7,.7);
        if(E.what==Hockey::What::Bat && Now>T.NextBat) { T.NextBat=Now+.05; Sounds.Play(Klik,Loud(FMath::Clamp(.16+E.hard*.14,0.,.6)),Pan,Klik==ESound::pop?.62:1.); }
        else if(E.what==Hockey::What::Wall && E.hard>.25) Sounds.Play(Klik,Loud(FMath::Clamp(E.hard*.08,.03,.22)),Pan,Klik==ESound::pop?1.15:1.35);
        else if(E.what==Hockey::What::Goal || E.what==Hockey::What::Won) {
            const bool His=H.mine>=0 && E.who==H.mine, Big=E.what==Hockey::What::Won;
            const FVector Mouth=T.Base+FVector(Hockey::X+(E.who?-1.:1.)*1.08,Hockey::Y,.86);
            for(int k=0;k<(Big?90:34);k++) Effects.Emit(Mouth,FVector(Effects.Random.FRandRange(-1.3f,1.3f),Effects.Random.FRandRange(-1.3f,1.3f),Effects.Random.FRandRange(1.f,Big?4.4f:2.8f)),
                k%3?(E.who?FLinearColor(.16f,.5f,1.f,1.f):FLinearColor(1.f,.22f,.16f,1.f)):FLinearColor(1.f,.8f,.2f,1.f),k%2?EIslandMask::Paper:EIslandMask::Core,Big?2.6:1.5,.035,0.,2.6,Effects.Random.FRandRange(-4.f,4.f));
            Sounds.Play(ESound::ding,Loud(.7),0.,His?1.5:1.1); Sounds.Play(His?ESound::kids_yay:ESound::pop,Loud(.5));
            if(His) { Cast2.Cheer=1.5; T.BliepOh=.9; } else T.BliepGlad=1.6;
            if(Big) { Sounds.Play(ESound::fanfare_hero,Loud(.5)); if(His) { Lore.Confetti=FMath::Max(Lore.Confetti,1.4); Cast2.Cheer=3.; } T.BliepGlad=4.; T.BliepJig=4.; }
        }
        else if(E.what==Hockey::What::Serve) Sounds.Play(ESound::boost_whoosh,Loud(.12),0.,2.2);
    }
    // Two screens: his bat eight times a second, and at once when he hits the puck or lets one in.
    if(H.mine>=0) {
        bool Goal=false; for(int i=0;i<H.count;i++) Goal|=H.heard[i].what==Hockey::What::Goal || H.heard[i].what==Hockey::What::Won;
        const FVector Seat=T.Base+FVector(H.mine?9.4:5.4,14.2,0.);
        const auto Tell=[&](uint32 Kind,double A,double B,double C,double D) { if(HomeTold.Num()<16) HomeTold.Add({FName(TEXT("hockey")),Kind|uint32(H.mine)<<4,Seat,float(A),float(B),float(C),float(D)}); };
        if(H.told) { if(Goal) Tell(3,0.,0.,0.,0.); else Tell(2,H.u,H.v,H.vu,H.vv); }
        if(Now>T.NextTell || T.NextTell>Now+1.) { T.NextTell=Now+.125; Tell(1,H.side[H.mine].u,H.side[H.mine].v,0.,0.); }
    } else if(T.NextTell>0.) { T.NextTell=0.; if(HomeTold.Num()<16) HomeTold.Add({FName(TEXT("hockey")),4u,T.Base}); }

    // ---- Bats, puck and the burning stars.
    if(Zaal || Dt==0.) {
        const FVector Table(Hockey::X,Hockey::Y,Hockey::Top);
        for(int s=0;s<2;s++) Place(T.Bats[s],Table+FVector(H.side[s].u,H.side[s].v,.0015+.055*FMath::SmoothStep(0.,1.,H.side[s].lift)),FQuat::Identity);
        if(T.Puck) {
            const bool Shows=!(H.Busy() && H.wait>.45);
            T.Puck->SetVisibility(Shows);
            Place(T.Puck,Table+FVector(FMath::Clamp(H.u+H.offU,-1.14,1.14),FMath::Clamp(H.v+H.offV,-.48,.48),H.Busy()?.0045:.001),FQuat(FVector::UpVector,H.turn));
        }
        const int Score=H.side[0].goals*8+H.side[1].goals+(H.winner>=0 && FMath::Fmod(H.party,.5)<.2?64:0);
        if(T.Goals && Score!=T.GoalsUp) {
            T.GoalsUp=Score; T.Goals->ClearInstances();
            // The red one stands at -u: on both faces of the bar his stars are on the side of -v, as drawn on the table.
            for(int s=0;s<2;s++) if(!(Score&64) || s!=H.winner) for(int i=0;i<FMath::Min(5,H.side[s].goals);i++)
                T.Goals->AddInstance(FTransform(FQuat::Identity,(T.Base+FVector(Hockey::X,Hockey::Y+(s?1.:-1.)*(.09+i*.113),1.77))*100.));
        }
    }

    // ---- Bliep. It rolls to the free end of the table when he plays alone, and goes back to its own corner afterwards.
    const int End=H.mine>=0 && H.side[1-H.mine].who==Hockey::Who::Robot?1-H.mine:-1;
    const FVector Home(4.7,12.6,0.), Post=End<0?Home:FVector(Hockey::X+(End?1.58:-1.58),Hockey::Y+H.side[End].v*.5,0.);
    if(Zaal || End>=0 || Dt==0.) {
        const double Lane=12.72;
        FVector To=Post;
        const bool There=FVector::Dist2D(T.BliepAt,Post)<.45;
        if(!There && FMath::Abs(T.BliepAt.X-Post.X)>.12) To=T.BliepAt.Y>Lane+.12?FVector(T.BliepAt.X,Lane,0.):FVector(Post.X,Lane,0.);
        const FVector Way=To-T.BliepAt; const double Left=Way.Size2D(), Go=FMath::Min(Left,Dt*(There?1.6:2.3));
        if(Left>1.e-4) T.BliepAt+=Way/Left*Go;
        if(Dt==0. || !Below) T.BliepAt=Post;
        const bool Rolls=Go>Dt*.5 && !There;
        const FVector Look=Me-T.BliepAt; const double Far=Look.Size2D();
        const bool Sees=Game.active==Foot && Game.riding<0 && Far<7. && FMath::Abs(Look.Z)<2.;
        const double Wants=End>=0 && There?(End?UE_DOUBLE_PI:0.):Rolls?FMath::Atan2(Way.Y,Way.X):Sees?FMath::Atan2(Look.Y,Look.X):1.571;
        T.BliepYaw+=Wrap(Wants-T.BliepYaw)*(1.-FMath::Exp(-Dt*7.));
        // It greets him when he comes in.
        if(Sees && Far<5.5 && !T.bBliepMet) { T.bBliepMet=true; T.BliepWave=2.2; T.BliepGlad=2.4; Sounds.Play(ESound::radio_beep,.28,0.,1.5); }
        if(Far>16.) T.bBliepMet=false;
        for(double* Clock:{&T.BliepWave,&T.BliepGlad,&T.BliepOh,&T.BliepJig}) *Clock=FMath::Max(0.,*Clock-Dt);
        T.BliepBlink-=Dt; if(T.BliepBlink<-.13) T.BliepBlink=Effects.Random.FRandRange(1.8f,4.6f);
        // Its head looks at the puck in the game, and else at him.
        FVector Sight=Sees?FVector(Me.X,Me.Y,Me.Z+1.1):T.BliepAt+FVector(FMath::Cos(T.BliepYaw)*3.,FMath::Sin(T.BliepYaw)*3.,.9);
        if(End>=0 && There) Sight=FVector(Hockey::X+H.u,Hockey::Y+H.v,Hockey::Top);
        const FVector Neck=T.BliepAt+FVector(0.,0.,.70), Line=Sight-Neck;
        const double Head=FMath::Clamp(Wrap(FMath::Atan2(Line.Y,Line.X)-T.BliepYaw),-1.2,1.2), Nod=FMath::Clamp(FMath::Atan2(Line.Z,FMath::Max(.2,Line.Size2D())),-.75,.5);
        const double Ease=1.-FMath::Exp(-Dt*10.);
        T.BliepHead+=(Head-T.BliepHead)*Ease; T.BliepNod+=(Nod-T.BliepNod)*Ease;
        const double Jig=T.BliepJig>0.?FMath::Min(1.,T.BliepJig*2.):0., Beat=Now*9.;
        const double Lift=.018*FMath::Sin(Now*2.1)*(1.-Jig)+Jig*.05*FMath::Abs(FMath::Sin(Beat));
        const FQuat Body=FQuat(FVector::UpVector,T.BliepYaw+Jig*.55*FMath::Sin(Beat*.5))*FQuat(FVector(0.,1.,0.),Rolls?.10:-.02*FMath::Sin(Now*1.7))*FQuat(FVector(1.,0.,0.),Jig*.12*FMath::Sin(Beat));
        const FVector Root=T.BliepAt+FVector(0.,0.,Jig*.04*FMath::Abs(FMath::Sin(Beat)));
        Place(T.Robot[0],Root,Body);
        const FQuat Up=Body*FQuat(FVector::UpVector,T.BliepHead)*FQuat(FVector(0.,1.,0.),-T.BliepNod)*FQuat(FVector(1.,0.,0.),.10*FMath::Sin(Now*.9)+Jig*.2*FMath::Sin(Beat+1.));
        const FVector Top=Root+Body.RotateVector(FVector(0.,0.,.70+Lift));
        const int Face=T.BliepOh>0.?4:T.BliepGlad>0.?3:2;
        for(int i=1;i<5;i++) Place(T.Robot[i],Top,Up);
        for(int i=2;i<5;i++) if(T.Robot[i]) T.Robot[i]->SetVisibility(i==Face && !(Face==2 && T.BliepBlink<0.));
        // Hands: the right one on its bat, the left one waves or hangs beside it.
        for(int s=0;s<2;s++) {
            const double Side=s?-1.:1.;                                             // 0: its right hand
            const FVector Shoulder=Root+Body.RotateVector(FVector(0.,Side*.235,.52));
            FVector Hand=Root+Body.RotateVector(FVector(.10+.03*FMath::Sin(Now*1.9+s),Side*.33,.27+.02*FMath::Sin(Now*2.3+s*2.)));
            if(s==0 && End>=0 && There) Hand=FVector(Hockey::X+H.side[End].u,Hockey::Y+H.side[End].v,Hockey::Top+.125);
            else if((s==1 && T.BliepWave>0.) || Jig>.2) Hand=Root+Body.RotateVector(FVector(.12,Side*(.40+.09*FMath::Sin(Now*13.)),1.02+.05*FMath::Sin(Now*13.+1.)));
            T.BliepHands[s]+=(Hand-T.BliepHands[s])*(Dt==0.?1.:1.-FMath::Exp(-Dt*(s==0 && End>=0 && There?40.:11.)));
            const FVector Arm=T.BliepHands[s]-Shoulder; const double Long=FMath::Max(.05,Arm.Size());
            if(T.Arms[s]) { Place(T.Arms[s],Shoulder,FRotationMatrix::MakeFromX(Arm).ToQuat()); T.Arms[s]->SetRelativeScale3D(FVector(Long,1.,1.)); }
            Place(T.Palms[s],T.BliepHands[s],Body);
        }
    }

    // ---- The football table: the ball runs from goal to goal, and every rod turns when it comes by.
    if(T.Kick>0. || Dt==0.) {
        T.Kick=FMath::Max(0.,T.Kick-Dt);
        const double K=2.4-T.Kick;
        static const double Stops[]={2.73,3.12,2.25,2.95,1.93};                     // where it is hit
        const double Leg=.55; const int Now5=FMath::Min(3,int(K/Leg)); const double F=FMath::Clamp(K/Leg-Now5,0.,1.);
        const double X=FMath::Lerp(Stops[Now5],Stops[Now5+1],F), Y=14.4+.17*FMath::Sin(K*5.3)*(K<2.1?1.:0.);
        if(T.Football) { T.Football->SetVisibility(!(K>2.2 && K<2.39)); Place(T.Football,T.Kick>0.?FVector(X,Y,.746):FVector(2.73,14.48,.746),FQuat(FVector(0.,1.,0.),X*40.)); }
        if(T.Kick>0. && Now5!=T.KickWas) { T.KickWas=Now5; Sounds.Play(ESound::ball_kick,.22,0.,2.2+.2*Now5); }
        if(K>2.18 && K-Dt<=2.18) { Sounds.Play(ESound::ding,.5,0.,1.4); Sounds.Play(ESound::kids_yay,.5); Cast2.Cheer=1.8; }
        for(int i=0;i<T.Rods.Num();i++) {
            const double At=2.6-.61+i*.174286, Near=T.Kick>0.?FMath::Exp(-FMath::Square((X-At)/.13)):0.;
            const double Spin=T.Kick>0.?Near*1.35*FMath::Sin(K*17.+i)+.18*FMath::Sin(K*7.+i*2.):.12*((i%3)-1);
            Place(T.Rods[i],FVector(At,14.4+(T.Kick>0.?.05*FMath::Sin(K*4.+i*1.3):.03*((i*2)%3-1)),.88),FQuat(FVector(0.,1.,0.),Spin));
        }
    }

    // ---- The drums: two sticks that play along with the sound, and cymbals that swing.
    if((Zaal && T.Drum<9.) || Dt==0.) {
        const double Was=T.Drum; T.Drum+=Dt;
        const FTransform Kit(FQuat(FVector::UpVector,UE_DOUBLE_PI+.5),FVector(11.2,11.4,0.));
        const bool Plays=T.Drum<1.9;
        static const FVector Skins[]={{.24,-.2,.86},{.24,.2,.87},{-.3,.48,.62},{-.2,-.45,.62},{.15,-.62,.99},{.15,.62,1.09}};
        for(int s=0;s<2;s++) if(T.Sticks[s]) {
            T.Sticks[s]->SetVisibility(true);
            const double Beat=T.Drum*(6.2+s*.0)+s*.5; const int Which=(FMath::FloorToInt(Beat)*(s?5:3)+s)%6; const double Hit=FMath::Abs(FMath::Sin(Beat*UE_DOUBLE_PI));
            if(Plays) {
                const FVector Tip=Skins[Which]+FVector(0.,0.,.012+.16*Hit), Grip=FVector(-.28,s?.16:-.16,1.02+.05*Hit);
                Place(T.Sticks[s],Kit.TransformPosition(Tip-(Tip-Grip).GetSafeNormal()*.345),Kit.GetRotation()*FRotationMatrix::MakeFromX(Tip-Grip).ToQuat());
                const double Last=Was*6.2+s*.5; if(FMath::FloorToInt(Beat)!=FMath::FloorToInt(Last) && Which>=4) T.Clang[Which-4]=1.;
            } else Place(T.Sticks[s],Kit.TransformPosition(FVector(-.12,-.47+s*.05,.605)),Kit.GetRotation()*FQuat(FVector::UpVector,.1*s));
        }
        if(Was<1.75 && T.Drum>=1.75) { T.Clang[0]=T.Clang[1]=1.2; Sounds.Play(ESound::metal_clank,.18,.2,1.9); }
        for(int i=0;i<2;i++) {
            T.Clang[i]*=FMath::Exp(-Dt*1.1);
            Place(T.Cymbals[i],Kit.TransformPosition(FVector(.15,i?.62:-.62,i?1.05:.95)),Kit.GetRotation()*FQuat(FVector(0.,1.,0.),.30*T.Clang[i]*FMath::Sin(T.Drum*17.+i))*FQuat(FVector(1.,0.,0.),.22*T.Clang[i]*FMath::Cos(T.Drum*14.+i*2.)));
        }
        if(T.Drum>7.) T.Drum=9.;
    }

    // ---- The fridge: both doors open, light falls into the kitchen, something good jumps out, and it closes again.
    const double AjarWas=T.Ajar;
    T.Fridge=FMath::Max(0.,T.Fridge-Dt);
    T.Ajar=Dt==0.?0.:FMath::FInterpTo(T.Ajar,T.Fridge>.35?1.:0.,Dt,T.Fridge>.35?5.5:4.2);
    if(FMath::Abs(T.Ajar-AjarWas)>1.e-5 || Dt==0.) {
        const double Open=112.*T.Ajar*(1.+.05*FMath::Sin(T.Ajar*9.));
        if(T.Cold[0]) T.Cold[0]->SetRelativeRotation(FRotator(0.,-Open,0.));
        if(T.Cold[1]) T.Cold[1]->SetRelativeRotation(FRotator(0.,Open,0.));
        T.ColdLight->SetVisibility(T.Ajar>.02); T.ColdLight->SetIntensity(float(11.*T.Ajar));
        if(AjarWas>.06 && T.Ajar<=.06) Sounds.Play(Klank(TEXT("koelkast"),ESound::door_slide),.3,0.,.8);
        if(AjarWas<.8 && T.Ajar>=.8) {
            const FVector From=T.Base+FVector(-1.75,-14.,1.5);
            static const FLinearColor Treats[]={{1.f,.18f,.12f,1.f},{1.f,.72f,.1f,1.f},{.35f,.85f,.2f,1.f},{1.f,.45f,.75f,1.f}};
            Sounds.Play(ESound::pop,.6,0.,1.2); Sounds.Play(Klank(TEXT("hap"),ESound::crunch_small),.35,0.,1.2);
            for(int i=0;i<26;i++) Effects.Emit(From,FVector(Effects.Random.FRandRange(.8f,2.6f),Effects.Random.FRandRange(-.8f,.8f),Effects.Random.FRandRange(.6f,2.6f)),i%3?Treats[(T.Snack+i%2)%4]:FLinearColor(.9f,.97f,1.f,.6f),i%3?EIslandMask::Core:EIslandMask::Smoke,1.2,i%3?.045:.10,i%3?0.:.25,i%3?6.:-.1);
        }
    }
}
