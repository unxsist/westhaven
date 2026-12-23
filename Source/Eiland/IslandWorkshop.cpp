#include "IslandGame.h"
#include "IslandWorkshop.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

// What moves on the work machines and in the sand yards. The simulation (IslandWork.cpp) knows where the bucket, the
// hook and the bins are; here the arms are bent so that they get there. Nothing is made while he plays.
using namespace island;

namespace workshop
{
inline void Set(USceneComponent* C,const FVector& Metres,const FRotator& Turn)
{
    if(C) C->SetRelativeLocationAndRotation(Metres*100.,Turn);
}
inline double Deg(double A) { return FMath::RadiansToDegrees(A); }
// A place on a part that lies in the plane of the arm: the part stands at `From` and points up by `Angle`.
inline FVector2D Eye(const FVector2D& From,double Angle,double X,double Z)
{
    const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
    return {From.X+X*C-Z*S,From.Y+X*S+Z*C};
}
// A ram between two eyes: the barrel at one and the rod at the other. Both lie along the line between them.
inline void Ram(USceneComponent* Barrel,USceneComponent* Rod,const FVector2D& A,const FVector2D& B,double Aside,double Long)
{
    const FVector2D D=B-A;
    const double Pitch=Deg(FMath::Atan2(D.Y,D.X)),Size=D.Size();
    Set(Barrel,{A.X,Aside,A.Y},FRotator(Pitch,0.,0.)); Set(Rod,{B.X,Aside,B.Y},FRotator(Pitch+180.,0.,0.));
    if(Barrel) Barrel->SetRelativeScale3D(FVector(FMath::Min(1.,Size/(Long+.05)),1.,1.));
    if(Rod) Rod->SetRelativeScale3D(FVector(FMath::Min(1.,Size/(Long+.05)),1.,1.));
}
inline void Seen(USceneComponent* C,bool bOn,bool bAll=false) { if(C && C->IsVisible()!=bOn) C->SetVisibility(bOn,bAll); }
}
using namespace workshop;

// One link of a track, round the two wheels of it: `Part` runs from 0 to 1 and over.
FTransform AIslandPilot::ShoePlace(double Part)
{
    constexpr double R=.5,X=2.;
    const double Per=2.*PI*R+4.*X;
    double D=FMath::Frac(Part)*Per,Px,Pz,A;
    if(D<2.*X) { Px=-X+D; Pz=0.; A=0.; }
    else if(D<2.*X+PI*R) { A=(D-2.*X)/R; Px=X+R*FMath::Sin(A); Pz=R-R*FMath::Cos(A); }
    else if(D<4.*X+PI*R) { A=PI; Px=X-(D-2.*X-PI*R); Pz=2.*R; }
    else { const double T=(D-4.*X-PI*R)/R; A=PI+T; Px=-X-R*FMath::Sin(T); Pz=R+R*FMath::Cos(T); }
    return FTransform(FRotator(Deg(A),0.,0.),FVector(Px,0.,Pz+.06*FMath::Cos(A))*100.);
}

