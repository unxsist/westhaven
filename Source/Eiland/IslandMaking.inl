// The toy box: rows for what he builds that stands fast (the loose things are ordinary toys, see UpdateToys), the
// see-through example, and the two places that show what he can do. Everything he could need is made here, at the
// start, so that nothing has to be made while he plays. The models come from Tools/build.
void FIslandBuilder::Toybox()
{
    auto& G=Pawn->Game;
    auto& M=Pawn->Making;
    using Sort=island::build::Part;
    struct FRow { Sort What; int Spare; };
    const FRow Rows[]={{Sort::Track,48},{Sort::Bend,24},{Sort::Loop,4},{Sort::Ramp,14},{Sort::High,6},{Sort::Boost,16},{Sort::Jump,8},{Sort::Arch,6},{Sort::Rockets,12},{Sort::Count,6}};
    for(const FRow& Each:Rows) {
        const int k=int(Each.What);
        M.Row[k]=KitRow(TEXT("Build"),Each.What==Sort::Count?TEXT("Foot"):UTF8_TO_TCHAR(island::build::Name(Each.What)),900.f);
        if(!M.Row[k]) continue;
        M.Row[k]->SetHasPerInstancePrevTransforms(true);
        const FTransform Away(FRotator::ZeroRotator,FVector(island::build::Stands[0].x,island::build::Stands[0].y,island::build::Stands[0].z)*100.,FVector(.0001));
        TArray<FTransform> All;
        All.Init(Away,Each.Spare);
        M.Row[k]->AddInstances(All,false,false,false);
        M.Shown[k]=All;
    }
    // Nothing wears it until the box opens for the first time: without the root it was cleaned up after a minute.
    if(auto* Clear=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Build/M_BuildGhost.M_BuildGhost"))) { M.Veil=UMaterialInstanceDynamic::Create(Clear,Pawn); M.Veil->AddToRoot(); }
    for(auto*& Each:M.Shade) {
        Each=Part<UStaticMeshComponent>();
        Each->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Each->SetCastShadow(false);
        Each->bDisallowNanite=true;                        // see-through glass
        Each->SetVisibility(false);
    }
    // Spare toys: enough for a long row of stones, a few towers and walls, and some of everything else.
    struct FToys { Toy Kind; int Spare; };
    const FToys Pool[]={{Toy::DominoRed,22},{Toy::DominoYellow,22},{Toy::DominoGreen,22},{Toy::DominoBlue,22},{Toy::DominoPink,22},{Toy::BrickRed,20},{Toy::BrickYellow,20},{Toy::BrickBlue,20},{Toy::BrickGreen,20},
        {Toy::Box,24},{Toy::Barrel,14},{Toy::Tyre,14},{Toy::Bale,10},{Toy::Ball,10},{Toy::Pin,30},{Toy::Plank,4}};
    for(const FToys& Each:Pool) G.toybox.Stock(G,int(Each.Kind),Each.Spare);
    G.loads.Stock(G);                       // and what comes off his rides: IslandWagens.cpp
    for(const island::build::Stand& S:island::build::Stands) {
        KitPiece(nullptr,TEXT("Build"),TEXT("Box"),FVector(S.x,S.y,S.z),FMath::RadiansToDegrees(S.yaw));
        Block Side{S.x,S.y,1.2,1.4,S.z+1.25};
        G.walls.push_back(Side);
        Mark(S.x,S.y,6.,6.,0.,3);
    }
    G.toybox.Examples(G);
}
