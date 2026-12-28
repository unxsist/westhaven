// The rides of round six, to look at: what turns, leans and flutters on them, and what the button of the horn shows. How they go is
// IslandWagens.cpp, how they are put together IslandWagensRig.inl. Nothing is made here in the middle of play, and a ride that stands
// still somewhere costs nothing: it is posed once and then left alone.
#include "IslandGame.h"
#include "IslandBlokShow.h"
#include "IslandShine.h"
#include "IslandLock.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#if __has_include("IslandSamenWoord.h")
#include "IslandWagensSamen.h"
#endif

using namespace island;

namespace
{
const FLinearColor Party[]={{1.f,.16f,.14f,1.f},{1.f,.62f,.05f,1.f},{.12f,.42f,.95f,1.f},{.15f,.70f,.28f,1.f},{1.f,.40f,.62f,1.f},{.95f,.90f,.20f,1.f}};
const FLinearColor Ribbons[]={{1.f,.12f,.10f,.80f},{1.f,.50f,.04f,.80f},{1.f,.86f,.10f,.80f},{.12f,.75f,.25f,.80f},{.12f,.45f,1.f,.80f},{.62f,.25f,.95f,.80f},{1.f,.45f,.72f,.80f}};
bool Same(const Model& Type,const char* Id) { return !FCStringAnsi::Strcmp(Type.id,Id); }
// The middle about which it turns over: the heavy part of it, not the road.
double Middle(const Model& M,const wagen::Row& Row) { return M.kind==Kind::Plane?1.35:M.kind==Kind::Boat?FMath::Max(.35,Row.high):Row.high+.32; }
}

// ---------------------------------------------------------------- every piece
void AIslandPilot::PoseWagen(FRig& R,const wagen::Does& Does,double Dt,const wagen::Show* Told)
{
    const auto* Blokken=BlokShow && BlokShow->Rit?BlokShow->Rit->Staat(R.Root,R.Wagen.Type?R.Wagen.Type->id:nullptr,Game.active!=Foot && &R==RigOf(Game.active),Does.speed,Dt,Told):nullptr;      // the block robot and its car (IslandBlokRitShow.cpp)
    for(auto& B:R.Wagen.Bits) {
        const auto& P=*B.What;
        if(P.move==wagen::Move::Bellows) continue;                  // StretchWagen, once what hangs behind has its place
        if(P.move==wagen::Move::Blok) {
            if(!Blokken) continue;
            const auto& D=Blokken[int(P.phase+.5)]; const FVector To=B.Home+FVector(D.x-P.at[0],D.y-P.at[1],D.z-P.at[2])*100.; const FQuat Turn(D.q[0],D.q[1],D.q[2],D.q[3]);
            if(!B.At->GetRelativeLocation().Equals(To,.003) || !B.At->GetRelativeRotation().Quaternion().Equals(Turn,2.e-5)) B.At->SetRelativeLocationAndRotation(To,Turn);
            continue;
        }
        if(P.move==wagen::Move::Skate) {                             // a boot with its wheels, and his foot in it (IslandWagensStand.inl)
            const double Side=P.amount<0.?-1.:1.; const auto S=wagen::StrideOf(Does.step,Does.push,P.amount<0.?-1:1);
            B.At->SetRelativeLocationAndRotation(B.Home+FVector(S.x,Side*S.y,S.z)*100.,FRotator(-FMath::RadiansToDegrees(S.tip),Side*FMath::RadiansToDegrees(S.yaw),0.));
            continue;
        }
        if(P.move==wagen::Move::Wheel) {
            // Of a wagon: it rolls after him on wheels of its own.
            const double A=Wrap(-Does.roll/FMath::Max(.05,P.at[2]));
            if(FMath::Abs(A-B.Turn)>1.e-4) { B.Turn=A; B.At->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(A),0.,0.)); }
            continue;
        }
        wagen::Does Mine=Does;
        if(B.Car>=0) Mine.time+=.37*B.Car;                          // not all in step
        const auto Now=wagen::MovedBy(P,Mine,B.Spun,Dt);
        if(P.move==wagen::Move::Grow && FMath::Abs(Now.size-B.Size)>1.e-4) {
            const bool Was=B.Size>.01 || B.Size<0.,Is=Now.size>.01;
            B.Size=Now.size;
            B.At->SetRelativeScale3D(FVector(FMath::Max(.01,Now.size)));
            if(Is!=Was) B.At->SetVisibility(Is && R.Root->IsVisible(),true);
            continue;
        }
        if(FMath::Abs(Now.turn-B.Turn)<2.e-4 && FMath::Abs(Now.shift-B.Shift)<2.e-5) continue;
        B.Turn=Now.turn; B.Shift=Now.shift;
        const FVector Axis=FVector(P.axis[0],P.axis[1],P.axis[2]).GetSafeNormal();
        B.At->SetRelativeLocationAndRotation(B.Home+Axis*Now.shift*100.,FQuat(Axis,Now.turn));
    }
    // Cloth: the faster it goes, the quicker and the flatter it flies.
    auto& W=R.Wagen;
    if(W.Cloth.Num()) {
        const double Pace=FMath::Abs(Does.speed);
        W.Flap=FMath::Fmod(W.Flap+Dt*FMath::Min(26.,Pace*.9),2.*PI*64.);
        for(auto* C:W.Cloth) { C->SetCustomPrimitiveDataFloat(8,float(6./(1.+Pace*.035))); C->SetCustomPrimitiveDataFloat(9,float(W.Flap)); }
    }
}