// The arms of one machine. `Slot` is its place in the fleet, or -1 for one that stands in the garage.
void AIslandPilot::PoseMachine(FRig& R,int Slot,double Dt)
{
    const Work& W=Game.yards;
    const auto Kind=Work::Machine(R.Kind);
    const bool Mine=Slot>=0 && W.arm.ride==Slot && W.arm.kind==Kind;
    auto& L=R.Limb;
    if(Kind==Work::Digger && Slot>=0) {
        // The tracks run as far as the ground goes by under each of them.
        const Pose& V=Game.fleet[Slot];
        const FVector2D Here(V.x,V.y),Went=Here-R.CrawlAt;
        const double Spun=Wrap(V.yaw-R.CrawlYaw);
        if(R.bPosed && Went.SizeSquared()<9. && (Went.SizeSquared()>1.e-8 || FMath::Abs(Spun)>1.e-5)) for(int k=0;k<2;k++) {
            const double On=Went.X*FMath::Cos(V.yaw)+Went.Y*FMath::Sin(V.yaw)+(k?-1.3:1.3)*Spun;
            R.Crawl[k]=FMath::Frac(R.Crawl[k]-On/(2.*PI*.5+8.)+4.);
            if(!R.Chain[k]) continue;
            static TArray<FTransform> Now;
            Now.SetNum(ShoeCount);
            for(int i=0;i<ShoeCount;i++) Now[i]=ShoePlace(double(i)/ShoeCount+R.Crawl[k]);
            R.Chain[k]->BatchUpdateInstancesTransforms(0,Now,false,true,true);
        }
        R.CrawlAt=Here; R.CrawlYaw=V.yaw;
    }
    if(!Mine && R.bPosed && !R.bWorked) return;             // it stands as it stood
    R.bPosed=true; R.bWorked=Mine;
    Work::Arm A;
    if(Mine) A=W.arm; else Work::Rest(Kind,A);
    if(Slot<0) {                                            // on the stage in the garage: folded, so that all of it is in the picture
        if(Kind==Work::Digger) { A.r=4.5; A.z=1.35; }
        else if(Kind==Work::Crane) { A.r=6.; A.high=4.7; A.z=3.5; }
    }
    switch(Kind) {
    case Work::Digger: {
        const auto Bones=Work::Bend(A.r,A.z);
        constexpr double Y=.05;
        // Nothing in reach: it shakes its head.
        const double No=A.shrug>0.?.09*FMath::Sin(A.shrug*24.)*A.shrug:0.;
        Set(L[limb::House],{0.,0.,rig::Turn},FRotator(0.,Deg(A.yaw+No),0.));
        const FVector2D Foot(rig::FootX,rig::FootZ-rig::Turn),Tip=Eye(Foot,Bones.boom,rig::Boom,0.),Pin=Eye(Tip,Bones.stick,rig::Stick,0.);
        Set(L[limb::Boom],{Foot.X,Y,Foot.Y},FRotator(Deg(Bones.boom),0.,0.));
        Set(L[limb::Stick],{Tip.X,Y,Tip.Y},FRotator(Deg(Bones.stick),0.,0.));
        Set(L[limb::Bucket],{Pin.X,Y,Pin.Y},FRotator(Deg(A.curl),0.,0.));
        if(auto* S=L[limb::Load]) {
            const double Full=FMath::Clamp(A.sand/rig::Bucket,0.,1.);
            Seen(S,Full>.02);
            S->SetRelativeScale3D(FVector(.55+.45*Full,.8+.2*Full,.25+.75*Full));
        }
        for(int k=0;k<2;k++) Ram(L[limb::RamL+k*2],L[limb::RodL+k*2],{1.08,.42},Eye(Foot,Bones.boom,2.15,.42),Y+(k?.27:-.27),1.62);
        Ram(L[limb::RamS],L[limb::RodS],Eye(Foot,Bones.boom,2.72,1.33),Eye(Tip,Bones.stick,-.74,.2),Y,1.62);
        // Two links between the stick and the bucket; the ram pushes on the pin they share.
        const FVector2D P=Eye(Tip,Bones.stick,2.35,.04),Q=Eye(Pin,A.curl,.26,.22),Mid=(P+Q)*.5,D=Q-P;
        const double Half=FMath::Min(D.Size()*.5,.439),High=FMath::Sqrt(FMath::Max(0.,.44*.44-Half*Half));
        FVector2D Up(-D.Y,D.X); Up=Up.GetSafeNormal();
        const FVector2D Over=Eye(Tip,Bones.stick,1.6,.6)-Mid;
        if((Up|Over)<0.) Up=-Up;
        const FVector2D Joint=Mid+Up*High;
        Set(L[limb::LinkA],{P.X,Y,P.Y},FRotator(Deg(FMath::Atan2(Joint.Y-P.Y,Joint.X-P.X)),0.,0.));
        Set(L[limb::LinkB],{Q.X,Y,Q.Y},FRotator(Deg(FMath::Atan2(Joint.Y-Q.Y,Joint.X-Q.X)),0.,0.));
        Ram(L[limb::RamB],L[limb::RodB],Eye(Tip,Bones.stick,.55,.46),Joint,Y,1.25);
        break;
    }
    case Work::Garbage: {
        Set(L[limb::Lid],{.6-1.75*A.lid,0.,3.42+.05*FMath::Sin(A.lid*PI)},FRotator::ZeroRotator);
        Set(L[limb::Tail],{-3.3,0.,3.4},FRotator(-92.*A.tail,0.,0.));
        for(int k=0;k<2;k++) {
            const bool On=Mine && (A.side>0.)==(k==1);
            const double Out=On?A.out:1.75,Lift=On?A.lift:rig::ArmLow,Aim=On?A.aim:0.,Tip2=On?A.tip:0.,Grip=On?A.grip:0.;
            // From the rails to the middle of the bin.
            constexpr double Rail=1.15;
            const double Tx=FMath::Sin(Aim)*Out,Ty=FMath::Cos(Aim)*Out-Rail,Far=FMath::Max(.2,FMath::Sqrt(Tx*Tx+Ty*Ty)),Swing=Out>1.8?FMath::Atan2(Tx,Ty):0.;
            const double Reach=Out>1.8?Far:Out-Rail;
            Set(L[limb::SlideL+k],{0.,Rail,Lift},FRotator(0.,-Deg(Swing),0.));
            Set(L[limb::CarryL+k],FVector::ZeroVector,FRotator(0.,0.,-Deg(Tip2)));
            // The beam goes from inside its sleeve to the hand, however far that is.
            if(auto* Beam=L[limb::BeamL+k]) {
                const double Long=FMath::Max(.5,Reach-1.)/1.6;
                Set(Beam,{0.,Reach-.66-.6*Long,0.},FRotator::ZeroRotator);
                Beam->SetRelativeScale3D(FVector(1.,Long,1.));
            }
            Set(L[limb::HandL+k],{0.,Reach,0.},FRotator::ZeroRotator);
            for(int j=0;j<2;j++) Set(L[limb::FingerA+k*2+j],{j?.39:-.39,-.6,0.},FRotator(0.,(j?-1.:1.)*34.*(1.-Grip),0.));
        }
        break;
    }
    case Work::Crane: {
        const auto Mast=Work::Raise(A.r,A.high);
        const double No=A.shrug>0.?.05*FMath::Sin(A.shrug*20.)*A.shrug:0.;
        Set(L[limb::Turn],{rig::RingX,0.,1.6},FRotator(0.,Deg(A.yaw+No),0.));
        const FVector2D Pin(rig::MastX,rig::MastZ-1.6);
        const FRotator Up(Deg(Mast.angle),0.,0.);
        const FVector2D B2=Eye(Pin,Mast.angle,rig::Section+Mast.slide,0.),B3=Eye(Pin,Mast.angle,rig::Section+2.*Mast.slide,0.);
        Set(L[limb::Boom1],{Pin.X,0.,Pin.Y},Up); Set(L[limb::Boom2],{B2.X,0.,B2.Y},Up); Set(L[limb::Boom3],{B3.X,0.,B3.Y},Up);
        Ram(L[limb::Luff],L[limb::LuffRod],{.62,.42},Eye(Pin,Mast.angle,2.35,-.5),0.,1.62);
        for(int k=0;k<4;k++) {
            const bool Right=k%2!=0; const double X=k<2?2.02:-4.1,S=Right?1.:-1.;
            const double Slide=FMath::SmoothStep(0.,.65,A.legs),Down=FMath::SmoothStep(.55,1.,A.legs);
            Set(L[limb::Leg0+k],{X,S*(1.1+1.2*Slide),.89},FRotator(0.,Right?0.:180.,0.));
            Set(L[limb::Foot0+k],{X,S*(1.1+1.2*Slide),.98-.35*Down},FRotator::ZeroRotator);
        }
        // The hook hangs where the simulation has it. Everything below the top of the boom is placed in the world.
        auto* Head=L[limb::Boom3];
        if(!Head || !L[limb::Hook]) break;
        const FVector Top=Head->GetComponentTransform().TransformPosition(FVector(95.,0.,-42.));
        FVector At=Top-FVector(0.,0.,FMath::Max(.5,A.high-A.z)*100.);
        if(Mine && Slot>=0) { const body::Vec H=W.Pin(Game.fleet[Slot]); At=FVector(H.x,H.y,H.z)*100.; }
        const double Turn=Head->GetComponentRotation().Yaw;
        const FVector Way=(Top-At).GetSafeNormal(),Side=FRotator(0.,Turn,0.).RotateVector(FVector(0.,1.,0.));
        const FRotator Hang=FRotationMatrix::MakeFromZY(Way,Side).Rotator();
        L[limb::Hook]->SetWorldLocationAndRotation(At,Hang);
        for(int k=0;k<2;k++) if(auto* Line=L[limb::RopeA+k]) {
            Line->SetWorldLocationAndRotation(Top+Side*(k?9.:-9.),Hang);
            Line->SetRelativeScale3D(FVector(1.,1.,FMath::Max(.05,FVector::Dist(Top,At)*.01)));
        }
        // Four bands from the hook to the corners of the load.
        const bool Holds=Mine && A.held>=0 && A.held<int(W.cargo.size());
        for(int k=0;k<4;k++) if(auto* Band=L[limb::Sling0+k]) {
            Seen(Band,Holds);
            if(!Holds) continue;
            const auto& C=W.cargo[size_t(A.held)];
            const body::Vec Size=Work::Half(C.kind);
            const bool Small=C.kind==Work::Bell;
            const FQuat Q(C.q.x,C.q.y,C.q.z,C.q.w);
            const FVector Corner=FVector(C.x.x,C.x.y,C.x.z)*100.+Q.RotateVector(FVector((k&1?1.:-1.)*Size.x*(Small?.12:.92),(k&2?1.:-1.)*Size.y*(Small?.12:.88),Size.z*(C.kind==Work::Pipes?.6:.99))*100.);
            const FVector Ring=At-Way*(rig::Hook-.02)*100.,Line=Ring-Corner;
            Band->SetWorldLocationAndRotation(Ring,FRotationMatrix::MakeFromZ(Line.GetSafeNormal()).Rotator());
            Band->SetRelativeScale3D(FVector(1.,1.,Line.Size()*.01));
        }
        break;
    }
    case Work::Farm: {
        const Pose& V=Game.fleet[FMath::Max(0,Slot)];
        const double Up=1.-FMath::SmoothStep(0.,1.,A.plough),Shake=Mine && A.plough>.6?.012*FMath::Sin(Game.time*31.)*FMath::Min(1.,FMath::Abs(V.speed)/3.):0.;
        Set(L[limb::Plough],{-.5*ModelAt(R.Model).wheelbase,0.,.34*Up+Shake},FRotator(-7.*Up,0.,0.));
        // With the cart behind it the plough stays at home.
        Seen(L[limb::Plough],!(Game.yards.cart.on && Slot==Game.yards.arm.ride));
        break;
    }
    default: break;
    }
}

