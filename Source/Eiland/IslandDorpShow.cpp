// The villages, drawn and heard: the cabins on their rope, sledges in the gutter, bells that jump up when he hits them, the carts of the mine, swing doors, the
// church bell, smoke and sparks; and his own picture while something carries him. Game.dorp (IslandDorp.cpp) moves it all.
#include "IslandGame.h"
#include "IslandNaamklank.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

namespace dorpshow
{
struct FKindOf { const TCHAR* Mesh; int Count; float Cull; };
// In the order of FDorpShow::EKind.
constexpr FKindOf Kinds[]={{TEXT("Kabelbak"),2,160000.f},{TEXT("Bergslee"),13,30000.f},{TEXT("Kar"),Dorp::Carts,60000.f},{TEXT("Karkop"),1,40000.f},{TEXT("Kerkklok"),32,26000.f},{TEXT("Goudklomp"),24,16000.f},{TEXT("Klapdeur"),4,14000.f},
    {TEXT("Wieken"),1,120000.f},{TEXT("Wiekschommel"),Dorp::Wieken,40000.f},{TEXT("Big"),Dorp::Biggen,14000.f},{TEXT("Ei"),6,5000.f},{TEXT("Mand"),1,8000.f},{TEXT("Melkspiegel"),1,5000.f},
    {TEXT("Wielnieuw"),16,12000.f},{TEXT("Wieloud"),16,12000.f},{TEXT("Wissellamprood"),16,16000.f},{TEXT("Wissellampgroen"),16,16000.f},{TEXT("Zwaaivlag"),2,30000.f},{TEXT("Frietzak"),2,6000.f},
    {TEXT("Koepel"),1,160000.f},{TEXT("Hijsvlag"),1,60000.f},{TEXT("Vaantje"),40,14000.f},{TEXT("Schanslampaan"),Dorp::Lampen,120000.f},{TEXT("Schanslampuit"),Dorp::Lampen,60000.f},{TEXT("Liftvloer"),1,30000.f},{TEXT("Emmer"),1,60000.f},
    {TEXT("Optocht0"),1,40000.f},{TEXT("Optocht1"),1,40000.f},{TEXT("Slinger"),2,12000.f},{TEXT("Wijzergroot"),4,60000.f},{TEXT("Wijzerklein"),4,60000.f},
    {TEXT("Tong"),1,40000.f},{TEXT("Liftton"),1,40000.f},{TEXT("Touwtje"),1,30000.f},{TEXT("Greep"),1,30000.f},{TEXT("Deksel"),1,12000.f},{TEXT("Kruis"),8,30000.f},{TEXT("Kuil"),8,20000.f},
    {TEXT("Vondst0"),2,12000.f},{TEXT("Vondst1"),2,12000.f},{TEXT("Vondst2"),2,12000.f},{TEXT("Vondst3"),2,12000.f},{TEXT("Vondst4"),2,12000.f},{TEXT("Vondst5"),2,12000.f},{TEXT("Vondst6"),2,12000.f},{TEXT("Vondst7"),2,12000.f},{TEXT("Schatvlag"),1,90000.f},
    {TEXT("Vuurbak"),5,90000.f},{TEXT("Vuurbakglas"),5,40000.f},{TEXT("Vuurbed"),5,90000.f},{TEXT("Asplank"),13,30000.f},{TEXT("Naald"),1,20000.f},{TEXT("Tankdruppel"),4,90000.f},
    {TEXT("Lachpaal"),40,40000.f},{TEXT("Lach0"),40,40000.f},{TEXT("Lach1"),40,40000.f},{TEXT("Lach2"),40,40000.f},{TEXT("Lach3"),40,40000.f}};
static_assert(UE_ARRAY_COUNT(Kinds)==FDorpShow::KindCount);
const FTransform Away(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector To(const dorp::V& A) { return FVector(A.x,A.y,A.z); }
// A model that looks along its own +y, put down along a line.
FTransform Along(const dorp::Punt& P,double Up=0.,double Size=1.) { return FTransform(FRotationMatrix::MakeFromYZ(To(P.ahead),To(P.up)).ToQuat(),(To(P.at)+To(P.up)*Up)*100.,FVector(Size)); }
constexpr double WindX=WestX-64.,WindY=WestY+38.,ShaftX=WestX-62.,ShaftY=WestY-78.,HeapX=WestX-19.,HeapY=WestY+27.;
// The tones of the bells on the run: the scale of C, from the lowest.
constexpr double Tone[]={1.,1.12246,1.25992,1.33484,1.49831,1.68179,1.88775,2.};
}

bool AIslandPilot::DressDorp()
{
    auto& S=DorpShow;
    if(S.bTried) return S.Rows[0].Body!=nullptr;
    S.bTried=true;
    for(int k=0;k<FDorpShow::KindCount;k++) {
        const auto& Kind=dorpshow::Kinds[k]; auto& Row=S.Rows[k];
        Row.Body=CastMesh(*FString::Printf(TEXT("/Game/Island/Dorp/SM_Dorp%s.SM_Dorp%s"),Kind.Mesh,Kind.Mesh),Kind.Count,Kind.Cull);
        if(!Row.Body) continue;
        for(int i=0;i<Kind.Count;i++) for(int d=0;d<7;d++) Row.Body->SetCustomDataValue(i,d,d<3?1.f:d<6?-1.f:0.f,false);
        Row.Body->MarkRenderStateDirty();
        Row.Now.Init(dorpshow::Away,Kind.Count); Row.Was=Row.Now;
    }
    const auto One=[&](const TCHAR* Name,const FVector& At,double Heading,float Cull)->UStaticMeshComponent* {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Dorp/SM_Dorp%s.SM_Dorp%s"),Name,Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Mesh) return nullptr;
        auto* Body=NewObject<UStaticMeshComponent>(this);
        Body->SetupAttachment(GetRootComponent()); Body->SetMobility(EComponentMobility::Movable); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetStaticMesh(Mesh); Body->SetRelativeLocationAndRotation(At*100.,FRotator(0.,Heading,0.)); if(Cull>0.f) Body->SetCullDistance(Cull);
        Body->RegisterComponent(); return Body;
    };
    for(const dorp::Huis& H:dorp::Huizen()) {
        dorp::V At;
        if(!std::strcmp(H.naam,"Kerk") && dorp::Vind(H,"Klok",At)) S.Clock=One(TEXT("Kerkklok"),dorpshow::To(At),FMath::RadiansToDegrees(H.yaw)-90.,40000.f);
        static const struct { const char* Name; int Kind; } Ways[]={{"Rook0",0},{"Rook1",0},{"Damp0",1},{"Vlam0",3},{"Vlam1",3},{"Fakkel0",3},{"Fakkel1",3}};
        for(const auto& W:Ways) if(dorp::Vind(H,W.Name,At)) S.Smokes.Add({dorpshow::To(At),W.Kind,0.});
        if(dorp::Vind(H,"Vuur",At)) S.Smokes.Add({dorpshow::To(At),2,0.});
    }
    for(const dorp::V& F:dorp::Fakkels()) S.Smokes.Add({dorpshow::To(F),3,0.});
    S.Smokes.Add({FVector(TreasureX+dorp::KampX,TreasureY+dorp::KampY,Ground+.05),2,0.});            // the fire of the pirates
    S.Smokes.Add({FVector(SummitX-19.,SummitY+28.,SummitTop+.05),2,0.});                 // the fire on the summit
    using namespace dorpshow;
    S.Smokes.Add({FVector(WestX+75.,WestY+36.,WestHigh+.05),2,0.});                       // the fire of the diggers
    for(int i=0;i<2;i++) S.Wheel[i]=One(TEXT("Schachtrad"),FVector(ShaftX+(i?.31:-.31),ShaftY,Terrain(ShaftX,ShaftY)+14.8),180.,60000.f);
    S.Vane=One(TEXT("Windkop"),FVector(WindX,WindY,WestHigh+11.6),0.,60000.f);
    S.Sails=One(TEXT("Windrad"),FVector(WindX,WindY,WestHigh+11.6),0.,60000.f);
    S.Heap=One(TEXT("Goudberg"),FVector(HeapX,HeapY,WestHigh+.55),0.,40000.f);
    {
        const auto& All=dorp::Zonnebloemen(); const int N=int(All.size())+1; S.Stalks=CastMesh(TEXT("/Game/Island/Dorp/SM_DorpZonnestengel.SM_DorpZonnestengel"),N,32000.f); S.Heads=CastMesh(TEXT("/Game/Island/Dorp/SM_DorpZonnekop.SM_DorpZonnekop"),N,32000.f);
        TArray<FTransform> Stand; for(int i=0;i<N;i++) {
            const bool Giant=i==N-1; const FVector At=Giant?FVector(VillageX+dorp::ReusX,VillageY+dorp::ReusY,0.):FVector(All[size_t(i)].at.x,All[size_t(i)].at.y,0.); const double Size=Giant?2.35:All[size_t(i)].maat,Yaw=Giant?PI:All[size_t(i)].yaw,H=Terrain(At.X,At.Y);
            Stand.Add(FTransform(FQuat(FVector::UpVector,Yaw+i*2.4),FVector(At.X,At.Y,H)*100.,FVector(Size))); S.HeadAt.Add(FVector(At.X,At.Y,H+2.3*Size)); S.HeadYaw.Add(float(Yaw)); S.HeadNod.Add(9.f); S.HeadSize.Add(float(Size));
        }
        for(auto* Body:{S.Stalks,S.Heads}) if(Body) { for(int i=0;i<N;i++) for(int d=0;d<7;d++) Body->SetCustomDataValue(i,d,d<3?1.f:d<6?-1.f:0.f,false); Body->MarkRenderStateDirty(); }
        if(S.Stalks) { S.Stalks->BatchUpdateInstancesTransforms(0,Stand,Stand,true,true,true); S.Stalks->SetVisibility(true); }
        S.HeadWas.Init(FTransform(FQuat::Identity,FVector(0.,0.,-90000.)),N); if(S.Heads) S.Heads->SetVisibility(true);
    }
    for(float& T:S.Rang) T=-1.f;
    for(float& T:S.Took) T=-1.f;
    return S.Rows[0].Body!=nullptr;
}

void AIslandPilot::AnimateDorp(double Dt)
{
    using K=FDorpShow; using namespace dorpshow;
    auto& S=DorpShow; auto& D=Game.dorp;
    if(D.things.empty() || !DressDorp()) return;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const bool Shown=!bGarage && !bDress, Moves=Dt>0. || S.bNew;
    const bool Winter=Shown && FMath::Abs(Eye.X+1000.)<1500. && FMath::Abs(Eye.Y+2400.)<1500., Gold=Shown && FMath::Abs(Eye.X-WestX)<1100. && FMath::Abs(Eye.Y-WestY)<1100.,Farm=Shown && FMath::Abs(Eye.X-FarmX)<1200. && FMath::Abs(Eye.Y-FarmY)<1200.;
    const bool Race=Shown && ((FMath::Abs(Eye.X-TrackStartX)<500. && FMath::Abs(Eye.Y-TrackStartY)<500.) || (FMath::Abs(Eye.X-CircuitX)<700. && FMath::Abs(Eye.Y-CircuitY)<800.));
    const bool Sea=Shown && FMath::Abs(Eye.X-BeachX)<700. && FMath::Abs(Eye.Y-BeachY)<700.;
    const bool Zon=Shown && FMath::Abs(Eye.X-VillageX)<700. && FMath::Abs(Eye.Y-VillageY)<700.;
    const bool Schat=Shown && D.heeftSchedel && FMath::Abs(Eye.X-TreasureX)<800. && FMath::Abs(Eye.Y-TreasureY)<800.;
    const bool Fire=Shown && D.geiser>=0 && FMath::Abs(Eye.X-VolcanoX-130.)<900. && FMath::Abs(Eye.Y-VolcanoY+80.)<900.;
    const bool New=S.bNew || Fire!=S.bVuur || Schat!=S.bSchat || Zon!=S.bZon || Winter!=S.bWinter || Gold!=S.bGold || Farm!=S.bFarm || Race!=S.bRace || Sea!=S.bSea; S.bNew=false; S.bVuur=Fire; S.bSchat=Schat; S.bZon=Zon; S.bRace=Race; S.bSea=Sea; S.bWinter=Winter; S.bGold=Gold; S.bFarm=Farm;
    if(Moves || New) {
        for(auto& R:S.Rows) for(auto& T:R.Now) T=Away;
        S.bTank=S.bBord=false;
        const auto Put=[&](int Kind,int i,const FTransform& At) { auto& R=S.Rows[Kind]; if(R.Now.IsValidIndex(i)) R.Now[i]=At; };
        if(Winter) {
            for(int k=0;k<2;k++) {
                const dorp::Punt P=D.InCabin(k,0.,0.,dorp::Hang); Put(K::Cabin,k,Along(P));
            }
        }
        for(int Run=0;Run<dorp::Sleebanen;Run++) if(Run?Fire:Winter) {
            // Sledges: one that waits in the gutter, a few beside it, his own, and those of his friends. On the volcano they are boards of iron, and gongs hang over the run.
            int n=0; const int What=Run?K::Board:K::Sledge; const auto Ride=[&](double At,double W,double Hop) { Put(What,n++,Along(Dorp::OnSledge(At,W,Hop,Run),.02)); };
            const bool Mine=D.on==Dorp::Sledge && D.slee.baan==Run; if(Mine) Ride(D.slee.s,D.slee.w,D.slee.hop);
            bool Free=!Mine || D.slee.s>6.;
            for(const auto& A:D.anderen) if(A.rijdt && !A.achterop && A.baan==Run && A.age<1.2) { Ride(A.s,A.w,A.hop); if(A.s<6.) Free=false; }
            if(Free) Ride(1.5,0.,0.);
            const dorp::Punt Start=dorp::Slee(Run).On(1.5); const FVector F(Start.ahead.x,Start.ahead.y,0.),Side=FVector(-F.Y,F.X,0.).GetSafeNormal();
            if(Run) { for(const dorp::Huis& H:dorp::Huizen()) if(!std::strcmp(H.naam,"Vuurtop")) for(int i=0;i<4;i++) Put(What,n++,FTransform(FQuat(FVector::UpVector,H.yaw-PI*.5+.25*((i*37)%5-2)),To(dorp::Buiten(H,12.2+i*1.15,11.2,.08))*100.)); }
            else for(int i=0;i<4;i++) {
                const FVector At=To(Start.at)+Side*(i<2?3.1+i*.95:-3.2-(i-2)*.95)+F.GetSafeNormal()*(-1.4+.25*i); const double G=FMath::Max(Terrain(At.X,At.Y),Start.at.z-1.2);
                Put(What,n++,FTransform(FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(F.Y,F.X))-90.+(i*37)%23-11.,0.),FVector(At.X,At.Y,G+.02)*100.));
            }
            // The bells over the ice. When he hits one it jumps up, turns round and is gone; the next run they hang there again.
            const auto& Bells=dorp::Bellen(Run); const uint32 Had=Mine?D.slee.gehad:0u;
            for(int i=0;i<FMath::Min(32,int(Bells.size()));i++) {
                const auto& B=Bells[size_t(i)]; float& T=S.Rang[i];
                if(!(Had>>i&1u)) T=-1.f; else T=T<0.f?.001f:T+float(Dt);
                if(T>.7f) continue;
                dorp::Punt P=Dorp::OnSledge(B.s,B.w,0.,Run); const FVector At=To(P.at);
                if(FVector::DistSquared(At,Eye)>230.*230.) continue;
                const double Up=T<0.f?0.:T, Sway=.13*FMath::Sin(Game.time*2.1+i*1.7)+(T<0.f?0.:9.*Up), Size=.46*(T<0.f?1.:FMath::Max(.02,1.+.6*FMath::Sin(Up*4.4)-1.35*Up*Up*2.));
                const FQuat Turn=FQuat(FVector::UpVector,FMath::Atan2(P.ahead.y,P.ahead.x)-PI*.5+Up*14.)*FQuat(FVector::ForwardVector,Sway);
                Put(K::Bell,i,FTransform(Turn,(At+To(P.up)*(1.22+3.2*Up))*100.,FVector(Size)));
            }
        }
        // The great drop over the filling station: it turns, and while it fills somebody's tank it spins and hops for joy.
        int Nth=0; for(const dorp::Huis& H:dorp::Huizen()) if(dorp::V At;!std::strcmp(H.naam,"Tankplek") && dorp::Vind(H,"Druppel",At)) {
            const int k=Nth++; if(k>=4 || !Shown || FVector::DistSquared(To(At),Eye)>800.*800.) continue;
            S.bTank=true;
            auto& O=S.Drops[k]; double Busy=0.; for(const auto& T:D.things) if(T.kind==Dorp::Kind::Tank && T.clock>Dorp::Napret && std::hypot(T.at.x-H.x,T.at.y-H.y)<20.) Busy=1.;
            O.V+=((Busy>0.?5.5:.6)-O.V)*(1.-FMath::Exp(-Dt*2.5)); O.Turn=FMath::Fmod(O.Turn+O.V*Dt,2.*PI); O.Up+=(Busy-O.Up)*(1.-FMath::Exp(-Dt*4.));
            const double Hop=FMath::Abs(FMath::Sin(Game.time*7.))*O.Up,Wide=1.+.05*FMath::Sin(Game.time*2.+k)-.10*Hop;
            Put(K::Drop,k,FTransform(FQuat(FVector::UpVector,O.Turn),(To(At)+FVector(0.,0.,.55*Hop))*100.,FVector(Wide,Wide,2.-Wide)));
        }
        // The signs that laugh at whoever comes by fast.
        if(Shown) for(int i=0;i<int(D.borden.size()) && i<40;i++) {
            const auto& B=D.borden[size_t(i)]; const FVector At=To(B.at); if(!B.er || FVector::DistSquared(At,Eye)>420.*420.) continue;
            S.bBord=true;
            const FQuat Bend(FVector(-FMath::Sin(B.kant),FMath::Cos(B.kant),0.),B.buig), Front(FVector::UpVector,B.yaw-PI*.5);
            const bool Near=FVector::DistSquared(At,Eye)<140.*140.; const double Beat=B.hoe==0?(Near?.02*FMath::Sin(Game.time*1.6+i):0.):B.hoe==1?0.:.05*(B.hoe-1)*FMath::Sin(Game.time*(B.hoe==3?17.:12.)), Nod=B.hoe==0?.10+(Near?.05*FMath::Sin(Game.time*1.6+i):0.):B.hoe>=2?.10*FMath::Sin(Game.time*13.):0.;
            Put(K::SignPost,i,FTransform(Bend*Front,At*100.));
            Put(K::Face0+FMath::Clamp(B.hoe,0,3),i,FTransform(Bend*FQuat(FVector::UpVector,B.toer)*Front*FQuat(FVector::ForwardVector,-Nod),(At+Bend.RotateVector(FVector(0.,0.,Dorp::Bordhoog)))*100.,FVector(1.+Beat+.08*B.hoe)));
        }
        if(Fire) {
            // The cabins of the rack railway. Whoever rides has one round him; at either end a spare one waits, and rolls back into its shed when somebody comes up to it.
            const dorp::Baan& Rack=dorp::Vuurspoor(); const double Long=Rack.Long(); int n=0;
            const auto Cab=[&](const FVector& Floor,const FVector& Way,const FVector& Slope,double Rock) {
                if(n>=5) return;
                const FQuat Turn=FQuat(FVector::UpVector,FMath::Atan2(Way.Y,Way.X)-PI*.5); const FTransform Body(Turn*FQuat(FVector::ForwardVector,Rock),Floor*100.);
                Put(K::FireCab,n,Body); Put(K::FireGlass,n,Body); const FVector Flat=FVector(-Way.Y,Way.X,0.).GetSafeNormal();
                Put(K::FireBogie,n,FTransform(FRotationMatrix::MakeFromYZ(Slope,FVector::CrossProduct(Slope,Flat)).ToQuat(),(Floor+FVector(0.,0.,1.25))*100.)); ++n;
            };
            double Ride[4]; int Riders=0; const Pose& Me=Game.Player();
            if(Game.riding>=0 && !FCStringAnsi::Strcmp(Game.chutes[size_t(Game.riding)].id,"vuurbaan")) Ride[Riders++]=FMath::Max(0.,Rack.Near(Me.x,Me.y,Me.z,3.8,3.));
            for(const auto& F:Game.company.all) if(F.here && Riders<3) { double Off=0.; const double At=Rack.Near(F.x,F.y,F.z,1.,2.,&Off); if(At>=0. && FMath::Abs(Off)<.6) Ride[Riders++]=At; }
            for(int i=0;i<Riders;i++) { const dorp::Punt P=Rack.On(Ride[i]); Cab(To(P.at),To(P.ahead),To(P.ahead),.012*FMath::Sin(Game.time*7.)); }
            for(int End=0;End<2;End++) {
                double Close=1.e9; for(int i=0;i<Riders;i++) Close=FMath::Min(Close,End?Long-Ride[i]:Ride[i]);
                const bool At=Close<2.5; if(At) S.Shed[End]=1.; else if(S.bAtStop[End] && Close>45.) S.Shed[End]=0.; else S.Shed[End]=FMath::FInterpConstantTo(S.Shed[End],Close<45.?1.:0.,Dt,.45); S.bAtStop[End]=At;
                const dorp::Punt P=Rack.On(End?Long:0.); FVector Way=To(P.ahead); Way.Z=0.; Way=Way.GetSafeNormal(); const double In=FMath::SmoothStep(0.,1.,S.Shed[End]); Cab(To(P.at)+Way*(End?1.:-1.)*dorp::VuurStal*In,Way,Way,0.);
            }
            // The needle, restless with every landing.
            if(D.beving>=0) for(const dorp::Huis& H:dorp::Huizen()) if(dorp::V At;!std::strcmp(H.naam,"Vuurtop") && dorp::Vind(H,"Naald",At)) {
                const auto& T=D.things[size_t(D.beving)]; const double Wild=D.uitbarsting<9.?1.-D.uitbarsting/9.:0.,Swing=(.03+.55*T.a*(.5+.5*T.v)+.55*T.v+.9*Wild)*FMath::Sin(Game.time*(11.+9.*T.v+8.*Wild))+.05*FMath::Sin(Game.time*1.3);
                Put(K::Needle,0,FTransform(FQuat(FVector::UpVector,H.yaw-PI*.5)*FQuat(FVector::RightVector,FMath::Clamp(Swing,-.95,.95)),To(At)*100.));
            }
        }
        if(Winter) {
            if(S.Clock) for(const auto& T:D.things) if(T.kind==Dorp::Kind::Kerkklok) S.Clock->SetRelativeRotation(FQuat(FVector::UpVector,T.yaw-PI*.5)*FQuat(FVector::ForwardVector,T.a));
        }
        if(Winter) {
            // ---- The summit. The dome looks for a star, the flag climbs its pole, the lamps over the arch count the hundreds of metres, the little flags on the stands wave.
            for(const dorp::Huis& H:dorp::Huizen()) if(!std::strcmp(H.naam,"Sterrenwacht")) { dorp::V At; if(dorp::Vind(H,"Koepel",At)) { double Yaw=H.yaw-PI*.5-.6; for(const auto& T:D.things) if(T.kind==Dorp::Kind::Ster) Yaw+=T.a; Put(K::Dome,0,FTransform(FQuat(FVector::UpVector,Yaw),To(At)*100.)); } }
            const double Wind=.35+Game.weather.wind;
            for(const auto& T:D.things) if(T.kind==Dorp::Kind::Hijs) {
                const double C=FMath::Cos(T.yaw),Q=FMath::Sin(T.yaw); const FVector Mast(T.at.x-1.35*C,T.at.y-1.35*Q,T.at.z+2.2+8.*FMath::SmoothStep(0.,1.,T.a));
                Put(K::Hoisted,0,FTransform(FQuat(FVector::UpVector,.7+.16*FMath::Sin(Game.time*1.1)+.07*FMath::Sin(Game.time*3.7))*FQuat(FVector::ForwardVector,.10*FMath::Sin(Game.time*(3.+2.*Wind)))*FQuat(FVector::RightVector,.10+.05*FMath::Sin(Game.time*2.3)),Mast*100.,FVector(T.a>=1.?1.35:1.)));
            }
            S.Joy+=((D.vlucht.juich>0.?1.:0.)-S.Joy)*(1.-FMath::Exp(-Dt*(D.vlucht.juich>0.?6.:1.1)));
            int nLet=0; const auto& Crowd=dorp::Kijkers();
            for(size_t i=0;i<Crowd.size();i++) if(Crowd[i].vlag) {
                const auto& P=Crowd[i]; const double H=FMath::DegreesToRadians(P.yaw),Beat=Game.time*(2.2+.3*(i%5)+7.*S.Joy)+i*1.7; const FVector F(FMath::Cos(H),FMath::Sin(H),0.),Right(-F.Y,F.X,0.);
                Put(K::FlagLet,nLet++,FTransform(FQuat(FVector::UpVector,H+PI*.5+.3*FMath::Sin(Beat*.7))*FQuat(FVector::RightVector,(.12+.62*S.Joy)*FMath::Sin(Beat)),(To(P.at)+F*.24+Right*.36+FVector(0.,0.,1.02+.62*S.Joy+.05*S.Joy*FMath::Sin(Beat*2.)))*100.));
            }
            for(int i=0;i<Dorp::Lampen;i++) {
                const double W=-9.9+2.2*i,Up=FMath::Abs(W)<6.5?11.32:1.62+9.4*FMath::Sqrt(1.-FMath::Square(W/11.2)); const bool On=i<D.vlucht.lampen;
                Put(On?K::LampOn:K::LampOff,i,FTransform(FQuat::Identity,FVector(SummitX+8.,SummitY+W,SummitTop+Up)*100.,FVector(On?1.15+.12*FMath::Sin(Game.time*6.-i*.6):1.)));
            }
            // The floor of the lift: under his feet while it carries him, and otherwise where somebody may need it next.
            const FVector Lift(SummitX-66.9,SummitY+8.5,0.); const dorp::V Me{Game.Player().x,Game.Player().y,Game.Player().z}; const bool Near=Game.active==Foot && FVector2D(Me.x-Lift.X,Me.y-Lift.Y).Size()<12.;
            const bool Inside=Near && Game.Lifting() && FVector2D(Me.x-Lift.X,Me.y-Lift.Y).Size()<.6; const double Low=SummitTop+14.03,High=SummitTop+30.92; if(S.LiftZ<Low) S.LiftZ=Low;
            if(Inside) S.LiftZ=FMath::Clamp(Me.z-.10,Low,High); else if(!Game.Lifting()) S.LiftZ=FMath::FInterpConstantTo(S.LiftZ,Near && Me.z>SummitTop+24.?High:Low,Dt,5.);
            Put(K::LiftFloor,0,FTransform(FRotator(0.,90.,0.),FVector(Lift.X,Lift.Y,S.LiftZ)*100.));
        }
        if(Gold) {
            for(int k=0;k<Dorp::Carts;k++) Put(K::Cart,k,Along(D.InCart(k,0.,0.,0.)));
            Put(K::Head,0,Along(D.InCart(0,0.,0.,0.)));
            const auto& Lumps=dorp::Klompen(); const uint32 Had=D.on==Dorp::Train?D.geraapt:0u;
            for(int i=0;i<FMath::Min(24,int(Lumps.size()));i++) {
                const auto& L=Lumps[size_t(i)]; float& T=S.Took[i]; if(!(Had>>i&1u)) T=-1.f; else T=T<0.f?.001f:T+float(Dt);
                if(T>.35f) continue;
                const dorp::Punt P=dorp::Mijn().On(L.s); const FVector Up=To(P.up),Right=FVector::CrossProduct(Up,To(P.ahead)),At=To(P.at)+Right*L.w*1.12+Up*(1.12+(T>0.f?1.6*T:0.));
                Put(K::Lump,i,FTransform(FRotator(0.,Game.time*70.+i*40.,0.),At*100.,FVector(1.25*(T>0.f?FMath::Max(.02,1.-T*2.6):1.))));
            }
            int n=0;
            for(const auto& T:D.things) if(T.kind==Dorp::Kind::Deur) for(int Leaf=0;Leaf<2;Leaf++) {
                // Two leaves on their hinges, one from each side; both turn the way he pushes.
                const double Co=FMath::Cos(T.yaw),Si=FMath::Sin(T.yaw),X=Leaf?1.:-1.,H=FMath::RadiansToDegrees(T.yaw)-90.,A=FMath::RadiansToDegrees(T.a);
                Put(K::Door,n++,FTransform(FRotator(0.,Leaf?H+180.-A:H+A,0.),FVector(T.at.x+X*Si,T.at.y-X*Co,T.at.z)*100.));
            }
            // The wheels over the shaft turn with the train, the mill with the wind; the heap of gold grows.
            S.Turn=FMath::Fmod(S.Turn+Dt*(.35+D.trein.v*.32),2.*PI);
            for(int i=0;i<2;i++) if(S.Wheel[i]) S.Wheel[i]->SetRelativeRotation(FQuat(FVector::UpVector,PI)*FQuat(FVector::ForwardVector,i?-S.Turn:S.Turn));
            S.Aim=.5+.35*FMath::Sin(Game.time*.043)+.12*FMath::Sin(Game.time*.19); S.Blow=FMath::Fmod(S.Blow+Dt*(1.6+1.1*FMath::Sin(Game.time*.11)+2.5*Game.weather.wind),2.*PI);
            const FQuat Vane(FVector::UpVector,S.Aim);
            if(S.Vane) S.Vane->SetRelativeRotation(Vane);
            if(S.Sails) S.Sails->SetRelativeLocationAndRotation(FVector(WindX,WindY,WestHigh+11.6)*100.+Vane.RotateVector(FVector(0.,74.,0.)),Vane*FQuat(FVector::RightVector,S.Blow));
            if(S.Heap && FMath::Abs(D.berg-S.Grown)>.002) { S.Grown=S.Grown<0.?D.berg:FMath::FInterpTo(S.Grown,D.berg,Dt,1.6); const double Big=.38+.66*S.Grown; S.Heap->SetRelativeScale3D(FVector(FMath::Min(1.,.55+.5*S.Grown),FMath::Min(1.,.55+.5*S.Grown),Big)); }
        }
        if(Farm && D.molen.er) {
            const auto& M=D.molen; const double A=D.WiekHoek(0),Co=FMath::Cos(M.yaw),Si=FMath::Sin(M.yaw);
            const FVector Front(Co,Si,0.),Up(FMath::Sin(A)*Si,-FMath::Sin(A)*Co,FMath::Cos(A));
            Put(K::Mill,0,FTransform(FRotationMatrix::MakeFromYZ(Front,Up).ToQuat(),FVector(M.as.x,M.as.y,M.as.z)*100.));
            for(int i=0;i<Dorp::Wieken;i++) {
                // The empty ones rock a little; his own the way he makes it go.
                const double Zw=D.on==Dorp::Wiek && M.wiek==i?M.zw:.07*FMath::Sin(Game.time*1.9+i*1.6); const dorp::Punt P=D.Schommel(i,Zw);
                Put(K::Swing,i,FTransform(FRotationMatrix::MakeFromYZ(To(P.ahead),To(P.up)).ToQuat(),(To(P.at)+To(P.up)*Dorp::Hangt)*100.));
            }
            for(int i=0;i<Dorp::Biggen && D.stal>=0;i++) {
                double Yaw=0.; const dorp::V P=D.BigAt(i,&Yaw); const auto& B=D.biggen[size_t(i)];
                // It trots: up and down with every step, nose down when it roots, nose up in the air.
                const double Trot=FMath::Clamp(B.v/3.,0.,1.),Step=Game.time*(9.+5.*Trot)+i*1.9,Nose=B.hop>0.?FMath::Clamp(B.dhop*.12,-.35,.35):B.v<.15 && B.blij<=0.?-.16*FMath::Max(0.,FMath::Sin(Game.time*1.3+i*2.1)):.06*Trot*FMath::Sin(Step);
                const FQuat Turn=FQuat(FVector::UpVector,Yaw-PI*.5)*FQuat(FVector::ForwardVector,Nose)*FQuat(FVector::RightVector,.07*Trot*FMath::Sin(Step*.5));
                Put(K::Pig,i,FTransform(Turn,FVector(P.x,P.y,P.z+.045*Trot*FMath::Abs(FMath::Sin(Step)))*100.,FVector(1.12+.05*(i%3))));
            }
            for(const auto& T:D.things) {
                const double C=FMath::Cos(T.yaw),Q=FMath::Sin(T.yaw); const auto Out=[&](double X,double Y,double Z) { return FVector(T.at.x+X*Q+Y*C,T.at.y-X*C+Y*Q,T.at.z+Z); };
                if(T.kind==Dorp::Kind::Ei) {
                    const FVector Basket=Out(.72,.95,-.86); Put(K::Basket,0,FTransform(FRotator(0.,30.,0.),Basket*100.));
                    for(int i=0;i<T.count && i<6;i++) {
                        const double Ang=i*2.*PI/5.,Rad=i<5?.115:0.; const FVector Lies=Basket+FVector(FMath::Cos(Ang)*Rad,FMath::Sin(Ang)*Rad,i<5?.115:.17); FVector At=Lies; double Roll=60.+i*50.;
                        if(i==T.count-1 && T.clock>.4) { const double U=FMath::Clamp((1.3-T.clock)/.9,0.,1.); At=FMath::Lerp(Out(0.,0.,.06),Lies,U)+FVector(0.,0.,1.5*U*(1.-U)); Roll+=U*540.; }
                        Put(K::Egg,i,FTransform(FRotator(Roll,i*70.,0.),At*100.,FVector(1.15)));
                    }
                } else if(T.kind==Dorp::Kind::Melk) { S.Pail+=(T.a-S.Pail)*(1.-FMath::Exp(-5.*Dt)); if(S.Pail>.01) { const double Big=.80+.28*S.Pail; Put(K::Milk,0,FTransform(FRotator::ZeroRotator,Out(.45,-.05,.035+.27*S.Pail)*100.,FVector(Big,Big,1.))); } }
            }
        }
        if(Race) {
            int nFlag=0,nChips=0,nWheel=0;
            for(size_t i=0;i<D.things.size();i++) {
                const auto& T=D.things[i]; const double C=FMath::Cos(T.yaw),Q=FMath::Sin(T.yaw),H=FMath::RadiansToDegrees(T.yaw)-90.; const auto Out=[&](double X,double Y,double Z) { return FVector(T.at.x+X*Q+Y*C,T.at.y-X*C+Y*Q,T.at.z+Z); };
                const FQuat Stands(FVector::UpVector,FMath::DegreesToRadians(H));
                if(T.kind==Dorp::Kind::Vlag) {
                    // At rest it hangs in its holder and flutters; waved it sweeps from side to side in wide strokes.
                    const double U=FMath::SmoothStep(0.,.35,T.clock)*FMath::SmoothStep(0.,.3,2.8-T.clock),Tilt=.16+.05*FMath::Sin(Game.time*1.7)+U*(.95*FMath::Sin(Game.time*7.5)-.16),Twist=.12*FMath::Sin(Game.time*2.3)+U*.75*FMath::Sin(Game.time*7.5+1.1);
                    Put(K::Flag,nFlag++,FTransform(Stands*FQuat(FVector::RightVector,Tilt)*FQuat(FVector::UpVector,Twist),Out(-.35+.35*(1.-U),.96,1.08+.35*U)*100.));
                } else if(T.kind==Dorp::Kind::Friet) {
                    if(T.clock<=0.) { ++nChips; continue; }
                    const double In=FMath::Min(1.,(3.-T.clock)*4.),Bite=T.clock>2.1?1.:T.clock>1.4?.8:T.clock>.7?.55:FMath::Max(.02,T.clock*.6);
                    Put(K::Chips,nChips++,FTransform(Stands*FQuat(FVector::ForwardVector,.12*FMath::Sin(Game.time*5.)),Out(0.,-.95,1.22+.12*FMath::Sin(In*PI*.5)+.03*FMath::Sin(Game.time*4.))*100.,FVector(1.5*In*Bite)));
                } else if(T.kind==Dorp::Kind::Wiel) {
                    const int k=int(i)-T.eerst,n=nWheel++; const auto& First=D.things[size_t(T.eerst)]; const double Side=k%2?1.:-1.;
                    const bool Runs=First.v>0. && First.v<Dorp::Rijdt; const double Spin=Runs?Game.time*26.*FMath::SmoothStep(0.,1.,First.v):0.;
                    const auto Wheel=[&](int Which,double X,double Z,double Roll,double Size) { Put(Which,n,FTransform(Stands*FQuat(FVector::ForwardVector,Roll),Out(X*Side,0.,Z)*100.,FVector(Size))); };
                    if(!T.count) Wheel(K::WheelOld,0.,0.,0.,FMath::Clamp(1.-T.clock*2.,.02,1.));
                    else {
                        // The gun whirrs, the old one jumps off and rolls away; the new one rolls up and clicks on.
                        const double U=T.clock>0.?1.-T.clock/Dorp::Wissel:1.;
                        if(U<1.) { const double A=FMath::Clamp((U-.18)/.82,0.,1.),Far=2.9*A,Drop=FMath::Max(-.11,.55*FMath::Sin(FMath::Min(1.,A*2.2)*PI)*(1.-A)-.11*FMath::Min(1.,A*3.)); Wheel(K::WheelOld,Far,Drop,(U<.18?-U*90.:0.)-Far*1.6,FMath::Clamp((1.-A)*5.,.02,1.)); }
                        const double B=FMath::SmoothStep(.42,.92,U); if(U>.42) Wheel(K::WheelNew,1.9*(1.-B),-.11*(1.-B),Spin+(1.-B)*9.,1.);
                    }
                    const FVector Lamp=Out(-(k%2?.82:-.82)+(k*.44-.66),.26+(k<2?-1.55:1.50),3.18);
                    const bool Done=T.count && T.clock<=0.; const double Beat=Done && Runs?1.+.25*FMath::Sin(Game.time*14.+k):1.;
                    Put(Done?K::LampGreen:K::LampRed,n,FTransform(FQuat::Identity,Lamp*100.,FVector(Beat)));
                }
            }
        }
        if(Sea && D.heeftEmmer) for(const auto& T:D.things) if(T.kind==Dorp::Kind::Emmer) {
            // It hangs heavier and heavier, trembles when it is nearly full, and over it goes, towards whoever stands before it.
            const double Nearly=T.clock<=0.?FMath::Max(0.,(T.v-.86)/.14):0.,Rock=.03*FMath::Sin(Game.time*1.3)*(1.-T.v)+.10*Nearly*FMath::Sin(Game.time*17.);
            Put(K::Bucket,0,FTransform(FQuat(FVector::UpVector,T.yaw-PI*.5)*FQuat(FVector::ForwardVector,-T.a-Rock),FVector(D.emmer.x,D.emmer.y,D.emmer.z)*100.));
        }
        if(Zon) for(const dorp::Huis& H:dorp::Huizen()) if(!std::strcmp(H.naam,"Zonnetoren")) {
            // The parade: two rings of animals that hop in turn, one hop for every note. The hands show what time it is in the game; two wheels to turn.
            const auto& Q=D.stoet; dorp::V At; if(dorp::Vind(H,"Optocht",At)) for(int k=0;k<2;k++) {
                const double Long=.33/FMath::Clamp(.55+.42*Q.v,.6,1.9),Hop=Q.v>.14 && (Q.toon&1)==k?(Q.feest>0.?.42:.26)*FMath::Sin(PI*FMath::Clamp(Q.noot/Long,0.,1.)):0.;
                Put(k?K::Parade1:K::Parade0,0,FTransform(FQuat(FVector::UpVector,Q.a),FVector(At.x,At.y,At.z+Hop)*100.));
            }
            if(dorp::Vind(H,"Wijzer",At)) for(int k=0;k<4;k++) {
                const FQuat Face(FVector::UpVector,H.yaw-PI*.5+k*PI*.5); const FVector Pin=(To(At)+Face.RotateVector(FVector(0.,3.10,0.)))*100.; const double Hour=Game.weather.hour;
                Put(K::BigHand,k,FTransform(Face*FQuat(FVector::RightVector,2.*PI*FMath::Frac(Hour)),Pin)); Put(K::SmallHand,k,FTransform(Face*FQuat(FVector::RightVector,2.*PI*Hour/12.),Pin));
            }
            int n=0; for(const auto& T:D.things) if(T.kind==Dorp::Kind::Slinger && n<2) Put(K::Crank,n++,FTransform(FQuat(FVector::UpVector,T.a),FVector(T.at.x,T.at.y,T.at.z+1.44)*100.));
        }
        if(Schat) for(const dorp::Huis& H:dorp::Huizen()) if(!std::strcmp(H.naam,"Schedel")) {
            const FQuat House(FVector::UpVector,H.yaw-PI*.5); dorp::V At; const Pose& Me=Game.Player();
            // The tongue gives under whoever lands on it and quivers after.
            S.SoftV+=(-190.*S.Soft-7.5*S.SoftV)*FMath::Min(Dt,.03); S.Soft=FMath::Clamp(S.Soft+S.SoftV*FMath::Min(Dt,.03),-.42,.42);
            Put(K::Tongue,0,FTransform(House,To(D.tong)*100.,FVector(1.-.12*S.Soft,1.-.16*S.Soft,1.+S.Soft)));
            // The barrel: under his feet while it carries him, and otherwise where he may need it.
            if(dorp::Vind(H,"Liftvloer",At)) {
                const bool Near=Game.active==Foot && FVector2D(Me.x-At.x,Me.y-At.y).Size()<14.,Inside=Near && Game.Lifting() && FVector2D(Me.x-At.x,Me.y-At.y).Size()<.7; const double Low=At.z+.02,High=Ground+25.12; if(S.BarrelZ<Low) S.BarrelZ=Low;
                if(Inside) S.BarrelZ=FMath::Clamp(Me.z-.10,Low,High); else if(!Game.Lifting()) S.BarrelZ=FMath::FInterpConstantTo(S.BarrelZ,Near && Me.z>Ground+20.?High:Low,Dt,7.);
                const double Sways=Inside?.05*FMath::Sin(Game.time*2.6):.015*FMath::Sin(Game.time*1.3); const FQuat Hangs=House*FQuat(FVector::ForwardVector,Sways);
                Put(K::Barrel,0,FTransform(Hangs,FVector(At.x,At.y,S.BarrelZ)*100.)); const double Knot=S.BarrelZ+2.47; Put(K::Hoist,0,FTransform(House,FVector(At.x,At.y,Knot)*100.,FVector(1.,1.,FMath::Max(.05,Ground+27.9-Knot))));
            }
            // The grip on the rope to the ship: over whoever hangs on it, and back by itself.
            {
                const bool He=Game.riding>=0 && !FCStringAnsi::Strcmp(Game.chutes[size_t(Game.riding)].id,"schatkabel"); const FVector A=To(dorp::Kabel(0.)),B=To(dorp::Kabel(1.));
                if(He) S.GripU=FMath::Clamp(FVector2D::DotProduct(FVector2D(Me.x-A.X,Me.y-A.Y),FVector2D(B-A))/FVector2D(B-A).SizeSquared(),0.,1.); else S.GripU=FMath::Max(.004,S.GripU-Dt*.14);
                FVector P=To(dorp::Kabel(S.GripU))+FVector(0.,0.,2.1); const FVector F=(To(dorp::Kabel(FMath::Min(1.,S.GripU+.02)))-To(dorp::Kabel(FMath::Max(0.,S.GripU-.02)))).GetSafeNormal(); if(He && Game.ridden<1.5) P=FMath::Lerp(P,FVector(Me.x,Me.y,Me.z+2.1),1.-Game.ridden/1.5);
                Put(K::Grip,0,FTransform(FRotationMatrix::MakeFromXZ(F,FVector::UpVector).ToQuat(),P*100.));
                if(He && Dt>0. && (S.Whirr-=Dt)<=0.) { S.Whirr=.12; Sounds.Play(ESound::coaster_clack,.10,0.,1.15+.05*FMath::Abs(Me.speed)); }
            }
            if(dorp::Vind(H,"Mast",At)) Put(K::SkullFlag,0,FTransform(FQuat(FVector::UpVector,.6+.18*FMath::Sin(Game.time*.7)+.06*FMath::Sin(Game.time*2.9))*FQuat(FVector::ForwardVector,.08*FMath::Sin(Game.time*2.3)),To(At)*100.));
            for(const auto& T:D.things) if(T.kind==Dorp::Kind::Kist && dorp::Vind(H,"Deksel",At)) Put(K::ChestLid,0,FTransform(House*FQuat(FVector::ForwardVector,1.95*FMath::SmoothStep(0.,1.,T.a)+.05*FMath::Sin(Game.time*23.)*FMath::Max(0.,T.clock-5.2)),To(At)*100.));
            int n=0; for(const auto& T:D.things) if(T.kind==Dorp::Kind::Kruis && n<8) {
                const bool Open=T.clock>0.; const FVector P=To(T.at); const FQuat Turn(FVector::UpVector,T.yaw); if(!Open && T.count<2) Put(K::Cross,n,FTransform(Turn,P*100.));
                const double Big=Open?FMath::SmoothStep(0.,3.,T.clock):.30+.70*T.count/double(Dorp::Diep); if(Open || T.count) Put(K::Pit,n,FTransform(Turn,P*100.,FVector(Big*1.1,Big*1.1,.4+.6*Big)));
                const double Up=42.-T.clock; if(Open && Up<Dorp::Zweeft) {
                    // What was in it jumps out, hangs in the air turning round, and is off to the shelf in the skull.
                    const double In=FMath::SmoothStep(0.,.7,Up),Out=FMath::SmoothStep(Dorp::Zweeft-.7,Dorp::Zweeft,Up); Put(K::Find0+FMath::Clamp(int(T.v),0,7),1,FTransform(FQuat(FVector::UpVector,Game.time*2.2),(P+FVector(0.,0.,.1+1.45*In+.30*FMath::Sin(PI*FMath::Min(1.,Up/.7))+.07*FMath::Sin(Game.time*3.)+5.*Out*Out))*100.,FVector(FMath::Max(.02,1.9*In*(1.-Out)))));
                }
                ++n;
            }
            for(int k=0;k<Dorp::Vondsten;k++) if(D.Heeft(k) && dorp::Vind(H,TCHAR_TO_ANSI(*FString::Printf(TEXT("Vondst%d"),k)),At)) { const double Joy=D.schatfeest>0.?FMath::Abs(FMath::Sin(Game.time*7.+k*.9)):D.vondst==k && D.vondstTijd<30.?.35*FMath::Abs(FMath::Sin(Game.time*4.)):0.; Put(K::Find0+k,0,FTransform(House*FQuat(FVector::UpVector,PI*.5+.12*FMath::Sin(Game.time*.8+k)),(To(At)+FVector(0.,0.,.22*Joy))*100.,FVector(1.15))); }
        }
        if(Zon && S.Heads && FVector2D::DistSquared(FVector2D(Eye.X,Eye.Y),FVector2D(VillageX+dorp::ReusX,VillageY+dorp::ReusY))<320.*320.) {
            // Every head looks at the child that is nearest; when nobody is there they look at the square, and at night they sleep. A wave runs from where somebody hopped.
            TArray<FVector,TInlineAllocator<9>> Kids; { const Pose& P=Game.Player(); Kids.Add({P.x,P.y,P.z+1.}); } for(const auto& F:Game.company.all) if(F.here) Kids.Add({F.x,F.y,F.z+1.});
            const double Sleeps=.95*Game.weather.Night(),Most=Dt*2.8; const int N=S.HeadAt.Num(); const auto& Flowers=dorp::Zonnebloemen();
            for(int i=0;i<N;i++) {
                const FVector& At=S.HeadAt[i]; const bool Giant=i==N-1; double Best=Giant?26.:15.,Yaw=Giant?PI:double(Flowers[size_t(i)].yaw),Nod=.26+Sleeps;
                for(const FVector& Kid:Kids) { const double Far=FVector2D::Distance(FVector2D(At.X,At.Y),FVector2D(Kid.X,Kid.Y)); if(Far<Best && Far>.3) { Best=Far; Yaw=FMath::Atan2(Kid.Y-At.Y,Kid.X-At.X); Nod=FMath::Clamp(FMath::Atan2(At.Z-Kid.Z,Far)*.8,-.5,.9); } }
                const double U=D.golf.t-FVector2D::Distance(FVector2D(At.X,At.Y),FVector2D(D.golf.x,D.golf.y))/11.,Lift=U>0. && U<1.1 && D.golf.t<9.?FMath::Sin(PI*U/1.1)*D.golf.hoog:0.;
                float &Now=S.HeadYaw[i],&Down=S.HeadNod[i]; const double Off=FMath::FindDeltaAngleRadians(double(Now),Yaw); Now=float(Now+(New?Off:FMath::Clamp(Off,-Most,Most)*FMath::Min(1.,FMath::Abs(Off)*3.+.1)));
                Down=New || Down>5.f?float(Nod):float(Down+(Nod-Down)*(1.-FMath::Exp(-5.*Dt)));
                const double Shake=Giant?.30*FMath::Sin(Game.time*17.)*FMath::Max(0.,1.-D.golf.t/1.6)*(D.golf.hoog>.9?1.:0.):0.;
                const FTransform T(FQuat(FVector::UpVector,Now-PI*.5+Shake)*FQuat(FVector::ForwardVector,-(Down-.75*Lift))*FQuat(FVector::RightVector,.35*Lift*(i%2?1.:-1.)),At*100.,FVector(S.HeadSize[i]*(1.+.16*Lift)));
                if(!New && T.Equals(S.HeadWas[i],.0015)) continue;
                const FTransform Was=New?T:S.HeadWas[i]; S.Heads->BatchUpdateInstancesTransforms(i,TArray<FTransform>{T},TArray<FTransform>{Was},true,true,false); S.HeadWas[i]=T;
            }
        }
        for(int k=0;k<K::KindCount;k++) {
            auto& R=S.Rows[k]; if(!R.Body) continue;
            const bool Up=k>=K::SignPost?S.bBord:k==K::Drop?S.bTank:k>=K::FireCab?Fire:k>=K::Tongue?Schat:k>=K::Parade0?Zon:k==K::Bucket?Sea:k>=K::Dome?Winter:k>=K::WheelNew?Race:k>=K::Mill?Farm:k==K::Bell?Winter || Fire:k<=K::Sledge?Winter:Gold; if(R.Body->IsVisible()!=Up) R.Body->SetVisibility(Up);
            if(!Up) continue;
            // A row in which nothing moves is laid once more, so that nothing smears, and then left alone.
            bool Still=!New; for(int i=0;Still && i<R.Now.Num();i++) Still=R.Now[i].Equals(R.Was[i],0.);
            if(Still && R.bStill) continue;
            R.bStill=Still;
            for(int i=0;i<R.Now.Num();i++) if(New || FVector::DistSquared(R.Now[i].GetLocation(),R.Was[i].GetLocation())>160000.) R.Was[i]=R.Now[i];
            R.Body->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true);
            R.Was=R.Now;
        }
    }
    if(Dt<=0. || !Shown || (!Winter && !Gold && !Farm && !Race && !Sea && !Zon && !Schat && !Fire && !S.bTank && !S.bBord)) { S.Heard=D.events; return; }
    DorpFires(Dt);
    DorpSounds(Dt);
}