// The ride of somebody else, of whom one only sees where it goes. With `Told` (a friend, IslandWagensSamen.h) its trick, its lean, its sail and its wagons as well.
void AIslandPilot::WagenAbroad(FRig& R,double Speed,double Turn,double Dt,double Act,const wagen::Show* Told)
{
    auto& W=R.Wagen;
    if(!W.Tilt || !W.Row) return;
    const wagen::Row& Row=*W.Row;
    wagen::Does D;
    if(Told) Act=Told->Busy()?Told->Part(Row):-1.;
    W.Steer+=(FMath::Clamp(Turn*(.9-FMath::Min(.6,FMath::Abs(Speed)*.012)),-.6,.6)*LockOf(W.Type?W.Type->id:nullptr)-W.Steer)*(1.-FMath::Exp(-Dt*8.));
    W.Roll+=Speed*Dt; D.roll=W.Roll; D.steer=W.Steer; D.speed=Speed; D.time=Game.time; D.act=Act; D.keeps=Row.deed.keeps; D.open=Told?Told->open:Act>0.?1.:0.;
    D.gas=FMath::Min(1.,FMath::Abs(Speed)/12.); D.whirl=1.;
    W.Push+=(wagen::PushOf(Speed,1.)-W.Push)*(1.-FMath::Exp(-Dt*4.)); D.step=wagen::BeatOf(Game.time); D.push=W.Push*(Act<0.?1.:0.);
    if(Told) { D.boom=Told->boom; D.heel=Told->heel; }
    W.Fold=FMath::FInterpConstantTo(W.Fold,FMath::Abs(Speed)>30.?1.:0.,Dt,.75); D.fold=W.Fold;
    PoseWagen(R,D,Dt,Told);
    const double Want=Row.leans>0.?FMath::Clamp(FMath::Atan(Speed*Turn/13.),-Row.leans,Row.leans):0.;
    W.Stand+=(Want-W.Stand)*(1.-FMath::Exp(-Dt*7.));
    if(!Told) { W.Tilt->SetRelativeRotation(FRotator(0.,0.,FMath::RadiansToDegrees(W.Stand))); return; }
    // The bales and the gold bars of a friend come off here as well, real ones: near him, to push over together.
    if(const auto& Off=Row.deed;Off.lays>=0) {
        if(W.Pressed!=Told->count) { W.Laid=W.Pressed<0 || (Off.keeps && Told->open>.5)?Off.many:0; W.Pressed=Told->count; }          // of what closes again nothing falls
        const FVector Here=R.Root->GetComponentLocation()*.01; const Pose& Me=Game.Player();
        const double Since=Off.keeps?Told->open*Off.secs:Told->act;
        if(FMath::Abs(Here.X-Me.x)+FMath::Abs(Here.Y-Me.y)<160.) for(;W.Laid<Off.many && Since>=Off.after+Off.each*W.Laid;++W.Laid) {
            Pose From; From.x=Here.X; From.y=Here.Y; From.z=Here.Z; From.yaw=FMath::DegreesToRadians(R.Root->GetComponentRotation().Yaw);
            Game.loads.Lay(Game,Off,From,Speed,W.Laid);
        }
    }
    SettleWagen(R,Told->Turned(Row),0.);
    for(int k=0;k<W.Train.Num();k++) if(auto* Car=W.Train[k]) {
        const bool bThere=k<Told->wagons;
        if(Car->IsVisible()!=(bThere && R.Root->IsVisible())) Car->SetVisibility(bThere && R.Root->IsVisible(),true);
        if(!bThere) continue;
        const wagen::Wagon& At=Told->train[size_t(k)];
        Car->SetWorldLocationAndRotation(FVector(At.x,At.y,At.z)*100.,FRotator(FMath::RadiansToDegrees(At.pitch),FMath::RadiansToDegrees(At.yaw),0.));
    }
    StretchWagen(R);
}

// How it leans, rears and turns over: about its wheels, about its back wheel, about its own middle.
void AIslandPilot::SettleWagen(FRig& R,const wagen::Show::Tilted& T,double Stand)
{
    auto& W=R.Wagen;
    const Model& Type=*W.Type;
    const double Mid=Middle(Type,*W.Row)*100.,Back=-.5*Type.wheelbase*100.;
    const FQuat Lean(FRotator(0.,0.,FMath::RadiansToDegrees(T.lean+Stand))),Rear(FRotator(FMath::RadiansToDegrees(T.rear),0.,0.));
    const FQuat Deed=FRotator(FMath::RadiansToDegrees(T.pitch),FMath::RadiansToDegrees(T.yaw),0.).Quaternion()*FRotator(0.,0.,FMath::RadiansToDegrees(T.roll)).Quaternion();
    const FVector Heart(0.,0.,Mid),Heel(Back,0.,0.);
    FVector At=Heart-Deed.RotateVector(Heart);                   // about its middle
    const FVector Edge(0.,W.Row->line*100.,0.);                  // what it leans over: with a side car those are the wheels of the motorbike
    At=Edge+Lean.RotateVector(At+Deed.RotateVector(Heel-Rear.RotateVector(Heel))-Edge);
    W.Tilt->SetRelativeLocationAndRotation(At,Lean*Deed*Rear);
}

// The bellows between the two halves of a long bus: every ring hangs its own part of the way from the one to the other, and turns along.
void AIslandPilot::StretchWagen(FRig& R)
{
    auto& W=R.Wagen;
    if(W.Train.IsEmpty()) return;
    for(auto& B:W.Bits) if(B.What->move==wagen::Move::Bellows) {
        const auto& P=*B.What;
        const FTransform Front=W.Tilt->GetComponentTransform(),Rear=W.Train[0]->GetComponentTransform();
        const FVector From=Front.TransformPosition(FVector(P.at[0],P.at[1],P.at[2])*100.),To=Rear.TransformPosition(FVector(P.amount,P.at[1],P.at[2])*100.);
        const double K=(P.phase+.5)/FMath::Max(1.,P.rate);
        // Out of the one straight ahead, into the other the same way: a smooth bend, also in a tight corner.
        const double Far=FVector::Dist(From,To)*.33;
        const FVector A=From-Front.GetUnitAxis(EAxis::X)*Far,C=To+Rear.GetUnitAxis(EAxis::X)*Far;
        const double L=1.-K;
        B.At->SetWorldLocationAndRotation(From*(L*L*L)+A*(3.*L*L*K)+C*(3.*L*K*K)+To*(K*K*K),FQuat::Slerp(Front.GetRotation(),Rear.GetRotation(),K));
        B.At->SetWorldScale3D(FVector(FMath::Clamp(FVector::Dist(From,To)/FMath::Max(1.,P.rate)/10.,.35,2.4),1.,1.));       // a ring is ten centimetres deep in its model
    }
}

