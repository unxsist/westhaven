// The bare side walls of the houses in the towns, dressed when everything stands (IslandFlank.h says how; the models are gevel/Flank..., made by
// Tools/gevel/flank.py). `-FlankKaal`: without them, to see and to measure the difference.
#include "IslandGevelBlind.inl"

// What of this building is bare wall, by its own table (Tools/gevel/blind.py looked at the model from all four sides).
void FIslandBuilder::FlankOf(const TCHAR* Id,const FVector2D& Front,double Yaw,double Z)
{
    const FVector2D Out(FMath::Cos(Yaw),FMath::Sin(Yaw)),Side(Out.Y,-Out.X);
    for(const gevel::FBlindOf& Of:gevel::Blinds) {
        if(FCString::Strcmp(Of.Id,Id)) continue;
        for(int k=0;k<Of.Many;k++) {
            const gevel::FBlind& B=Of.At[k]; const double Mid=(B.U0+B.U1)*.5;
            // Side 0 is the front, 1 the one on the right, 2 the back, 3 the one on the left; U goes to the right of whoever stands before that side.
            const FVector2D Local=B.Side==0?FVector2D(Mid,B.Out):B.Side==1?FVector2D(B.Out,-Mid):B.Side==2?FVector2D(-Mid,-B.Out):FVector2D(-B.Out,Mid);
            const FVector2D P=Front+Side*Local.X+Out*Local.Y;
            FlankWalls.push_back({P.X,P.Y,Yaw+(B.Side==1?-HALF_PI:B.Side==2?PI:B.Side==3?HALF_PI:0.),(B.U1-B.U0)*.5,Z+B.Z0,Z+B.Z1,Z,bWestern});
        }
        return;
    }
}

void FIslandBuilder::Flanks()
{
    namespace fl=island::flank;
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("FlankKaal"));
    if(bBare || bDry || FlankWalls.empty()) return;
    // What stands where: everything with a wall, in squares of eight metres.
    TMap<FIntPoint,TArray<int32>> Grid; const auto& Walls_=Pawn->Game.walls;
    TSet<FIntPoint> Near; for(const fl::Wall& W:FlankWalls) for(int X=-2;X<=2;X++) for(int Y=-2;Y<=2;Y++) Near.Add(FIntPoint(FMath::FloorToInt(W.x/64.)+X,FMath::FloorToInt(W.y/64.)+Y));      // only what is near one of them
    for(int32 k=0;k<int32(Walls_.size());k++) {
        const Block& B=Walls_[size_t(k)]; const double R=FMath::Sqrt(B.halfX*B.halfX+B.halfY*B.halfY); if(R<.45 || R>90. || !Near.Contains(FIntPoint(FMath::FloorToInt(B.x/64.),FMath::FloorToInt(B.y/64.)))) continue;
        for(int X=FMath::FloorToInt((B.x-R)/8.);X<=FMath::FloorToInt((B.x+R)/8.);X++) for(int Y=FMath::FloorToInt((B.y-R)/8.);Y<=FMath::FloorToInt((B.y+R)/8.);Y++) Grid.FindOrAdd(FIntPoint(X,Y)).Add(k);
    }
    const auto Solid=[&](double X,double Y,double Up) {
        const TArray<int32>* Here=Grid.Find(FIntPoint(FMath::FloorToInt(X/8.),FMath::FloorToInt(Y/8.))); if(!Here) return false;
        for(int32 k:*Here) { const Block& B=Walls_[size_t(k)]; if(Up<B.top && Up>B.low && B.Away(X,Y)<0.) return true; }
        return false; };
    const auto Soil=[&](double X,double Y) { return InCityZone(X,Y)?Ground+island::wijk::Level(X,Y)+island::wijk::WalkTop:Terrain(X,Y); };
    fl::Sum Sum; const auto Pieces=fl::Dress(FlankWalls,Solid,Soil,&Sum);
    for(const fl::Piece& P:Pieces) {
        const FStock& Item=Stock(FString(TEXT("gevel/Flank"))+UTF8_TO_TCHAR(fl::Names[P.what])); if(!Item.Group) continue;
        const FVector2D Out(FMath::Cos(P.yaw),FMath::Sin(P.yaw)); const bool bArt=P.what>=fl::Walvis;
        if(!Item.Group->GetInstanceCount() && !bArt) Item.Group->SetCullDistances(P.what>=fl::Pijp?14000:60000,P.what>=fl::Pijp?17000:70000);      // from his runway the town lies 300 to 600 m away: a wall without its windows is a box
        const int32 Index=Item.Group->AddInstance(FTransform(FRotator(0.,FMath::RadiansToDegrees(P.yaw)-90.,0.),FVector(P.x+Out.X*.004,P.y+Out.Y*.004,P.z)*100.,FVector(P.scale)));
        Item.Group->SetCustomDataValue(Index,0,-1.f); Item.Group->SetCustomDataValue(Index,1,-1.f);
        if(bArt) {                                         // what it does stands in IslandGevel.cpp; here only where on the wall its mouth is
            static const double Mouth[][2]={{-1.5,5.3},{-1.45,8.9},{0.,3.3},{0.,3.6},{-2.2,1.2},{-2.1,4.9},{-.1,1.2},{-3.6,3.3}};
            const double* M=Mouth[P.what-fl::Walvis]; const FVector2D Right(Out.Y,-Out.X); auto& New=Pawn->Gevel.Paints.AddDefaulted_GetRef();
            New.At=FVector(P.x+Right.X*M[0]*P.scale+Out.X*.35,P.y+Right.Y*M[0]*P.scale+Out.Y*.35,P.z+M[1]*P.scale); New.Out=Out; New.Yaw=P.yaw; New.Size=P.scale; New.What=P.what-fl::Walvis;
            const FVector2D Foot=FVector2D(P.x,P.y)+Out*4.; New.Stand=FVector(Foot.X,Foot.Y,Soil(Foot.X,Foot.Y));
        }
        // A balcony carries him, and he does not walk through the barrel.
        if(P.what==fl::Balkon1 || P.what==fl::Balkon2) { Bar(P.x+Out.X*.48,P.y+Out.Y*.48,.47,1.15,P.yaw,P.z+.10,P.z-.06); Pawn->Game.walls.back().deck=true; }
        else if(P.what==fl::PijpTon) Bar(P.x+Out.X*.36,P.y+Out.Y*.36,.30,.30,P.yaw,P.z+.92);
    }
    UE_LOG(LogTemp,Display,TEXT("FLANKEN %d walls told, %d seen, %.0f m2 bare, %.0f m2 dressed: %d pieces, %d paintings, %d windows"),int(FlankWalls.size()),Sum.walls,Sum.bare,Sum.dressed,int(Pieces.size()),Sum.paintings,Sum.windows);
}
