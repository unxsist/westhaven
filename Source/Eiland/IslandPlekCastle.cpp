// The castle in the bay while he plays: the drawbridge that comes down for him, the flag he hoists, the throne and the crown, the
// wishing well, and the dragon on the roof that opens an eye, looks after him and blows rings of smoke he can walk through.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandCastle.inl"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

void AIslandPilot::AnimateCastle(double Dt)
{
    using namespace castle_;
    auto& S=Plek;
    S.Crowned=FMath::Max(0.,S.Crowned-Dt);
    if(!S.Leaf) return;
    const Pose& P=Game.Player();
    const FVector Base(CastleX,CastleY,CastleZ), Me=FVector(P.x,P.y,P.z)-Base, Eye=Camera->GetComponentLocation()*.01-Base;
    const double T=Game.time, Off=Me.Size2D(), Seen=FMath::Min(Off,Eye.Size2D());
    if(Seen>1500.) return;
    const bool bWalks=Game.active==Foot;
    const auto Near=[&](const FVector& At,double Reach) { return FMath::Clamp(1.15-FVector::Dist(At,Eye)/Reach,0.,1.); };
    const auto Extra=[&](ESound Own,ESound Else,double Gain,double Rate) { if(Sounds.Has(Own)) Sounds.Play(Own,Gain); else if(Else!=ESound::Count) Sounds.Play(Else,Gain,0.,Rate); };
    auto& Dice=Effects.Random;
    const auto Sparks=[&](const FVector& At,int Count,FLinearColor Tint,double Wide,double Up,double Size,double Life) {
        for(int i=0;i<Count;i++) Effects.Emit(Base+At+FVector(Dice.FRandRange(-Wide,Wide),Dice.FRandRange(-Wide,Wide),Dice.FRandRange(-.2,.4)),FVector(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f),Up*Dice.FRandRange(.5f,1.2f)),
            Tint,EIslandMask::Core,Life,Size,.1,2.2,Dice.FRandRange(-4.f,4.f));
    };

    // ---- The drawbridge lies down for him while he is still on the lane, and goes up again when he is far away.
    {
        const FVector Gate(0.,-40.,2.);
        const double Wants=FVector::Dist(Me,Gate)<(S.Down>.5?190.:135.)+FMath::Min(60.,FMath::Abs(P.speed)*2.)?1.:0.;
        // Close by with the bridge still up: he did not come along the lane, he jumped here from the map. Then it lies there already, or he would drive into the grating.
        if(Wants>.5 && S.Down<=0. && FVector::Dist(Me,Gate)<75.) S.Down=1.;
        const double Was=S.Down;
        S.Down=Wants>S.Down?FMath::Min(1.,S.Down+Dt/4.2):Wants<S.Down?FMath::Max(0.,S.Down-Dt/5.):S.Down;      // lying is lying: without the last case it sank and landed again every other frame, with its fanfare each time
        const double Loud=Near(Gate,170.);
        if(S.Down!=Was) {
            S.Rattle-=Dt;
            if(S.Rattle<=0.) { S.Rattle=.24; Sounds.Play(ESound::metal_clank,.20*Loud,0.,Dice.FRandRange(.55f,.75f)); }
            if(S.Down>=1.) {
                Sounds.Play(ESound::landing_thud,.7*Loud,0.,.7); Sounds.Play(ESound::fanfare_hero,.45*Loud);
                for(int i=0;i<10;i++) Effects.Emit(Base+FVector(Dice.FRandRange(-3.2f,3.2f),-45.1+Dice.FRandRange(-.4f,.4f),.1),FVector(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.6f,.2f),.35),{.78f,.72f,.62f,float(.05+.17*Game.weather.Daylight())},EIslandMask::Smoke,1.1,.25,.5,-.1);
            }
        }
        if(S.Down!=S.DownWas || Dt<=0.) {
            S.DownWas=S.Down;
            // It lets go slowly, falls faster, and bounces a hand's breadth when it lies.
            const double E=FMath::SmoothStep(0.,1.,S.Down), Turn=(1.-E)*PI*.5*.985;
            S.Leaf->SetRelativeRotation(FQuat(FVector::ForwardVector,-Turn));
            if(S.Grate) S.Grate->SetRelativeLocation((Base+FVector(0.,-34.,5.3*FMath::SmoothStep(.25,1.,S.Down)))*100.);
            for(int i=0;i<2;i++) if(S.Chain[i]) {
                const double X=i?3.:-3., Long=8.3;
                const FVector From(X,-36.75,9.05), To(X,-36.5-Long*FMath::Cos(Turn)+.12*FMath::Sin(Turn),Long*FMath::Sin(Turn)+.12*FMath::Cos(Turn));
                const FVector Way=To-From; const double Size=Way.Size();
                S.Chain[i]->SetVisibility(Size>1.4);
                S.Chain[i]->SetRelativeLocationAndRotation((Base+From)*100.,Way.Rotation());
                S.Chain[i]->SetRelativeScale3D(FVector(Size/10.,1.,1.));
            }
        }
    }

    // ---- What he does at the castle.
    if(Game.used>=0 && Game.used<int(Game.spots.size())) {
        const char* Id=Game.spots[Game.used].id;
        if(!FCStringAnsi::Strcmp(Id,"kasteelvlag") && (S.HoistAge<0. || S.HoistAge>5.)) { S.HoistAge=0.; Sounds.Play(ESound::whoosh,.4,0.,.8); }
        else if(!FCStringAnsi::Strcmp(Id,"kasteelput")) {
            Sounds.Play(ESound::coin_get,.45); Sounds.Play(ESound::splash_small,.6,0.,1.3); Sounds.Play(ESound::magic_sparkle,.6);
            Sparks({-14.,-10.,1.2},40,{1.f,.80f,.25f,1.f},.8,4.4,.06,1.9);
            Lore.Confetti=FMath::Max(Lore.Confetti,.5);
        } else if(!FCStringAnsi::Strcmp(Id,"draak")) { S.Pet=5.; S.NextRing=1.3; Extra(ESound::dragon_purr,ESound::Count,.8,1.); Sounds.Play(ESound::chime_star,.4); }
    }
    // The flag: down in a second, up again in three, and then fireworks over the towers.
    if(S.Flag) {
        if(S.HoistAge>=0.) {
            const double Was=S.HoistAge; S.HoistAge+=Dt;
            const auto Past=[&](double At) { return Was<At && S.HoistAge>=At; };
            const double Goal=S.HoistAge<.6?0.:FMath::SmoothStep(.6,3.4,S.HoistAge);
            S.Hoist=S.HoistAge<.6?FMath::Max(0.,S.Hoist-Dt*2.2):FMath::Max(S.Hoist<.02?0.:S.Hoist*(1.-S.HoistAge/3.4),Goal);
            if(S.HoistAge>.6 && S.HoistAge<3.4) { S.Rattle-=Dt; if(S.Rattle<=0.) { S.Rattle=.17; Sounds.Play(ESound::metal_clank,.10,0.,1.7+.5*S.Hoist); } }
            if(Past(3.4)) {
                S.Hoist=1.;
                Sounds.Play(ESound::fanfare_hero,.7); Sounds.Play(ESound::kids_yay,.4); Lore.Confetti=FMath::Max(Lore.Confetti,1.8); Lore.Cheered++;
                S.Pet=FMath::Max(S.Pet,.01); S.NextRing=FMath::Min(S.NextRing,.4);
                for(int i=0;i<6;i++) Heavens.Shells.Add({Base+FVector(-34.+i*13.6,i%2?38.:30.,8.),Game.time+.3+i*.42,64.+i%3*10.,uint32(1+Dice.RandRange(1,1<<28))});
                Heavens.Launched+=6;
            }
        }
        S.Flag->SetRelativeLocation((Base+FVector(TowerX,TowerY,TowerTop+4.2+6.0*S.Hoist))*100.);
    }
    // The throne: once he sits, the crown is on his head and everybody in the hall cheers.
    if(Game.throne>.7 && S.ThroneWas<=.7) {
        S.Crowned=150.;
        Sounds.Play(ESound::fanfare_hero,.6); Sounds.Play(ESound::magic_sparkle,.5); Sounds.Play(ESound::crowd_cheer,.35); Sounds.Play(ESound::kids_yay,.35);
        Lore.Confetti=FMath::Max(Lore.Confetti,2.6);
        Sparks({0.,22.,2.9},30,{1.f,.82f,.30f,1.f},.5,1.4,.05,1.6);
        InviteTown();
    }
    if(S.Crowned>0. && (Off>120. || !bWalks)) S.Crowned=FMath::Min(S.Crowned,1.);
    S.ThroneWas=Game.throne;

    // ---- The dragon.
    if(!S.Dragon || !S.Head || Seen>420.) return;
    const FVector Neck(DragonX-4.75,DragonY+1.15,Roof+.78);
    const FVector Chest=Me+FVector(0.,0.,1.);
    const double Away=FVector::Dist(Chest,Neck+FVector(-.8,.2,.4));
    const bool bUp=Me.Z>Roof-3.;
    S.Pet=FMath::Max(0.,S.Pet-Dt);
    S.Breath+=Dt*(S.Awake>.5?1.15:.8);
    const double In=.5+.5*FMath::Sin(S.Breath*2.);
    S.Dragon->SetRelativeScale3D(FVector(1.+.004*In,1.+.004*In,1.+.026*In));
    // First one eye, then the other; and what flies past is worth one eye as well.
    const bool bOne=(bUp && Away<13.) || (!bWalks && bUp && Away<60.), bBoth=bUp && Away<7.5;
    S.Awake+=((bBoth || S.Pet>0.?1.:bOne?.45:0.)-S.Awake)*(1.-FMath::Exp(-Dt*2.2));
    const FRotator Rest(-9.,165.,0.);
    FRotator Way=(Chest-(Neck+FVector(0.,0.,.5))).Rotation();
    const double Yaw=FMath::Clamp(FRotator::NormalizeAxis(Way.Yaw-Rest.Yaw),-46.,46.), Pitch=FMath::Clamp(Way.Pitch,-14.,26.);
    const bool bLooks=S.Awake>.3;
    const double Ease=1.-FMath::Exp(-Dt*(bBoth?2.6:1.6));
    S.TurnHead+=((S.Awake>.62?Yaw*.85:0.)-S.TurnHead)*Ease;
    S.NodHead+=((S.Awake>.62?Pitch*.6+7.:0.)-S.NodHead)*Ease;
    const double Nuzzle=S.Pet>0.?5.*FMath::Sin(T*5.)*FMath::Min(1.,S.Pet):0.;
    const FRotator Face(Rest.Pitch*(1.-S.Awake)+S.NodHead+.8*In,Rest.Yaw+S.TurnHead,Nuzzle);
    const FVector HeadAt=Neck+FVector(0.,0.,-.30*(1.-S.Awake)+.12*S.Awake+.03*In);
    S.Head->SetRelativeLocationAndRotation((Base+HeadAt)*100.,Face);
    {
        // His eyes follow by themselves, a little ahead of the head.
        const FVector Local=Face.UnrotateVector(Chest-HeadAt);
        for(int i=0;i<2;i++) {
            const double Side=i?-1.:1.;
            const FRotator To=(Local-FVector(.92,Side*.40,.50)).Rotation();
            const double LookYaw=bLooks?FMath::Clamp(FRotator::NormalizeAxis(To.Yaw-Side*28.),-24.,24.):0., LookPitch=bLooks?FMath::Clamp(double(To.Pitch),-18.,18.):0.;
            if(!i) { S.LookSide+=(LookYaw-S.LookSide)*(1.-FMath::Exp(-Dt*7.)); S.LookUp+=(LookPitch-S.LookUp)*(1.-FMath::Exp(-Dt*7.)); }
            const double Turned=i?S.LookSide+(LookYaw-S.LookSide)*.9:S.LookSide;
            // The eye on his side opens first. While he is stroked they close with pleasure.
            const bool bHis=(Yaw>0.)==(i==0);
            const double Blink=FMath::Fmod(T+.4,4.3)<.16?0.:1.;
            const double Want=(S.Pet>.8 && S.Pet<4.6)?.30:bBoth || S.Pet>0.?1.:bOne && bHis?.92:0.;
            S.Open[i]+=(Want*Blink-S.Open[i])*(1.-FMath::Exp(-Dt*(Blink<1.?30.:5.)));
            if(S.Eye[i]) S.Eye[i]->SetRelativeRotation(FRotator(S.LookUp,Side*28.+Turned,0.));
            if(S.Lid[i]) S.Lid[i]->SetRelativeRotation(FRotator(112.*S.Open[i],Side*28.,0.));
        }
    }
    // ---- Smoke: a sigh from his nose while he sleeps, and rings when he is awake.
    const FVector Nose=HeadAt+Face.RotateVector(FVector(2.12,0.,.30)), Out=Face.Vector();
    S.NextPuff-=Dt;
    if(S.NextPuff<=0. && Seen<160.) {
        S.NextPuff=2.*PI/(2.*.8);
        for(double Side:{-1.,1.}) for(int i=0;i<3;i++) Effects.Emit(Base+Nose+Face.RotateVector(FVector(-.1,Side*.19,0.)),Out*(.5+.25*i)+FVector(0.,0.,.35+.1*i),{.93f,.94f,.97f,.42f},EIslandMask::Smoke,2.4,.10,.26,-.05);
        if(S.Awake<.3 && Away<34.) Extra(ESound::dragon_snore,ESound::Count,.6*FMath::Clamp(1.2-Away/30.,0.,1.),1.);
    }
    S.NextRing-=Dt;
    if((bBoth || S.Pet>0.) && S.Awake>.7 && S.NextRing<=0.) {
        const bool bBig=S.Pet>0.;
        auto& R=S.Rings[S.RingNext]; S.RingNext=(S.RingNext+1)%4;
        // Big enough to walk through, and towards him; the ones for being stroked go up over the towers.
        R={}; R.Age=0.; R.Life=bBig?6.5:5.2; R.Size=bBig?4.2:3.3; R.At=Nose; R.Way=bBig?(Out+FVector(0.,0.,1.1)).GetSafeNormal():(Chest+FVector(0.,0.,.15)-Nose).GetSafeNormal();
        S.NextRing=bBig?1.15:4.6;
        Extra(ESound::dragon_puff,ESound::whoosh,.55*FMath::Clamp(1.3-Away/22.,.1,1.),.62);
    }
    for(int i=0;i<4;i++) if(auto* Ring=S.Ring[i]) {
        auto& R=S.Rings[i];
        if(R.Age>=R.Life) { if(Ring->IsVisible()) Ring->SetVisibility(false); continue; }
        R.Age+=Dt;
        const double K=R.Age/R.Life;
        R.At+=R.Way*(Dt*3.4*FMath::Exp(-R.Age*.55))+FVector(0.,0.,Dt*.10);
        const double Wide=FMath::Lerp(.35,R.Size,1.-FMath::Exp(-R.Age*1.5));
        if(!Ring->IsVisible()) Ring->SetVisibility(true);
        Ring->SetRelativeLocationAndRotation((Base+R.At)*100.,FRotator(R.Way.Rotation().Pitch,R.Way.Rotation().Yaw,R.Age*24.));
        Ring->SetRelativeScale3D(FVector(FMath::Sqrt(Wide)*1.25,Wide*(1.+.05*FMath::Sin(R.Age*3.)),Wide*(1.-.05*FMath::Sin(R.Age*3.))));
        if(S.Smoke[i]) S.Smoke[i]->SetScalarParameterValue(TEXT("Fade"),float(FMath::Min(1.,R.Age*5.)*(1.-FMath::SmoothStep(.45,1.,K))));
        const FVector D=Chest-R.At; const double Along=FVector::DotProduct(D,R.Way);
        if(!R.bThrough && FMath::Abs(Along)<.45 && (D-R.Way*Along).Size()<Wide*.55 && K<.85) {
            R.bThrough=true; S.Through++;
            Sounds.Play(ESound::magic_sparkle,.6,0.,1.1); Sounds.Play(ESound::pop,.5,0.,.9+.1*(S.Through%4));
            Sparks(Me+FVector(0.,0.,.9),26,{.75f,.92f,1.f,1.f},.7,2.2,.05,1.3);
        }
    }
}
