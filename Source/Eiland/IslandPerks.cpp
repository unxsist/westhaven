// Fun with the rides. Doors open when he gets in or out, every ride has a horn of its own, cars hoot back with their lamps,
// a fast car spits fire when it changes gear, the ice cream van plays its tune, a motorbike leans, a plane drops water.
#include "IslandGame.h"
#include "IslandFittings.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace perks
{
bool Is(const Model& M,const char* Id) { return !FCStringAnsi::Strcmp(M.id,Id); }

// The tune of the ice cream van, our own: half tones above the lowest note and lengths in beats. A dash is a rest.
struct FTone { int Step; double Beats; };
constexpr FTone Tune[]={{12,.5},{16,.5},{19,1.},{16,.5},{19,.5},{24,1.},{21,.5},{17,.5},{21,1.},{19,2.},
                        {14,.5},{17,.5},{21,1.},{17,.5},{14,.5},{19,1.},{16,.5},{12,.5},{14,.5},{11,.5},{12,2.},
                        {24,.5},{23,.5},{24,1.},{19,1.},{24,2.}};
constexpr double Beat=.36;
double Length() { double L=0.; for(const FTone& T:Tune) L+=T.Beats; return L*Beat; }
}

// Whatever stands near and has a horn answers, one after the other, with its lamps.
void AIslandPilot::Answer(int Count)
{
    auto& K=Perks;
    if(K.Winks.Num()) return;
    const Pose& P=Game.Player();
    struct FNear { double Range; USceneComponent* Who; double Long,Wide; bool Heavy; };
    TArray<FNear> Near;
    const auto Take=[&](USceneComponent* Who,double Long,double Wide,double Reach) {
        if(!Who || !Who->IsVisible()) return;
        const FVector At=Who->GetComponentLocation()*.01;
        const double Range=FVector::Dist(At,FVector(P.x,P.y,P.z));
        if(Range>2. && Range<Reach) Near.Add({Range,Who,Long,Wide,Long>6.5});
    };
    for(auto& Car:Cars) Take(Car.Root,4.5,1.8,42.);
    for(int Slot=1;Slot<VehicleCount;Slot++) if(Slot!=Game.active && Slot!=Foot && Rides[Slot] && Game.present[Slot] && Game.Ride(Vehicle(Slot)).kind==Kind::Car)
        Take(Rides[Slot],Game.Ride(Vehicle(Slot)).length,Game.Ride(Vehicle(Slot)).width,48.);
    Near.Sort([](const FNear& A,const FNear& B) { return A.Range<B.Range; });
    const FVector Right=Camera->GetRightVector(),Eye=Camera->GetComponentLocation()*.01;
    for(int k=0;k<Near.Num() && k<Count;k++) {
        const FNear& N=Near[k];
        const double In=.55+.27*k;
        const FVector Way=(N.Who->GetComponentLocation()*.01-Eye).GetSafeNormal();
        const double Pan=FMath::Clamp(FVector::DotProduct(Way,Right),-1.,1.)*.8,Loud=.24/(1.+N.Range*.03);
        const double Pitch=.86+.13*((k*2+int(N.Range))%4);
        K.Winks.Add({N.Who,In,N.Long,N.Wide});
        K.Notes.Add({In,N.Heavy?ESound::horn_truck:ESound::horn_car,Loud,Pan,Pitch});
        K.Notes.Add({In+.2,N.Heavy?ESound::horn_truck:ESound::horn_car,Loud*.9,Pan,Pitch});
    }
}

