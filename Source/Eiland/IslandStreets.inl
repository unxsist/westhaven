// The streets of the two cities and of the old town: rows of small shops with houses on top, corner houses with a
// turret, squares, courtyards, and everything that stands along a kerb. The models are our own (Tools/stad,
// /Game/Island/Stad); the streets and pavements paint themselves from their place on the map (M_StadStraat,
// M_StadStoep), so what stands here has to follow the same plan: streets every 92 m, every third one wide.
// The plan itself is in IslandPlan.inl.

// One piece of the town kit. `Hue`: the colour of its walls (M_StadGevel), `Pick`: which picture it shows.
int32 FIslandBuilder::Stad(const TCHAR* Name,double X,double Y,double Z,double Heading,int Hue,int Pick,double Wide,double Big)
{
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("StadKaal"));     // to measure what the streets cost
    if(bBare) return -1;
    const FStock& Item=Stock(FString(TEXT("stad/"))+Name);
    if(!Item.Group) return -1;
    const int32 Index=Item.Group->AddInstance(FTransform(FRotator(0.,Heading-90.,0.),Point(X,Y,Z),FVector(Wide*Big,Big,Big)));
    Item.Group->SetCustomDataValue(Index,0,float(Hue)); Item.Group->SetCustomDataValue(Index,1,float(Pick));
    if(bTaking) Taken.Add({Item.Group,Index});
    return Index;
}
// The same as something that gives way. `Stop`: half the size of the block that holds whoever is slow (0: none).
void FIslandBuilder::Loose(const TCHAR* Name,Brittle Kind,double X,double Y,double Z,double Heading,double Stop,double High,int Hue,int Pick)
{
    if(Kind==Brittle::Parasol && Stop<=0.) { Stop=.42; High=2.5; }     // the table round the pole; the chairs give way
    if(Stop>0.) Wall(X,Y,2.*Stop,2.*Stop,Z+High);
    Weak(Kind,[&]{ Stad(Name,X,Y,Z,Heading,Hue,Pick); },Stop>0.?LastWall():-1);
    BurgerSeat(Name,X,Y,Z,Heading);
}

// Where the little lamp beside the door of a village house hangs, so that its light comes out of it (Tools/stad/koepel.py and visser.py, `lampje`). False: that house has none.
static bool DoorLamp(const char* Model,const island::Waypoint& Front,double Yaw,FVector& Out)
{
    static const struct { const char* Id; double Side,Up; } Lamps[]={
        {"Wit1",.85,1.95},{"Wit3",1.05,2.40},{"Wit4",-.85,2.05},{"Wit5",-.40,2.0},{"Wit7",.95,2.10},
        {"Vishuis1",-.50,2.0},{"Vishuis2",.85,2.0},{"Vishuis3",0.,2.0},{"Vishuis4",-.10,2.0},{"Vishuis5",0.,3.50},{"Vishuis6",-.50,2.0},{"Vishuis7",0.,2.0},{"Vishuis8",-.10,2.0}};
    for(const auto& L:Lamps) if(!FCStringAnsi::Strcmp(Model,L.Id)) {
        const double C=FMath::Cos(Yaw),S=FMath::Sin(Yaw);
        Out=FVector(Front.x+C*.22+S*L.Side,Front.y+S*.22-C*L.Side,Front.z+L.Up);
        return true;
    }
    return false;
}

// A tree in a grate in the pavement: a round crown on a bare trunk, often in blossom.
void FIslandBuilder::StreetTree(double X,double Y,double Z,double Tall,FRandomStream& Dice,bool bGrate)
{
    static const struct { const TCHAR* Id; double Tall; bool bBloom; } Kinds[]={{TEXT("nature/tree_apple_a"),5.4,true},{TEXT("nature/tree_apple_b"),5.9,true},{TEXT("nature/tree_lime_a"),20.1,false},{TEXT("nature/tree_oak_a"),15.2,false}};
    const auto& Kind=Kinds[Dice.FRand()<.62?Dice.RandRange(0,1):Dice.RandRange(2,3)];
    double Size=Tall/Kind.Tall*Dice.FRandRange(.9,1.12); const double Turn=Dice.FRandRange(0.,360.);
    // Beside the railway its crown keeps out of the way of the train; under a viaduct, the deck of a high station and its stairs it stays below. Where that leaves no tree, none stands there; the dice fall as they always did.
    {
        const double High=Size*Kind.Tall*1.08,Crown=High*.54; double Fit=FMath::Min(1.,(island::RailCeiling(X,Y,Crown)-.3-Z)/High);
        if(double Along=0.,Side=0.,Rails=0.;island::RailNear(X,Y,16.,Along,Side,Rails) && Rails+5.>Z) Fit=FMath::Min(Fit,FMath::Max((FMath::Abs(Side)-(island::RailSpanAt(Along)?3.6:2.5))/Crown,(Rails-2.6-Z)/High));
        if(Fit*High<3.6) { Dice.RandRange(0,3); return; }
        Size*=Fit; Tall*=Fit;
    }
    const FTransform Where(FRotator(0.,Turn,0.),Point(X,Y,Z-.05),FVector(Size));
    Wall(X,Y,.5,.5,Z+Tall*.5);
    LineTrees.Add(FVector(X,Y,Tall));                           // no line from house to house goes through its crown (IslandLines.inl)
    const int Block=LastWall();
    int Id=-1;
    for(const TCHAR* Part_:{TEXT("_wood"),TEXT("_foliage"),TEXT("_blossom")}) {
        if(!Kind.bBloom && Part_[1]=='b') continue;
        auto* Bed=Stock(FString(Kind.Id)+Part_).Group;
        if(!Bed) continue;
        const int32 Index=Bed->AddInstance(Where);
        Id=Pawn->Breakable(Bed,Index,Brittle::Tree,Id<0?Block:-1,-1,Id);
    }
    const int Turned=Dice.RandRange(0,3);
    if(bGrate) Stad(TEXT("Rooster"),X,Y,Z,90.*Turned);
}

