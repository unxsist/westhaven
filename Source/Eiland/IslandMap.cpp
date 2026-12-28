// The map: the whole island painted from what stands in the world, with every road, house and place on it. It unrolls like the map
// of a treasure; he drags it about, picks a place, and jumps there or lets himself be led. IslandChart.cpp paints it,
// IslandChartRoom.cpp brings it to the card, IslandCompass.cpp has the little round one and everything that moves.
#include "IslandBlokShow.h"
#include "IslandPaint.h"
#include "IslandChartRoom.h"
#include "ChartArt.inl"
#include "IslandKabel.h"
#include "IslandDorp.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace island;

namespace
{
// Which photograph belongs to a place: that of its trip, or the one that was taken for its number. The dinosaur island has had one of its own for longer.
int Photograph(int Trip,int Mark,const FString& Name)
{
    int i=Trip>=0?Trip:Name==TEXT("Dino-eiland")?28:-1;
    if(i<0) for(int k=0;k<int(UE_ARRAY_COUNT(Dash::Play::Marks));k++) if(Dash::Play::Marks[k]==Mark && Mark>=0) i=Dash::Play::Trips+k;
    return i<Dash::Play::Places?i:-1;
}
// From how close by a place shows: the great ones always, hamlets and squares when he leans over the paper, bridges and wonders when he looks closely.
double Closer(int Rank) { return Rank<=0?0.:Rank==1?1.45:2.35; }
}

// Everything that stands in the world is handed to the painter: which model, what it is made of, and where. It looks at the
// same parts as -IslandDump does, so Tests/Chart.cpp and Tools/kaart see what the game sees.
void AIslandPilot::PaintChart()
{
    if(MapRoom) return;
    const double Began=FPlatformTime::Seconds();
    MapRoom=MakeShared<FChartRoom>();
    auto All=MakeShared<FChartHarvest>();
    // What moves is drawn where it is, not where it began.
    TSet<const USceneComponent*> Goes;
    const auto Loose=[&](const USceneComponent* Each) { if(Each && Each!=GetRootComponent()) Goes.Add(Each); };
    for(const auto* List:{&Flotilla,&BoatWash,&AirShow,&Flock,&Wagons,&Markers,&Jibs,&Hearths}) for(const USceneComponent* Each:*List) Loose(Each);
    for(const USceneComponent* Each:RaceCraft) Loose(Each);
    for(const USceneComponent* Each:Rides) Loose(Each);
    for(const USceneComponent* Each:Bodies) Loose(Each);
    for(const auto& Each:Cars) Loose(Each.Root);
    for(const auto& Each:RailCars) Loose(Each.Body);
    for(const auto& Each:RailBooms) Loose(Each.Arm);
    for(const auto& Each:Stock) Loose(Each.Root);
    for(const auto& Each:Lots) Loose(Each.Root);
    for(const auto& Each:Field.Rigs) Loose(Each.Root);
    for(const auto& Each:Workshop.Sites) for(const auto& Lorry:Each.Lorries) Loose(Lorry.Root);
    for(const USceneComponent* Each:Wonders.Plane) Loose(Each);
    for(const USceneComponent* Each:Wonders.Balloon) Loose(Each);
    for(const USceneComponent* Each:{static_cast<const USceneComponent*>(Tender),static_cast<const USceneComponent*>(Rope),static_cast<const USceneComponent*>(JumpCars[0].Root),static_cast<const USceneComponent*>(JumpCars[1].Root),static_cast<const USceneComponent*>(SprintCar.Root),
        static_cast<const USceneComponent*>(Hall.Root),static_cast<const USceneComponent*>(Stage),static_cast<const USceneComponent*>(Canopy),static_cast<const USceneComponent*>(SpaceCapsule),static_cast<const USceneComponent*>(SpaceHull),static_cast<const USceneComponent*>(SpaceChutes),
        static_cast<const USceneComponent*>(Wonders.Engine.Root),static_cast<const USceneComponent*>(Wonders.Santa.Root),static_cast<const USceneComponent*>(Lore.Way),static_cast<const USceneComponent*>(Lore.Pillar),static_cast<const USceneComponent*>(Lore.Pointer)}) Loose(Each);
    const auto Coat=[](const UMeshComponent* Mesh) {
        UMaterialInterface* Skin=Mesh->GetNumMaterials()?Mesh->GetMaterial(0):nullptr;
        if(!Skin) return FString(TEXT("none"));
        if(const auto* Made=Cast<UMaterialInstanceDynamic>(Skin)) {
            FLinearColor Tint(0.f,0.f,0.f); Made->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Tint")),Tint);
            return (Made->Parent?Made->Parent->GetName():FString(TEXT("?")))+TEXT(":")+Tint.ToFColor(true).ToHex().Left(6);
        }
        return Skin->GetName();
    };
    TInlineComponentArray<UActorComponent*> Parts; GetComponents(Parts);
    for(const UActorComponent* Part:Parts) {
        const auto* Body=Cast<USceneComponent>(Part);
        if(!Body || !Body->IsVisible()) continue;
        bool bGoes=false; for(const USceneComponent* Up=Body;Up && !bGoes && Goes.Num();Up=Up->GetAttachParent()) bGoes=Goes.Contains(Up);
        if(bGoes) continue;
        if(const auto* Mesh=Cast<UStaticMeshComponent>(Part)) {
            if(!Mesh->GetStaticMesh()) continue;
            const FString Path=Mesh->GetStaticMesh()->GetOutermost()->GetName();
            const auto* Many=Cast<UInstancedStaticMeshComponent>(Mesh);
            if(Many && (!Many->PerInstanceSMData.Num() || !chart::Plan::Seen(TCHAR_TO_UTF8(*Path)))) continue;
            if(!Many && Mesh->GetAttachParent()!=GetRootComponent() && Path.Contains(TEXT("/Mods/"))) continue;      // the wheels and doors of a ride
            auto& Row=All->Rows.AddDefaulted_GetRef();
            Row.Mesh=TCHAR_TO_UTF8(*Path); Row.Skin=TCHAR_TO_UTF8(*Coat(Mesh)); Row.Box=Mesh->GetStaticMesh()->GetBoundingBox(); Row.At=Mesh->GetComponentTransform();
            if(Many) { Row.bMany=true; Row.Each=Many->PerInstanceSMData; }
        } else if(auto* Made=const_cast<UProceduralMeshComponent*>(Cast<UProceduralMeshComponent>(Part))) {
            const std::string Skin=TCHAR_TO_UTF8(*Coat(Made));
            if(!chart::Plan::Wanted(Skin.c_str())) continue;
            for(int s=0;s<Made->GetNumSections();s++) if(const FProcMeshSection* Section=Made->GetProcMeshSection(s)) {
                auto& Cloth=All->Cloths.AddDefaulted_GetRef(); Cloth.Skin=Skin;
                const FTransform At=Made->GetComponentTransform();
                Cloth.Points.Reserve(Section->ProcVertexBuffer.Num()); for(const FProcMeshVertex& V:Section->ProcVertexBuffer) Cloth.Points.Add(FVector3f(At.TransformPosition(V.Position)*.01));
                Cloth.Corners.Reserve(Section->ProcIndexBuffer.Num()); for(uint32 i:Section->ProcIndexBuffer) Cloth.Corners.Add(int32(i));
            }
        }
    }
    for(const auto& Lamp:Lanterns) All->Lamps.push_back({float(Lamp.At.X),float(Lamp.At.Y),Lamp.Power>500.f?11.f:7.f});
    All->Pools=Game.basins;
    for(const auto& L:Roads.Lines()) All->Roads.push_back({L.line,L.half,L.outer,L.rank,false,chart::Sort::Road});
    for(const auto& M:Roads.Meetings()) All->Corners.push_back({M.x,M.y,M.lamps,M.island});
    All->Turns=Roads.Turns();
    const auto& Lap=TrackLine();
    for(const Street& Each:Atlas->Roads()) {
        const bool bRace=Each.closed && Each.width==TrackWidth && FMath::Abs(Each.line[0].x-Lap[0].x)+FMath::Abs(Each.line[0].y-Lap[0].y)<1.;
        All->Ways.push_back({Each.line,Each.width*.5,0.,0,Each.closed,bRace?chart::Sort::Track:Each.width<6.?chart::Sort::Path:chart::Sort::Road});
    }
    // The sledge runs, the small trains and the cable car, as they lie.
    const auto Run=[&](const dorp::Baan& Line,double Half,chart::Sort Kind) {
        chart::Course One; One.half=Half; One.rank=9; One.sort=Kind; One.plain=true;
        for(double S=0.;S<Line.Long();S+=6.) { const dorp::V At=Line.At(S); One.line.push_back({At.x,At.y,At.z}); }
        const dorp::V End=Line.At(Line.Long()); One.line.push_back({End.x,End.y,End.z});
        All->Runs.push_back(MoveTemp(One));
    };
    Run(dorp::Slee(0),2.4,chart::Sort::Snowrun); Run(dorp::Slee(1),2.4,chart::Sort::Ashrun); Run(dorp::Mijn(),1.4,chart::Sort::Rack); Run(dorp::Vuurspoor(),1.4,chart::Sort::Rack);
    { chart::Course Rope_; Rope_.half=.6; Rope_.rank=9; Rope_.sort=chart::Sort::Rope; Rope_.plain=true; for(const dorp::Mast& Each:dorp::Rope()) Rope_.line.push_back({Each.foot.x,Each.foot.y,Each.rope}); All->Runs.push_back(MoveTemp(Rope_)); }
    // Where there is asphalt, as the builder marked it (Mark in IslandKit.inl).
    const uint8* Floors=Cover.GetData();
    All->Paved=[Floors](double X,double Y) { const int I=int(X/CoverCell+CoverW/2), J=int(Y/CoverCell+CoverH/2); return I>=0 && J>=0 && I<CoverW && J<CoverH && (Floors[J*CoverW+I]&4)!=0; };
    UE_LOG(LogTemp,Display,TEXT("ISLAND_CHART copied %d rows and %d sheets in %.0f ms"),All->Rows.Num(),All->Cloths.Num(),(FPlatformTime::Seconds()-Began)*1000.);
    MapRoom->Begin(All);
}

