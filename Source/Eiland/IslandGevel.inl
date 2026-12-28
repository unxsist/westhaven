// The buildings with a face (Tools/gevel, /Game/Island/Gevel): every one a single model with its own foot, door, roof and
// windows with somebody behind them. The table of the cities names them as "gevel/<Name>"; what the game has to know about
// one (blocks, lamps, doors, special spots) stands in IslandGevelVorm.inl. What moves on them is in IslandGevel.cpp.
#include "IslandGevelVorm.inl"

namespace gevel
{
const FShape* Find(const FString& Id) { for(const FShape& Each:Shapes) if(Id==Each.Id) return &Each; return nullptr; }
const FSpot* SpotOf(const FShape& S,const TCHAR* Id) { for(int k=0;k<S.NumSpots;k++) if(!FCString::Strcmp(S.Spots[k].Id,Id)) return &S.Spots[k]; return nullptr; }
// How high box k of a building really holds him: to its drawn roof, not to the edge or the ridge of it (Tools/Daken.cpp; what rises above that comes in IslandSolid.cpp).
struct FKap { const TCHAR* Id; int Box; float Top; };
const FKap Kappen[]={
#define KAP(Id,Box,Top) {TEXT(Id),Box,Top},
#include "IslandDakKap.inl"
#undef KAP
};
float Kap(const FShape& S,int Box) { for(const FKap& K:Kappen) if(K.Box==Box && !FCString::Strcmp(K.Id,S.Id)) return FMath::Min(K.Top,S.Boxes[Box].Top); return S.Boxes[Box].Top; }
// Every lift needs a name of its own (the cages look for it).
const char* const LiftNames[]={"gevellift0","gevellift1","gevellift2","gevellift3","gevellift4","gevellift5","gevellift6","gevellift7","gevellift8","gevellift9","gevellift10","gevellift11",
    "gevellift12","gevellift13","gevellift14","gevellift15","gevellift16","gevellift17","gevellift18","gevellift19","gevellift20","gevellift21","gevellift22","gevellift23","gevellift24","gevellift25","gevellift26","gevellift27"};
}

#include "IslandGevelSwap.inl"
const char* FIslandBuilder::GevelFor(const FString& Old,double Wide,double Deep_,const FVector2D& Where,double Behind_)
{
    using namespace gevel;
    static const bool bOld=FParse::Param(FCommandLine::Get(),TEXT("GevelOud"));      // to photograph what stood there before
    const FVector2D Stood=StoodAt(Where);
    const FShape* Best=bOld?nullptr:Pick(*Old,Wide,Deep_,Stood.X,Stood.Y,Swapped,Behind_); if(!Best) return nullptr;
    if(!Stock(FString(TEXT("gevel/"))+Best->Id).Group) return nullptr;             // not imported here: then what the plan asks for
    if(!bDry) Swapped.push_back({Best,Stood.X,Stood.Y});
    static TMap<const FShape*,TArray<ANSICHAR>> Kept;
    auto& Text=Kept.FindOrAdd(Best); if(!Text.Num()) { const FString Full=FString(TEXT("gevel/"))+Best->Id; for(TCHAR C:Full) Text.Add(ANSICHAR(C)); Text.Add(0); }
    return Text.GetData();
}