// A car at the kerb: the same models that he drives, many of each at once.
void FIslandBuilder::ParkedCar(double X,double Y,double Z,double Heading,FRandomStream& Dice,double Pitch)
{
    static const TCHAR* Ids[]={TEXT("Kever"),TEXT("Mini"),TEXT("GKlasse"),TEXT("Porsche911")};
    static const int Coats[]={0xe8362f,0xffc52e,0x2f7fd0,0x36b38a,0xf4f1e8,0xff8a3c,0x7a5ad0,0xff8fb8,0x39424c};
    int Kind=Dice.FRand()<.36?0:Dice.FRand()<.52?1:Dice.FRand()<.6?2:3; const int Coat=Dice.RandRange(0,8);
    int Which=-1;                                            // the next one when its model is not here (IslandStandIn.h), and no car when none is
    for(int n=0;n<4;n++,Kind=(Kind+1)%4) if(const int i=FindModel(TCHAR_TO_ANSI(Ids[Kind]));i>=0 && !FCStringAnsi::Strcmp(ModelAt(i).look,"Mod")) { Which=i; break; }
    if(Which<0) return;
    const Model& M=ModelAt(Which);
    const auto Row=[&](const TCHAR* Suffix,int Tint,double Cull,bool bShadow)->UInstancedStaticMeshComponent* {
        const FString Key=FString::Printf(TEXT("geparkeerd/%s%s/%d"),Ids[Kind],Suffix,Tint);
        if(const auto* Known=Depot.Find(Key)) return (*Known)->Group;
        auto& Item=*Depot.Add(Key,MakeShared<FStock>());
        auto* Mesh=VehiclePart(Ids[Kind],Suffix);
        if(!Mesh) return nullptr;
        Item.Group=NewObject<UInstancedStaticMeshComponent>(Pawn);
        Item.Group->SetupAttachment(Pawn->GetRootComponent());
        Item.Group->SetMobility(EComponentMobility::Movable);
        Item.Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Item.Group->SetStaticMesh(Mesh);
        Item.Group->SetCastShadow(bShadow);
        Item.Group->SetAffectDynamicIndirectLighting(false);
        Item.Group->SetCullDistances(int32(Cull*.9),int32(Cull));
        if(Tint>=0) {
            const auto Names=Item.Group->GetMaterialSlotNames();
            for(int i=0;i<Names.Num();i++) {
                const FString Slot=Names[i].ToString();
                if(!Slot.StartsWith(TEXT("Paint")) || Slot.StartsWith(TEXT("Paint2"))) continue;
                auto* Lacquer=UMaterialInstanceDynamic::Create(Mesh->GetMaterial(i),Pawn);
                Lacquer->SetVectorParameterValue(TEXT("Tint"),Pigment(Coats[Tint]));
                Item.Group->SetMaterial(i,Lacquer);
            }
        }
        Item.Group->RegisterComponent();
        return Item.Group;
    };
    const FRotator Turn(Pitch,Heading,0.);
    const FVector At(X,Y,Z);
    Bar(X,Y,M.length*.47,M.width*.46,FMath::DegreesToRadians(Heading),Z+1.3);
    Weak(Brittle::Scrapped,[&]{
        const auto Add=[&](UInstancedStaticMeshComponent* Row_,const FTransform& Where) { if(Row_) Taken.Add({Row_,Row_->AddInstance(Where)}); };
        Add(Row(TEXT(""),Coat,26000.,true),FTransform(Turn,At*100.));
        Add(Row(TEXT("_Glass"),-1,12000.,false),FTransform(Turn,At*100.));
        for(int j=0;j<4;j++) {
            const FVector Hub((j<2?.5:-.5)*M.wheelbase,(j%2?.5:-.5)*M.track,M.wheel);
            Add(Row(TEXT("_WheelLow"),-1,14000.,false),FTransform(FRotator(j%2?-Pitch:Pitch,Heading+(j%2?180.:0.),0.),(At+Turn.RotateVector(Hub))*100.));
        }
    },LastWall());
}

// One house: a shop (1 to 16) or a home (17 to 20), storeys and a roof. Returns how high it is.
double FIslandBuilder::House(double X,double Y,double Z,double Heading,double Wide,int Shop_,int Storeys,int Hue,bool bGables,FRandomStream& Dice)
{
    using namespace stad;
    const bool bHome=Shop_>16;
    Stad(bHome?*FString::Printf(TEXT("Woning%d"),Shop_-16):*FString::Printf(TEXT("Winkel%02d"),Shop_),X,Y,Z,Heading,Hue,-1,Wide);
    if(!bHome) Pawn->Town.Doors.Add({FVector(X,Y,Z),FMath::DegreesToRadians(Heading),Shop_});
    BurgerDoor(X,Y,Z,Heading,Shop_,Wide);
    double High=Shop;
    const int Kind=bGables?Dice.RandRange(1,4):Dice.RandRange(1,6);
    for(int n=0;n<Storeys;n++) {
        Stad(*FString::Printf(TEXT("Boven%d"),n==0 && Storeys>1 && Dice.FRand()<.45?3:Kind),X,Y,Z+High,Heading,Hue,-1,Wide);
        High+=Storey;
    }
    UnderRoof=High;
    if(!Storeys) {
        // What they sell stands large on the edge of the roof.
        if(!bHome && Dice.FRand()<.7) Stad(*FString::Printf(TEXT("Beeld%02d"),Shop_),X,Y,Z+High-.02,Heading,-1,-1,1.,1.25);
        return High;
    }
    static const int Old[]={1,2,4,5,1,4,2,3}, Mixed[]={3,6,5,1,3,6,2,4};
    static const double Tall[]={0.,3.4,3.2,.34,2.8,3.1,.52};
    const int Roof=(bGables?Old:Mixed)[Dice.RandRange(0,7)];
    Stad(*FString::Printf(TEXT("Top%d"),Roof),X,Y,Z+High,Heading,Hue,-1,Wide);
    if((Roof==3 || Roof==6) && Dice.FRand()<.16) Stad(TEXT("Reclame"),X,Y-0.,Z+High+(Roof==3?2.4:1.),Heading,-1,Dice.RandRange(0,9),1.,.62);
    return High+Tall[Roof];
}

// Houses shoulder to shoulder along a line. `Heading` is where they look.
void FIslandBuilder::HouseRow(FVector2D From,FVector2D To,double Heading,double Z,int Least,int Most,bool bGables,FRandomStream& Dice)
{
    using namespace stad;
    const double Long=FVector2D::Distance(From,To), A=FMath::DegreesToRadians(Heading);
    const int N=FMath::Max(1,FMath::RoundToInt(Long/Unit));
    const double Each=Long/N;
    int LastShop=-1,LastHue=-1;
    for(int k=0;k<N;k++) {
        const FVector2D C=FMath::Lerp(From,To,(k+.5)/N);
        int Shop_=Dice.FRand()<.36?Dice.RandRange(17,20):Dice.RandRange(1,16),Hue=Dice.RandRange(0,15);
        if(Shop_==LastShop) Shop_=Shop_%20+1;
        if(Hue==LastHue) Hue=(Hue+5)%16;
        LastShop=Shop_; LastHue=Hue;
        const double High=House(C.X,C.Y,Z,Heading,Each/Unit,Shop_,Dice.RandRange(Least,Most),Hue,bGables,Dice);
        Bulk(C.X-FMath::Cos(A)*Deep*.5,C.Y-FMath::Sin(A)*Deep*.5,Each*.5,Deep*.5,Heading-90.,Z+High);
        // Its two sides, for Flanks(): what no neighbour covers (the ends of the row, and a tall house beside a low one) gets windows in line with the storeys
        // above the shop, ivy or a painting.
        for(double S:{-1.,1.}) {
            const FVector2D Off=(To-From).GetSafeNormal()*S, Side=C+Off*Each*.5;
            FlankWalls.push_back({Side.X-FMath::Cos(A)*Deep*.52,Side.Y-FMath::Sin(A)*Deep*.52,FMath::Atan2(Off.Y,Off.X),Deep*.47,Z+.25,Z+UnderRoof-.2,Z+Shop-Storey,true});
        }
    }
}

