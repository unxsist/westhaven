// A gate that goes up, an arm that swings away, a ship that leaves: what is solid because it was drawn there while the world was made
// (IslandSolids.inl) is solid there no longer when the thing itself has gone. When it is back, so is its wall, unless he stands in it.
#include "IslandGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace island;

void AIslandPilot::SolidMoves()
{
    constexpr double Gone=1.e6,Far=25.;                     // so low nothing meets it; and centimetres
    const Pose& Him=Game.Player();
    const double Wide=Game.active==Foot?1.:Game.Ride().length*.5+1.;
    // Once, in the tests: that this runs, and what it watches. Without it "nothing moved" and "nothing was looked at" are the same silence.
    if(bTest && !Moving.Told.Contains(TEXT("-"))) { Moving.Told.Add(TEXT("-")); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_MOVES watches %d single things and %d in rows"),Moving.Alone.Num(),Moving.Rows.Num()); }
    for(int32 k=0,Many=FMath::Min(8,Moving.Alone.Num());k<Many;k++) {
        FMoving::FAlone& One=Moving.Alone[Moving.At=(Moving.At+1)%Moving.Alone.Num()];
        const UStaticMeshComponent* Body=One.Body.Get();
        if(!Body) continue;
        const FTransform Now=Body->GetComponentTransform();
        const bool bAway=FVector::DistSquared(Now.GetLocation(),One.Home.GetLocation())>Far*Far || Now.GetRotation().AngularDistance(One.Home.GetRotation())>.06;
        if(bAway==One.bOff) continue;
        if(bAway) {
            One.High.Reset();
            for(const int32 Id:One.Walls) { Block& B=Game.walls[size_t(Id)]; One.High.Add({B.top,B.low}); B.top=-Gone; B.low=-Gone-1.; }
        } else {
            bool bIn=false;
            for(int32 n=0;n<One.Walls.Num();n++) { const Block& B=Game.walls[size_t(One.Walls[n])]; bIn|=Him.z<One.High[n].X && Him.z+3.>One.High[n].Y && B.Away(Him.x,Him.y)<Wide; }
            if(bIn) continue;
            for(int32 n=0;n<One.Walls.Num();n++) { Block& B=Game.walls[size_t(One.Walls[n])]; B.top=One.High[n].X; B.low=One.High[n].Y; }
        }
        One.bOff=bAway;
        if(bTest) UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_MOVED %s: %d walls %s, home %.1f %.1f %.1f"),Body->GetStaticMesh()?*Body->GetStaticMesh()->GetName():TEXT("?"),One.Walls.Num(),bAway?TEXT("off"):TEXT("back"),One.Home.GetLocation().X*.01,One.Home.GetLocation().Y*.01,One.Home.GetLocation().Z*.01);
    }
    // In the tests: does something in a row leave its place while a wall stays behind? Its builder gives that row the label "Zacht".
    if(bTest) for(int32 k=0,Many=FMath::Min(500,Moving.Rows.Num());k<Many;k++) {
        const FMoving::FRow& One=Moving.Rows[Moving.RowAt=(Moving.RowAt+1)%Moving.Rows.Num()];
        const UInstancedStaticMeshComponent* Row=One.Row.Get(); FTransform Now;
        if(!Row || !Row->GetStaticMesh()) continue;
        const bool bThere=Row->GetInstanceTransform(One.Instance,Now,true);
        if(bThere && FVector::DistSquared(Now.GetLocation(),One.Home)<Far*Far) continue;
        const FString Name=Row->GetStaticMesh()->GetName();
        if(Moving.Told.Contains(Name)) continue;
        Moving.Told.Add(Name);
        UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_LEFT a wall where %s no. %d was: %.2f %.2f %.2f, now %s"),*Name,One.Instance,One.Home.X*.01,One.Home.Y*.01,One.Home.Z*.01,bThere?*(Now.GetLocation()*.01).ToCompactString():TEXT("taken out"));
    }
}
