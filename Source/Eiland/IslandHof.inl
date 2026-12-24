// The play gardens of both cities (IslandHof.h, models: Tools/gevel/hof.py). Their toys come with those of the hamlets.
// -HofKaal leaves them away, to measure what they cost; where the models are not imported the lawns stay as they were.
static bool HofOpen() { static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("HofKaal")); return !bBare; }
bool FIslandBuilder::HofAt(double X,double Y,double More) { return HofOpen() && Stock(TEXT("gevel/HofDraak")).Group && island::hof::Taken(X,Y,More); }
void FIslandBuilder::Gardens()
{
    if(!HofOpen() || !Stock(TEXT("gevel/HofDraak")).Group) return;
    int Nth=0;
    for(const island::hof::Garden& G:island::hof::Gardens()) Gevel(G.model,{G.x,G.y},G.yaw,G.z,Nth++%8);
}
// Who is there all day: a child that hops at the nest, a father with his camera. After everybody else, at the end of Company().
void FIslandBuilder::HofFolk()
{
    using IslandTown::EDo;
    if(!HofOpen() || !Stock(TEXT("gevel/HofDraak")).Group || !AIslandPilot::TownReady()) return;
    static const struct { const char* Name; EDo Does; } Ways[]={{"Hop",EDo::Hop},{"Photo",EDo::Photo},{"Point",EDo::Point},{"Wave",EDo::Wave},{"Cheer",EDo::Cheer},{"Clap",EDo::Clap},{"Dance",EDo::Dance}};
    int Nth=0;
    for(const island::hof::Visitor& V:island::hof::Visitors()) {
        EDo Does=EDo::Stand; for(const auto& Way:Ways) if(!FCStringAnsi::Strcmp(Way.Name,V.does)) Does=Way.Does;
        const int Id=Pawn->AddFolk(V.child?EFigure::Kids:EFigure::Town,7301+(Nth++)*13,V.x,V.y,V.z,FMath::RadiansToDegrees(V.yaw),0.,true);
        Pawn->Busy(Id,int(Does)); Pawn->Folk[Id].bDeck=true;
    }
}