bool AIslandPilot::HornOf(const Model& Type)
{
    using S=ESound;
    auto& K=Perks;
    const auto Is=[&](const char* Id) { return perks::Is(Type,Id); };
    const auto Later=[&](double In,S Which,double Gain,double Rate) { K.Notes.Add({In,Which,Gain,0.,Rate}); };
    if(Type.kind==Kind::Car) Answer(5);
    if(WagenHorn(Type)) return true;
    if(Is("IJscowagen")) {
        // The tune starts, or it is still playing and stops.
        if(K.Tune<perks::Length()) { K.Tune=99.; K.Notes.Reset(); return true; }
        K.Tune=0.;
        double At=0.;
        for(const auto& T:perks::Tune) {
            const double Rate=FMath::Pow(2.,(T.Step-9)/12.);           // the note itself is a c; between .4 and 2.5 of it is what we can play
            Later(At,S::piano_note,.34,Rate); Later(At+.012,S::piano_note,.13,Rate*.5);
            Later(At,S::ding,.03,1.3);
            At+=T.Beats*perks::Beat;
        }
        return true;
    }
    if(Is("HotRod")) { Later(0.,S::horn_truck,.24,1.55); Later(.22,S::horn_truck,.28,.78); return true; }                       // a-hoo-ga
    if(Is("Borismaster")) { Later(0.,S::ding,.34,.62); Later(.26,S::ding,.34,.62); Later(.55,S::horn_truck,.2,1.1); return true; }  // ding ding
    if(Is("Schoolbus") || Is("Bus")) { Later(0.,S::horn_truck,.26,1.12); Later(.34,S::horn_truck,.22,1.12); Later(.5,S::horn_truck,.26,1.12); return true; }
    if(Is("Scania") || Is("Vuilniswagen")) { Later(0.,S::horn_truck,.32,.74); Later(.05,S::horn_truck,.26,.93); return true; }
    if(Is("Kever")) { Later(0.,S::horn_small,.32,1.35); Later(.24,S::horn_small,.32,1.35); return true; }
    if(Is("Mini")) { Later(0.,S::horn_small,.3,1.5); Later(.16,S::horn_small,.3,1.5); Later(.32,S::horn_small,.3,1.9); return true; }
    if(Is("MonsterTruck")) { Later(0.,S::horn_truck,.36,.6); Later(.45,S::boing,.28,.7); return true; }
    if(Is("Tractor")) { Later(0.,S::horn_small,.3,.8); Later(.7,S::cow_moo,.34,1.); return true; }                              // and a cow says something back
    if(Is("Kart") || Is("Quad") || Is("Crossmotor")) { Later(0.,S::horn_small,.28,1.7); Later(.13,S::horn_small,.28,1.7); return true; }
    if(Is("Vliegauto")) { Later(0.,S::chime_star,.24,1.5); Later(.14,S::magic_sparkle,.2,1.3); return true; }
    if(Is("Taxi")) { Later(0.,S::horn_car,.28,1.15); Later(.3,S::horn_car,.28,1.15); return true; }
    if(Is("Dinojeep")) { if(Sounds.Has(S::dino_bellow)) Later(0.,S::dino_bellow,.42,1.35); else Later(0.,S::horn_truck,.34,.62); Later(.62,S::horn_small,.24,1.2); return true; }   // it calls like one of them, and they call back
    if(Is("Duikboot")) {
        // Ping... and the sea answers.
        if(Sounds.Has(S::sonar_ping)) { Later(0.,S::sonar_ping,.5,1.); return true; }
        for(int k=0;k<3;k++) Later(.55*k,S::chime_star,.26/(1.+1.6*k),.62);
        Later(.05,S::ding,.08,1.7);
        return true;
    }
    if(Is("Yacht") || Is("SeaRay")) { Later(0.,S::horn_boat,.32,1.25); return true; }
    return false;
}

// The parts of a ride that carry him or that he holds: before he is put on it, so that he and his ride are of the same picture.
void AIslandPilot::PoseRides(double Dt)
{
    if(Dt<=0.) return;
    for(int Slot=Garage;Slot<VehicleCount;Slot++) {
        FRig* R=RigOf(Slot);
        if(!R || !R->Root) continue;
        const bool Active=Game.active==Slot;
        const Pose& V=Game.fleet[Slot];
        // ---- A motorbike leans into the bend, and its fork goes round.
        if(R->Fork) {
            const double Rate=Wrap(V.yaw-R->Heading)/Dt; R->Heading=V.yaw;
            const double Want=Active && !Game.airborne && FMath::Abs(Rate)<6.?FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(V.speed*Rate/9.8))*.9,-46.,46.):0.;
            R->Lean+=(Want-R->Lean)*(1.-FMath::Exp(-Dt*7.));
            // Standing without him it leans on its stand.
            const double Rests=Active?0.:-9.;
            R->Sunk+=(Rests-R->Sunk)*(1.-FMath::Exp(-Dt*6.));
            R->Root->SetRelativeRotation(FRotator(0.,0.,R->Lean+R->Sunk));
            const double Tilt=FMath::DegreesToRadians(26.);
            R->Fork->SetRelativeRotation(FQuat(FVector(-FMath::Sin(Tilt),0.,FMath::Cos(Tilt)),FMath::DegreesToRadians(R->Wheel.Steer)));
        }
        // ---- On the water a seaplane lies in it up to the middle of its floats.
        if(Game.Floats(Vehicle(Slot))) {
            const bool Wet=V.z<.7 && Surface(V.x,V.y)<.1 && !(Active && Game.airborne);
            R->Sunk+=((Wet?1.:0.)-R->Sunk)*(1.-FMath::Exp(-Dt*3.));
            R->Body->SetRelativeLocation(R->Rest-FVector(0.,0.,(perks::Is(Game.Ride(Vehicle(Slot)),"Canadair")?88.:46.)*R->Sunk));
        }
        // ---- The steering wheel of the open jeep turns with the front wheels, about its own column.
        if(R->Helm) R->Helm->SetRelativeRotation(FQuat(FVector(-FMath::Sin(1.10),0.,FMath::Cos(1.10)),FMath::DegreesToRadians(R->Wheel.Steer*2.4)));
    }
}

