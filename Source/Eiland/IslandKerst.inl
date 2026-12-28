// The winter village with the workshop of the Kerstman, and the Christmas dress of the island. Part of IslandWorld.cpp; the
// models come from Tools/kerst. What is dress hangs there from 10 December to 6 January (or as long as he wants: the bell),
// and is hidden the rest of the year, its colliders with it. What it does while he plays is in IslandKerst.cpp.

UInstancedStaticMeshComponent* FIslandBuilder::KerstRow(const TCHAR* Name,bool bDress)
{
    auto& K=Pawn->Kerst;
    const FName Id(Name);
    for(const auto& R:K.Rows) if(R.Name==Id && R.bDress==bDress) return R.Mesh;
    // How far it is drawn, and whether it is big enough to throw a shadow and to colour the light round it.
    struct FHow { const TCHAR* Name; float Cull; bool bShadow, bBounce; };
    static const FHow How[]={{TEXT("Boom"),2600.f,true,true},{TEXT("Ster"),2600.f,false,false},{TEXT("Werkplaats"),1500.f,true,true},{TEXT("Peperkoek"),800.f,true,true},
        {TEXT("Kraam1"),420.f,true,true},{TEXT("Kraam2"),420.f,true,true},{TEXT("Kraam3"),420.f,true,true},{TEXT("Kraam4"),420.f,true,true},{TEXT("Notenkraker"),420.f,true,false},
        {TEXT("Overspan"),700.f,false,false},{TEXT("Snoer"),700.f,false,false},{TEXT("SnoerWarm"),700.f,false,false},{TEXT("IJslicht"),420.f,false,false},{TEXT("Slinger"),300.f,false,false},
        {TEXT("Lampster"),420.f,false,false},{TEXT("Stamlicht"),400.f,false,false},{TEXT("Kroonlicht"),700.f,false,false},{TEXT("Krans"),260.f,false,false},{TEXT("Klokstoel"),420.f,true,false},{TEXT("Vuurwerk"),320.f,true,false}};
    float Cull=240.f; bool bShadow=true, bBounce=false;
    for(const FHow& H:How) if(Id==FName(H.Name)) { Cull=H.Cull; bShadow=H.bShadow; bBounce=H.bBounce; }
    // A name with @ behind it is the same thing indoors: no snow on it.
    FString Plain(Name); const bool bRoom=Plain.RemoveFromEnd(TEXT("@"));
    auto* Mesh=KitRow(TEXT("Kerst"),*Plain,Cull);
    if(!Mesh) return nullptr;
    if(bRoom) Mesh->SetCustomPrimitiveDataFloat(7,0.f);
    Mesh->SetCastShadow(bShadow); Mesh->SetAffectDynamicIndirectLighting(bBounce);
    K.Rows.Add({Id,Mesh,bDress});
    return Mesh;
}

int32 FIslandBuilder::Hang(const TCHAR* Name,const FVector& At,double Heading,double Big,bool bDress,const FVector& Stretch,double Pitch)
{
    auto* Row=KerstRow(Name,bDress);
    if(!Row) return -1;
    const int32 Index=Row->AddInstance(FTransform(FRotator(Pitch,Heading,0.),At*100.,Stretch*Big));
    if(bTaking) Taken.Add({Row,Index});
    return Index;
}
// The block of something that is only there at Christmas.
void FIslandBuilder::KerstWall(double X,double Y,double W,double D,double Top) { Wall(X,Y,W,D,Top); Pawn->Kerst.Blocks.Add({LastWall(),Top}); }
void FIslandBuilder::KerstNook(const char* Id,double X,double Y,double Z,double Yaw,double Reach,bool bDress)
{
    if(bDress) Pawn->Kerst.Nooks.Add({int(Pawn->Game.spots.size()),Reach});
    Pawn->Game.spots.push_back({Id,X,Y,Z,Yaw,Reach});
}

