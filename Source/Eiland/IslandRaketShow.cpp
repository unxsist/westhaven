// The rocket and its launch centre, drawn and heard. Where every part is comes from Game.space alone (IslandRocket.cpp), so two who play together see the
// same: the boosters that come home on their fire, the arms that catch the body, the crane that lifts a new nose out of the ground. Here are the fire, the
// smoke in the colour he chose, the cushion that sags, the dish that looks after the rocket, the whale that spouts, and the cabin from the inside.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "IslandView.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "IslandHero.inl"

using namespace island;

namespace raketshow
{
constexpr int Paints[]={0xf4f4ee,0xe4452b,0xf3b61f,0x35a84a,0x2f7fd0};                                   // the plates in the assembly hall, in their order
constexpr int Smokes[]={0xffffff,0xff4a36,0xffc22a,0x3fc45a,0x38a0ff,0xf070d8};                          // the jars in mission control, in their order
constexpr double CabinUp=16., DishX=-200., DishY=200., DishZ=Ground+10.4, WhaleX=-44., WhaleY=-58., WhaleZ=Ground+37.5;
FLinearColor Pigment(int C,float A=1.f) { FLinearColor L=FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); L.A=A; return L; }
FQuat Lean(double Tilt,double Way) { return FQuat(FVector::CrossProduct(FVector::UpVector,FVector(FMath::Cos(Way),FMath::Sin(Way),0.)),Tilt); }
FTransform At(const Spaceport::Loose& L,double Yaw=0.) { return FTransform(Lean(L.tilt,L.way)*FQuat(FVector::UpVector,Yaw),FVector(L.x,L.y,L.z)*100.); }
void Show(USceneComponent* What,bool bOn,bool bAll=false) { if(What && What->IsVisible()!=bOn) What->SetVisibility(bOn,bAll); }
const FTransform Gone(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
enum : int { Plume=0, Bells=1, Boosters=10, Upper=16, Count=17 };        // one plume and nine bells under the body, three each under the boosters, one under the nose
}

bool AIslandPilot::DressRaket()
{
    using namespace raketshow;
    auto& S=Raket;
    if(!S.Body) return false;
    if(!S.Fire) {
        S.Fire=CastMesh(TEXT("/Game/Werf/SM_WerfRaketVlam.SM_WerfRaketVlam"),Count,0.f);
        if(S.Fire) { S.Fire->SetCastShadow(false); S.Flames.Init(Gone,Count); S.FlamesWas=S.Flames; }
    }
    if(S.Coat!=Game.space.coat) {
        S.Coat=Game.space.coat;
        const FLinearColor Tint=Pigment(Paints[FMath::Clamp(S.Coat,0,4)]);
        for(auto* Skin:S.Coats) if(Skin) Skin->SetVectorParameterValue(TEXT("Tint"),Tint);
    }
    return true;
}

// The cabin in the world: it sits in the nose, looks towards the islands and leans with it; on the way home it is the capsule.
FTransform AIslandPilot::RaketCabin() const
{
    using namespace raketshow;
    const Spaceport& P=Game.space; return RaketCabinOf(P.trip==Spaceport::Returning,P.tripClock,P.driftX,P.driftY);
}
FTransform AIslandPilot::RaketCabinOf(bool bCapsule,double T,double Aside,double Along) const
{
    using namespace raketshow;
    const Spaceport& P=Game.space;
    if(bCapsule) {
        const Pose C=Spaceport::CapsuleAt(T,Aside,Along); const double Rock=T<Spaceport::Glow?.05:.10*FMath::Clamp(1.-(T-Spaceport::Glow)/26.,.15,1.);
        return FTransform(FQuat(FVector::ForwardVector,Rock*FMath::Sin(T*1.1))*FQuat(FVector::RightVector,Rock*.7*FMath::Sin(T*.83+1.))*FQuat(FVector::UpVector,PI),FVector(C.x,C.y,C.z+.3)*100.);
    }
    const FTransform Nose=At(P.Nose(),PI);
    return FTransform(Nose.GetRotation(),Nose.TransformPosition(FVector(0.,0.,CabinUp*100.)));
}

// Seat 0 is his, on the left; 1 is for whoever comes along, and for the dog when nobody does; 2 is on the floor between them, for the dog when somebody does.
static FTransform RaketChair(const FTransform& Room,int Which,double T,bool bLight)
{
    T+=Which*1.7; const double Up=bLight?.05+.03*FMath::Sin(T*1.1):0.;
    if(Which==2) return FTransform(FQuat::Identity,FVector(.72,0.,.10+Up*2.)*100.)*Room;
    return FTransform(FQuat(FVector::RightVector,FMath::DegreesToRadians(-14.)),FVector(.12,Which?.62:-.62,.50+Up)*100.)*Room;
}
FTransform AIslandPilot::RaketSeat(int Which) const { return RaketChair(RaketCabin(),Which==1 && Game.space.Together()?2:Which,Game.time,Game.space.Weightless()); }

// A friend sits there: beside him, or in a rocket or a capsule that he only looks at. His whole figure, as it is drawn (it looks along +Y).
FTransform AIslandPilot::ZoefSeat(int Which) const
{
    const Zwaai::Body& B=Game.werf.zwaai.plane; const Zwaai::V Q=Game.werf.zwaai.Sits(Which);
    return FTransform(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(B.roll)),FVector(Q.x,Q.y,Q.z)*100.);
}
bool AIslandPilot::RaketZit(int Friend,FTransform& Seat) const
{
    const Spaceport& R=Game.space; if(Friend<0 || Friend>=int(R.mates.size())) return false;
    if(const auto& Boat=Game.werf.redding; Boat.mates[size_t(Friend)]>=0 && Boat.Away()) {                    // in the lifeboat of the oil rig
        const Redding::Body B=Boat.Now(); const Redding::V Q=Boat.Sits(Boat.mates[size_t(Friend)],Boat.t); const FTransform In(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(B.roll)),FVector(Q.x,Q.y,Q.z)*100.);
        Seat=In; Seat.AddToTranslation(-Seat.GetUnitAxis(EAxis::Z)*IslandHero::SeatHeight); Seat=FTransform(FRotator(0.,-90.,0.))*Seat; return true;
    }
    if(const auto& Zoef=Game.werf.zwaai; Friend<8 && Zoef.mates[size_t(Friend)]>=0) {                                // in the little plane
        Seat=ZoefSeat(Zoef.mates[size_t(Friend)]); Seat.AddToTranslation(-Seat.GetUnitAxis(EAxis::Z)*IslandHero::SeatHeight); Seat=FTransform(FRotator(0.,-90.,0.))*Seat; return true;
    }
    if(const auto& Draak=Game.werf.roei; Friend<8 && Draak.mates[size_t(Friend)]>=0) {                                // on the bench of the dragon boat
        Seat=DraakSeat(Draak.mates[size_t(Friend)]); Seat.AddToTranslation(-Seat.GetUnitAxis(EAxis::Z)*IslandHero::SeatHeight); Seat=FTransform(FRotator(0.,-90.,0.))*Seat; return true;
    }
    if(const auto& Duck=Game.werf.jachten; Friend<8 && Duck.mates[size_t(Friend)]>=0 && Duck.Away()) {                // in the duck
        const Jachten::Body B=Duck.Duck(); const Jachten::V Q=Duck.Sits(Duck.mates[size_t(Friend)],Duck.t); const FTransform In(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(B.roll)),FVector(Q.x,Q.y,Q.z)*100.);
        Seat=In; Seat.AddToTranslation(-Seat.GetUnitAxis(EAxis::Z)*IslandHero::SeatHeight); Seat=FTransform(FRotator(0.,-90.,0.))*Seat; return true;
    }
    const auto& M=R.mates[size_t(Friend)]; const double Home=R.Homing(Friend,Game.werf.clock); const bool With=R.trip==Spaceport::Returning && M.joined;
    if(!M.aboard && Home<0. && !With) return false;
    int First=-1; for(int i=0;i<Friend;i++) if(R.mates[size_t(i)].aboard==M.aboard && (M.aboard || R.mates[size_t(i)].joined)) First=i;       // a third one sits on the floor between them
    const FTransform Room=M.aboard?RaketCabinOf(false,0.,0.,0.):With?RaketCabin():RaketCabinOf(true,Home,M.x,M.y);
    Seat=RaketChair(Room,First>=0?2:1,Game.time+Friend,M.aboard && R.stage==Spaceport::Rising && R.height>Spaceport::StationZ-Spaceport::Seat-1500.);
    Seat.AddToTranslation(-Seat.GetUnitAxis(EAxis::Z)*IslandHero::SeatHeight); Seat=FTransform(FRotator(0.,-90.,0.))*Seat;
    return true;
}

bool AIslandPilot::RaketRises(double Late) const { const Spaceport& R=Game.space; return R.stage==Spaceport::Rising && !R.aboard && R.clock>1.2+Late && R.height<Spaceport::TopHeight; }

