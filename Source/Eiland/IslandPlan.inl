// The plan of the two cities: streets every 92 m round (-2070,-90) and (2210,-90), every third one wide, the boulevard
// a little wider still. The materials of the streets and pavements (Tools/StadArt.py) paint after the same plan.
namespace stad
{
constexpr int Slabs=0x7d0000, Squares=0x7d0010, Asphalt=0x7d0020, Mown=0x7d0030;   // the materials of pavement, squares and streets
// Sides of a block: 0 east, 1 south, 2 west, 3 north. K: from its middle to the kerb, F: to the fronts of the houses.
struct FKerbs { double K[4],F[4]; };
constexpr double Shop=4.7, Storey=3.3, Deep=8.6, Unit=7.8;
FKerbs KerbsOf(int I,int J)
{
    const auto Half=[](int Nth,bool bMain) { return bMain && !Nth?11.7:Nth%3?8.:11.5; };
    FKerbs Out{{46.-Half(I+1,false),46.-Half(J+1,true),46.-Half(I,false),46.-Half(J,true)},{}};
    for(int s=0;s<4;s++) Out.F[s]=Out.K[s]>36.?31.6:Out.K[s]-5.9;
    return Out;
}
FVector2D Way(int S) { static const FVector2D To[4]={{1.,0.},{0.,1.},{-1.,0.},{0.,-1.}}; return To[(S+8)%4]; }
// Where something of the game stands or happens: nothing new there.
bool Kept(double X,double Y,double R)
{
    for(const island::wijk::Stek& S:island::wijk::Steden) if(S.room>0. && FMath::Abs(X-S.x)<S.room+R && FMath::Abs(Y-S.y)<S.room+R) return true;
    for(const auto& A:island::wijk::Approaches) if(!A.mouth) {                            // where the road to the beach crosses the pavement
        const double DX=X-A.x,DY=Y-A.y,U=DX*FMath::Cos(A.yaw)+DY*FMath::Sin(A.yaw),V=FMath::Abs(DY*FMath::Cos(A.yaw)-DX*FMath::Sin(A.yaw));
        if(U>-4.-R && U<60.+R && V<A.half+1.+R) return true;
    }
    if(X>-1420.-R && X<-1290. && FMath::Abs(Y-62.)<52.+R) return true;                         // the stunt park begins beside the ring road
    for(int Town:{island::wijk::NewTown,island::wijk::OldTown}) {                                                        // where the races through the cities begin
        const auto& Start=island::wijk::RaceStart(Town); const double U=(X-Start.line.x)*FMath::Cos(Start.yaw)+(Y-Start.line.y)*FMath::Sin(Start.yaw),V=(Y-Start.line.y)*FMath::Cos(Start.yaw)-(X-Start.line.x)*FMath::Sin(Start.yaw);
        if(FMath::Abs(X-Start.ring.x)<4.6+R && FMath::Abs(Y-Start.ring.y)<4.6+R) return true;
        if(FMath::Abs(U)<1.6+R && FMath::Abs(V)<16.+R) return true;
    }
    return false;
}

// Where things are in a city park: the football field and the terrace in opposite quarters, and where the old trees may stay.
constexpr double Quarter=21.5;
FVector2D ParkCorner(int N,bool bTerrace) { const double S=bTerrace?-1.:1.; return {(N/2%2?1.:-1.)*S*Quarter,(N%2?1.:-1.)*S*Quarter}; }
bool ParkTree(int N,double U,double V,bool bTower)
{
    if(FMath::Abs(U)<4. || FMath::Abs(V)<4. || FMath::Abs(U)>29. || FMath::Abs(V)>29. || FMath::Sqrt(U*U+V*V)<(bTower?26.5:18.5)) return false;
    if(!bTower) for(bool bTerrace:{false,true}) { const FVector2D Q=ParkCorner(N,bTerrace); if(FMath::Abs(U-Q.X)<11. && FMath::Abs(V-Q.Y)<11.) return false; }
    return true;
}
}

// The colours that stand for the materials of the great buildings (Tools/PlekArt.py).
namespace plekveld { constexpr int Pitch=0x7e0000,Square=0x7e0001; }
// The floors of the working places (Tools/WerfArt.py): aprons, the two runways, taxiways, the quay of the container port, the yards.
namespace werfgrond { enum : int { Plaat=0x7d0000,Baan0,Baan1,Taxi,Kade,Hof,Last }; constexpr bool Is(int C) { return C>=Plaat && C<Last; }
constexpr double RunwayA=-312.,RunwayB=888.; }          // from where to where the runway lies, in the coordinates of the old island (at::VX)

// Places in the towns, for whoever draws there.
namespace wijkplan
{
using namespace island::wijk;
double Deg(double A) { return FMath::RadiansToDegrees(A); }
FVector2D Dir(double A) { return {FMath::Cos(A),FMath::Sin(A)}; }
// A place beside a street: `Out` metres from its middle, to the right (Side 1) or the left (-1) of its direction.
struct FPlace { FVector2D At; double Z,Yaw,Slope; };
FPlace Beside(const island::wijk::Street& S,double Run,double Out)
{
    const Waypoint Q=S.At(Run); const double A=S.Yaw(Run);
    FPlace P; P.At={Q.x-Out*FMath::Sin(A),Q.y+Out*FMath::Cos(A)}; P.Yaw=A; P.Z=Ground+Level(P.At.X,P.At.Y);
    P.Slope=(S.At(FMath::Min(S.Length(),Run+2.)).z-S.At(FMath::Max(0.,Run-2.)).z)/4.;
    return P;
}
// Something that is made as if it looked east, and stands turned: U metres ahead, V to its right, Up above its foot.
struct FTurned
{
    FVector At; double Yaw;                       // radians
    FVector operator()(double U,double V,double Up=0.) const { const double C=FMath::Cos(Yaw),S=FMath::Sin(Yaw); return {At.X+U*C-V*S,At.Y+U*S+V*C,At.Z+Up}; }
    FRotator Turn(const FRotator& Own=FRotator::ZeroRotator) const { return Own.IsZero()?FRotator(0.,Deg(Yaw),0.):(FQuat(FRotator(0.,Deg(Yaw),0.))*Own.Quaternion()).Rotator(); }
};
FTurned Named(const Stek& S,double Up=0.) { return {FVector(S.x,S.y,S.z+Up),S.yaw}; }
// The square with that name, or none.
const Patch* Square(int Town,const char* Name) { for(const Patch& F:island::wijk::Of(Town).patches) if(!FCStringAnsi::Strcmp(F.name,Name)) return &F; return nullptr; }
// How far one can go from its heart in a direction before its edge comes.
double Reach(const Patch& F,double A)
{
    double R=2.; while(R<90. && island::wijk::Inside(F.edge,F.x+R*FMath::Cos(A),F.y+R*FMath::Sin(A))) R+=.5;
    return R-.5;
}
}