void AIslandPilot::FinishChart()
{
    if(MapRoom) MapRoom->Step();
    static const bool bStamps=bTest && FParse::Param(FCommandLine::Get(),TEXT("IslandStempel")); if(bStamps) MakeStamps();
}
void AIslandPilot::StopChart() { if(MapRoom) MapRoom->Stop(); }

// How far away it can go: all of the paper is just to be seen, on a whole screen and on half of one.
static double Farthest(const FVector2D& Desk) { return .94*FMath::Min(Desk.X*11.6/chart::Wide,Desk.Y*11.6/chart::High); }

void AIslandPilot::OpenMap()
{
    auto& M=Globe;
    FZeeView Zee(*this);                          // on the cruise ship at sea he is where she is
    const Pose& P=Game.Player();
    bMap=true; bHelp=bBrowse=false;
    ButtonAge=0.;
    M.Places.Reset();
    const auto& All=Atlas->Spots();
    for(int i=0;i<int(All.size());i++) {
        FPlace Each; Each.Name=UTF8_TO_TCHAR(All[i].name); Each.X=All[i].x; Each.Y=All[i].y; Each.Sort=All[i].sort; Each.Trip=All[i].trip; Each.Seen=All[i].mark; Each.Rank=All[i].rank; Each.Yaw=All[i].yaw;
        M.Places.Add(Each);
    }
    // The friends, and the jobs that begin in a blue ring.
    for(int i=1;i<int(Who::Flip);i++) {
        const Friend& F=FriendOf(Who(i));
        FPlace Each; Each.Name=UTF8_TO_TCHAR(F.name); Each.X=F.x; Each.Y=F.y; Each.Who=Who(i); Each.Sort=Sort::Person;
        M.Places.Add(Each);
    }
    for(int i=0;i<Lore.Circles.Num();i++) if(!Saga.resting && Saga.Open(Lore.CircleJob[i])) {
        const FVector At=Lore.Circles[i]->GetRelativeLocation()*.01;
        const Quest& Q=Quests()[Lore.CircleJob[i]];
        FPlace Each; Each.Name=UTF8_TO_TCHAR(Q.title); Each.X=At.X; Each.Y=At.Y; Each.Job=Lore.CircleJob[i]; Each.Sort=Sort::Star;
        M.Places.Add(Each);
    }
    M.Pick=-1; M.PickAge=9.; M.Open=0.; M.bDrag=false; M.bStick=true; M.Fan=-1; M.Spread=0.;
    if(Lore.bPin) { M.Pin=FVector2D(Lore.Pin.X,Lore.Pin.Y); }
    // It opens on him, with his surroundings, and zooms out a little so that the way there shows.
    M.Middle=M.Aim=FVector2D(P.x,P.y);
    M.Zoom=3.4; M.ZoomAim=2.1;
    if(Sounds.Has(ESound::bladzij)) Sounds.Play(ESound::bladzij,.55); else Sounds.Play(ESound::whoosh,.3,0.,1.3);
    Voice.Once(TEXT("kaart"),3.);
}

void AIslandPilot::PickPlace(int Index,bool bGlide)
{
    auto& M=Globe;
    if(M.Pick!=Index || Index==-2) { M.PickAge=0.; ButtonAge=0.; Sounds.Play(ESound::ding,.28,0.,1.25); }
    M.Pick=Index;
    if(bGlide && Index!=-1) M.Aim=Index==-2?M.Pin:FVector2D(M.Places[Index].X,M.Places[Index].Y);
}

