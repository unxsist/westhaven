// The barges along the quays of both cities (IslandKade.h, models: Tools/gevel/schuiten.py). Their toys come with those of the hamlets.
// -KadeKaal leaves them away, to measure what they cost; where the models are not imported the railing stays shut and the quay is as it was.
static bool KadeOpen() { static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("KadeKaal")); return !bBare; }
bool FIslandBuilder::QuayGate(double X,double Y) { return KadeOpen() && Stock(TEXT("gevel/Schuit1")).Group && island::kade::Gate(X,Y); }
bool FIslandBuilder::QuayTaken(double X,double Y,double More) { return KadeOpen() && Stock(TEXT("gevel/Schuit1")).Group && island::kade::Moored(X,Y,More); }
void FIslandBuilder::Quays()
{
    if(!KadeOpen() || !Stock(TEXT("gevel/Schuit1")).Group) return;
    int Nth=0;
    for(const island::kade::Berth& B:island::kade::Berths()) Gevel(B.model,{B.x,B.y},B.yaw,B.z,Nth++%8);
}