void AIslandPilot::UpdateWork(double Dt)
{
    auto& V=Workshop;
    Work& W=Game.yards;
    if(!V.Cargo.Num()) return;
    const FVector Sight=Camera->GetComponentLocation()*.01;
    const double T=Game.time;
    const auto Away=[&](double X,double Y) { return FMath::Sqrt(FMath::Square(Sight.X-X)+FMath::Square(Sight.Y-Y)); };
    const Work::Task& Job=W.task;
    Waypoint Goal{}; double Reach=0.;
    const bool Led=W.Goal(Game,Goal,Reach);
    for(int i=0;i<Work::Sites;i++) {
        auto& S=W.sites[size_t(i)];
        auto& Y=V.Sites[i];
        const double Far=Away(S.pit.x+16.,S.pit.y+16.);
        const bool Near=Far<420.;
        // The sand is drawn anew when it moved: at most thirty times a second, and only when he can see it.
        Y.Wait-=Dt;
        if(Y.Sand && Y.Stamp!=S.pit.stamp && (Dt==0. || (Near && Y.Wait<=0.))) {
            constexpr int Side=Work::Side;
            Y.Stamp=S.pit.stamp; Y.Wait=Far<60.?.033:.2;
            const auto& H=S.pit.h;
            for(int k=0;k<Side*Side;k++) Y.P[k].Z=(Y.Base[k]+H[size_t(k)])*100.;
            // Round the basin of the pool the sand stays under its edge.
            if(S.pool>=.5) for(int y=1;y<Side-1;y++) for(int x=1;x<Side-1;x++)
                if(S.pit.Hole(S.pit.x+x*Work::Cell,S.pit.y+y*Work::Cell,.36)) Y.P[y*Side+x].Z=(Y.Base[y*Side+x]-1.5)*100.;
            for(int y=1;y<Side-1;y++) for(int x=1;x<Side-1;x++) {
                const int k=y*Side+x;
                const FVector N(H[size_t(k-1)]-H[size_t(k+1)],H[size_t(k-Side)]-H[size_t(k+Side)],2.*Work::Cell);
                Y.N[k]=N.GetUnsafeNormal();
            }
            Y.Sand->UpdateMeshSection_LinearColor(0,Y.P,Y.N,Y.UV,Y.C,TArray<FProcMeshTangent>());
        }
        if(!Near && Dt>0.) continue;
        // The pool: it comes up out of the ground, and then it fills.
        const bool Dug=S.pool>0.;
        if(Dug!=Y.bPool) { Y.bPool=Dug; Seen(Y.Pool,Dug,true); if(Y.Pool) Y.Pool->SetVisibility(Dug,true); if(Y.Stakes) Y.Stakes->SetVisibility(!Dug,true); }
        if(Dug) {
            const double In=FMath::SmoothStep(0.,1.,FMath::Min(1.,S.pool)),Full=FMath::Clamp(S.pool-1.,0.,1.);
            Y.Pool->SetRelativeScale3D(FVector(1.,1.,FMath::Max(.02,In)));
            Seen(Y.Water,Full>.01);
            const FVector At=Y.Water->GetRelativeLocation();
            Y.Water->SetRelativeLocation(FVector(At.X,At.Y,(Ground-.98+.84*Full)*100.));
        } else Seen(Y.Water,false);
        // The lorries.
        for(int Which=0;Which<2;Which++) {
            const auto& L=Which?S.flat:S.lorry;
            auto& R=Y.Lorries[Which];
            if(!R.Root) continue;
            R.Root->SetRelativeLocationAndRotation(FVector(L.p.x,L.p.y,Ground+.03)*100.,FRotator(0.,Deg(L.p.yaw),0.));
            R.Body->SetRelativeLocation(R.Rest-FVector(0.,0.,5.*L.sink));
            double Ahead; Work::RoundAt(L.s+4.5,Which>0,&Ahead);
            const double Steer=L.go?FMath::Clamp(Deg(Wrap(Ahead-L.p.yaw)),-32.,32.):0.;
            for(int j=0;j<6;j++) if(R.Axle[j]) R.Axle[j]->SetRelativeRotation(FRotator(-Deg(L.wheel/.55),j<2?Steer:0.,0.));
            auto& K=R.Limb;
            if(!K[limb::Bed]) continue;
            const bool Tips=L.go && !L.stopped && L.v<.01 && L.sand>0. && L.wait>.2;
            Y.Tilt+=((Tips?1.:0.)-Y.Tilt)*(1.-FMath::Exp(-Dt*4.));
            K[limb::Bed]->SetRelativeRotation(FRotator(19.*Y.Tilt,0.,0.));
            if(K[limb::Gate]) K[limb::Gate]->SetRelativeRotation(FRotator(-46.*Y.Tilt,0.,0.));
            if(K[limb::Sand]) { const double F=FMath::Clamp(L.sand/(3.*rig::Bucket),0.,1.); Seen(K[limb::Sand],F>.02); K[limb::Sand]->SetRelativeScale3D(FVector(1.,1.,.1+.9*F)); }
        }
        // The ring on the ground: here he does best to stand.
        if(Y.Ring) {
            const bool On=Led && Job.site==i && FMath::Abs(Goal.x-S.pit.x-16.)<30. && FMath::Abs(Goal.y-S.pit.y-16.)<30.;
            Seen(Y.Ring,On);
            if(On) {
                Y.Ring->SetRelativeLocationAndRotation(FVector(Goal.x,Goal.y,FMath::Max(Ground,Game.Floor(Goal.x,Goal.y,Ground+1.))+.06)*100.,FRotator(0.,T*40.,0.));
                Y.Ring->SetRelativeScale3D(FVector(2.2+.18*FMath::Sin(T*4.)));
            }
        }
    }
    // What hangs, lies and rides along.
    for(int k=0;k<V.Cargo.Num();k++) if(auto* C=V.Cargo[k]) {
        const auto& Each=W.cargo[size_t(k)];
        const bool On=Each.state!=Work::Cargo::Away;
        Seen(C,On);
        if(!On) continue;
        const FTransform At(FQuat(Each.q.x,Each.q.y,Each.q.z,Each.q.w),FVector(Each.x.x,Each.x.y,Each.x.z)*100.,FVector(FMath::Max(.05,Each.pop*(1.+.22*FMath::Sin(Each.pop*PI)))));
        if(!At.Equals(C->GetRelativeTransform(),1.e-3)) C->SetRelativeTransform(At);
    }
    // The bins: the one he holds goes along with the hand, and is put back where it was.
    const int Held=W.arm.kind==Work::Garbage?W.arm.held:-1;
    const FRig* Truck=Held>=0?RigOf(W.arm.ride):nullptr;
    auto* Hand=Truck?Truck->Limb[W.arm.side>0.?limb::HandR:limb::HandL]:nullptr;
    if(Held!=V.Held) {
        if(V.Bins.IsValidIndex(V.Held) && V.Bins[V.Held]) V.Bins[V.Held]->SetRelativeTransform(V.Homes[V.Held]);
        V.Held=Hand && V.Bins.IsValidIndex(Held) && V.Bins[Held]?Held:-1;
        if(V.Held>=0) V.Grip=V.Homes[V.Held].GetRelativeTransform(FTransform(Hand->GetComponentQuat(),Hand->GetComponentLocation()));
    }
    for(int i=0;i<V.Bins.Num();i++) if(auto* B=V.Bins[i]) {
        const auto& State=W.bins[size_t(i)];
        if(i==V.Held && Hand) {
            // The hand is mirrored on the left; the bin is not.
            const FTransform Now(Hand->GetComponentQuat(),Hand->GetComponentLocation());
            B->SetWorldTransform(V.Grip*Now);
        } else if(State.wobble>0. && Dt>0.) {
            const double A=9.*State.wobble*FMath::Sin(State.wobble*22.);
            B->SetRelativeTransform(FTransform(FRotator(A,0.,0.))*V.Homes[i]);
        } else if(V.Wobbled==i) B->SetRelativeTransform(V.Homes[i]);
        if(State.wobble>0.) V.Wobbled=i;
        // A full one cannot quite shut its lid.
        if(auto* C=V.Caps[i]) {
            const double Open=i==V.Held?FMath::Max(State.lid*70.,W.arm.tip<.8?14.:0.):State.full?14.:0.;
            if(FMath::Abs(C->GetRelativeRotation().Pitch-Open)>.2) C->SetRelativeRotation(FRotator(Open,0.,0.));
        }
    }
    for(int i=0;i<V.Bags.Num();i++) if(auto* B=V.Bags[i]) {
        const auto& Each=W.bags[size_t(i)];
        const bool On=Each.life>0.;
        Seen(B,On);
        if(On) B->SetRelativeTransform(FTransform(FRotator(Each.vz!=0.?Deg(Each.turn):FMath::Min(75.,Deg(Each.turn)),Deg(Each.turn*1.7),0.),FVector(Each.x,Each.y,Each.z)*100.,FVector(FMath::Clamp(Each.life*2.,.2,1.))));
    }
    // The cart and the bales.
    if(V.Cart) {
        const auto& C=W.cart;
        if(C.on!=V.Cart->IsVisible()) V.Cart->SetVisibility(C.on,true);
        if(C.on) {
            V.Cart->SetRelativeTransform(FTransform(FRotator(0.,Deg(C.yaw),0.),FVector(C.x,C.y,Ground+C.dip)*100.,FVector(FMath::Max(.05,C.pop*(1.+.2*FMath::Sin(C.pop*PI))))));
            for(int k=0;k<2;k++) if(auto* Wheel=V.CartWheels[k]) Wheel->SetRelativeLocationAndRotation(FVector(0.,k?1.05:-1.05,.46-C.dip)*100.,FRotator(k?-Deg(C.wheel):Deg(C.wheel),k?0.:180.,0.));
        }
    }
    for(int k=0;k<V.Bales.Num();k++) if(auto* B=V.Bales[k]) {
        const auto& Each=W.bales[size_t(k)];
        const bool On=Each.state!=Work::Bale::Gone && (Each.state!=Work::Bale::Aboard || W.cart.on);
        Seen(B,On);
        if(!On) continue;
        const FTransform At(FQuat(Each.q.x,Each.q.y,Each.q.z,Each.q.w),FVector(Each.x.x,Each.x.y,Each.x.z)*100.,FVector(FMath::Max(.05,Each.pop*(1.+.22*FMath::Sin(Each.pop*PI)))));
        if(!At.Equals(B->GetRelativeTransform(),1.e-3)) B->SetRelativeTransform(At);
    }
    // Gulls come down behind the plough, and stay on the brown earth.
    if(Flock.Num()>=27) {
        const Pose& P=Game.Player();
        const bool Calls=W.arm.kind==Work::Farm && W.task.job==Work::Plough && W.turned>90, Lands=W.ready>=1. || W.task.cheer>0.;
        const FVector Behind(P.x-19.*FMath::Cos(P.yaw),P.y-19.*FMath::Sin(P.yaw),Ground);
        if(V.Gulls<=0.) V.Gull=Behind;
        V.Gulls=FMath::Clamp(V.Gulls+(Calls?Dt/8.:-Dt/6.),0.,1.);
        if(V.Gulls>0.) {
            V.Gull+=(Behind-V.Gull)*(1.-FMath::Exp(-Dt*1.3));
            V.Landed+=((Lands?1.:0.)-V.Landed)*(1.-FMath::Exp(-Dt*.9));
            for(int i=18;i<27;i++) {
                const int n=i-18;
                const double A=T*(.55+.05*(n%4))+n*2.4,R=3.2+FMath::Fmod(n*1.7,5.4),K=FMath::SmoothStep(0.,1.,FMath::Clamp(V.Gulls*1.5-.06*n,0.,1.));
                FVector At=V.Gull+FVector(R*FMath::Cos(A),R*FMath::Sin(A),2.6+(n%3)*1.5+.5*FMath::Sin(T*1.3+n));
                const FVector Spot(Work::FarmLeft+8.+FMath::Fmod(n*9.7,25.),Work::FarmTop+10.+FMath::Fmod(n*13.3,29.),Ground+.26+.05*FMath::Max(0.,FMath::Sin(T*3.1+n*2.)));
                At=FMath::Lerp(At,Spot,V.Landed);
                At=FMath::Lerp(V.Gull+FVector(70.*FMath::Cos(n*.35+2.),70.*FMath::Sin(n*.35+2.),40.),At,K);
                const double Beat2=FMath::Sin(T*(11.+n%3)+n)*(30.-28.*V.Landed*K);
                for(int k=0;k<2;k++) Blades[i*2+k]->SetRelativeRotation(FRotator(0.,0.,(k?1.:-1.)*(Beat2-4.-14.*V.Landed*K)));
                Flock[i]->SetRelativeLocationAndRotation(At*100.,FRotator(0.,Deg(A)+90.,(1.-V.Landed)*12.));
            }
        }
    }
    // The field: each square turns over as the plough goes by.
    if(V.Furrows && V.SoilStamp!=W.soilStamp) {
        const bool Any=W.turned>0;
        Seen(V.Furrows,Any);
        bool Dirty=false;
        V.SoilStamp=W.soilStamp;
        for(int k=0;k<V.Soil.Num();k++) if(V.Soil[k]!=W.soil[size_t(k)]) {
            V.Soil[k]=W.soil[size_t(k)];
            const double X=Work::FarmLeft+k%Work::RowsX+.5,Z=Ground+(V.Soil[k]?.0:-.6);
            V.Furrows->UpdateInstanceTransform(k,FTransform(FRotator(0.,k*7%2?180.:0.,0.),FVector(X,Work::FarmTop+k/Work::RowsX+.5,Z)*100.),false,false,true);
            if(V.Straw) V.Straw->UpdateInstanceTransform(k,FTransform(FRotator(0.,k*7%2?180.:0.,0.),FVector(X,Work::FarmTop+k/Work::RowsX+.5,Ground-(V.Soil[k]?.6:0.))*100.),false,false,true);
            Dirty=true;
        }
        if(Dirty) { V.Furrows->MarkRenderInstancesDirty(); if(V.Straw) V.Straw->MarkRenderInstancesDirty(); }
    }
    if(Dt>0.) WorkEffects(Dt);
}