void AIslandPilot::ShowWagens(double Dt)
{
    const auto& Show=Game.wagens;
    for(int Slot=Garage;Slot<VehicleCount;Slot++) {
        FRig* R=RigOf(Slot);
        if(!R || !R->Wagen.Tilt || !R->Wagen.Row) continue;
        auto& W=R->Wagen;
        const wagen::Row& Row=*W.Row;
        const bool Active=Game.active==Slot,Mine=Show.ride==Slot && Show.wagons>0;
        const Pose& V=Game.fleet[Slot];
        const FVector Here(V.x,V.y,V.z);
        // Whatever stands and stood already: nothing to do. Pushed or towed, it wakes up.
        if(!Active && W.bStill && Here.Equals(W.Was,.002)) continue;
        if(!Active && Distance(V,Game.Player())>280.) continue;
        W.bStill=false; W.Was=Here;
        const Model& Type=Game.Ride(Vehicle(Slot));
        const auto& M=Game.motion;
        // ---- How it leans, rears and turns over.
        wagen::Show::Tilted T;
        if(Active) T=Show.Turned(Row);
        // Two wheels without him stand on their stand; with him they come upright.
        const double Rests=!Active && Row.gait==wagen::Gait::Leans?-.14:0.;
        W.Stand+=(Rests-W.Stand)*(Dt>0.?1.-FMath::Exp(-Dt*6.):1.);
        // What bounces squeezes itself flat when it comes down, and stretches on its way up.
        if(Row.hops>0. || Row.gait==wagen::Gait::Ball) {
            const bool Air=Active && Game.airborne;
            if(!Air && W.Fall<-1.5) WagenFx.Landed=-W.Fall;
            if(!Air && W.Fall<-1.5) W.Squeeze-=FMath::Min(7.,-W.Fall*.85);
            W.Fall=Air?V.vz:0.;
            const double Step=FMath::Min(Dt,.033);
            W.Squeeze+=((Air?FMath::Clamp(V.vz*.010,-.05,.09):0.)-W.Squash)*320.*Step-W.Squeeze*15.*Step;
            W.Squash=FMath::Clamp(W.Squash+W.Squeeze*Step,-.34,.24);
        }
        SettleWagen(*R,T,W.Stand);
        if(Row.gait==wagen::Gait::Ball) {
            // The ball is round, however the hill slopes: he runs upright in it.
            const FQuat Root=R->Root->GetComponentQuat(),Up=Root.Inverse()*FQuat(FVector::UpVector,FMath::DegreesToRadians(Root.Rotator().Yaw)),Tilted=W.Tilt->GetRelativeRotation().Quaternion();
            const FVector Heart(0.,0.,105.);
            W.Tilt->SetRelativeLocationAndRotation(Heart+Up.RotateVector(W.Tilt->GetRelativeLocation()-Heart),Up*Tilted);
        }
        W.Tilt->SetRelativeScale3D(FVector(1.-.45*W.Squash,1.-.45*W.Squash,1.+W.Squash));
        // What leans over its wheels does not roll outward on its springs as well.
        if(Active && Row.leans>0. && Type.kind==Kind::Car) { FRotator Body=R->Body->GetRelativeRotation(); Body.Roll*=.15; R->Body->SetRelativeRotation(Body); }
        // An airship is long: it never points its nose down as far as the physics asks.
        if(Active && Type.kind==Kind::Heli && Row.mass>=2.8) W.Tilt->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(M.squat*.6),0.,0.).Quaternion()*W.Tilt->GetRelativeRotation().Quaternion());

        // ---- The pieces.
        wagen::Does D;
        D.time=Game.time; D.keeps=Row.deed.keeps; D.whirl=R->Whirl;
        if(Type.kind==Kind::Plane || Type.kind==Kind::Heli) {      // its wheels, once it is off the ground
            const bool Up=Type.kind==Kind::Plane?V.z-FMath::Max(Terrain(V.x,V.y),0.)>5. && V.speed>14.:Active && Game.airborne;
            W.Fold=FMath::FInterpConstantTo(W.Fold,Up?1.:0.,Dt,Type.kind==Kind::Plane?.75:3.);
        }
        D.fold=W.Fold;
        if(Active) {
            D.steer=Type.kind==Kind::Car && Game.Driving()?FMath::DegreesToRadians(R->Wheel.Steer):.5*M.steering;
            D.gas=M.throttle; D.speed=V.speed; D.roll=Show.roll; D.act=Show.Busy()?Show.Part(Row):-1.; D.open=Show.open; D.boom=Show.boom; D.heel=Show.heel;
            W.Roll=Show.roll;
        } else { D.roll=W.Roll; D.boom=.25; }
        // On skates he pushes off for as long as there is gas; in the air and in a pirouette his feet stay together.
        W.Push+=((Active && !Game.airborne && !Show.Busy()?wagen::PushOf(V.speed,M.throttle):0.)-W.Push)*(1.-FMath::Exp(-Dt*(Show.Busy()?14.:4.))); D.step=wagen::BeatOf(Game.time); D.push=W.Push;
        PoseWagen(*R,D,Dt);
        // ---- Its lamps. A car hears of them in UpdateShine; what sails or flies has nobody else to tell it.
        if(Type.kind!=Kind::Car) {
            const double Dark=FMath::Clamp(1.25-1.6*Game.weather.Daylight(),0.,1.);
            W.Lit=FMath::FInterpConstantTo(W.Lit,Active?1.:0.,Dt,2.4);
            const float Says[shine::Count]={float(W.Lit*(.16+.84*Dark)),Active && Game.motion.braking>.34?1.f:0.f,float(W.Lit*(.25+.75*Dark)),0.f,0.f,0.f,0.f,1.f};
            shine::Tell(R->Root,Says,W.Said,W.Told!=int(Game.model[Slot])); W.Told=int(Game.model[Slot]);
        }

        // ---- What follows it: wagons behind their hooks, ducklings.
        const int Cars=Mine?Show.wagons:Row.train;
        for(int k=0;k<W.Train.Num();k++) if(auto* Car=W.Train[k]) {
            if(W.Cars!=Cars || Dt<=0.) Car->SetVisibility(k<Cars && R->Root->IsVisible(),true);
            if(k>=Cars) continue;
            const wagen::Wagon T1=Mine?Show.train[size_t(k)]:wagen::Straight(Row,V,k);
            Car->SetWorldLocationAndRotation(FVector(T1.x,T1.y,T1.z)*100.,FRotator(FMath::RadiansToDegrees(T1.pitch),FMath::RadiansToDegrees(T1.yaw),0.));
        }
        W.Cars=Cars;
        StretchWagen(*R);
        // It may be left alone once nothing on it moves any more.
        W.bStill=!Active && FMath::Abs(W.Stand-Rests)<.002 && FMath::Abs(W.Squash)<.002 && R->Whirl<.001 && W.Lit<=0. && !W.Cloth.Num() && !(BlokShow && BlokShow->Rit && BlokShow->Rit->Wakker(Type.id,Here));
    }
    WagenTricks(Dt);
    WagenTell();
}