void AIslandPilot::BrowseMap(double Dt,FVector2D Pan,double Zooming,bool bGo,bool bLead,bool bBack,bool bClick,bool bHeld,FVector2D Drag,FVector2D Step)
{
    auto& M=Globe;
    M.Open=FMath::Min(1.,M.Open+Dt*1.75); M.PickAge+=Dt;
    const bool Over=Target.Act!=EAct::None && Target.Act!=EAct::MapPick && Target.Act!=EAct::MapBunch;
    // The mouse: drag the paper about. A click that did not drag picks what lies there.
    if(bClick) { M.bDrag=!Over; M.Moved=0.; }
    if(M.bDrag && bHeld) {
        M.Moved+=Drag.Size();
        if(M.Moved>6.) { M.Aim-=Drag*M.Metres(); M.Middle=M.Aim; }
    }
    if(M.bDrag && !bHeld) {
        M.bDrag=false;
        if(M.Moved<=6.) {
            if(Target.Act==EAct::MapPick) PickPlace(Target.Value,false);
            else if(Target.Act==EAct::MapBunch && M.Places.IsValidIndex(Target.Value)) {
                // A bunch of places: closer, so that they come apart.
                M.Aim=FVector2D(M.Places[Target.Value].X,M.Places[Target.Value].Y); M.ZoomAim=FMath::Min(14.,M.ZoomAim*2.1); ButtonAge=0.;
                Sounds.Play(ESound::whoosh,.25,0.,1.5);
            }
            else {
                const FVector2D At=M.Under(Pointer,Desk);
                if(FMath::Abs(At.X-chart::MiddleX)<chart::Wide*.5-30. && FMath::Abs(At.Y-chart::MiddleY)<chart::High*.5-30.) { M.Pin=At; PickPlace(-2,false); }
            }
        }
    }
    if(Zooming!=0.) {
        // Towards the pointer, so that what he points at stays where it is.
        const double Was=M.ZoomAim;
        M.ZoomAim=FMath::Clamp(M.ZoomAim*FMath::Exp(Zooming),Farthest(Desk),14.);
        if(!bPad && PointerAge<2.) M.Aim+=(Pointer-Desk*.5)*11.6*(1./Was-1./M.ZoomAim);
    }
    if(!Pan.IsNearlyZero()) {
        M.Aim+=Pan*Dt*620.*M.Metres();
        // Whatever comes close to the middle is picked by itself.
        int Best=-1; double Near=46.;
        for(int i=0;i<M.Places.Num();i++) {
            if(M.Zoom<Closer(M.Places[i].Rank)) continue;
            const double D=FVector2D::Distance(M.On(M.Places[i].X,M.Places[i].Y,Desk),Desk*.5);
            if(D<Near) { Near=D; Best=i; }
        }
        if(Best!=M.Pick) PickPlace(Best,false);
    } else if(bPad && M.Pick>=0 && Dt>0.) {
        M.Aim+=(FVector2D(M.Places[M.Pick].X,M.Places[M.Pick].Y)-M.Aim)*(1.-FMath::Exp(-Dt*5.));
    }
    if(!Step.IsNearlyZero()) {
        // Hop to the nearest place on that side.
        const FVector2D From=M.Pick>=0?FVector2D(M.Places[M.Pick].X,M.Places[M.Pick].Y):M.Aim;
        int Best=-1; double Least=1.e18;
        for(int i=0;i<M.Places.Num();i++) {
            const FVector2D D(M.Places[i].X-From.X,M.Places[i].Y-From.Y);
            const double Ahead=D.X*Step.X+D.Y*Step.Y, Aside=FMath::Abs(D.X*Step.Y-D.Y*Step.X);
            if(i==M.Pick || Ahead<12. || Aside>Ahead*1.9 || FMath::Max(M.ZoomAim,1.9)<Closer(M.Places[i].Rank)) continue;
            const double Cost=Ahead+Aside*1.5;
            if(Cost<Least) { Least=Cost; Best=i; }
        }
        if(Best>=0) { PickPlace(Best,true); M.ZoomAim=FMath::Max(M.ZoomAim,1.9); }
    }
    // He can drag it as far as there is paper: when all of it is on the screen it lies in the middle.
    const FVector2D Free(FMath::Max(0.,chart::Wide*.5-Desk.X*.5*11.6/M.ZoomAim+260.),FMath::Max(0.,chart::High*.5-Desk.Y*.5*11.6/M.ZoomAim+260.));
    M.Aim.X=FMath::Clamp(M.Aim.X,chart::MiddleX-Free.X,chart::MiddleX+Free.X); M.Aim.Y=FMath::Clamp(M.Aim.Y,chart::MiddleY-Free.Y,chart::MiddleY+Free.Y);
    const double K=1.-FMath::Exp(-Dt*9.);
    M.Middle+=(M.Aim-M.Middle)*K; M.Zoom*=FMath::Pow(M.ZoomAim/M.Zoom,K);
    if(bBack) {
        bMap=false; ButtonAge=0.;
        Sounds.Play(ESound::whoosh,.25,0.,.9);
        return;
    }
    // Into the train, or beside the ship or the plane that the map goes along with.
    if(bGo && M.Pick==-1 && M.Guest>=0) M.Caught=M.Guest;
    if(M.Caught>=0) { const int Which=M.Caught; M.Caught=-1; CatchGuest(Which); return; }
    if((bGo || bLead) && M.Pick!=-1) {
        FPlace To;
        if(M.Pick==-2) { To.X=M.Pin.X; To.Y=M.Pin.Y; } else To=M.Places[M.Pick];
        bMap=false; ButtonAge=0.;
        if(bGo) JumpTo(To); else LeadTo(To);
    }
}

// The red pillar stands there now, and the arrows run to it.
void AIslandPilot::LeadTo(const FPlace& To)
{
    Lore.bPin=true; Lore.PinName=To.Name.ToUpper();
    Pose Road;
    const bool Street=Game.Driving() && Atlas->OnRoad(To.X,To.Y,160.,Road);
    Lore.Pin=Street?FVector(Road.x,Road.y,FMath::Max(0.,Road.z)):FVector(To.X,To.Y,FMath::Max(0.,Atlas::Footing(To.X,To.Y)));
    Sounds.Play(ESound::chime_win,.45);
    Voice.Say(TEXT("kaart_weg"),40.,3.);
}

void AIslandPilot::JumpTo(const FPlace& To)
{
    if(Contest.Active()) Contest.Quit(Game);
    Lore.bPin=false;
    if(To.Trip>=0) Game.Travel(To.Trip);
    else {
        double X=To.X, Y=To.Y, Yaw=Game.Player().yaw;
        double Below=-99.;
        if(To.Who!=Who::None) {
            // A few steps in front of his friend, face to face.
            const Friend& F=FriendOf(To.Who);
            X+=FMath::Cos(F.yaw)*(Game.Driving()?11.:5.5); Y+=FMath::Sin(F.yaw)*(Game.Driving()?11.:5.5); Yaw=F.yaw+PI;
        } else if(To.Job>=0 && !Game.Driving()) X-=7.;
        if(To.Seen>=0) for(const Spot& S:island::Atlas::Spots()) if(S.mark==To.Seen) Below=S.floor;      // a cave has its floor under the mountain; there he stands on his own feet
        if(To.Name==TEXT("Dino-eiland")) Yaw=PI*.5;                 // he looks at the gate
        else if(To.Yaw<8. && (Game.active==Foot || Below>-90.)) Yaw=To.Yaw;       // and here at what there is to see
        if(To.Who!=Who::None) Game.Teleport(X,Y,Yaw); else Atlas->Bring(Game,X,Y,Yaw,Below);
    }
    Arrive();
}

void AIslandPilot::Arrive()
{
    ViewYaw=Game.Player().yaw; ViewPitch=-.179;
    Globe.Veil.Fall(.45,.95);
    Sounds.Play(ESound::magic_sparkle,.6); Sounds.Play(ESound::whoosh,.5,0.,.8);
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    UpdateWorld(0.);
}

// ---------------------------------------------------------------- how it looks
namespace
{
// The route he is being led along, in points of the desk.
TArray<FVector2D> WayOn(const island::Guide& Scout,const Pose& Me,TFunctionRef<FVector2D(double,double)> On,double Least)
{
    TArray<FVector2D> Path;
    if(!Scout.on || !Scout.route.Valid()) return Path;
    Path.Add(On(Me.x,Me.y));
    const auto& Line=Scout.route.line;
    for(size_t i=FMath::Min(Scout.Index()+1,Line.size()-1);i<Line.size();i++) {
        const FVector2D P=On(Line[i].x,Line[i].y);
        if(i+1==Line.size() || FVector2D::Distance(P,Path.Last())>Least) Path.Add(P);
    }
    return Path;
}
FLinearColor Ring(Sort Place)
{
    switch(Place) {
    case Sort::Race: case Sort::Car: return Ink(0xff5031);
    case Sort::Plane: case Sort::Heli: case Sort::Rocket: return Ink(0x8e6ff0);
    case Sort::Boat: case Sort::Swim: return Ink(0x1fa6e8);
    case Sort::Nature: case Sort::Beach: return Ink(0x2fb457);
    case Sort::Rescue: return Ink(0xf04a5e);
    default: return Ink(0xf2a818);
    }
}
}

namespace
{
// The places he knew when he last closed the map. The first time the game asks, all of them.
using FMarks=std::array<uint64_t,3>;
FMarks Knew{}; bool bKnew=false;
void KnownNow(const FMarks& Seen) { Knew=Seen; bKnew=true; }
bool Has(const FMarks& All,int Mark) { return Mark>=0 && Mark<192 && (All[size_t(Mark/64)]>>(Mark%64)&1u); }
}
void MapKnows(const FMarks& Seen) { if(!bKnew) KnownNow(Seen); }