// The thunder goes over the water more slowly than the light: who stands far away sees it go in silence, and then it comes.
double AIslandPilot::RaketHeard(const FVector& Ear)
{
    auto& S=Raket; const Spaceport& R=Game.space; const double T=Game.time;
    if(S.Roars.Num() && T<S.Roars.Last().Time) S.Roars.Reset();
    if(!S.Roars.Num() || T-S.Roars.Last().Time>=.1) { S.Roars.Add({T,R.Thrust()}); if(S.Roars.Num()>160) S.Roars.RemoveAt(0,40,EAllowShrinking::No); }
    if(R.aboard) return S.Heard=.8*R.Thrust();
    const double Away=FVector::Dist(Ear,FVector(RocketX,RocketY,Ground+R.height)),Then=T-FMath::Min(9.,Away/1500.);
    double Was=0.; for(int i=S.Roars.Num()-1;i>=0;i--) if(S.Roars[i].Time<=Then) { Was=S.Roars[i].Thrust; break; }
    return S.Heard=Was*FMath::Max(FMath::Clamp(1.15-Away/3200.,0.,1.),.40*FMath::Exp(-Away/7000.));
}

// ---- What the whole archipelago sees: a star that climbs, and under it a column of smoke that stands in the sky for more than a minute, blown askew by the wind.
void AIslandPilot::RaketColumn(double Dt)
{
    using namespace raketshow; using P_=Spaceport; using Mask=EIslandMask;
    auto& S=Raket; const Spaceport& R=Game.space; const double T=Game.time; constexpr double Life=95.;
    if(S.Column.Num() && T<S.Column.Last().Time-.01) S.Column.Reset();
    const FVector Eye=Camera->GetComponentLocation()*.01,Right=Camera->GetRightVector(),Up=Camera->GetUpVector();
    const bool Burns=R.stage==P_::Rising && R.Thrust()>.05 && R.height<7600.;
    const auto N=R.height>P_::TopOff?R.Nose():R.Body(); const FVector Tail(N.x,N.y,N.z-6.);
    if(Burns && !S.bColumn) {
        S.Column.Reset();                                                  // and where he comes in the middle of it, it stands there already
        for(double Ago=R.clock;Ago>.5;Ago-=.35) { double High=0.,Fast=0.; P_::Climb(R.clock-Ago,High,Fast); if(High<R.height-20.) S.Column.Add({FVector(RocketX+P_::OverX(High),RocketY+P_::OverY(High),P_::Table+High-6.),T-Ago}); }
    }
    S.bColumn=Burns;
    if(Burns && Dt>0. && (!S.Column.Num() || FVector::Dist(S.Column.Last().P,Tail)>12.+R.height*.012)) S.Column.Add({Tail,T});
    while(S.Column.Num() && T-S.Column[0].Time>Life) S.Column.RemoveAt(0,1,EAllowShrinking::No);
    const auto Star=[&](const FVector& At,double Power,double Least,const FLinearColor& Tint) {
        const double Far=FVector::Dist(Eye,At); if(Power<.03 || Far<120.) return;
        const double Wink=.9+.1*FMath::Sin(T*39.),Rim=FMath::Max(30.*Power,Far*.0135*Least)*Wink; FLinearColor C=Tint; C.A=float(.85*Power); const FVector X=Right*Rim,Y=Up*Rim; Effects.Light.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,C,C,Mask::Halo);
        FLinearColor W(1.f,.97f,.88f,float(Power)); const FVector U=Right*Rim*.30,V=Up*Rim*.30; Effects.Light.Quad(At-U-V,At-U+V,At+U+V,At+U-V,W,W,Mask::Core);
    };
    const bool Sits=R.aboard && S.Within();
    if(!Sits) {
        if(R.Thrust()>.05 && R.stage!=P_::Away) { const auto B=R.stage==P_::Rising?N:R.Body(); Star(FVector(B.x,B.y,B.z-9.),B.flame,R.stage==P_::Rising?1.:.6,FLinearColor(1.f,.62f,.26f)); }
        if(R.apart>=0. && R.apart<P_::SideDown) for(int i=0;i<2;i++) { const auto L=R.Side(i); if(L.flame>.05) Star(FVector(L.x,L.y,L.z-4.),FMath::Min(1.,L.flame*1.2),.42,FLinearColor(1.f,.66f,.32f)); }
    }
    if(S.Column.Num()<2 || Sits) return;
    const FLinearColor Dye=Pigment(Smokes[FMath::Clamp(R.smoke,0,5)]);
    const double Night=Game.weather.Night(),Dusk=4.*Night*(1.-Night); const auto Gust=Game.Wind(60.); const FVector Blows(.7+Gust.x*.5,.35+Gust.y*.5,.12);
    const auto Where=[&](const FRaketShow::FPuff& One,double Age) { const double H=One.P.Z; return One.P+Blows*Age*(.5+H/1600.)+FVector(FMath::Sin(H*.011+1.),FMath::Cos(H*.0083),0.)*Age*(.22+.10*FMath::Sin(H*.031)); };
    const auto Tint=[&](const FRaketShow::FPuff& One,double Age) {
        // High up the sun still shines when it is evening down here: the column glows pink above a dark island.
        const double High=FMath::SmoothStep(300.,2300.,One.P.Z); constexpr double Bright=.95;      // the night makes it dark by itself (M_Damp)
        FLinearColor C=FMath::Lerp(FLinearColor(1.f,.985f,.965f),Dye,R.smoke?.78f:0.f); C=FMath::Lerp(C,FLinearColor(1.f,.60f,.46f),float(.55*High*Dusk))*float(Bright);
        const double Hot=FMath::Exp(-Age*1.3); C=FMath::Lerp(C,FLinearColor(1.f,.66f,.30f),float(Hot*.85));
        if(Burns) { const double Near1=FMath::Exp(-FVector::Dist(One.P,Tail)/(90.+160.*Night)); C+=FLinearColor(.55f,.27f,.09f,0.f)*float(Near1*(.35+.9*Night)); }
        C.A=float(.84*(1.-FMath::SmoothStep(.30*Life,Life,Age))*FMath::SmoothStep(0.,.5,Age+.2)); return C;
    };
    const auto Wide=[&](const FRaketShow::FPuff& One,double Age,double Far) { return FMath::Max(5.+20.*(1.-FMath::Exp(-Age/7.))+Age*.34+3.*FMath::Sin(One.P.Z*.047+One.Time)*FMath::Min(1.,Age*.2),Far*.0021); };
    FVector A=Tail,LeftA,RightA; FLinearColor Before(0.f,0.f,0.f,0.f),GlowWas=Before; bool bFirst=true; int Row=0;
    for(int k=S.Column.Num()-1;k>=0;k--,Row++) {
        const auto& One=S.Column[k]; const double Age=T-One.Time; const FVector B=Where(One,Age); const double Far=FVector::Dist(Eye,B),W=Wide(One,Age,Far);
        const FVector Along=(k>0?Where(S.Column[k-1],T-S.Column[k-1].Time):B-(A-B))-(bFirst?(Burns?Tail:B):A); const FVector Across=FVector::CrossProduct(Along,Eye-B).GetSafeNormal()*W;
        FLinearColor C=Tint(One,Age); C.A*=float(FMath::SmoothStep(1.2,3.,Far/W));                 // never a wall before his eyes
        const FVector L=B-Across,Q=B+Across;
        // Where it is far wider than one step is long, the picture of the ribbon is pressed flat and looks combed from the side: there the billows do it alone.
        const double Step=bFirst?W:FMath::Max(1.,FVector::Dist(A,B)),Flat=FMath::SmoothStep(.55,1.45,W/Step); const FLinearColor Lint(C.R,C.G,C.B,C.A*float(1.-Flat));
        if(!bFirst && (Lint.A>.01f || Before.A>.01f)) Effects.Cloud.Quad(LeftA,RightA,Q,L,Before,Lint,Mask::Trail);
        // By night the flame shines through it from below, and at dusk the last sun stands on its top: light of its own, for the smoke itself is as dark as the sky.
        const double Up1=FMath::SmoothStep(300.,2300.,B.Z)*Dusk,Fire1=Burns?FMath::Exp(-FVector::Dist(B,Tail)/(120.+220.*Night))*Night:0.,Glow1=FMath::Min(.8,.62*Fire1+.30*Up1+.05*Night);
        FLinearColor G=FMath::Lerp(FMath::Lerp(FLinearColor(.45f,.58f,1.f),FLinearColor(1.f,.50f,.36f),float(FMath::Min(1.,Up1*3.))),FLinearColor(1.f,.60f,.24f),float(FMath::Min(1.,Fire1*3.))); const float Glow2=C.A*float(Glow1); G.A=Glow2*float(1.-Flat);
        if(!bFirst && (G.A>.01f || GlowWas.A>.01f)) Effects.Light.Quad(LeftA,RightA,Q,L,GlowWas,G,Mask::Trail);
        GlowWas=G;
        // Billows on it, each with a turn of its own: it is a cloud and not a ribbon.
        if(C.A>.02f && (Row%2==0 || Far<2600.)) {
            const double Turn=One.Time*7.+One.P.Z*.13+Age*.05,R1=W*(1.25+.35*FMath::Sin(One.P.Z*.71)); const FVector X=(Right*FMath::Cos(Turn)+Up*FMath::Sin(Turn))*R1,Y=(Up*FMath::Cos(Turn)-Right*FMath::Sin(Turn))*R1,Mid=B+Across*(.35*FMath::Sin(One.P.Z*.39));
            FLinearColor D=C*float(1.+.10*FMath::Sin(One.P.Z*.9)); D.A=C.A*float(.62+.16*Flat); static const Mask Any[]={Mask::Smoke,Mask::Smoke2,Mask::Smoke3}; const Mask Pluk=Any[(int(One.P.Z)%3+3)%3]; Effects.Cloud.Quad(Mid-X-Y,Mid-X+Y,Mid+X+Y,Mid+X-Y,D,D,Pluk);
            // They lie many over each other: each gets its share of the light.
            FLinearColor H=G; H.A=Glow2*float(Flat*FMath::Min(1.,Step/(1.1*R1))); if(H.A>.004f) Effects.Light.Quad(Mid-X-Y,Mid-X+Y,Mid+X+Y,Mid+X-Y,H,H,Pluk);
        }
        A=B; LeftA=L; RightA=Q; Before=Lint; bFirst=false;
    }
}