// Smoke from the chimneys, steam over the pans, fires; what somebody just touched.
void AIslandPilot::DorpFires(double Dt)
{
    using Mask=EIslandMask; using Kind=Dorp::Kind;
    auto& S=DorpShow; auto& D=Game.dorp; auto& R=Effects.Random;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    if((S.NextSort-=Dt)<=0.) { S.NextSort=.7; for(auto& One:S.Smokes) One.Far=FVector::Dist(One.At,Eye); S.Smokes.Sort([](const FDorpShow::FSmoke& A,const FDorpShow::FSmoke& B) { return A.Far<B.Far; }); }
    int Chimneys=0;
    for(const auto& One:S.Smokes) {
        if(One.Far>210.) break;
        if(One.Kind==0) { if(++Chimneys<=6) Blijf(EBlijf::Rook,One.At,.55); }
        else if(One.Kind==1) { if(One.Far<70.) Blijf(EBlijf::Stoom,One.At,.4); }
        else if(One.Kind==3) { if(One.Far<95.) Blijf(EBlijf::Fakkel,One.At,1.); }
        else if(One.Far<120.) {
            double Big=.62; for(const auto& T:D.things) if(T.kind==Kind::Vuur && FMath::Abs(T.at.x-One.At.X)<1.5 && FMath::Abs(T.at.y-One.At.Y)<1.5) Big+=.5*FMath::Min(1.,T.clock);
            Blijf(EBlijf::Kampvuur,One.At,Big);
        }
    }
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    for(const auto& T:D.things) {
        const FVector At(T.at.x,T.at.y,T.at.z); if(FVector::DistSquared(At,Eye)>90.*90.) continue;
        if(T.kind==Kind::Douche && T.clock>0.) for(int i=0;i<5;i++) Effects.Emit(At+FVector(Any(-.5,.5),Any(-.5,.5),3.6),FVector(Any(-.3,.3),Any(-.3,.3),Any(-3.,-1.)),FLinearColor(.75f,.9f,1.f,.6f),Mask::Drop,Any(.5,.8),.05,0.,1.f);
        if(T.kind==Kind::Pomp && T.a>.06) { const double C=FMath::Cos(T.yaw),Q=FMath::Sin(T.yaw); for(int i=0;i<3;i++) Effects.Emit(At+FVector(C*.55,Q*.55,.95),FVector(C*Any(.5,.8),Q*Any(.5,.8),Any(-.4,.1))*(.5+T.a),FLinearColor(.75f,.9f,1.f,.6f),Mask::Drop,Any(.35,.55),.05,0.,1.f); }
        if(T.kind==Kind::Goudpan && T.clock>0.) { if(R.FRand()<Dt*16.) Effects.Emit(At+FVector(Any(-.3,.3),Any(-.3,.3),.75),FVector(Any(-.5,.5),Any(-.5,.5),Any(1.,2.)),FLinearColor(1.f,.80f,.25f,1.f),Mask::Glint,Any(.4,.8),.10,0.,.6f); if(R.FRand()<Dt*20.) Effects.Emit(At+FVector(Any(-.3,.3),Any(-.3,.3),.6),FVector(Any(-.6,.6),Any(-.6,.6),Any(.6,1.4)),FLinearColor(.75f,.9f,1.f,.5f),Mask::Drop,.45,.04,0.,1.f); }
    }
    // Milk into the pail; straw that whirls up where he fell in the hay.
    if(S.bFarm) for(const auto& T:D.things) if(T.kind==Kind::Melk && T.clock>.08) {
        const double C=FMath::Cos(T.yaw),Q=FMath::Sin(T.yaw); const FVector Pail(T.at.x+.45*Q-.05*C,T.at.y-.45*C-.05*Q,T.at.z+.3);
        for(int i=0;i<2;i++) Effects.Emit(Pail+FVector(Any(-.03,.03),Any(-.03,.03),.52),FVector(Any(-.05,.05),Any(-.05,.05),-2.4),FLinearColor(1.f,1.f,.97f,.9f),Mask::Drop,.22,.035,0.,.4f);
    }
    // The great bucket: a spout that fills it, a wall of water when it goes over, and he drips for a while.
    if(S.bSea) for(const auto& T:D.things) if(T.kind==Kind::Emmer) {
        const FVector Axle(D.emmer.x,D.emmer.y,D.emmer.z),Front(FMath::Cos(T.yaw),FMath::Sin(T.yaw),0.),Wide(-Front.Y,Front.X,0.); if(FVector::DistSquared(Axle,Eye)>140.*140.) continue;
        if(T.clock<=0. && R.FRand()<Dt*40.) Effects.Emit(Axle+FVector(Any(-.1,.1),Any(-.1,.1),1.55),FVector(Any(-.2,.2),Any(-.2,.2),-2.),FLinearColor(.72f,.90f,1.f,.7f),Mask::Drop,.3,.09,0.,1.f);
        if(T.clock>1.3 && T.clock<3.05 && T.v>.02) for(int i=0;i<14;i++) if(R.FRand()<Dt*75.*(.5+T.v)) Effects.Emit(Axle+Front*Any(.9,1.6)+Wide*Any(-1.3,1.3)+FVector(0.,0.,Any(-.5,.4)),Front*Any(.6,2.6)+Wide*Any(-.7,.7)+FVector(0.,0.,Any(-3.,-.5)),FLinearColor(.74f,.91f,1.f,.75f),Mask::Drop,Any(.8,1.15),Any(.10,.24),.05,1.f);
    }
    if(S.Gush>0.) {
        S.Gush-=Dt; const double Yaw=Any(0.,2.*PI),Far=Any(.4,3.8); const FVector At(D.emmer.x+FMath::Cos(Yaw)*Far,D.emmer.y+FMath::Sin(Yaw)*Far,Ground+.1);
        for(int i=0;i<8;i++) if(R.FRand()<Dt*60.) { const double A=Yaw+i*.8; Effects.Emit(At,FVector(FMath::Cos(A)*Any(1.,5.),FMath::Sin(A)*Any(1.,5.),Any(2.,6.)),FLinearColor(.85f,.95f,1.f,.7f),Mask::Drop,Any(.5,.9),Any(.06,.15),.02,1.f); }
    }
    if(D.nat>0. && Game.active==Foot && !Game.Swimming() && R.FRand()<Dt*(4.+3.*D.nat)) { const Pose& P=Game.Player(); Effects.Emit(FVector(P.x+Any(-.25,.25),P.y+Any(-.25,.25),P.z+Any(.4,1.2)),FVector(0.,0.,-.4),FLinearColor(.78f,.92f,1.f,.7f),Mask::Drop,.4,.035,0.,1.f); }
    if(S.Straw>0.) { S.Straw-=Dt; const FVector At(D.hooi.x,D.hooi.y,D.hooi.z+1.1); for(int i=0;i<4;i++) if(R.FRand()<Dt*60.) Effects.Emit(At+FVector(Any(-1.1,1.1),Any(-1.1,1.1),Any(0.,.5)),FVector(Any(-1.8,1.8),Any(-1.8,1.8),Any(1.5,4.5)),FLinearColor(.95f,.76f,.30f,.95f),Mask::Dust,Any(.7,1.4),.07,.02,.55f); }
    // The skull: its eyes light up when it laughs, and a little at night; gold that leaps from the chest; at the feast a fountain of gold out of its crown.
    if(S.bSchat) for(const dorp::Huis& H:dorp::Huizen()) if(!std::strcmp(H.naam,"Schedel")) {
        dorp::V P; const double Glows=FMath::Max(D.lach<3.2?1.-D.lach/3.2:0.,D.schatfeest>0.?.8+.2*FMath::Sin(Game.time*9.):0.),All=FMath::Max(Glows,.30*Game.weather.Night());
        if(All>.02) for(const char* Eye_:{"Oog0","Oog1"}) if(dorp::Vind(H,Eye_,P)) if(R.FRand()<Dt*26.) { const FVector A=dorpshow::To(P)+FVector(Any(-.5,.5),-1.,Any(-.5,.5)); Effects.Emit(A,FVector(0.,-.4,.1),FLinearColor(1.f,float(.66+.2*Glows),.18f,float(.75*All)),Mask::Glint,.32,float(1.2+1.5*Glows),0.,.0f); }
        if(D.schatfeest>0. && dorp::Vind(H,"Gat",P)) for(int i=0;i<6;i++) if(R.FRand()<Dt*60.) Effects.Emit(dorpshow::To(P)+FVector(Any(-.7,.7),Any(-.7,.7),.3),FVector(Any(-4.,4.),Any(-4.,4.),Any(8.,15.)),FLinearColor(1.f,float(Any(.68,.88)),.16f,1.f),Mask::Glint,Any(2.2,3.6),float(Any(.16,.30)),0.,1.f);
        for(const auto& T:D.things) if(T.kind==Kind::Kist && T.clock>1.2 && T.clock<5.6 && R.FRand()<Dt*34.) Effects.Emit(FVector(T.at.x+Any(-.7,.7),T.at.y+Any(-.3,.3),T.at.z+1.),FVector(Any(-1.2,1.2),Any(-1.5,.2),Any(2.4,5.)),FLinearColor(1.f,float(Any(.70,.88)),.2f,1.f),Mask::Glint,Any(.7,1.1),float(Any(.09,.17)),0.,1.f);
    }
    // A full tank: for half a minute his car leaves a trail of gold.
    if(S.Glans>0.) {
        S.Glans-=Dt; const Pose& P=Game.Player(); const bool Car=Game.active!=Foot && Game.Ride().kind==island::Kind::Car; if(!Car) S.Glans=0.;
        const FVector F(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.),Wide(-F.Y,F.X,0.); if(Car) for(double Sign:{-1.,1.}) if(R.FRand()<Dt*(5.+FMath::Min(26.,FMath::Abs(P.speed)*1.6))) Effects.Emit(FVector(P.x,P.y,P.z+.35)-F*1.9+Wide*Sign*Any(.55,.95),FVector(Any(-.5,.5),Any(-.5,.5),Any(.5,2.2))-F*Any(0.,1.5),FLinearColor(1.f,float(Any(.68,.90)),.25f,1.f),Mask::Glint,Any(.7,1.5),float(Any(.10,.24)),0.,.35f);
    }
    // The geyser, and its pipe that steams while it waits.
    if(S.bVuur && D.geiser>=0) {
        const FVector Pipe(D.pijp.x,D.pijp.y,D.pijp.z); const double Clock=D.things[size_t(D.geiser)].clock,Far=FVector::Dist(Pipe,Eye);
        if(D.Spuiten()) Blijf(EBlijf::Geiser,Pipe,1.25); else if(Far<90.) Blijf(EBlijf::Stoom,Pipe,Clock>0.?.9:.35);
    }
    // Snow that sprays up beside the runners, dust behind the carts.
    if(D.on==Dorp::Sledge || D.on==Dorp::Behind) {
        const auto& Q=D.slee; const bool Ash=Q.baan==1; const dorp::Punt P=Dorp::OnSledge(Q.s,Q.w,Q.hop,Q.baan); const FVector At=dorpshow::To(P.at),F=dorpshow::To(P.ahead),Up=dorpshow::To(P.up),Side=FVector::CrossProduct(Up,F);
        if(Q.hop<=0. && Q.v>4.) for(double Sign:{-1.,1.}) if(R.FRand()<Dt*(10.+Q.v*1.6)) Effects.Emit(At-F*.5+Side*Sign*.34,F*Q.v*.35+Side*Sign*Any(.6,2.)+Up*Any(.8,2.4),Ash?FLinearColor(.16f,.14f,.14f,.5f):FLinearColor(.95f,.97f,1.f,.45f),Mask::Dust,Any(.35,.7),.16,.8,.5f);
        if(Ash && Q.hop<=0. && Q.v>5.) for(double Sign:{-1.,1.}) if(R.FRand()<Dt*(6.+Q.v*2.2)) Effects.Emit(At-F*.8+Side*Sign*.22,F*Q.v*.55+Side*Sign*Any(.3,1.6)+Up*Any(.6,2.6),FLinearColor(1.f,float(Any(.45,.8)),.15f,1.f),Mask::Glint,Any(.25,.6),float(Any(.05,.11)),0.,1.f);
    }
}