// Lights from one point to another, hung in pieces of `Each` metres. Away from the wall is on the left hand.
void FIslandBuilder::Lights(const TCHAR* Name,const FVector& A,const FVector& B,double Each,bool bDress)
{
    const FVector Way=B-A;
    const double Length=Way.Size();
    if(Length<Each*.3) return;
    const int Count=FMath::Max(1,FMath::RoundToInt(Length/Each));
    const FRotator Turn=Way.Rotation();
    for(int i=0;i<Count;i++) Hang(Name,A+Way*((i+.5)/Count),Turn.Yaw,1.,bDress,FVector(Length/(Count*Each),1.,1.),Turn.Pitch);
}

// Round the edge of some flat roofs that touch each other: only where the edge is really outside.
void FIslandBuilder::Eaves(const TArray<FBox2D>& Covers,double Z,const TCHAR* Name,double Each)
{
    for(const FBox2D& R:Covers) for(int Side=0;Side<4;Side++) {
        const FVector2D C[4]={R.Min,{R.Max.X,R.Min.Y},R.Max,{R.Min.X,R.Max.Y}};
        // Walked clockwise as seen from above in this left-handed world, so that +y of the piece points away from the house.
        const FVector2D From=C[(Side+1)%4], To=C[Side], Out=FVector2D(-(To-From).Y,(To-From).X).GetSafeNormal();
        const int Count=FMath::Max(1,FMath::RoundToInt(FVector2D::Distance(From,To)/Each));
        for(int i=0;i<Count;i++) {
            const FVector2D Mid=FMath::Lerp(From,To,(i+.5)/Count);
            bool bIn=false;
            for(const FBox2D& Q:Covers) bIn|=&Q!=&R && Q.IsInside(Mid+Out*.3);
            if(bIn) continue;
            Hang(Name,FVector(Mid+Out*.05,Z),FMath::RadiansToDegrees(FMath::Atan2(To.Y-From.Y,To.X-From.X)),1.,true,FVector(FVector2D::Distance(From,To)/(Count*Each),1.,1.));
        }
    }
}

// Presents in a ring round something.
void FIslandBuilder::Presents(double X,double Y,double Z,double R,int Count,bool bDress,FRandomStream& Luck)
{
    for(int i=0;i<Count;i++) {
        const double A=(i+Luck.FRandRange(-.25f,.25f))*2.*PI/Count, Out=R*Luck.FRandRange(.9f,1.15f);
        Hang(*FString::Printf(TEXT("Pakje%d"),1+Luck.RandRange(0,3)),{X+FMath::Cos(A)*Out,Y+FMath::Sin(A)*Out,Z},Luck.FRandRange(0.f,360.f),Luck.FRandRange(1.1f,1.9f),bDress);
    }
}

// A lit tree as tall as a house, with a star on top and presents at its foot.
void FIslandBuilder::KerstTree(double X,double Y,double Z,double Big,bool bDress,FRandomStream& Luck,bool bPark)
{
    const int Gifts=int(5+5*Big);
    Big=FMath::Min(Big,FMath::Max(.32,(island::RailCeiling(X,Y,5.5*Big)-.4-Z)/18.6));      // under the deck of a high station (Havenplein) it stays below the floor, star and all
    Hang(TEXT("Boom"),{X,Y,Z},Luck.FRandRange(0.f,360.f),Big,bDress);
    Hang(TEXT("Ster"),{X,Y,Z+17.*Big},0.,1.35*Big,bDress);
    const double Foot=2.6*Big;
    if(bDress) KerstWall(X,Y,Foot,Foot,Z+14.*Big); else Wall(X,Y,Foot,Foot,Z+14.*Big);
    Presents(X,Y,Z,2.5*Big,Gifts,bDress,Luck);
    if(bPark) for(int k=0;k<3;k++) Hang(TEXT("Berg"),{X+FMath::Cos(k*2.1+.4)*3.4*Big,Y+FMath::Sin(k*2.1+.4)*3.4*Big,Z},k*131.,1.1,bDress);
    auto& Glow=bDress?Pawn->Kerst.Glow:Pawn->Galas;
    Glow.Add({FVector(X+6.5*Big,Y+3.*Big,Z+5.*Big),FLinearColor(1.f,.72f,.42f),float(280.*Big),float(30.*FMath::Sqrt(Big)),0});
    Glow.Add({FVector(X-6.*Big,Y-4.*Big,Z+9.*Big),FLinearColor(1.f,.8f,.55f),float(240.*Big),float(34.*FMath::Sqrt(Big)),0});
    Pawn->Kerst.Trees.Add({FVector(X,Y,Z),17.*Big,bDress});
}