// What it wears on its nose: it grows out of nothing with a spring as soon as the nose stands on the body, and its propeller goes round faster the faster it flies.
void AIslandPilot::DressNose(bool bNose,double Dt)
{
    using namespace raketshow; using P_=Spaceport;
    auto& S=Raket; const Spaceport& R=Game.space; const int Want=R.hat<0?(Kerst.bShown?6:0):R.hat;
    const bool On=bNose && Want>0 && !(R.stage==P_::Waiting && R.made<22.2);           // not while it still hangs in the crane
    if(S.Hat!=Want || (On && !S.bNose && R.stage==P_::Waiting)) { if(S.Hat!=-2 || !On) { S.Grown=.02; S.GrownV=0.; } else S.Grown=1.; S.Hat=Want; }
    S.bNose=On;
    // A spring that shoots a little too far.
    const int Steps=FMath::Clamp(FMath::CeilToInt(Dt*120.),1,12); for(int i=0;i<Steps && Dt>0.;i++) { const double H=Dt/Steps; S.GrownV+=((1.-S.Grown)*170.-11.*S.GrownV)*H; S.Grown+=S.GrownV*H; }
    S.Fan=FMath::Fmod(S.Fan+Dt*(1.6+(R.stage==P_::Counting?3.:0.)+(R.stage==P_::Rising?FMath::Min(26.,6.+R.speed*.12):0.)),2.*PI);
    const auto Sits=[&](const FTransform& Foot,double Size) { const double K=FMath::Max(.001,Size); return FTransform(FQuat::Identity,FVector(0.,0.,2100.*(1.-K)),FVector(K))*Foot; };       // it grows from where it sits, not from the foot of the nose
    for(int k=0;k<6;k++) if(S.Hats[k]) { const bool This=On && k==Want-1; Show(S.Hats[k],This); if(This && S.Nose) S.Hats[k]->SetRelativeTransform(Sits(S.Nose->GetRelativeTransform(),S.Grown)); }
    const FTransform Hub(FQuat(FVector::UpVector,S.Fan),FVector(0.,0.,2935.));
    if(S.HatFan) { const bool This=On && Want==4; Show(S.HatFan,This); if(This && S.Nose) S.HatFan->SetRelativeTransform(Hub*Sits(S.Nose->GetRelativeTransform(),S.Grown)); }
    if(!S.Toy || FVector::DistSquared2D(Camera->GetComponentLocation(),S.Toy->GetComponentLocation())>FMath::Square(17000.)) return;
    const FTransform Small=S.Toy->GetRelativeTransform();
    for(int k=0;k<6;k++) { if(S.ToyHats[k]) { Show(S.ToyHats[k],k==Want-1); if(k==Want-1) S.ToyHats[k]->SetRelativeTransform(Sits(Small,S.Grown)); } Show(S.Pegs[k],k!=Want-1); }
    Show(S.ToyFan,Want==4); if(S.ToyFan && Want==4) S.ToyFan->SetRelativeTransform(Hub*Sits(Small,S.Grown));
    Show(S.PegFan,Want!=4); if(S.PegFan && Want!=4) S.PegFan->SetRelativeRotation(FQuat(FVector::UpVector,S.Fan));
}