// One building. `Front`: the middle of its front on the pavement, `Yaw`: where it looks (radians), `Z`: its floor. False when it is none of ours.
bool FIslandBuilder::Gevel(const char* Name,const FVector2D& Front,double Yaw,double Z,int Hue)
{
    using namespace gevel;
    if(!Name || FCStringAnsi::Strncmp(Name,"gevel/",6)) return false;
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("GevelKaal"));    // to measure what they cost
    if(bBare) return true;
    const FString Full=UTF8_TO_TCHAR(Name),Id=Full.Mid(6);
    const FShape* Made=Find(Id);
    if(!Made) { UE_LOG(LogTemp,Error,TEXT("GEVEL_UNKNOWN %s"),*Id); return false; }
    const FShape& S=*Made;
    const double H=FMath::RadiansToDegrees(Yaw);
    const FVector2D Out(FMath::Cos(Yaw),FMath::Sin(Yaw)),Side(Out.Y,-Out.X);      // Side: to the right of whoever looks at the front
    const auto At=[&](double X,double Y,double Up) { const FVector2D P=Front+Side*X+Out*Y; return FVector(P.X,P.Y,Z+Up); };
    // The model.
    const FStock& Item=Stock(Full);
    if(Item.Group && !bDry) {
        const int32 Index=Item.Group->AddInstance(FTransform(FRotator(0.,H-90.,0.),FVector(Front.X,Front.Y,Z)*100.,FVector(1.)));
        Item.Group->SetCustomDataValue(Index,0,float(Hue)); Item.Group->SetCustomDataValue(Index,1,-1.f);
        if(bTaking) Taken.Add({Item.Group,Index});
    }
    // What holds him: its boxes, turned like the building. A box that begins on the floor goes down with the foot.
    const auto Hold=[&](double X0,double X1,double Y0,double Y1,double Top,double Low,bool bDeck) {
        const FVector C=At((X0+X1)*.5,(Y0+Y1)*.5,0.);
        Bar(C.X,C.Y,(Y1-Y0)*.5,(X1-X0)*.5,Yaw,Z+Top,Low);
        Pawn->Game.walls.back().deck=bDeck;
        return int(Pawn->Game.walls.size())-1;
    };
    for(int k=0;k<S.NumBoxes;k++) { const FBox3& B=S.Boxes[k]; Hold(B.X0,B.X1,B.Y0,B.Y1,gevel::Kap(S,k),B.Low>0.f || (B.bDeck && B.Low<0.f)?Z+B.Low:-1.e9,B.bDeck); }
    for(int k=0;k<S.NumGlims;k++) { const FGlim& G=S.Glims[k]; Lantern(At(G.X,G.Y,G.Z),FLinearColor(G.R,G.G,G.B),G.Power,G.Size); }
    if(S.Roof[3]>0.f) Tops.Add(FTop{At(S.Roof[0],S.Roof[1],S.Roof[2]),double(S.Roof[3]),true});
    // Where the pavement lies lower than a door: stone steps down to it, as many as it takes.
    for(int d=0;d<S.NumDoors;d++) {
        const FDoor& D=S.Doors[d];
        const double A=Yaw+D.Yaw;
        bool bBell=false; for(int k=0;k<S.NumBells;k++) bBell|=FMath::Square(S.Bells[k].X-D.X)+FMath::Square(S.Bells[k].Y-D.Y)<4.;
        if(!bDry && D.Wide<3. && !bBell) Pawn->Town.Doors.Add({At(D.X,D.Y,0.),A,int(FMath::Abs(FMath::RoundToInt(Front.X*.7+Front.Y*.3)+d*3)%16)});      // its bell
        const FVector2D Away(FMath::Cos(A),FMath::Sin(A)),Foot=FVector2D(At(D.X,D.Y,0.));
        const double Half=FMath::Min(double(D.Wide)*.5+.2,S.Front*.5-.1);
        const auto Soil=[&](double Far) { const FVector2D P=Foot+Away*Far; const double Land=Terrain(P.X,P.Y); return InCityZone(P.X,P.Y)?FMath::Max(Land,Ground+island::wijk::Level(P.X,P.Y)+island::wijk::WalkTop):Land; };
        if(Z-Soil(.6)<.10) continue;
        for(int n=0;n<11;n++) {
            const double Top=Z-.165*(n+1),Far=.15+.30*n;
            const double Low=Soil(Far+.15);
            if(Top<Low+.05) break;
            const double In=n?0.:.15;                       // the highest one goes on under the sill: no slit to fall into
            const FVector2D C=Foot+Away*(Far-In); const double Thick=FMath::Max(.3,Top-Low+.35);
            Put(Box,n%2?0xb3aa9b:0xbcb4a5,{C.X,C.Y,Top-Thick*.5},{.31+2.*In,Half*2.,Thick},FRotator(0.,FMath::RadiansToDegrees(A),0.));
            Bar(C.X,C.Y,.155+In,Half,A,Top,Top-Thick); Pawn->Game.walls.back().deck=true;
        }
    }
    // In a town a line may hang from here to the house on the other side (IslandLines.inl): as high as the wall behind the front goes up.
    if(!bDry && InCityZone(Front.X,Front.Y)) {
        float Wall_=0.f; for(int k=0;k<S.NumBoxes;k++) { const FBox3& B=S.Boxes[k]; if(!B.bDeck && B.Low<=0.f && B.X0<-.2f*S.Front && B.X1>.2f*S.Front && B.Y0<-1.f && B.Y1>-1.2f) Wall_=FMath::Max(Wall_,B.Top); }
        LineFronts.push_back({Front.X,Front.Y,Z,Yaw,S.Front*.5,Z+Wall_,bWestern});
        FlankOf(S.Id,Front,Yaw,Z);
    }
    if(!bDry) { GevelMoves(S,Front,Yaw,Z); GevelBells(S,Front,Yaw,Z); GevelHalls(S,Front,Yaw,Z); }
    return true;
}