// ---------------------------------------------------------------- two who play together
#if __has_include("IslandSamenWoord.h")
void AIslandPilot::WagenTell()
{
    if(!Game.words.on || Game.active==Foot || !wagen::Of(Game.Ride())) return;
    Game.words.Show(Topic::Wagens,wagen::Pack(Game.wagens,Game.model[Game.active],Game.Player()));
}
void AIslandPilot::WagenFriend(FRig& Rig,int Who,int Model1,const Pose& At,double Turn,double Gas,bool bFlies,bool bSwims,double Far,double Dt)
{
    if(!Rig.Wagen.Tilt || !Rig.Wagen.Row || Who<0 || Who>=8) return;
    const Words::Shown *A=nullptr,*B=nullptr; double K=0.;
    wagen::Show First,Second;
    const bool bTold=Game.words.Two(Topic::Wagens,Who,A,B,K) && wagen::Read(A->bytes,Model1,At,First) && wagen::Read(B->bytes,Model1,At,Second);
    if(bTold) First=wagen::Between(First,Second,K);
    WagenAbroad(Rig,At.speed,Turn,Dt,-1.,bTold?&First:nullptr);
    if(bTold && Dt>0. && Far<160.) WagenStage(Rig,Model1,*Rig.Wagen.Row,First,At,WagenFriends[Who],Gas,bFlies,bSwims,FMath::Square(FMath::Max(0.,1.-Far/110.)),Dt);
}
#else
void AIslandPilot::WagenTell() {}
void AIslandPilot::WagenFriend(FRig&,int,int,const Pose&,double,double,bool,bool,double,double) {}
#endif

// ---------------------------------------------------------------- what the button shows
void AIslandPilot::WagenTricks(double Dt)
{
    if(Dt<=0. || Game.active==Foot) return;
    const wagen::Row* Row=wagen::Of(Game.Ride());
    FRig* R=RigOf(Game.active);
    if(!Row || !R || !R->Wagen.Tilt) return;
    if(WagenFx.Ride!=int(Game.active)) { WagenFx.Ride=int(Game.active); WagenFx.Model=-1; }
    WagenStage(*R,Game.model[Game.active],*Row,Game.wagens,Game.Player(),WagenFx,Game.motion.throttle,Game.airborne,Game.Sailing(),1.,Dt);
}