void AIslandPilot::AnimateRaket(double Dt)
{
    using namespace raketshow; using Mask=EIslandMask; using P_=Spaceport;
    if(!DressRaket()) return;
    RaketColumn(Dt); RaketBeams(Dt);
    auto& S=Raket; const Spaceport& R=Game.space; const double T=Game.time; const Pose& Me=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01,Pad(RocketX,RocketY,P_::Table);
    const bool Near=FVector::Dist2D(Eye,Pad)<4200.,Close=FVector::Dist2D(Eye,Pad)<900.;
    const double Thrust=R.Thrust();
    auto& Dice=Effects.Random; const auto Any=[&](double A,double B) { return A+(B-A)*Dice.FRand(); };
    const FLinearColor Shade_=Pigment(Smokes[FMath::Clamp(R.smoke,0,5)]);
    constexpr double Pale=.90;       // the night makes smoke dark by itself
    const auto Cloud=[&](float A,double Much=1.) { FLinearColor C=FMath::Lerp(FLinearColor(1.f,.98f,.95f),Shade_,float(R.smoke?Much*.82:0.))*float(Pale); C.A=A; return C; };

    // ---- The parts.
    const auto B=R.Body(); FTransform BodyAt=At(B);
    if(R.stage==P_::Counting && Thrust>0.) BodyAt.AddToTranslation(FVector(FMath::Sin(T*71.),FMath::Sin(T*83.),0.)*4.);         // it trembles while it is still held
    if(R.stage==P_::Rising && R.height<=P_::TopOff) BodyAt.SetRotation(BodyAt.GetRotation());
    Show(S.Body,B.seen); if(B.seen) S.Body->SetRelativeTransform(BodyAt);
    for(int i=0;i<2;i++) {
        const auto L=R.Side(i);
        Show(S.Side[i],L.seen,true); if(!L.seen) continue;
        FTransform Now=At(L,i?PI:0.);
        if(R.stage==P_::Counting && Thrust>0.) Now.AddToTranslation(BodyAt.GetTranslation()-FVector(B.x,B.y,B.z)*100.);
        S.Side[i]->SetRelativeTransform(Now);
        // The legs fold out with a spring at the end (Spaceport::Stands knows how they lie then, vlucht.py how long they are).
        const double Out=L.legs<=0.?0.:FMath::DegreesToRadians(100.4)*(L.legs+.06*FMath::Sin(L.legs*PI*3.)*(1.-L.legs));
        for(int k=0;k<4;k++) if(auto* Leg=S.Leg[i][k]) {
            const double A=PI*.25+k*PI*.5;
            Leg->SetRelativeLocationAndRotation(FVector(2.5*FMath::Cos(A),2.5*FMath::Sin(A),1.6)*100.,FQuat(FVector::UpVector,A)*FQuat(FVector::RightVector,Out));
        }
    }
    const auto N=R.Nose(); const bool NoseUp=N.seen && !(S.Within() && R.aboard);
    Show(S.Nose,NoseUp); if(NoseUp) { FTransform Now=At(N,PI); if(R.stage==P_::Counting && Thrust>0.) Now.AddToTranslation(BodyAt.GetTranslation()-FVector(B.x,B.y,B.z)*100.); S.Nose->SetRelativeTransform(Now); }
    DressNose(NoseUp,Dt);

    // ---- The tower.
    if(Near) {
        if(S.Bridge) S.Bridge->SetRelativeLocation(FVector(RocketX,RocketY-R.Retreat(),P_::Seat)*100.);
        const double High=P_::Table+P_::ArmsAt+R.ArmsHigh(),Open=R.ArmsOpen();
        if(S.Sled) S.Sled->SetRelativeLocation(FVector(RocketX,RocketY-18.6,High)*100.);
        for(int k=0;k<2;k++) if(S.Grab[k]) S.Grab[k]->SetRelativeLocationAndRotation(FVector(RocketX+(k?5.6:-5.6),RocketY-18.6,High)*100.,FRotator(0.,k?-Open:Open,0.));
        const double Way=R.CraneWay(),Hook=R.HookHigh(); const FVector Hangs(RocketX+P_::Reach*FMath::Cos(Way),P_::TowerY+P_::Reach*FMath::Sin(Way),Hook);
        if(S.Crane) S.Crane->SetRelativeRotation(FRotator(0.,FMath::RadiansToDegrees(Way),0.));
        if(S.Hook) S.Hook->SetRelativeLocationAndRotation(Hangs*100.,FRotator(0.,FMath::RadiansToDegrees(Way),0.));
        if(S.Rope) { S.Rope->SetRelativeLocationAndRotation((Hangs+FVector(0.,0.,2.9))*100.,FRotator(0.,FMath::RadiansToDegrees(Way),0.)); S.Rope->SetRelativeScale3D(FVector(1.,1.,FMath::Max(.1,94.8+9.05-Hangs.Z-2.9))); }
        const double Lid=R.Lid()*3.7;
        for(int k=0;k<2;k++) if(S.Lid[k]) S.Lid[k]->SetRelativeLocation(FVector(RocketX+P_::Reach*FMath::Cos(P_::ShaftWay)+(k?-Lid:Lid),P_::TowerY+P_::Reach*FMath::Sin(P_::ShaftWay),P_::Deck+.02)*100.);
    }

    // ---- The capsule and its parachutes: at the station, on the way home, and on the cushion for as long as he is near.
    if(S.Capsule) {
        int Mate=-1; if(R.trip==P_::Grounded) for(int i=0;i<int(R.mates.size());i++) if(R.Homing(i,Game.werf.clock)>=0.) { Mate=i; break; }      // a friend comes home: then that one is his
        const bool Coming=R.trip==P_::Returning || Mate>=0,Up=SpaceSky>0. || R.trip==P_::Floating;
        const bool Stays=R.rest>=0. && R.trip==P_::Grounded && Mate<0 && !Up;
        const bool On=(Coming && !S.Within()) || Up || Stays;
        const double Falls=Mate>=0?R.Homing(Mate,Game.werf.clock):R.rest>=0.?R.rest:R.tripClock;
        if(((Mate>=0 && S.MateCabin==Mate) || (Mate<0 && R.rest>=0. && S.MateCabin<0)) && S.FallWas<P_::Bounce && Falls>=P_::Bounce) { S.SagV=-9.; Sounds.Play(ESound::boing,.8*FMath::Clamp(1.2-FVector::Dist2D(Eye,FVector(P_::LandX,P_::LandY,0.))/260.,0.,1.),0.,.6); }
        S.MateCabin=Mate; S.FallWas=Falls;
        S.bCapsule=Coming || Stays; Show(S.Capsule,On);
        double Open=0.;
        if(Coming) {
            const FTransform Room=Mate>=0?RaketCabinOf(true,Falls,R.mates[size_t(Mate)].x,R.mates[size_t(Mate)].y):RaketCabin(); FTransform Now(Room.GetRotation(),Room.GetTranslation()+FVector(0.,0.,62.)); S.Capsule->SetRelativeTransform(Now);
            Open=FMath::SmoothStep(P_::Glow,P_::Glow+2.6,Falls); S.Fold=0.;
        } else if(Up) S.Capsule->SetRelativeLocationAndRotation(FVector(P_::StationX,P_::StationY,P_::StationZ-P_::Dock)*100.,FRotator(0.,180.,0.));
        else if(Stays) {
            // He may be out of it before it is down: then it comes after him under its parachutes, and bounces.
            const FTransform Room=RaketCabinOf(true,R.rest,R.driftX,R.driftY); S.Capsule->SetRelativeTransform(FTransform(Room.GetRotation(),Room.GetTranslation()+FVector(0.,0.,62.)));
            Open=FMath::SmoothStep(P_::Glow,P_::Glow+2.6,R.rest); if(R.rest>P_::Bounce+3.7) S.Fold+=Dt; else S.Fold=0.;
        }
        const double Lies=FMath::SmoothStep(0.,2.6,S.Fold);                                        // home again: the cloth sinks down beside it
        const FTransform Craft=S.Capsule->GetRelativeTransform();
        for(int k=0;k<3;k++) if(auto* One=S.Chute[k]) {
            const bool Flies=Open>.01 && Lies<.995 && (Coming || Stays); Show(One,Flies); if(!Flies) continue;
            const double A=k*2.*PI/3.+.4,Breath=1.+.04*FMath::Sin(T*2.1+k*2.),Wide=FMath::Max(.05,Open*Open*Breath)*(1.+.25*Lies);
            const FQuat Out=Lean(FMath::DegreesToRadians(FMath::Lerp(19.+3.*FMath::Sin(T*.9+k),84.,Lies)),A);
            One->SetRelativeTransform(FTransform(Out,Craft.TransformPosition(FVector(0.,0.,390.)),FVector(Wide,Wide,FMath::Max(.3,Open)*FMath::Lerp(1.,.55,Lies))));
        }
    }

    // ---- From the inside.
    const bool Cabin=S.Within() && R.Hidden() && !bPhoto;
    if(Cabin!=S.bCabin) { S.bCabin=Cabin; for(auto* One:{S.Cabin,S.Dog,S.Head,S.Plush}) Show(One,Cabin); Show(S.Glim,Cabin); }
    if(Cabin) {
        const FTransform Room=RaketCabin();
        S.Cabin->SetRelativeTransform(Room);
        // The head of the little dog nods with every shove, the whale swings on its cord; and without weight both forget what is down.
        const double Push=Thrust*(R.stage==P_::Rising?1.:.6)+(R.trip==P_::Returning && R.tripClock<P_::Glow?.8:0.),Free=R.Weightless()?1.:0.; S.Free+=(Free-S.Free)*(1.-FMath::Exp(-Dt*.9));
        for(double Left=FMath::Min(Dt,.05);Left>0.;Left-=.01) {
            const double H=FMath::Min(.01,Left),Kick=Push*(6.*FMath::Sin(T*23.)+4.*FMath::Sin(T*31.7));
            S.NodV+=(-140.*S.Nod-1.6*S.NodV+Kick*5.)*H; S.Nod+=S.NodV*H; S.SwingV+=(-16.*S.Swing-.7*S.SwingV+Kick*.5+.4*FMath::Sin(T*1.3))*H; S.Swing+=S.SwingV*H;
        }
        const FTransform Board=FTransform(FQuat(FVector::UpVector,PI),FVector(245.,0.,103.))*Room;
        S.Dog->SetRelativeTransform(Board); S.Head->SetRelativeTransform(FTransform(FQuat(FVector::RightVector,FMath::Clamp(S.Nod,-.5,.5)+.35*S.Free*FMath::Sin(T*1.7)),FVector(0.,0.,10.5+2.*S.Free))*Board);
        if(S.Plush) {
            const FVector Hung(150.,34.,236.),Loose(118.+16.*FMath::Sin(T*.37),20.*FMath::Sin(T*.29+1.),178.+13.*FMath::Sin(T*.43));
            const FQuat Hangs=FQuat(FVector::ForwardVector,S.Swing*.8)*FQuat(FVector::RightVector,S.Swing*.4),Tumbles=FQuat(FVector(.3,.9,.2).GetSafeNormal(),T*.55)*FQuat(FVector::ForwardVector,.4*FMath::Sin(T*.5));
            S.Plush->SetRelativeTransform(FTransform(FQuat::Slerp(Hangs,Tumbles,FMath::SmoothStep(0.,1.,S.Free)),FMath::Lerp(Hung,Loose,FMath::SmoothStep(0.,1.,S.Free)))*Room);
        }
        if(S.Glim) {
            const bool Hot=R.trip==P_::Returning && R.tripClock<P_::Glow;
            S.Glim->SetWorldLocation(Room.TransformPosition(FVector(Hot?170.:20.,0.,Hot?170.:330.)));
            S.Glim->SetIntensity(Hot?float(26.+9.*FMath::Sin(T*17.)+6.*FMath::Sin(T*29.)):Thrust>.05 && R.height<900.?float(8.+2.*FMath::Sin(T*37.)):7.f);
            S.Glim->SetLightColor(Hot?FLinearColor(1.f,.42f,.12f):FLinearColor(1.f,.86f,.66f));
        }
    }

    // ---- Fire. The upper stage takes over when the body lets go.
    const double Flick=1.+.07*FMath::Sin(T*47.)+.05*FMath::Sin(T*91.);
    if(S.Fire) {
        for(auto& One:S.Flames) One=Gone;
        const auto Burn=[&](int i,const FTransform& Of,double X,double Y,double Wide,double Long) {
            FTransform F(FQuat::Identity,Of.TransformPosition(FVector(X,Y,.12)*100.)); F.SetRotation(Of.GetRotation()); F.SetScale3D(FVector(Wide,Wide,FMath::Max(.05,Long))); S.Flames[i]=F;
        };
        bool Any_=false;
        if(B.seen && B.flame>.03) {
            Any_=true; const double Room=B.z-Ground-.5,Long=FMath::Min(R.stage==P_::Counting?15.*B.flame:R.stage==P_::Landing?26.*B.flame:46.,Room)*Flick;
            Burn(Plume,BodyAt,0.,0.,R.stage==P_::Landing?3.:6.6,Long);
            for(int k=0;k<9;k++) { if(R.stage==P_::Landing && k!=0 && k!=1 && k!=5) continue; const double A=PI/8.+(k-1)*PI/4.; Burn(Bells+k,BodyAt,k?2.42*FMath::Cos(A):0.,k?2.42*FMath::Sin(A):0.,1.5,FMath::Min(11.*B.flame*(1.+.1*FMath::Sin(T*60.+k*2.)),Room)); }
        }
        for(int i=0;i<2;i++) if(const auto L=R.Side(i); L.seen && L.flame>.03) {
            Any_=true; const FTransform Of=At(L); const double Room=FMath::Cos(L.tilt)>.7?L.z-Ground-.1:99.;
            Burn(Boosters+i*3,Of,0.,0.,3.2,FMath::Min(30.*L.flame,Room)*Flick);
            for(int k=0;k<2;k++) Burn(Boosters+i*3+1+k,Of,0.,k?1.:-1.,1.3,FMath::Min(9.*L.flame,Room));
        }
        if(R.stage==P_::Rising && R.height>P_::TopOff && Thrust>.05 && NoseUp) { Any_=true; Burn(Upper,At(N),0.,0.,2.4,15.*Flick); }
        if(Any_ || S.bShown) { S.Fire->BatchUpdateInstancesTransforms(0,S.Flames,S.Flames,true,true,true); Show(S.Fire,Any_); } S.bShown=Any_;
    }

    // ---- Smoke and steam.
    const FVector Nozzle(B.x,B.y,B.z); const double Far=FVector::Dist(Eye,R.aboard?Eye:Nozzle+FVector(0.,0.,20.));
    Rumble=R.aboard?.35*Thrust:Thrust*FMath::Clamp(1.-Far/900.,0.,1.);
    if(Thrust>.05 && B.seen) Vuur.Hot.Add({Nozzle-FVector(0.,0.,9.),FLinearColor(1.f,.52f,.20f),9.*Thrust,42.});        // its fire colours the smoke from within
    if(Dt>0. && Far<7000.) {
        if(Thrust>.05 && B.seen && T>=S.NextPuff) {
            S.NextPuff=T+.05;
            const bool Low=B.z<P_::Table+70.;
            Flare(Nozzle-FVector(0.,0.,8.),FLinearColor(1.f,.62f,.28f),170000.*Thrust*Any(.8,1.),Low?260.:420.,.22);
            if(Low) {
                // Out of the trench towards the sea it bursts, a wall of it; the rest rolls round the platform. None of it rolls south: from the windows of mission
                // control, and from the cushion, he has to see it go.
                for(int k=0;k<4;k++) {
                    const bool Trench=k<2; const double A=Trench?Any(-.16,.16):PI*.5+Any(PI*.42,PI*1.45);
                    const FVector Out(FMath::Cos(A),FMath::Sin(A),0.),From=Trench?FVector(RocketX+34.,RocketY+Any(-5.,5.),Ground+2.4):FVector(RocketX,RocketY-6.,Ground+8.)+Out*Any(20.,38.);
                    Effects.Emit(From,Out*(Trench?Any(30.,52.):Any(7.,17.))+FVector(0.,0.,Trench?Any(1.,7.):Any(.6,3.)),Cloud(.64f,Any(.6,1.)),k==3?Mask::Foam:Mask::Smoke,Any(5.,9.),Any(4.,8.),Any(3.,5.5),-.25,Any(-.3,.3));
                }
            } else if(R.stage==P_::Rising && R.height<P_::TopOff) {
                const FVector Back=Nozzle-FVector(0.,0.,FMath::Min(40.,R.speed*.05+16.));
                for(int k=0;k<(R.smoke?2:1);k++) Effects.Emit(Back+FVector(Any(-3.,3.),Any(-3.,3.),Any(-6.,0.)),FVector(Any(-2.,2.)+1.4,Any(-2.,2.),Any(-6.,-1.)),Cloud(.62f),Mask::Smoke,Any(14.,20.),Any(4.,6.),Any(1.4,2.2),0.,Any(-.2,.2));
            }
        } else if(Thrust<=.05 && R.stage<=P_::Counting && R.Whole() && Far<900. && T>=S.NextPuff) {
            // On the pad it breathes: cold vapour from the tanks, more of it as the moment comes.
            S.NextPuff=T+(R.stage==P_::Counting?.14:.5); const double A=Any(0.,2.*PI);
            Effects.Emit(Pad+FVector(FMath::Cos(A)*4.,FMath::Sin(A)*4.,Any(12.,52.)),FVector(FMath::Cos(A)*2.2+1.,FMath::Sin(A)*2.2,Any(-2.5,-.6)),FLinearColor(float(Pale),float(Pale),float(Pale),.36f),Mask::Smoke,Any(1.8,3.4),Any(.7,1.3),1.3,.2,Any(-.5,.5));
        }
        // The boosters on their way home: a puff when they light, and dust that runs out over the circle when they stand down.
        if(R.apart>=0. && R.apart<P_::SideDown+.4 && T>=S.NextSide) {
            S.NextSide=T+.06;
            for(int i=0;i<2;i++) {
                const auto L=R.Side(i); if(L.flame<.05) continue; const FVector Foot(L.x,L.y,L.z); const double A=Any(0.,2.*PI); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                if(L.z<Ground+34.) { Effects.Emit(FVector(L.x,L.y,Ground+.6)+Out*Any(2.,5.),Out*Any(10.,22.)+FVector(0.,0.,Any(.3,2.)),Cloud(.5f,.7),Mask::Smoke,Any(1.8,3.6),Any(1.4,2.6),Any(2.,3.4),-.1,Any(-.4,.4)); Flare(Foot,FLinearColor(1.f,.6f,.25f),36000.*L.flame,140.,.2); }
                else if(FMath::Cos(L.tilt)>.4) Effects.Emit(Foot-FVector(0.,0.,14.),FVector(Any(-1.,1.),Any(-1.,1.),-12.),Cloud(.42f),Mask::Smoke,Any(3.,5.),Any(1.6,2.4),1.4,0.,Any(-.3,.3));
            }
        }
        // Falling through the air the capsule glows: sparks and a tail behind it, and past the window from the inside.
        const int Other=R.trip==P_::Grounded?S.MateCabin:-1; const double Heats=Other>=0?R.Homing(Other,Game.werf.clock):R.trip==P_::Returning?R.tripClock:-1.;
        if(Heats>1.4 && Heats<P_::Glow-.3 && T>=S.NextGlow) {
            S.NextGlow=T+.02; const Pose C=Other>=0?P_::CapsuleAt(Heats,R.mates[size_t(Other)].x,R.mates[size_t(Other)].y):R.Capsule(); const FVector Here(C.x,C.y,C.z);
            for(int k=0;k<3;k++) Effects.Emit(Here+FVector(Any(-2.4,2.4),Any(-2.4,2.4),Any(-1.,1.)),FVector(Any(-3.,3.),Any(-3.,3.),C.vz+Any(60.,110.)),k==2?FLinearColor(1.f,.84f,.4f,.9f):FLinearColor(1.f,float(Any(.3,.6)),.10f,.75f),k==2?Mask::Core:Mask::Smoke,Any(.5,1.1),k==2?.3:Any(1.,1.8),Any(.6,1.),0.,Any(-.5,.5));
        }
    }
    RaketSounds(Dt);
    if(Close || FVector::Dist2D(Eye,Pad)<1300.) RaketYard(Dt);
}