// A stall of the Christmas market, its counter towards `Heading`, with somebody behind it and, now and then, somebody before it.
void FIslandBuilder::KerstStall(int Which,double X,double Y,double Z,double Heading,bool bDress)
{
    using IslandTown::EDo; using IslandTown::EHold;
    const double A=FMath::DegreesToRadians(Heading); const FVector2D Out(FMath::Cos(A),FMath::Sin(A)), Side(-Out.Y,Out.X);
    Hang(*FString::Printf(TEXT("Kraam%d"),Which%4+1),{X,Y,Z},Heading-90.,1.,bDress);
    const bool bAlong=FMath::Abs(Out.X)>.7;
    if(bDress) KerstWall(X,Y,bAlong?2.3:4.,bAlong?4.:2.3,Z+3.1); else Wall(X,Y,bAlong?2.3:4.,bAlong?4.:2.3,Z+3.1);
    (bDress?Pawn->Kerst.Glow:Pawn->Galas).Add({FVector(FVector2D(X,Y)+Out*1.9,Z+2.7),FLinearColor(1.f,.68f,.36f),130.f,9.f,0});
    static const char* const Ids[]={"kerst_choco","kerst_oliebol","kerst_bal","kerst_speelgoed"};
    const FVector2D Front=FVector2D(X,Y)+Out*2.2;
    KerstNook(Ids[Which%4],Front.X,Front.Y,Z,A+PI,1.7,bDress);
    if(!AIslandPilot::TownReady()) return;
    const auto Guest=[&](const FVector2D& P,double Turn,int Do,int Hold,EFigure Set) {
        const int Id=Pawn->AddFolk(Set,Which*37+Pawn->Folk.Num(),P.X,P.Y,Z,Turn,0.,true);
        Pawn->Busy(Id,Do,Hold); Pawn->Folk[Id].bDeck=true;
        if(bDress) Pawn->Kerst.Guests.Add(Id);
    };
    Guest(FVector2D(X,Y)-Out*.35,Heading,int(Which%2?EDo::Wave:EDo::Talk),-1,EFigure::Town);
    if(Which%3!=2) Guest(FVector2D(X,Y)+Out*2.5+Side*1.5,Heading+200.,int(EDo::Eat),int(EHold::Cup),Which%2?EFigure::Kids:EFigure::Town);
    if(Which%4==0) Guest(FVector2D(X,Y)+Out*3.1+Side*.6,Heading+165.,int(EDo::Talk),-1,EFigure::Kids);
}

// A snowman that loses his hat to a snowball. `Tall`: 1 is as high as a grown-up.
void FIslandBuilder::KerstMan(double X,double Y,double Z,double Yaw,double Tall,bool bDress)
{
    Pawn->Kerst.Men.Add({Pawn->Game.kerst.AddSnowman(X,Y,Z,Yaw,bDress),Tall});
    if(bDress) KerstWall(X,Y,1.1*Tall,1.1*Tall,Z+1.7*Tall); else Wall(X,Y,1.1*Tall,1.1*Tall,Z+1.7*Tall);
}