// The same for his own ride and for that of a friend: what it throws about, and how loud that is from here.
void AIslandPilot::WagenStage(FRig& Rig,int Model1,const wagen::Row& Row1,const wagen::Show& Show,const Pose& P,FWagenFx& Mine,double Gas,bool bFlies,bool bSwims,double Loud,double Dt)
{
    const Model& Type=ModelAt(Model1);
    const wagen::Row* Row=&Row1; FRig* R=&Rig;
    using Mask=EIslandMask;
    auto& Fx=Effects;
    const auto Say=[&](ESound Which,double Gain,double Pan,double Rate) { if(Gain*Loud>.01) Sounds.Play(Which,Gain*Loud,Pan,Rate); };
    const double T=Game.time,Pace=FMath::Abs(P.speed);
    const FTransform Frame=R->Body->GetComponentTransform();
    const FVector Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.),Side(-Ahead.Y,Ahead.X,0.),Going=Ahead*P.speed+FVector(0.,0.,P.vz);
    const auto Roll=[&](double A,double B) { return A+(B-A)*Fx.Random.FRand(); };
    const auto Spot=[&](double X,double Y,double Z) { return Frame.TransformPosition(FVector(X,Y,Z)*100.)*.01; };
    const auto Way=[&](double X,double Y,double Z) { return Frame.TransformVectorNoScale(FVector(X,Y,Z)); };
    // So many a second, whatever the frame rate.
    const auto Often=[&](double Rate) { Mine.Owed+=Rate*Dt; int N=0; while(Mine.Owed>=1. && N<14) { Mine.Owed-=1.; ++N; } if(N==14) Mine.Owed=0.; return N; };
    const bool Fresh=Show.count!=Mine.Count && Show.count>0;
    if(Mine.Model!=Model1) { Mine.Model=Model1; Mine.Count=Show.count; Mine.Owed=0.; }
    const bool New=Fresh && Mine.Count!=Show.count; Mine.Count=Show.count;
    const double U=Show.Busy()?Show.Part(*Row):-1.,Since=Show.act;
    const auto Is=[&](const char* Id) { return Same(Type,Id); };
    const FLinearColor Snow(.94f,.97f,1.f,.78f),White(1.f,1.f,1.f,.85f);

    // ---- What is always there: snow from runners and tracks, spray round a cushion of air.
    if(!bFlies && Pace>3.) {
        const double Lies=Snowfield(P.x,P.y,P.z);
        if((Row->gait==wagen::Gait::Slides || Row->gait==wagen::Gait::Tracks) && Lies>.25) {
            const bool Belt=Row->gait==wagen::Gait::Tracks || Is("Sneeuwscooter");
            for(int k=Often((Belt?34.:18.)*FMath::Min(1.,Pace/14.)*Lies);k>0;k--) {
                const double D=Roll(-1.,1.);
                Fx.Emit(Spot(-.45*Type.length,D*.4*Type.width,.06),Ahead*P.speed*Roll(.25,.6)+Side*D*Roll(.2,1.6)+FVector(0.,0.,Roll(.8,Belt?4.2:1.8)*FMath::Min(1.,Pace/12.)),Snow,k%3?Mask::Smoke:Mask::Spray,Roll(.6,1.3),Roll(.10,.22),.9,4.,Roll(-1.,1.));
            }
        }
        if(Row->gait==wagen::Gait::Cushion) {
            const bool Wet=bSwims;
            for(int k=Often(Wet?46.:22.);k>0;k--) {
                const double A=Roll(0.,2.*PI),X=FMath::Cos(A),Y=FMath::Sin(A);
                Fx.Emit(Spot(X*.52*Type.length,Y*.54*Type.width,.08),(Ahead*X+Side*Y)*Roll(1.5,4.5)+Ahead*P.speed*.4+FVector(0.,0.,Roll(.4,2.2)),Wet?FLinearColor(.86f,.95f,1.f,.6f):Lies>.3?Snow:FLinearColor(.62f,.56f,.44f,.34f),Wet?(k%2?Mask::Foam:Mask::Spray):Mask::Smoke,Roll(.5,1.1),Roll(.2,.45),1.4,Wet?7.:.4,Roll(-1.,1.));
            }
        }
    }
    // Whatever hops comes down with a sound and a ring of dust.
    if(Mine.Landed>1.5) {
        const bool Shoe=Is("Schoen"),Ball=Is("Skippybal"),Bubble2=Is("Hamsterbal");
        if(Shoe || Ball || Bubble2) {
            const double Hard=FMath::Min(1.,Mine.Landed/11.);
            const ESound Own=Shoe?ESound::wagen_stampvoet:ESound::wagen_skippy;
            Say(Sounds.Has(Own)?Own:Shoe?ESound::landing_thud:ESound::boing,.16+.34*Hard,0.,(Shoe?1.05:1.15)-.25*Hard);
            const bool Wet=bSwims;
            for(int k=0;k<int(6+16*Hard);k++) { const double A=Roll(0.,2.*PI); Fx.Emit(FVector(P.x,P.y,P.z+.06)+(Ahead*FMath::Cos(A)+Side*FMath::Sin(A))*.42*Type.width,(Ahead*FMath::Cos(A)+Side*FMath::Sin(A))*Roll(.8,2.8)*(.5+Hard)+Going*.3+FVector(0.,0.,Roll(.2,1.)),Wet?White:FLinearColor(.76f,.70f,.58f,.38f),Wet?Mask::Foam:Mask::Smoke,Roll(.4,.9),Roll(.10,.24),1.1,Wet?8.:.2,Roll(-1.,1.)); }
        }
    }
    Mine.Landed=0.;
    // Chimneys: a puff at every stroke when it pulls, a thread of smoke when it waits.
    {
        struct FPipe { const char* Id; double X,Y,Z,Size,Rate; FLinearColor C; };
        static const FPipe Pipes[]={{"Treintje",1.56,0.,2.08,.20,15.,{.93f,.95f,.98f,.60f}},{"Roadtrain",-1.14,.98,3.5,.13,9.,{.44f,.44f,.47f,.34f}},{"Mijntruck",2.6,-1.6,4.4,.18,8.,{.40f,.40f,.42f,.30f}},
            {"Sleepboot",-.9,0.,5.0,.24,9.,{.36f,.36f,.39f,.46f}},{"Tuktuk",-1.32,.35,.26,.07,9.,{.80f,.84f,.92f,.30f}},{"Maaidorser",-1.9,-.7,3.5,.11,7.,{.42f,.42f,.44f,.30f}}};
        for(const FPipe& Pipe:Pipes) if(Is(Pipe.Id)) {
            Mine.Puff+=Dt*Pipe.Rate*(.22+.78*FMath::Max(Gas,FMath::Min(1.,Pace/12.)));
            for(;Mine.Puff>=1.;Mine.Puff-=1.) Fx.Emit(Spot(Pipe.X,Pipe.Y,Pipe.Z),Going*.45+FVector(Roll(-.25,.25),Roll(-.25,.25),Roll(1.2,2.4)),Pipe.C,Mask::Smoke,Roll(1.2,2.4),Pipe.Size*Roll(.8,1.2),1.,-.25,Roll(-1.,1.));
        }
    }
    // Two who pedal together: a chime as they find the beat, and then petals and hearts stream away behind them.
    if(Row->duo>0. && Show.together>.02) {
        if(Mine.Pairs<=0. && Show.together<.6) Say(ESound::magic_sparkle,.34,0.,1.25);
        Mine.Pairs=1.5;
        if(Pace>2.) for(Mine.Trail=FMath::Min(8.,Mine.Trail+Dt*30.*Show.together);Mine.Trail>=1.;Mine.Trail-=1.) {
            const FVector From=Spot(-.45*Type.length,Roll(-.3,.3)*Type.width,.7),Go=Going*.25+FVector(Roll(-.6,.6),Roll(-.6,.6),Roll(.5,1.7));
            const FLinearColor C=Fx.Random.FRand()<.4f?FLinearColor(1.f,.35f,.50f,1.f):FLinearColor(1.f,.86f,.35f,1.f);
            Fx.Emit(From,Go,C,Mask::Paper,Roll(1.1,2.1),Roll(.04,.08),.0,1.2,Roll(-8.,8.));
        }
    } else Mine.Pairs=FMath::Max(0.,Mine.Pairs-Dt);
    if(U<0. && !New) return;
    // ---- What more than one of them throws about.
    const auto After=[&](double In,ESound Own,ESound Else,double Gain,double Rate) { if(Gain*Loud>.01) Perks.Notes.Add({In,Sounds.Has(Own)?Own:Else,Gain*Loud,0.,Rate}); };
    const auto Bubble=[&](const FVector& At,const FVector& Go,double Big) { const float Hue=float(Roll(0.,1.)); Fx.Emit(At,Go,FLinearColor(.72f+.28f*Hue,.90f,1.f-.15f*Hue,.55f),Mask::Drop,Roll(2.,4.2),Big,.02,-.30,0.); };
    const auto Petal=[&](const FVector& At,const FVector& Go) { const int Which=Fx.Random.RandRange(0,3); Fx.Emit(At,Go,Which==0?FLinearColor(1.f,.55f,.75f,1.f):Which==1?FLinearColor(1.f,.95f,.90f,1.f):Which==2?FLinearColor(1.f,.80f,.20f,1.f):FLinearColor(.80f,.55f,1.f,1.f),Mask::Leaf,Roll(1.8,3.2),Roll(.035,.065),.0,1.3,Roll(-5.,5.)); };
    const auto Glitter=[&](const FVector& At,const FVector& Go,const FLinearColor& C,double Life=1.6,double Falls=2.2) { Fx.Emit(At,Go,C,Mask::Paper,Life*Roll(.7,1.2),Roll(.03,.06),.0,Falls,Roll(-10.,10.)); };
    const auto Flame=[&](const FVector& At,const FVector& Go,double Big) { Fx.Emit(At,Go,FLinearColor(1.f,float(Roll(.42,.72)),.12f,.95f),Mask::Core,Roll(.12,.26),Big,1.2,-1.,Roll(-1.,1.)); };
    const auto Dust=[&](int Many,double Wide,double Fast) { const bool Wet=bSwims; for(int k=0;k<Many;k++) { const double A=2.*PI*(k+Roll(0.,1.))/Many; const FVector Out=Ahead*FMath::Cos(A)+Side*FMath::Sin(A); Fx.Emit(FVector(P.x,P.y,P.z+.08)+Out*Wide,Out*Roll(.4,1.)*Fast+Going*.3+FVector(0.,0.,Roll(.3,1.6)),Wet?White:FLinearColor(.78f,.72f,.60f,.42f),Wet?Mask::Foam:Mask::Smoke,Roll(.6,1.2),Roll(.16,.34),1.2,Wet?7.:.1,Roll(-1.,1.)); } };
    // A heart is six round drops that fly together, turned to his eye.
    const auto Heart=[&](const FVector& At,const FVector& Go,double Big,const FLinearColor& C) {
        const FVector Right=Camera->GetRightVector()*Big,Up=Camera->GetUpVector()*Big; const double Life=Roll(1.6,2.6);
        const double Dots[][3]={{-.46,.30,.52},{.46,.30,.52},{-.24,-.08,.46},{.24,-.08,.46},{0.,-.38,.34},{0.,-.68,.18}};
        for(const auto& D:Dots) Fx.Emit(At+Right*D[0]+Up*D[1],Go,C,Mask::Foam,Life,Big*D[2],.0,-.2,0.);
    };

    // ---- The ten of the first round.
    if(Is("Badkuip")) {
        // The foam boils over the edge, and bubbles go up with all the colours in them.
        if(New) { Say(ESound::bubbles,.6,0.,1.2); Say(ESound::splash_small,.4,0.,1.3); After(.25,ESound::duck_quack,ESound::duck_quack,.36,1.35); }
        for(int k=Often(U<.35?150.:60.);k>0;k--) {
            const double A=Roll(0.,2.*PI); const FVector Edge=Spot(-.10+.72*FMath::Cos(A),.36*FMath::Sin(A),.72);
            const FVector Out=(Ahead*FMath::Cos(A)+Side*FMath::Sin(A))*Roll(.6,3.2);
            if(k%3) Fx.Emit(Edge,Out+Going*.75+FVector(0.,0.,Roll(1.,4.8)),FLinearColor(.97f,.99f,1.f,.92f),Mask::Foam,Roll(.8,1.7),Roll(.10,.26),.35,6.,Roll(-1.,1.));
            else Fx.Emit(Edge,Out*.4+Going*.85+FVector(0.,0.,Roll(.9,2.4)),FLinearColor(.80f+.2f*FMath::Sin(A),.92f,1.f,.55f),Mask::Drop,Roll(1.8,3.6),Roll(.05,.15),.01,-.35,0.);
        }
    } else if(Is("Bed")) {
        // Every jump the pillows let go of some feathers.
        if(New) { Say(ESound::boing,.42,0.,.9); Say(ESound::whoosh,.25,0.,1.2); for(int k=0;k<54;k++) Fx.Emit(Spot(Roll(-.95,.3),Roll(-.5,.5),.78),Going*.6+FVector(Roll(-2.4,2.4),Roll(-2.4,2.4),Roll(1.4,5.2)),FLinearColor(1.f,.99f,.96f,1.f),Mask::Leaf,Roll(2.2,4.2),Roll(.05,.10),.0,1.1,Roll(-4.,4.)); }
    } else if(Is("Sneeuwscooter")) {
        if(New) Say(ESound::boost_whoosh,.5,0.,1.);
        const double Lies=FMath::Max(.35,Snowfield(P.x,P.y,P.z));
        for(int k=Often(120.*(1.-U));k>0;k--) Fx.Emit(Spot(-1.1,Roll(-.2,.2),.12),Going*.35-Ahead*Roll(2.,6.)+Side*Roll(-1.6,1.6)+FVector(0.,0.,Roll(3.,8.5)),FLinearColor(.95f,.98f,1.f,float(.9*Lies)),k%3?Mask::Smoke:Mask::Spray,Roll(.8,1.6),Roll(.18,.4),1.3,6.,Roll(-1.,1.));
    } else if(Is("Badeend")) {
        if(New) { Say(Sounds.Has(ESound::wagen_badeend_kwaak)?ESound::wagen_badeend_kwaak:ESound::duck_quack,.62,0.,Sounds.Has(ESound::wagen_badeend_kwaak)?1.:.62); Mine.Notes=2; Mine.Next=T+.42; }
        if(Mine.Notes>0 && T>=Mine.Next) { Say(ESound::duck_quack,.34,0.,Mine.Notes==2?1.35:1.5); --Mine.Notes; Mine.Next=T+.22; }
        if(New) for(int k=0;k<22;k++) Fx.Emit(Spot(-1.6,Roll(-.4,.4),.05),FVector(Roll(-1.5,1.5),Roll(-1.5,1.5),Roll(1.,3.4)),White,k%2?Mask::Foam:Mask::Drop,Roll(.5,1.),Roll(.05,.16),.2,8.,Roll(-1.,1.));
    } else if(Is("Dubbeldekker")) {
        // A coloured ribbon behind both pipes: another colour every time he presses.
        if(New) { Mine.Colour=(Mine.Colour+1)%7; Say(ESound::whoosh,.45,0.,.8); }
        const FLinearColor C=Ribbons[Mine.Colour];
        for(int k=Often(90.);k>0;k--) for(double D:{-1.,1.}) Fx.Emit(Spot(1.15,.50*D,.92)-Ahead*Roll(0.,P.speed*Dt),Going*.10+FVector(Roll(-.3,.3),Roll(-.3,.3),Roll(-.2,.3)),C,Mask::Smoke,Roll(3.6,5.),Roll(.32,.45),.62,-.02,Roll(-.6,.6));
    } else if(Is("Tapijt")) {
        if(New) Say(ESound::magic_sparkle,.5,0.,1.);
        for(int k=Often(90.);k>0;k--) {
            const FVector From=Spot(Roll(-1.2,1.1),Roll(-.85,.85),.05);
            Fx.Emit(From,Going*.35+FVector(Roll(-.7,.7),Roll(-.7,.7),Roll(-1.2,.2)),k%2?FLinearColor(1.f,.80f,.28f,1.f):FLinearColor(.75f,.55f,1.f,1.f),Mask::Paper,Roll(.8,1.8),Roll(.02,.045),.0,1.6,Roll(-9.,9.));
            const FVector Right=Camera->GetRightVector()*.10*(1.-U),Up=Camera->GetUpVector()*.10*(1.-U);
            Fx.Light.Quad(From-Right-Up,From-Right+Up,From+Right+Up,From+Right-Up,FLinearColor(1.f,.85f,.4f,.8f),FLinearColor(1.f,.85f,.4f,.8f),Mask::Core);
        }
    } else if(Is("Hovercraft")) {
        if(New) Say(ESound::whoosh,.5,0.,.7);
        for(int k=Often(120.);k>0;k--) { const double A=Roll(0.,2.*PI); Fx.Emit(FVector(P.x,P.y,P.z+.1)+(Ahead*FMath::Cos(A)+Side*FMath::Sin(A))*1.9,(Ahead*FMath::Cos(A+1.1)+Side*FMath::Sin(A+1.1))*Roll(3.,6.)+Going*.4+FVector(0.,0.,Roll(.5,2.4)),bSwims?FLinearColor(.88f,.96f,1.f,.6f):FLinearColor(.7f,.68f,.62f,.32f),bSwims?Mask::Foam:Mask::Smoke,Roll(.6,1.2),Roll(.25,.5),1.4,bSwims?6.:.2,Roll(-1.,1.)); }
    } else if(Is("Slee")) {
        if(New) Say(ESound::sleigh_bells,.4,0.,1.2);
        for(int k=Often(60.*(1.-U));k>0;k--) Fx.Emit(Spot(-.6,Roll(-.3,.3),.05),Going*.4+Side*Roll(-1.2,1.2)+FVector(0.,0.,Roll(.6,2.6)),Snow,k%2?Mask::Smoke:Mask::Spray,Roll(.5,1.1),Roll(.10,.24),.9,5.,Roll(-1.,1.));
    } else if(Is("Motor")) {
        if(New) Say(ESound::boost_whoosh,.3,0.,.8);
        if(U<.35) for(int k=Often(70.);k>0;k--) Fx.Emit(FVector(P.x,P.y,P.z+.08)-Ahead*.76,Ahead*(P.speed*.35-Roll(.5,3.))+Side*Roll(-.8,.8)+FVector(0.,0.,Roll(.3,1.3)),FLinearColor(.82f,.84f,.88f,.42f),Mask::Smoke,Roll(.6,1.2),Roll(.16,.3),1.1,.1,Roll(-1.,1.));
    } else if(Is("Skateboard")) {
        if(New) { Say(ESound::pop,.3,0.,.7); Say(ESound::whoosh,.2,0.,1.5); }
    }
    // ---- And all that came after.
