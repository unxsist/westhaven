// The railway round the island and the launch centre with its trip to space, as the player sees them.
// The models come from Tools/rail and Tools/space (imported to /Game/Rail and /Game/Space). The line, the
// stations and the trains live in IslandRail.cpp, what stands beside it in IslandRailSide.cpp, the flight in IslandRocket.cpp;
// IslandRailShow.cpp moves the railway, IslandLive.cpp the launch centre.
#include "IslandAtlas.h"
#include "IslandRailBrug.h"
#include "IslandRailShow.h"
#include <vector>
namespace railplan
{
#include "IslandRailPlan.inl"
}

namespace
{
// A piece of the line laid from one point of it to the next: the model runs along +x with the rails
// at z 0, and is stretched a little so that the pieces close up in the curves.
FTransform AlongRails(const RailPoint& From,const RailPoint& To,double Length)
{
    const double Flat=FMath::Sqrt(FMath::Square(To.x-From.x)+FMath::Square(To.y-From.y));
    const double Full=FMath::Sqrt(Flat*Flat+FMath::Square(To.z-From.z));
    return FTransform(FRotator(FMath::RadiansToDegrees(FMath::Atan2(To.z-From.z,Flat)),FMath::RadiansToDegrees(FMath::Atan2(To.y-From.y,To.x-From.x)),0.),
                      FVector(From.x,From.y,From.z)*100.,FVector(Full/Length,1.,1.));
}
// A point beside the line: `Out` metres to the right of the way the trains run.
FVector2D RailSide(const RailPoint& At,double Out) { return FVector2D(At.x-FMath::Sin(At.yaw)*Out,At.y+FMath::Cos(At.yaw)*Out); }
}

UStaticMesh* FIslandBuilder::KitMesh(const TCHAR* Folder,const TCHAR* Name,bool Quiet)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/%s/SM_%s%s.SM_%s%s"),Folder,Folder,Name,Folder,Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Mesh) Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/%s/SM_%s.SM_%s"),Folder,Name,Name),nullptr,LOAD_NoWarn|LOAD_Quiet);      // his house names its models without the folder
    if(!Mesh && !Quiet) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH %s/%s"),Folder,Name);
    return Mesh;
}

UInstancedStaticMeshComponent* FIslandBuilder::KitRow(const TCHAR* Folder,const TCHAR* Name,float Cull)
{
    UStaticMesh* Mesh=KitMesh(Folder,Name);
    if(!Mesh) return nullptr;
    auto* Row=Part<UInstancedStaticMeshComponent>();
    Row->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Row->SetStaticMesh(Mesh);
    if(Cull>0.f) Row->SetCullDistances(int32(Cull*80.f),int32(Cull*100.f));
    Row->SetCustomPrimitiveDataFloat(7,1.f);                                   // snow lies on it (Tools/Sneeuw.py)
    return Row;
}

UStaticMeshComponent* FIslandBuilder::KitPiece(USceneComponent* Parent,const TCHAR* Folder,const TCHAR* Name,const FVector& At,double Heading,bool Quiet)
{
    UStaticMesh* Mesh=KitMesh(Folder,Name,Quiet);
    if(!Mesh) return nullptr;
    auto* One=Part<UStaticMeshComponent>(Parent);
    One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    One->SetStaticMesh(Mesh);
    One->SetRelativeLocationAndRotation(At*100.,FRotator(0.,Heading,0.));
    if(!Parent) One->SetCustomPrimitiveDataFloat(7,1.f);                       // what stands on its own is outside: snow lies on it
    return One;
}

// The hill over the first metres of a tunnel, which the one height of the land cannot be: a sheet of its own in the skin of the land, that goes
// under the land at its sides and behind; rocks and bushes grow on it like beside it. Hand: 1 the mouth where the line goes in, -1 where it comes out.
void FIslandBuilder::RailHill_(const RailSpan& Span,double Hand)
{
    if(Span.to-Span.from<44.) return;
    constexpr int Deep=25,Half=12,Row=Half*2+1;
    const auto Spot=[&](double In,double Off) { return RailSide(RailAt(Hand>0.?Span.from+In:Span.to-In),Off*Hand); };       // Off: to the right of who goes in
    const auto High=[&](double In,double Off) {
        const FVector2D Q=Spot(In,Off);
        if(In>17.9) return Terrain(Q.X,Q.Y)+.10-(In-18.)*.13;
        const double Lid=RailLid(Q.X,Q.Y,true); return Lid>-1.e8?Lid:Terrain(Q.X,Q.Y)-.5;
    };
    TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> UV,Country; TArray<FLinearColor> Colors;
    const auto Add=[&](const FVector& At,const FVector& Normal) {
        const double Shade=FMath::PerlinNoise2D(FVector2D(At.X,At.Y)*.012)*.52+FMath::PerlinNoise2D(FVector2D(At.X,At.Y)*.0035)*.81+.47;   // as GroundMesh() paints it
        P.Add(At*100.); N.Add(Normal); UV.Add({At.X*.01,At.Y*.01}); Country.Add({Snowfield(At.X,At.Y,At.Z),Desert(At.X,At.Y)});
        Colors.Emplace(float(FMath::Clamp((At.Z-136.)*.004+(1.-Normal.Z)*2.13+Shade*.11,0.,1.)),float(FMath::Clamp(.18+Shade*.79,.28,1.)),0.f,1.f);
    };
    // Its front edge comes down behind the wings of the portal.
    const FVector2D Way=(Spot(1.5,0.)-Spot(.5,0.)).GetSafeNormal();
    TArray<FVector> Grid; Grid.Reserve(Deep*Row);
    const auto InAt=[](int J) { return Rail::Brow+.01+J*(J<17?.99:1.05); };
    for(int j=0;j<Deep;j++) for(int i=0;i<Row;i++) { const FVector2D Q=Spot(InAt(j),i-Half); Grid.Add(FVector(Q.X,Q.Y,High(InAt(j),i-Half))); }
    const auto Triangle=[&](int32 A,int32 B,int32 C,int32 D) { I.Append({A,B,C,A,C,D}); };
    for(int i=0;i<Row;i++) { const FVector& G=Grid[i]; const FVector Out(-Way.X,-Way.Y,.15); 
        // Over the opening it ends above the vault: it went down to the rails there, and whoever drove out of a tunnel saw a black wall before the daylight.
        const double Foot=FMath::Abs(i-Half)<=5?RailAt(Hand>0.?Span.from+InAt(0):Span.to-InAt(0)).z+7.05:FMath::Min(G.Z,Terrain(G.X-Way.X,G.Y-Way.Y))-.8;
        Add({G.X,G.Y,FMath::Min(G.Z,Foot)},Out.GetSafeNormal()); }
    for(int i=0;i<Row;i++) Add(Grid[i],FVector(-Way.X,-Way.Y,.6).GetSafeNormal());
    for(int i=0;i+1<Row;i++) Triangle(i,i+1,Row+i+1,Row+i);
    const int32 Base=P.Num();
    for(int j=0;j<Deep;j++) for(int i=0;i<Row;i++) {
        const FVector Du=Grid[j*Row+FMath::Min(i+1,Row-1)]-Grid[j*Row+FMath::Max(i-1,0)],Dv=Grid[FMath::Min(j+1,Deep-1)*Row+i]-Grid[FMath::Max(j-1,0)*Row+i];
        FVector Normal=FVector::CrossProduct(Dv,Du).GetSafeNormal(); if(Normal.Z<0.) Normal=-Normal;
        Add(Grid[j*Row+i],Normal);
    }
    for(int j=0;j+1<Deep;j++) for(int i=0;i+1<Row;i++) Triangle(Base+j*Row+i,Base+j*Row+i+1,Base+(j+1)*Row+i+1,Base+(j+1)*Row+i);
    auto* Hill=Part<UProceduralMeshComponent>();
    Hill->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Hill->CreateMeshSection_LinearColor(0,P,I,N,UV,Country,TArray<FVector2D>(),TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false,false);
    Hill->SetMaterial(0,Pawn->Living(MaterialNamed(TEXT("Meadow"))));
    // What stands on it: stones where it is steep, bushes where it is not, nothing green in the sand or under the snow.
    FRandomStream Luck(int32(Span.from)*7+(Hand>0.?1:2));
    for(int k=0;k<46;k++) {
        const double In=Luck.FRandRange(2.2f,17.f),Off=Luck.FRandRange(-8.5f,8.5f); const FVector2D Q=Spot(In,Off);
        const double Z=RailLid(Q.X,Q.Y); if(Z<-1.e8) continue;
        const FVector Slope=FVector(High(In-.8,Off)-High(In+.8,Off),High(In,Off-.8)-High(In,Off+.8),1.6);       // along the rails, across, up
        const double Steep=FVector2D(Slope.X,Slope.Y).Size()/1.6; const bool bRed=Desert(Q.X,Q.Y)>.4,bWhite=Snowfield(Q.X,Q.Y,Z)>.45;
        const FVector2D Side2(-Way.Y*Hand,Way.X*Hand); const FVector2D Down=(Way*Slope.X+Side2*Slope.Y).GetSafeNormal();
        const float Pick=Luck.FRand();
        if(Steep>.85) {
            if(Pick>.42f) continue;
            const TCHAR* Kind=bRed?TEXT("stone_redcliff_a"):TEXT("stone_face_a"); const double Size=Luck.FRandRange(.45f,.85f)*(bRed?.6:1.);
            const FQuat Turn=FQuat(FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(Down.Y,Down.X))-90.+Luck.FRandRange(-16.f,16.f),0.))*FQuat(FVector(1.,0.,0.),-(PI*.5-FMath::Atan(Steep))*.84);
            if(auto* Group=Bed(Kind)) Group->AddInstance(FTransform(Turn,(FVector(Q.X,Q.Y,Z-1.7*Size)-FVector(Down.X,Down.Y,0.)*1.3*Size)*100.,FVector(Size)));
        } else if(Pick<.34f) {
            const TCHAR* Kinds[]={TEXT("stone_moss_a1"),TEXT("stone_moss_a2"),TEXT("stone_moss_a4"),TEXT("stone_moss_b1")};
            if(auto* Group=bRed?nullptr:Bed(Kinds[Luck.RandRange(0,3)])) Group->AddInstance(FTransform(FRotator(0.,Luck.FRandRange(0.f,360.f),0.),FVector(Q.X,Q.Y,Z-.25-Steep*.4)*100.,FVector(Luck.FRandRange(.7f,1.5f))));
        } else if(!bRed && !bWhite && Pick<.78f) {
            const TCHAR* Kind=Pick<.52f?TEXT("bush_a"):Pick<.68f?TEXT("bush_b"):TEXT("bush_c"); const FTransform Where(FRotator(0.,Luck.FRandRange(0.f,360.f),0.),FVector(Q.X,Q.Y,Z-.1-Steep*.25)*100.,FVector(Luck.FRandRange(.6f,1.2f)));
            for(const TCHAR* Half2:{TEXT("_wood"),TEXT("_foliage")}) if(auto* Group=Bed(FString(Kind)+Half2)) Group->AddInstance(Where);
        }
    }
}