// Its front doors: every leaf is a copy in one batch, in the colour the model gave it. Behind it is a little hall.
void FIslandBuilder::GevelBells(const gevel::FShape& S,const FVector2D& Front,double Yaw,double Z)
{
    auto& Life=Pawn->Gevel;
    const double H=FMath::RadiansToDegrees(Yaw);
    const FVector2D Out(FMath::Cos(Yaw),FMath::Sin(Yaw)),Side(Out.Y,-Out.X);
    for(int k=0;k<S.NumBells;k++) {
        const gevel::FBell& D=S.Bells[k];
        const FString Id=FString::Printf(TEXT("gevel/Blad%d"),FMath::Clamp(D.Kind,1,5));
        const FStock& Item=Stock(Id);
        auto& B=Life.Bells.AddDefaulted_GetRef();
        const FVector2D P=Front+Side*D.X+Out*D.Y;
        B.At=FVector(P.X,P.Y,Z+D.Z); B.Yaw=Yaw+D.Yaw; B.Wide=D.Wide; B.High=D.High; B.Leaves=FMath::Clamp(D.Leaves,1,2); B.Body=Item.Group; B.Seed=uint32(Life.Bells.Num())*5U+2U;
        const FVector2D Off(FMath::Sin(B.Yaw),-FMath::Cos(B.Yaw));
        for(int n=0;n<B.Leaves;n++) {
            const double E=n?1.:-1.;
            B.Hung[n]=FTransform(FRotator(0.,H-90.+FMath::RadiansToDegrees(D.Yaw)+(n?180.:0.),0.),(B.At+FVector(Off*(E*D.Wide*.5),0.))*100.,FVector(D.Wide/B.Leaves,1.,D.High/2.2));
            if(!Item.Group) continue;
            B.Index[n]=Item.Group->AddInstance(B.Hung[n]);
            const float C[4]={FMath::Pow(D.R,2.2f),FMath::Pow(D.G,2.2f),FMath::Pow(D.B,2.2f),0.f};
            for(int c=0;c<4;c++) Item.Group->SetCustomDataValue(B.Index[n],c,C[c]);
        }
    }
    if(!S.NumBells || Life.Lamps[0]) return;
    // Whoever may come out: one of each, out of sight until somebody rings.
    const auto Doll=[&](const TCHAR* Mesh,const FString& Name) { auto* C=Solo(nullptr,FString(TEXT("gevel/"))+Mesh,{0.,0.,-90.},90.); if(!C) return; C->SetVisibility(false); C->bAffectDistanceFieldLighting=false; C->SetAffectDynamicIndirectLighting(false); Life.Cast.Add(FName(*Name),C); };
    for(const TCHAR* Name:{TEXT("Stofkat"),TEXT("Pinguin"),TEXT("Vlerk"),TEXT("Schuim"),TEXT("Eend"),TEXT("Spook"),TEXT("Slurftip"),TEXT("Ballonnen"),TEXT("Oog"),TEXT("Ooglid"),TEXT("Oogvel"),TEXT("Deurmuur"),TEXT("Blad1"),TEXT("Blad3"),TEXT("Muis"),TEXT("Teckelkop"),TEXT("Teckelkont"),TEXT("Yeti"),TEXT("Yetiarm")}) Doll(Name,Name);
    Doll(TEXT("Vlerk"),TEXT("Vlerk2")); Doll(TEXT("Ooglid"),TEXT("Ooglid2")); Doll(TEXT("Deurmuur"),TEXT("Deurmuur2"));
    for(int k=0;k<14;k++) Doll(TEXT("Slurf"),FString::Printf(TEXT("Slurf%d"),k));
    for(int k=0;k<13;k++) Doll(TEXT("Teckellijf"),FString::Printf(TEXT("Teckellijf%d"),k));
    for(int k=0;k<7;k++) Doll(TEXT("Kuiken"),FString::Printf(TEXT("Kuiken%d"),k));
    for(int k=0;k<8;k++) Doll(TEXT("Poot"),FString::Printf(TEXT("Poot%d"),k));
    if(const FStock& Ball=Stock(TEXT("gevel/Bal"));Ball.Group) {
        Life.Balls=Ball.Group; Life.Balls->SetHasPerInstancePrevTransforms(true); Life.Balls->SetVisibility(false); Life.Balls->bAffectDistanceFieldLighting=false;
        for(int k=0;k<int(UE_ARRAY_COUNT(Life.Ball));k++) Life.Balls->AddInstance(FTransform(FQuat::Identity,FVector(0.,0.,-9000.),FVector(.001)));
    }
    for(auto*& Lamp:Life.Lamps) {
        Lamp=NewObject<UPointLightComponent>(Pawn); Lamp->SetupAttachment(Pawn->GetRootComponent()); Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->IntensityUnits=ELightUnits::Candelas; Lamp->Intensity=0.f; Lamp->AttenuationRadius=520.f; Lamp->SourceRadius=14.f; Lamp->CastShadows=false; Lamp->RegisterComponent(); Lamp->SetVisibility(false);
    }
}