#include "IslandWagensTricks.inl"
}

// Every one calls in its own way. True: nothing else sounds.
bool AIslandPilot::WagenHorn(const Model& Type)
{
    if(!Type.wagen) return false;
    using S=ESound;
    auto& K=Perks;
    const auto Is=[&](const char* Id) { return Same(Type,Id); };
    const auto Later=[&](double In,S Which,double Gain,double Rate) { K.Notes.Add({In,Which,Gain,0.,Rate}); };
    if(Is("Motor")) { Later(0.,S::horn_car,.26,1.25); return true; }
    if(Is("Sneeuwscooter")) { Later(0.,S::horn_small,.28,1.2); return true; }
    if(Is("Hovercraft")) { Later(0.,S::horn_boat,.26,1.5); return true; }
    if(Is("Bed")) { Later(0.,S::ding,.3,1.3); Later(.10,S::ding,.3,1.3); Later(.20,S::ding,.3,1.3); return true; }             // the alarm clock
    if(Is("Pistenbully") || Is("Mijntruck") || Is("Maaidorser")) { Later(0.,S::horn_truck,.26,Is("Mijntruck")?.72:1.15); return true; }
    if(Is("Kampeerbus") || Is("Popcornwagen") || Is("Hotdogwagen") || Is("Zilverpijl")) { Later(0.,S::horn_small,.26,Is("Zilverpijl")?.9:1.12); if(!Is("Zilverpijl")) Later(.20,S::horn_small,.26,1.36); return true; }
    if(Is("Scooter") || Is("Monowiel") || Is("Ballonquad")) { Later(0.,S::horn_small,.24,1.5); return true; }
    if(Is("Dragster")) { Later(0.,S::horn_car,.24,.85); return true; }
    if(Is("Vleugelboot") || Is("Moerasboot")) { Later(0.,S::horn_boat,.26,1.4); return true; }
    if(Is("Sleepboot")) { Later(0.,S::horn_boat,.36,.72); return true; }
    if(Is("Luchtschip")) { Later(0.,S::ship_bell,.30,1.); return true; }
    if(Is("Harmonicabus")) { Later(0.,S::horn_truck,.24,1.35); return true; }
    // Everything else calls with the trick itself.
    { int Many=0; if(wagen::PiecesOf(Type.id,Many)) return true; }
    if(Is("Skateboard") || Is("Badkuip") || Is("Slee") || Is("Badeend") || Is("Dubbeldekker") || Is("Tapijt")) return true;       // the trick itself sounds
    return false;
}

