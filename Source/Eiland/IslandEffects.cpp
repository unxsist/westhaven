#include "IslandEffects.h"
#include "IslandGame.h"
#include "IslandFittings.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

using namespace island;

void FEffectBatch::Init(AIslandPilot* Pawn,int Capacity,bool Hot)
{
    Panel=NewObject<UProceduralMeshComponent>(Pawn);
    Panel->SetupAttachment(Pawn->GetRootComponent());
    Panel->SetMobility(EComponentMobility::Movable);
    Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Panel->SetCastShadow(false);
    Panel->SetVisibleInRayTracing(false);
    Panel->SetTranslucentSortPriority(Hot?3:2);
    Panel->RegisterComponent();
    TArray<int32> Indices;
    Pts.Init(FVector::ZeroVector,Capacity*4);
    UV.Init(FVector2D::ZeroVector,Capacity*4);
    Colours.Init(FLinearColor::Transparent,Capacity*4);
    Indices.Reserve(Capacity*6);
    for(int i=0;i<Capacity*4;i+=4) Indices.Append({i,i+2,i+1,i,i+3,i+2});
    Panel->CreateMeshSection_LinearColor(0,Pts,Indices,TArray<FVector>(),UV,Colours,TArray<FProcMeshTangent>(),false,false);
    auto* SurfaceMat=LoadObject<UMaterialInterface>(nullptr,Hot?
        TEXT("/Game/Vuur/M_Gloed.M_Gloed"):TEXT("/Game/Vuur/M_Damp.M_Damp"));
    if(!SurfaceMat) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_EFFECT_MISSING"));
    Panel->SetMaterial(0,SurfaceMat);
}

void FEffectBatch::Quad(const FVector& A,const FVector& B,const FVector& C,const FVector& D,
                        FLinearColor Front,FLinearColor Back,EIslandMask Shape)
{
    if(Count+4>Pts.Num()) return;
    const int k=Count,Tile=int(Shape);
    const double U=(Tile%4)*.25,Tall=1./Rows,V=(Tile/4)*Tall;
    Pts[k]=A*100.; Pts[k+1]=B*100.; Pts[k+2]=C*100.; Pts[k+3]=D*100.;
    UV[k]={U+.002,V+.008*Tall}; UV[k+1]={U+.002,V+.992*Tall};
    UV[k+2]={U+.248,V+.992*Tall}; UV[k+3]={U+.248,V+.008*Tall};
    Colours[k]=Colours[k+1]=Front;
    Colours[k+2]=Colours[k+3]=Back;
    Count+=4;
}

void FEffectBatch::Flush()
{
    // Geometry capacity stays constant. Degenerate triangles clear stale quads
    // without recreating the scene proxy or spawning components each frame.
    for(int i=Count;i<Previous;i++) Pts[i]=FVector::ZeroVector;
    if(Count || Previous) Panel->UpdateMeshSection_LinearColor(0,Pts,TArray<FVector>(),UV,Colours,
        TArray<FProcMeshTangent>(),false);
    Previous=Count;
    Count=0;
}

void FIslandEffects::Init(AIslandPilot* Pawn)
{
    Cloud.Init(Pawn,3800,false);
    Light.Init(Pawn,1300,true);
    Motes.Reserve(3000);
}

FIslandEffects::FMote& FIslandEffects::Emit(const FVector& P,const FVector& Velocity,FLinearColor Colour,EIslandMask Shape,
    double Life,double Radius,double Growth,double Gravity,double Spin)
{
    static FMote Nobody;                             // there are enough of them: this one is not drawn
    if(Motes.Num()>=int(3000*Thrift)) return Nobody;
    if(Thrift<.99 && (Shape==EIslandMask::Drop || Shape==EIslandMask::Core || Shape==EIslandMask::Spray || Shape==EIslandMask::Paper) && Random.FRand()>Thrift) return Nobody;      // two games on one PC: fewer small ones
    FMote& M=Motes.Add_GetRef({P,Velocity,Colour,Shape,0.,Life,Radius,Growth,Gravity,Random.FRand()*6.28,Spin});
    M.bDek=bDek && AIslandPilot::OfShip(P.X,P.Y,P.Z);          // on board of the cruise ship
    // Drops, drawn larger than a metre and a half, are a net with holes in it: what grows further than that is mist.
    if(Shape==EIslandMask::Spray && Radius+Growth*Life>1.6) {
        if(Life>1.2 || Random.FRand()<.5) { Shape=EIslandMask::Smoke; M.Colour.A*=.5f; }
        else { M.Radius=FMath::Min(Radius,1.1); M.Growth=(1.6-M.Radius)/Life; }
    }
    const bool bWarm=Colour.R>.8f && Colour.B<.7f;
    // No two clouds alike. A big warm glow is fire, that rolls and turns into soot; a small one sparkles.
    if(Shape==EIslandMask::Smoke) { static const EIslandMask Any[]={EIslandMask::Smoke,EIslandMask::Smoke2,EIslandMask::Smoke3,EIslandMask::Dust}; M.Shape=Any[Random.RandRange(0,3)]; 
        // Smoke that hangs for a while goes where the wind goes, unless whoever makes it says otherwise.
        if(Life>1.4 && Velocity.SizeSquared()<64.) { M.Drag=.45; M.Wind=.9; }
    }
    else if(Shape==EIslandMask::Core && bWarm && (Radius>1. || (Radius>.14 && Colour.G<.66f))) { M.Shape=EIslandMask::Fire; M.bHot=true; M.Radius*=1.25; }
    else if(Shape==EIslandMask::Core && bWarm && Radius<.3) M.bGlint=true;
    else if(Shape==EIslandMask::Drop && Radius<.12) M.Pose=FMote::Flying;
    return M;
}

// Something falls into the water, or bursts in it: a crown of sheets that tear, a jet that shoots up in the middle a moment later, drops that fly on, and foam that stays.
void AIslandPilot::MakeSplash(const FVector& At,double Size,const FVector& Along)
{
    using Mask=EIslandMask; using FMote=FIslandEffects::FMote;
    auto& Fx=Effects;
    const auto Any=[&](double A,double B) { return A+(B-A)*Fx.Random.FRand(); };
    const double Root=FMath::Sqrt(Size), Turn=Any(0.,2.*PI);
    const FLinearColor Water(.74f,.90f,.97f,.92f), Foam(.88f,.97f,1.f,.62f);
    for(int i=0;i<11;i++) {
        const double A=Turn+i*2.*PI/11.+Any(-.2,.2); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
        auto& M=Fx.Emit(At+Out*Size*Any(.35,.6),Out*Root*Any(1.6,2.8)+Along*Any(.2,.5),Water,Mask::Splash,Any(.55,.85)*FMath::Pow(Size,.4),Size*Any(.55,.85),Size*Any(1.2,2.3),0.);
        M.Pose=FMote::Standing; M.Drag=.8;
    }
    for(int i=0;i<4;i++) {
        auto& M=Fx.Emit(At+FVector(Any(-.2,.2),Any(-.2,.2),0.)*Size+Along*.12,Along*Any(.1,.3)+FVector(Any(-.5,.5),Any(-.5,.5),0.),Water,Mask::Splash,Any(.75,1.05)*FMath::Pow(Size,.4),Size*Any(.34,.6),Size*Any(2.2,4.2),0.);
        M.Pose=FMote::Standing; M.Age=-.16-.05*i;
    }
    for(int i=0;i<int(120*Root);i++) {
        const double A=Any(0.,2.*PI); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.); const bool bHigh=i%3==0;
        auto& M=Fx.Emit(At+Out*Any(.1,.8)*Size,Out*Any(.4,bHigh?2.2:6.)*Root+Along*Any(.1,.7)+FVector(0.,0.,Any(3.,bHigh?12.5:7.5)*Root),FLinearColor(.80f,.93f,1.f,.95f),Mask::Drop,Any(.8,1.7)*Root,Any(.016,.058)*Root,0.,15.);
        M.Drag=.25; if(bHigh) M.Age=-Any(0.,.25);
    }
    for(int i=0;i<16;i++) {
        const double A=Any(0.,2.*PI); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
        Fx.Emit(At+Out*Any(.2,.9)*Size,Out*Any(1.,4.)*Root+Along*.3+FVector(0.,0.,Any(3.,8.)*Root),Foam,Mask::Spray,Any(.5,1.),.4*Size,1.5*Size,15.);
        if(i%2) continue;
        auto& M=Fx.Emit(At+Out*Any(.2,.8)*Size+FVector(0.,0.,.4*Size),Out*Any(.5,2.)+FVector(0.,0.,Any(.8,2.6)),FLinearColor(.86f,.95f,1.f,.20f),Mask::Smoke,Any(1.2,2.3),.6*Size,1.3*Size,.5,Any(-.4,.4)); M.Drag=1.1; M.Wind=.5;
        auto& L=Fx.Emit(FVector(At.X,At.Y,At.Z-.05)+Out*Any(.1,1.)*Size,Out*Any(.5,1.6)*Root,FLinearColor(.90f,.97f,1.f,.72f),Mask::Foam,Any(1.8,3.4),.55*Size,.85*Size,0.,Any(-.2,.2)); L.Pose=FMote::Lying; L.Drag=1.2;
    }
}