// Its halls: sliding doors, and what wakes up inside.
void FIslandBuilder::GevelHalls(const gevel::FShape& S,const FVector2D& Front,double Yaw,double Z)
{
    auto& Life=Pawn->Gevel;
    const FVector2D Out(FMath::Cos(Yaw),FMath::Sin(Yaw)),Side(Out.Y,-Out.X);
    for(int k=0;k<S.NumHalls;k++) {
        const gevel::FHall& D=S.Halls[k];
        if(D.Kind==1) continue;                              // a room that is always open, with nothing that moves; 5 and 6 are the police and the hospital
        const FVector2D P=Front+Side*D.X+Out*D.Y; const FVector At(P.X,P.Y,Z+D.Z); const double Look=Yaw+D.Yaw,Turned=FMath::RadiansToDegrees(Look);
        const FVector2D Off(FMath::Sin(Look),-FMath::Cos(Look)),Way(FMath::Cos(Look),FMath::Sin(Look));
        if(D.Kind==0 || D.Kind==3) {
            auto& L=Life.Leaves.AddDefaulted_GetRef();
            L.At=At+FVector(Way*(D.Kind==3?.41:0.),0.); L.Yaw=Look; L.Half=D.Door*.25; L.Reach=3.4; L.House=FName(S.Id);
            for(int n=0;n<2;n++) {
                L.Leaf[n]=Solo(nullptr,TEXT("gevel/Schuif"),L.At+FVector(Off*((n?1.:-1.)*L.Half),0.),Turned);
                if(L.Leaf[n]) { L.Leaf[n]->SetRelativeScale3D(FVector(L.Half/.95,1.,1.)); Cast<UStaticMeshComponent>(L.Leaf[n])->SetCullDistance(14000.f); }
            }
        }
        auto& H=Life.Halls.AddDefaulted_GetRef();
        const double B=D.Wide+.3;                            // the same sums as lobby() in torens.py
        H.At=At; H.Yaw=Look; H.Wide=D.Wide; H.Deep=D.Deep; H.High=D.High; H.Key=Life.Halls.Num(); H.Kind=D.Kind;
        H.BoxX=-FMath::Max(1.55,FMath::Min(2.2,B*.5-.85)); H.SofaX=FMath::Max(1.95,FMath::Min(2.5,B*.5-1.15));
        // The big rooms (zalen.py): what moves in them. Places from the middle of the door, x to the right, y out of the house.
        const auto Fit=[&](const TCHAR* Mesh,double X,double Y,double Up,const FVector& Size=FVector(1.)) {
            auto* C=Solo(nullptr,FString(TEXT("gevel/Zaal"))+Mesh,At+FVector(Off*X+Way*Y,Up),Turned);
            if(C) { C->SetRelativeScale3D(Size); C->SetCullDistance(9000.f); C->bAffectDistanceFieldLighting=false; }
            H.Parts.Add(C);
        };
        if(D.Kind==2) for(int n=0;n<12;n++) { Fit(TEXT("Boekvleugel"),-3.6,-5.2,1.); if(H.Parts.Last()) H.Parts.Last()->SetVisibility(false); }
        else if(D.Kind==3) {
            Fit(TEXT("Beerkop"),5.4,-7.,1.62); Fit(TEXT("Beerarm"),6.24,-6.95,1.52); Fit(TEXT("Trein"),0.,-9.3,2.55);
            for(int n=0;n<4;n++) {
                Fit(TEXT("Wagon"),0.,-9.3,2.55);
                static const FLinearColor Tint[4]={{.9f,.16f,.08f},{.10f,.36f,.80f},{.18f,.60f,.16f},{.95f,.42f,.04f}};
                if(auto* C=Cast<UStaticMeshComponent>(H.Parts.Last())) { C->SetCustomPrimitiveDataFloat(0,Tint[n].R); C->SetCustomPrimitiveDataFloat(1,Tint[n].G); C->SetCustomPrimitiveDataFloat(2,Tint[n].B); }
            }
        } else if(D.Kind==4) for(int n=0;n<8;n++) Fit(TEXT("Orgelpijp"),(n-3.5)*.62,-23.,1.9,FVector(1.45,1.45,1.25+.95*FMath::Abs(n-3.5)/3.5));
    }
    if(Life.Tiles.Num() || !Life.Halls.Num()) return;
    static const int Tints[]={0xff4b3e,0xff9a2e,0xffd92e,0x5fd35a,0x35c4c0,0x4a8cff,0x9a62e8,0xff6fb0};
    for(int k=0;k<8;k++) {
        auto* Tile=Moving(nullptr,Box,Tints[k],{0.,0.,-90.},{1.84,.34,.02},FRotator::ZeroRotator,false);
        Tile->SetCastShadow(false); Tile->SetVisibility(false); Tile->SetCullDistance(6000.f); Tile->SetAffectDynamicIndirectLighting(false);
        Life.Tiles.Add(Tile); Life.TileTill.Add(-1.);
    }
}