// Its motor, or whatever it has instead. Asked for while he rides and in the garage; a recording of its own as soon as there is one
// (notes/klank-vraag-wagens.md), and until then the nearest of the old ones. False: it sounds as its size says.
bool AIslandPilot::WagenVoice(const Model& Type,double Speed,double Gas,double Revs,double Gain,double Tone)
{
    if(!Type.wagen) return false;
    using S=ESound;
    const double Pace=FMath::Min(1.,FMath::Abs(Speed)/FMath::Max(1.,Type.drive.top));
    // What it is, what stands in for it, how loud at rest and at full speed, and how high at rest and at full speed.
    struct FTone { const char* Id; S Own,Else; double Low,High,Slow,Fast; bool bRevs; };
    static constexpr FTone Tones[]={
        {"Motor",S::wagen_motor,S::engine_motocross,.26,.60,.55,1.35,true},{"Skateboard",S::wagen_skate_rol,S::road_roll,.0,.62,.9,1.5,false},
        {"Badkuip",S::wagen_bad_bubbel,S::bubbles,.20,.34,.8,1.2,false},{"Bed",S::wagen_bed_rammel,S::road_roll,.0,.5,.7,1.2,false},
        {"Sneeuwscooter",S::wagen_sneeuwscooter,S::engine_motocross,.24,.56,.7,1.5,true},{"Slee",S::wagen_slee_glij,S::road_roll,.0,.42,1.3,2.,false},
        {"Hovercraft",S::wagen_hover,S::heli_rotor,.30,.56,1.1,1.5,false},{"Badeend",S::boat_motor,S::boat_motor,.14,.34,1.2,1.9,false},
        {"Dubbeldekker",S::wagen_stermotor,S::plane_prop,.34,.58,.62,1.05,false},{"Tapijt",S::wagen_tapijt_suis,S::wind_fast,.10,.40,.7,1.2,false},
        {"Scooter",S::wagen_step_zoem,S::engine_electric,.06,.30,.8,1.7,false},{"Bakfiets",S::wagen_fiets_ketting,S::road_roll,.0,.40,.7,1.4,false},
        {"Zijspan",S::wagen_motor,S::engine_motocross,.24,.56,.48,1.10,true},{"Spuitwagen",S::engine_truck,S::engine_truck,.24,.48,.45,1.05,true},{"Harmonicabus",S::engine_truck,S::engine_truck,.22,.44,.55,1.10,true},
        {"Tandem",S::wagen_fiets_ketting,S::road_roll,.0,.42,.8,1.5,false},{"Rolschaatsen",S::wagen_skeeler,S::road_roll,.0,.50,1.1,1.8,false},
        {"Dragster",S::wagen_dragster,S::engine_v8,.40,.80,.50,1.35,true},{"Tuktuk",S::wagen_tuktuk,S::engine_small,.24,.50,.55,1.05,true},
        {"Kampeerbus",S::wagen_busje,S::engine_small,.24,.46,.45,.90,true},{"Treintje",S::wagen_stoomtrein,S::engine_truck,.22,.50,.5,1.2,false},
        {"Mijntruck",S::wagen_mijntruck,S::engine_truck,.40,.70,.5,.85,true},{"Maaidorser",S::wagen_maaidorser,S::engine_truck,.36,.60,.75,1.05,true},
        {"Bank",S::engine_electric,S::engine_electric,.06,.28,.7,1.3,false},{"Winkelwagen",S::wagen_bed_rammel,S::road_roll,.0,.58,1.1,1.8,false},
        {"Schoen",S::wind_fast,S::wind_fast,.0,.10,.8,1.,false},{"Skippybal",S::wind_fast,S::wind_fast,.0,.10,.8,1.,false},
        {"Monowiel",S::wagen_monowiel,S::engine_motocross,.24,.56,.6,1.4,true},{"Hamsterbal",S::road_roll,S::road_roll,.0,.34,.5,.9,false},
        {"Zeilwagen",S::wagen_zeil_wapper,S::wind_gusts,.12,.44,.8,1.2,false},{"Bobslee",S::wagen_bobslee,S::road_roll,.0,.66,1.1,1.9,false},
        {"Hondenslee",S::wagen_slee_glij,S::road_roll,.0,.40,1.2,1.7,false},{"Pistenbully",S::wagen_pistenbully,S::engine_truck,.34,.56,.7,1.,true},
        {"Zwaan",S::wagen_zwaan_trap,S::splash_small,.0,.30,.8,1.2,false},{"Kajak",S::wagen_peddel,S::splash_small,.0,.34,.8,1.3,false},
        {"Catamaran",S::wagen_zeil_wapper,S::wind_gusts,.12,.44,.8,1.2,false},{"Vleugelboot",S::wagen_vleugelboot,S::boat_motor,.24,.50,.7,1.5,false},
        {"Moerasboot",S::wagen_moerasboot,S::plane_prop,.36,.62,.8,1.25,false},{"Sleepboot",S::wagen_sleepboot,S::boat_motor,.34,.52,.35,.7,false},
        {"Vikingschip",S::wagen_viking_riem,S::splash_small,.0,.34,.7,1.,false},{"Surfplank",S::wagen_surf_golf,S::slide_water,.10,.5,.8,1.2,false},
        {"Zweefvliegtuig",S::wagen_zweef,S::wind_fast,.12,.5,.7,1.1,false},{"Deltavlieger",S::wagen_zweef,S::wind_fast,.12,.46,.8,1.2,false},
        {"Gyrocopter",S::plane_prop,S::plane_prop,.30,.48,.95,1.4,false},{"Stuntjet",S::jet_engine,S::jet_engine,.36,.62,.8,1.25,false},
        {"Luchtschip",S::wagen_luchtschip,S::lift_hum,.16,.30,.6,.9,false},{"Jetpack",S::wagen_jetpack,S::jet_engine,.28,.50,1.2,1.6,false},
        {"Drone",S::wagen_drone,S::heli_rotor,.24,.44,1.5,2.,false},{"Schotel",S::wagen_ufo_zoem,S::lift_hum,.26,.44,.7,1.5,false}};
    for(const FTone& T:Tones) if(Same(Type,T.Id)) {
        const S Which=Sounds.Has(T.Own)?T.Own:T.Else;
        const double Up=T.bRevs?FMath::Clamp(Revs,0.,1.):Pace,Work=T.bRevs?FMath::Clamp(.35*Up+.65*Gas,0.,1.):FMath::Clamp(Pace*1.25,0.,1.);
        const double Loud=T.Low+(T.High-T.Low)*Work;
        // What only rolls or glides says nothing in the air.
        const bool Rolls=T.Low<=0. && Type.kind==Kind::Car && Game.airborne;
        if(Loud*Gain>.004 && !Rolls) Sounds.Hold(Which,Loud*Gain,(T.Slow+(T.Fast-T.Slow)*Up)*Tone);
        return true;
    }
    return false;
}