void AIslandPilot::AnimateEffects(double Dt)
{
    using Mask=EIslandMask;
    using Stream=FIslandEffects::FStream;
    auto& Fx=Effects;
    const double T=Game.time;
    const Pose& P=Game.Player();
    const FVector Origin=WorldPoint(P)*.01;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const FVector Right=Camera->GetRightVector(),Up=Camera->GetUpVector();
    const FVector Sky=FVector::UpVector;
    EffectTick=Dt;
    const bool Clear=T<Fx.OldTime || Game.sound==Cue::Reset || Dt==0.;
    const Model& Type=Game.Ride();
    const bool Flying=Game.Flying();
    const bool Car=Game.Driving(),Boat=Game.Sailing() && !Game.Submerged();
    const double Speed=FMath::Abs(P.speed);
    const FVector Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
    const FVector Side(-Ahead.Y,Ahead.X,0.);
    if(Clear) {
        Fx.Motes.Reset();
        for(auto& S:Fx.Wings) S.Nodes.Reset();
        for(auto& S:Fx.Foam) S.Nodes.Reset();
        for(auto& S:Fx.Planes) S.Nodes.Reset();
        Fx.NextSpray=Fx.NextBurst=Fx.NextDust=Fx.NextFlame=Fx.NextHose=Fx.NextLine=Fx.NextSoak=Fx.NextCloud=Fx.NextTrack=Fx.NextChurn=Fx.NextLamp=T;
        Fx.InAir=Game.airborne;
        Fx.Chute=Game.chute;
        Fx.LastShow=Game.show;
        Fx.LastCheer=Game.celebration;
    }
    Fx.OldTime=T;
    using FMote=FIslandEffects::FMote;
    const auto Sample=[&](double A,double B){return A+(B-A)*Fx.Random.FRand();};
    const auto Gust=Game.Wind(12.);
    const FVector Breeze(.6+Gust.x*.42,.3+Gust.y*.42,0.);
    const double Night=Game.weather.Night();
    const auto Sprite=[&](FEffectBatch& Batch,FVector Centre,Mask Shape,double Width,double Height,
                          FLinearColor Colour,double Turn=0.) {
        const double C=FMath::Cos(Turn),S=FMath::Sin(Turn);
        const FVector X=(Right*C+Up*S)*Width,Y=(Up*C-Right*S)*Height;
        Batch.Quad(Centre-X-Y,Centre-X+Y,Centre+X+Y,Centre+X-Y,Colour,Colour,Shape);
    };
    // A flame out of a pipe: hot at the mouth, another colour where it runs out. Seen from behind, the way he drives, it is a row of round lights.
    const auto Burner=[&](const FVector& From,const FVector& Way,double Long,double Wide,const FLinearColor& Root,const FLinearColor& End,double Power) {
        FVector Across=FVector::CrossProduct(Way,From-Eye).GetSafeNormal()*Wide; if(Fx.Random.FRand()<.5f) Across*=-1.;
        const FVector Tip=From+Way*Long, Half=From+Way*Long*.55;
        FLinearColor A=Root,B=End,W=FMath::Lerp(Root,FLinearColor::White,.6f); A.A=float(.95*Power); B.A=float(.75*Power); W.A=float(Power);
        Fx.Light.Quad(From-Across,From+Across,Tip+Across,Tip-Across,A,B,Mask::Jet);
        Fx.Light.Quad(From-Across*.55,From+Across*.55,Half+Across*.55,Half-Across*.55,W,A,Mask::Jet);
        for(int k=0;k<4;k++) { const double U=.06+.2*k; FLinearColor C=FMath::Lerp(W,B,float(FMath::Min(1.,U*1.5))); C.A=float(Power*(.62-.13*k)); const double R=Wide*(.60-.09*k)*Sample(.85,1.15); Sprite(Fx.Light,From+Way*Long*U,Mask::Halo,R,R,C); }
        B.A=float(.22*Power); Sprite(Fx.Light,From+Way*Long*.3,Mask::Halo,Wide*3.4,Wide*3.4,B);
    };
    // Joined ribbon edges are generated in world space. On a bank or a roll,
    // the trail stays where the wingtips actually travelled.
    const auto Ribbon=[&](Stream& Path,const FVector& Tip,double Life,double Base,double Growth,
                          FLinearColor Colour,double Flow=0.,bool Water=false,bool bLeft=false) {
        auto& Nodes=Path.Nodes;
        if(Nodes.Num() && !bLeft && FVector::DistSquared(Nodes.Last().P,Tip)>225.) Nodes.Reset();
        int Expired=0;
        while(Expired<Nodes.Num() && T-Nodes[Expired].Time>=Life) Expired++;
        if(Expired) Nodes.RemoveAt(0,Expired,EAllowShrinking::No);
        if(bLeft && !Nodes.Num()) return;
        if(!bLeft && (!Nodes.Num() || T-Path.Last>=FMath::Clamp(Life/52.,.016,.085))) {
            Nodes.Add({Tip,T});
            Path.Last=T;
        }
        FVector A=Tip,PrevLeft=Tip,PrevRight=Tip;
        FLinearColor Previous=Colour;
        bool First=true;
        // Once he has left the water it ends in a point that fades, where he took off.
        const double Left=Nodes.Last().Time;
        if(bLeft) { A=PrevLeft=PrevRight=Nodes.Last().P+Side*Flow*(T-Left); A.Z=WaterTop(A)+.06; PrevLeft=PrevRight=A; Previous.A=0.f; First=false; }
        for(int k=Nodes.Num()-1;k>=0;k--) {
            const auto& N=Nodes[k];
            const double Age=T-N.Time,U=Age/Life;
            FVector B=N.P+(Water?Side*Flow*Age:FVector(.43,1.21,.56+Flow)*Age);
            if(Water) B.Z=WaterTop(B)+.06;
            const FVector Delta=B-A;
            if(Delta.SizeSquared()<=.0001) continue;
            const FVector Normal=FVector::CrossProduct(Delta,Water?Sky:Eye-A).GetSafeNormal();
            if(First) { PrevLeft=A-Normal*Base; PrevRight=A+Normal*Base; First=false; }
            const double Thickness=(Base+Age*Growth*(1.+.085*FMath::Sin(N.Time*9.)))*(bLeft?FMath::Min(1.,(Left-N.Time)/.25):1.);
            const FVector L=B-Normal*Thickness,R=B+Normal*Thickness;
            FLinearColor NewColour=Colour;
            NewColour.A*=float(1.-U*U*(3.-2.*U))*(bLeft?float(FMath::Min(1.,(Left-N.Time)/.4)):1.f);
            Fx.Cloud.Quad(PrevLeft,PrevRight,R,L,Previous,NewColour,Mask::Trail);
            A=B; PrevLeft=L; PrevRight=R; Previous=NewColour;
        }
    };
    constexpr int MaxAircraft=AirCount+Companions;
    static_assert(MaxAircraft<=40);
    for(int i=0;i<MaxAircraft;++i) {
        auto* Root=AirShow[i];
        if(!Root->IsVisible()) {Fx.Planes[i].Nodes.Reset();continue;}
        const bool Companion=i>=AirCount;
        const auto Flight=AirTraffic(Companion?0:i,T);
        if(!Companion && !Flight.smoke) continue;
        const auto Tip=Root->GetComponentTransform().TransformPosition(FVector(-417.,0.,148.))*.01;
        if(FVector::DistSquared(Tip,Eye)>1600.*1600.) continue;
        auto& TrailPath=Fx.Planes[i];
        if(!Companion && !TrailPath.Nodes.Num()) {
            for(int j=56;j>0;j--) {
                const double Start=T-j*.083;
                const auto Old=AirTraffic(i,Start).pose;
                const auto Angles=FRotator(FMath::RadiansToDegrees(Old.pitch),FMath::RadiansToDegrees(Old.yaw),0.);
                TrailPath.Nodes.Add({WorldPoint(Old)*.01+Angles.RotateVector(FVector(-4.17,0.,1.48)*Flight.size),Start});
            }
        }
        const int Stripe=Companion?(i==AirCount?0:2):(i>=17?(i-17)%3:i%3);
        const FLinearColor Tints[]={FLinearColor(.97f,.039f,.023f,.86f),FLinearColor(.96f,.98f,1.f,.9f),
                                    FLinearColor(.021f,.139f,.95f,.89f)};
        Ribbon(TrailPath,Tip,4.6,.59,1.36,Tints[Stripe]);
    }
    if(Flying && Game.airborne) for(int j=0;j<2;j++) {
        const double Span=Type.width*50.-6.;
        const FVector Tip=Rides[Game.active]->GetComponentTransform().TransformPosition(
            FVector(-11.*Type.length/7.6,j?Span:-Span,168.*FMath::Clamp(Type.length/7.6,.7,1.6)))*.01;
        const float Intensity=float(.22+Game.boost*.46+(Game.roll>0.?.35:0.));
        Ribbon(Fx.Wings[j],Tip,1.24,.053,.29,FLinearColor(.8f,.93f,1.f,Intensity));
        const FLinearColor Beacon=j?FLinearColor(.08f,.96f,.44f,.56f):FLinearColor(1.f,.08f,.02f,.56f);
        Sprite(Fx.Light,Tip,Mask::Halo,.33,.33,Beacon);
    } else if(Type.shifts && Type.trick!=Trick::Gift && Game.Hovering() && Game.airborne && Rides[Game.active]) {
        // The flying car: streamers from the wing tips and two blue flames behind it.
        const auto Frame=Rides[Game.active]->GetComponentTransform();
        const double Gas=.35+.65*FMath::Min(1.,Speed/60.)+.6*Game.boost;
        for(int j=0;j<2;j++) {
            const double D=j?1.:-1.;
            if(Speed>22.) Ribbon(Fx.Wings[j],Frame.TransformPosition(FVector(-75.,D*318.,118.))*.01,1.1,.04,.22,
                FLinearColor(.75f,.93f,1.f,float(FMath::Min(1.,(Speed-22.)/40.)*(.26+.4*Game.boost))));
            else Fx.Wings[j].Nodes.Reset();
            const FVector Nozzle=Frame.TransformPosition(FVector(-202.,D*74.,121.))*.01;
            Burner(Nozzle,-Frame.GetUnitAxis(EAxis::X),Gas*Sample(2.4,3.1),.20+.09*Gas,FLinearColor(.16f,.52f,1.f),FLinearColor(.35f,.08f,1.f),FMath::Min(1.,.45+.5*Gas));
        }
    } else for(auto& S:Fx.Wings) S.Nodes.Reset();
    // The rocket's own fire (nine bells, two boosters, the upper stage) burns in IslandRaketShow.cpp.
    // The capsule on its way home glows orange under its heat shield while it falls through the air,
    // with a short tongue of hot air streaming up behind it.
    if(const Spaceport& Port=Game.space; Port.trip==Spaceport::Returning && Port.tripClock>1. && Port.tripClock<Spaceport::Glow) {
        const Pose Craft=Port.Capsule();
        const double Heat=FMath::Min(1.,(Port.tripClock-1.)/2.)*FMath::Min(1.,(Spaceport::Glow-Port.tripClock)/2.);
        const FVector Shield(Craft.x,Craft.y,Craft.z+.3), Tongue=Shield+FVector(0.,0.,12.+10.*Heat);
        Fx.Light.Quad(Shield-Right*1.7,Shield+Right*1.7,Tongue+Right*.5,Tongue-Right*.5,FLinearColor(1.f,.58f,.18f,float(.75*Heat)),FLinearColor(1.f,.3f,.05f,0.f),Mask::Trail);
        Sprite(Fx.Light,Shield,Mask::Halo,6.5*Heat,6.5*Heat,FLinearColor(1.f,.45f,.1f,float(.55*Heat)));
        Sprite(Fx.Light,Shield,Mask::Core,2.4*Heat,2.4*Heat,FLinearColor(1.f,.86f,.58f,float(.9*Heat)));
    }


    const FLinearColor SprayTint(.78f,.94f,1.f,.77f),SmokeTint(.6f,.63f,.67f,.46f);
    if(Boat && Speed>2.) {
        const double Scale=FMath::Clamp(Speed/27.,0.,1.26);
        for(int j=0;j<2;j++) {
            const double D=j?1.:-1.;
            FVector Stern=Origin-Ahead*(Type.length*.48)+Side*D*(Type.width*.43);
            Stern.Z=WaterTop(Stern)+.067;
            Ribbon(Fx.Foam[j],Stern,1.34,.27,.68,FLinearColor(.61f,.93f,1.f,float(.45*Scale)),D*4.76,true,Game.airborne);
        }
        // Behind the screw the water boils, and at the bow it stands up in two sheets.
        if(!Game.airborne && Speed>3. && T>=Fx.NextChurn) {
            Fx.NextChurn=T+.055;
            const double Much=FMath::Min(1.,Scale), Wide=Type.width;
            FVector Back=Origin-Ahead*(Type.length*.52)+Side*Sample(-.32,.32)*Wide; Back.Z=WaterTop(Back)+.075;
            auto& M=Fx.Emit(Back,Ahead*Speed*.10+Side*Sample(-.5,.5),FLinearColor(.80f,.96f,1.f,float(.30+.45*Much)),Mask::Foam,Sample(2.2,3.6),.24*Wide,.42+.30*Much,0.,Sample(-.25,.25)); M.Pose=FMote::Lying; M.Drag=.7;
            if(Speed>7.) for(double D:{-1.,1.}) {
                FVector Bow=Origin+Ahead*Type.length*Sample(.02,.30)+Side*D*Wide*.46; Bow.Z=WaterTop(Bow)-.05;
                auto& Sheet=Fx.Emit(Bow,Ahead*Speed*.62+Side*D*(1.5+3.4*Much),FLinearColor(.80f,.95f,1.f,float(.45+.4*Much)),Mask::Splash,Sample(.34,.52),(.42+.36*Much)*FMath::Min(1.8,.5+Wide*.25),(.34+.95*Much)*FMath::Min(1.8,.5+Wide*.25),0.); Sheet.Pose=FMote::Standing;
            }
        }
    } else for(auto& S:Fx.Foam) S.Nodes.Reset();
    if(T>=Fx.NextSpray) {
        Fx.NextSpray=T+.013;
        const auto ThrowSpray=[&](const Pose& BoatPose,double Power,bool Local) {
            if(Power<.13) return;
            const FVector Hull(BoatPose.x,BoatPose.y,FMath::Max(BoatPose.z,0.)+.05);
            const FVector Forward(FMath::Cos(BoatPose.yaw),FMath::Sin(BoatPose.yaw),0.);
            const FVector Across(-Forward.Y,Forward.X,0.);
            for(double D:{-1.,1.}) {
                const FVector Out=Across*D;
                const FVector Start=Hull+Forward*Sample(-.7,1.93)+Out*1.12;
                const FVector Flow=Forward*BoatPose.speed*.54+Out*Power*Sample(3.9,8.3)+Sky*Power*Sample(2.4,5.3);
                Fx.Emit(Start,Flow,SprayTint,Mask::Spray,.55,.49,1.39,17.);
                if(Local) {
                    Fx.Emit(Start,Flow*.88,SprayTint,Mask::Foam,.48,.18,.99,14.);
                    Fx.Emit(Start,Flow+Sky*1.2,SprayTint,Mask::Drop,.65,Sample(.018,.051),.021,19.);
                }
            }
        };
        if(Boat && Game.hulls[Game.active].wet>.1) ThrowSpray(P,FMath::Min(1.38,Speed/24.),true);
        if(Race.course>=HarbourRun) for(const auto& V:Race.racers)
            ThrowSpray(V,FMath::Min(1.18,V.speed/28.),false);
        for(int j=0;j<SeaCount;j++) {
            if(FVector::DistSquared(Flotilla[j]->GetRelativeLocation()*.01,Eye)>160.*160.) continue;
            const auto VesselInfo=SeaTraffic(j,T);
            if(VesselInfo.model==Vessel::Runabout) ThrowSpray(VesselInfo.pose,VesselInfo.pose.speed/24.,false);
        }
    }
    if(Game.sound==Cue::Splash) {
        const FVector Centre(Game.spray.x,Game.spray.y,(Game.tide>0.?Game.tide:WaterTop(FVector(Game.spray.x,Game.spray.y,0.)))+.15);
        // Something big makes a big one, and at speed it is thrown on ahead.
        MakeSplash(Centre,Game.active==Foot?.95:FMath::Clamp(Type.length*.40,1.2,2.8),Ahead*FMath::Min(9.,Speed*.45));
    }
    if(Car) {
        const auto Local=Rides[Game.active]->GetComponentTransform();
        const double Power=FMath::Max(Game.boost,Game.motion.shift>.064?.49:0.);
        // An imported body knows where its own pipes are.
        const Fitting* Fits=FittingOf(Type.body?Type.body:Type.id);
        const int Pipes=Fits?FMath::Min(Fits->pipes,2):0;
        if(Power>.1 && Speed>3. && Type.wagen) {
            // A ride of round six: out of its own pipes, or foam, or feathers; and stars behind what has no motor at all.
            const FRig* Own=RigOf(Game.active); const FTransform Frame=Own && Own->Wagen.Tilt?Own->Wagen.Tilt->GetComponentTransform():Local;
            int Many=0; const wagen::Jet* Jets=wagen::JetsOf(Type.id,Many);
            const double Fresh=FMath::Clamp(Game.boost*1.2,0.,1.);
            const auto Often=[&](double Rate) { return int(Rate*Dt)+(Fx.Random.FRand()<FMath::Frac(Rate*Dt)?1:0); };
            for(int k=0;k<Many;k++) {
                const wagen::Jet& J=Jets[k];
                const FVector Tail=Frame.TransformPosition(FVector(J.at[0],J.at[1],J.at[2])*100.)*.01,Way=Frame.TransformVectorNoScale(FVector(J.way[0],J.way[1],J.way[2])).GetSafeNormal();
                if(J.sort==wagen::Blast::Fire) {
                    Burner(Tail,Way,(.75+1.25*Power)*Sample(.86,1.14)*J.size,(.115+.085*Power)*J.size,FLinearColor(.16f,.42f,1.f),FMath::Lerp(FLinearColor(.45f,.12f,1.f),FLinearColor(1.f,.34f,.05f),float(Fresh)),.55+.45*Power);
                    if(!k && T>=Fx.NextLamp) { Fx.NextLamp=T+.09; Flare(Tail+Way*.5+Sky*.2,FLinearColor(.45f,.55f,1.f),420.*Power,9.,.16); }
                    for(int n=Often(26./FMath::Min(Many,3));n>0;n--) Fx.Emit(Tail+Way*.6,Ahead*Speed*.8+Way*1.5+FVector(Sample(-1.,1.),Sample(-1.,1.),Sample(.2,1.6)),FLinearColor(1.f,.72f,.3f,1.f),Mask::Core,Sample(.25,.6),.02,0.,3.).Drag=1.;
                } else if(J.sort==wagen::Blast::Foam) {
                    for(int n=Often(95.*Power);n>0;n--) Fx.Emit(Tail,Ahead*Speed*.62+Way*Sample(3.,7.)+FVector(Sample(-.7,.7),Sample(-.7,.7),Sample(-.2,1.2)),FLinearColor(1.f,1.f,1.f,.88f),Mask::Foam,Sample(.6,1.3),Sample(.05,.12)*J.size,.35,2.2,Sample(-1.,1.));
                } else for(int n=Often(30.*Power);n>0;n--) Fx.Emit(Tail,Ahead*Speed*.45+Way*Sample(1.,3.)+FVector(Sample(-1.,1.),Sample(-1.,1.),Sample(.4,2.2)),FLinearColor(1.f,.99f,.95f,1.f),Mask::Leaf,Sample(1.6,3.),Sample(.05,.10),0.,.5,Sample(-6.,6.)).Drag=1.2;
            }
            if(!Many) for(int n=Often(70.*Power);n>0;n--) {
                static const FLinearColor Mix[]={{1.f,.86f,.30f,1.f},{1.f,.98f,.80f,1.f},{.55f,.88f,1.f,1.f}};
                const FVector From=Frame.TransformPosition(FVector(-.46*Type.length,Sample(-.4,.4)*Type.width,Sample(.1,.7))*100.)*.01;
                Fx.Emit(From,Ahead*Speed*Sample(.25,.6)+FVector(Sample(-.8,.8),Sample(-.8,.8),Sample(.2,1.6)),Mix[Fx.Random.RandRange(0,2)],n%3?Mask::Core:Mask::Halo,Sample(.5,1.1),Sample(.02,.05),0.,.6).Drag=.8;
            }
        } else if(Power>.1 && Speed>5.) for(double D:{-1.,1.}) {
            if(Game.active==Rio && D<0.) continue;
            if(Pipes==1 && D>0.) continue;
            const double X=Game.active==Trail?-2.25:Game.active==Rio?-2.27:Game.active>=Garage?-Type.length*.485:-2.36;
            const double Y=Game.active==Trail?66.:Game.active>=Garage?Type.width*27.:74.;
            const double (*Pipe)[3]=Pipes?&Fits->pipe[D>0.?1:0]:nullptr;
            const FVector Tail=Local.TransformPosition(Pipe?FVector((*Pipe)[0],(*Pipe)[1],(*Pipe)[2])*100.:FVector(X*100.,D*Y,45.))*.01;
            // It lights up long and orange when he puts his foot down, and settles into a blue one.
            const double Fresh=FMath::Clamp(Game.boost*1.2,0.,1.), Way=Sample(.86,1.14);
            Burner(Tail,-Local.GetUnitAxis(EAxis::X)+Sky*.05,(.75+1.25*Power)*Way,.115+.085*Power,FLinearColor(.16f,.42f,1.f),FMath::Lerp(FLinearColor(.45f,.12f,1.f),FLinearColor(1.f,.34f,.05f),float(Fresh)),.55+.45*Power);
            if(T>=Fx.NextLamp) { Fx.NextLamp=T+.09; Flare(Tail-Ahead*.5+Sky*.2,FLinearColor(.45f,.55f,1.f),420.*Power,9.,.16); }
            if(Sample(0.,1.)<Dt*26.) { auto& M=Fx.Emit(Tail-Ahead*.6,Ahead*Speed*.8+FVector(Sample(-1.,1.),Sample(-1.,1.),Sample(.2,1.6)),FLinearColor(1.f,.72f,.3f,1.f),Mask::Core,Sample(.25,.6),.02,0.,3.); M.Drag=1.; }
        }
        const bool Landing=Fx.InAir && !Game.airborne && !Clear && Speed>7.;
        if(Landing || (Game.motion.skid>.39 && T>=Fx.NextDust && !Game.airborne)) {
            Fx.NextDust=T+.034;
            // Smoke from the wheels that slide, and from all of them when he comes down. Off the road it is the colour of the ground.
            const Chassis& Under=Game.motion.chassis;
            const Undercart& Frame=UndercartOf(Type);
            const bool Firm=!Game.paved || Game.paved(P.x,P.y,P.z);
            const double Sandy=FMath::Max(Strand(P.x,P.y),Desert(P.x,P.y)),White=Snowfield(P.x,P.y,P.z);
            const FLinearColor Earth=FMath::Lerp(FMath::Lerp(FLinearColor(.23f,.19f,.11f,.4f),FLinearColor(.66f,.53f,.34f,.46f),float(Sandy)),
                FLinearColor(.9f,.94f,1.f,.5f),float(White));
            const FLinearColor Dust=Firm?FLinearColor(.80f,.82f,.85f,.40f):Earth;
            for(int j=0;j<(Landing?28:4);j++) {
                const int i=j%Frame.wheels;
                if(!Landing && Under.slide[i]<.34) continue;
                const double D=i%2?1.:-1.;
                const FVector Tyre=Origin+Side*Frame.b[i]+Ahead*(Frame.a[i]-Sample(.1,.5))+Sky*.14;
                // Curls that start fast and hang still at once; what comes down hard rolls it out flat over the ground.
                auto& M=Fx.Emit(Tyre,Side*(D*Sample(1.,Landing?11.:3.4))+Sky*Sample(.2,Landing?1.2:1.9)+Ahead*Speed*(Landing?Sample(.1,.6):Sample(.16,.42)),
                    Dust,Mask::Smoke,Landing?Sample(.7,1.3):Sample(.8,1.7),.26,Landing?1.9:1.5,-.25,Sample(-1.2,1.2)); M.Drag=Landing?2.6:2.1; M.Wind=.8;
                if(!Firm && j%2==0) Fx.Emit(Tyre,Side*(D*Sample(.4,3.))+Sky*Sample(1.6,4.6)+Ahead*Speed*Sample(.2,.5),(White>.4?FLinearColor(.95f,.98f,1.f,.95f):FMath::Lerp(FLinearColor(.12f,.085f,.045f,1.f),FLinearColor(.62f,.48f,.30f,1.f),float(Sandy))),White>.4?Mask::Core:Mask::Drop,Sample(.5,.9),Sample(.016,.05),0.,11.);
            }
        }
        const double Soak=Game.weather.wet;
        // A real slide on tarmac leaves clouds that hang behind him for a while.
        if(Game.motion.skid>.6 && Speed>9. && !Game.airborne && Soak<.4 && T>=Fx.NextCloud && (!Game.paved || Game.paved(P.x,P.y,P.z))) {
            Fx.NextCloud=T+.07;
            for(double D:{-1.,1.}) { auto& M=Fx.Emit(Origin+Side*(D*Type.width*.4)-Ahead*(Type.length*.36)+Sky*.25,Side*(D*Sample(.2,1.4))+Sky*Sample(.5,1.3)+Ahead*Speed*.12,
                FLinearColor(.84f,.86f,.89f,.42f),Mask::Smoke,Sample(2.2,3.8),.42,1.35,-.16,Sample(-.6,.6)); M.Drag=1.2; M.Wind=1.; }
        }
        // Off the road the wheels raise what lies there: powder in the snow, sand on the beach, red dust in the canyon, grass and clods in the meadow. It goes out to both sides in wings,
        // where he sees it past his own car, and a cloud stays hanging behind him.
        if(Speed>4. && !Game.airborne && T>=Fx.NextTrack && Game.paved && !Game.paved(P.x,P.y,P.z)) {
            Fx.NextTrack=T+.033;
            const double Shore=Strand(P.x,P.y), Red=Desert(P.x,P.y), White=FMath::Max(Snowfield(P.x,P.y,P.z),Terrain(P.x,P.y)>.4?Game.weather.white:0.), Loose=FMath::Max3(White,Shore,Red), Dry=FMath::Max(White,1.-Soak);
            const double Slide=FMath::Min(1.,Game.motion.skid*1.3), Much=FMath::Min(1.2,(Speed-4.)/17.+.35*Slide)*Dry;
            const FLinearColor Ground=FMath::Lerp(FMath::Lerp(FMath::Lerp(FLinearColor(.36f,.31f,.19f),FLinearColor(.80f,.67f,.47f),float(Shore)),FLinearColor(.74f,.40f,.20f),float(Red)),FLinearColor(.95f,.975f,1.f),float(White));
            if(Much>.05 && Terrain(P.x,P.y)>.12) for(double D:{-1.,1.}) {
                const FVector Tyre=Origin+Side*(D*Type.width*.44)-Ahead*(Type.length*.36)+Sky*.12;
                const double Turned=1.+Slide*Sample(0.,1.2);
                // What hangs: thin over grass, thick over anything loose.
                { auto& M=Fx.Emit(Tyre,Side*(D*Sample(1.2,4.2)*Turned)+Sky*Sample(.6,1.7)+Ahead*Speed*Sample(.10,.24),Ground.CopyWithNewOpacity(float((.13+.33*Loose)*FMath::Min(1.,Much))),Mask::Smoke,
                    Sample(1.,1.7)*(1.+1.1*FMath::Max(Shore,Red)+.4*White),.24,1.05+Speed*.030,-.04,Sample(-.8,.8)); M.Drag=1.7; M.Wind=.9; }
                if(Loose>.35) {
                    // The wing itself, and the grains that fly ahead of it. In the sun the snow glitters.
                    for(int k=0;k<2;k++) { auto& M=Fx.Emit(Tyre+Ahead*Sample(-.2,.3),Side*(D*Sample(2.2,5.8)*(.45+.55*Much)*Turned)+Sky*Sample(1.5,4.)*(.4+.6*Much)+Ahead*Speed*Sample(.34,.56),
                        Ground.CopyWithNewOpacity(float((White>.4?.62:.50)*FMath::Min(1.,Much))),k?Mask::Spray:Mask::Smoke,Sample(.40,.78),k?.16:.11,(k?1.15:.70)*(.5+.5*Much),9.); M.Pose=FMote::Flying; M.Drag=.5; }
                    for(int k=0;k<3;k++) Fx.Emit(Tyre,Side*(D*Sample(.8,5.2)*Turned)+Sky*Sample(1.4,4.6)*(.5+.5*Much)+Ahead*Speed*Sample(.25,.5),White>.4?FLinearColor(1.f,1.f,1.f,.95f):(Ground*.82f).CopyWithNewOpacity(.95f),
                        White>.4?(k?Mask::Halo:Mask::Glint):Mask::Drop,Sample(.45,1.),White>.4?(k?Sample(.018,.045):Sample(.05,.11)):Sample(.012,.030),0.,9.5,Sample(-3.,3.)).Drag=.6;
                } else {
                    // Mown grass, a clod now and then, and the petal of a flower.
                    for(int k=0;k<2;k++) { const double Pick=Sample(0.,1.); const bool bClod=Pick<.22, bPetal=Pick>.95;
                        static const FLinearColor Petals[]={FLinearColor(.95f,.20f,.08f),FLinearColor(1.f,.80f,.10f),FLinearColor(.95f,.95f,.98f),FLinearColor(.42f,.36f,.95f)};
                        auto& M=Fx.Emit(Tyre,Side*(D*Sample(.6,3.8)*Turned)+Sky*Sample(1.8,4.8)*(.45+.55*Much)+Ahead*Speed*Sample(.28,.58),
                            bPetal?Petals[Fx.Random.RandRange(0,3)]:bClod?FLinearColor(.105f,.068f,.036f):FMath::Lerp(FLinearColor(.10f,.24f,.035f),FLinearColor(.34f,.52f,.09f),Fx.Random.FRand()),
                            bClod?Mask::Paper:Mask::Leaf,Sample(.55,1.15),bClod?Sample(.022,.055):Sample(.026,.058),0.,bClod?10.:6.5,Sample(-11.,11.)); M.Drag=bClod?.2:.9; M.Wind=bClod?0.:.5; }
                }
            }
        }
        // On a wet road every car throws up a plume of spray.
        if(Soak>.25 && Speed>7. && !Game.airborne && T>=Fx.NextSoak) {
            Fx.NextSoak=T+.045;
            const FLinearColor Plume(.78f,.84f,.92f,float(.085*Soak*FMath::Min(1.,Speed/28.)));
            for(double D:{-1.,1.}) {
                const FVector Tyre=Origin+Side*(D*Type.width*.4)-Ahead*(Type.length*.4)+Sky*.12;
                Fx.Emit(Tyre,Side*(D*Sample(.3,1.6))+Sky*Sample(.8,2.6)-Ahead*Speed*Sample(.05,.2)+Ahead*Speed*.5,
                    Plume,Mask::Spray,Sample(.3,.55),.22,.9+Speed*.02,4.);
                Fx.Emit(Tyre,Sky*Sample(.3,1.2)+Ahead*Speed*.55,Plume,Mask::Smoke,Sample(.35,.6),.2,.8+Speed*.018,1.5,Sample(-1.,1.));
            }
        }
    }
    Fx.InAir=Game.airborne;

    // Everything below belongs to free play: things collected, knocked over,
    // sprayed and flown through.
    const auto Gold=FLinearColor(1.f,.72f,.07f),Flame=FLinearColor(1.f,.42f,.05f),Aqua=FLinearColor(.18f,.92f,1.f);
    const auto Burst=[&](const FVector& At,int Count,double Power,const FLinearColor* Palette,int Shades,Mask Shape,double Size) {
        for(int i=0;i<Count;i++) {
            const double A=Sample(0.,2.*PI),B=Sample(-.3,1.);
            const FVector Out(FMath::Cos(A)*FMath::Sqrt(1.-B*B*.6),FMath::Sin(A)*FMath::Sqrt(1.-B*B*.6),B);
            const bool bPaper=Shape==Mask::Paper;
            auto& M=Fx.Emit(At,Out*Sample(.35,1.)*Power*(bPaper?1.7:1.),Palette[i%Shades],Shape,bPaper?Sample(1.3,2.9):Sample(.5,1.25),Sample(.5,1.)*Size,bPaper?0.:Size*.6,bPaper?6.5:6.,Sample(3.,12.));
            if(bPaper) { M.Drag=2.4; M.Wind=.8; }
        }
    };
    int Glows=0;
    for(int i=0;i<int(Game.pickups.size());i++) {
        const auto& Item=Game.pickups[i];
        if(Item.taken || Item.gone>0. || Item.kind==Item::Pad) continue;
        const FVector At(Item.x,Item.y,Item.z);
        const double Range=FVector::DistSquared(At,Eye);
        if(Range>(Item.kind==Item::Star?330.*330.:520.*520.) || ++Glows>70) continue;
        if(Item.kind==Item::Star) {
            const double Pulse=1.+.18*FMath::Sin(T*4.+i);
            // A warm glow round it that stays small from afar, and now and then a twinkle on one of its points.
            const double Far=FMath::Sqrt(Range), Calm=1.-FMath::Clamp((Far-60.)/240.,0.,1.), Wink=FMath::Pow(FMath::Max(0.,FMath::Sin(T*1.9+i*2.4)),14.);
            Sprite(Fx.Light,At,Mask::Halo,2.*Pulse,2.*Pulse,FLinearColor(1.f,.7f,.16f,float((.07+.13*Game.weather.Night())*(.35+.65*Calm))));
            if(Wink>.02) { const FVector Tip=At+Up*.62+Right*(.5*FMath::Sin(i*1.7)); const FLinearColor Hot(1.f,.97f,.82f,float(.8*Wink*Calm)); for(int k=0;k<2;k++) Sprite(Fx.Light,Tip,Mask::Halo,k?.9*Wink:.09,k?.09:.9*Wink,Hot); }
        } else {
            const double Size=PickupSize[i]*7.4;
            if(Range<150.*150.) Sprite(Fx.Light,At,Mask::Halo,Size,Size,FLinearColor(1.f,.6f,.14f,.045f));
        }
    }
    if(Game.lastPickup>=0 && Game.lastPickup<int(Game.pickups.size())) {
        const auto& Item=Game.pickups[Game.lastPickup];
        const FVector At(Item.x,Item.y,Item.z);
        if(Item.kind==Item::Star) {
            const FLinearColor Sparks[]={Gold,FLinearColor(1.f,.95f,.55f),FLinearColor(1.f,.45f,.05f)};
            Sprinkle(At,vuur::Soort::Glitter,1.,vuur::Gold,vuur::White);
            Burst(At,22,9.,Sparks,3,Mask::Paper,.075);
            for(int i=0;i<14;i++) { const double A=i*2.*PI/14.; auto& M=Fx.Emit(At,(Right*FMath::Cos(A)+Up*FMath::Sin(A))*Sample(7.,12.),FLinearColor(1.f,.80f,.22f,1.f),Mask::Core,Sample(.5,.9),.075,0.,0.); M.Drag=3.; }
            // The flash that grows around a found star: softer after dark, when it would hide the road.
            Fx.Emit(At,FVector::ZeroVector,FLinearColor(1.f,.85f,.3f,float(.34+.5*Game.weather.Daylight())),Mask::Halo,.38,1.2,
                9.+6.*Game.weather.Daylight(),0.);
        } else if(Item.kind==Item::Ring) {
            const FLinearColor Sparks[]={Flame,FLinearColor(1.f,.9f,.7f),Aqua};
            Sprinkle(At,vuur::Soort::Glitter,1.9,vuur::Orange,vuur::Cyan);
            Burst(Origin+Sky,26,14.,Sparks,3,Mask::Paper,.08);
            Fx.Emit(At,FVector::ZeroVector,FLinearColor(1.f,.6f,.2f,.7f),Mask::Halo,.4,3.,28.,0.);
        } else {
            const FLinearColor Sparks[]={Aqua,FLinearColor(.8f,1.f,1.f)};
            Sprinkle(Origin+Sky*.6,vuur::Soort::Glitter,1.1,vuur::Cyan,vuur::White);
            Burst(Origin+Sky*.4,20,9.,Sparks,2,Mask::Drop,.06);
        }
    }
    if(Game.lastProp>=0 && Game.lastProp<int(Game.props.size())) {
        const auto& Item=Game.props[Game.lastProp];
        const FVector At(Item.x,Item.y,Item.z+.5);
        const FLinearColor Chips[]={FLinearColor(.86f,.62f,.3f),FLinearColor(1.f,.36f,.08f),FLinearColor(.96f,.96f,.94f),
                                    FLinearColor(.11f,.44f,.84f),FLinearColor(.96f,.76f,.11f)};
        Burst(At,16,7.+Speed*.12,Chips,5,Mask::Paper,.09);
        for(int i=0;i<5;i++) Fx.Emit(At,FVector(Sample(-2.,2.),Sample(-2.,2.),Sample(.5,2.5))+Ahead*Speed*.2,
            SmokeTint,Mask::Smoke,Sample(.6,1.2),.3,1.4,-.1,Sample(-1.,1.)).Drag=2.;
    }
    if(Game.toast==Toast::Strike && Game.toastTime>3.35) {
        const FLinearColor Pieces[]={Gold,FLinearColor(.96f,.1f,.1f),FLinearColor(.95f,.97f,1.f),Aqua,FLinearColor(.2f,.85f,.3f)};
        Burst(Origin+Ahead*6.+Sky*2.,150,15.,Pieces,5,Mask::Paper,.1);
    }
    if(Game.chute!=Fx.Chute) {
        Fx.Chute=Game.chute;
        for(int i=0;i<18;i++) Fx.Emit(Origin+Sky*(Game.chute?5.5:.3),FVector(Sample(-4.,4.),Sample(-4.,4.),Sample(-1.,2.)),
            // Only a breath of dust when he lands: the lens is close by.
            FLinearColor(.95f,.97f,1.f,Game.chute?.5f:.05f+.1f*float(Game.weather.Daylight())),Mask::Smoke,Sample(.5,1.),.5,2.4,.4,Sample(-1.,1.));
    }
    // Small fires flicker and smoke. The hose reaches them in an arc from the roof.
    if(T>=Fx.NextFlame) {
        Fx.NextFlame=T+.04;
        for(const auto& Fire:Game.fires) {
            const FVector Base(Fire.x,Fire.y,Fire.z+.3);
            if(FVector::DistSquared(Base,Eye)>420.*420.) continue;
            if(Fire.heat>0.) {
                const double Hot=.4+.6*Fire.heat;
                for(int k=0;k<2;k++) {
                    const FVector Off(Sample(-.75,.75),Sample(-.75,.75),0.);
                    // Tongues that lean together and lick up, black at the edges.
                    auto& M=Fx.Emit(Base+Off*Hot,FVector(-Off.X*.9,-Off.Y*.9,Sample(2.4,5.4)*Hot),FLinearColor(1.f,.5f,.04f,.95f),Mask::Core,Sample(.5,.95),.62*Hot,-.12,-1.6,Sample(-1.6,1.6)); M.Wind=.5; M.Drag=.25;
                }
                if(Sample(0.,1.)<.5) { auto& M=Fx.Emit(Base+Sky*2.*Hot,FVector(Sample(-.4,.4),Sample(-.4,.4),Sample(2.6,4.2)),FLinearColor(.13f,.125f,.12f,.5f),Mask::Smoke,Sample(2.8,4.6),.55*Hot,1.15,-.35,Sample(-.7,.7)); M.Wind=1.; M.Drag=.5; }
                if(Sample(0.,1.)<.45) { auto& M=Fx.Emit(Base+FVector(Sample(-.5,.5),Sample(-.5,.5),1.)*Hot,FVector(Sample(-1.,1.),Sample(-1.,1.),Sample(2.5,6.)),FLinearColor(1.f,.55f,.14f,1.f),Mask::Core,Sample(.8,1.9),Sample(.012,.028),0.,-.8); M.Wind=1.; M.Drag=.7; }
            } else if(Fire.heat< -41.) {
                Fx.Emit(Base,FVector(Sample(-1.,1.),Sample(-1.,1.),Sample(2.,4.)),FLinearColor(.93f,.95f,1.f,.5f),
                    Mask::Smoke,Sample(.8,1.6),.6,2.2,-.3,Sample(-1.,1.));
            }
        }
    }
    for(const auto& Fire:Game.fires) if(Fire.heat>0.) {
        const FVector Base(Fire.x,Fire.y,Fire.z+1.);
        if(FVector::DistSquared(Base,Eye)>420.*420.) continue;
        const double Flick=.8+.2*FMath::Sin(T*23.+Fire.x);
        Sprite(Fx.Light,Base,Mask::Halo,3.4*Flick*Fire.heat+.6,3.4*Flick*Fire.heat+.6,FLinearColor(1.f,.40f,.06f,float(.10+.14*Night)));
        Vuur.Hot.Add({Base,FLinearColor(1.f,.36f,.07f),1.3*Flick*Fire.heat,4.5});
        if(FVector::DistSquared(Base,Eye)<160.*160. && T>=Fx.NextLamp) { Fx.NextLamp=T+.10; Flare(Base+Sky,FLinearColor(1.f,.48f,.14f),2600.*Fire.heat*(.25+.75*Night)*Flick,34.,.24); }
    }
    if(Game.hose>=0 && Game.hose<int(Game.fires.size()) && T>=Fx.NextHose) {
        Fx.NextHose=T+.011;
        const auto& Fire=Game.fires[Game.hose];
        const FVector Nozzle=Origin+Ahead*1.4+Sky*2.7;
        const FVector Goal(Fire.x,Fire.y,Fire.z+.4);
        // Aim a ballistic arc at the fire.
        const double Time=FMath::Clamp(FVector::Dist(Nozzle,Goal)/22.,.35,1.6);
        FVector Throw=(Goal-Nozzle)/Time;
        Throw.Z+=.5*18.*Time;
        for(int k=0;k<3;k++) Fx.Emit(Nozzle+Throw*.03,Throw+FVector(Sample(-.8,.8),Sample(-.8,.8),Sample(-.6,.6)),FLinearColor(.80f,.94f,1.f,k?.95f:.5f),
            k?Mask::Drop:Mask::Spray,Time*Sample(.9,1.05),k?Sample(.02,.055):.16,k?0.:.9,18.);
        // Where it comes down it splashes, and steam boils off.
        auto& M=Fx.Emit(Goal+FVector(Sample(-.6,.6),Sample(-.6,.6),0.),FVector(Sample(-2.,2.),Sample(-2.,2.),Sample(1.5,4.5)),FLinearColor(.95f,.97f,1.f,.36f),Mask::Smoke,
            Sample(1.2,2.6),.45,1.9,-.5,Sample(-1.,1.)); M.Drag=1.; M.Wind=1.;
        if(Sample(0.,1.)<.25) { auto& S=Fx.Emit(Goal+FVector(Sample(-.7,.7),Sample(-.7,.7),-.5),Throw*.12,FLinearColor(.84f,.95f,1.f,.8f),Mask::Splash,Sample(.25,.4),Sample(.4,.7),Sample(.5,1.1),0.); S.Pose=FMote::Standing; }
    }
    // The jet itself: one rope of water that swells and tears on its way; the same for the cannons that somebody else works (MaatShow).
    if(Game.hose>=0 && Game.hose<int(Game.fires.size()) && Dt>0.) {
        const auto& Fire=Game.fires[Game.hose];
        const FVector Nozzle=Origin+Ahead*1.4+Sky*2.7, Goal(Fire.x,Fire.y,Fire.z+.4);
        const double Time=FMath::Clamp(FVector::Dist(Nozzle,Goal)/22.,.35,1.6);
        FVector Throw=(Goal-Nozzle)/Time; Throw.Z+=.5*18.*Time;
        Fx.Ropes.Add({Nozzle,Throw,18.,Time});
    }
    for(const auto& One:Fx.Ropes) {
        FVector L=One.From,R=One.From; FLinearColor Was(.82f,.95f,1.f,.95f); const double Own=One.From.X*.7+One.From.Y;
        constexpr int Steps=22;
        for(int k=0;k<=Steps;k++) {
            const double U=double(k)/Steps, S=U*One.Time; FVector At=One.From+One.Go*S; At.Z-=.5*One.Falls*S*S;
            FVector Way=One.Go; Way.Z-=One.Falls*S;
            const FVector Across=FVector::CrossProduct(Way,At-Eye).GetSafeNormal()*(.05+.30*U*U+.035*FMath::Sin(T*43.-k*1.9+Own)*U);
            At+=Across*.5*FMath::Sin(T*29.-k*1.3+Own)*U;
            const FLinearColor Now(.82f,.95f,1.f,float(.95-.55*U));
            if(k) Fx.Cloud.Quad(L,R,At+Across,At-Across,Was,Now,Mask::Trail);
            L=At-Across; R=At+Across; Was=Now;
        }
    }
    Fx.Ropes.Reset();
    if(Game.siren && Game.active!=Foot) {
        const auto Local=Rides[Game.active]->GetComponentTransform();
        for(int k=0;k<2;k++) {
            if((FMath::Fmod(T*2.6,1.)<.5)!=(k==0)) continue;
            const FVector Lamp=Local.TransformPosition(FVector(Type.beacon[0],(k?1.:-1.)*Type.beacon[1],Type.beacon[2])*100.)*.01;
            const bool Engine=Type.trick==Trick::Hose && k;
            Sprite(Fx.Light,Lamp,Mask::Halo,2.4,2.4,Engine?FLinearColor(1.f,.1f,.04f,.75f):FLinearColor(.08f,.3f,1.f,.8f));
        }
    }
    // Streaks rush past the lens whenever it is properly fast.
    const double Top=FMath::Max(20.,Type.drive.top);
    const double Hurry=Game.active==Foot?(Game.skydive?1.:0.):
        FMath::Clamp((Speed/Top-.72)*2.4,0.,1.)+.7*FMath::Max(Game.boost,Game.padBoost>0.?1.:0.);
    if(Hurry>.08 && T>=Fx.NextLine) {
        Fx.NextLine=T+.012;
        const FVector View=Camera->GetForwardVector();
        const FVector Travel=Game.skydive?-Sky:View;
        for(int k=0;k<(Hurry>.8?3:2);k++) {
            const double A=Sample(0.,2.*PI),R=Sample(2.6,7.5);
            const FVector Start=Eye+Travel*Sample(16.,30.)+(Right*FMath::Cos(A)+Up*FMath::Sin(A))*R;
            const FVector End=Start+Travel*Sample(2.4,5.5)*(.5+Hurry);
            const FVector Wide=FVector::CrossProduct(Travel,Start-Eye).GetSafeNormal()*.022;
            const FLinearColor Tint(1.f,1.f,1.f,float(.1+.22*FMath::Min(1.,Hurry)));
            Fx.Cloud.Quad(Start-Wide,Start+Wide,End+Wide*.3,End-Wide*.3,Tint,FLinearColor(1.f,1.f,1.f,0.f),Mask::Trail);
        }
    }
    AnimateLowFlight(Dt);                             // spray, dust and leaves under a plane (IslandVaart.cpp)
    // A helicopter close to the ground or the water blows a ring of dust or spray.
    if(Game.Hovering() && Game.airborne && Type.trick!=Trick::Gift) {
        const double Under=P.z-FMath::Max(0.,Game.Floor(P.x,P.y,P.z));
        if(Under<16. && T>=Fx.NextDust) {
            Fx.NextDust=T+.03;
            const bool Wet=Surface(P.x,P.y)<.2, bHard=!Wet && Game.paved && Game.paved(P.x,P.y,P.z-Under);
            const double White=FMath::Max(Snowfield(P.x,P.y,P.z-Under),Game.weather.white), Red=Desert(P.x,P.y), Loose=FMath::Max3(White,Red,Strand(P.x,P.y));
            const FLinearColor Blown=Wet?FLinearColor(.86f,.96f,1.f):FMath::Lerp(FMath::Lerp(FLinearColor(.66f,.60f,.48f),FLinearColor(.76f,.44f,.24f),float(Red)),FLinearColor(.95f,.975f,1.f),float(White));
            for(int k=0;k<4;k++) {
                const double A=Sample(0.,2.*PI);
                const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                const FVector Foot(P.x,P.y,P.z-Under+.2); const double Near=1.-Under/16.;
                auto& M=Fx.Emit(Foot+Out*Sample(2.4,5.5),Out*Sample(9.,17.)+FVector(-Out.Y,Out.X,0.)*Sample(1.,4.)+Sky*Sample(.2,1.6),
                    Blown.CopyWithNewOpacity(float(Wet?.60*Near:(.16+.40*Near)*(.75+.5*Loose))),Wet?Mask::Spray:k?Mask::Dust:Mask::Smoke,Sample(.8,1.7),.45,2.1,Wet?2.:-.3,Wet || k!=1?Sample(-1.,1.):0.); M.Drag=1.6;
                if(k==1) { M.Pose=FMote::Flying; M.Radius=.30; M.Growth=1.1; }
                // What lies about flies along: blades and leaves from the grass, flakes from the snow, drops from the water.
                if(k<2 && !bHard) { const FLinearColor Bit=Wet?FLinearColor(.84f,.95f,1.f,.9f):White>.4?FLinearColor(1.f,1.f,1.f,.95f):Loose>.4?(Blown*.7f).CopyWithNewOpacity(1.f):FMath::Lerp(FLinearColor(.12f,.27f,.04f),FLinearColor(.45f,.47f,.12f),Fx.Random.FRand());
                    auto& F=Fx.Emit(Foot+Out*Sample(2.,5.),Out*Sample(7.,15.)+Sky*Sample(1.5,5.5),Bit,Wet?Mask::Drop:White>.4?Mask::Halo:Loose>.4?Mask::Paper:Mask::Leaf,Sample(.8,1.8),Sample(.025,.06),0.,6.,Sample(-9.,9.)); F.Drag=.9; }
                // On the water it draws rings that run outwards.
                if(Wet && k==0) { FVector At=Foot+Out*Sample(3.,9.); At.Z=WaterTop(At)+.07; auto& F=Fx.Emit(At,Out*Sample(3.,7.),FLinearColor(.88f,.97f,1.f,float(.5*Near)),Mask::Foam,Sample(1.,1.9),.6,1.2,0.,Sample(-.4,.4)); F.Pose=FMote::Lying; F.Drag=.9; }
            }
        }
    }
    const bool Cheer=Game.celebration>Fx.LastCheer;
    const bool Finish=Game.show>Fx.LastShow && Game.personalBest;
    if(Cheer || Finish || (Game.celebration>2.9 && T>=Fx.NextBurst)) {
        const bool Pitch=Game.celebration>2.9;
        Fx.NextBurst=T+.43;
        for(int i=0;i<(Pitch?150:147);i++) {
            const double D=i%2?1.:-1.;
            const FVector Spot=Pitch?FVector(PitchX+Sample(-26.,46.),D*16.,4.):
                Origin+Ahead*FMath::Max(7.,Speed*.42)+Side*D*6.+Sky*.4;
            const FVector V=Pitch?FVector(Sample(-5.,5.),-D*Sample(3.,11.),Sample(10.,19.)):
                Sky*Sample(7.,16.)-Side*D*Sample(3.,9.)+Ahead*Sample(-3.,8.);
            const FLinearColor Pieces[]={FLinearColor(.013f,.017f,.022f),FLinearColor(.95f,.97f,1.f),
                FLinearColor(1.f,.59f,.026f),FLinearColor(.98f,.12f,.012f),FLinearColor(.014f,.52f,.91f)};
            // Shot up fast, then it flutters down slowly; one in twelve is a long curling ribbon.
            auto& M=Fx.Emit(Spot,V*1.75,Pieces[(i/2)%(Pitch?2:5)],Mask::Paper,Sample(2.6,5.2),Sample(.045,.09),0.,6.,Sample(4.,13.)); M.Drag=2.1; M.Wind=.8;
            if(i%12==0) { M.Pose=FMote::Streamer; M.Drag=1.6; M.Radius=.03; M.Life+=1.; }
        }
        if(!Pitch) for(double D:{-1.,1.}) Sprinkle(Origin+Ahead*FMath::Max(9.,Speed*.5)+Side*D*5.+Sky*3.,vuur::Soort::Glitter,1.6,vuur::Gold,D>0.?vuur::Pink:vuur::Cyan);
    }
    Fx.LastShow=Game.show;
    Fx.LastCheer=Game.celebration;
    // ---- Move all of it, then draw it from the back to the front: clouds that lie wrongly over one another look like cut paper.
    struct FOrder { float Far; int32 Index; };
    TArray<FOrder,TInlineAllocator<512>> Order;
    for(int k=Fx.Motes.Num()-1;k>=0;k--) {
        auto& M=Fx.Motes[k];
        M.Age+=Dt;
        if(M.Age<0.) continue;
        M.Velocity.Z-=M.Gravity*Dt;
        if(M.Drag>0.) { const FVector Air=Breeze*M.Wind; M.Velocity=Air+(M.Velocity-Air)*FMath::Exp(-M.Drag*Dt); }
        M.P+=M.Velocity*Dt;
        if(M.Age>=M.Life || M.P.Z<(M.Pose==FMote::Standing?-1.5:0.)) Fx.Motes.RemoveAtSwap(k,1,EAllowShrinking::No);
    }
    for(int k=0;k<Fx.Motes.Num();k++) if(const auto& One=Fx.Motes[k]; One.Age>=0.) Order.Add({float(FVector::DistSquared(One.bDek?AanM(One.P,true):One.P,Eye)),k});
    Order.Sort([](const FOrder& A,const FOrder& B) { return A.Far>B.Far; });
    const FVector Sight=Origin+Sky-Eye; const double Span=FMath::Max(1.,Sight.SizeSquared());
    FMote Moved;                                     // what sails along with the cruise ship is drawn where she is now
    for(const FOrder& O:Order) {
        const FMote* Which=&Fx.Motes[O.Index]; if(Which->bDek) { Moved=*Which; Moved.P=AanM(Moved.P,true); Which=&Moved; }
        const FMote& M=*Which;
        const double U=M.Age/M.Life;
        const bool Chip=M.Shape==Mask::Paper || M.Shape==Mask::Leaf, Billow=M.Shape==Mask::Smoke || M.Shape==Mask::Smoke2 || M.Shape==Mask::Smoke3 || M.Shape==Mask::Dust;
        auto Tint=M.Colour;
        Tint.A*=float(Chip?FMath::Min(1.,(1.-U)*4.):Billow?(1.-U*U)*FMath::Min(1.,.3+M.Age/.14):1.-U*U);
        const double Angle=M.Rotation+M.Spin*M.Age;
        if(M.Pose==FMote::Standing) {
            // Up at once, and slowly down again, while it spreads.
            const double High=M.Growth*FMath::Sin(PI*FMath::Pow(U,.55)), Wide=M.Radius*(.62+.75*U);
            const FVector Axis=(Sky+M.Velocity*.085).GetSafeNormal()*FMath::Max(.02,High), Across=FVector::CrossProduct(Axis,M.P-Eye).GetSafeNormal()*(M.Rotation>3.14?Wide:-Wide);
            Tint.A=M.Colour.A*float(FMath::Min(1.,(1.-U)*2.2));
            Fx.Cloud.Quad(M.P-Across+Axis,M.P-Across,M.P+Across,M.P+Across+Axis,Tint,Tint,Mask::Splash);
            continue;
        }
        const double Width=FMath::Max(.01,M.Radius+M.Growth*M.Age);
        if(M.Pose==FMote::Lying) {
            const double C=FMath::Cos(Angle)*Width,S=FMath::Sin(Angle)*Width; const FVector X(C,S,0.),Y(-S,C,0.),At=M.P+Sky*FMath::Min(.5,FMath::Sqrt(double(O.Far))*.0008);
            Fx.Cloud.Quad(At-X-Y,At-X+Y,At+X+Y,At+X-Y,Tint,Tint,M.Shape);
            continue;
        }
        if(M.Pose==FMote::Flying) {
            const double Go=M.Velocity.Size(); const FVector Long=M.Velocity*((Width*(1.+Go*.10))/FMath::Max(.1,Go)), Across=FVector::CrossProduct(Long,M.P-Eye).GetSafeNormal()*Width;
            Fx.Cloud.Quad(M.P-Across-Long,M.P-Across+Long,M.P+Across+Long,M.P+Across-Long,Tint,Tint,M.Shape);
            continue;
        }
        if(M.Pose==FMote::Streamer) {
            // A ribbon that curls down behind its own beginning.
            const FVector Down=(M.Velocity-Sky*.4).GetSafeNormal(), One=FVector::CrossProduct(Down,FVector(.3,.5,.8)).GetSafeNormal(), Two=FVector::CrossProduct(Down,One);
            const auto On=[&](int k) { const double A=Angle*.35+k*1.05; return M.P-Down*(k*.085)+(One*FMath::Cos(A)+Two*FMath::Sin(A))*(.09*FMath::Min(1.,.3+k*.12)); };
            FVector Was=On(0); const FVector Edge=Down*.035;
            for(int k=1;k<=10;k++) { const FVector Now=On(k); Fx.Cloud.Quad(Was-Edge,Was+Edge,Now+Edge,Now-Edge,Tint,Tint,Mask::Paper); Was=Now; }
            continue;
        }
        const double Height=Width*(Chip?.49*FMath::Sin(Angle*1.82):1.);
        if(M.Shape==Mask::Leaf) {
            if(O.Far<4.f) continue;      // never one across the whole picture
            const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
            const FVector X=(Right*C+Up*S)*Width*1.5,Y=(Up*C-Right*S)*(Height*1.5+(Height<0.?-.16:.16)*Width),Mid=M.P-X*.12;
            Fx.Cloud.Quad(M.P-X,Mid+Y,M.P+X,Mid-Y,Tint*.82f,Tint,Mask::Paper);
            continue;
        }
        if(M.bHot) { Tint=FLinearColor(float(FMath::Pow(1.-U,.75)),.07f,0.f,M.Colour.A*float(FMath::Min(1.,(1.-U)*2.4))); }
        // What hangs between the lens and him thins out: he never loses sight of himself.
        else if(Billow && Width>.35) {
            const double Along=FVector::DotProduct(M.P-Eye,Sight)/Span;
            if(Along>-.2 && Along<1.) Tint.A*=float(FMath::Clamp(FVector::Dist(M.P,Eye+Sight*FMath::Max(0.,Along))/(Width+1.4)-.12,.10,1.));
        }
        // A flash gives light, it does not hang in front of things; and whoever rides through one is not blinded.
        if(M.Shape==Mask::Halo && Width>.8 && !M.bHot) { Tint.A*=float(.30*FMath::Clamp(FMath::Sqrt(double(O.Far))/(Width*1.5)-.45,0.,1.)); if(Tint.A>.004f) Sprite(Fx.Light,M.P,M.Shape,Width,Height,Tint,Angle); continue; }
        // A crown of water stands on its foot; tumbling through the air it looks like fur, so there it is drops.
        Sprite(Fx.Cloud,M.P,M.Shape==Mask::Splash?Mask::Spray:M.Shape,Width,Height,Tint,Angle);
        if(M.bGlint) {
            // It twinkles while it falls.
            const double Wink=.35+.65*FMath::Pow(FMath::Abs(FMath::Sin(M.Age*9.+M.Rotation)),6.), Big=Width*(3.4+5.*Wink);
            FLinearColor C=M.Colour; C.A=float((1.-U)*Wink*.9); Sprite(Fx.Light,M.P,Mask::Glint,Big,Big,C,M.Rotation*.12);
        }
    }
    Fx.Cloud.Flush();
    Fx.Light.Flush();
}