// The last house of a row turns a blind wall to the side street: a painting as large as the gable allows.
// `Out`: where that wall looks; `Face`: where the front of the house looks.
void FIslandBuilder::EndWall(const FString& Id,const FVector2D& At,const FVector2D& Out,const FVector2D& Face,double Z)
{
    const FStock& Item=Stock(Id);
    if(!Item.Shape || bDry) return;
    const auto& B=Item.Shape->Blocks[Item.Shape->Count-1];
    const double Deep_=B[3]-B[1], High=B[4], Size=FMath::Min3((Deep_-1.2)/8.3,(High-1.)/16.4,.95);       // under a roof of forty-five degrees
    if(Size<.4) return;
    const double Half=(Item.Hi.X-Item.Lo.X)*.5, Shift=(B[1]+B[3])*.5-(Item.Lo.Y+Item.Hi.Y)*.5;             // the wall may stand further back than the shop front
    const FVector2D C=At+Out*(Half+.02)+Face*Shift;
    const int Seed=FMath::Abs(int(At.X*.31)*5+int(At.Y*.23)*3);
    Stad(TEXT("Schildering"),C.X,C.Y,Z+.9+.1*Size,FMath::RadiansToDegrees(FMath::Atan2(Out.Y,Out.X)),-1,Seed%6,1.,Size);
}

// The back of a house, as he sees it from the courtyard: a kitchen of glass, a shed, roses, a bench, and washing on the balcony above.
// `Side`: the side of the block it stands on. It picks by its place, so nothing else in the street moves for it.
void FIslandBuilder::Backside(const FVector2D& At,int Side,double Z,double Wide,int Storeys,int Hue)
{
    using namespace stad;
    const FVector2D In=-Way(Side), Across=-Way(Side+3);
    const int Seed=FMath::Abs(int(At.X*1.3)+int(At.Y*2.1)*7), Kind=1+Seed%5;
    const double Heading=90.*Side+180.;
    Stad(*FString::Printf(TEXT("Achter%d"),Kind),At.X,At.Y,Z,Heading,Hue,-1,Wide);
    // The kitchen and the shed are solid, and as deep as a big step.
    if(Kind==1 || Kind==4) {
        const double U=(Kind==1?-1.45:-2.32)*Wide, Half=(Kind==1?2.05:1.22)*Wide;
        const FVector2D C=At+In*.49+Across*U;
        Wall(C.X,C.Y,FMath::Abs(In.X)*.98+FMath::Abs(Across.X)*Half*2.,FMath::Abs(In.Y)*.98+FMath::Abs(Across.Y)*Half*2.,Z+2.5);
    }
    for(int n=0;n<Storeys;n++) if((Seed/5+n*3)%4!=3 || !n)
        Stad(*FString::Printf(TEXT("Achterop%d"),1+(Seed/5+n)%4),At.X,At.Y,Z+Shop+n*Storey,Heading,Hue,-1,Wide);
}