// Called for every street lamp there is: at Christmas a star of light hangs on those in the towns.
void FIslandBuilder::Festoon(double X,double Y,double Z,double Heading,double Tall)
{
    struct FPlace { double X,Y,R; };
    static const FPlace Places[]={{TownX,TownY,180.},{WinterX,WinterY,160.},{VillageX-13.,VillageY-14.,190.},{wijk::Of(wijk::NewTown).x,wijk::Of(wijk::NewTown).y,700.},{wijk::Of(wijk::OldTown).x,wijk::Of(wijk::OldTown).y,700.},{HomeX,HomeY,150.},{at::KX(-560.),at::KY(60.),200.},{at::SX(660.),at::SY(0.),170.},{-960.,-60.,190.}};
    for(const FPlace& P:Places) if(FMath::Square(X-P.X)+FMath::Square(Y-P.Y)<P.R*P.R) {
        Hang(TEXT("Lampster"),{X,Y,Z+FMath::Clamp(Tall*.66,2.9,5.3)},Heading,1.,!(P.X==WinterX));
        return;
    }
}

// Exactly this one of the people of the town.
bool FIslandBuilder::PlayPerson(int Id,const TCHAR* Who)
{
    const FString Part=FString::Printf(TEXT("SM_town_%s."),Who);
    for(int i=0;i<int(UE_ARRAY_COUNT(IslandTown::People));i++) if(FCString::Strstr(IslandTown::People[i].Mesh,*Part)) {
        auto& One=Pawn->Folk[Id];
        One.Person=int16(i); One.Size=1.; One.Goes=uint8(IslandTown::EDo::Walk);
        Pawn->Recast(Id);
        return true;
    }
    return false;
}