void AIslandPilot::UpdatePerks(double Dt)
{
    using Mask=EIslandMask;
    auto& K=Perks;
    auto& Fx=Effects;
    if(Dt<=0.) { K.Was=Game.active; return; }
    const double T=Game.time;
    const auto& M=Game.motion;
    const Pose& P=Game.Player();
    const Model& Type=Game.Ride();
    const FVector Eye=Camera->GetComponentLocation()*.01,Right=Camera->GetRightVector(),Up=Camera->GetUpVector();
    const auto Sample=[&](double A,double B){ return A+(B-A)*Fx.Random.FRand(); };
    const auto Glow=[&](const FVector& At,Mask Shape,double Size,FLinearColor Tint) {
        const FVector X=Right*Size,Y=Up*Size;
        Fx.Light.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Tint,Tint,Shape);
    };
    for(int i=K.Notes.Num()-1;i>=0;i--) {
        auto& N=K.Notes[i];
        N.In-=Dt;
        if(N.In>0.) continue;
        Sounds.Play(N.Which,N.Gain,N.Pan,N.Rate);
        K.Notes.RemoveAtSwap(i,1,EAllowShrinking::No);
    }
    // ---- The cars that answer: all four corners light up, twice.
    for(int i=K.Winks.Num()-1;i>=0;i--) {
        auto& W=K.Winks[i];
        W.In-=Dt;
        if(W.In<-.62 || !IsValid(W.Who)) { K.Winks.RemoveAtSwap(i,1,EAllowShrinking::No); continue; }
        if(W.In>0. || FMath::Frac(-W.In/.21)>.55) continue;
        const FTransform Frame=W.Who->GetComponentTransform();
        for(int k=0;k<4;k++) {
            const bool Front=k<2;
            const FVector At=Frame.TransformPosition(FVector((Front?.5:-.5)*W.Long,(k%2?.38:-.38)*W.Wide,.72)*100.)*.01;
            Glow(At,Mask::Halo,Front?.95:.62,Front?FLinearColor(1.f,.93f,.72f,.85f):FLinearColor(1.f,.42f,.03f,.8f));
            Glow(At,Mask::Core,.16,Front?FLinearColor(1.f,.98f,.9f,.9f):FLinearColor(1.f,.6f,.1f,.9f));
        }
    }

    // ---- Getting in and out: the door on his side opens, and falls shut behind him.
    if(K.Was!=Game.active) {
        for(const int Slot:{K.Was,int(Game.active)}) if(Slot>=Garage && Slot<VehicleCount) if(FRig* R=RigOf(Slot); R && R->Ajar[0]) {
            const Model& Each=Game.Ride(Vehicle(Slot));
            const Fitting* Fits=FittingOf(Each.body?Each.body:Each.id);
            R->DoorSide=Fits && Fits->seat[1]>.05?1:0;
            if(!R->Door[R->DoorSide]) R->DoorSide=1-R->DoorSide;
            R->DoorAge=0.;
            Sounds.Play(ESound::door_slide,.16,0.,1.9);
        }
        if(K.Was!=Game.active) { K.Tune=99.; K.Pour=0.; if(Game.active==Foot) K.Notes.RemoveAll([](const FPerks::FNote& N) { return N.Which==ESound::piano_note; }); }
        K.Was=Game.active;
    }
    for(int Slot=Garage;Slot<VehicleCount;Slot++) {
        FRig* R=RigOf(Slot);
        if(!R || !R->Root) continue;
        const bool Active=Game.active==Slot;
        const Pose& V=Game.fleet[Slot];
        const Model& Each=Game.Ride(Vehicle(Slot));
        if(R->Ajar[0] && (R->DoorAge<1.2 || R->bAjar)) {
            R->DoorAge+=Dt*(Active && FMath::Abs(V.speed)>7.?2.2:1.);
            const double A=R->DoorAge,Wide=A<.26?FMath::SmoothStep(0.,.26,A):1.-FMath::Square(FMath::Clamp((A-.52)/.40,0.,1.));
            const bool Open=A<.92;
            if(Open!=R->bAjar) {
                R->bAjar=Open;
                for(int k=0;k<2;k++) { if(R->Shut[k]) R->Shut[k]->SetHiddenInGame(Open); if(R->Ajar[k]) R->Ajar[k]->SetHiddenInGame(!Open); if(R->Door[k]) R->Door[k]->SetHiddenInGame(!Open,true); }
                if(!Open) Sounds.Play(ESound::metal_clank,.08,0.,.7);
            }
            const Fitting* Fits=FittingOf(Each.body?Each.body:Each.id);
            // Upward on the wildest ones, outward on all others.
            const bool Wing=Fits && (perks::Is(Each,"Aventador") || perks::Is(Each,"Sport") || perks::Is(Each,"SportGT"));
            for(int k=0;k<2;k++) if(R->Door[k] && Fits) {
                const double Side=(k?Fits->right[1]:Fits->left[1])<0.?1.:-1.,Turn=k==R->DoorSide?Wide:0.;
                R->Door[k]->SetRelativeRotation(Wing?FRotator(-58.*Turn,14.*Side*Turn,0.):FRotator(0.,64.*Side*Turn,0.));
            }
        }
        // ---- Rims that turn too fast to see.
        if(R->Smear[0]) {
            const double Fast=FMath::SmoothStep(9.,24.,FMath::Abs(V.speed));
            for(auto* Plate:R->Smear) if(Plate) {
                if(const bool Off=Fast<.03; Plate->bHiddenInGame!=Off) Plate->SetHiddenInGame(Off);
                if(Fast>=.03) Plate->SetCustomPrimitiveDataFloat(0,float(Fast));
            }
        }
        // ---- The haze of a propeller, once it runs.
        for(int k=0;k<2;k++) if(R->Haze[k]) if(const bool Off=R->Whirl<.55; R->Haze[k]->bHiddenInGame!=Off) R->Haze[k]->SetHiddenInGame(Off);
        // ---- On the water a seaplane lies in it up to the middle of its floats.
        if(Game.Floats(Vehicle(Slot))) {
            const bool Wet=V.z<.7 && Surface(V.x,V.y)<.1 && !(Active && Game.airborne);
            if(Active && Wet && FMath::Abs(V.speed)>4. && T>=Fx.NextSpray) {
                Fx.NextSpray=T+.03;
                const FVector Ahead(FMath::Cos(V.yaw),FMath::Sin(V.yaw),0.),Side(-Ahead.Y,Ahead.X,0.);
                const double Pace=FMath::Min(1.,FMath::Abs(V.speed)/26.);
                for(int k=0;k<4;k++) {
                    const double D=k%2?1.:-1.;
                    Fx.Emit(FVector(V.x,V.y,.25)+Side*D*(1.3+.4*Sample(0.,1.))-Ahead*Sample(-1.2,2.4),Side*D*Sample(1.,4.5)*Pace+FVector(0.,0.,Sample(1.2,4.2)*Pace)+Ahead*V.speed*.25,
                        FLinearColor(.86f,.95f,1.f,.62f),k<2?Mask::Foam:Mask::Spray,Sample(.35,.8),.24,1.3,9.,Sample(-1.,1.));
                }
            }
        }
        // ---- The cone on the ice cream van nods as it drives, and dances to its tune.
        if(R->Toy) {
            const bool Sings=Active && K.Tune<perks::Length();
            const double Swing=Sings?FMath::Sin(K.Tune/perks::Beat*PI):0.,Rock=Active?1.6*FMath::Min(1.,FMath::Abs(V.speed)/12.)*FMath::Sin(T*7.3):0.;
            R->Toy->SetRelativeRotation(FRotator(-4.*M.lean*(Active?1.:0.)+Rock,Sings?K.Tune*70.:0.,11.*Swing));
            R->Toy->SetRelativeScale3D(FVector(1.,1.,1.+(Sings?.07*FMath::Abs(FMath::Cos(K.Tune/perks::Beat*PI)):0.)));
            if(Sings && FMath::Frac(K.Tune/perks::Beat)<Dt/perks::Beat) {
                // Sprinkles fly out of it on every beat.
                static const FLinearColor Mix[]={{1.f,.30f,.33f,1.f},{1.f,.78f,.12f,1.f},{.25f,.62f,.95f,1.f},{.35f,.8f,.45f,1.f},{1.f,.55f,.75f,1.f}};
                const FVector Top=R->Toy->GetComponentLocation()*.01+FVector(0.,0.,1.9);
                for(int k=0;k<7;k++) Fx.Emit(Top,FVector(Sample(-2.2,2.2),Sample(-2.2,2.2),Sample(2.,5.))+FVector(FMath::Cos(V.yaw),FMath::Sin(V.yaw),0.)*V.speed*.8,Mix[k%5],Mask::Paper,Sample(1.,1.9),.07,.01,7.,Sample(3.,12.));
            }
        }
    }
    K.Tune+=Dt;

    // ---- A fast car spits fire when it changes gear, and pops when he lets go of the gas.
    K.Pops+=Dt;
    const bool Car=Game.Driving();
    const bool Wild=Car && (Type.drive.top>=52. || perks::Is(Type,"HotRod"));
    const bool Loud=perks::Is(Type,"HotRod");
    if(Wild && !Game.airborne) {
        const bool Shift=M.shift>.02 && K.NextPop<=T && M.revs>.55, Lift=K.Revs>.72 && M.throttle<.05 && K.NextPop<=T;
        if(Shift || Lift) { K.Pops=0.; K.NextPop=T+(Lift?.9:.45); const ESound Bang=Sounds.Or(ESound::plof,ESound::pop); const double Loud2=Bang==ESound::plof?.5:.2, Deep=Bang==ESound::plof?.8:.5; Sounds.Play(Bang,Loud2,0.,Deep+Sample(0.,.12)); if(Lift) K.Notes.Add({.13,Bang,.8*Loud2,0.,Deep+.12}); }
    }
    K.Revs=Car && M.throttle>.3?M.revs:K.Revs*FMath::Exp(-Dt*3.);
    const double Flame=FMath::Max(K.Pops<.10?1.:K.Pops>.13 && K.Pops<.19?.7:0.,Loud?.55*M.throttle*FMath::Max(0.,M.revs-.35)+Game.boost:0.);
    if(Wild && Flame>.08) if(const Fitting* Fits=FittingOf(Type.body?Type.body:Type.id); Fits && Fits->pipes>0) {
        const FTransform Frame=Rides[Game.active]->GetComponentTransform();
        for(int k=0;k<Fits->pipes;k++) {
            const FVector Pipe=Frame.TransformPosition(FVector(Fits->pipe[k][0],Fits->pipe[k][1],Fits->pipe[k][2])*100.)*.01;
            // A hot rod blows sideways out of its engine, everything else to the back.
            const FVector Way=Frame.TransformVectorNoScale(Loud?FVector(-.55,Fits->pipe[k][1]>0.?.7:-.7,.35):FVector(-1.,0.,.06)).GetSafeNormal();
            const FVector End=Pipe+Way*Flame*Sample(.45,.8),Wide=FVector::CrossProduct(Way,Pipe-Eye).GetSafeNormal()*(.07+.05*Flame);
            Fx.Light.Quad(Pipe-Wide*1.7,Pipe+Wide*1.7,End+Way*.5*Flame+Wide*1.7,End+Way*.5*Flame-Wide*1.7,FLinearColor(1.f,.62f,.18f,.95f),FLinearColor(1.f,.16f,.02f,.7f),Mask::Jet);
            Glow(Pipe,Mask::Halo,.34*Flame+.08,FLinearColor(1.f,.45f,.1f,.55f));
            Glow(Pipe,Mask::Core,.10*Flame,FLinearColor(1.f,.9f,.6f,.9f));
            if(K.Pops<Dt*1.5) Fx.Emit(Pipe,Way*Sample(.6,1.6)+FVector(0.,0.,.5),FLinearColor(.5f,.5f,.52f,.30f),Mask::Smoke,Sample(.5,.9),.10,.75,-.3,Sample(-1.,1.));
        }
    }

    // ---- Full gas from standing still: the driven wheels spin up, and smoke rolls out from under them. Only to look at and
    // to hear, it drives off as it always did.
    const double Pace=FMath::Abs(P.speed);
    const bool Spins=Car && !Game.airborne && !Type.shifts && Type.length>2.4 && Type.length<6.6 && Type.drive.top>=40. && M.throttle>.75 && P.speed>-.5 && Pace<10.5;
    K.Burn=Spins?FMath::Min(1.,K.Burn+Dt*7.):K.Burn*FMath::Exp(-Dt*6.);
    if(K.Burn>.05) {
        if(FRig* R=RigOf(Game.active)) for(int j=2;j<6;j++) R->Wheel.Rolled[j]-=46.*K.Burn*FMath::Max(0.,1.-Pace/16.)*Dt;
        if(Spins && T>=K.NextBurn) {
            K.NextBurn=T+.03;
            const Undercart& Under=UndercartOf(Type);
            const FTransform Frame=Rides[Game.active]->GetComponentTransform();
            const bool Firm=!Game.paved || Game.paved(P.x,P.y,P.z);
            const FVector Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.),Side(-Ahead.Y,Ahead.X,0.);
            for(int j=2;j<FMath::Min(4,Under.wheels);j++) {
                const FVector From=Frame.TransformPosition(FVector(Under.a[j]-Sample(.15,.5),Under.b[j],.14)*100.)*.01;
                Fx.Emit(From,Ahead*(P.speed*.3-Sample(.8,4.))+Side*((j%2?1.:-1.)*Sample(-.2,1.9))+FVector(0.,0.,Sample(.35,1.7)),
                    Firm?FLinearColor(.80f,.82f,.86f,.42f):FLinearColor(.36f,.30f,.20f,.46f),Mask::Smoke,Sample(.7,1.4),Sample(.22,.38),1.25,.15,Sample(-1.,1.));
            }
        }
    }

    // ---- The submarine blows its tanks when it goes down or comes up, and its propellers leave strings of bubbles.
    if(Game.Dives(Game.active)) {
        const FTransform Frame=Rides[Game.active]->GetComponentTransform();
        const auto Bubble=[&](const FVector& At,const FVector& Go,double Size,double Life) {
            const FVector From=Frame.TransformPosition(At*100.)*.01;
            if(From.Z<-.15) Fx.Emit(From,Go,FLinearColor(.82f,.97f,1.f,.62f),Mask::Drop,Life,Size,.012,-1.5);
        };
        const FVector Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        const bool Down=Game.Submerged();
        if(Down!=K.bDown) {
            K.bDown=Down; K.Blow=1.6;
            Sounds.Play(ESound::bubbles,.6,0.,.7);
            Sounds.Play(Down?ESound::dive_in:ESound::surface_up,.5,0.,.8);
        }
        K.Blow=FMath::Max(0.,K.Blow-Dt);
        K.Fizz+=Dt*((Down?6.+3.2*FMath::Abs(P.speed):0.)+K.Blow*70.);
        for(;K.Fizz>1.;K.Fizz-=1.) {
            const double D=Fx.Random.FRand()<.5?-1.:1.;
            if(K.Blow>0. && Fx.Random.FRand()<.75) Bubble({Sample(-1.9,.7),D*Sample(.9,1.25),Sample(-.5,.5)},Fx.Random.VRand()*.5+FVector(0.,0.,1.),Sample(.03,.12),Sample(.8,1.8));
            else if(Fx.Random.FRand()<.5) Bubble({-3.4,Sample(-.5,.5),.35+Sample(-.5,.5)},Fx.Random.VRand()*.25+Ahead*P.speed*.25,Sample(.02,.06),Sample(1.,2.2));
            else Bubble({-1.8,D*1.42,.12},Fx.Random.VRand()*.2+Ahead*P.speed*.25,Sample(.015,.04),Sample(.8,1.8));
        }
    } else { K.bDown=false; K.Blow=0.; }

    // ---- The fire plane opens its belly: a curtain of water falls and spreads on the wind.
    K.Pour=Game.pour>0.?K.Pour+Dt:0.;
    if(Game.pour>0. && Game.active!=Foot) {
        const FTransform Frame=Rides[Game.active]->GetComponentTransform();
        for(int k=0;k<9;k++) {
            const FVector Hatch=Frame.TransformPosition(FVector(Sample(-1.6,1.2),Sample(-.7,.7),.7)*100.)*.01;
            const FVector Go(FMath::Cos(P.yaw)*P.speed*Sample(.55,.85),FMath::Sin(P.yaw)*P.speed*Sample(.55,.85),FMath::Min(0.,P.vz)-Sample(1.,5.));
            Fx.Emit(Hatch,Go+FVector(Sample(-1.8,1.8),Sample(-1.8,1.8),0.),FLinearColor(.82f,.93f,1.f,k%3?.34f:.6f),k%3?Mask::Smoke:Mask::Spray,Sample(1.4,2.6),.7,2.6,9.5,Sample(-1.,1.));
        }
    }
}
