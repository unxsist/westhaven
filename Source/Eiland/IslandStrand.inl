// The beach, from the kit of the towns (Tools/stad/strand.py): what stands there is called from IslandLands.inl.
// Everything has the size of the plain blocks that were there before, so whatever is solid stays where it was.
void FIslandBuilder::BeachHut(int Nth,double X,double Y)
{
    const double Z=Terrain(X,Y)+.10;
    Wall(X,Y,3.6,3.6,Z+3.);
    Stad(*FString::Printf(TEXT("Strandhuis%d"),Nth%8),X,Y,Z,180.);
    if(Nth%3==1) Lantern({X-2.3,Y,Z+2.7},FLinearColor(1.f,.80f,.55f),240.,.3);
}
// A parasol that gives way, and the bed under it.
void FIslandBuilder::BeachShade(int Nth,double X,double Y,double Z)
{
    Weak(Brittle::Parasol,[&]{ Stad(*FString::Printf(TEXT("Strandscherm%d"),Nth%6),X,Y,Z,Nth*37.); });
    Stad(*FString::Printf(TEXT("Strandbed%d"),(Nth*3)%4),X+1.2,Y+.4,Z+.01,150.+(Nth*53)%60);
}
// Round logs along the edge of a car park in the sand: its rim lay open, like a slab that somebody had dropped there.
void FIslandBuilder::ParkEdge(FVector At,FVector Size,FRotator Lie)
{
    const auto Corner=[&](double U,double V) { return At+Lie.RotateVector({U*(Size.X*.5+.12),V*(Size.Y*.5+.12),Size.Z*.5-.02}); };
    const auto Row=[&](FVector A,FVector B) {
        const FVector D=B-A; const int N=FMath::Max(1,FMath::RoundToInt(D.Size()/3.)); const FRotator Way=FRotationMatrix::MakeFromZ(D.GetSafeNormal()).Rotator();
        for(int i=0;i<N;i++) Put(Cylinder,i%2?0x9a7347:0x8a653c,A+D*((i+.5)/N),{.34,.34,D.Size()/N-.07},Way);
    };
    // Open where the street comes in, so that nobody drives over a log.
    Row(Corner(-1.,-1.),Corner(-1.,1.)); Row(Corner(-1.,1.),Corner(1.,1.)); Row(Corner(1.,1.),Corner(1.,-1.));
    Row(Corner(-1.,-1.),Corner(-.66,-1.)); Row(Corner(.17,-1.),Corner(1.,-1.));
}
// A post beside a jetty: by turns with a loose rope, a lantern and a ring to throw. `Heading`: towards whoever walks there.
void FIslandBuilder::Mooring(double X,double Y,double Deck,int Nth,double Heading,double Big)
{
    const int Kind=Nth%3==0?2:Nth%3==1?1:3;
    Stad(*FString::Printf(TEXT("Meerpaal%d"),Kind),X,Y,Deck,Heading,-1,-1,1.,Big);
    if(Kind==2) Lantern({X,Y,Deck+1.8*Big},FLinearColor(1.f,.78f,.48f),360.,.35);
}
// An arch of air at the top of the longest jump. Its feet are solid.
void FIslandBuilder::JumpArch(double X,double Y,double Z)
{
    Stad(TEXT("BoogSprong"),X,Y,Z,180.);
    for(double S:{-1.,1.}) Wall(X,Y+S*10.65,1.7,1.7,Z+6.);
}
// The yard where things may break: he drives in under an arch, between flags and piles of tyres, over a line of black and white.
void FIslandBuilder::WreckYard()
{
    const double X=BoomX, Y=BoomY, Z=Ground+.09;
    Stad(TEXT("BoogBoem"),X,Y-80.,Z,-90.);
    for(double S:{-1.,1.}) Wall(X+S*7.35,Y-80.,1.7,1.7,Z+6.);
    for(int i=0;i<13;i++) for(int k=0;k<2;k++) Put(Box,(i+k)%2?Ink:White,{X-6.+i,Y-80.5+k,Z+.012},{1.,1.,.02});
    for(int i=0;i<4;i++) for(double S:{-1.,1.}) {
        Weak(Brittle::Flag,[&]{ Stad(*FString::Printf(TEXT("Vlag%d"),(i+(S>0.?1:0))%4),X+S*10.5,Y-96.+i*10.,Z,90.); });
        if(i<3) Loose(*FString::Printf(TEXT("Banden%d"),(i+(S>0.?1:0))%3),Brittle::Bollard,X+S*(12.5+i%2*1.6),Y-91.+i*10.,Z,i*50.,.95,.9);
    }
}