// Shops all round a block, with a gate in the middle of the sides in `Gates` (bit per side) so that the courtyard is
// never shut. Where a tall building stands behind the front, the house in front of it has no storeys.
void FIslandBuilder::Ring(double BX,double BY,const double* F,double Z,int Least,int Most,int Gates,bool bGables,FRandomStream& Dice,bool bQuiet)
{
    using namespace stad;
    const FVector2D Mid(BX,BY);
    TArray<int> Deck;
    int LastHome=0;
    int LastHue=-1;
    const auto NextShop=[&] {
        if(!Deck.Num()) {
            for(int i=1;i<=16;i++) Deck.Add(i);
            for(int i=15;i>0;i--) Deck.Swap(i,Dice.RandRange(0,i));
        }
        return Deck.Pop();
    };
    const auto NextHue=[&] { int H=Dice.RandRange(0,15); if(H==LastHue) H=(H+3)%16; return LastHue=H; };
    const auto Behind=[&](const FVector2D& C,double HalfX,double HalfY) {
        for(const FBox2D& B:Standing) if(FMath::Min(B.Max.X,C.X+HalfX)-FMath::Max(B.Min.X,C.X-HalfX)>1.2 && FMath::Min(B.Max.Y,C.Y+HalfY)-FMath::Max(B.Min.Y,C.Y-HalfY)>.8) return true;
        return false;
    };
    for(int s=0;s<4;s++) {
        const FVector2D Out=Way(s),Right=Way(s+3),Next=Way(s+1);
        const double Heading=90.*s;
        // The corner to the left: between this side and the next one round.
        {
            const FVector2D P=Mid+Out*F[s]+Next*F[(s+1)%4], In=(Out+Next)*(-Deep*.5);
            const bool bLow=Behind(P+In,Deep*.5,Deep*.5);
            const int Storeys=bLow?0:FMath::Max(1,Dice.RandRange(Least,Most)), Hue=NextHue(), Kind=Dice.RandRange(1,2);
            Stad(*FString::Printf(TEXT("Hoekwinkel%d"),Dice.RandRange(1,4)),P.X,P.Y,Z,Heading+90.,Hue);
            double High=Shop;
            for(int n=0;n<Storeys;n++) { Stad(*FString::Printf(TEXT("Hoekboven%d"),Kind),P.X,P.Y,Z+High,Heading+90.,Hue); High+=Storey; }
            if(Storeys) Stad(*FString::Printf(TEXT("Hoektop%d"),Dice.RandRange(1,2)),P.X,P.Y,Z+High,Heading+90.,Hue);
            else { const FVector2D Q=P-(Out+Next)*1.7; Stad(*FString::Printf(TEXT("Beeld%02d"),Dice.RandRange(1,16)),Q.X,Q.Y,Z+High-.02,Heading+45.,-1,-1,1.,1.5); }
            const double Top=Z+High+(Storeys?.6:0.);
            const FVector2D A=P-Out*(Deep*.5)-Next*((Deep+1.9)*.5), B=P-Out*((Deep+1.9)*.5)-Next*.95;
            Wall(A.X,A.Y,FMath::Abs(Out.X)*Deep+FMath::Abs(Next.X)*(Deep-1.9),FMath::Abs(Out.Y)*Deep+FMath::Abs(Next.Y)*(Deep-1.9),Top);
            Wall(B.X,B.Y,FMath::Abs(Out.X)*(Deep-1.9)+FMath::Abs(Next.X)*1.9,FMath::Abs(Out.Y)*(Deep-1.9)+FMath::Abs(Next.Y)*1.9,Top);
        }
        const double U0=-F[(s+1)%4]+Deep, U1=F[(s+3)%4]-Deep, Long=U1-U0;
        const int N=FMath::Max(1,FMath::RoundToInt(Long/Unit));
        const double Each=Long/N;
        const int Gate=(Gates>>s)&1?(N%2?N/2:N/2-Dice.RandRange(0,1)):-1;
        const int Painted=Gate>=0 && Dice.FRand()<.7?(Dice.FRand()<.5?Gate-1:Gate+1):-9;
        double RunFrom=U0,RunTop=-1.;
        const auto Close=[&](double Till) {
            if(RunTop>0. && Till-RunFrom>.5) {
                const FVector2D C=Mid+Out*(F[s]-Deep*.5)+Right*((RunFrom+Till)*.5);
                Wall(C.X,C.Y,FMath::Abs(Out.X)*Deep+FMath::Abs(Right.X)*(Till-RunFrom),FMath::Abs(Out.Y)*Deep+FMath::Abs(Right.Y)*(Till-RunFrom),Z+RunTop);
            }
            RunFrom=Till; RunTop=-1.;
        };
        for(int k=0;k<N;k++) {
            const double U=U0+(k+.5)*Each;
            const FVector2D C=Mid+Out*F[s]+Right*U;
            if(k==Gate) {
                Close(U-Each*.5);
                RunFrom=U+Each*.5;
                Stad(TEXT("Poort"),C.X,C.Y,Z,Heading,Dice.RandRange(0,15),-1,Each/Unit);
                for(double E:{-1.,1.}) { const FVector2D Q=C+Right*(E*3.55*Each/Unit); Wall(Q.X,Q.Y,.7,.7,Z+4.); }
                continue;
            }
            const FVector2D Half(FMath::Abs(Out.X)*Deep*.5+FMath::Abs(Right.X)*Each*.5,FMath::Abs(Out.Y)*Deep*.5+FMath::Abs(Right.Y)*Each*.5);
            const bool bLow=Behind(C-Out*(Deep*.5+.6),Half.X,Half.Y);
            const bool bMural=k==Painted && !bLow && Most>0;
            const int Storeys=bLow?0:bMural?FMath::Max(3,Most):Dice.RandRange(Least,Most);
            // Along the narrow streets of a quiet block people live on the ground floor.
            const bool bHome=bQuiet && F[s]>31. && Storeys && Dice.FRand()<.72;
            int Sells=bHome?17+(LastHome=(LastHome+Dice.RandRange(1,3))%4):NextShop();
            if(FMath::Abs(C.X+2024.)<4. && FMath::Abs(C.Y+108.)<4.) Sells=4;      // the pizza of the story
            double High;
            int Hue=0;
            if(bLow && Dice.FRand()<.16) { Stad(TEXT("Ingang"),C.X,C.Y,Z,Heading,NextHue(),-1,Each/Unit); High=Shop; }
            else if(!Storeys && Dice.FRand()<.07) { Stad(TEXT("Groenwand"),C.X,C.Y,Z,Heading,NextHue(),-1,Each/Unit); High=Shop; }
            else { Hue=NextHue(); High=House(C.X,C.Y,Z,Heading,Each/Unit,Sells,Storeys,Hue,bGables,Dice); if(!bLow) Backside(C-Out*Deep,s,Z,Each/Unit,Storeys,Hue); }
            if(bMural) {
                // A painting on the blind wall beside the gate.
                const double E=k<Gate?1.:-1.;
                const FVector2D Q=C+Right*(E*(Each*.5+.03))-Out*(Deep*.5);
                Stad(TEXT("Schildering"),Q.X,Q.Y,Z+.7,Heading-90.*E,-1,Dice.RandRange(0,5));
            }
            if(RunTop>0. && FMath::Abs(RunTop-High)>.05) Close(U-Each*.5);
            RunTop=High;
        }
        Close(U1);
    }
}