// A station up in the air: the deck with its edge and legs, the stairs and the gate at their foot, the lift. He walks on it because of RailDecks().
void FIslandBuilder::RailDeck_(const RailDeck& D,const TCHAR* Name)
{
    const double Yaw=FMath::RadiansToDegrees(D.yaw);
    const auto Row=[&](const TCHAR* Part2,float Cull=0.f) { return KitRow(TEXT("Rail"),*FString::Printf(TEXT("Lucht%s%d"),Part2,D.manner),Cull); };
    // At u, v of the building, turned `Turn` further than the building itself.
    const auto At=[&](double U,double V,double Z,double Turn=0.,const FVector& Size=FVector::OneVector) { const Waypoint P=D.At(U,V); return FTransform(FRotator(0.,Yaw+Turn,0.),FVector(P.x,P.y,Z)*100.,Size); };
    const auto Lay=[&](UInstancedStaticMeshComponent* To,const FTransform& Where) { if(To) To->AddInstance(Where); };
    // ---- The deck and its edge; a post with a lamp at every corner and beside every opening.
    auto* Floors=Row(TEXT("Dek")); for(const auto& P:D.panels) Lay(Floors,At(P.u,P.v,D.top));
    auto* Rims=Row(TEXT("Rand")); auto* Corners=Row(TEXT("Paal"));
    const FLinearColor Warm(1.f,.8f,.55f);
    TArray<FVector2D> Posts;
    for(const auto& E:D.edges) {
        const double Long=std::hypot(E.u1-E.u0,E.v1-E.v0),Way=FMath::RadiansToDegrees(std::atan2(E.v1-E.v0,E.u1-E.u0)); const int N=FMath::Max(1,FMath::RoundToInt(Long/5.5));
        const FVector2D From(E.u0,E.v0),Along((E.u1-E.u0)/Long,(E.v1-E.v0)/Long);
        for(int i=0;i<N;i++) { const FVector2D Q=From+Along*(Long*i/N); Lay(Rims,At(Q.X,Q.Y,D.top,Way,FVector(Long/N/5.5,1.,1.))); }
        for(double T:{0.,Long}) {
            const FVector2D Q=From+Along*T+FVector2D(Along.Y,-Along.X)*.12;
            if(Q.Y<Rail::Edge+Rail::Width+.6 || Posts.ContainsByPredicate([&](const FVector2D& O) { return FVector2D::Distance(O,Q)<.5; })) continue;
            Posts.Add(Q); Lay(Corners,At(Q.X,Q.Y,D.top)); const Waypoint P=D.At(Q.X,Q.Y); Lantern(FVector(P.x,P.y,D.top+1.75),Warm,260.,.3);
        }
    }
    // ---- The legs: a foot, a trunk as long as it takes, a crown.
    auto *Feet=Row(TEXT("Voet")),*Trunks=Row(TEXT("Stam")),*Crowns=Row(TEXT("Kroon"));
    int Nth=0;
    for(const auto& L:D.legs) {
        Lay(Feet,At(L.u,L.v,L.foot)); Lay(Crowns,At(L.u,L.v,L.head)); Lay(Trunks,At(L.u,L.v,L.foot+1.45,0.,FVector(1.,1.,FMath::Max(.1,L.head-2.4-L.foot-1.45))));
        // Below it is a place to be as well: light under every other crown.
        if(Nth++%2==0) { const Waypoint P=D.At(L.u,L.v); Lantern(FVector(P.x,P.y,L.head-2.7),Warm,520.,.5); }
    }
    // The girder on the far side of the rails that carries the great hall there.
    if(D.hall) if(auto* Far=KitRow(TEXT("Rail"),TEXT("LuchtLigger"))) {
        for(int i=0;i<13;i++) Far->AddInstance(At(-38.+i*76./13.,-6.95,D.top,0.,FVector(76./13./6.,1.,1.)));
        for(double Hand:{-1.,1.}) for(int i=0;i<3;i++) Far->AddInstance(At((Hand>0.?D.half:-D.half-16.)+(i+1)*16./3.,9.35,D.top,180.,FVector(16./3./6.,1.,1.)));       // and under its posts beside the deck
    }
    // ---- The stairs, with their landings, the stone before the lowest step and the gate on it.
    auto *Steps=Row(TEXT("Trap")),*Rests=Row(TEXT("Bordes"));
    const double Down=FMath::RadiansToDegrees(std::atan2(D.dv,D.du));
    for(int i=0;i<int(D.flights.size());i++) {
        const auto& F=D.flights[size_t(i)];
        Lay(Steps,At(F.u,F.v,F.z,Down,FVector(1.,1.,F.fall/2.9)));
        if(i+1==int(D.flights.size())) break;
        const double U=F.u+D.du*RailDeck::Run,V=F.v+D.dv*RailDeck::Run,Z=F.z-F.fall;
        Lay(Rests,At(U,V,Z,Down));
        for(double E:{-1.,1.}) {                                  // two thin legs under every landing
            const double Lu=U+D.du*.9-D.dv*E*1.95,Lv=V+D.dv*.9+D.du*E*1.95; const Waypoint P=D.At(Lu,Lv); const double Low=FMath::Max(-28.,Terrain(P.x,P.y))-.6;
            Lay(Trunks,At(Lu,Lv,Low,0.,FVector(.42,.42,Z-.45-Low))); Pawn->Game.walls.push_back({P.x,P.y,.14,.14,Z-.4,Low});
        }
    }
    Lay(Row(TEXT("Stoep")),At(D.foot.x,D.foot.y,D.foot.z,Down));
    Lay(Row(TEXT("Poort")),At(D.foot.x+D.du*.4,D.foot.y+D.dv*.4,D.foot.z,Down));
    for(double E:{-1.,1.}) { const Waypoint P=D.At(D.foot.x+D.du*.4-D.dv*E*2.32,D.foot.y+D.dv*.4+D.du*E*2.32); Lantern(FVector(P.x,P.y,D.foot.z+3.75),Warm,420.,.35); }
    // ---- The lift: a tower of open frames, its roof, and the cabin that comes along with him.
    {
        const double Turn=FMath::RadiansToDegrees(std::atan2(D.fv,D.fu))-90.,High=D.top+3.1-D.lift.z; const int N=FMath::Max(2,FMath::RoundToInt(High/3.));
        auto* Shafts=Row(TEXT("Schacht")); for(int i=0;i<N;i++) Lay(Shafts,At(D.lift.x,D.lift.y,D.lift.z+High*i/N,Turn,FVector(1.,1.,High/N/3.)));
        Lay(Row(TEXT("Liftkop")),At(D.lift.x,D.lift.y,D.lift.z+High,Turn));
        const Waypoint P=D.At(D.lift.x,D.lift.y);
        Put(Box,0xd9d3c4,{P.x,P.y,D.lift.z-.75},{3.8,3.8,1.5},FRotator(0.,Yaw+Turn,0.));                 // what it stands on
        { const Waypoint Q=D.At(D.lift.x-D.fu*1.45,D.lift.y-D.fv*1.45); Put(Box,0xd9d3c4,{Q.x,Q.y,D.top-.07},{2.9,.34,.12},FRotator(0.,Yaw+Turn,0.)); }      // the sill above, between deck and cabin
        auto* Cage=KitPiece(nullptr,TEXT("Rail"),*FString::Printf(TEXT("LuchtKooi%d"),D.manner),FVector(P.x,P.y,D.lift.z+.04),Yaw+Turn);
        if(Cage) {
            Cage->SetMobility(EComponentMobility::Movable);
            auto& New=Pawn->Town.Cages.AddDefaulted_GetRef(); New.Body=Cage; New.Lift=FName(*FString::Printf(TEXT("luchtlift%d"),D.station)); New.At=FVector(P.x,P.y,D.lift.z+.04); New.Up=D.top+.02-D.lift.z-.04;
        }
        Lantern(FVector(P.x,P.y,D.lift.z+High-.6),Warm,360.,.3); { const Waypoint Q=D.At(D.lift.x+D.fu*2.3,D.lift.y+D.fv*2.3); Lantern(FVector(Q.x,Q.y,D.lift.z+3.1),Warm,360.,.3); }
    }
    // ---- The landing stage on the water, planks on piles.
    if(D.stage.u1>D.stage.u0) {
        const double Long=D.stage.u1-D.stage.u0; const int N=FMath::RoundToInt(Long/4.); auto* Planks=Row(TEXT("Steiger"));
        for(int i=0;i<N;i++) Lay(Planks,At(D.stage.u0+Long*i/N,D.stage.v,D.stage.z,0.,FVector(Long/N/4.,1.,1.)));
        const double From=D.stage.u0+RailDeck::Berth,Span2=D.stage.u1-From; const int M=FMath::Max(1,FMath::RoundToInt(Span2/5.5));
        for(int i=0;i<M;i++) Lay(Rims,At(From+Span2*i/M,D.stage.v+D.stage.half-.1,D.stage.z,0.,FVector(Span2/M/5.5,1.,1.)));
    }
    // ---- The name of the station in letters along the edge, to be read from the street: on the longest free stretch of it.
    double Middle=0.,Room=0.;
    for(const auto& E:D.edges) if(FMath::Abs(E.v0-D.out)<.1 && FMath::Abs(E.v1-D.out)<.1 && FMath::Abs(E.u1-E.u0)>Room) { Room=FMath::Abs(E.u1-E.u0); Middle=(E.u0+E.u1)*.5; }
    if(const double Size=FMath::Min(1.25,(Room-2.)/FMath::Max(1.,FCString::Strlen(Name)*.62));Size>.4) {
        const double Long=FCString::Strlen(Name)*Size*.62,Face=Yaw+90.; const Waypoint P=D.At(Middle,D.out+.16);
        const FVector Out=FRotator(0.,Face,0.).Vector(),C(P.x,P.y,D.top+1.2+Size*.72);
        Put(Box,D.manner==0?0x1f4a43:D.manner==1?0x1f5f9a:0xc8283c,C-Out*.10,{Long+1.2,.12,Size*1.3},FRotator(0.,Face+90.,0.)); Label(Name,C,Size,Face,0xfff6e0);
        for(double E:{-1.,1.}) { const Waypoint Q=D.At(Middle+E*Long*.42,D.out+.02); Put(Cylinder,0x39424c,{Q.x,Q.y,D.top+.65},{.1,.1,1.4}); }
        Lantern(C+Out*1.3+FVector(0.,0.,Size),Warm,260.,.3);
    }
}