// Six searchlights round the platform. By night they lean against the rocket and sway. When the board counts down they swing round it, faster and faster, until in the last two
// seconds all of them stand on its nose; they climb along with it, three of them bring each booster home, and whoever floats down under his parachutes comes down in all six.
void AIslandPilot::RaketBeams(double Dt)
{
    using namespace raketshow; using P_=Spaceport; auto& S=Raket; const Spaceport& R=Game.space;
    const double T=Game.time,Night=Game.weather.Night(); const FVector Eye=Camera->GetComponentLocation()*.01,Pad(RocketX,RocketY,P_::Table); const double Far=FVector::Dist2D(Eye,Pad);
    const bool bHome=R.trip==P_::Returning,bBusy=bHome || R.stage==P_::Counting || R.stage==P_::Rising || R.stage==P_::Away || R.stage==P_::Landing;
    const bool bNight=Night>.2 && !bGarage && !bDress,bOn=bNight && (Far<2800. || (bBusy && Far<14000.));
    // The drums stand there by day as well: folded, their glass to the sky.
    if(!bOn && !S.bRays && !S.bRayFresh) return;
    if(S.bRays!=bOn) { S.bRays=bOn; for(auto* Ray:S.Ray) Show(Ray,bOn); S.bRayFresh=true; }
    const auto B=R.Body(); const FVector Nose(B.x+P_::NoseFoot*FMath::Sin(B.tilt)*FMath::Cos(B.way),B.y+P_::NoseFoot*FMath::Sin(B.tilt)*FMath::Sin(B.way),B.z+P_::NoseFoot*FMath::Cos(B.tilt)*.8);
    const double Left=R.stage==P_::Counting?R.clock:0.,Hurry=R.stage==P_::Counting?FMath::Clamp(1.-Left/14.,0.,1.):0.; S.RayTurn=FMath::Fmod(S.RayTurn+Dt*(.32+2.6*Hurry),2.*PI);
    const auto Cap=bHome?R.Capsule():Pose(); double Long=230.,Power=.13;          // the light is gone at its top end (M_StadionStraal), so a beam goes on well past what it points at
    for(int i=0;i<FRaketShow::Rays;i++) {
        const FVector Foot(RocketX+FRaketShow::RayAt[i][0],RocketY+FRaketShow::RayAt[i][1],Ground+1.35); FVector Aim=Pad+FVector(9.*FMath::Sin(T*.23+i*2.1),9.*FMath::Cos(T*.19+i*1.3),34.+14.*FMath::Sin(T*.17+i*1.7)); double Quick=1.6;
        if(bOn) {
            if(bHome && Cap.z<2600.) { Aim=FVector(Cap.x,Cap.y,Cap.z+3.); Quick=3.; Power=.22; }
            else if(R.stage==P_::Counting) {
                // Round and round, like a crown that closes.
                const double A=S.RayTurn+i*PI/3.,Wide=46.*FMath::SmoothStep(1.6,7.,Left); Aim=Pad+FVector(Wide*FMath::Cos(A),Wide*FMath::Sin(A),FMath::Lerp(38.,64.,FMath::SmoothStep(9.,2.,Left))); Quick=2.5+4.*Hurry; Power=.13+.10*Hurry;
            } else if(R.apart>1.5 && R.apart<P_::SideDown+4. && R.stage!=P_::Waiting) { const auto L=R.Side(i<3?1:0); Aim=FVector(L.x,L.y,L.z+10.); Quick=5.; Power=.23; }
            else if(R.stage==P_::Rising && R.height<P_::TopHeight) { Aim=Nose; Quick=6.; Power=.23; }
            Long=FMath::Max(Long,FMath::Min(900.,FVector::Dist(Aim,Foot)*1.9));
        } else { const double A=i*PI/3.; Aim=Foot+FVector(.3*FMath::Cos(A),.3*FMath::Sin(A),1.); }
        const FVector Goal=(Aim-Foot).GetSafeNormal(); FVector& Way=S.RayWay[i]; Way=S.bRayFresh || Dt<=0.?Goal:(Way+(Goal-Way)*(1.-FMath::Exp(-Dt*Quick))).GetSafeNormal(); if(Way.Z<.03) Way=FVector(Way.X,Way.Y,.03).GetSafeNormal();
        const double Turn=FMath::Atan2(Way.Y,Way.X)+PI*.5; const FQuat Fork(FVector::UpVector,Turn),Drum=FRotationMatrix::MakeFromZX(Way,Fork.GetAxisX()).ToQuat();
        if(S.Fork[i]) S.Fork[i]->SetRelativeRotation(Fork); if(S.Drum[i]) S.Drum[i]->SetRelativeRotation(Drum);
        if(bOn && S.Ray[i]) S.Ray[i]->SetRelativeTransform(FTransform(Drum,(Foot+Way*.6)*100.,FVector(38.,38.,S.RayLong)));
    }
    S.RayLong+=(Long-S.RayLong)*(1.-FMath::Exp(-Dt*2.)); S.RayPower+=(Power-S.RayPower)*(1.-FMath::Exp(-Dt*3.));
    if(bOn) for(int i=0;i<FRaketShow::Rays;i++) if(auto* Skin=S.RaySkin[i]) {
        Skin->SetScalarParameterValue(TEXT("Power"),float(S.RayPower)); Skin->SetScalarParameterValue(TEXT("High"),float(S.RayLong*.96));
        const FLinearColor White(1.f,.96f,.86f); Skin->SetVectorParameterValue(TEXT("Tint"),FMath::Lerp(White,R.smoke?Pigment(Smokes[FMath::Clamp(R.smoke,0,5)]):White,.7f));       // in the colour of the smoke he chose
    }
    // Two real lights on the rocket while it stands there.
    const bool bFlood=bOn && Far<1500. && (R.stage==P_::Waiting || R.stage==P_::Counting || (R.stage==P_::Rising && R.height<90.));
    for(int k=0;k<2;k++) if(auto* L=S.Flood[k]) {
        if(L->IsVisible()!=bFlood) L->SetVisibility(bFlood); if(!bFlood) continue;
        const FVector From(RocketX+FRaketShow::RayAt[k?4:1][0],RocketY+FRaketShow::RayAt[k?4:1][1],Ground+2.4); L->SetWorldRotation((Pad+FVector(0.,0.,25.+R.height)-From).Rotation()); L->SetIntensity(float(42000.*Night));
    }
    S.bRayFresh=false;
}