void AIslandPilot::DorpSounds(double Dt)
{
    using Say=Dorp::Say; using N=ESound;
    auto& S=DorpShow; auto& D=Game.dorp; auto& R=Effects.Random;
    const FVector Eye=Camera->GetComponentLocation()*.01,Side=Camera->GetRightVector();
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    const auto Sound=[&](N Which,const FVector& At,double Gain,double Reach,double Rate=1.) {
        if(Which==N::Count) return;
        const FVector To=At-Eye; const double Far=To.Size(),K=Gain*FMath::Square(FMath::Clamp(1.06-Far/Reach,0.,1.));
        if(K>.012) Sounds.Play(Which,K,.75*FVector::DotProduct(To/FMath::Max(1.,Far),Side),Rate);
    };
    const auto Loop=[&](N Which,const FVector& At,double Gain,double Reach,double Rate=1.) { const double K=Gain*FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/Reach,0.,1.)); if(Which!=N::Count && K>.01) Sounds.Hold(Which,K,Rate); };
    if(D.events-S.Heard>48 || D.events<S.Heard) S.Heard=FMath::Max(0,D.events-48);
    for(;S.Heard<D.events;++S.Heard) {
        const auto& E=D.ring[size_t(S.Heard&63)]; const FVector At(E.x,E.y,E.z); const double Var=Any(.96,1.05);
        switch(E.what) {
        case Say::Deur: Sound(N::spoor_deur,At,.55,60.,1.1); break;
        case Say::Bel: if(D.slee.baan==1) { Sound(N::dorp_gong,At,.55,140.,1.2*dorpshow::Tone[int(E.size)&7]); Toon(EToon::Vonken,At,.8); break; } Sound(KlankOf(TEXT("dorp_bel"),N::lijn_noot),At,.75,140.,.5*dorpshow::Tone[int(E.size)&7]*(KlankOf(TEXT("dorp_bel"))==N::Count?1.:2.)); Toon(EToon::Glitter,At,.7); break;
        case Say::Vertrek: Sound(N::spoor_gong,At,.6,90.,E.who==2?1.2:1.); break;
        case Say::Aankomst: Sound(N::spoor_gong,At,.5,90.,.8); Sound(N::spoor_deur,At,.5,60.,.9); break;
        case Say::Mast: Sound(N::coaster_clack,At,.45*E.size,110.,.8); break;
        case Say::Val: Sound(N::landing_thud,At,.5*E.size,80.,1.2); Toon(EToon::Sneeuw,At,.6+.5*E.size); break;
        case Say::Tik: Sound(N::blok_klik,At,.35,40.,Var); break;
        case Say::Finish: Sound(N::chime_win,At,.8,200.); Toon(EToon::Confetti,At+FVector(0.,0.,1.6),1.4); Toon(EToon::Sneeuw,At,1.4); break;
        case Say::Juich: Sound(N::kids_yay,At,.5,90.,Var); break;
        case Say::Ketting: Sound(N::coaster_clack,At,.22,60.,1.15*Var); break;
        case Say::Goud: if(E.who==1) { Sound(N::stort,At,.6,80.,1.3); Sound(N::chime_win,At,.7,80.); Toon(EToon::Glitter,FVector(dorpshow::HeapX,dorpshow::HeapY,WestHigh+1.8),2.2); Toon(EToon::Confetti,At+FVector(0.,0.,1.5),1.); }
            else { Sound(N::coin_get,At,.6,90.,.9+.02*FMath::Min(18.,E.size)); Toon(EToon::Glitter,At,.6); } break;
        case Say::Rem: Sound(N::schraap,At,.4,70.); break;
        case Say::Kerkklok: Sound(N::church_bell,At,.35+.5*E.size,420.); break;
        case Say::Klap: Sound(N::gate_creak,At,.32,30.,1.5*Var); break;
        case Say::Piano: if(const N Rag=KlankOf(TEXT("dorp_piano"));Rag!=N::Count) { Sound(Rag,At,.7,60.); break; } else { static const double Song[4][8]={{1.,1.25992,1.49831,2.,1.49831,1.25992,1.,1.49831},{1.49831,1.33484,1.25992,1.12246,1.,1.25992,1.49831,2.},{1.,1.,1.49831,1.49831,1.68179,1.68179,1.49831,1.49831},{1.25992,1.25992,1.33484,1.49831,1.49831,1.33484,1.25992,1.12246}};
            const FVector To=At-Eye; const double K=.7*FMath::Square(FMath::Clamp(1.06-To.Size()/60.,0.,1.)); if(K>.02) for(int i=0;i<16;i++) Sounds.Play(N::piano_note,K*(i%4?.75:1.),.6*FVector::DotProduct(To/FMath::Max(1.,To.Size()),Side),Song[(int(E.size)+(i>=8))&3][i&7],i*.27); break; }
        case Say::Glas: Sound(KlankOf(TEXT("dorp_glas"),N::ding),At,.35*E.size,30.,KlankOf(TEXT("dorp_glas"))==N::Count?1.5*Var:Var); Toon(EToon::Hartjes,At+FVector(0.,0.,.8),.4); break;
        case Say::Hamer: Sound(N::metal_clank,At,.55,90.,1.1+.06*FMath::Frac(E.size)*10.); Toon(EToon::Vonken,At+FVector(0.,0.,.05),.55); break;
        case Say::Plons: Sound(N::splash_big,At,.5,60.,1.15); break;
        case Say::Pan: Sound(N::splash_small,At,.4,35.,1.2*Var); break;
        case Say::Pomp: Sound(KlankOf(TEXT("dorp_zwengel"),N::gate_creak),At,.35,35.,KlankOf(TEXT("dorp_zwengel"))==N::Count?1.2+.2*E.size:1.+.06*E.size); Sound(N::splash_small,At,.3,35.,1.3); break;
        case Say::Stap: Sound(N::snow_step,At,.4,30.,Var); break;
        case Say::Parachute: Sound(N::parachute_open,At,.6,90.); break;
        case Say::Jodel: {
            // He calls into the valley, and the mountains call back: twice, softer and later.
            const N Call=KlankOf(TEXT("dorp_jodel"),N::samen_roep); for(int i=0;i<3;i++) Sounds.Play(Call,.6*FMath::Pow(.45,double(i)),i==1?-.7:i==2?.7:0.,1.+.12*E.size,i*1.45);
            Toon(EToon::Sneeuw,At+FVector(0.,0.,1.),.8); break; }
        case Say::Sneeuw: Sound(N::snow_step,At,.5,40.,.8); break;
        case Say::Fluit: Sound(N::sleigh_bells,At,.5,80.,1.1); break;
        case Say::Glij: break;
        case Say::Knor: Sound(KlankOf(TEXT("dorp_knor"),N::dino_snort),At,.42*E.size,34.,(KlankOf(TEXT("dorp_knor"))==N::Count?1.6:1.05)*Var); if(E.size>1.2) Toon(EToon::Hartjes,At+FVector(0.,0.,.8),.45); break;
        case Say::Melk: Sound(KlankOf(TEXT("dorp_melk"),N::splash_small),At,.3,20.,E.size>0.?1.75:1.6); break;
        case Say::Vol: Sound(N::chime_win,At,.55,50.,1.15); Toon(EToon::Glitter,At+FVector(0.,0.,.7),.9); break;
        case Say::Ei: Sound(KlankOf(TEXT("dorp_kip"),N::hen_cluck),At,.5,40.,Var); Sound(N::blok_klik,At,.25,20.,1.6); break;
        case Say::Hooi: Sound(N::straw_burst,At,.6,50.,Var); S.Straw=.35; break;
        case Say::Zwiep: Sound(N::whoosh,At,.35,40.,1.1*Var); break;
        case Say::Wiel: Sound(N::metal_clank,At,.5,60.,1.65+.1*E.size); Sound(N::whoosh,At,.35,40.,2.1); Toon(EToon::Vonken,At,.7); break;
        case Say::Klaar: Sound(N::engine_sport,At,.7,120.,1.5); Sound(N::chime_win,At,.65,80.,E.size>1.5?1.2:1.); Sound(N::applause_short,At,.5,80.); Toon(EToon::Confetti,At+FVector(0.,0.,1.8),E.size>1.5?1.8:1.2); break;
        case Say::Vlag: Sound(N::whoosh,At,.4,40.,.8); Sound(N::crowd_cheer,At,.6,160.); Plek.RaceCheer=FMath::Max(Plek.RaceCheer,5.); break;
        case Say::Bokaal: Sound(N::chime_win,At,.7,80.,.85); Sound(N::applause_short,At,.55,80.); Toon(EToon::Confetti,At+FVector(0.,0.,4.6),2.2); Toon(EToon::Glitter,At+FVector(0.,0.,3.),1.6); break;
        case Say::Hap: Sound(N::hap,At,.5,25.,Var); break;
        case Say::Hijs: Sound(N::coaster_clack,At,.4,40.,.9+.04*FMath::Min(10.,E.size)); break;
        case Say::Wappert: Sound(N::chime_win,At,.75,120.); Sound(N::applause_short,At,.6,140.); Toon(EToon::Confetti,At+FVector(0.,0.,3.),1.8); break;
        case Say::Koepel: Sound(KlankOf(TEXT("dorp_koepel"),N::gate_creak),At,.5,60.,.6); break;
        case Say::Ster: {
            // There it is: a star that shoots away over the mountain, and a tune of three tones.
            for(int i=0;i<3;i++) Sounds.Play(N::lijn_noot,.6*FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/90.,0.,1.)),0.,dorpshow::Tone[(int(E.size)*2+i*2)&7],i*.22);
            const FVector From=At+FVector(-6.,-34.,34.); for(int i=0;i<26;i++) Effects.Emit(From+FVector(i*1.5,-i*.2,-i*.42),FVector(Any(-.4,.4),Any(-.4,.4),Any(-.8,.2)),FLinearColor(1.f,.95f,.7f,1.f),EIslandMask::Glint,.5+i*.07,.55+.045*i,0.,.1f); break; }
        case Say::Klokje: if(const N Little=KlankOf(TEXT("dorp_kiepbel"));Little!=N::Count) { Sound(Little,At,.5,90.); break; } for(int i=0;i<5;i++) { const double K=.5*FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/90.,0.,1.)); if(K>.02) Sounds.Play(N::ding,K,0.,i%2?1.5:1.25,i*.24); } break;
        case Say::Kiep: Sound(KlankOf(TEXT("dorp_kiep"),N::gate_creak),At,.6,70.,KlankOf(TEXT("dorp_kiep"))==N::Count?.7:1.); Sound(N::whoosh,At,.45,60.,.7); break;
        case Say::Plets: Sound(N::splash_big,At,.35+.65*E.size,120.,.85); Sound(N::kids_yay,At,.35+.4*E.size,90.,Var); Toon(EToon::Plons,FVector(At.X,At.Y,Ground+.1),2.+2.6*E.size); S.Gush=.5+.7*E.size; break;
        case Say::Trom: {
            // A song from warm islands, a note for every tap; with two a third above it, and everybody at the bar claps along.
            static const int Song[]={0,2,4,4,5,4,2,0,2,4,2,0,4,4,5,7,7,5,4,2,4,5,4,2,0,2,4,2,1,0}; const bool Two=E.size>=1000.; const int n=int(E.size)%UE_ARRAY_COUNT(Song); const N Pan_=KlankOf(TEXT("dorp_steeldrum"),N::lijn_noot);
            Sound(Pan_,At,.75,90.,dorpshow::Tone[Song[n]]); if(Two) { Sound(Pan_,At,.55,90.,dorpshow::Tone[FMath::Min(7,Song[n]+2)]); Sound(N::applause_short,At,.4,60.,1.1); Toon(EToon::Hartjes,At+FVector(0.,0.,1.2),.6); }
            Toon(EToon::Glitter,At+FVector(0.,0.,1.1),.4); break; }
        case Say::Slinger: Sound(KlankOf(TEXT("dorp_zwengel"),N::coaster_clack),At,.4,40.,1.1+.12*E.size); break;
        case Say::Klokspel: {
            // Vader Jacob, on bells; in the feast a second voice comes in behind, as it should.
            static const int Song[]={0,2,4,0,0,2,4,0,4,5,7,-9,4,5,7,-9,7,9,7,5,4,0,7,9,7,5,4,0,0,-5,0,-9,0,-5,0,-9}; constexpr int Notes=UE_ARRAY_COUNT(Song); const int n=int(E.size); const N Bell_=KlankOf(TEXT("dorp_klokspel"),KlankOf(TEXT("dorp_bel"),N::lijn_noot)); const double Up=Bell_==N::lijn_noot?1.:2.;
            const auto Note=[&](int k,double Gain) { const int Q=Song[k%Notes]; if(Q!=-9) Sound(Bell_,At,Gain,190.,.5*Up*FMath::Pow(2.,Q/12.)); };
            Note(n,.62); if(E.who==1) { Note(n+Notes-8,.42); if(n%2==0) Toon(EToon::Glitter,At+FVector(Any(-6.,6.),Any(-6.,6.),Any(-3.,3.)),.8); if(n%6==0) Toon(EToon::Confetti,At+FVector(Any(-5.,5.),Any(-5.,5.),2.),1.2); } break; }
        case Say::Feest: Sound(N::chime_win,At,.9,260.,1.1); Sound(N::crowd_cheer,FVector(At.X,At.Y,Ground+2.),.7,160.); Sound(N::applause_short,FVector(At.X,At.Y,Ground+2.),.6,140.); for(int i=0;i<6;i++) Toon(EToon::Confetti,At+FVector(4.*FMath::Cos(i*PI/3.),4.*FMath::Sin(i*PI/3.),-8.),2.2*E.size); Toon(EToon::Glitter,At,2.6); break;
        case Say::Slag: Sound(N::church_bell,At,.55,420.,.92); break;
        case Say::Reus: Sound(KlankOf(TEXT("dorp_bloemlach"),N::kids_yay),At+FVector(0.,0.,4.),.5,60.,KlankOf(TEXT("dorp_bloemlach"))==N::Count?1.35+.08*E.size:.96+.05*E.size); Sound(N::straw_burst,At,.4,50.,1.4); Toon(EToon::Hartjes,At+FVector(0.,0.,5.4),1.1); for(int i=0;i<26;i++) Effects.Emit(At+FVector(Any(-.9,.9),Any(-.9,.9),Any(4.6,6.2)),FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(.3,1.8)),FLinearColor(1.f,float(Any(.68,.86)),.12f,1.f),EIslandMask::Dust,Any(1.6,2.8),.11,.02,.22f,float(Any(-2.,2.))); break;
        case Say::Ritsel: Sound(N::straw_burst,At,.22,30.,1.7*Var); break;
        case Say::Stoomfluit: Sound(Sounds.Or(N::spoor_stoomfluit,N::train_horn),At,E.size>1.5?.5:.75,230.,1.4+.12*E.size); for(int i=0;i<12;i++) Effects.Emit(At+FVector(0.,0.,.3),FVector(Any(-.6,.6),Any(-.6,.6),Any(3.,6.5)),FLinearColor(1.f,1.f,1.f,.7f),EIslandMask::Smoke,Any(.7,1.3),.35,1.5,-.3,float(Any(-.5,.5))); break;
        case Say::Perron: if(E.size>.5) for(int i=0;i<4;i++) { const double K=.6*FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/80.,0.,1.)); if(K>.02) Sounds.Play(N::ding,K,0.,i%2?1.32:1.10,i*.19); } else Sound(N::spoor_deur,At,.5,40.,1.2); break;
        case Say::Kist: Sound(KlankOf(TEXT("dorp_kist"),N::chest_open),At,.7,50.); for(int i=0;i<4;i++) Sounds.Play(N::coin_get,.42*FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/50.,0.,1.)),0.,dorpshow::Tone[(int(E.size)+i*2)&7],.35+i*.16); Toon(EToon::Glitter,At+FVector(0.,0.,1.2),1.3); break;
        case Say::Schep: Sound(KlankOf(TEXT("dorp_schep"),N::schep),At,.6,50.,.92+.06*E.size); for(int i=0;i<14;i++) Effects.Emit(At+FVector(Any(-.4,.4),Any(-.4,.4),.15),FVector(Any(-1.8,1.8),Any(-1.8,1.8),Any(2.2,4.6)),FLinearColor(.88f,.74f,.46f,.95f),EIslandMask::Dust,Any(.5,.9),float(Any(.08,.18)),.05,1.f); break;
        case Say::Vondst: Sound(N::chime_win,At,.8,120.,E.size>=100.?1.15:.95); Sound(N::kids_yay,At,.5,70.,Var); Toon(EToon::Glitter,At+FVector(0.,0.,1.6),1.8); Toon(EToon::Confetti,At+FVector(0.,0.,1.8),E.size>=100.?1.8:.9); break;
        case Say::Beving: Sound(KlankOf(TEXT("dorp_rommel"),N::thunder_2),At,.30+.5*E.size,70.,1.1-.35*E.size); Sound(N::coaster_clack,At,.4,30.,1.1+.5*E.size); Toon(EToon::Stofring,At+FVector(0.,0.,.1),.8+.8*E.size); break;
        case Say::Uitbarsting: Sounds.Play(KlankOf(TEXT("dorp_rommel"),N::thunder_1),.9,0.,.6); Sounds.Play(N::thunder_3,.6,0.,.85,.7); Sound(N::crowd_cheer,FVector(VolcanoX+112.,VolcanoY-14.,331.),.6,120.); break;       // the fire itself, and its bang: VulkaanLeeft
        case Say::Water: Sound(N::splash_small,At,.7,50.); Sound(N::zuid_geiser_borrel,At,.6,60.); Toon(EToon::Plons,At,.35); break;
        case Say::Bordlach: for(int i=0;i<int(E.size);i++) { const double Q=.5*FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/60.,0.,1.)); if(Q>.02) Sounds.Play(N::ding,Q,0.,1.2+.3*i,i*.10); } if(E.size>=2.) Sound(N::samen_giechel,At,E.size>=3.?.75:.35,70.,E.size>=3.?1.15:1.35); if(E.size>=3.) { Toon(EToon::Confetti,At,1.2); Toon(EToon::Glitter,At,1.2); } break;
        case Say::Samenlach: Sound(N::samen_giechel,At,1.,110.,1.1); Sound(N::applause_short,At,.6,90.); Toon(EToon::Confetti,At,2.2); Toon(EToon::Hartjes,At,1.6); Toon(EToon::Glitter,At,2.); break;
        case Say::Boing: Sound(N::boing,At,.6,40.,.55+.1*E.size); break;
        case Say::Geiser: Sound(N::zuid_geiser_spuit,At,.95,190.); Toon(EToon::Plons,At,1.3); break;
        case Say::Tank: Sound(KlankOf(TEXT("dorp_tank"),N::bubbles),At,.5,50.,.85+.6*E.size); if(E.who>=0) Toon(EToon::Bubbels,At+FVector(0.,0.,1.),.5+.4*E.size); break;
        case Say::Getankt: for(int i=0;i<3;i++) { const double Q=.6*FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/70.,0.,1.)); if(Q>.02) Sounds.Play(N::ding,Q,0.,1.+.26*i,i*.13); } Toon(EToon::Glitter,At+FVector(0.,0.,1.4),1.6); Toon(EToon::Confetti,At+FVector(0.,0.,2.),.9); if(E.who==1) S.Glans=30.; break;
        case Say::Lach: {
            // Deep and merry; sand trickles from its teeth.
            const N Laugh=KlankOf(TEXT("dorp_lach"),N::hohoho); Sound(Laugh,At,.95,150.,Laugh==N::hohoho?.70:Var); for(int i=0;i<30;i++) Effects.Emit(FVector(At.X+Any(-3.6,3.6),At.Y-Any(3.6,4.4),Ground+Any(4.2,5.4)),FVector(Any(-.2,.2),Any(-.5,.1),Any(-1.,0.)),FLinearColor(.86f,.76f,.55f,.85f),EIslandMask::Dust,Any(.9,1.5),float(Any(.06,.16)),.06,.8f); break; }
        case Say::Munten: for(int i=0;i<7;i++) { const double Q=.34*FMath::Min(1.4,E.size)*FMath::Square(FMath::Clamp(1.06-FVector::Dist(At,Eye)/60.,0.,1.)); if(Q>.02) Sounds.Play(N::coin_get,Q,0.,Any(.8,1.5),i*.055); } Sound(KlankOf(TEXT("dorp_munten"),N::stort),At,.35*FMath::Min(1.6,E.size),60.,KlankOf(TEXT("dorp_munten"))==N::Count?1.5:Var);
            for(int i=0;i<int(26.*FMath::Min(2.4,E.size));i++) Effects.Emit(At+FVector(Any(-.6,.6),Any(-.6,.6),.1),FVector(Any(-3.2,3.2),Any(-3.2,3.2),Any(2.,4.+3.*FMath::Min(2.,E.size))),FLinearColor(1.f,float(Any(.68,.88)),.18f,1.f),EIslandMask::Glint,Any(.8,1.5),float(Any(.10,.20)),0.,1.f); break;
        case Say::Tong: Sound(N::boing,At,.6,60.,1.25-.22*E.size); Sound(N::modderbel,At,.3,40.,.9); S.SoftV-=5.5*FMath::Min(1.6,E.size); break;
        case Say::Schatfeest: Sound(N::fanfare_hero,At,.9,260.); Sound(N::crowd_cheer,At,.6,200.); Toon(EToon::Confetti,At,3.); for(int i=0;i<5;i++) Toon(EToon::Glitter,FVector(TreasureX+5.*FMath::Cos(i*1.26),TreasureY+dorp::SchedelY-6.,Ground+4.+2.*i),2.4); break;
        case Say::Aanloop: Sound(N::crowd_cheer,FVector(SummitX+10.,SummitY-18.,SummitTop+2.),.8,220.); Sounds.Play(N::whoosh,.35,0.,.8); break;
        case Say::Honderd: if(E.who!=1) Sounds.Play(N::lijn_noot,.75,0.,dorpshow::Tone[FMath::Clamp(int(E.size)-1,0,7)]); else Sound(N::lijn_noot,At,.7,200.,dorpshow::Tone[FMath::Clamp(int(E.size)-1,0,7)]);
            Sound(N::crowd_cheer,FVector(SummitX+10.,SummitY-18.,SummitTop+2.),.6,240.); break;
        case Say::Geland: if(E.who!=1) { Sounds.Play(N::chime_win,E.size>=3.?.8:.5,0.,E.size>=6.?1.2:1.); if(E.size>=1.) Toon(EToon::Confetti,At+FVector(0.,0.,2.),.8+.2*FMath::Min(6.,E.size)); } Sound(N::applause_short,FVector(SummitX+10.,SummitY-18.,SummitTop+2.),.7,240.); break;
        }
    }
    // What goes on: the runners on the ice, the wind, the rope over its wheels, the carts on their rails.
    const bool Down=D.on==Dorp::Sledge || D.on==Dorp::Behind;
    if(Down) {
        const auto& Q=D.slee; const double Fast=FMath::Clamp(Q.v/(Q.baan?22.:28.),0.,1.);
        if(Q.hop<=0.) Sounds.Hold(Q.baan?KlankOf(TEXT("dorp_asplank"),KlankOf(TEXT("dorp_slee"),N::wagen_bobslee)):KlankOf(TEXT("dorp_slee"),N::wagen_bobslee),.10+.55*Fast,.72+.55*Fast);
        Sounds.Hold(N::wind_fast,.05+.42*Fast*Fast,.8+.4*Fast);
    }
    for(const auto& A:D.anderen) if(A.rijdt && !A.achterop && A.age<1.) { const FVector At=dorpshow::To(Dorp::OnSledge(A.s,A.w,A.hop,A.baan).at); Loop(A.baan?KlankOf(TEXT("dorp_asplank"),KlankOf(TEXT("dorp_slee"),N::wagen_bobslee)):KlankOf(TEXT("dorp_slee"),N::wagen_bobslee),At,.4*FMath::Clamp(A.v/20.,0.,1.),60.,.8+.3*FMath::Clamp(A.v/28.,0.,1.)); }
    // The teeth of the rack railway, while a cabin takes him up the volcano or down again.
    if(Game.riding>=0 && Game.riding<int(Game.chutes.size()) && !FCStringAnsi::Strcmp(Game.chutes[size_t(Game.riding)].id,"vuurbaan")) if(const N Teeth=KlankOf(TEXT("dorp_tandrad"),N::Count);Teeth!=N::Count) Sounds.Hold(Teeth,.35,1.);
    if(S.bWinter) for(int k=0;k<2;k++) if(D.lift.way) { const FVector At=dorpshow::To(D.InCabin(k,0.,0.,2.).at); Loop(KlankOf(TEXT("dorp_kabel"),N::lijn_kabel),At,.30*FMath::Clamp(D.lift.v/6.,.2,1.),D.on==Dorp::Cabin && D.cabin==k?200.:70.,.8+.02*D.lift.v); }
    if(S.bFarm && D.molen.er) { const FVector At(D.molen.as.x,D.molen.as.y,D.molen.as.z); Loop(KlankOf(TEXT("dorp_wieken"),N::Count),At,.3,90.); if(D.on==Dorp::Wiek) Sounds.Hold(N::wind_fast,.05+.07*FMath::Max(0.,FMath::Cos(D.WiekHoek(D.molen.wiek))),.7); }
    if(D.on==Dorp::Cabin && D.lift.way) Sounds.Hold(N::snow_wind,.16,.9);
    if(S.bSea) Loop(KlankOf(TEXT("dorp_pier"),N::Count),FVector(FMath::Clamp(Eye.X,BeachX+dorp::KopWest,BeachX+dorp::PierVan-10.),BeachY+dorp::PierY,Ground-1.),.4,45.);
    if(S.bSchat) { const N Flame=KlankOf(TEXT("dorp_fakkel"),N::Count); if(Flame!=N::Count) { FVector Closest(1.e6,0.,0.); for(const dorp::V& F:dorp::Fakkels()) { const FVector At=dorpshow::To(F); if(FVector::DistSquared(At,Eye)<FVector::DistSquared(Closest,Eye)) Closest=At; } Loop(Flame,Closest,.45,16.); } }
    if(S.bGold) for(const dorp::Huis& H:dorp::Huizen()) if(!std::strcmp(H.naam,"Stampwerk")) Loop(KlankOf(TEXT("dorp_stamp"),N::Count),FVector(H.x,H.y,H.z+4.),.32,95.);
    if(S.bGold && D.trein.out) { const FVector At=dorpshow::To(D.InCart(1,0.,0.,.5).at); const double Fast=FMath::Clamp(D.trein.v/18.,0.,1.); Loop(N::lijn_mijn,At,.25+.45*Fast,110.,.75+.5*Fast); if(D.on==Dorp::Train) Sounds.Hold(N::wind_fast,.35*Fast*Fast,.9); }
}

