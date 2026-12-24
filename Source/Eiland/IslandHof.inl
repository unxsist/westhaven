// The play gardens of both cities (IslandHof.h, models: Tools/gevel/speeltuin.py). Their toys come with those of the hamlets.
// -HofKaal leaves them away, to measure what they cost; where the models are not imported the lawns stay as they were.
static bool HofOpen() { static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("HofKaal")); return !bBare; }
bool FIslandBuilder::HofAt(double X,double Y,double More) { return HofOpen() && Stock(TEXT("gevel/HofDraak")).Group && island::hof::Taken(X,Y,More); }
void FIslandBuilder::Gardens()
{
    if(!HofOpen() || !Stock(TEXT("gevel/HofDraak")).Group) return;
    int Nth=0;
    for(const island::hof::Garden& G:island::hof::Gardens()) Gevel(G.model,{G.x,G.y},G.yaw,G.z,Nth++%8);
    // The path from the pavement to its steps, as in the hamlets.
    const auto Lay=[&](const TCHAR* Id,const FTransform& At,float Cull,bool bShadow) {
        const FStock& Item=Stock(Id); if(!Item.Group) return;
        if(!Item.Group->GetInstanceCount()) { Item.Group->SetCullDistances(int32(Cull*80.f),int32(Cull*100.f)); Item.Group->SetCastShadow(bShadow); Item.Group->bAffectDistanceFieldLighting=false; }
        Item.Group->AddInstance(At); };
    static const TCHAR* const Tiles[3]={TEXT("gevel/TegelA"),TEXT("gevel/TegelB"),TEXT("gevel/TegelC")}; Nth=0;
    for(const island::hof::Way& W:island::hof::Ways()) {
        for(const auto& Each:W.stones) {
            Mark(Each.x,Each.y,.7,.7,0.,3); if(bDry) continue;
            const FVector Up=FVector(Drawn(Each.x-.5,Each.y)-Drawn(Each.x+.5,Each.y),Drawn(Each.x,Each.y-.5)-Drawn(Each.x,Each.y+.5),1.).GetSafeNormal();
            Lay(Tiles[Nth++%3],FTransform(FQuat::FindBetweenNormals(FVector::UpVector,Up)*FQuat(FVector::UpVector,Each.yaw),FVector(Each.x,Each.y,Drawn(Each.x,Each.y)-.01)*100.,FVector(Each.size,Each.size,1.)),110.f,false);
        }
        for(const auto& Each:W.lamps) {
            Pawn->Game.walls.push_back({Each.x,Each.y,.12,.12,Each.z+1.}); if(bDry) continue;
            const double Z=Drawn(Each.x,Each.y); Lay(TEXT("gevel/Licht4"),FTransform(FRotator(0.,FMath::RadiansToDegrees(Each.yaw)-90.,0.),FVector(Each.x,Each.y,Z)*100.),220.f,true);
            Lantern({Each.x,Each.y,Z+2.15},{1.f,.84f,.44f},260.,-1.); Lantern({Each.x,Each.y,Z+.78},{1.f,.84f,.44f},0.,.4);      // the light above, the glow on the toadstool
        }
    }
}
// Who is there all day: a child that hops at the nest, a father with his camera. After everybody else, at the end of Company().
void FIslandBuilder::HofFolk()
{
    using IslandTown::EDo;
    if(!HofOpen() || !Stock(TEXT("gevel/HofDraak")).Group || !AIslandPilot::TownReady()) return;
    static const struct { const char* Name; EDo Does; } Ways[]={{"Hop",EDo::Hop},{"Photo",EDo::Photo},{"Point",EDo::Point},{"Wave",EDo::Wave},{"Cheer",EDo::Cheer},{"Clap",EDo::Clap},{"Dance",EDo::Dance}};
    // And in the hamlets of the islands (IslandHamlets.h): round the fire, at what sounds, before their doors.
    if(!FParse::Param(FCommandLine::Get(),TEXT("GehuchtKaal"))) {
        int At=0; for(const island::hamlet::Guest& V:island::hamlet::Guests()) {
            EDo Does=FCStringAnsi::Strcmp(V.does,"Talk")?FCStringAnsi::Strcmp(V.does,"Eat")?FCStringAnsi::Strcmp(V.does,"Hips")?EDo::Stand:EDo::Hips:EDo::Eat:EDo::Talk; for(const auto& Way:Ways) if(!FCStringAnsi::Strcmp(Way.Name,V.does)) Does=Way.Does;
            using IslandTown::EHold; const int Hold=V.holds==1?int(EHold::Cup):V.holds==2?int(EHold::Ice):V.holds==3?int(EHold::Camera):-1;
            const int Id=Pawn->AddFolk(V.child?EFigure::Kids:EFigure::Town,9103+(At++)*17,V.x,V.y,FMath::Max(V.z,Drawn(V.x,V.y))+.02,FMath::RadiansToDegrees(V.yaw),0.,true);
            // Where it is always winter nobody stands about in shorts, or with an ice cream.
            const bool bCold=Snowfield(V.x,V.y,V.z)>.3;
            if(bCold && Pawn->Folk[Id].Person>=0) {
                static const auto Warm=[](std::initializer_list<const TCHAR*> Names) { TArray<int> Out; for(const TCHAR* Name:Names) for(int k=0;k<int(UE_ARRAY_COUNT(IslandTown::People));k++) if(FString(IslandTown::People[k].Mesh).EndsWith(FString(TEXT("_town_"))+Name)) Out.Add(k); return Out; };
                static const TArray<int> Small=Warm({TEXT("emma"),TEXT("daan"),TEXT("zoey")}),Big=Warm({TEXT("sofie"),TEXT("karim"),TEXT("amira"),TEXT("piet"),TEXT("opa"),TEXT("jay"),TEXT("tom")});
                if(const auto& All=V.child?Small:Big;All.Num()) { Pawn->Folk[Id].Person=int16(All[At%All.Num()]); Pawn->Recast(Id); }
            }
            Pawn->Busy(Id,int(Does),bCold && Hold==int(EHold::Ice)?int(EHold::Cup):Hold); Pawn->Folk[Id].bDeck=true;
        }
    }
    int Nth=0;
    for(const island::hof::Visitor& V:island::hof::Visitors()) {
        EDo Does=EDo::Stand; for(const auto& Way:Ways) if(!FCStringAnsi::Strcmp(Way.Name,V.does)) Does=Way.Does;
        const int Id=Pawn->AddFolk(V.child?EFigure::Kids:EFigure::Town,7301+(Nth++)*13,V.x,V.y,V.z,FMath::RadiansToDegrees(V.yaw),0.,true);
        Pawn->Busy(Id,int(Does)); Pawn->Folk[Id].bDeck=true;
    }
}