// Round about the pad: what sags, follows, spouts and rolls.
void AIslandPilot::RaketYard(double Dt)
{
    using namespace raketshow; using P_=Spaceport; using Mask=EIslandMask;
    auto& S=Raket; const Spaceport& R=Game.space; const Pose& Me=Game.Player(); const double T=Game.time; auto& Dice=Effects.Random;
    // The cushion gives way under whoever lands or walks on it, and springs back in waves.
    const FVector2D Off(Me.x-P_::LandX,Me.y-P_::LandY); const bool On=Off.Size()<P_::Cushion && Me.z<Ground+P_::CushionHigh+.5 && Me.z>Ground+1.;
    if(R.trip==P_::Returning && R.tripClock>P_::Bounce && S.Clock<=P_::Bounce) S.SagV=-9.;
    if(On && !Game.airborne && Game.airTime<=0. && FMath::Abs(Me.vz)<.1 && S.Trip==0) S.SagV-=Dt*2.2;
    for(double Left=FMath::Min(Dt,.05);Left>0.;Left-=.01) { const double H=FMath::Min(.01,Left); S.SagV+=(-70.*S.Sag-3.4*S.SagV)*H; S.Sag+=S.SagV*H; }
    S.Sag=FMath::Clamp(S.Sag,-.55,.25);
    if(S.Pillow) S.Pillow->SetRelativeScale3D(FVector(1.-S.Sag*.10,1.-S.Sag*.10,1.+S.Sag));

    // The dish looks after the rocket for as long as it flies, and otherwise slowly along the sky, towards the station.
    const auto B=R.stage==P_::Rising && R.height>P_::TopOff?R.Nose():R.Body(); const FVector Dish(RocketX+DishX,RocketY+DishY,DishZ);
    const bool Flies=(R.stage==P_::Rising || R.stage==P_::Landing) && R.height>4.; const FVector To=R.trip==P_::Returning?FVector(R.Capsule().x,R.Capsule().y,R.Capsule().z)-Dish:Flies?FVector(B.x,B.y,B.z+30.)-Dish:FVector(P_::StationX,P_::StationY,P_::StationZ)-Dish;
    const double Way=FMath::Atan2(To.Y,To.X)+(Flies || R.trip==P_::Returning?0.:.35*FMath::Sin(T*.05)),Tip=FMath::Min(1.32,PI*.5-FMath::Atan2(To.Z,FVector2D(To.X,To.Y).Size())+(Flies?0.:.12*FMath::Sin(T*.07)));
    const double Most=Dt*(Flies?.7:.25); S.DishWay+=FMath::Clamp(FMath::FindDeltaAngleRadians(S.DishWay,Way),-Most,Most); S.DishLean+=FMath::Clamp(Tip-S.DishLean,-Most,Most);
    if(S.Dish) S.Dish->SetRelativeRotation(Lean(S.DishLean,S.DishWay)*FQuat(FVector::UpVector,S.DishWay));

    // The crane under the roof of the hall goes to and fro, and waits at both ends.
    if(S.Rail) { const double Round=FMath::Frac(T/64.),K=Round<.42?FMath::SmoothStep(0.,.42,Round):Round<.5?1.:Round<.92?1.-FMath::SmoothStep(.5,.92,Round):0.; S.Rail->SetRelativeLocation(FVector(RocketX-46.+K*62.,RocketY-198.,Ground+64.)*100.); }

    // The whale spouts for whoever comes to look, a little higher every time; and with all its might when the rocket goes.
    const FVector Whale(RocketX+WhaleX,RocketY+WhaleY,WhaleZ); const double Away=FVector::Dist2D(FVector(Me.x,Me.y,0.),Whale);
    if(S.Spout<=0. && T>=S.NextSpout && (Away<34. || (R.stage==P_::Rising && R.height<60.))) {
        S.Spout=2.2+.5*(S.Spouts%3); S.NextSpout=T+9.+Dice.FRand()*5.; ++S.Spouts;
        if(Away<120.) { Sounds.Play(ESound::whale_song,.55*FMath::Clamp(1.2-Away/110.,.2,1.),0.,1.+.12*(S.Spouts%3)); Sounds.Play(ESound::splash_big,.4,0.,1.2); }
    }
    if(S.Spout>0. && Dt>0.) {
        S.Spout-=Dt; const double Up=11.+3.*(S.Spouts%3);
        for(int k=0;k<5;k++) { const double A=Dice.FRand()*2.*PI,Out=.4+Dice.FRand()*2.4; Effects.Emit(Whale+FVector(0.,0.,.6),FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,Up*(.75+.35*Dice.FRand())),FLinearColor(.80f,.93f,1.f,.75f),Mask::Drop,2.6,.13+.08*Dice.FRand(),.25,9.81); }
        if(S.Spouts%3==0) Effects.Emit(Whale+FVector(0.,0.,Up*.7),FVector(Dice.FRandRange(-2.f,2.f),Dice.FRandRange(-2.f,2.f),1.),FLinearColor::MakeFromHSV8(uint8(int(S.Spout*110.)%255),150,255).CopyWithNewOpacity(.55f),Mask::Foam,1.6,.8,.9,1.2);
    }
}