void FIslandBuilder::KerstVillage()
{
    using IslandTown::EDo; using IslandTown::EHold;
    FRandomStream Luck(2512);
    auto& K=Pawn->Kerst;
    const double X=WinterX, Y=WinterY, Z=WinterHigh;
    // ---- The workshop, its front to the square. From a hatch in its north side a belt runs out with presents on it.
    const double Wx=X+28., Wy=Y-13.;
    Hang(TEXT("Werkplaats"),{Wx,Wy,Z},90.,1.,false);
    Wall(Wx,Wy,8.2,13.2,Z+8.); Wall(Wx-5.1,Wy-2.05,.4,.4,Z+3.); Wall(Wx-5.1,Wy+2.05,.4,.4,Z+3.);
    Hang(TEXT("Band"),{Wx,Wy+6.6,Z},90.,1.,false); Wall(Wx,Wy+10.1,1.7,7.,Z+.95);
    K.Belt=FVector(Wx,Wy+6.6,Z+.95); K.bBelt=true;
    for(double S:{-1.,1.}) { Hang(TEXT("Notenkraker"),{Wx-6.6,Wy+S*4.6,Z},180.,.86,false); Wall(Wx-6.6,Wy+S*4.6,1.3,1.3,Z+3.2); }
    Hang(TEXT("Berg"),{Wx+.2,Wy+14.8,Z},40.,1.2,false); Wall(Wx+.2,Wy+14.8,2.,2.,Z+1.8);
    // ---- The bell that brings Christmas, and the letter box.
    const double Bx=X+19.5, By=Y-24.;
    Hang(TEXT("Klokstoel"),{Bx,By,Z},90.,1.,false); for(double S:{-1.,1.}) Wall(Bx,By+S*1.1,.35,.35,Z+2.6);
    K.Bell=KitPiece(nullptr,TEXT("Kerst"),TEXT("Klok"),{Bx,By,Z+2.62},90.);
    K.BellAt=FVector(Bx,By,Z);
    KerstNook("kerst_klok",Bx-.9,By,Z,0.,2.,false);
    const double Px=X+20.4, Py=Y-6.;
    Hang(TEXT("Brievenbus"),{Px,Py,Z},90.,1.,false); Wall(Px,Py,.6,.6,Z+1.6);
    KerstNook("kerst_post",Px-.9,Py,Z,0.,1.6,false);
    // ---- More of it round the square: a house of gingerbread, three stalls, canes along the way in, trees that are lit.
    Hang(TEXT("Peperkoek"),{X-22.,Y+49.,Z},0.,1.,false); Wall(X-22.,Y+49.,4.6,5.,Z+4.4);
    KerstNook("kerst_koek",X-18.4,Y+49.,Z,PI,1.9,false);
    KerstStall(0,X-29.,Y+8.,Z+.04,0.,false); KerstStall(1,X-29.,Y+.5,Z+.04,0.,false); KerstStall(3,X-29.,Y-7.,Z+.04,0.,false);
    for(int i=0;i<5;i++) for(double S:{-1.,1.}) {
        const double Cx=X+S*9.6, Cy=Y+72.-i*11.;
        Wall(Cx,Cy,.34,.34,Z+1.2); Weak(Brittle::Sign,[&]{ Hang(TEXT("Snoepstok"),{Cx,Cy,Z},S>0.?180.:0.,1.25,false); },LastWall());
    }
    KerstTree(X-41.,Y-22.,Z,.62,false,Luck,false); KerstTree(X+13.,Y+47.,Z,.5,false,Luck,false);
    Presents(X+17.,Y+6.,Z,4.1,16,false,Luck);
    for(int k=0;k<2;k++) Hang(TEXT("Berg"),{X+17.+(k?-4.6:1.),Y+6.+(k?-1.:-5.),Z},k*77.,1.35,false);
    Pawn->Galas.Add({FVector(Wx-7.5,Wy,Z+4.2),FLinearColor(1.f,.66f,.34f),420.f,17.f,0});
    Pawn->Galas.Add({FVector(Wx-1.,Wy+11.,Z+4.),FLinearColor(1.f,.72f,.42f),260.f,14.f,0});
    // ---- The Kerstman in front of his door, and three elves: one at the belt, one with the reindeer, one at the letters.
    K.Sleigh=FVector(X+8.,Y-7.,Z);
    if(!AIslandPilot::TownReady()) return;
    const auto Somebody=[&](const TCHAR* Who,double Px2,double Py2,double Turn,int Do) {
        const int Id=Pawn->AddFolk(FCString::Strcmp(Who,TEXT("kerstman"))?EFigure::Kids:EFigure::Town,3,Px2,Py2,Z+.03,Turn,0.,true);
        const bool bFound=PlayPerson(Id,Who);
        Pawn->Busy(Id,Do); Pawn->Folk[Id].bDeck=true; Pawn->Folk[Id].Rest=uint8(EDo::Stand);
        return bFound?Id:-1;
    };
    K.Santa=Somebody(TEXT("kerstman"),Wx-8.4,Wy+.2,180.,int(EDo::Wave));
    K.Elf[0]=Somebody(TEXT("elfpip"),Wx-1.7,Wy+11.6,-8.,int(EDo::Clap));
    K.Elf[1]=Somebody(TEXT("elfsaar"),X+10.6,Y-4.,200.,int(EDo::Talk));
    K.Elf[2]=Somebody(TEXT("elfjip"),Px-.4,Py+1.4,215.,int(EDo::Hop));
}