void FIslandBuilder::Railroad()
{
    if(!Pawn->RailShow) Pawn->RailShow=MakeShared<FRailShow>();
    FRailShow& Show=*Pawn->RailShow;
    const double Round=RailLength();
    const island::Atlas Streets;
    const auto OverRoad=[&](double X,double Y,double Room=3.) {
        for(const island::Street& Way:Streets.Roads()) {
            const int N=int(Way.line.size());
            for(int k=0;k+(Way.closed?0:1)<N;k++) {
                const island::Waypoint& A=Way.line[size_t(k)];
                const island::Waypoint& B=Way.line[size_t((k+1)%N)];
                const FVector2D Near=FMath::ClosestPointOnSegment2D(FVector2D(X,Y),FVector2D(A.x,A.y),FVector2D(B.x,B.y));
                if(FVector2D::Distance(Near,FVector2D(X,Y))<Way.width*.5+Room) return true;
            }
        }
        return false;
    };
    const auto On=[&](double S) { const RailSpan* Span=RailSpanAt(S); return !Span?Footing::Land:Span->on; };
    // Something that stands beside the line, turned the way the trains run (or the other way).
    const auto Aside=[&](double S,double Out,double Up,double Turn=0.) { const RailPoint P=RailAt(S); const FVector2D Q=RailSide(P,Out); return FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw)+Turn,0.),FVector(Q.X,Q.Y,P.z+Up)*100.); };
    const auto Small=[](UInstancedStaticMeshComponent* Row,bool bShadow=false) { if(Row) { Row->SetAffectDynamicIndirectLighting(false); Row->SetCastShadow(bShadow); } return Row; };

    // ---- The track, four metres a piece, all the way round: wooden sleepers in their stones, with a joint and its fishplates every twelve
    // metres; concrete ones under the wire of the fast trains; and on the bridges sleepers on the deck.
    {
        UInstancedStaticMeshComponent* Kinds[4]={KitRow(TEXT("Rail"),TEXT("Track"),2200.f),KitRow(TEXT("Rail"),TEXT("TrackLas"),2200.f),KitRow(TEXT("Rail"),TEXT("TrackBeton"),2200.f),KitRow(TEXT("Rail"),TEXT("TrackDek"),2200.f)};
        const int Count=FMath::FloorToInt(Round/4.);
        for(int i=0;i<Count;i++) {
            const double S=(i+.5)*Round/Count;
            const int Kind=On(S)==Footing::Bridge?3:Wired(S)?2:i%3==0?1:0;
            if(Kinds[Kind]) Kinds[Kind]->AddInstance(AlongRails(RailAt(i*Round/Count),RailAt((i+1)*Round/Count),4.));
        }
        for(auto* Row:Kinds) Small(Row);
    }

    // ---- Bridges. Over land and shallow water arches of stone, twelve metres each, on piers down to the ground; over deep water and over a
    // road a deck of steel. Tunnels: a lining inside and a face of stone at both ends.
    auto* Decks=KitRow(TEXT("Rail"),TEXT("Deck"));
    auto* Arches=KitRow(TEXT("Rail"),TEXT("Boog"));
    auto* Piers=KitRow(TEXT("Rail"),TEXT("Pijler"));
    auto* Feet=KitRow(TEXT("Rail"),TEXT("Voet"));
    auto* Linings=KitRow(TEXT("Rail"),TEXT("Bore"),700.f);
    auto* Faces=KitRow(TEXT("Rail"),TEXT("Portal"));
    // ---- The bridges with a look of their own (IslandRailBrug.cpp says where every piece and leg comes, Tools/rail/brug.py made the models).
    TSet<int> Built; TMap<int,FVector2D> Bowed;                    // a bridge of stone with a bow in it: from where to where
    {
        static const TCHAR* Bows[2]={TEXT("BoogGeel"),TEXT("BoogRood")};
        UInstancedStaticMeshComponent* Bow[2][6]={}; UInstancedStaticMeshComponent* Frames[7]={};
        for(int k=0;k<2;k++) for(int n=0;n<6;n++) Bow[k][n]=KitRow(TEXT("Rail"),*FString::Printf(TEXT("%s%d"),Bows[k],n));
        for(int n=0;n<7;n++) Frames[n]=KitRow(TEXT("Rail"),*FString::Printf(TEXT("Schraag%d"),n),1600.f);
        auto* White=KitRow(TEXT("Rail"),TEXT("StadDek")); auto* Cups=KitRow(TEXT("Rail"),TEXT("StadKelk")); auto* Shafts=KitRow(TEXT("Rail"),TEXT("StadSchacht")); auto* Benches=KitRow(TEXT("Rail"),TEXT("StadVoet"),500.f); auto* Beams=KitRow(TEXT("Rail"),TEXT("StadJuk"));
        auto* Wide=KitRow(TEXT("Rail"),TEXT("HoogBoog")); auto* Tall=KitRow(TEXT("Rail"),TEXT("HoogPijler")); auto* Soles=KitRow(TEXT("Rail"),TEXT("HoogVoet"),1600.f);
        auto* Planks=KitRow(TEXT("Rail"),TEXT("Hout"),1600.f); auto* Barrels=KitRow(TEXT("Rail"),TEXT("HoutTon"),400.f);
        UInstancedStaticMeshComponent* Trusses[2]={KitRow(TEXT("Rail"),TEXT("HoutVak0")),KitRow(TEXT("Rail"),TEXT("HoutVak1"))};
        const auto Lay=[](UInstancedStaticMeshComponent* Row,const RailPoint& From,const RailPoint& To,double Length) { if(Row) Row->AddInstance(AlongRails(From,To,Length)); };
        const auto Set=[](UInstancedStaticMeshComponent* Row,const RailPoint& P,double Z,const FVector& Size=FVector::OneVector) { if(Row) Row->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw),0.),FVector(P.x,P.y,Z)*100.,Size)); };
        // A leg from its head down to the ground; a high one stands on a broader one, twenty metres down, and that on a broader one again.
        const auto Leg=[&](const FVector2D& At,double Yaw,double Head,double Foot,double Broad) {
            for(int k=0;Shafts && k<6;k++,Head-=20.) {
                const double Wide=Broad*(1.+.26*k), Down=FMath::Min(20.,Head-Foot+.5);
                if(k && Down<2.) break;
                Shafts->AddInstance(FTransform(FRotator(0.,Yaw,0.),FVector(At.X,At.Y,Head)*100.,FVector(Wide,Wide,FMath::Max(.5,Down<20.?Down:20.05))));
            }
        };
        for(const RailBridge& B:RailBridges(Streets.Roads())) {
            if(B.look!=RailBridge::Stone) Built.Add(B.span);
            else if(!B.pieces.empty()) Bowed.Add(B.span,FVector2D(B.pieces.front().from,B.pieces.back().to));
            for(const RailBridge::Piece& One:B.pieces) {
                const RailPoint From=RailAt(One.from), To=RailAt(One.to);
                switch(One.look) {
                case RailBridge::Tall: Lay(Wide,From,To,24.); break;
                case RailBridge::Timber: Lay(Planks,From,To,6.); break;
                case RailBridge::Yellow: case RailBridge::Red: { auto* Row=Bow[One.look==RailBridge::Red][One.part]; if(One.turned) Lay(Row,To,From,8.); else Lay(Row,From,To,8.); break; }
                default: Lay(White,From,To,8.); break;
                }
            }
            for(const RailBridge::Piece& One:B.truss) if(One.turned) Lay(Trusses[One.part],RailAt(One.to),RailAt(One.from),6.); else Lay(Trusses[One.part],RailAt(One.from),RailAt(One.to),6.);
            for(const RailBridge::Leg& One:B.legs) {
                const RailPoint P=RailAt(One.s); const double Head=P.z+One.top;
                if(One.look==RailBridge::White) {
                    // A frame over a road: a beam across, and a leg at either end of it.
                    if(One.right>0.) {
                        const double Way=P.yaw, Mid=(One.left+One.right)*.5;
                        const auto Side=[&](double Off) { return FVector(P.x-FMath::Sin(Way)*Off,P.y+FMath::Cos(Way)*Off,0.); };
                        const FRotator Turn(0.,FMath::RadiansToDegrees(Way),0.);
                        if(Beams) Beams->AddInstance(FTransform(Turn,(Side(Mid)+FVector(0.,0.,Head))*100.,FVector(1.,One.right-One.left+1.9,1.)));
                        for(int e=0;e<2;e++) Leg(FVector2D(Side(e?One.right:One.left)),Turn.Yaw,Head-1.5,e?One.foot2:One.foot,1.);
                        continue;
                    }
                    // The cup under the girder; where the ground comes close it stands in it up to its arms.
                    Set(Cups,P,Head);
                    if(Head-3.3-One.foot>-.6) Leg(FVector2D(P.x,P.y),FMath::RadiansToDegrees(P.yaw),Head-3.3,One.foot,1.);
                    if(One.extra) Set(Benches,P,Terrain(P.x,P.y));
                } else if(One.look==RailBridge::Tall) {
                    double Z=Head,Broad=1.,Deep=1.; int Level=0;
                    for(;Z>One.foot && Level<9;Level++,Z-=12.) { Set(Tall,P,Z,FVector(Broad,Deep,1.)); Broad*=1.075; Deep*=1.045; }
                    if(Level && One.foot>-8.) { const double In=(Head-One.foot)/12.; Set(Soles,P,One.foot+.35,FVector(FMath::Pow(1.075,In),FMath::Pow(1.045,In),1.)); }
                } else if(One.look==RailBridge::Timber) {
                    // Frames storey by storey; they lie along the line, so the crosses between them reach the next frame.
                    const RailPoint Next=RailAt(One.back?One.s-6.:One.s+6.); const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Next.y-P.y,Next.x-P.x));
                    for(int Level=0;Level<7 && Head-Level*5.>One.foot-.3;Level++) if(Frames[Level]) Frames[Level]->AddInstance(FTransform(FRotator(0.,Yaw,0.),FVector(P.x,P.y,Head-Level*5.)*100.));
                    if(One.extra && Barrels) Barrels->AddInstance(Aside(One.s+3.,0.,0.));
                } else if(One.extra) {
                    // A bow in a town: a slender leg with a broad beam on it, for both ribs.
                    if(Beams) Beams->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw),0.),FVector(P.x,P.y,Head)*100.,FVector(1.2,9.7,1.)));
                    Leg(FVector2D(P.x,P.y),FMath::RadiansToDegrees(P.yaw),Head-1.5,One.foot,1.25);
                } else {
                    // Under the bows heavy piers of stone in the water.
                    if(Piers) Piers->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw),0.),FVector(P.x,P.y,Head)*100.,FVector(1.15,1.32,FMath::Max(.5,Head-One.foot+.8))));
                    if(Feet) Feet->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw),0.),FVector(P.x,P.y,.9)*100.,FVector(1.3,1.36,1.6)));
                }
            }
        }
    }
    for(int Nth_=0;Nth_<int(RailSpans().size());Nth_++) {
        const RailSpan& Span=RailSpans()[size_t(Nth_)];
        if(Built.Contains(Nth_)) continue;
        if(Span.on==Footing::Bridge) {
            TArray<FVector2D> Parts;                                                     // the stretch before a bow and the one after it
            if(const FVector2D* Gap=Bowed.Find(Nth_)) { Parts.Add(FVector2D(Span.from,Gap->X)); Parts.Add(FVector2D(Gap->Y,Span.to)); } else Parts.Add(FVector2D(Span.from,Span.to));
            for(const FVector2D& Part:Parts) {
            const int Bays=FMath::Max(1,FMath::RoundToInt((Part.Y-Part.X)/12.));
            const double Bay=(Part.Y-Part.X)/Bays;
            // Which bays can be stone: solid ground or shallow water under both ends, and no road.
            TArray<uint8> Stone; Stone.Init(0,Bays);
            const auto Soil=[&](double S) { const RailPoint P=RailAt(S); return Terrain(P.x,P.y); };
            for(int i=0;i<Bays;i++) {
                bool Fine=true;
                for(double T=0.;T<=1.001 && Fine;T+=.25) { const RailPoint P=RailAt(Part.X+(i+T)*Bay); Fine=!OverRoad(P.x,P.y,4.5) && Terrain(P.x,P.y)>-5.5; }
                Stone[i]=Fine;
            }
            for(int i=0;i<Bays;) { int To=i; while(To<Bays && Stone[To]==Stone[i]) To++; if(Stone[i] && To-i<4) for(int k=i;k<To;k++) Stone[k]=0; i=To; }
            // The foot of a pier: down to the ground, whole metres of stone.
            const auto Leg=[&](double S,double Top) {
                const RailPoint P=RailAt(S); double Low=1.e9;
                const FVector2D Along(FMath::Cos(P.yaw),FMath::Sin(P.yaw));
                for(double U:{-1.3,1.3}) for(double V:{-3.4,3.4}) Low=FMath::Min(Low,Terrain(P.x+Along.X*U-Along.Y*V,P.y+Along.Y*U+Along.X*V));
                Low=FMath::Max(Low,-30.);
                const FRotator Turn(0.,FMath::RadiansToDegrees(P.yaw),0.);
                if(P.z+Top-Low>.4 && Piers) Piers->AddInstance(FTransform(Turn,FVector(P.x,P.y,P.z+Top)*100.,FVector(1.,1.,P.z+Top-Low+.8)));
                if(Feet && Low>-12.) Feet->AddInstance(FTransform(Turn,FVector(P.x,P.y,FMath::Min(P.z+Top,Low+.55))*100.));
            };
            for(int i=0;i<Bays;i++) if(Stone[i]) {
                if(Arches) Arches->AddInstance(AlongRails(RailAt(Part.X+i*Bay),RailAt(Part.X+(i+1)*Bay),12.));
                Leg(Part.X+i*Bay,-6.6);
                if(i+1==Bays || !Stone[i+1]) Leg(Part.X+(i+1)*Bay,-6.6);
            }
            // The steel between them, eight metres a piece, on legs that keep clear of the road.
            for(int i=0;i<Bays;) {
                int To=i; while(To<Bays && Stone[To]==Stone[i]) To++;
                if(!Stone[i]) {
                    const double A=Part.X+i*Bay, B=Part.X+To*Bay; const int Plates=FMath::Max(1,FMath::RoundToInt((B-A)/8.)); const double Each=(B-A)/Plates;
                    for(int k=0;k<Plates && Decks;k++) Decks->AddInstance(AlongRails(RailAt(A+k*Each),RailAt(A+(k+1)*Each),8.));
                    const int Legs=FMath::Max(1,FMath::RoundToInt((B-A)/24.));
                    for(int k=i?1:0;k<=Legs-(To<Bays?1:0);k++) {
                        const double S=A+k*(B-A)/Legs; const RailPoint P=RailAt(S);
                        const double Soil2=Soil(S);
                        if(P.z-3.2-Soil2<1.2 || k==0 || k==Legs || OverRoad(P.x,P.y,3.4)) continue;
                        Leg(S,-3.25);
                    }
                }
                i=To;
            }
            }
        } else if(Span.on==Footing::Tunnel) {
            const int Count=FMath::Max(1,FMath::RoundToInt((Span.to-Span.from)/8.));
            const double Each=(Span.to-Span.from)/Count;
            for(int i=0;i<Count;i++) {
                if(!Linings) break;
                // Every other piece is a little wider and reaches half a metre over its neighbours: in a curve daylight came through the joints.
                const double More=i%2?.5:0.;
                FTransform Piece=AlongRails(RailAt(Span.from+i*Each-More),RailAt(Span.from+(i+1)*Each+More),8.);
                if(i%2) Piece.SetScale3D(Piece.GetScale3D()*FVector(1.,1.012,1.008));
                Linings->AddInstance(Piece);
            }
            const RailPoint In=RailAt(Span.from), Out=RailAt(Span.to);
            for(double Hand:{1.,-1.}) {
                // At `Deep` metres behind a mouth, `Off` to the right of the rails and `Up` above them.
                const auto At=[&](double Deep,double Off,double Up) {
                    const RailPoint P=RailAt(Hand>0.?Span.from+Deep:Span.to-Deep); const FVector2D Q=RailSide(P,Off); return FVector(Q.X,Q.Y,P.z+Up);
                };
                // The first 18 m lie in open land (RailGround): a gallery of stone over the lining, and a slope up to the floor.
                for(int k=0;k<3;k++) {
                    const double From=1.+k*5.7, To=From+6.;
                    for(double E:{-1.,1.}) Beam(At(From,E*5.75,3.2),At(To,E*5.75,3.2),.9,0x9a968c,8.6);
                    Beam(At(From,0.,7.75),At(To,0.,7.75),12.4,0x9a968c,.7);
                }
                Beam(At(-3.4,0.,-1.2),At(.1,0.,-.56),9.3,0x8f897d,.5); Beam(At(0.,0.,-.56),At(5.,0.,-.56),9.3,0x8f897d,.5);
                // And over that gallery the hill itself again (RailLid), of the same stuff as the land, from the crown of the portal up to where it is whole.
                RailHill_(Span,Hand);
            }
            if(Faces) {
                Faces->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(In.yaw),0.),FVector(In.x,In.y,In.z)*100.));
                Faces->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(Out.yaw)+180.,0.),FVector(Out.x,Out.y,Out.z)*100.));
            }
        }
    }

    // ---- Nothing grows on the trackbed: no trees on it or under a bridge, no grass or flowers between the
    // rails (bit 1 keeps trees away, bit 2 the grass and flowers that come with him). Not over a tunnel.
    for(double S=0.;S<Round;S+=4.) {
        const RailSpan* Span=RailSpanAt(S);
        if(Span && Span->on==Footing::Tunnel && FMath::Min(S-Span->from,Span->to-S)>23.) continue;
        const RailPoint P=RailAt(S);
        Mark(P.x,P.y,2.6,5.2,FMath::RadiansToDegrees(P.yaw),Span && Span->on==Footing::Bridge?1:3);
    }

    // ---- The bed under the stones of the track, so that nowhere the grass comes up between the sleepers. A bridge has its own on the deck.
    // In a tunnel it fills the whole floor.
    {
        const int Count=FMath::FloorToInt(Round/4.);
        const auto KindAt=[&](int i) { const Footing Kind=On((i+.5)*Round/Count); return Kind==Footing::Land?0:Kind==Footing::Bridge?1:2; };
        for(int From=0;From<Count;) {
            const int Kind=KindAt(From); int To=From+1;
            while(To<Count && To-From<60 && KindAt(To)==Kind) To++;
            if(Kind!=1) {
                TArray<FRib> Bed;
                for(int i=From;i<=To;i++) { const RailPoint P=RailAt(i*Round/Count); Bed.Add({FVector(P.x,P.y,P.z),P.yaw,FLinearColor::White,(i-From)*4.}); }
                auto* Stones=Kind==2?Ribbon(Bed,{{-4.7,-.34},{4.7,-.34}},Finishes.FindRef(0x8f897d))
                                    :Ribbon(Bed,{{-3.6,-1.02},{-1.75,-.40},{1.75,-.40},{3.6,-1.02}},Finishes.FindRef(0x8f897d));
                Stones->SetCullDistance(140000.f);
            }
            From=To;
        }
    }

    // ---- Sidings: points, a track beside the line, wagons that wait and a buffer stop with a red lamp.
    {
        auto* Rails=Small(KitRow(TEXT("Rail"),TEXT("Track"),1200.f));
        auto* Tongues=Small(KitRow(TEXT("Rail"),TEXT("WisselTong"),260.f)); auto* Levers=Small(KitRow(TEXT("Rail"),TEXT("WisselBok"),500.f)); auto* Heads=Small(KitRow(TEXT("Rail"),TEXT("WisselLamp"),500.f));
        auto* Stops=KitRow(TEXT("Rail"),TEXT("Stootblok"),900.f);
        auto* Trucks=Small(KitRow(TEXT("Rail"),TEXT("GWiel"),500.f));
        static const TCHAR* Loads[]={TEXT("GContainer"),TEXT("GHout"),TEXT("GAuto"),TEXT("GTank"),TEXT("GZand"),TEXT("GKoe"),TEXT("GDino"),TEXT("GRaket"),TEXT("GRemwagen")};
        for(const RailSiding& Yard:RailSidings()) {
            const auto At=[&](double S,double Up) { const RailPoint P=RailAt(S); const double Out=Yard.side*SidingOut(Yard,S); const FVector2D Q=RailSide(P,Out); RailPoint R=P; R.x=Q.X; R.y=Q.Y; R.z=P.z+Up; return R; };
            TArray<FRib> Bed;
            for(double S=Yard.from+10.;S<Yard.to-.5;S+=4.) {
                const RailPoint A=At(S,-.015), B=At(FMath::Min(S+4.,Yard.to+1.),-.015);
                if(Rails) Rails->AddInstance(AlongRails(A,B,4.));
            }
            for(double S=Yard.from;S<=Yard.to+2.;S+=4.) { const RailPoint P=At(S,0.); Bed.Add({FVector(P.x,P.y,P.z),P.yaw,FLinearColor::White,S-Yard.from}); }
            Ribbon(Bed,{{-3.6,-1.0},{-1.75,-.42},{1.75,-.42},{3.6,-1.0}},Finishes.FindRef(0x8f897d))->SetCullDistance(120000.f);
            // The tongue lies along the outer rail; the lever and its lamp stand on the side of the siding.
            FTransform Tong=Aside(Yard.from,0.,0.); if(Yard.side<0) Tong.SetScale3D(FVector(1.,-1.,1.));
            if(Tongues) Tongues->AddInstance(Tong);
            if(Levers) Levers->AddInstance(Aside(Yard.from+.4,-Yard.side*2.35,-.36,Yard.side>0?180.:0.));
            if(Heads) Heads->AddInstance(Aside(Yard.from+.4,-Yard.side*2.35,.66));
            const RailPoint End=At(Yard.to,0.), Before=At(Yard.to-3.,0.);
            if(Stops) Stops->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(End.y-Before.y,End.x-Before.x)),0.),FVector(End.x,End.y,End.z)*100.));
            for(int n=0;n<Yard.count;n++) {
                const double S=SidingWagon(Yard,n);
                const RailPoint A=At(S+5.,0.), B=At(S-5.,0.), M=At(S,0.);
                const FTransform Where(FRotator(FMath::RadiansToDegrees(FMath::Atan2(A.z-B.z,10.)),FMath::RadiansToDegrees(FMath::Atan2(A.y-B.y,A.x-B.x)),0.),FVector((A.x+B.x)*.5,(A.y+B.y)*.5,M.z)*100.);
                if(auto* Wagon=KitPiece(nullptr,TEXT("Rail"),Loads[(Yard.first+n)%8],Where.GetLocation()*.01,0.)) { Wagon->SetRelativeRotation(Where.GetRotation()); Wagon->SetCustomPrimitiveDataFloat(2,7.5f); Wagon->SetCullDistance(120000.f); }
                for(double K:{-1.,1.}) for(double E:{-1.,1.}) if(Trucks) Trucks->AddInstance(FTransform(FVector(K*4.5+E*.95,0.,.46)*100.)*Where);
            }
        }
    }

    // ---- Signals, stones with a number and boards beside the line, and the wire of the fast trains with its masts.
    {
        auto* Posts=KitRow(TEXT("Rail"),TEXT("Seinpaal"),900.f); auto* Lights=KitRow(TEXT("Rail"),TEXT("Sein"),900.f);
        const auto& All=RailSignals();
        for(int k=0;k<int(All.size());k++) {
            const RailSignal& G=All[size_t(k)];
            FRailShow::FSignal One; One.Place=Aside(G.at,G.side*3.05,-.9);
            if(auto* Row=G.lamps?Lights:Posts) Row->AddInstance(One.Place);
            (G.lamps?One.Lamp:One.Arm)=0;
            Show.Signals.Add(One);
            const FVector At=One.Place.GetLocation()*.01; Pawn->Game.walls.push_back({At.X,At.Y,.16,.16,At.Z+3.});
        }
        auto* Miles=Small(KitRow(TEXT("Rail"),TEXT("Steen"),240.f)); auto* Whistlers=Small(KitRow(TEXT("Rail"),TEXT("Bordje"),420.f));
        for(double S=50.;S<Round;S+=200.) if(On(S)==Footing::Land && Miles && StationNear(RailAt(S).x,RailAt(S).y,RailAt(S).z+1.,8.)<0) Miles->AddInstance(Aside(S,-2.9,-.86));
        // A board before every crossing and every tunnel: there he whistles.
        const auto Board=[&](double S) { if(Whistlers && On(S)==Footing::Land) Whistlers->AddInstance(Aside(S,3.0,-.9)); };
        for(const LevelCrossing& C:Crossings()) Board(C.at-180.);
        for(const RailSpan& Span:RailSpans()) if(Span.on==Footing::Tunnel) Board(Span.from-90.);
        auto* Wires=Small(KitRow(TEXT("Rail"),TEXT("Draad"),700.f)); auto* Masts=KitRow(TEXT("Rail"),TEXT("Mast"),1100.f);
        // Every thirty metres; where a mast finds no room (a road, a tunnel) the wire goes on to the next.
        const int Count=FMath::RoundToInt(Round/30.);
        for(int i=0;i<Count;i++) {
            const double S=i*Round/Count, Next=(i+1)*Round/Count;
            if(!Wired(S) && !Wired(Next)) continue;
            if(Wired(S) && Wired(Next) && Wires) Wires->AddInstance(AlongRails(RailAt(S),RailAt(Next),30.));
            // On the side away from a platform; beside a siding with a longer arm over both tracks.
            double Hand=1.,Reach=1.; bool bFree=On(S)!=Footing::Tunnel;
            for(const Station& Stop:Stations()) if(FMath::Abs(FMath::Fmod(S-Stop.at+Round*1.5,Round)-Round*.5)<Rail::Halfway+24.) { Hand=-Stop.side; if(!FCStringAnsi::Strcmp(Stop.id,"oosterstad") && FMath::Abs(S-Stop.at)<37.) bFree=false; }      // in the glass hall it hangs from the roof
            for(const RailSiding& Yard:RailSidings()) if(S>Yard.from-6. && S<Yard.to+8. && Hand==Yard.side) Reach=(SidingOut(Yard,FMath::Clamp(S,Yard.from,Yard.to))+3.05)/3.05;
            const auto Post=[&](double Side) { const FVector2D Q=RailSide(RailAt(S),Side*3.05*Reach); return Q; };
            if(OverRoad(Post(Hand).X,Post(Hand).Y,.8)) { if(Reach==1. && !OverRoad(Post(-Hand).X,Post(-Hand).Y,.8)) Hand=-Hand; else bFree=false; }
            for(const auto& G:Show.Signals) if(FVector2D::Distance(FVector2D(G.Place.GetLocation())*.01,Post(Hand))<1.4) { if(Reach==1.) Hand=-Hand; break; }
            if(!bFree || !Masts) continue;
            FTransform M=Aside(S,0.,0.,Hand<0.?180.:0.); M.SetScale3D(FVector(1.,Reach,1.));
            Masts->AddInstance(M);
            const FVector2D Q=Post(Hand); if(On(S)==Footing::Land) Pawn->Game.walls.push_back({Q.X,Q.Y,.2,.2,RailAt(S).z+6.});
        }
    }

    // ---- The stations: every one its own building (Tools/rail/halte.py), the platform on the side where he gets out, and what stands on it.
    auto* Edges=KitRow(TEXT("Rail"),TEXT("Platform"),1200.f);
    auto* Ends=KitRow(TEXT("Rail"),TEXT("PerronEind"),700.f);
    auto* Posts2=KitRow(TEXT("Rail"),TEXT("Lamp"),900.f);
    UInstancedStaticMeshComponent* Things[6]={Small(KitRow(TEXT("Rail"),TEXT("Bank"),260.f)),Small(KitRow(TEXT("Rail"),TEXT("Klok"),420.f)),Small(KitRow(TEXT("Rail"),TEXT("Karretje"),200.f)),Small(KitRow(TEXT("Rail"),TEXT("Bak"),160.f)),Small(KitRow(TEXT("Rail"),TEXT("Automaat"),260.f)),KitRow(TEXT("Rail"),TEXT("Kiosk"),500.f)};
    auto* Levers=Small(KitRow(TEXT("Rail"),TEXT("Hefboom"),220.f));
    auto* Dials=Small(KitRow(TEXT("Rail"),TEXT("KlokGevel"),700.f));
    const FLinearColor Warm(1.f,.8f,.55f);
    RailDecks(Pawn->Game);                      // the stations up in the air: what he walks on there, their railings, stairs and lifts
    int Nth=0;
    // The bin with gold beside the track at Goudstad, and the post with the wheel on the platform (IslandRailGoud.cpp; the wheel, the spout and the gold move in IslandRailShow.cpp).
    {
        const double S=Railway::BinAt(); const RailPoint P=RailAt(S); const Pose Wheel=Railway::WheelAt();
        const bool bRight=FVector2D::DotProduct(FVector2D(Wheel.x-P.x,Wheel.y-P.y),FVector2D(-FMath::Sin(P.yaw),FMath::Cos(P.yaw)))>0.;
        if(auto* Bin=KitPiece(nullptr,TEXT("Rail"),TEXT("Goudlader"),FVector(P.x,P.y,P.z),FMath::RadiansToDegrees(P.yaw)+(bRight?0.:180.))) Bin->SetCullDistance(160000.f);
        if(auto* Post=KitPiece(nullptr,TEXT("Rail"),TEXT("GoudPost"),FVector(Wheel.x,Wheel.y,Wheel.z),FMath::RadiansToDegrees(Wheel.yaw))) Post->SetCullDistance(24000.f);
        const FVector2D Under=RailSide(P,bRight?-6.:6.); Mark(Under.X,Under.Y,4.4,4.2,FMath::RadiansToDegrees(P.yaw),3);
    }
    // The ground the forklift of Containerhaven drives on: paved from the platform on, with a kerb, yellow lines along its way and a box round either stack.
    {
        const Pose One=Heftruck::Stack(0), Two=Heftruck::Stack(1); double S=0.,Off=0.,Rails=0.; RailNear(One.x,One.y,40.,S,Off,Rails);
        const FVector2D Way(FMath::Cos(One.yaw),FMath::Sin(One.yaw)), Away=FVector2D(-Way.Y,Way.X)*(Off<0.?-1.:1.);          // away from the rails
        const double Level=(One.z+Two.z)*.5, Long=FVector2D::DotProduct(FVector2D(Two.x-One.x,Two.y-One.y),Way);
        const auto At=[&](double U,double V,double Up) { return FVector(One.x+Way.X*U+Away.X*V,One.y+Way.Y*U+Away.Y*V,Level+Up); };
        constexpr double Past=5.5, In=-6.2, Out=3.6;
        Beam(At(-Past,(In+Out)*.5,-.13),At(Long+Past,(In+Out)*.5,-.13),Out-In,0x93918a,.30);
        Beam(At(-Past-.24,Out+.12,-.09),At(Long+Past+.24,Out+.12,-.09),.24,0x86827a,.30);
        for(double U:{-Past-.12,Long+Past+.12}) Beam(At(U,In,-.09),At(U,Out,-.09),.24,0x86827a,.30);
        for(double V:{-1.9,1.9}) Beam(At(-1.,V,.025),At(Long+1.,V,.025),.12,0xf2b81e,.02);
        for(double U:{0.,Long}) for(double E:{-1.,1.}) { Beam(At(U+E,-1.06,.026),At(U+E,1.06,.026),.12,0xf2b81e,.02); Beam(At(U-1.06,E,.026),At(U+1.06,E,.026),.12,0xf2b81e,.02); }
        const FVector Mid=At(Long*.5,(In+Out)*.5,0.); Mark(Mid.X,Mid.Y,Long*.5+Past+.3,(Out-In)*.5+.3,FMath::RadiansToDegrees(One.yaw),3);
    }
    for(const Station& Stop:Stations()) {
        const int Place=Nth++, Which=HouseOf(Place);
        const auto& Plan=railplan::Gebouwen[Which];
        const int Count=FMath::RoundToInt(2.*Rail::Halfway/5.);
        // Up in the air the station has a deck of its own (IslandRailLucht.cpp), in one of three manners (Tools/rail/lucht.py).
        const RailDeck* Aloft=RailDeckAt(Place);
        const auto High=[&](const TCHAR* Part2) { return Aloft?KitRow(TEXT("Rail"),*FString::Printf(TEXT("Lucht%s%d"),Part2,Aloft->manner)):nullptr; };
        auto *HighEdge=High(TEXT("Perron")),*HighRail=High(TEXT("Hek")),*HighEnd=High(TEXT("Kop"));
        if(Aloft) RailDeck_(*Aloft,UTF8_TO_TCHAR(Stop.name));
        for(int i=0;i<Count && Edges;i++) {
            const double From=Stop.at-Rail::Halfway+i*5., To=From+5.;
            // The model lies right of the line; on the left it is laid the other way round.
            const FTransform Piece=Stop.side>0?AlongRails(RailAt(From),RailAt(To),5.):AlongRails(RailAt(To),RailAt(From),5.);
            if(!Aloft) { Edges->AddInstance(Piece); continue; }
            if(HighEdge) HighEdge->AddInstance(Piece);                                                    // up in the air: open below, with a railing where no deck joins it
            if(HighRail && FMath::Abs(From+2.5-Stop.at)>Aloft->half) HighRail->AddInstance(Piece);
        }
        // A slope and a little fence at both ends.
        if(Aloft) for(double E:{-1.,1.}) {
            FTransform End=Aside(Stop.at+E*Rail::Halfway,0.,0.,Stop.side>0?0.:180.);
            if(E*Stop.side>0.) End.SetScale3D(FVector(-1.,1.,1.));
            if(HighEnd) HighEnd->AddInstance(End);
        } else if(Ends) for(double E:{-1.,1.}) {
            FTransform End=Aside(Stop.at+E*Rail::Halfway,0.,0.,Stop.side>0?0.:180.);
            if(E*Stop.side>0.) End.SetScale3D(FVector(-1.,1.,1.));
            Ends->AddInstance(End);
        }
        const RailPoint Mid=RailAt(Stop.at);
        const double Facing=FMath::RadiansToDegrees(Mid.yaw)+(Stop.side>0?0.:180.);
        const double Back=Rail::Edge+Rail::Width+2.;
        const FVector2D Hall=RailSide(Mid,Stop.side*Back);
        const FTransform Site(FRotator(0.,Facing,0.),FVector(Hall.X,Hall.Y,Mid.z+Rail::Floor-.45)*100.);
        const auto InSite=[&](double X,double Y,double Z) { return Site.TransformPosition(FVector(X,Y,Z)*100.)*.01; };
        for(const TCHAR* Part2:{TEXT(""),TEXT("Glas")}) {
            const bool bGlass=*Part2!=0; if(bGlass && Which!=2 && Which!=8 && Which!=14) continue;
            if(auto* House=KitPiece(nullptr,TEXT("Rail"),*FString::Printf(TEXT("Halte%d%s"),Which,Part2),Site.GetLocation()*.01,Facing)) { House->SetCullDistance(bGlass?90000.f:0.f); if(bGlass) House->SetCastShadow(false); (bGlass?Show.HallGlass:Show.Halls).Add(House); }
        }
        // Text turns its face to its own +x: one board for the platform, one for the square.
        const FString Name=UTF8_TO_TCHAR(Stop.name);
        const double ToTrack=Facing-90.;
        const double Long=FMath::Max(4.2,FCString::Strlen(*Name)*.9*.62+1.);      // the board begins where the canopy ends
        const double Begin=FMath::Max(12.7,double(Plan.half)<16.?double(Plan.half)+.9:12.7);
        const FVector2D Board=RailSide(RailAt(Stop.at+Begin+Long*.5),Stop.side*(Rail::Edge+3.1));
        Label(*Name,FVector(Board.X,Board.Y,Mid.z+Rail::Floor+3.75),.9,ToTrack,0x14306b);
        Label(*Name,FVector(Board.X,Board.Y,Mid.z+Rail::Floor+3.75)+FRotator(0.,ToTrack,0.).Vector()*-.12,.9,ToTrack+180.,0x14306b);
        // The board itself: white with a blue edge, on two posts at the back of the platform. The letters hung loose in the air.
        {
            const FVector Out=FRotator(0.,ToTrack,0.).Vector(),Along(-Out.Y,Out.X,0.); const FVector C=FVector(Board.X,Board.Y,Mid.z+Rail::Floor+3.75)-Out*.06; const FRotator Turn(0.,ToTrack+90.,0.);
            Put(Box,0x2b5f8a,C,{Long+.22,.06,1.36},Turn); Put(Box,0xf6f7f4,C,{Long,.09,1.14},Turn);
            for(double S:{-1.,1.}) {
                const FVector Foot=FVector(C.X,C.Y,0.)+Along*(S*(Long*.5-.35));
                Put(Cylinder,0x2b5f8a,Foot+FVector(0.,0.,Mid.z+Rail::Floor+1.55),{.14,.14,3.1}); Wall(Foot.X,Foot.Y,.3,.3,Mid.z+Rail::Floor+4.4);
            }
        }
        // The name on the building, where its model has room for it.
        const FVector Plate=InSite(Plan.sign[0],Plan.sign[1],Plan.sign[2]);
        if(Stop.look==3) Pawn->HomeBoard=Label(TEXT("MIJN HUIS"),Plate,.8,ToTrack,0x24272a);      // by his house: his own name on the brass board over the door (IslandLive.cpp writes it)
        else Label(*Name,Plate,Plan.sign[3],ToTrack,Which==0 || Which==3 || Which==10 || Which==11?0x3a2412:0xf4f1e8);
        // Clear ground: the platform, the square with the building, and what lies between.
        for(double A=-Rail::Halfway;A<=Rail::Halfway;A+=4.) {
            const RailPoint P=RailAt(Stop.at+A);
            const FVector2D C=RailSide(P,Stop.side*(Rail::Edge+Rail::Width*.5));
            Mark(C.X,C.Y,2.6,Rail::Width*.5+1.,FMath::RadiansToDegrees(P.yaw),3);
        }
        const FVector2D Square=RailSide(Mid,Stop.side*(Back+9.));
        Mark(Square.X,Square.Y,22.,15.5,FMath::RadiansToDegrees(Mid.yaw),FCStringAnsi::Strcmp(Stop.id,"stadion")==0?8:3);      // before the stadium a lawn beside the path, no bare gravel
        // Lamps for the night: those of the building and its canopy, and posts along the rest of the platform. Each is a real light when he is near.
        const auto Glow=[&](double Along,double Out,double Up,double Power) {
            const RailPoint P=RailAt(Stop.at+Along);
            const FVector2D At=RailSide(P,Stop.side*Out);
            Lantern(FVector(At.X,At.Y,P.z+Up),Warm,Power,.32);
        };
        for(const auto& L:Plan.lamps) Lantern(InSite(L.x,L.y,L.r-.12),Warm,L.y<-2.f?240.:300.,.3);
        const double Free=FMath::Max(16.,double(Plan.half)+1.5);
        for(const double A:{-52.,-40.,-28.,-16.,16.,28.,40.,52.}) {
            if(Which==2 && FMath::Abs(A)<38.) { Glow(A,Rail::Edge+3.,Rail::Floor+6.4,420.); continue; }          // in the hall it comes from the roof
            const double B=FMath::Sign(A)*FMath::Max(FMath::Abs(A),FMath::Abs(A)<20.?Free:0.);
            const RailPoint P=RailAt(Stop.at+B);
            const FVector2D Foot=RailSide(P,Stop.side*(Rail::Edge+Rail::Width-.6));
            if(Posts2) Posts2->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw)+(Stop.side>0?0.:180.),0.),FVector(Foot.X,Foot.Y,P.z+Rail::Floor)*100.));
            Glow(B,Rail::Edge+Rail::Width-1.8,Rail::Floor+4.4,420.);
        }
        // What stands on the platform, at the back of it, so that he can always walk along the train.
        const auto Stand=[&](int Kind,double A,double Out,double Turn=0.,double Half=0.,double Tall=0.) {
            const FTransform Where=Aside(Stop.at+A,Stop.side*Out,Rail::Floor,(Stop.side>0?0.:180.)+Turn);
            if(Kind>=0 && Things[Kind]) Things[Kind]->AddInstance(Where);
            if(Half>0.) { const FVector At=Where.GetLocation()*.01; Pawn->Game.walls.push_back({At.X,At.Y,Half,Half,At.Z+Tall}); }
            return Where;
        };
        const bool bHall=Which==2;
        for(double A:{-50.,-34.5,22.,34.5,46.}) if(!bHall || FMath::Abs(A)>38.) Stand(0,A,7.55,0.,.45,.5);
        for(double A:{-22.5,24.8}) {
            const FTransform Post=Stand(1,A,6.6,0.,.14,4.);
            for(double Turn:{0.,180.}) { FRailShow::FClock C; C.Face=FTransform(FRotator(0.,Turn,0.),FVector(0.,0.,335.))*Post; Show.Clocks.Add(C); }
        }
        for(double A:{-30.2,31.4}) Stand(3,A,7.6,0.,.24,.86);
        Stand(4,-19.6,7.55,0.,.4,2.);
        if(Which==1 || Which==2 || Which==4 || Which==6 || Which==9 || Which==10) {
            const FTransform Shop=Stand(5,-46.2,6.5,0.,1.15,2.4);
            Show.BalloonAt.Add(FTransform(FVector(125.,-70.,95.))*Shop);
            Lantern(Shop.GetLocation()*.01+FVector(0.,0.,2.15),Warm,220.,.22);
        }
        // The trolley with its cases, and a pile beside it that waits for somebody in a hurry.
        Stand(2,26.45,7.3,8.,.5,.9);
        {
            static const double Pile[5][5]={{-.42,.05,0.,8.,0.},{.40,-.05,0.,-14.,2.},{-.05,.02,.19,92.,3.},{.02,0.,.38,3.,2.},{.0,.0,.57,30.,1.}};
            const FTransform Foot=Aside(Stop.at+19.6,Stop.side*6.9,Rail::Floor,Stop.side>0?0.:180.);
            for(const auto& B:Pile) { FRailShow::FCase C; C.Station=Place; C.Sort=int(B[4]); C.Lift=B[2]; C.Home=FTransform(FRotator(0.,B[3],0.),FVector(B[0],B[1],B[2])*100.)*Foot; Show.Cases.Add(C); }
        }
        // The lever, and the turntable beside it with the train that comes next (IslandRailShow.cpp).
        {
            const Pose Foot=Railway::LeverAt(Place); const FTransform Lever(FRotator(0.,FMath::RadiansToDegrees(Foot.yaw),0.),FVector(Foot.x,Foot.y,Foot.z)*100.);
            if(Levers) Levers->AddInstance(Lever);
            Show.LeverFoot.Add(FTransform(FVector(0.,0.,30.))*Lever);
            const FTransform Table=FTransform(FVector(122.,0.,0.))*Lever; const FVector At=Table.GetLocation()*.01;
            Put(Cylinder,0x1f4a43,At+FVector(0.,0.,.03),{.5,.5,.06}); Put(Cylinder,0x24272a,At+FVector(0.,0.,.52),{.12,.12,1.}); Put(Cylinder,0xc9a13b,At+FVector(0.,0.,1.05),{1.14,1.14,.05}); Put(Cylinder,0x1f4a43,At+FVector(0.,0.,1.01),{1.02,1.02,.06});
            Show.ModelFoot.Add(FTransform(FVector(0.,0.,107.5))*Table);
            Pawn->Game.walls.push_back({At.X,At.Y,.3,.3,At.Z+1.1}); Pawn->Game.walls.push_back({Foot.x,Foot.y,.22,.22,Foot.z+.6});
        }
        // The clocks of the building.
        for(const auto& K:Plan.clocks) {
            const FTransform Face=FTransform(FRotator(0.,K.yaw,0.),FVector(K.x,K.y,K.z)*100.,FVector(K.size))*Site;
            if(Dials) Dials->AddInstance(Face);
            FRailShow::FClock C; C.Sort=1; C.Face=Face; Show.Clocks.Add(C);
        }
        // The bell of the village hangs from the edge of the canopy.
        if(Which==3) Show.ChimeAt.Add(FTransform(FVector(260.,-270.,325.))*Site);
    }

    // ---- The level crossings: planks between the rails, and on each side of them, 4.5 m away, a post on the right-hand edge of
    // the road for the traffic coming up to it, with a barrier across its half of the road.
    auto* Planks=Small(KitRow(TEXT("Rail"),TEXT("Overweg"),500.f));
    auto* Posts=KitRow(TEXT("Rail"),TEXT("Post"),900.f);
    UStaticMesh* Arm=KitMesh(TEXT("Rail"),TEXT("Boom"));
    for(int Gate=0;Gate<int(Crossings().size());Gate++) {
        const LevelCrossing& C=Crossings()[size_t(Gate)];
        const RailPoint Mid=RailAt(C.at);
        Mark(Mid.x,Mid.y,9.,12.,FMath::RadiansToDegrees(Mid.yaw),3);
        const FVector2D RoadWay(FMath::Cos(C.yaw),FMath::Sin(C.yaw)), Along(FMath::Cos(Mid.yaw),FMath::Sin(Mid.yaw));
        const double Cross=FMath::Sin(C.yaw-Mid.yaw), Skew=FMath::Max(.3,FMath::Abs(Cross));
        // On the road itself they lie as high as the asphalt, with the rails in them; beside it as high as the rails.
        const int Wide=FMath::CeilToInt((C.half+.6)/Skew+1.2);
        const auto Raised=[&](int k) { double Up=0.; for(double T:{.1,.9}) for(double V:{-2.,0.,2.}) { const RailPoint P=RailAt(C.at+k+T); const FVector2D Q=RailSide(P,V); if(OnRoad(Q.X,Q.Y)) Up=FMath::Max(Up,Ways.Rise(Q.X,Q.Y,Terrain(Q.X,Q.Y))+Terrain(Q.X,Q.Y)-P.z+.025); } 
            // The small roads are laid after this: six to eight centimetres over the land.
            const RailPoint P=RailAt(C.at+k+.5); if(Up<=0. && FMath::Abs(FMath::Sin(C.yaw)*(P.x-Mid.x)-FMath::Cos(C.yaw)*(P.y-Mid.y))<C.half+.4) Up=FMath::Max(.02,Terrain(P.x,P.y)-P.z+.10);
            return FMath::Min(Up,.24); };
        for(int k=-22;k<22 && Planks;k++) {
            const double Up=Raised(k);
            if(Up<=0. && (k<-Wide || k>=Wide)) continue;
            FTransform Plank=AlongRails(RailAt(C.at+k),RailAt(C.at+k+1),1.); Plank.AddToTranslation(FVector(0.,0.,Up*100.));
            Planks->AddInstance(Plank);
        }
        for(const double Hand:{-1.,1.}) {
            const double T=Hand*4.5/(Cross<0.?-Skew:Skew);
            const FVector2D Way=-RoadWay*(T>0.?1.:-1.);                 // the traffic on this side drives this way
            const FVector2D Right(-Way.Y,Way.X);
            const double Toward=FVector2D::DotProduct(Along,Right)>0.?1.:-1.;
            FVector2D PostAt=FVector2D(Mid.x,Mid.y)+RoadWay*T+Along*Toward*(C.half+.8)/Skew;
            // Some of these roads are drawn wider: the post goes to the edge of what is there.
            for(int k=0;k<24 && OnRoad(PostAt.X+Along.X*Toward*.5,PostAt.Y+Along.Y*Toward*.5);k++) PostAt+=Along*Toward*.25;
            const double Base=Terrain(PostAt.X,PostAt.Y);
            const FRotator PostTurn(0.,FMath::RadiansToDegrees(FMath::Atan2(Way.X,-Way.Y)),0.);
            if(Posts) Posts->AddInstance(FTransform(PostTurn,FVector(PostAt.X,PostAt.Y,Base)*100.));
            // The two red lamps on the post (Tools/rail/build.py), for the flashing in IslandWeather.cpp.
            for(int L=0;L<2;L++) Pawn->RailLamps.Add({Gate,L,FVector(PostAt.X,PostAt.Y,Base)+PostTurn.RotateVector(FVector(-.34,L?.3:-.3,2.38)),PostTurn.Vector()*-1.});
            if(!Arm) continue;
            auto* Boom=Part<UStaticMeshComponent>();
            Boom->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Boom->SetStaticMesh(Arm);
            Boom->SetAffectDynamicIndirectLighting(false);
            const FVector2D Pivot=PostAt-Way*.35;
            const double Heading=FMath::RadiansToDegrees(FMath::Atan2(-Along.Y*Toward,-Along.X*Toward));
            Boom->SetRelativeLocationAndRotation(FVector(Pivot.X,Pivot.Y,Base+1.)*100.,FRotator(84.,Heading,0.));
            Pawn->RailBooms.Add({Boom,Gate,Heading});
        }
    }

    // ---- The eight trains: an engine and its carriages, each a body with its windows that IslandRailShow.cpp puts where the railway says.
    const Railway& Rails=Pawn->Game.rail;
    static const TCHAR* Load[]={TEXT("GContainer"),TEXT("GHout"),TEXT("GAuto"),TEXT("GTank"),TEXT("GZand"),TEXT("GKoe"),TEXT("GDino"),TEXT("GRaket"),TEXT("GRemwagen")};
    static const TCHAR* Short[]={TEXT("GRaket"),TEXT("GContainer"),TEXT("GTank"),TEXT("GHout"),TEXT("GZand"),TEXT("GKoe"),TEXT("GRemwagen")};       // the second goods train: another order; the sand wagon is the fifth in both (the gold falls into it), the cows the sixth
    static const TCHAR* Sunny[]={TEXT("ZonTuin"),TEXT("ZonIJs"),TEXT("ZonSpeel")};
    for(int t=0;t<int(Rails.trains.size());t++) {
        const Train& Ride=Rails.trains[size_t(t)];
        for(int k=0;k<=Ride.cars;k++) {
            auto* Body=Part<USceneComponent>();
            const TCHAR* Plain=Ride.look==Train::Express?(k?TEXT("SnelRijtuig"):TEXT("Snel")):Ride.look==Train::Steam?(k?TEXT("Rijtuig"):TEXT("Stoom")):Ride.look==Train::Panorama?(k?Sunny[(k-1)%3]:TEXT("Zon")):(k?(Ride.livery?Short[(k-1)%7]:Load[(k-1)%9]):TEXT("Diesel"));
            // The second of a kind wears other colours (Tools/rail/tweede.py); without that model it is painted like the first.
            FString Dressed=Plain; if(Ride.livery) { const FString Other=Dressed+TEXT("2"); if(FPackageName::DoesPackageExist(TEXT("/Game/Rail/SM_Rail")+Other)) Dressed=Other; }
            const bool bLast=k==Ride.cars; const TCHAR* Cargo=k?Plain:TEXT("");
            FRailShow::FShell Shell; Shell.Half=k?Ride.Car()*.5:Ride.Engine()*.5;
            if(auto* Hull=KitPiece(Body,TEXT("Rail"),*Dressed,FVector::ZeroVector,0.)) {
                Shell.Body=Hull;
                Hull->SetAffectDynamicIndirectLighting(false);
                Hull->SetCustomPrimitiveDataFloat(0,Ride.look==Train::Freight && k && !bLast?0.f:1.f); Hull->SetCustomPrimitiveDataFloat(2,float(Shell.Half));
            }
            const bool bGlass=Ride.look!=Train::Freight || k==0 || bLast;
            if(bGlass) if(auto* Glass=KitPiece(Body,TEXT("Rail"),*(FString(Plain)+TEXT("Glas")),FVector::ZeroVector,0.)) { Shell.Glass=Glass; Glass->SetCastShadow(false); Glass->SetAffectDynamicIndirectLighting(false); Glass->SetCullDistance(42000.f); Glass->SetCustomPrimitiveDataFloat(0,1.f); Glass->SetCustomPrimitiveDataFloat(2,float(Shell.Half)); }
            // Three cars from the garage ride along on the car wagon.
            if(FCString::Strcmp(Cargo,TEXT("GAuto"))==0) {
                static const struct { const char* Id; int Tint; double X,Z,Turn; } Load2[]={{"Mini",0xe2342c,-3.6,1.04,0.},{"Kever",0x2f8fe0,3.2,1.04,0.},{"Porsche911",0xf6b81e,-3.3,3.02,0.},{"Kart",0x33b04a,1.2,3.02,0.},{"Mini",0x7a4fd0,4.6,3.02,0.}};
                for(const auto& One:Load2) { auto* Spot=Part<USceneComponent>(Body); Spot->SetRelativeLocationAndRotation(FVector(One.X,0.,One.Z)*100.,FRotator(0.,One.Turn,0.)); Borrow(Spot,One.Id,One.Tint,26000.f); }
            }
            // Where the wreath and the lights of Christmas go (IslandKerst.inl): on the nose, and along the gutter.
            const FVector Nose=k?FVector::ZeroVector:Ride.look==Train::Steam?FVector(9.10,0.,2.62):Ride.look==Train::Express?FVector(10.95,0.,1.95):Ride.look==Train::Panorama?FVector(10.95,0.,1.75):FVector(10.05,0.,1.75);
            const FVector2D Gutter=Ride.look==Train::Steam?FVector2D(1.62,3.42):Ride.look==Train::Express?FVector2D(1.64,2.98):Ride.look==Train::Panorama?FVector2D(1.64,1.62):FVector2D(0.,0.);
            Pawn->RailCars.Add({Body,t,k,Nose,Gutter});
            Show.Shells.Add(Shell);
        }
    }
    Pawn->RaiseRail();
    Pawn->AnimateRailway(0.);
    UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL cars %d booms %d signals %d clocks %d sidings %d"),Pawn->RailCars.Num(),Pawn->RailBooms.Num(),Show.Signals.Num(),Show.Clocks.Num(),int(RailSidings().size()));
}

