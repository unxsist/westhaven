// The lines from house to house over the narrow streets of the towns (IslandLines.h says where one can hang): the wash, pennants, cut paper, lampions, bulbs.
// Every kind is one batch; behind every wash hangs the bare rope that is left when somebody took the wash along. `-LijnKaal`: without them.
void FIslandBuilder::Lines()
{
    namespace li=island::lines;
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("LijnKaal"));
    if(bBare || bDry) return;
    const auto Clear=[&](double X,double Y,double Z) {
        double S,Side,RailZ; if(island::RailNear(X,Y,7.,S,Side,RailZ)) return false;
        for(int Town=0;Town<2;Town++) for(const auto& F:island::wijk::Of(Town).overs) if(FMath::Square(F.x-X)+FMath::Square(F.y-Y)<900.) return false;
        for(const FVector& T:LineTrees) if(FMath::Square(T.X-X)+FMath::Square(T.Y-Y)<FMath::Square(1.2+T.Z*.3)) return false;       // not through the crown of a tree
        return Pawn->Game.Roof(X,Y,Z-4.)>Z+1.; };
    auto& Life=Pawn->Lines; Life.Ropes.Set(li::Hang(LineFronts,Clear)); const int32 Many=int32(Life.Ropes.lines.size()); Life.Drawn.SetNum(Many);
    static const TCHAR* const Names[li::Kinds]={TEXT("gevel/LijnWas1"),TEXT("gevel/LijnWas2"),TEXT("gevel/LijnWas3"),TEXT("gevel/LijnVlag1"),TEXT("gevel/LijnVlag2"),TEXT("gevel/LijnLamp1"),TEXT("gevel/LijnLamp2")};
    const auto Batch=[&](const TCHAR* Id) -> UInstancedStaticMeshComponent* {
        const FStock& Item=Stock(Id); if(!Item.Group) return nullptr;
        if(!Item.Group->GetInstanceCount()) {
            Item.Group->SetCullDistances(15000,19000); Item.Group->SetHasPerInstancePrevTransforms(true); Item.Group->bAffectDistanceFieldLighting=false;
            Item.Group->WorldPositionOffsetDisableDistance=7000; Item.Group->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Static;       // the wind in it costs nothing from afar, and its shadow stands still
            if(Item.Group->NumCustomDataFloats<1) Item.Group->SetNumCustomDataFloats(1);
        }
        return Item.Group; };
    int Count[li::Kinds]{};
    for(int32 K=0;K<Many;K++) {
        const li::Line& L=Life.Ropes.lines[size_t(K)]; auto& D=Life.Drawn[K]; Count[L.kind]++;
        D.Rest=FTransform(FRotator(0.,FMath::RadiansToDegrees(L.yaw),0.),FVector(L.x,L.y,L.z)*100.,FVector(L.span/(L.Wide()?16.:8.),1.,1.));
        D.Body=Batch(L.Wide()?*(FString(TEXT("gevel/LijnLang"))+(Names[L.kind]+10)):Names[L.kind]); if(D.Body) { D.Index=D.Body->AddInstance(D.Rest); D.Body->SetCustomDataValue(D.Index,0,0.f); }
        if(L.kind<=li::Wash3) { D.Rope=Batch(L.Wide()?TEXT("gevel/LijnLangKaal"):TEXT("gevel/LijnKaal")); if(D.Rope) { FTransform Away=D.Rest; Away.SetScale3D(FVector(.001)); D.RopeIndex=D.Rope->AddInstance(Away); } }
        // The lampions and bulbs give a little light on the street below.
        if(L.kind>=li::Lampions) Lantern({L.x,L.y,L.z-.4},L.kind==li::Lampions?FLinearColor(1.f,.62f,.34f):FLinearColor(1.f,.78f,.50f),190.,.4);
    }
    // What flies through the air when somebody took the wash along, and what stays hanging on his ride.
    static const TCHAR* const Loose_[3]={TEXT("gevel/LijnHemd"),TEXT("gevel/LijnSok"),TEXT("gevel/LijnDoek")};
    for(int K=0;K<12;K++) if(auto* C=Solo(nullptr,Loose_[K%3],{0.,0.,-90.},0.)) { C->SetVisibility(false); C->SetCullDistance(12000.f); C->SetCastShadow(false); Life.Bits.AddDefaulted_GetRef().Body=C; }
    Life.Pants=Solo(nullptr,TEXT("gevel/LijnBroek"),{0.,0.,-90.},0.); if(Life.Pants) { Life.Pants->SetVisibility(false); Life.Pants->SetCullDistance(12000.f); }
    UE_LOG(LogTemp,Display,TEXT("LIJNEN %d fronts, %d lines: wash %d, pennants %d, paper %d, lampions %d, bulbs %d"),int(LineFronts.size()),Many,Count[0]+Count[1]+Count[2],Count[3],Count[4],Count[5],Count[6]);
}