// One moment after another: what goes off, lets go, catches and stands. Every sound where it happens, softer from afar.
void AIslandPilot::RaketSounds(double Dt)
{
    using namespace raketshow; using P_=Spaceport; using E=ESound; using Mask=EIslandMask;
    auto& S=Raket; const Spaceport& R=Game.space; const Pose& Me=Game.Player(); auto& Dice=Effects.Random;
    const FVector Ear(Me.x,Me.y,Me.z);
    const auto Play=[&](E Which,double Gain,double Rate,const FVector& At,double Reach) { const double K=R.Hidden()?.8:FMath::Clamp(1.1-FVector::Dist(Ear,At)/Reach,0.,1.); if(K>.02 && Dt>0.) Sounds.Play(Which,Gain*K,0.,Rate); };
    // What everybody on the islands hears: softer from afar, and as much later as the way is long.
    const auto Wide=[&](E Which,double Gain,double Rate,const FVector& At) { if(Dt<=0.) return; const double Away=R.Hidden()?0.:FVector::Dist(Ear,At); Sounds.Play(Which,Gain*FMath::Max(.18,FMath::Exp(-Away/1900.)),0.,Rate,FMath::Min(7.,Away/1500.)); };
    const auto Passed=[](double Was,double Now,double Mark) { return Was<Mark && Now>=Mark; };
    const FVector Pad(RocketX,RocketY,P_::Table); const bool Began=S.Made>90. && S.Apart<-.5 && S.Clock==0.;
    if(!Began) {
        if(R.stage!=S.Stage) {
            if(R.stage==P_::Counting) Play(E::warn_beep,.4,.9,Pad,500.);
            if(R.stage==P_::Rising) { Wide(E::boom_far,.8,.7,Pad); Wreck.Jolt=FMath::Max(Wreck.Jolt,.5*FMath::Clamp(1.-FVector::Dist2D(Ear,Pad)/400.,0.,1.)); }
        }
        if(R.apart>=0. && S.Apart<0.) {                                     // the boosters let go: two bangs, and rings of white
            const auto Mid=R.Body(); const FVector There(Mid.x,Mid.y,Mid.z);
            if(const E Lets=KlankOf(TEXT("raket_trap")); Lets!=E::Count) Wide(Lets,.9,1.,There); else { Wide(E::boost_whoosh,.8,.8,There); Wide(E::metal_clank,.5,.7,There); }
            const auto B=R.Body(); for(int i=0;i<44;i++) { const double A=i*2.*PI/44.; Effects.Emit(FVector(B.x+(i%2?6.:-6.),B.y,B.z+(i%4<2?33.:5.)),FVector(FMath::Cos(A)*14.,FMath::Sin(A)*14.,R.speed+Dice.FRandRange(-4.f,4.f)),FLinearColor(1.f,1.f,1.f,.7f),Mask::Smoke,1.7,1.2,3.,0.,Dice.FRandRange(-1.f,1.f)); }
        }
        const FVector Circle(P_::PadX[0],(P_::PadY[0]+P_::PadY[1])*.5,Ground);
        if(Passed(S.Apart,R.apart,P_::SideDown-3.7)) if(const E Feet=KlankOf(TEXT("raket_landt")); Feet!=E::Count) Play(Feet,.9,1.,Circle,900.);
        // Kilometres away the thunder comes rolling over the water long after the light: one long sound, loudest five seconds on.
        if(R.stage==P_::Rising && !R.Hidden() && Dt>0.) { const double Away=FVector::Dist(Ear,Pad),When=FMath::Clamp(Away/1500.-1.,.4,7.); if(Away>1300. && Passed(S.Clock,R.clock,When) && S.Clock>=0.) if(const E Roll=KlankOf(TEXT("raket_ver")); Roll!=E::Count) Sounds.Play(Roll,.85*FMath::Exp(-Away/7000.)*FMath::Clamp((Away-1300.)/900.,0.,1.)); }
        if(R.stage==P_::Counting && Passed(-S.Clock,-R.clock,-P_::Ignition)) if(const E Fire=KlankOf(TEXT("raket_start")); Fire!=E::Count) Wide(Fire,1.,1.,Pad);
        if((R.stage==P_::Counting || (R.stage==P_::Waiting && R.made>=P_::Building)) && Dt>0.) if(const E Hiss=KlankOf(TEXT("raket_druk")); Hiss!=E::Count) if(const double K=R.aboard?.35:FMath::Square(FMath::Clamp(1.1-FVector::Dist(Ear,Pad)/330.,0.,1.)); K>.02) Sounds.Hold(Hiss,.5*K,R.stage==P_::Counting?1.12:1.);
        if(Passed(S.Apart,R.apart,18.2)) Play(E::boom_far,.7,1.1,Circle,1400.);         // they are back, with a bang and a flame
        if(Passed(S.Apart,R.apart,P_::SideDown-.2)) { Play(E::landing_thud,1.,.6,Circle,700.); Play(E::kids_yay,.35,1.,Circle,500.); Play(E::applause_short,.3,1.,Circle,500.); }
        if(R.stage==P_::Landing) {
            if(Passed(S.Clock,R.clock,P_::Descent*.35)) Play(E::boom_far,.8,.8,Pad,2600.);
            if(Passed(S.Clock,R.clock,P_::Held)) { Play(E::metal_clank,1.,.55,Pad,900.); Play(E::crowd_cheer,.4,1.,Pad,500.); Wreck.Jolt=FMath::Max(Wreck.Jolt,.25*FMath::Clamp(1.-FVector::Dist2D(Ear,Pad)/250.,0.,1.));
                for(int i=0;i<30;i++) { const double A=i*2.*PI/30.; Effects.Emit(FVector(RocketX,RocketY,P_::Table+P_::ArmsAt+P_::Caught)+FVector(FMath::Cos(A),FMath::Sin(A),0.)*4.2,FVector(FMath::Cos(A)*7.,FMath::Sin(A)*7.,1.),FLinearColor(1.f,.95f,.85f,.6f),Mask::Smoke,1.6,.8,1.8,0.,Dice.FRandRange(-1.f,1.f)); } }
        }
        if(R.stage==P_::Waiting) {
            if(Passed(S.Made,R.made,7.6)) Play(E::door_slide,.7,.6,Pad,300.);
            if(Passed(S.Made,R.made,10.9) || Passed(S.Made,R.made,12.5)) { Play(E::metal_clank,.8,.7,Pad,600.); Play(E::boing,.3,.6,Pad,300.); }
            if(Passed(S.Made,R.made,22.) || Passed(S.Made,R.made,P_::Building-.05)) { Play(E::metal_clank,.7,.85,Pad,600.); Play(E::chime_star,.35,1.,Pad,300.); }
        }
        if(R.trip==P_::Returning) {
            if(S.Trip==P_::Returning && Passed(S.Clock,R.tripClock,P_::Bounce)) { Play(E::boing,.9,.6,Ear,1.e9); Play(E::poof_new,.8,.7,Ear,1.e9); }
            if(S.Trip==P_::Returning && Passed(S.Clock,R.tripClock,P_::Bounce+1.9)) Play(E::boing,.6,.8,Ear,1.e9);
            if(R.tripClock<P_::Glow && Dt>0.) Sounds.Hold(E::fire_burn,.7*FMath::SmoothStep(1.,4.,R.tripClock),.7);
        }
    }
    if(R.trip==P_::Returning) S.Clock=R.tripClock; else S.Clock=R.clock;
    S.Stage=uint8(R.stage); S.Apart=R.apart; S.Made=R.made; S.Trip=int(R.trip);
    // What he does here.
    if(Dt<=0. || Game.used<0 || Game.used>=int(Game.spots.size())) return;
    const char* Id=Game.spots[Game.used].id; const auto Is=[&](const char* Name) { return !FCStringAnsi::Strcmp(Id,Name); };
    if(!FCStringAnsi::Strncmp(Id,"raketverf",9)) {
        // Another coat: a jump of paint out of the pot, and all at once the whole rocket wears it, in here and out there on the pad.
        Game.space.coat=FMath::Clamp(Id[9]-'0',0,4); const FLinearColor C=Pigment(Paints[Game.space.coat]);
        Sounds.Play(E::mud_splash,.7,0.,1.1); Sounds.Play(E::magic_sparkle,.4,0.,1.+.08*Game.space.coat);
        for(int i=0;i<40;i++) { const double A=i*2.4; Effects.Emit(FVector(Me.x+1.9,Me.y-1.4,Ground+1.),FVector(FMath::Cos(A)*Dice.FRandRange(.6f,2.6f),FMath::Sin(A)*Dice.FRandRange(.6f,2.6f),Dice.FRandRange(3.f,7.f)),C,Mask::Drop,1.4,.10,.2,9.81); }
        for(int i=0;i<90;i++) { const double A=i*.7,H=i*.5; Effects.Emit(FVector(RocketX-15.+FMath::Cos(A)*4.4,RocketY-200.+FMath::Sin(A)*4.4,7.+H),FVector(FMath::Cos(A)*2.,FMath::Sin(A)*2.,1.5),C.CopyWithNewOpacity(.8f),i%3?Mask::Foam:Mask::Paper,1.8,.45,.6,.6,Dice.FRandRange(-4.f,4.f)); }
    } else if(Is("raketmuts")) {
        // Another hat: it drops on the little rocket with a spring, and at the same moment on the great one behind it.
        Game.space.hat=(FMath::Max(0,S.Hat)+1)%Spaceport::Hats; const FVector Here(P_::HatX,P_::HatY,Ground+3.4),There(RocketX,RocketY,P_::Table+P_::NoseFoot+22.);
        Sounds.Play(E::boing,.6,0.,.85+.05*Game.space.hat); Toon(EToon::Pof,Here,.7);
        static const E Voices[]={E::pop,E::dino_crunch,E::magic_sparkle,E::fanfare_hero,E::whoosh,E::cat_meow,E::chime_star}; Sounds.Play(Voices[Game.space.hat],.55,0.,Game.space.hat==1?1.3:1.,.18f);
        if(Game.space.hat) Toon(EToon::Glitter,Here,.8);
        if(R.Nose().seen && R.stage!=P_::Rising) { Toon(EToon::Pof,There,7.); if(Game.space.hat) Toon(EToon::Confetti,There+FVector(0.,0.,3.),6.); }
    } else if(Is("rookkleur")) {
        Game.space.smoke=(Game.space.smoke+1)%6; const FLinearColor C=Pigment(Smokes[Game.space.smoke]); const double Jar=RocketX+18.2+1.12*Game.space.smoke;
        Sounds.Play(E::poof_new,.7,0.,.9+.07*Game.space.smoke); Sounds.Play(E::ding,.3,0.,1.+.1*Game.space.smoke);
        for(int i=0;i<24;i++) Effects.Emit(FVector(Jar,RocketY+131.55,Ground+1.9),FVector(Dice.FRandRange(-.5f,.5f),Dice.FRandRange(.1f,.8f),Dice.FRandRange(.8f,2.f)),C.CopyWithNewOpacity(.75f),Mask::Smoke,1.8,.22,.5,-.2,Dice.FRandRange(-1.f,1.f));
        // And before the window it bursts out of the pipe, big enough to see from the pad.
        for(int i=0;i<36;i++) Effects.Emit(FVector(RocketX+21.+Dice.FRandRange(-3.f,3.f),RocketY+127.,Ground+3.),FVector(Dice.FRandRange(-3.f,3.f),Dice.FRandRange(-7.f,-2.f),Dice.FRandRange(4.f,11.f)),C.CopyWithNewOpacity(.7f),Mask::Smoke,Dice.FRandRange(3.f,5.f),1.1,1.8,-.3,Dice.FRandRange(-.6f,.6f));
    } else if(Is("vluchtkoek")) { Sounds.Play(E::dino_crunch,.4,0.,1.5); Sounds.Play(E::pop,.4); }
    else if(Is("dakkijker")) HomeLife.Scope=HomeLife.Scope>0.?0.:20.;
    else if(Is("schotel")) {
        // Listening to the stars: the third time something answers.
        const int n=S.Spouts++%3; Sounds.Play(n==2?E::whale_song:E::sonar_ping,.6,0.,n==2?1.5:.8+.3*n); if(n==2) Sounds.Play(E::radio_beep,.4,0.,1.3);
        for(int i=0;i<16;i++) Effects.Emit(FVector(RocketX+DishX,RocketY+DishY,DishZ+7.),FVector(Dice.FRandRange(-1.5f,1.5f),Dice.FRandRange(-1.5f,1.5f),Dice.FRandRange(1.f,4.f)),FLinearColor::MakeFromHSV8(uint8(i*15),130,255),Mask::Halo,2.4,.5,.1,0.);
    } else if(Is("kussen")) { S.SagV=-5.; Sounds.Play(E::boing,.6,0.,.8); }
}