// What is behind a gate: two lanes that cross, and in every corner something else. One corner is always to play in (a
// trampoline, a fountain, a slide with swings or a football field), the others are gardens, terraces and stalls.
void FIslandBuilder::Court(double BX,double BY,double HalfX,double HalfY,double Z,int Kind,FRandomStream& Dice)
{
    using namespace stad;
    enum class EPlot { Garden, Bounce, Spouts, Slide, Pitch, Terrace, Market };
    static const EPlot Fun[]={EPlot::Bounce,EPlot::Spouts,EPlot::Slide,EPlot::Pitch};
    const int N=Courts++;
    const double Wx=HalfX*.5-1.7, Wy=HalfY*.5-1.7, Top=Z+.04;       // half of one corner
    if(Wx<3.5 || Wy<3.5) return;
    const EPlot First=Fun[N%4], Plots[]={First,EPlot::Garden,N%2?EPlot::Market:EPlot::Terrace,First==EPlot::Pitch || N%3?EPlot::Garden:EPlot::Pitch};
    const auto Bench=[&](double X,double Y,double Turn) { if(!Kept(X,Y,1.2)) Loose(TEXT("Bank"),Brittle::Bench,X,Y,Top,Turn,.4,.6); };
    const auto Rug=[&](int Tint,double X,double Y,double Size) { Put(Cylinder,Tint,{X,Y,Top+.012},{Size,Size,.03}); };
    for(int q=0;q<4;q++) {
        const double Sx=q==0 || q==3?1.:-1., Sy=q<2?1.:-1., X=BX+Sx*(HalfX*.5+.8), Y=BY+Sy*(HalfY*.5+.8);
        EPlot Plot=Plots[(q+Kind)%4];
        if(Plot!=EPlot::Garden && (FMath::Min(Wx,Wy)<7.6 || Kept(X,Y,5.))) Plot=EPlot::Garden;
        const bool bStone=Plot==EPlot::Spouts || Plot==EPlot::Terrace || Plot==EPlot::Market, bLong=Wx>=Wy;
        // A stone edge with a lawn in it, or a floor in a pattern.
        Put(Box,0xd8d2c4,{X,Y,Z-.03},{2.*Wx,2.*Wy,.12});
        Put(Box,bStone?stad::Squares+(Plot==EPlot::Spouts?1:Plot==EPlot::Market?3:2):stad::Mown,{X,Y,Z-.02},{2.*Wx-.5,2.*Wy-.5,.12});
        const auto Corner=[&](double U,double V) { const FVector2D P(X+U*(Wx-1.9),Y+V*(Wy-1.9)); if(!Kept(P.X,P.Y,1.2)) StreetTree(P.X,P.Y,Top-.01,Dice.FRandRange(6.2,8.4),Dice); };
        const auto Flowers=[&](int Count) {
            for(int k=0;k<Count;k++) {
                const FVector P(X+Dice.FRandRange(-1.,1.)*(Wx-1.),Y+Dice.FRandRange(-1.,1.)*(Wy-1.),Top);
                if(auto* Bed=Stock(k%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group) Bed->AddInstance(FTransform(FRotator(0.,k*71.,0.),P*100.,FVector(Dice.FRandRange(.7,1.1))));
            }
        };
        switch(Plot) {
        case EPlot::Garden:
            for(double E:{-1.,1.}) { Corner(E,E*Sx*Sy); if(Dice.FRand()<.6) Corner(E,-E*Sx*Sy); }
            if(!Kept(X,Y,3.)) { Wall(X,Y,bLong?4.8:1.4,bLong?1.4:4.8,Z+1.); Weak(Brittle::Bollard,[&]{ Stad(TEXT("Perk"),X,Y,Top,bLong?90.:0.); },LastWall()); }
            for(double E:{-1.,1.}) Bench(X+(bLong?0.:E*3.4),Y+(bLong?E*3.4:0.),bLong?(E>0.?-90.:90.):(E>0.?180.:0.));
            Flowers(5);
            if(N%2==0 && !Kept(X+Wx-3.,Y,1.)) SpringDuck({X+(Wx-3.)*Sx,Y-1.},Top,Dice.FRandRange(0.f,360.f));
            break;
        case EPlot::Bounce:
            Rug(0x3f9fc8,X,Y,9.4);
            Trampoline({X,Y},Top,Sx>0.?180.:0.);
            for(double E:{-1.,1.}) { Rug(0xffc52e,X+E*(Wx-2.6),Y-E*(Wy-2.6),3.6); SpringDuck({X+E*(Wx-2.6),Y-E*(Wy-2.6)},Top,Dice.FRandRange(0.f,360.f)); Corner(E,E); }
            Bench(X,Y+Sy*(Wy-1.2),Sy>0.?-90.:90.);
            break;
        case EPlot::Spouts:
            Stad(TEXT("Fontein"),X,Y,Top,0.);
            Fountain({X,Y,Top+.06},0.);
            for(double E:{-1.,1.}) for(double T:{-1.,1.}) Corner(E,T);
            Bench(X+Sx*(Wx-1.2),Y,Sx>0.?180.:0.); Bench(X,Y+Sy*(Wy-1.2),Sy>0.?-90.:90.);
            break;
        case EPlot::Slide:
            Rug(0x5fbf6a,X-Sx*4.4,Y,8.6); Rug(0xff8a5a,X+Sx*4.4,Y,7.);
            Slide({X-Sx*4.4,Y-Sy*1.8},Top,Sy>0.?90.:-90.);
            Swings({X+Sx*4.4,Y},Top,Sy>0.?90.:-90.);
            Corner(Sx,Sy); Corner(Sx,-Sy);
            break;
        case EPlot::Pitch: {
            const double Free=Pitch(X,Y,Wx,Wy,Top);
            if(Free>1.6) for(double E:{-1.,1.}) Bench(X+(bLong?E*3.:Sx*(Wx-.9)),Y+(bLong?Sy*(Wy-.9):E*3.),bLong?(Sy>0.?-90.:90.):(Sx>0.?180.:0.));
            break; }
        case EPlot::Terrace:
            for(double E:{-1.,1.}) for(double T:{-1.,1.}) if(const FVector2D P(X+E*Wx*.48,Y+T*Wy*.48);!Kept(P.X,P.Y,2.8)) Loose(*FString::Printf(TEXT("Terras%d"),1+Dice.RandRange(0,2)),Brittle::Parasol,P.X,P.Y,Top,90.*Dice.RandRange(0,3));
            if(!Kept(X,Y,1.5)) Loose(TEXT("Kiosk"),Brittle::Stall,X,Y,Top,Sx>0.?180.:0.,1.5,3.2);
            break;
        case EPlot::Market:
            for(double E:{-1.,1.}) for(double T:{-1.,1.}) { const FVector2D P(X+E*Wx*.45,Y+T*3.6); if(!Kept(P.X,P.Y,2.)) Loose(*FString::Printf(TEXT("Kraam%d"),1+Dice.RandRange(0,3)),Brittle::Stall,P.X,P.Y,Top,T>0.?-90.:90.,1.,2.4); }
            Corner(Sx,Sy); Corner(-Sx,Sy);
            break;
        }
    }
    // Where the lanes cross: a lamp on two corners, and lights on a string between them.
    for(double E:{-1.,1.}) {
        const FVector2D P(BX+E*2.2,BY+E*2.2);
        if(Kept(P.X,P.Y,.8)) continue;
        Wall(P.X,P.Y,.4,.4,Z+4.); Weak(Brittle::Lamp,[&]{ Stad(TEXT("Lantaarn"),P.X,P.Y,Z,45.); Lantern({P.X,P.Y,Z+4.8},FLinearColor(1.f,.76f,.45f),520.,.3); },LastWall());
    }
}

// White lines and two goals on a lawn of 2 `Wx` by 2 `Wy`; a ball comes out of his own box of toys. Tells how much is left beside it.
double FIslandBuilder::Pitch(double X,double Y,double Wx,double Wy,double Top)
{
    const bool bLong=Wx>=Wy;
    const double Lx=(bLong?Wx:Wy)-1.1, Ly=FMath::Min((bLong?Wy:Wx)-1.1,Lx*.72);
    const auto At=[&](double U,double V) { return bLong?FVector2D(X+U,Y+V):FVector2D(X+V,Y+U); };
    const auto Line=[&](double U,double V,double L,double W) { const FVector2D P=At(U,V); Put(Box,0xf6f6f2,{P.X,P.Y,Top+.005},{bLong?L:W,bLong?W:L,.02},FRotator::ZeroRotator,false); };
    for(double E:{-1.,1.}) { Line(0.,E*Ly,2.*Lx+.1,.1); Line(E*Lx,0.,.1,2.*Ly); Line(E*(Lx-2.2),0.,.1,5.); for(double T:{-1.,1.}) Line(E*(Lx-1.1),T*2.5,2.2,.1); }
    Line(0.,0.,.1,2.*Ly); { const FVector2D P=At(0.,0.); Put(Cylinder,0xf6f6f2,{P.X,P.Y,Top+.004},{.5,.5,.022},FRotator::ZeroRotator,false); }
    for(double E:{-1.,1.}) {
        const FVector2D A=At(E*(Lx-.05),-1.6),B=At(E*(Lx-.05),1.6),C=(A+B)*.5;
        Wall(A.X,A.Y,.14,.14,Top+2.); Weak(Brittle::Sign,[&]{ Put(Cylinder,0xf6f6f2,{A.X,A.Y,Top+.95},{.12,.12,1.9}); Put(Box,0xf6f6f2,{C.X,C.Y,Top+1.94},{bLong?.12:3.32,bLong?3.32:.12,.12}); },LastWall());
        Wall(B.X,B.Y,.14,.14,Top+2.); Weak(Brittle::Sign,[&]{ Put(Cylinder,0xf6f6f2,{B.X,B.Y,Top+.95},{.12,.12,1.9}); },LastWall());
    }
    return (bLong?Wy:Wx)-Ly;
}

// The edge of old cobbles in the grass, from A to B with the grass on the side of `Out`: rows that end early or late,
// stones that lie loose further out, and grass and flowers that grow over it.
void FIslandBuilder::Verge(const FVector2D& A,const FVector2D& B,const FVector2D& Out,double Z,int Tint)
{
    FRandomStream Dice(int(FMath::Abs(A.X*13.+A.Y*7.+B.X*3.)));
    const FVector2D Along=(B-A).GetSafeNormal();
    const double Long=FVector2D::Distance(A,B), Yaw=FMath::RadiansToDegrees(FMath::Atan2(Out.Y,Out.X)), Phase=Dice.FRandRange(0.f,6.f);
    const auto Deep=[&](double T) { return .2+.5*FMath::Square(FMath::Sin(T*.55+Phase)*.6+FMath::Sin(T*.23+2.*Phase)*.4)*2.; };
    for(double T=.17;T<Long;T+=.34) {
        const double D=Deep(T)+Dice.FRandRange(0.f,.34f);
        const FVector2D P=A+Along*T+Out*(D*.5-.1);
        Put(Box,Tint,{P.X,P.Y,Z-.05},{D+.2,.345,.1},FRotator(0.,Yaw,0.));
    }
    for(double T=Dice.FRand();T<Long;T+=Dice.FRandRange(.5f,1.5f)) {
        const FVector2D P=A+Along*T+Out*(Deep(T)+Dice.FRandRange(.3f,1.3f));
        Put(Box,Tint,{P.X,P.Y,Z-.05},{Dice.FRandRange(.2f,.34f),Dice.FRandRange(.14f,.2f),.07},FRotator(0.,Dice.FRandRange(0.f,90.f),0.));
    }
    int N=0;
    for(double T=Dice.FRand()*.5;T<Long;T+=Dice.FRandRange(.35f,.95f),N++) {
        const FVector2D P=A+Along*T+Out*(Deep(T)+Dice.FRandRange(.25f,1.7f));
        const bool bFlower=N%7==3;
        if(auto* Bed=Stock(bFlower?(N%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")):(N%2?TEXT("nature/grass_tuft_a"):TEXT("nature/grass_tuft_b"))).Group)
            Bed->AddInstance(FTransform(FRotator(0.,Dice.FRandRange(0.f,360.f),0.),FVector(P.X,P.Y,Z-.07)*100.,FVector(bFlower?Dice.FRandRange(.6f,1.f):Dice.FRandRange(.4f,.8f))));
    }
}

// The gold town. On every porch barrels full of flowers, a bench and small lamps; between the houses whatever was just
// unloaded; and over the street strings of coloured bulbs. `Side` is the side of the street, `Front` the house wall.
void FIslandBuilder::Porch(double X,double Front,double Side,double Wide,double Z,int N)
{
    const auto Barrel=[&](double Bx,double By,double Floor) {
        Wall(Bx,By,.66,.66,Floor+.75);
        Weak(Brittle::Bollard,[&]{
            Put(Cylinder,0x8a5a33,{Bx,By,Floor+.3},{.74,.74,.6}); for(double H:{.13,.47}) Put(Cylinder,0x35322e,{Bx,By,Floor+H},{.78,.78,.06});
            Put(Cylinder,0x4a3220,{Bx,By,Floor+.59},{.66,.66,.04});
            for(int k=0;k<3;k++) if(auto* Bed=Stock(k%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group) Bed->AddInstance(FTransform(FRotator(0.,k*117.+N*40.,0.),FVector(Bx+(k-1)*.09,By,Floor+.55)*100.,FVector(.55,.55,.85)));
        },LastWall());
    };
    const double Deck_=Z+.42;
    for(double E:{-1.,1.}) Barrel(X+E*(Wide*.5-.55),Front-Side*2.35,Deck_);
    if(N%2) Centre(TEXT("prop/prop_life_bench_a"),X-Wide*.3,Front-Side*.62,Deck_,Side>0.?-90.:90.);
    else { Centre(TEXT("prop/prop_life_crates"),X+Wide*.31,Front-Side*.85,Deck_,N*25.,.8); }
    const int Posts=FMath::Max(3,int(Wide/4.));
    for(int k=0;k<=Posts;k++) Put(Sphere,0xffc873,{X-Wide*.5+k*Wide/Posts,Front-Side*3.16,Z+3.28},FVector(.2),FRotator::ZeroRotator,false);
    // In the gap to the next house.
    const double Gx=X+Wide*.5+2.4, Gy=Front-Side*.6;
    static const TCHAR* Loads[]={TEXT("prop/prop_life_sacks"),TEXT("prop/prop_life_milk_churns"),TEXT("prop/prop_life_woodpile"),TEXT("prop/prop_life_trunks"),TEXT("prop/prop_life_crates")};
    Centre(Loads[N%5],Gx,Gy,Z+.02,Side>0.?-90.:90.);
    if(N%2==0) Cactus(Gx+.2,Front+Side*2.6,Z,.8,N*50.);
    Pawn->Town.Doors.Add({FVector(X,Front-Side*.7,Z),Side>0.?-PI/2.:PI/2.,N%16});
}
void FIslandBuilder::GoldStreet(double X,double Y,double Z)
{
    for(double At:{-86.,-41.,-17.,18.,41.,84.}) {
        for(double E:{-1.,1.}) { Wall(X+At,Y+E*11.9,.3,.3,Z+7.); Weak(Brittle::Lamp,[&]{ Put(Cylinder,0x6b4423,{X+At,Y+E*11.9,Z+3.5},{.24,.24,7.}); Put(Sphere,0xf2c230,{X+At,Y+E*11.9,Z+7.1},FVector(.4)); },LastWall()); }
        Garland({X+At,Y-11.9,Z+6.8},{X+At,Y+11.9,Z+6.8},1.3,true);
    }
    // In front of the saloon lies a piano for his feet.
    PavementPiano({X-73.,Y+10.2},Z+.09,90.);
}

// ---- What he plays with. The moving half is in IslandTown.cpp.
void FIslandBuilder::Fountain(const FVector& At,double Heading)
{
    auto& New=Pawn->Town.Spouts.AddDefaulted_GetRef();
    New.At=At;
    for(int k=0;k<13;k++) {
        const double R=k==0?0.:k<6?2.35:4.3, A=(k<6?(k-1)*PI/2.5:(k-6)*PI/3.5)+FMath::DegreesToRadians(Heading-90.);
        const FVector Foot_=At+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0.);
        New.Jets.Add(Straal(Foot_,16000.f)); New.Feet.Add(Foot_);
    }
}
void FIslandBuilder::Trampoline(const FVector2D& C,double Z,double Heading)
{
    Stad(TEXT("Trampoline"),C.X,C.Y,Z,Heading);
    const double A=FMath::DegreesToRadians(Heading);
    const FVector2D Face(FMath::Cos(A),FMath::Sin(A));
    const auto Step=[&](const FVector2D& P,double HalfX,double HalfY,double Top) { Block B{P.X,P.Y,HalfX,HalfY,Z+Top}; B.deck=true; Pawn->Game.walls.push_back(B); };
    // Round, from three blocks; and the two steps in front.
    Step(C,1.95,.85,.8); Step(C,.85,1.95,.8); Step(C,1.45,1.45,.8);
    const bool bX=FMath::Abs(Face.X)>.5;
    // (The lower one reaches a hand further out than it looks: he is on it before his toes touch the next.)
    Step(C+Face*2.65,bX?.24:.62,bX?.62:.24,.28); Step(C+Face*2.3,bX?.14:.62,bX?.62:.14,.54);
    Mark(C.X,C.Y,3.,3.,0.,3);
    Pawn->Town.Bounces.Add({FVector(C.X,C.Y,Z+.8)});
}
void FIslandBuilder::Slide(const FVector2D& C,double Z,double Heading)
{
    Stad(TEXT("Speeltoren"),C.X,C.Y,Z,Heading);
    const double A=FMath::DegreesToRadians(Heading);
    const FVector2D Face(FMath::Cos(A),FMath::Sin(A)), Aside(Face.Y,-Face.X);
    auto& G=Pawn->Game;
    for(double E:{-1.,1.}) for(double T:{-1.,1.}) { const FVector2D P=C+Face*(T*.95)+Aside*(E*.95); Wall(P.X,P.Y,.2,.2,Z+3.7); }
    { const FVector2D P=C+Aside*1.0; const bool bX=FMath::Abs(Aside.X)>.5; Wall(P.X,P.Y,bX?.2:1.9,bX?1.9:.2,Z+2.9); }
    { const FVector2D P=C-Aside*.95; const bool bX=FMath::Abs(Aside.X)>.5; Block B{P.X,P.Y,bX?.08:.9,bX?.9:.08,Z+2.95}; B.low=Z+2.05; G.walls.push_back(B); }
    { Block B{C.X,C.Y,1.,1.,Z+2.1}; B.low=Z+1.95; B.deck=true; G.walls.push_back(B); }
    const auto Ride=[&](std::initializer_list<FVector2D> Line,double Speed,bool bLift) {
        Chute R{"speeltuin",{},{},Speed,bLift,false};
        double Far=0.;
        for(const FVector2D& Q:Line) {
            const FVector2D P=C+Face*Q.X;
            const Waypoint W{P.X,P.Y,Z+Q.Y};
            if(R.line.size()) { const Waypoint& L=R.line.back(); Far+=FMath::Sqrt(FMath::Square(W.x-L.x)+FMath::Square(W.y-L.y)+FMath::Square(W.z-L.z)); }
            R.line.push_back(W); R.far.push_back(Far);
        }
        G.chutes.push_back(std::move(R));
    };
    Ride({{-2.0,.05},{-1.75,.4},{-1.1,2.12},{-.35,2.12}},1.9,true);
    Ride({{.75,2.14},{1.35,2.1},{2.2,1.57},{3.4,.8},{4.4,.36},{5.3,.32},{6.,.05}},3.4,false);
    Mark(C.X,C.Y,3.,6.,Heading-90.,3);
}
void FIslandBuilder::Swings(const FVector2D& C,double Z,double Heading)
{
    Stad(TEXT("Schommel"),C.X,C.Y,Z,Heading);
    const double A=FMath::DegreesToRadians(Heading);
    const FVector2D Aside(FMath::Sin(A),-FMath::Cos(A));
    for(double E:{-1.,1.}) { const FVector2D P=C+Aside*(E*2.); Wall(P.X,P.Y,.3,.3,Z+2.3); }
    for(double E:{-1.,1.}) {
        const FVector2D P=C+Aside*E;
        auto* Seat=Solo(nullptr,TEXT("stad/Zitje"),{P.X,P.Y,Z+2.36},Heading);
        if(!Seat) continue;
        Seat->SetCullDistance(12000.f);
        auto& New=Pawn->Town.Swings.AddDefaulted_GetRef();
        New.Seat=Seat; New.At=FVector(P.X,P.Y,Z); New.Yaw=Heading-90.; New.Speed=E>0.?1.4:0.;
        const FVector2D Face(FMath::Cos(A),FMath::Sin(A)), B=P-Face*1.2, F=P+Face*1.2;
        Chute R{"schommel",{{B.X,B.Y,Z+.6},{P.X,P.Y,Z+2.36},{F.X,F.Y,Z+.6}},{0.,1.,2.},1.,false,true,true};
        Pawn->Game.chutes.push_back(std::move(R));
    }
}
// A duck on a spring: it bends out of the way of whatever comes by, and wags back up.
void FIslandBuilder::SpringDuck(const FVector2D& C,double Z,double Heading)
{
    auto* Mesh=Solo(nullptr,TEXT("stad/Wip"),{C.X,C.Y,Z},Heading);
    if(!Mesh) return;
    Put(Cylinder,0x8c949a,{C.X,C.Y,Z+.04},{.5,.5,.06});
    Mesh->SetCullDistance(12000.f);
    auto& New=Pawn->Town.Ducks.AddDefaulted_GetRef();
    New.Mesh=Mesh; New.At=FVector(C.X,C.Y,Z); New.Yaw=Heading-90.;
}
void FIslandBuilder::CarWash(const FVector2D& C,double Z,double Heading)
{
    Stad(TEXT("Wasstraat"),C.X,C.Y,Z,Heading);
    const double A=FMath::DegreesToRadians(Heading);
    const FVector2D Face(FMath::Cos(A),FMath::Sin(A)), Aside(Face.Y,-Face.X);
    const bool bX=FMath::Abs(Face.X)>.5;
    for(double E:{-1.,1.}) { const FVector2D P=C+Aside*(E*2.9); Wall(P.X,P.Y,bX?14.:.6,bX?.6:14.,Z+4.4); }
    { Block B{C.X,C.Y,bX?7.:3.2,bX?3.2:7.,Z+4.5}; B.low=Z+4.1; Pawn->Game.walls.push_back(B); }
    Mark(C.X,C.Y,8.,8.,0.,3);
    // Yellow arrows on the ground lead in from both streets.
    for(double E:{-1.,1.}) for(int k=0;k<2;k++) {
        const FVector2D P=C+Face*(E*(9.+k*2.6));
        for(double T:{-1.,1.}) { const FVector2D Q=P+Aside*(T*.5); Put(Box,0xffc52e,{Q.X,Q.Y,Z+.04},{1.5,.34,.03},FRotator(0.,Heading+(E>0.?180.:0.)+T*(E>0.?-40.:40.),0.)); }
    }
    auto& New=Pawn->Town.Washes.AddDefaulted_GetRef();
    New.At=FVector(C.X,C.Y,Z); New.Yaw=A;
    for(double V:{-3.,1.2}) for(double E:{-1.,1.}) {
        const FVector2D P=C+Face*V+Aside*(E*1.95);
        if(auto* Brush=Solo(nullptr,TEXT("stad/Borstel"),{P.X,P.Y,Z+.05},Heading)) { Brush->SetCullDistance(14000.f); New.Brushes.Add(Brush); New.Home.Add(FVector(P.X,P.Y,Z+.05)); New.Side.Add(E); }
    }
    if(auto* Roll=Solo(nullptr,TEXT("stad/Rol"),{C.X-Face.X*5.,C.Y-Face.Y*5.,Z+3.3},Heading)) { Roll->SetCullDistance(14000.f); New.Roll=Roll; New.RollAt=FVector(C.X-Face.X*5.,C.Y-Face.Y*5.,Z+3.3); }
    for(double E:{-3.6,3.6}) Lantern({C.X+Face.X*E,C.Y+Face.Y*E,Z+3.6},FLinearColor(.86f,.95f,1.f),620.,.75);
}
// A piano in the pavement: sixteen keys in the colours of the rainbow that sound under his feet.
void FIslandBuilder::PavementPiano(const FVector2D& C,double Z,double Heading)
{
    static const int Tints[]={0xff4b3e,0xff9a2e,0xffd92e,0x5fd35a,0x35c4c0,0x4a8cff,0x9a62e8,0xff6fb0};
    const double A=FMath::DegreesToRadians(Heading);
    const FVector2D Aside(FMath::Sin(A),-FMath::Cos(A));
    auto& New=Pawn->Town.Pianos.AddDefaulted_GetRef();
    New.At=FVector(C.X,C.Y,Z); New.Yaw=A;
    for(double E:{-1.,1.}) { const FVector2D P=C+Aside*(E*3.75); Stad(TEXT("Piano"),P.X,P.Y,Z,Heading); }
    for(int k=0;k<16;k++) {
        const FVector2D P=C+Aside*((k<8?-3.75:3.75)+(k%8-3.5)*.9);
        for(bool bLit:{false,true}) {
            auto* Key=Moving(nullptr,Box,Tints[k%8],{P.X,P.Y,Z+(bLit?.034:.03)},{.86,1.84,.05},FRotator(0.,Heading-90.,0.),!bLit);
            Key->SetCullDistance(16000.f); Key->SetCastShadow(false); Key->SetAffectDynamicIndirectLighting(false);
            if(bLit) { Key->SetVisibility(false); New.Lit.Add(Key); New.Till.Add(-1.); }
        }
    }
}

// On the flat roofs of the tall buildings, to see from a helicopter: pools, gardens, courts, solar panels, water tanks
// and large signs. Their middle stays free, and the roof with the helipad is left alone. Call this after the stars.
void FIslandBuilder::RoofLife()
{
    FRandomStream Dice(5309);
    for(double Side:{-1.,1.}) {
        const FTop* Pad=nullptr;
        for(const FTop& T:Tops) if(T.At.X*Side>1400. && T.At.Z>40. && T.bFlat && T.Half>=7. && (!Pad || T.At.Z>Pad->At.Z)) Pad=&T;
        for(const FTop& T:Tops) {
            if(T.At.X*Side<1400. || &T==Pad || !T.bFlat || T.Half<2.4) continue;
            const int N=FMath::Clamp(int(2.*T.Half/7.4),1,4);
            const double Each=2.*T.Half/N, Big=FMath::Min(1.2,Each/8.25);
            const bool bTank=N>1 && Dice.FRand()<.4, bSign=T.Half>4.5 && Dice.FRand()<.3;
            for(int i=0;i<N;i++) for(int j=0;j<N;j++) {
                const FVector C=T.At+FVector((i+.5)*Each-T.Half,(j+.5)*Each-T.Half,.02);
                if(bTank && !i && !j) {
                    Stad(TEXT("Watertoren"),C.X,C.Y,C.Z,90.*Dice.RandRange(0,3),-1,-1,1.,1.1);
                    Block B{C.X,C.Y,1.2,1.2,C.Z+5.8}; B.low=C.Z; Pawn->Game.walls.push_back(B);
                    continue;
                }
                if(N>2 && Dice.FRand()<.3) continue;
                Stad(*FString::Printf(TEXT("Dak%d"),Dice.FRand()<.3?1:Dice.FRand()<.45?2:Dice.FRand()<.62?3:4),C.X,C.Y,C.Z,90.*Dice.RandRange(0,3),-1,-1,1.,Big);
            }
            if(bSign) {
                const double Size=FMath::Min(1.,T.Half*1.9/12.4), Y=T.At.Y+(Dice.FRand()<.5?1.:-1.)*(T.Half-.3);
                Stad(TEXT("Reclame"),T.At.X,Y,T.At.Z,Dice.FRand()<.5?90.:-90.,-1,Dice.RandRange(0,9),1.,Size);
                Block B{T.At.X,Y,6.2*Size,.4,T.At.Z+8.7*Size}; B.low=T.At.Z+2.2*Size; Pawn->Game.walls.push_back(B);
            }
        }
    }
}