// On the turntable: it drives in with everything turning, and every few seconds it shows what it can do.
void AIslandPilot::WagenHall(FRig& R,double Speed,double Since,double Dt)
{
    auto& W=R.Wagen;
    if(!W.Tilt || !W.Row) return;
    const wagen::Row& Row=*W.Row;
    const double Turn=FMath::Fmod(Since,7.),U=Since>1.2 && Turn>1.2?(Turn-1.2)/FMath::Clamp(Row.deed.secs,1.,3.6):-1.;
    WagenAbroad(R,Speed,0.,Dt,U<=1.?U:-1.);
    W.Tilt->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    W.Tilt->SetRelativeScale3D(FVector(1.));
    // The front wheels look round a little, as somebody does who shows off his car.
    const int Cars=Row.train?Row.train:FMath::Min(2,Row.deed.calls);
    for(int k=0;k<W.Train.Num();k++) if(auto* Car=W.Train[k]) {
        if(Car->IsVisible()!=(k<Cars)) Car->SetVisibility(k<Cars,true);
        Pose Stage0; Stage0.z=0.;                                    // on the stage, not at the height of the island: they hung three metres up
        const wagen::Wagon At=wagen::Straight(Row,Stage0,k);
        Car->SetRelativeLocationAndRotation(FVector(At.x,At.y,At.z)*100.,FRotator::ZeroRotator);
    }
    StretchWagen(R);
    W.Cars=-1; W.bStill=false;
}