// What E does here. nullptr: nothing of ours.
const TCHAR* AIslandPilot::DorpWords() const
{
    const auto& D=Game.dorp;
    switch(D.Near(Game)) {
    case Dorp::Offer::Cabin: return TEXT("Instappen");
    case Dorp::Offer::Sledge: return Game.Player().z<SummitTop-60.?TEXT("Naar beneden!"):TEXT("Sleeën!");
    case Dorp::Offer::Behind: return TEXT("Achterop!");
    case Dorp::Offer::Train: case Dorp::Offer::Zomer: return TEXT("Instappen");
    case Dorp::Offer::Off: if(D.on==Dorp::Wiek) { const dorp::V C=D.Schommel(D.molen.wiek,0.).at; return D.since<1.?TEXT(""):C.z-Terrain(C.x,C.y)>8.?TEXT("Springen!"):TEXT("Uitstappen"); }
        return (D.on==Dorp::Sledge && D.slee.v>2.) || D.on==Dorp::Behind || (D.on==Dorp::Train && D.trein.v>2.) || (D.on==Dorp::Zomer && D.since>6. && dorp::Stoom(D.stoomklok).v>2.)?TEXT(""):TEXT("Uitstappen");
    case Dorp::Offer::Jump: { const dorp::V C=D.InCabin(D.cabin,0.,0.,0.).at; return C.z-Terrain(C.x,C.y)>20.?TEXT("Springen!"):TEXT(""); }
    case Dorp::Offer::Wiek: return D.molen.wil>0.?TEXT("Daar komt hij!"):TEXT("Meedraaien!");
    case Dorp::Offer::Thing: break;
    default: return D.Busy()?TEXT(""):nullptr;
    }
    if(D.thing<0) return nullptr;
    switch(D.things[size_t(D.thing)].kind) {
    case Dorp::Kind::Tank: return D.things[size_t(D.thing)].clock>Dorp::Napret?TEXT("Helpen pompen!"):TEXT("Pompen!");
    case Dorp::Kind::Beving: return TEXT("Stampen!");
    case Dorp::Kind::Geiser: return TEXT("Water erin!");
    case Dorp::Kind::Kerkklok: return TEXT("Klok luiden!");
    case Dorp::Kind::Piano: return TEXT("Spelen!");
    case Dorp::Kind::Bar: return TEXT("Limonade!");
    case Dorp::Kind::Aambeeld: return TEXT("Hameren!");
    case Dorp::Kind::Douche: return TEXT("Douche!");
    case Dorp::Kind::Goudpan: return TEXT("Goud zoeken!");
    case Dorp::Kind::Pomp: return TEXT("Pompen!");
    case Dorp::Kind::Jodel: return TEXT("Roepen!");
    case Dorp::Kind::Loket: return TEXT("Proeven!");
    case Dorp::Kind::Vuur: return TEXT("Hout erop!");
    case Dorp::Kind::Melk: return TEXT("Melken!");
    case Dorp::Kind::Ei: return TEXT("Eieren rapen!");
    case Dorp::Kind::Big: return TEXT("Aaien!");
    case Dorp::Kind::Wiel: return TEXT("Wiel wisselen!");
    case Dorp::Kind::Vlag: return TEXT("Zwaaien!");
    case Dorp::Kind::Bokaal: return TEXT("Juichen!");
    case Dorp::Kind::Friet: return TEXT("Friet!");
    case Dorp::Kind::Hijs: return D.things[size_t(D.thing)].v>=1.?TEXT("Vlag strijken!"):TEXT("Vlag hijsen!");
    case Dorp::Kind::Ster: return TEXT("Sterren kijken!");
    case Dorp::Kind::Emmer: return TEXT("Omkiepen!");
    case Dorp::Kind::Trom: return TEXT("Trommelen!");
    case Dorp::Kind::Slinger: return TEXT("Draaien!");
    case Dorp::Kind::Reus: return TEXT("Kietelen!");
    case Dorp::Kind::Perronbel: return TEXT("Bel luiden!");
    case Dorp::Kind::Kist: return TEXT("Kist open!");
    case Dorp::Kind::Kruis: return TEXT("Graven!");
    default: return nullptr;
    }
}