namespace
{
// The sea round the paper: the colour of its edge, wet and dark in the same way as the paper itself (Tools/Kaart.py), so that nobody sees where it ends.
FLinearColor Table(double Dark,double Wet)
{
    const double Paper[]={((chart::Offshore>>16)&255)/255.,((chart::Offshore>>8)&255)/255.,(chart::Offshore&255)/255.}, Dim[]={.22,.28,.53}, Grey=Paper[0]*.30+Paper[1]*.59+Paper[2]*.11;
    uint32 Rgb=0;
    for(int i=0;i<3;i++) { double G1=FMath::Lerp(Paper[i],(Grey+(Paper[i]-Grey)*.72)*.84,Wet); G1=FMath::Lerp(G1,G1*Dim[i],Dark); Rgb=Rgb<<8|uint32(FMath::Clamp(G1,0.,1.)*255.+.5); }
    return Ink(Rgb);
}
}

void FSketch::Chart()
{
    auto& M=Pawn->Globe;
    const auto& G=Pawn->Game;
    FChartRoom* Room=Pawn->MapRoom.Get();
    const FVector2D Desk(W,H);
    const double Px=1./M.Metres();          // steps of the desk per metre
    const auto On=[&](double X,double Y) { return M.On(X,Y,Desk); };
    AIslandPilot::FZeeView Zee(*Pawn);
    const Pose& Me=G.Player();
    const double Night=G.weather.Night();
    // ---- It unrolls from the middle, between two rolls of paper that end up at the sides of the screen.
    const double T0=FMath::Clamp(M.Open,0.,1.), Open=1.-FMath::Pow(1.-T0,3.), Roll1=30.*(1.-.55*Open), Half=60.+(W*.5-60.)*Open, L=X0-Half, Rr=X0+Half;
    const double Pop=FMath::Clamp((M.Open-.55)/.45,0.,1.);           // what lies on it comes up when most of it is open
    if(Open<.999) Rect(Ink(0x06122c,.62f*float(FMath::Min(1.,M.Open*4.))),0.,0.,W,H);
    Rect(Table(Night*.82,G.weather.wet),L,0.,Rr-L,H);
    if(Room && Room->Ready()) {
        // Always as it is outside, only never so dark that he cannot find his way.
        Room->Weather(Night*.82,G.weather.white,G.weather.wet);
        const auto Paper=[&](FChartPaper& One,const FBox2D& Area,FVector2D Uv0,FVector2D Uv1,double Alpha) {
            const FVector2D A=On(Area.Min.X,Area.Min.Y), B=On(Area.Max.X,Area.Max.Y);
            const double Left1=FMath::Max(A.X,L), Right1=FMath::Min(B.X,Rr); if(Left1>=Right1) return;
            const auto U=[&](double X) { return Uv0.X+(Uv1.X-Uv0.X)*(X-A.X)/(B.X-A.X); };
            TArray<FCanvasUVTri> Two; FCanvasUVTri T; T.V0_Color=T.V1_Color=T.V2_Color=FLinearColor(1.f,1.f,1.f,float(Alpha));
            T.V0_Pos=FVector2D(Left1,A.Y)*S; T.V1_Pos=FVector2D(Right1,A.Y)*S; T.V2_Pos=FVector2D(Right1,B.Y)*S; T.V0_UV=FVector2D(U(Left1),Uv0.Y); T.V1_UV=FVector2D(U(Right1),Uv0.Y); T.V2_UV=FVector2D(U(Right1),Uv1.Y); Two.Add(T);
            T.V1_Pos=T.V2_Pos; T.V1_UV=T.V2_UV; T.V2_Pos=FVector2D(Left1,B.Y)*S; T.V2_UV=FVector2D(U(Left1),Uv1.Y); Two.Add(T);
            Sheet2(One,Two);
        };
        const FVector2D Size(chart::Wide*.5,chart::High*.5), Mid(chart::MiddleX,chart::MiddleY);
        Paper(Room->Whole,FBox2D(Mid-Size,Mid+Size),FVector2D(0.,0.),FVector2D(1.,1.),1.);
        // And over it what is sharper, each piece as soon as it is painted.
        const FBox2D Part(M.Under(FVector2D(0.,0.),Desk),M.Under(Desk,Desk));
        for(FChartRoom::FTile* Each:Room->Look(Part,M.Metres()/S,Dt)) Paper(Each->Paper,Each->Area,FVector2D(0.,0.),FVector2D(1.,1.),FMath::Clamp(Each->Age*5.,0.,1.));
        Pawn->BlokShow->OpKaart(*this,On,L,Rr,Night*.82);           // the island of blocks, with what he built on it
    } else Label(TEXT("De kaart wordt getekend..."),X0,H*.5,28.,White);
    // Old folds in the paper. They lie in the paper only: over the emblems they looked like a fault in the picture.
    TArray<FCanvasUVTri> List;
    const auto Strip=[&](double Ax,double Ay,double Bx,double By,FLinearColor A,FLinearColor B,bool Down) {       // from one colour to the other, to the right or down
        FCanvasUVTri T; T.V0_UV=T.V1_UV=T.V2_UV=FVector2D(.5,.5);
        const FVector2D P[]={{Ax,Ay},{Bx,Ay},{Bx,By},{Ax,By}}; const FLinearColor C[]={A,Down?A:B,B,Down?B:A};
        for(int k=0;k<2;k++) { T.V0_Pos=P[0]*S; T.V1_Pos=P[1+k]*S; T.V2_Pos=P[2+k]*S; T.V0_Color=C[0]; T.V1_Color=C[1+k]; T.V2_Color=C[2+k]; List.Add(T); }
    };
    {
        const FLinearColor None=Ink(0x4a3410,0.f), Fold=Ink(0x4a3410,.12f), Gleam=Ink(0xfff6dc,.11f), Lost=Ink(0xfff6dc,0.f);
        for(int k=1;k<4;k++) { const double X=W*k/4.; if(X>L && X<Rr) { Strip(FMath::Max(L,X-34.),0.,X,H,None,Fold,false); Strip(X,0.,FMath::Min(Rr,X+30.),H,Gleam,Lost,false); } }
        Strip(L,H*.5-30.,Rr,H*.5,None,Fold,true); Strip(L,H*.5,Rr,H*.5+26.,Gleam,Lost,true);
        Triangles(List,nullptr);
    }
    const auto Shown=[&](const FVector2D& At,double Room1) { return At.X>L-Room1 && At.X<Rr+Room1 && At.Y>-Room1 && At.Y<H+Room1 && (Open>.999 || (At.X>L+Room1*.4 && At.X<Rr-Room1*.4)); };
    // What swims, sails, drifts and falls over it (IslandMapLife.cpp).
    const FOver Over1{On,Shown,Open,Pop,Night,M.Zoom,Px};
    if(Room && Room->Settled()) { MapSea(Over1); MapLanes(Over1); MapSky(Over1); }
    // The zip lines of the giraffes over the two cities, red and blue beside each other, once he looks closer; and the giraffes that are no place to travel to.
    if(const double In=Open>.999?FMath::SmoothStep(2.6,3.8,M.Zoom):0.;In>.01) {
        for(const kabel::Line& Each:kabel::Lines()) {
            const FVector2D Red0=On(Each.path[0].front().x,Each.path[0].front().y), Blue0=On(Each.path[1].front().x,Each.path[1].front().y), Red1=On(Each.path[0].back().x,Each.path[0].back().y), Blue1=On(Each.path[1].back().x,Each.path[1].back().y);
            const FVector2D A=(Red0+Blue0)*.5, B=(Red1+Blue1)*.5, Along=(B-A).GetSafeNormal(), Aside(-Along.Y,Along.X);
            if((!Shown(A,40.) && !Shown(B,40.)) || Along.IsNearlyZero()) continue;
            const double Off=FMath::Max(2.6,FVector2D::Distance(Red0,Blue0)*.5)*(FVector2D::DotProduct(Blue0-Red0,Aside)<0.?-1.:1.);
            Stroke({A,B},FMath::Abs(Off)*2.+5.4,Ink(0x102246,float(.55*In)));
            Stroke({A-Aside*Off,B-Aside*Off},3.,Ink(0xff5031,float(In))); Stroke({A+Aside*Off,B+Aside*Off},3.,Ink(0x2f8bff,float(In)));
        }
        const auto Posts=kabel::Posts(); Dash::Part Neck=Dash::Kaart::Giraffe; Neck.X+=Dash::Other;
        for(int i=0;i<int(Posts.size());i++) if(i!=0 && i!=7 && i!=11) {
            const FVector2D At=On(Posts[i].x,Posts[i].y); if(Shown(At,30.)) Mark(Neck,At.X,At.Y-13.,40.,44.,2.5*FMath::Sin(Now*1.1+i*1.7),FLinearColor(1.f,1.f,1.f,float(In)));
        }
    }
    // The way he is being led.
    const auto Path=WayOn(Pawn->Scout,Me,On,3.);
    if(Open>.999) { Stroke(Path,13.,Ink(0x102246,.85f)); Stroke(Path,7.5,Lemon); }
    // Everything that drives, sails and flies, where it is now. From far away the trains are a picture, near by they are trains.
    Living([&](double X,double Y,FVector2D& At) { At=On(X,Y); return Shown(At,8.) && (Open>.999 || FMath::Abs(At.X-X0)<Half-20.); },FMath::Clamp(3.6+M.Zoom*1.1,4.5,11.),Night*.82);
    if(Open>.999) {
        for(const Station& Stop:Stations()) { const RailPoint Q=RailAt(Stop.at); const FVector2D At=On(Q.x,Q.y); Disc(At.X,At.Y,14.,Ink(0x343840)); Disc(At.X,At.Y,9.,White); }
        const double Far=FMath::Clamp((4.2-M.Zoom)/1.2,0.,1.);
        if(Far>.01) for(const Train& Each:G.rail.trains) { const RailPoint Q=RailAt(Each.s-6.); const FVector2D At=On(Q.x,Q.y); Mark(Dash::Play::Train,At.X,At.Y-12.,42.,38.,0.,FLinearColor(1.f,1.f,1.f,float(Far))); }
        // His own rides, wherever he left them.
        const double Coin1=FMath::Clamp(17.+M.Zoom*2.2,20.,34.);
        for(int i=1;i<VehicleCount;i++) if(G.present[i] && i!=G.active && M.Zoom>1.5) {
            const FVector2D At=On(G.fleet[i].x,G.fleet[i].y); if(!Shown(At,30.)) continue;
            Coin(At.X,At.Y,Coin1+4.,White); Disc(At.X,At.Y,Coin1,Mint); Mark(Family(G.KindOf(Vehicle(i))),At.X,At.Y-.5,Coin1*.92,Coin1*.86);
        }
    }
    MapGuests(Over1);
    // ---- The places. Those that would lie on top of one another go together under one of them, with their number on it;
    // closer by they come apart again, and when he points at a heap it opens like a fan. From near by a place is a photograph of itself.
    const double Near=FMath::SmoothStep(2.4,3.4,M.Zoom), Big=FMath::Lerp(FMath::Clamp(34.+M.Zoom*6.,42.,58.),FMath::Clamp(52.+M.Zoom*3.6,60.,96.),Near), Apart=M.Zoom>7.5?0.:Big*.98;
    TArray<int> Order,Head; TArray<int> Crowd; Head.Init(-1,M.Places.Num()); Crowd.Init(0,M.Places.Num());
    // What he found since the last time he looked at the map.
    static FMarks Fresh{}; static double FreshAge=9.; const FMarks Seen1=Pawn->Saga.Seen();
    if(M.Open<.6) { MapKnows(Seen1); for(size_t k=0;k<3;k++) Fresh[k]=Seen1[k]&~Knew[k]; FreshAge=-.2; }
    const bool bPop=(Fresh[0] || Fresh[1] || Fresh[2]) && FreshAge<0. && FreshAge+Dt>=0.; FreshAge+=M.Open>=1.?Dt:0.; if(M.Open>=1.) KnownNow(Seen1);
    const auto FreshNow=[&](int Mark) { return Has(Fresh,Mark) && FreshAge<4.; };
    // What is too small for this distance is not there yet; only what he found just now shows itself from anywhere.
    TArray<double> There; There.Init(1.,M.Places.Num());
    for(int i=0;i<M.Places.Num();i++) if(M.Places[i].Rank>0) There[i]=glass::Slide(glass::Id(440,i),M.Zoom>Closer(M.Places[i].Rank) || i==M.Pick || (M.Open>=1. && FreshNow(M.Places[i].Seen))?1.:0.,8.);
    if(M.Places.IsValidIndex(M.Pick)) Order.Add(M.Pick);
    for(int Rank=0;Rank<3;Rank++) for(int i=0;i<M.Places.Num();i++) if(i!=M.Pick && M.Places[i].Job<0 && M.Places[i].Rank==Rank && There[i]>.5) Order.Add(i);
    for(int i=0;i<M.Places.Num();i++) if(i!=M.Pick && M.Places[i].Job>=0) Order.Add(i);
    TArray<int> Heads;
    for(int i:Order) {
        for(int Other:Heads) if(FMath::Square(M.Places[i].X-M.Places[Other].X)+FMath::Square(M.Places[i].Y-M.Places[Other].Y)<FMath::Square(Apart*M.Metres())) { Head[i]=Other; break; }
        if(Head[i]<0) { Head[i]=i; Heads.Add(i); }
        Crowd[Head[i]]++;
    }
    // The fan: a ring of places round the one on top, or two rings when there are many. It stays open as long as he is near it.
    TArray<FVector2D> Leaf; Leaf.Init(FVector2D::ZeroVector,M.Places.Num());
    double FanSize=0.; FVector2D FanAt=FVector2D::ZeroVector;
    if(Pointing && Pawn->Target.Act==EAct::MapBunch && M.Places.IsValidIndex(Pawn->Target.Value)) { if(M.Fan!=Pawn->Target.Value) { M.Spread=0.; Pawn->Sounds.Play(ESound::ding,.16,0.,1.6); } M.Fan=Pawn->Target.Value; }
    if(!M.Places.IsValidIndex(M.Fan) || Head[M.Fan]!=M.Fan || Crowd[M.Fan]<2 || !Pointing) M.Fan=-1;
    if(M.Fan>=0) {
        TArray<int> Others; for(int i=0;i<M.Places.Num();i++) if(Head[i]==M.Fan && i!=M.Fan) Others.Add(i);
        const int Count=Others.Num(), Inner=Count>9?FMath::Min(7,Count):Count; const double Step1=Big*1.12, R1=FMath::Max(Step1,Inner*Step1/(2.*PI)), R2=FMath::Max(R1+Step1,(Count-Inner)*Step1/(2.*PI));
        FanSize=(Count>Inner?R2:R1)+Big*.62; FanAt=On(M.Places[M.Fan].X,M.Places[M.Fan].Y);
        // Near the edge of the screen all of it moves inwards.
        const FVector2D Kept(FMath::Clamp(FanAt.X,FanSize+30.,W-FanSize-30.),FMath::Clamp(FanAt.Y,FanSize+30.,H-FanSize-30.));
        if(FVector2D::Distance(Pawn->Pointer,Kept)>FanSize+26. && FVector2D::Distance(Pawn->Pointer,FanAt)>Big) M.Fan=-1;
        else {
            M.Spread=FMath::Min(1.,M.Spread+Dt*5.); const double Out=glass::Spring(glass::Id(471),M.Spread>0.?1.:0.,220.,17.);
            // Everybody goes to the side where it really lies, as far as that goes.
            Others.Sort([&](int A,int B) { const auto Way=[&](int i) { return FMath::Atan2(M.Places[i].Y-M.Places[M.Fan].Y,M.Places[i].X-M.Places[M.Fan].X); }; return Way(A)<Way(B); });
            for(int k=0;k<Count;k++) { const bool In=k<Inner; const double A=-PI*.5+(In?k*2.*PI/Inner:(k-Inner+.5)*2.*PI/(Count-Inner)); Leaf[Others[k]]=Kept-FanAt+FVector2D(FMath::Cos(A),FMath::Sin(A))*(In?R1:R2)*Out; }
            Leaf[M.Fan]=(Kept-FanAt)*Out; FanAt=Kept; FanSize*=Out;
        }
    }
    // Close by nothing hides under anything else: what stands on the same spot steps aside.
    TArray<FVector2D> Aside; Aside.Init(FVector2D::ZeroVector,M.Places.Num());
    if(Apart<=0.) {
        const double Least=Big*.98;
        TArray<int> Here; for(int i=0;i<M.Places.Num();i++) if(const FVector2D At=On(M.Places[i].X,M.Places[i].Y); At.X>-200. && At.Y>-200. && At.X<W+200. && At.Y<H+200.) Here.Add(i);
        for(int Round=0;Round<8;Round++) for(int a=0;a<Here.Num();a++) for(int b=a+1;b<Here.Num();b++) {
            const int i=Here[a], k=Here[b];
            FVector2D D=FVector2D(M.Places[k].X-M.Places[i].X,M.Places[k].Y-M.Places[i].Y)*Px+Aside[k]-Aside[i];
            const double Long=D.Size();
            if(Long>=Least) continue;
            D=Long>1.?D/Long:FVector2D(FMath::Cos(k*2.4),FMath::Sin(k*2.4));
            Aside[i]-=D*(Least-Long)*.5; Aside[k]+=D*(Least-Long)*.5;
        }
    }
    // Something lies there that he has not found: from far away it only twinkles now and then, each in its own time.
    if(Open>.999) for(int i=0;i<M.Places.Num();i++) if(M.Places[i].Rank>0 && There[i]<.5 && !Pawn->Saga.Found(M.Places[i].Seen)) {
        const double T=FMath::Frac(Now*.21+i*.381966)*5.; if(T>1.) continue;
        const FVector2D At=On(M.Places[i].X,M.Places[i].Y); if(!Shown(At,20.)) continue;
        const double K=FMath::Sin(PI*T); Stamp(Dash::Glow,At.X,At.Y,52.*K,52.*K,Ink(0xffe27a,float(.8*K))); Stamp(Dash::Rays,At.X,At.Y,34.*K,34.*K,Ink(0xfffbe0,float(K)),T*70.);
    }
    struct FTag { int Which; double X,Y; bool Shown,Picked; };
    TArray<FTag> Tags; TArray<FBox2D> Names,Pins;
    // How many lie there: over all the emblems, or a neighbour hides half the number.
    struct FCount { double X,Y; int Many; }; TArray<FCount> Counts;
    for(int Pass=0;Pass<4;Pass++) {
        if(Pass==2) for(const FCount& One:Counts) { Coin(One.X,One.Y,26.,Coral); Label(FString::FromInt(One.Many),One.X-.5,One.Y-.5,16.,White,true); }
        if(Pass==2 && M.Fan>=0) {
            // The leaf they lie on.
            Stamp(Dash::Blur,FanAt.X,FanAt.Y+6.,FanSize*2.6,FanSize*2.6,Ink(0x030c24,.55f)); Disc(FanAt.X,FanAt.Y,FanSize*2.,Ink(0xfff3d2,.93f)); Stamp(Dash::Thin,FanAt.X,FanAt.Y,FanSize*2.,FanSize*2.,Ink(0xe0a63c));
        }
        for(int i=0;i<M.Places.Num();i++) {
        const auto& Each=M.Places[i];
        const bool Picked=M.Pick==i, InFan=M.Fan>=0 && Head[i]==M.Fan, Leads=Head[i]==i || InFan;
        if((Picked?3:InFan?2:Head[i]==i?1:0)!=Pass || There[i]<.03) continue;
        // On its way into the bunch, or out of it.
        const double Out=glass::Slide(glass::Id(400,i),Leads?1.:0.,9.);
        if(!Leads && Out<.03) continue;
        const FVector2D Own=On(Each.X,Each.Y)+FVector2D(glass::Slide(glass::Id(410,i),Aside[i].X,9.),glass::Slide(glass::Id(420,i),Aside[i].Y,9.)), Home=Head[i]<0?Own:On(M.Places[Head[i]].X,M.Places[Head[i]].Y);
        const FVector2D At=InFan?On(M.Places[M.Fan].X,M.Places[M.Fan].Y)+Leaf[i]:FMath::Lerp(Home,Own,Leads?1.:Out);
        if(At.X<-90. || At.Y<-90. || At.X>W+90. || At.Y>H+90.) continue;
        const bool Bunch=Leads && !InFan && Crowd[i]>1 && !Picked;
        const EAct Deed=Bunch?EAct::MapBunch:EAct::MapPick;
        const bool Below=M.Fan>=0 && !InFan && FVector2D::Distance(At,FanAt)<FanSize;       // it lies under the open fan
        const bool Over=Leads && !Below && Spot(Deed,i,At.X,At.Y,Big+10.,Big+10.);
        // While the paper unrolls they come up one after the other, from the middle outwards.
        const double Rise=M.Open>=1.?1.:FMath::Clamp(Pop*2.6-FMath::Abs(At.X-X0)/(W*.5)*1.4,0.,1.), Jump1=Rise<=0.?0.:Rise>=1.?1.:Rise*(1.+.9*(1.-Rise));
        if(Jump1<=.02) continue;
        const double Grow=(Picked?1.26+.2*FMath::Sin(PI*FMath::Clamp(M.PickAge/.28,0.,1.))+.02*Beat:1.)*Lift(EAct::MapPick,i,Over,.12)*Jump1;
        const double D=Big*(Each.Who!=Who::None?.94:Each.Job>=0?.8:Each.Rank==1?.86:Each.Rank==2?.76:1.)*Grow*(Leads?1.:Out)*(Each.Rank>0?There[i]:1.);
        if(Bunch) { Coin(At.X+9.,At.Y-5.,D*.94,Ink(0xc8dbff)); Coin(At.X+5.,At.Y-3.,D*.97,Ink(0xe4edff)); }
        if(Each.Who!=Who::None) {
            Face(Each.Who,At.X,At.Y,D,Picked || Over?Lemon:Ink(0xffc27a));
            // Whoever has something for him waves with an exclamation mark.
            const int Job=Pawn->Saga.OfferOf(Each.Who);
            if(Job>=0 && Job<StoryQuests && Pawn->Saga.Asks()) { const double Hop=FMath::Abs(FMath::Sin(Now*3.))*4.; Coin(At.X+D*.42,At.Y-D*.44-Hop,D*.52,Coral); Label(TEXT("!"),At.X+D*.41,At.Y-D*.45-Hop,D*.40,White,true); }
        } else if(Each.Job>=0) {
            Coin(At.X,At.Y,D+7.,White); Coin(At.X,At.Y,D,Picked || Over?Lemon:Ink(0x1fa6e8)); Mark(Dash::Play::Gift,At.X,At.Y-2.,D*.86,D*.86);
        } else {
            // Where he has been is in colour. The rest is still a shadow of itself, blue as the evening.
            const bool Found=Pawn->Saga.Found(Each.Seen), Shot=Photograph(Each.Trip,Each.Seen,Each.Name)>=0 && Near>.02;
            const double Known=glass::Slide(glass::Id(430,i),Found || Picked || Over?1.:0.,7.);
            const FLinearColor Tone=FMath::Lerp(FLinearColor(.17f,.25f,.55f),FLinearColor::White,float(Known));
            // Where he has been a light burns, at night a bright one. A place he found since he last looked here lights up before his eyes.
            const double New=Found && Has(Fresh,Each.Seen)?FMath::Clamp(FreshAge/2.6,0.,1.):1.;
            if(Found && Leads) Stamp(Dash::Glow,At.X,At.Y,D*2.1,D*2.1,Ink(0xffd765,float((.30+.45*Night)*Rise)));
            if(New<1.) { Stamp(Dash::Rays,At.X,At.Y,D*3.4*FMath::Sin(PI*New),D*3.4*FMath::Sin(PI*New),Ink(0xffe15a,.9f),Now*50.); if(bPop) { glass::Burst(At.X,At.Y,26,360.,1); Pawn->Sounds.Click(ESound::chime_star,.5); } }
            Coin(At.X,At.Y,D+8.,Picked || Over?Lemon:Found?White:Ink(0x9fb4dc)); Coin(At.X,At.Y,D,FMath::Lerp(Ink(0x7f9bd0),Ring(Each.Sort),float(Known)));
            const Dash::Part Sign=Emblem(Each.Name,Each.Sort);
            if(Shot) { Lens(Photograph(Each.Trip,Each.Seen,Each.Name),At.X,At.Y,D,Near); if(Known<.98) Disc(At.X,At.Y,D,Ink(0x2a4688,float(.62*(1.-Known)*Near))); Stamp(Dash::Halo,At.X,At.Y,D,D,White); }
            const double Size=D*FMath::Lerp(1.02,.62,Shot?Near:0.), Low=Shot?Near:0.;
            if(!Pawn->BlokShow->Embleem(*this,Each.Name,At.X+D*.36*Low,At.Y-1.+D*.33*Low,Size*.86,Tone)) Mark(Sign,At.X+D*.36*Low,At.Y-3.+D*.33*Low,Size,Size,Picked?3.*Beat:0.,Tone);
        }
        if(Bunch) Counts.Add({At.X+D*.44,At.Y-D*.42,Crowd[i]});
        if(!Leads) continue;
        const bool Named=Picked || (Over && !Bunch);
        if(Named || (M.Zoom>2.7 && !Bunch && !InFan)) Tags.Add({i,At.X,At.Y+D*.5+19.,Named,Picked});
        Pins.Add(FBox2D(FVector2D(At.X-D*.36,At.Y-D*.40),FVector2D(At.X+D*.36,At.Y+D*.36)));
        }
    }
    // The names over all of them, but only where they cover nothing; the one he points at always.
    if(Open>.999) for(int Pass=0;Pass<2;Pass++) for(const auto& Tag:Tags) {
        if(Tag.Shown!=(Pass==1)) continue;
        const double Tall=Tag.Picked?18.:15., Wide=Length(M.Places[Tag.Which].Name,Tall)+24.;
        const FBox2D Room1(FVector2D(Tag.X-Wide*.5,Tag.Y-14.),FVector2D(Tag.X+Wide*.5,Tag.Y+14.));
        const auto Hits=[&](const FBox2D& Other) { return Other.Intersect(Room1); };
        if(Pass==0 && (Names.ContainsByPredicate(Hits) || Pins.ContainsByPredicate(Hits))) continue;
        Names.Add(Room1);
        Card(Tag.X,Tag.Y,Wide,Tall+13.,Tag.Picked?Lemon:Glass,14.);
        Label(M.Places[Tag.Which].Name,Tag.X,Tag.Y-.5,Tall,Tag.Picked?Navy:White);
    }
    if(Pop>.5) {
        // The fire engine's call, or whoever else needs him.
        if(G.call.stage>0 && G.call.stage<4 && G.call.story>=0) {
            const FVector2D At=On(G.call.Target().x,G.call.Target().y); const double T=FMath::Frac(Now*1.1); const bool Fire=G.call.service==Service::Fire;
            Stamp(Dash::Ring,At.X,At.Y,44.+64.*T,44.+64.*T,Faded(FMath::Frac(Now*1.7)<.5?Coral:Ink(0x2f8bff),1.-T)); Mark(Fire?Dash::Play::Flame:Dash::Play::Siren,At.X,At.Y-6.,58.+Beat*2.,58.+Beat*2.);
        }
        // Where the story calls, and his own pin.
        FVector Goal; double Reach=0.;
        if(Pawn->LedTo(Goal,Reach) && !Pawn->Lore.bPin) {
            const FVector2D At=On(Goal.X,Goal.Y);
            const double T=FMath::Frac(Now*.9);
            Stamp(Dash::Ring,At.X,At.Y,50.+60.*T,50.+60.*T,Ink(0xffdf31,float(.9*(1.-T))));
            Mark(Dash::Play::Star,At.X,At.Y-40.+Beat*4.,62.,62.,Beat*8.);
        }
        if(M.Pick==-2 || Pawn->Lore.bPin) {
            const FVector2D At=On(M.Pin.X,M.Pin.Y);
            const double Fall=FMath::Max(0.,1.-M.PickAge*4.);
            Stamp(Dash::Blur,At.X,At.Y,30.,14.,Shade); Mark(Dash::Play::Pin,At.X,At.Y-38.-60.*Fall*Fall,76.,78.);
        }
    }
    // He himself: an arrow in a white ring that beats, and his dog beside him.
    {
        const FVector2D At=On(Me.x,Me.y);
        const double T=FMath::Frac(Now*.8);
        Stamp(Dash::Ring,At.X,At.Y,50.+44.*T,50.+44.*T,Ink(0x40f3e5,float(.8*(1.-T))));
        if(G.pet.Visible() && G.pet.met) {
            const Pose P=G.pet.World(G); FVector2D Pet=On(P.x,P.y); if(FVector2D::Distance(Pet,At)<44.) Pet=At+FVector2D(33.,21.);
            Coin(Pet.X,Pet.Y,34.,White); Disc(Pet.X,Pet.Y,30.,Ink(0xffd9a0)); Dog(G.pet.breed,Pet.X,Pet.Y,30.);
        }
        Coin(At.X,At.Y,52.,White); Coin(At.X,At.Y,44.,Blue);
        Stamp(Dash::Nav,At.X,At.Y,32.,32.,White,FMath::RadiansToDegrees(Me.yaw)+90.);
    }
#if __has_include("IslandSamen.h")
    if(Open>.999) SamenPins(On,46.,true);           // who plays along (IslandSamenScreen.cpp)
#endif
    if(Pad) {
        // A ring in the middle for the stick.
        Stamp(Dash::Ring,X0,H*.5,34.,34.,Navy); Stamp(Dash::Thin,X0,H*.5,32.,32.,Lemon);
    }
    // ---- The paper it is drawn on: old folds, a border with a measure along it, and the two rolls.
    {
        List.Reset();
        const FLinearColor Sand=Ink(0xf6e3b4), Deep=Ink(0xd8b06a), Clear=Ink(0x6b4a1c,0.f);
        constexpr double Edge=15.;
        for(int k:{0,1}) {
            const double Y0=k?H-Edge:0., Y1=k?H:Edge;
            Strip(L,Y0,Rr,Y1,k?Sand:Deep,k?Deep:Sand,true); Strip(L,k?H-Edge-9.:Edge,Rr,k?H-Edge:Edge+9.,k?Clear:Ink(0x3a2a0c,.34f),k?Ink(0x3a2a0c,.34f):Clear,true);
            // Light and dark pieces, as on every map that a captain made. They go along when he drags the paper.
            const double Piece1=62.; const double From=FMath::Fmod(-M.Middle.X*Px,Piece1*2.);
            for(double X=X0+From-FMath::CeilToDouble((X0+From-L)/(Piece1*2.))*Piece1*2.;X<Rr;X+=Piece1*2.) { const double A=FMath::Max(L,X), B=FMath::Min(Rr,X+Piece1); if(B>A) Strip(A,Y0+(k?3.:7.),B,Y0+(k?8.:12.),Ink(0x24407a),Ink(0x24407a),true); }
            for(double X=X0+From-FMath::CeilToDouble((X0+From-L)/(Piece1*2.))*Piece1*2.+Piece1;X<Rr;X+=Piece1*2.) { const double A=FMath::Max(L,X), B=FMath::Min(Rr,X+Piece1); if(B>A) Strip(A,Y0+(k?3.:7.),B,Y0+(k?8.:12.),White,White,true); }
        }
        // The rolls: round, light in the middle, and dark where they curl under.
        for(int Side:{-1,1}) {
            const double X=Side<0?L:Rr, Mid=X-Side*Roll1*.10, Tones[]={-.5,-.30,-.06,.20,.5};
            const uint32 Dyes[]={0x8a6428,0xe2bf7c,0xfff4d4,0xe9c98a,0x7c5820};
            Strip(Side<0?X+Roll1*.4:X-Roll1*.4-24.,0.,Side<0?X+Roll1*.4+24.:X-Roll1*.4,H,Side<0?Ink(0x2a1c06,.42f):Ink(0x2a1c06,0.f),Side<0?Ink(0x2a1c06,0.f):Ink(0x2a1c06,.42f),false);
            for(int k=0;k<4;k++) Strip(Mid+Tones[k]*Roll1,0.,Mid+Tones[k+1]*Roll1,H,Ink(Dyes[k]),Ink(Dyes[k+1]),false);
        }
        Triangles(List,nullptr);
    }
    if(M.Open<.5) return;
    const double In=FMath::Clamp((M.Open-.5)*2.,0.,1.);
    if(!(M.Pick!=-1 && W<1450.)) Art(Dash::Kaart::Rose,92.,H-92.+140.*FMath::Square(1.-In),124.,124.);
    // ---- The frame around it.
    Mark(Dash::Play::Chart,70.,58.,118.,100.,-6.+Beat*2.);
    if(W>1500.) Shout(TEXT("KAART"),140.,56.,40.,Lemon,220.,-1);
    int Seen=0; for(const auto& One:Atlas::Spots()) Seen+=Pawn->Saga.Found(One.mark);
    { const double X=W>1500.?404.:210.; Card(X,56.,140.,46.,Glass,23.); Mark(Dash::Play::Look,X-54.,50.,66.,64.,-4.); Label(FString::Printf(TEXT("%d/%d"),Seen,int(Atlas::Spots().size())),X+22.,56.,22.,White,true,80.); }
    Action(Pad?TEXT("B"):TEXT("Esc"),TEXT("Terug"),W-112.,54.,170.,White,EAct::Back);
    MapWindow(W>1500.?X0:X0+20.,58.);
    for(int D:{1,-1}) {
        // Closer and further away.
        const double Y=H*.5-D*40.;
        const bool Over=Spot(EAct::MapZoom,D,W-52.,Y,70.,74.);
        const double K=Lift(EAct::MapZoom,D,Over,.1);
        Coin(W-52.,Y,62.*K,Over?Lemon:White); if(D>0) Stamp(Dash::Plus,W-52.,Y,42.*K,42.*K,Navy); else Plate(W-52.,Y,30.*K,8.*K,Navy,4.);
    }
    if(!Pad) Mark(Dash::Play::MouseWheel,W-52.,H*.5+104.,44.,56.);
    if(M.Pick==-1 && M.Guest>=0) { MapInvite(); Finger(); return; }
    if(M.Pick==-1) {
        // It says so once and then sinks out of the way: islands lie under it. Whoever sits still for a while gets it again.
        const double Down=130.*glass::Slide(glass::Id(441,0),Pawn->ButtonAge>7. && Pawn->ButtonAge<30.?1.:0.,5.,0.);
        if(Down<126.) {
            Card(X0,H-48.+Down,Pad?400.:380.,60.,Glass,30.);
            if(Pad) Key(TEXT("LS"),X0-160.,H-49.+Down,38.); else Mark(Dash::Play::MouseLeft,X0-156.,H-54.+Down,50.,66.,4.*Beat);
            Label(Pad?TEXT("Kies een plek"):TEXT("Klik waar je heen wilt"),X0+24.,H-48.+Down,20.,White,false,290.);
        }
        Finger();
        return;
    }
    // The card of the place: its picture, how far it is, and the two things he can do.
    const bool Own=M.Pick==-2;
    const AIslandPilot::FPlace* Each=Own?nullptr:&M.Places[M.Pick];
    const double T=FMath::Clamp(M.PickAge*4.,0.,1.), Y=H-96.+120.*FMath::Pow(1.-T,3.);
    const int Snap=Each?Photograph(Each->Trip,Each->Seen,Each->Name):-1; const bool Shot=Snap>=0;
    const double Wide=880., Left=X0-Wide*.5;
    Card(X0,Y,Wide,142.,Ink(0x173780,.96f),38.);
    if(Shot) {
        Soft(Left+128.,Y-8.,238.,142.,24.); Plate(Left+128.,Y-8.,242.,146.,White,26.); Photo(Snap,Left+128.,Y-8.,230.,134.); Shine(Left+128.,Y-8.,230.,134.,10.);
        Mark(Emblem(Each->Name,Each->Sort),Left+236.,Y+42.,70.,66.,Beat*4.);
    } else if(Each && Each->Who!=Who::None) Face(Each->Who,Left+88.,Y-6.,144.,Ink(0xffc27a));
    else { Coin(Left+88.,Y-4.,136.,White); Coin(Left+88.,Y-4.,124.,Own?Coral:Ring(Each->Sort)); if(Own || !Pawn->BlokShow->Embleem(*this,Each->Name,Left+88.,Y-4.,100.,White)) Mark(Own?Dash::Play::Pin:Each->Job>=0?Dash::Play::Gift:Emblem(Each->Name,Each->Sort),Left+88.,Y-8.,120.,112.,Beat*4.); }
    const double X=Shot?Left+284.:Left+182., Last=X0+150.;
    const double Tx=Own?M.Pin.X:Each->X, Ty=Own?M.Pin.Y:Each->Y, Far=FMath::Sqrt(FMath::Square(Tx-Me.x)+FMath::Square(Ty-Me.y));
    Label(Own?FString(TEXT("HIERHEEN?")):Each->Name.ToUpper(),X,Y-28.,38.,Lemon,true,Last-X-10.,-1);
    const FString Under=Own?FString():Each->Who!=Who::None?FString(UTF8_TO_TCHAR(FriendOf(Each->Who).job)):Each->Job>=0?FString(TEXT("Klusje")):FString();
    const FString Range=Far<950.?FString::Printf(TEXT("%d meter"),FMath::RoundToInt(Far/10.)*10):FString::Printf(TEXT("%.1f km"),Far*.001);
    if(!Under.IsEmpty()) Label(Under,X,Y+8.,17.,White,false,Last-X-10.,-1);
    const double Low=Under.IsEmpty()?Y+20.:Y+38.;
    Stamp(Dash::Nav,X+12.,Low,28.,28.,Mint,FMath::RadiansToDegrees(FMath::Atan2(Ty-Me.y,Tx-Me.x))+90.); Label(Range,X+34.,Low,19.,White,false,200.,-1);
    const auto Do=[&](EAct Act,Dash::Part Picture,const TCHAR* Button,const TCHAR* Word,double By,FLinearColor Tone,double Turn) {
        const double Bx=X0+294.;
        const bool Over=Spot(Act,0,Bx,By,272.,62.);
        const double K=Lift(Act,0,Over,.05);
        Card(Bx,By,268.*K,57.*K,Over?Ink(0xffe763):Tone,28.); Key(Button,Bx-122.+KeyWide(Button,30.)*.5,By-1.,30.);
        const double From=Bx-122.+KeyWide(Button,30.), To=Bx+76.;
        Label(Word,(From+To)*.5+1.,By,17.,Navy,false,To-From-14.); Mark(Picture,Bx+110.,By-5.,66.,64.,Turn);
    };
    Do(EAct::MapGo,Dash::Play::Go,Pad?TEXT("A"):TEXT("Enter"),TEXT("Spring!"),Y-33.,Lemon,0.);
    Do(EAct::MapWalk,Dash::Play::Bend,Pad?TEXT("X"):TEXT("Spatie"),TEXT("Wijs de weg"),Y+33.,White,4.*Beat);
    Finger();
}