// ---- His own picture on the way. Sitting in it, with the board, the little dog and the great window before him; and at the moments when there is most to
// see from outside, outside: when it goes, and when the boosters let go. One cut there and one back; he can look round in both.
void AIslandPilot::RaketCamera(double Dt)
{
    using P_=Spaceport;
    auto& S=Raket; const Spaceport& R=Game.space;
    const auto Cut=[&] { if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame(); };
    if(!R.Hidden()) { if(S.bRiding) { S.bRiding=S.bInside=S.bOwn=false; } return; }
    const bool Home=R.trip==P_::Returning;
    const bool Out=Home?R.tripClock>P_::Glow+.35:R.stage==P_::Rising && ((R.height>1.5 && R.height<330.) || (R.height>P_::SideOff-70. && R.height<P_::SideOff+760.) || (R.height>P_::TopOff-90. && R.height<P_::TopOff+700.));
    if(!S.bRiding) { S.bRiding=true; S.bInside=!Out; S.LookX=S.LookY=0.; S.Still=9.; S.Since=0.; S.HandX=Chase.handX; S.HandY=Chase.handY; S.Round=2.4; Cut(); }
    if(S.bInside==Out) { S.bInside=!Out; S.LookX=S.LookY=0.; S.Since=0.; if(Out && !Home) S.Round=R.height<P_::SideOff-100.?2.45:R.height<P_::TopOff-100.?1.9:2.9; Cut(); }
    S.Since+=Dt;
    const double Dx=Chase.handX-S.HandX,Dy=Chase.handY-S.HandY; S.HandX=Chase.handX; S.HandY=Chase.handY;
    if(FMath::Abs(Dx)+FMath::Abs(Dy)>1e-6) S.Still=0.; else S.Still+=Dt;
    S.LookX=S.bInside?FMath::Clamp(S.LookX+Dx,-2.4,2.4):S.LookX+Dx; S.LookY=FMath::Clamp(S.LookY+Dy,-.9,.9);
    if(S.Still>4. && S.bInside) { const double K=1.-FMath::Exp(-Dt*1.2); S.LookX-=S.LookX*K; S.LookY-=S.LookY*K; }
    if(S.bInside) {
        // Between the two seats, a little behind their heads.
        const FTransform Room=RaketCabin(); const FQuat Look=(FRotator(FMath::RadiansToDegrees(S.LookY)-11.,FMath::RadiansToDegrees(S.LookX),0.)).Quaternion();
        Camera->SetWorldLocationAndRotation(Room.TransformPosition(FVector(-138.,0.,212.)),Room.GetRotation()*Look); Camera->SetFieldOfView(84.f);
        ViewYaw=FMath::DegreesToRadians(Camera->GetComponentRotation().Yaw);
    } else if(!Home) {
        // Outside: first low beside the pad and up along it, then higher and higher beside it, until the whole archipelago lies underneath.
        const double Up=FMath::SmoothStep(20.,900.,R.height),Top=R.height>P_::TopOff-100.?1.:0.; S.Round+=Dt*.05;
        const double A=S.Round+S.LookX; const auto N=R.height>P_::TopOff?R.Nose():R.Body(); const FVector Middle(N.x,N.y,N.z+(R.height>P_::TopOff?12.:38.-10.*Up));
        const double Wide=FMath::Lerp(86.,74.+20.*FMath::SmoothStep(560.,700.,R.height),Up)-26.*Top;
        FVector Spot=Middle+FVector(FMath::Cos(A)*Wide,FMath::Sin(A)*Wide,-34.+76.*Up-40.*S.LookY); Spot.Z=FMath::Max(Spot.Z,FMath::Max(0.,Terrain(Spot.X,Spot.Y))+2.5);
        Camera->SetWorldLocationAndRotation(Spot*100.,(Middle-Spot).Rotation()); Camera->SetFieldOfView(74.f); ViewYaw=PI;
    } else {
        // Under the parachutes: from behind and above, then lower, so that the cloth is in the picture, and the cushion below.
        const Pose Craft=R.Capsule(); const double Open=FMath::SmoothStep(P_::Glow,P_::Glow+3.,R.tripClock),Low=FMath::SmoothStep(P_::Bounce-9.,P_::Bounce-1.,R.tripClock); const FVector Way=FRotator(0.,FMath::RadiansToDegrees(ViewYaw),0.).Vector();
        const FVector Aim(Craft.x,Craft.y,Craft.z+2.+9.*Open*(1.-Low)); FVector Spot=Aim-Way*(24.+16.*Open-8.*Low)+FVector(0.,0.,9.+6.*Open-6.*Low); Spot.Z=FMath::Max(Spot.Z,FMath::Max(0.,Terrain(Spot.X,Spot.Y))+2.);
        Camera->SetWorldLocationAndRotation(Spot*100.,(Aim-Spot).Rotation()); Camera->SetFieldOfView(70.f);
    }
    Camera->PostProcessSettings.MotionBlurAmount=.05f; ViewClip=.1;
    // Or out of his own eyes, all the way up and all the way home (IslandSeat.h): Q, as in every ride.
    const FTransform Sits=RaketSeat(0); const FVector At=Sits.GetLocation()*.01,Ahead=Sits.GetUnitAxis(EAxis::X),Skyward=Sits.GetUnitAxis(EAxis::Z);
    PerchCamera({310+int(Home),{At.X,At.Y,At.Z},{Ahead.X,Ahead.Y,Ahead.Z},{Skyward.X,Skyward.Y,Skyward.Z}},0,Dt); S.bOwn=OwnPerch.in>.55;
}