// ---- He sits in it.
bool AIslandPilot::SeatAtDorp(double Dt)
{
    if(!Game.dorp.Busy()) return false;
    const Dorp::Seat Q=Game.dorp.Sits(); auto& S=DorpShow;
    const FTransform At(FRotationMatrix::MakeFromXZ(FVector(Q.fx,Q.fy,Q.fz),FVector(Q.ux,Q.uy,Q.uz)).ToQuat(),FVector(Q.x,Q.y,Q.z)*100.);
    Cast2.Time+=Dt;
    S.Arms+=((Game.dorp.cheer>0.?1.:0.)-S.Arms)*(1.-FMath::Exp(-6.*Dt));
    SitHero(At,false,S.Arms<.004?0.:S.Arms,Dt);
    return true;
}

// The picture while something here carries him. It flows in from where the last one stood; afterwards the camera behind him takes over.
void AIslandPilot::DorpCamera(double Dt,const FTransform& Before,double Angle)
{
    auto& S=DorpShow;
    const bool Fresh=!S.bRiding || S.Seated!=Game.dorp.rides;
    if(Fresh) { S.bRiding=true; S.Seated=Game.dorp.rides; S.In=0.; S.From=Before.GetLocation(); S.FromTurn=Before.GetRotation(); S.FromFov=Angle; S.HandX=Chase.handX; S.HandY=Chase.handY; }
    S.View.Step(Game,Game.dorp,Chase.handX-S.HandX,Chase.handY-S.HandY,Dt,Fresh);
    S.HandX=Chase.handX; S.HandY=Chase.handY;
    S.In=FMath::Min(1.,S.In+Dt/1.3);
    const double K=S.In*S.In*S.In*(S.In*(S.In*6.-15.)+10.);
    const FQuat Turn=FRotator(FMath::RadiansToDegrees(S.View.pitch),FMath::RadiansToDegrees(S.View.yaw),0.).Quaternion();
    Camera->SetWorldLocationAndRotation(FMath::Lerp(S.From,FVector(S.View.x,S.View.y,S.View.z)*100.,K),FQuat::Slerp(S.FromTurn,Turn,K));
    Camera->SetFieldOfView(float(FMath::Lerp(S.FromFov,S.View.fov,K)));
    const double Fast=Game.dorp.on==Dorp::Cabin || Game.dorp.on==Dorp::Wiek?0.:Game.dorp.on==Dorp::Zomer?dorp::Stoom(Game.dorp.stoomklok).v:Game.dorp.on==Dorp::Train?Game.dorp.trein.v:Game.dorp.slee.v;
    Camera->PostProcessSettings.MotionBlurAmount=float(.08+.12*FMath::SmoothStep(6.,26.,Fast));
    ViewYaw=S.View.yaw; ViewPitch=FMath::Clamp(S.View.pitch,-.5,.2);
    const Dorp::Seat Q=Game.dorp.Sits();
    PerchCamera({300+Game.dorp.rides,{Q.x,Q.y,Q.z},{Q.fx,Q.fy,Q.fz},{Q.ux,Q.uy,Q.uz}},0,Dt);
}