void FIslandBuilder::KerstDress()
{
    FRandomStream Luck(2412);
    auto& K=Pawn->Kerst;
    // ---- The old town: the great tree beside the fountain, a market round the square, bows of light over the streets.
    {
        const double X=TownX, Y=TownY, Z=Ground+.1;
        KerstTree(X-10.,Y-12.8,Z,1.,true,Luck,true);            // the ride parked on the east side leaves along Y-17.5: nothing of ours within three metres of that
        KerstNook("kerst_boom",X-10.,Y-7.7,Z,-PI*.5,2.6,true);
        const double At[][3]={{-24.,17.,-90.},{4.,17.,-90.},{11.,17.,-90.},{18.,17.,-90.},{-17.,17.,-90.},{25.,17.,-90.}};
        for(int i=0;i<int(UE_ARRAY_COUNT(At));i++) KerstStall(i,X+At[i][0],Y+At[i][1],Z,At[i][2],true);
        for(double S:{-1.,1.}) for(int i=0;i<4;i++) Hang(TEXT("Overspan"),{X+S*(64.+i*12.5),Y,Z+8.6},90.,1.05,true);
        for(int i=0;i<4;i++) Hang(TEXT("Overspan"),{X,Y-56.-i*12.,Z+8.6},0.,1.05,true);
        KerstMan(X+30.5,Y+14.5,Z,-2.4,1.,true); KerstMan(X-34.,Y-14.,Z,.5,1.1,true);
        for(double S:{-1.,1.}) { Hang(TEXT("Notenkraker"),{X+S*5.2,Y+32.4,Z},-90.,.95,true); KerstWall(X+S*5.2,Y+32.4,1.4,1.4,Z+3.4); }
        Hang(TEXT("Krans"),{X,Y+35.05,Z+7.4},180.,3.1,true);
    }
    // ---- His own house: lights along every roof, a tree by the door and one in the living room, a wreath, canes along the drive.
    {
        const double X=HomeX, Y=HomeY, Z=HomeZ;
        const auto Roof=[&](double Cx,double Cy,double Hx,double Hy) { return FBox2D(FVector2D(X+Cx-Hx,Y+Cy-Hy),FVector2D(X+Cx+Hx,Y+Cy+Hy)); };
        Eaves({Roof(-2.5,-16.2,13.4,8.8),Roof(-5.55,0.,9.45,7.6),Roof(6.3,15.55,12.9,8.15)},Z+9.42,TEXT("IJslicht"),4.);
        Eaves({Roof(2.1,1.8,6.,6.7)},Z+13.42,TEXT("IJslicht"),4.);
        KerstTree(X-14.6,Y+12.4,Z,.52,true,Luck,false);
        Hang(TEXT("Kamerboom@"),{X+10.6,Y+1.9,Z},0.,1.12,true); KerstWall(X+10.6,Y+1.9,.7,.7,Z+2.);
        K.RoomTree=FVector(X+10.6,Y+1.9,Z);
        static const char* const Small[]={"FireVan","Tractor","PoliceSuv","Bus","MonsterTruck","Kever"};
        for(int i=0;i<6;i++) {
            const FVector At(X+9.75+.42*(i%3),Y+1.35+.75*(i/3)-(i%3)*.12,Z);
            auto& Tiny=K.Toys[i];
            Tiny.Index=Hang(*FString::Printf(TEXT("Pakje%d@"),1+i%4),At,i*57.,.72,true);
            Tiny.Paper=KerstRow(*FString::Printf(TEXT("Pakje%d@"),1+i%4),true);
            Tiny.Lies=FTransform(FRotator(0.,i*57.,0.),At*100.,FVector(.72));
            if(const int Model=FindModel(Small[i]); Model>0) {
                BuildRig(Tiny.Rig,Model,nullptr);
                Tiny.Size=.40/FMath::Max(2.,ModelAt(Model).length);
                if(Tiny.Rig.Seat) Tiny.Rig.Seat->SetVisibility(false,true);
                Tiny.Rig.Root->SetVisibility(false,true);
            }
        }
        KerstNook("kerst_pakje",X+9.15,Y+1.6,Z,0.,1.35,true);
        KerstNook("kerst_kamer",X+11.,Y+.2,Z,1.7,1.3,true);
        Hang(TEXT("Krans"),{X-15.35,Y+1.9,Z+2.5},90.,1.25,true);
        KerstMan(X-21.,Y+8.5,Z,-2.6,1.,true);
        for(int i=0;i<6;i++) for(double S:{-1.,1.}) {
            const double Cx=X-34.+(S<0.?-10.:9.6), Cy=Y-51.+i*6.2;      // beside his parked cars, not before their noses
            Wall(Cx,Cy,.34,.34,Z+1.2); K.Blocks.Add({LastWall(),Z+1.2});
            Weak(Brittle::Sign,[&]{ Hang(TEXT("Snoepstok"),{Cx,Cy,Z-.06},S>0.?180.:0.,1.1,true); },LastWall());
        }
        // Where he lights his own fireworks: on the beach, looking out over the bay. That one is there all year.
        const double Fx=X+81., Fy=Y+13.5, Fz=Terrain(Fx,Fy);
        Hang(TEXT("Vuurwerk"),{Fx,Fy,Fz-.05},-90.,1.,false); Wall(Fx,Fy,1.1,3.1,Fz+.9);
        K.Rack=FVector(Fx,Fy,Fz);
        KerstNook("kerst_vuurwerk",Fx-1.5,Fy,Fz,0.,2.2,false);
    }
    // ---- The stadium: a tree and two nutcrackers by the gate.
    {
        const double Z=Ground+.05;
        KerstTree(at::SX(668.),at::SY(-22.5),Z,.95,true,Luck,true);
        for(double S:{-1.,1.}) { Hang(TEXT("Notenkraker"),{at::SX(678.0),at::SY(S*22.9),Z},180.,1.15,true); KerstWall(at::SX(678.0),at::SY(S*22.9),1.7,1.7,Z+4.); }
        KerstStall(1,at::SX(664.),at::SY(22.5),Z,-90.,true); KerstMan(at::SX(659.),at::SY(-20.5),Z,2.6,1.1,true);
        Lights(TEXT("Snoer"),{at::SX(681.9),at::SY(-11.),Z+15.},{at::SX(681.9),at::SY(11.),Z+15.},6.,true);
    }
    // ---- The village in the east and the city.
    KerstTree(VillageX-13.,VillageY-14.,Terrain(VillageX,VillageY)+.08,.8,true,Luck,true);
    // Both cities: a tree and a snowman on a square, stars on the lamps, and bows of light over the main streets, along all their bends.
    {
        constexpr wijk::Stek Old=wijk::Place("kerst/oud"),New=wijk::Place("kerst/nieuw");
        for(const wijk::Stek& S:{Old,New}) {
            const wijkplan::FTurned F=wijkplan::Named(S); const FVector Man=F(4.6,4.2);
            KerstTree(S.x,S.y,S.z,S.town==wijk::OldTown?1.15:.9,true,Luck,true); KerstMan(Man.X,Man.Y,S.z,S.yaw,1.05,true);
        }
        constexpr double CityStep=92.;
        for(int Town=0;Town<wijk::Towns();Town++) for(const auto& S:wijk::Of(Town).streets) if(S.way==wijk::Way::Boulevard || (S.way==wijk::Way::Avenue && Town!=wijk::NewTown)) for(double Run=42.;Run<S.Length()-20.;Run+=CityStep) { const Waypoint Q=S.At(Run); Hang(TEXT("Overspan"),{Q.x,Q.y,Ground+Q.z+10.6},90.+FMath::RadiansToDegrees(S.Yaw(Run)),S.way==wijk::Way::Boulevard?1.72:1.24,true); }
    }
    // The carriages of the trains with lights along their roofs, a wreath on the nose of the engine; and here and there somebody
    // drives home with a tree on the roof.
    for(const auto& Car:Pawn->RailCars) {
        const UStaticMeshComponent* Shell=nullptr;
        for(USceneComponent* Each:Car.Body->GetAttachChildren()) if(const auto* One=Cast<UStaticMeshComponent>(Each)) { Shell=One; break; }
        if(!Shell || !Shell->GetStaticMesh()) continue;
        const FBox Size=Shell->GetStaticMesh()->GetBoundingBox();
        if(Car.Car==0) {
            if(auto* Wreath=KitPiece(Car.Body,TEXT("Kerst"),TEXT("Krans"),Car.Nose,-90.)) { Wreath->SetRelativeScale3D(FVector(1.7)); K.Trims.Add({Wreath,FVector(1.7)}); }
            continue;
        }
        if(Car.Gutter.X<=0.) continue;                         // the goods train carries its goods
        UStaticMesh* Rope=KitMesh(TEXT("Kerst"),TEXT("Snoer"));
        if(!Rope) continue;
        auto* Row=Part<UInstancedStaticMeshComponent>(Car.Body);
        Row->SetCollisionEnabled(ECollisionEnabled::NoCollision); Row->SetStaticMesh(Rope); Row->SetCastShadow(false); Row->SetAffectDynamicIndirectLighting(false); Row->SetCullDistances(36000,45000);
        const double Long=(Size.Max.X-Size.Min.X)*.01, Middle=(Size.Max.X+Size.Min.X)*.005; const int Count=FMath::Max(1,FMath::RoundToInt(Long/5.));
        for(double S:{-1.,1.}) for(int i=0;i<Count;i++) Row->AddInstance(FTransform(FRotator::ZeroRotator,FVector(Middle-Long*.5+Long*(i+.5)/Count,S*Car.Gutter.X,Car.Gutter.Y)*100.,FVector(Long/Count/6.,1.,.75)));
        K.Trims.Add({Row,FVector::OneVector});
    }
    int Trees=0;
    for(int i=3;i<Pawn->Cars.Num();i+=9) {
        auto& Rig=Pawn->Cars[i];
        USceneComponent* On=Rig.Cabin?Rig.Cabin:Rig.Root;
        TArray<USceneComponent*> Parts; On->GetChildrenComponents(true,Parts);
        const UStaticMeshComponent* Shell=nullptr; double Most=0.;
        for(auto* Each:Parts) if(const auto* One=Cast<UStaticMeshComponent>(Each)) if(One->GetStaticMesh()) if(const double Size=One->GetStaticMesh()->GetBoundingBox().GetSize().X*One->GetRelativeScale3D().X;Size>Most) { Most=Size; Shell=One; }
        if(!Shell || Most<330. || Most>560.) continue;                       // no vans or buses, and nothing without a roof of its own
        const FBox Size=Shell->GetStaticMesh()->GetBoundingBox();
        if(auto* Tree=KitPiece(On,TEXT("Kerst"),TEXT("Kamerboom"),FVector(.55,0.,Size.Max.Z*.01+Shell->GetRelativeLocation().Z*.01+.10),0.)) {
            Tree->SetRelativeRotation(FRotator(90.,0.,0.)); Tree->SetRelativeScale3D(FVector(.36,.42,1.02)); Tree->SetCullDistance(16000.f); Tree->SetCastShadow(false);
            K.Trims.Add({Tree,FVector(.36,.42,1.02)}); Trees++;
        }
    }
    // ---- Lights on both bridges, just over the railing.
    for(double S:{-1.,1.}) {
        const auto Along=[&](double From,double To,double Side,TFunctionRef<double(double)> High) {
            const int Count=FMath::RoundToInt((To-From)/6.);
            for(int i=0;i<Count;i++) { const double A=From+(To-From)*i/Count, B=From+(To-From)*(i+1)/Count; Lights(TEXT("SnoerWarm"),{A,Side,High(A)+1.75},{B,Side,High(B)+1.75},6.,true); }
        };
        Along(EastBridgeStart+6.,EastBridgeEnd-6.,-90.+S*11.,[](double At) { return Crossing(At); });
        Along(-676.,-145.,242.+S*8.,[](double At) { return Bridge(At); });
    }
    UE_LOG(LogTemp,Display,TEXT("ISLAND_KERST %d rows, %d blocks, %d lights, %d guests, %d snowmen"),K.Rows.Num(),K.Blocks.Num(),K.Glow.Num(),K.Guests.Num(),K.Men.Num());
}