// The people of the railway come after everybody else: whoever has a number keeps it.
void FIslandBuilder::RailCrew() { Pawn->CrewRail(); Pawn->CrewRegie(); Pawn->CrewCalls(); }

// The space centre (SpaceCentre) is in IslandLanceer.inl.

// Stars that came after all the others: they are saved in the order they are made, so they go last.
void FIslandBuilder::LateStars()
{
    auto& G=Pawn->Game;
    for(const auto& Off:SpaceStars) G.AddPickup(Item::Star,Spaceport::StationX+Off[0],Spaceport::StationY+Off[1],Spaceport::StationZ+Off[2]);
    for(const RailStar& Each:RailStars()) G.AddPickup(Item::Star,Each.x,Each.y,Each.z);
    G.AddPickup(Item::Star,FallX-11.4,FallY-1.,Ground+1.1);     // in the cave behind the waterfall (Falls())
    // The places to find on the new land (IslandVondsten.inl): behind the lake in the cave, by the hot springs, beside the lookout, between
    // the ribs of the wreck, in the middle of the rope bridge, half way over the sandbar.
    FVector2D Rope(2070.,-2168.),Bar(-360.,3366.);
    for(const RoadSpan& S:RoadSpans()) if(S.look==3) { const Waypoint P=RoadAt(CountryRoads()[size_t(S.way)],(S.from+S.to)*.5); Rope={P.x,P.y}; }
    if(const auto& Line=shape::Bar();!Line.empty()) { const Waypoint& P=Line[Line.size()/2]; Bar={P.x,P.y}; }
    const auto Add=[&](const FVector2D& At) {
        double Vault=0.; const bool Inside=shape::Vault(At.X,At.Y,Vault);
        G.AddPickup(Item::Star,At.X,At.Y,(Inside?shape::Below(At.X,At.Y,5.,3.6):Surface(At.X,At.Y))+1.15);
    };
    for(const auto& At:{FVector2D(3079.,2376.),FVector2D(-196.,-2597.),FVector2D(741.,-3646.),FVector2D(1113.,-2050.),Rope,Bar}) Add(At);
    for(const Haven& Bay:Havens) Add({Bay.Along(-24.,0.),Bay.Across(-24.,0.)});           // one a little way in from every small harbour
    WerfStars();                                                // IslandLanceer.inl
    // Between the villages: over the long bridge of the sledge run, and inside the rock on the way of the mine train.
    for(const dorp::V& At:{Dorp::OnSledge(905.,0.,.9).at,dorp::Mijn().On(92.).at}) G.AddPickup(Item::Star,At.x,At.y,At.z+1.);
    TochtSterren();                                             // IslandTochtPlek.inl
}