// Its moving parts: doors, hands of clocks, a lift with a glass cage, slides, the head of the dinosaur, the window cleaner.
void FIslandBuilder::GevelMoves(const gevel::FShape& S,const FVector2D& Front,double Yaw,double Z)
{
    using namespace gevel;
    const FString Id=S.Id;
    auto& G=Pawn->Game; auto& Life=Pawn->Gevel;
    const double H=FMath::RadiansToDegrees(Yaw);
    const FVector2D Out(FMath::Cos(Yaw),FMath::Sin(Yaw)),Side(Out.Y,-Out.X);
    const auto At=[&](double X,double Y,double Up) { const FVector2D P=Front+Side*X+Out*Y; return FVector(P.X,P.Y,Z+Up); };
    const auto On=[&](const FSpot& P) { return At(P.X,P.Y,P.Z); };
    const auto Hold=[&](double X0,double X1,double Y0,double Y1,double Top,double Low,bool bDeck) {
        const FVector C=At((X0+X1)*.5,(Y0+Y1)*.5,0.);
        Bar(C.X,C.Y,(Y1-Y0)*.5,(X1-X0)*.5,Yaw,Z+Top,Z+Low); G.walls.back().deck=bDeck;
        return int(G.walls.size())-1;
    };
    // What stands on this roof and before this door is asked by name (IslandPlay.inl, IslandWonders.cpp).
    if(S.Roof[3]>0.f) Life.Roofs.Add(FName(*Id),FVector4(FVector(At(S.Roof[0],S.Roof[1],S.Roof[2])),S.Roof[3]));
    // ---- Clocks: 0 looks at the street, 1 to the right, 2 to the back, 3 to the left.
    for(int k=0;k<4;k++) if(const FSpot* P=SpotOf(S,*FString::Printf(TEXT("Klok%d"),k))) {
        const double Look=H+(k==1?-90.:k==2?180.:k==3?90.:0.),Big=Id==TEXT("Stadhuis")?1.95:1.25;
        auto& Dial=Pawn->Town.Dials.AddDefaulted_GetRef(); Dial.At=On(*P); Dial.Yaw=Look;
        for(int n=0;n<2;n++) {
            auto* Pin=Part<USceneComponent>(); Dial.Hand[n]=Pin;
            Pin->SetRelativeLocation((Dial.At+FRotator(0.,Look,0.).RotateVector({.09+n*.05,0.,0.}))*100.); Pin->SetRelativeRotation(FRotator(0.,Look,0.));
            if(auto* Hand=Solo(Pin,n?TEXT("gevel/WijzerMin"):TEXT("gevel/WijzerUur"),FVector::ZeroVector,0.,Big)) Hand->SetCullDistance(45000.f);
        }
    }
    // ---- Doors.
    const auto Door=[&](const FSpot& P,bool bUp,double Half,double Reach) -> AIslandPilot::FGevel::FLeaf& {
        auto& D=Life.Leaves.AddDefaulted_GetRef();
        D.At=On(P); D.Yaw=Yaw; D.Half=Half; D.Reach=Reach; D.bUp=bUp; D.House=FName(*Id);
        for(int n=0;n<(bUp?1:2);n++) {
            D.Leaf[n]=Solo(nullptr,bUp?TEXT("gevel/Branddeur"):TEXT("gevel/Schuif"),D.At+FVector(Side*(bUp?0.:(n?1.:-1.)*Half),0.),H);
            if(D.Leaf[n]) Cast<UStaticMeshComponent>(D.Leaf[n])->SetCullDistance(bUp?60000.f:18000.f);
        }
        return D;
    };
    for(int k=0;k<3;k++) if(const FSpot* P=SpotOf(S,*FString::Printf(TEXT("Deur%d"),k))) {
        auto& D=Door(*P,true,3.72,13.); D.Nth=k; D.Top=Z+5.7;
        D.Block=Hold(P->X-3.75,P->X+3.75,P->Y-.12,P->Y+.12,5.7,-.5,false);
    }
    if(const FSpot* P=SpotOf(S,TEXT("Schuif"))) Door(*P,false,.95,6.);
    // ---- The figures of the town hall, on its balcony.
    if(const FSpot* P=SpotOf(S,TEXT("Pop"))) {
        auto& C=Life.Chimes.AddDefaulted_GetRef(); C.At=On(*P); C.Yaw=H-90.; C.Stand=At(0.,8.,0.);
        C.Board=Solo(nullptr,TEXT("gevel/Poppen"),C.At,H);
        if(C.Board) Cast<UStaticMeshComponent>(C.Board)->SetCullDistance(30000.f);
    }
    // ---- The dinosaur that looks out of the museum.
    if(const FSpot* P=SpotOf(S,TEXT("RexNek"))) {
        auto& R=Life.Rexes.AddDefaulted_GetRef(); R.At=On(*P); R.Yaw=Yaw;
        R.Head=Solo(nullptr,TEXT("gevel/RexKop"),R.At,H); R.Jaw=R.Head?Solo(R.Head,TEXT("gevel/RexKaak"),{0.,0.,-.15},90.):nullptr;
        for(auto* C:{R.Head,R.Jaw}) if(C) Cast<UStaticMeshComponent>(C)->SetCullDistance(60000.f);
    }
    if(const FSpot* P=SpotOf(S,TEXT("Popcorn"))) { auto& B=Life.Pops.AddDefaulted_GetRef(); B.At=On(*P); B.Out=Out; }
    if(const FSpot* P=SpotOf(S,TEXT("Bel"))) { auto& B=Life.Schools.AddDefaulted_GetRef(); B.At=On(*P); B.Stand=At(0.,4.,0.); }
    // ---- The loudspeakers of the radio, and the funnel of the steamer.
    if(const FSpot *One=SpotOf(S,TEXT("Konus0")),*Two=SpotOf(S,TEXT("Konus1")); One && Two) {
        auto& R=Life.Radios.AddDefaulted_GetRef(); R.Yaw=Yaw; R.At=(On(*One)+On(*Two))*.5; R.Stand=At(0.,6.,0.);
        for(int n=0;n<2;n++) { R.Rest[n]=On(n?*Two:*One); R.Cone[n]=Solo(nullptr,TEXT("gevel/Konus"),R.Rest[n],H); if(R.Cone[n]) Cast<UStaticMeshComponent>(R.Cone[n])->SetCullDistance(60000.f); }
    }
    if(const FSpot* P=SpotOf(S,TEXT("Toeter"))) { auto& B=Life.Steams.AddDefaulted_GetRef(); B.At=On(*P); B.Stand=At(0.,5.,0.); }
    // ---- The robot that waves, and the birthday cake that plays.
    if(const FSpot* P=SpotOf(S,TEXT("RobotArm"))) {
        auto& R=Life.Robots.AddDefaulted_GetRef(); R.Yaw=Yaw; R.At=On(*P); R.Stand=At(0.,7.,0.); R.Arm=Solo(nullptr,TEXT("gevel/RobotArm"),R.At,H);
        if(R.Arm) { R.Arm->SetCullDistance(90000.f); R.Arm->bAffectDistanceFieldLighting=false; }
    }
    if(const FSpot* P=SpotOf(S,TEXT("Kaarsen"))) { auto& C=Life.Cakes.AddDefaulted_GetRef(); C.At=On(*P); C.Stand=At(0.,7.,0.); C.Yaw=Yaw; }
    if(const int What=Id==TEXT("Aqua")?0:Id==TEXT("Kaas")?1:Id==TEXT("Blokken")?2:-1; What>=0) { auto& L=Life.Lively.AddDefaulted_GetRef(); L.At=At(0.,0.,0.); L.Yaw=Yaw; L.What=What; }
    // ---- The window cleaner: he goes up and down the front, and waves to who comes near.
    const auto Cleaner=[&](double X,double Y,double Low,double High) {
        auto& C=Life.Cleaners.AddDefaulted_GetRef(); C.At=At(X,Y,0.); C.Yaw=Yaw; C.Low=Low; C.High=High; C.Now=Low+(High-Low)*.35;
        C.Cradle=Solo(nullptr,TEXT("gevel/Bak"),C.At+FVector(0.,0.,C.Now),H); if(!C.Cradle) return;
        C.Arm=Solo(C.Cradle,TEXT("gevel/Zwaaiarm"),{-.25,.75,1.45},90.);
        for(auto* Each:{C.Cradle,C.Arm}) if(Each) Cast<UStaticMeshComponent>(Each)->SetCullDistance(26000.f);
        for(double E:{-1.,1.}) { const FVector P=At(X+E*1.66,Y+.75,(High+Low+7.4)*.5); Put(Box,0x3a4148,P,{.035,.035,High-Low+4.6},FRotator(0.,H,0.)); }   // not below his lowest place: there they hung loose before the shop door
        for(double E:{-1.,1.}) Put(Box,0xffd23f,At(X+E*1.66,Y+.1,High+6.),{1.5,.16,.16},FRotator(0.,H,0.));
    };
    if(Id==TEXT("Vin")) Cleaner(-8.2,.45,3.2,24.);
    else if(Id==TEXT("Deco")) Cleaner(5.4,.55,6.4,14.);
    // ---- Slides: from the roof down to the street. They sound like the one in the playground.
    {
        Chute R{"speeltuin",{},{},8.5,false,false};
        double Far=0.;
        for(int k=0;k<S.NumSpots;k++) if(FString(S.Spots[k].Id).StartsWith(TEXT("Glij"))) {
            const FVector P=On(S.Spots[k]); const Waypoint W{P.X,P.Y,P.Z};
            if(R.line.size()) { const Waypoint& L=R.line.back(); Far+=FMath::Sqrt(FMath::Square(W.x-L.x)+FMath::Square(W.y-L.y)+FMath::Square(W.z-L.z)); }
            R.line.push_back(W); R.far.push_back(Far);
        }
        if(R.line.size()>2) { UE_LOG(LogTemp,Display,TEXT("GEVEL_SLIDE %s %.1f %.1f %.1f to %.1f %.1f %.1f, %.0f m"),*Id,R.line.front().x,R.line.front().y,R.line.front().z,R.line.back().x,R.line.back().y,R.line.back().z,Far); G.chutes.push_back(std::move(R)); }
    }
    // ---- A glass lift on the front.
    const FSpot *Below=SpotOf(S,TEXT("Lift")),*Above=SpotOf(S,TEXT("LiftBoven"));
    if(Below && Above && Life.Lifts<int(UE_ARRAY_COUNT(LiftNames))) {
        const char* Called=LiftNames[Life.Lifts++];
        const double Up=Above->Z-Below->Z; const FVector P=On(*Below);
        auto* Cage=Part<USceneComponent>(); Cage->SetRelativeLocation(P*100.);
        if(auto* Glass=Solo(Cage,TEXT("gevel/Liftkooi"),FVector::ZeroVector,H)) { Glass->SetCullDistance(90000.f); Glass->SetRelativeScale3D(FVector(.997)); }      // free of the wall it rises along
        Chute R{Called,{{P.X,P.Y,P.Z},{P.X,P.Y,P.Z+Up+.02}},{0.,Up},Up>60.?13.:5.,true,false}; G.chutes.push_back(std::move(R));
        auto& New=Pawn->Town.Cages.AddDefaulted_GetRef(); New.Body=Cage; New.Lift=FName(Called); New.At=P; New.Up=Up;
        // Up there he steps out on a floor, with a rail on the side of the street.
        const double X=Above->X,Y=Above->Y,Top=Above->Z;
        Hold(X-1.45,X+1.45,Y-1.6,Y+1.4,Top,Top-.3,true);
        Hold(X-1.5,X+1.5,Y+1.36,Y+1.5,Top+1.15,Top-.2,false);
        for(double E:{-1.,1.}) Hold(X+E*1.52-.07,X+E*1.52+.07,Y-1.5,Y+1.5,Top+1.15,Top-.2,false);
        UE_LOG(LogTemp,Display,TEXT("GEVEL_LIFT %s %.1f %.1f %.1f up %.1f"),*Id,P.X,P.Y,P.Z,Up);
    }
    if(Id==TEXT("Naald") && Above) {
        // The rail round the deck, open where the gangway comes and at the two gates of the long zip line (IslandKabel.h).
        std::vector<Waypoint> Line;
        const FVector2D M(0.,-14.7);
        for(int k=0;k<=48;k++) {
            const double A=PI*.5+.57+(TWO_PI-1.14)*k/48.;
            const FVector P=At(M.X+7.3*FMath::Cos(A),M.Y+7.3*FMath::Sin(A),Above->Z); Line.push_back({P.X,P.Y,P.Z});
        }
        WallAlong(G.walls,Line,.10,1.15,.4);
        for(double E:{-1.,1.}) Hold(E*1.58-.07,E*1.58+.07,-7.6,-.4,Above->Z+1.15,Above->Z-.2,false);
    }
}