// Dust, sand, sparks and sounds, from what happened in the last step.
void AIslandPilot::WorkEffects(double Dt)
{
    using E=Work::Event;
    Work& W=Game.yards;
    auto& Fx=Effects;
    auto& Luck=Fx.Random;
    const FVector Sight=Camera->GetComponentLocation()*.01;
    const FLinearColor Sand(.74f,.56f,.3f,.85f),Dust(.7f,.58f,.4f,.3f),Paper(.9f,.92f,.94f,.75f);
    const auto Loud=[&](const FVector& At) { return FMath::Clamp(1.25-FVector::Dist(At,Sight)/95.,0.,1.); };
    const auto Pan=[&](const FVector& At) { return FMath::Clamp((At.Y-Sight.Y)*FMath::Cos(ViewYaw)-(At.X-Sight.X)*FMath::Sin(ViewYaw),-30.,30.)/40.; };
    const bool Fresh=Workshop.Beat!=W.beat;
    Workshop.Beat=W.beat;
    if(Fresh) for(const E& N:W.events) {
        const FVector At(N.x,N.y,N.z);
        if(FVector::DistSquared(At,Sight)>200.*200.) continue;
        const double K=Loud(At),Side=Pan(At);
        switch(N.type) {
        case E::Dig:
            for(int i=0;i<3;i++) Fx.Emit(At+FVector(Luck.FRandRange(-.7f,.7f),Luck.FRandRange(-.7f,.7f),.15),FVector(Luck.FRandRange(-1.f,1.f),Luck.FRandRange(-1.f,1.f),Luck.FRandRange(.6f,2.f)),Sand,EIslandMask::Spray,.55,.16,.25,7.);
            Fx.Emit(At,FVector(0.,0.,.5),Dust,EIslandMask::Smoke,1.3,.5,.9,-.1,.4);
            if(Workshop.Crunch<=0.) { Workshop.Crunch=.34; if(Sounds.Has(ESound::schep)) Sounds.Play(ESound::schep,.55*K*N.power,Side,Luck.FRandRange(.9f,1.1f)); else Sounds.Play(ESound::debris_patter,.34*K*N.power,Side,Luck.FRandRange(.62f,.78f)); }
            break;
        case E::Pour:
            for(int i=0;i<4;i++) Fx.Emit(At+FVector(Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.2f,.3f)),FVector(Luck.FRandRange(-.4f,.4f),Luck.FRandRange(-.4f,.4f),-1.5),Sand,EIslandMask::Spray,.62,.2,.16,8.5);
            if(Luck.FRand()<.35f) Fx.Emit(At-FVector(0.,0.,1.4),FVector(Luck.FRandRange(-.6f,.6f),Luck.FRandRange(-.6f,.6f),.5),Dust,EIslandMask::Smoke,1.5,.5,1.,-.1,.4);
            if(Workshop.Crunch<=0.) { Workshop.Crunch=.3; if(Sounds.Has(ESound::stort)) Sounds.Linger(ESound::stort,.55*K,.4); else Sounds.Play(ESound::debris_patter,.4*K,Side,Luck.FRandRange(.5f,.62f)); }
            break;
        case E::Clang: Sounds.Play(N.power>2.?ESound::church_bell:ESound::metal_clank,(N.power>2.?.6:.5)*K,Side,N.power>2.?1.2:.6); if(N.power<=2.) Sounds.Play(ESound::landing_thud,.45*K,Side,.8); break;
        case E::Hook: Sounds.Play(ESound::metal_clank,.42*K,Side,.95); break;
        case E::Drop: Sounds.Play(ESound::landing_thud,.5*K*N.power,Side,N.power<.6?1.3:.78);
            if(N.power>.6) for(int i=0;i<10;i++) { const double A=i*.628; Fx.Emit(At-FVector(0.,0.,.8),FVector(FMath::Cos(A)*2.2,FMath::Sin(A)*2.2,.3),Dust,EIslandMask::Smoke,1.1,.35,.9,-.05,.5); }
            break;
        case E::Grab: Sounds.Play(ESound::metal_clank,.3*K,Side,1.35); break;
        case E::Shake: Sounds.Play(ESound::crash_boxes,.3*K,Side,1.25); Sounds.Play(ESound::glass_smash,.06*K,Side,.8);
            for(int i=0;i<9;i++) Fx.Emit(At+FVector(Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.5f,.5f),.3),FVector(Luck.FRandRange(-1.4f,1.4f),Luck.FRandRange(-1.4f,1.4f),Luck.FRandRange(1.f,2.6f)),Paper,EIslandMask::Paper,1.2,.07,0.,5.,6.);
            break;
        case E::Lid: Sounds.Play(ESound::door_slide,.3*K,Side,.8*N.power); break;
        case E::Horn: Sounds.Play(ESound::horn_truck,.3*K,Side,1.08); break;
        case E::Full: Sounds.Play(ESound::whoosh,.4*K,Side,.8); break;
        case E::Fill:
            if(Workshop.Crunch<=0.) { Workshop.Crunch=.5; Sounds.Play(ESound::water_hose,.2*K,Side,.9); }
            for(int i=0;i<2;i++) Fx.Emit(At+FVector(0.,0.,.5),FVector(Luck.FRandRange(1.2f,2.2f),Luck.FRandRange(-.4f,.4f),1.),FLinearColor(.75f,.9f,1.f,.8f),EIslandMask::Spray,.7,.14,.3,6.);
            break;
        case E::Motor: Workshop.Motor=FMath::Max(Workshop.Motor,.9); break;
        case E::Puff:
            for(int i=0;i<14;i++) { const FVector Way=Luck.VRand(); Fx.Emit(At+Way*.5,Way*2.6,FLinearColor(1.f,1.f,1.f,.45f),EIslandMask::Smoke,.8,.35*N.power*.6,1.,0.,.6); }
            Sounds.Play(ESound::pop,.25*K,Side); break;
        case E::Straw: {
            const FLinearColor Hay(.86f,.68f,.26f,.9f);
            for(int i=0;i<int(14*N.power);i++) { const FVector Way=Luck.VRand(); Fx.Emit(At+Way*.55,Way*1.7+FVector(0.,0.,1.3),Hay,EIslandMask::Paper,1.1,.035,.05,3.,.5); }
            for(int i=0;i<5;i++) { const FVector Way=Luck.VRand(); Fx.Emit(At+Way*.4,Way*1.1,FLinearColor(.8f,.68f,.42f,.3f),EIslandMask::Smoke,1.,.4,.8,-.05,.5); }
            Sounds.Play(ESound::landing_thud,.4*K*N.power,Side,N.power<.9?1.15:1.4);
            break;
        }
        case E::No: Sounds.Play(ESound::boing,.22*K,Side,.8); break;
        case E::Done: {
            // Like every call: a sign with stars, coins, a cheer and confetti.
            if(bStory) Saga.Earn(6+2*W.task.medals);
            Sounds.Play(ESound::fanfare_hero,.55); Sounds.Play(ESound::kids_yay,.5); Sounds.Play(ESound::crowd_cheer,.3);
            Lore.Confetti=FMath::Max(Lore.Confetti,1.4); Lore.Cheered++;
            static const TCHAR* Lines[]={TEXT(""),TEXT("werk_zand_klaar"),TEXT("werk_zwembad_klaar"),TEXT("werk_laad_klaar"),TEXT("werk_toren_klaar"),TEXT("werk_bakken_klaar"),TEXT("werk_ploeg_klaar"),TEXT("werk_balen_klaar")};
            if(int(N.power)==Work::Hay) Sounds.Play(ESound::cow_moo,.5);
            Voice.Say(Lines[FMath::Clamp(int(N.power),0,7)],20.,4.);
            break;
        }
        case E::Begin: {
            Workshop.JobAge=0.;
            static const TCHAR* Lines[]={TEXT(""),TEXT("werk_zand"),TEXT("werk_zwembad"),TEXT("werk_laad"),TEXT("werk_toren"),TEXT("werk_bakken"),TEXT("werk_ploeg"),TEXT("werk_balen")};
            Workshop.Line=Lines[FMath::Clamp(int(N.power),0,7)];
            break;
        }
        default: break;
        }
    }
    Workshop.Crunch-=Dt; Workshop.JobAge+=Dt;
    // One spoken line when a job begins, and only for jobs he has not finished yet.
    if(!Workshop.Line.IsNone() && Workshop.JobAge>1.2) {
        if(W.finished[W.task.job]<2) Voice.Say(Workshop.Line,240.,8.);
        Workshop.Line=NAME_None;
    }
    // The garbage truck is full: there is one thing left to do.
    const bool Laden=W.arm.kind==Work::Farm && W.task.job==Work::Hay && W.cart.on && W.Held()>=W.task.need;
    const bool Full=W.Claims(Game) && (Laden || (W.arm.kind==Work::Garbage && W.task.job==Work::Bins && W.arm.load>=W.task.need));
    if(Full && !Workshop.bFull && W.finished[W.task.job]<2) Voice.Say(Laden?TEXT("werk_koeien"):TEXT("werk_storten"),240.,8.);
    Workshop.bFull=Full;
    // Somebody calls out the first time that he comes by on foot, once in a session and never again after his first job.
    if(Game.active==Foot && Game.call.stage==0 && bStory) {
        int Ever=0; for(int Each:W.finished) Ever+=Each;
        const auto& P=Game.Player();
        if(!Ever) for(const auto& Each:Workshop.Askers) if(FVector::DistSquared(Each.Head,FVector(P.x,P.y,P.z+1.6))<16.*16.) Voice.Once(TEXT("werk_hallo"),4.);
    }
    for(int i=0;i<Work::Sites;i++) {
        const auto& S=W.sites[size_t(i)];
        const FVector At(S.pit.x+Work::HeapX+1.1,S.pit.y+Work::HeapY,Ground+6.2);
        if(S.pouring<=0. || FVector::DistSquared(At,Sight)>130.*130.) continue;
        Workshop.Rain+=Dt;
        while(Workshop.Rain>.02) { Workshop.Rain-=.02; Fx.Emit(At+FVector(Luck.FRandRange(-.25f,.25f),Luck.FRandRange(-.35f,.35f),0.),FVector(-.7,0.,-1.),Sand,EIslandMask::Spray,.7,.17,.12,8.); }
    }
    const bool Moves=W.Busy() || (W.Claims(Game) && W.arm.kind==Work::Crane && W.arm.legs>.02 && W.arm.legs<.98);
    Workshop.Motor+=((Moves?1.:0.)-Workshop.Motor)*(1.-FMath::Exp(-Dt*(Moves?9.:4.)));
}

// The motor of the arm: it works harder while something moves. And the belt that brings the sand back.
void AIslandPilot::WorkHum()
{
    const Work& W=Game.yards;
    double Hum=Game.active!=Foot?.34*Workshop.Motor:0.,Pitch=W.arm.kind==Work::Crane?.85:1.15;
    const FVector Sight=Camera->GetComponentLocation()*.01;
    for(const auto& S:W.sites) if(S.pouring>0.) {
        const double K=.16*FMath::Clamp(1.2-FVector::Dist(FVector(S.pit.x+31.,S.pit.y+14.,Ground+3.),Sight)/90.,0.,1.);
        if(K>Hum) { Hum=K; Pitch=.7; }
    }
    if(Hum>.01) Sounds.Hold(Sounds.Or(ESound::hydrauliek,ESound::lift_hum),Hum,Pitch);
}
