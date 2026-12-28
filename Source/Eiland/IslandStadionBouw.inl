// What came to the stadium in round six: the players' tunnel under the north stand with the hall, the dressing room and the cup room behind it, the
// ring of light above the roofs, the moving boards, and the fan square with its stalls, turnstiles and the coach of the team. The pieces
// come from Tools/stadion/bouw.py; the numbers here are those of that script. What moves in them is in IslandStadionHuis.cpp.
#include "IslandStadionShow.h"
namespace stadionbouw
{
constexpr const TCHAR* Kit=TEXT("Stadion");
constexpr double MuralX=at::SX(689.), MuralY=44.28, MuralZ=5.;             // the paintings on the blind sides of the front (Tools/stadion/plein.py)
constexpr double Front=41.5;                                       // where the stands begin
constexpr double Half=2.1, Gate=1.6, Y0=12.1, Y1=22.2, Far=14.6, High=3.6, FloorZ=.172, Door0=15.2, Door1=18.;       // as in bouw.py
}

// The solid mass of the north stand, hollow where he can walk: `a` along the stand to the west of the middle, `d` away from the pitch.
bool FIslandBuilder::StadiumHall()
{
    using namespace stadionbouw;
    if(!KitMesh(Kit,TEXT("Tunnel"),true) || !KitMesh(Kit,TEXT("Binnen"),true)) return false;
    const double X=PitchX, G=Ground;
    auto& Walls=Pawn->Game.walls;
    const auto Mass=[&](double A0,double A1,double D0,double D1,double Low,double Top,bool bDeck=false) {
        Block B{X-(A0+A1)*.5,-Front-(D0+D1)*.5,FMath::Abs(A1-A0)*.5,(D1-D0)*.5,Top,Low}; B.deck=bDeck; Walls.push_back(B);
    };
    constexpr double Deep=-99., Sky=24.;
    Mark(X,-53.,66.2,12.7,0.,3);
    for(double S:{-1.,1.}) {
        const auto Side=[&](double A0,double A1,double D0,double D1,double Low,double Top) { Mass(FMath::Min(S*A0,S*A1),FMath::Max(S*A0,S*A1),D0,D1,Low,Top); };
        Side(Far+.2,65.,.5,22.5,Deep,G+5.); Side(Far+.2,65.,0.,23.,Deep,Sky);                       // the stand as it always was
        Side(Half,Far+.2,0.,Y0+.15,Deep,Sky);                                                       // the lower seats beside the tunnel
        Side(Half,Half+.72,-.36,.2,Deep,G+4.8);                                                     // the feet of the arch
        Side(0.,Far+.2,Y0,23.,G+High,Sky);                                                          // above the rooms
        Side(Half,Half+.3,Y0,Door0,Deep,Sky); Side(Half,Half+.3,Door1,Y1,Deep,Sky); Side(Half,Half+.3,Door0,Door1,G+2.75,Sky);
        Side(Far,Far+.2,Y0,23.,Deep,Sky);
        Side(Half,Far+.2,Y1-.15,23.,Deep,Sky); Side(Gate,Half,Y1-.15,23.,Deep,Sky);
    }
    Mass(-Half,Half,7.95,Y0+.1,G+3.2,Sky); Mass(-Gate,Gate,Y1-.15,23.,G+3.05,Sky);
    Mass(-Half,Half,.45,Y0+.1,-9.,G+FloorZ,true); Mass(-Far,Far,Y0,Y1,-9.,G+FloorZ,true); Mass(-Gate,Gate,Y1-.2,22.98,-9.,G+FloorZ,true);
    // The furniture: the places along the walls, the table, the balls; the cabinet, the pillar and the two cases.
    Mass(Half+.3,Far,Y1-.85,Y1,Deep,G+2.75); Mass(Far-.78,Far,13.8,16.6,Deep,G+2.75); Mass(7.4,9.6,13.78,14.62,Deep,G+.95);
    Mass(-Far+.2,-Half-.4,Y1-.82,Y1,Deep,G+3.3); Mass(-9.15,-7.85,15.95,17.25,Deep,G+1.2);
    for(double D:{13.7,19.6}) Mass(-3.46,-2.58,D-.44,D+.44,Deep,G+1.55);

    Plek6(TEXT("Tunnel"),{X,-Front,G},180.);
    if(!Pawn->Grounds) Pawn->Grounds=MakeShared<FStadionShow>(*Pawn);
    auto& Huis=Pawn->Grounds->Huis;
    Huis.Inside=KitPiece(nullptr,Kit,TEXT("Binnen"),{X,-Front,G},180.);
    if(Huis.Inside) { Huis.Inside->SetCullDistance(9000.f); Huis.Inside->SetCastShadow(false); Huis.Inside->SetCustomPrimitiveDataFloat(7,0.f); }
    const auto At=[&](double A,double D,double Z) { return FVector(X-A,-Front-D,G+Z); };
    // The pictures of the evenings on the wall of the tunnel, and the lever at its mouth.
    if(auto* Board=KitPiece(nullptr,Kit,TEXT("Keuze"),At(-Half+.03,10.05,.95),90.)) { Board->SetCastShadow(false); Board->SetCullDistance(16000.f); Huis.Choice=PlekSkin(Board,TEXT("keus")); }
    Huis.LeverAt=At(-1.62,7.55,FloorZ);
    KitPiece(nullptr,Kit,TEXT("HendelVoet"),Huis.LeverAt,90.);
    Huis.Lever=KitPiece(nullptr,Kit,TEXT("Hendel"),Huis.LeverAt+FVector(0.,0.,.92),90.);
    Mass(-2.0,-1.24,7.17,7.93,Deep,G+1.2);
    auto& Spots=Pawn->Game.spots;
    Spots.push_back({"stadion_hendel",X+.95,-Front-7.55,G+FloorZ,0.,1.35});
    Spots.push_back({"stadion_nummer",X-8.5,-Front-20.4,G+FloorZ,-UE_DOUBLE_PI*.5,1.6});
    Spots.push_back({"stadion_beker",X+8.5,-Front-15.2,G+FloorZ,-UE_DOUBLE_PI*.5,1.7});
    // Three busts beside the arch: his own shirt, the gloves, the shirt of the others.
    static const char* const Puts[]={"stadion_hemd","stadion_handschoen","stadion_ander"};
    for(int k=0;k<3;k++) {
        const double Px=X+3.95+k*1.15, Py=-Front+1.05;
        KitPiece(nullptr,Kit,*FString::Printf(TEXT("Pop%d"),k),{Px,Py,G+.16},0.);
        Huis.PopAt[k]=FVector(Px,Py,G+.16);
        Walls.push_back({Px,Py,.30,.30,G+1.7});
        Spots.push_back({Puts[k],Px,Py+1.0,G,-UE_DOUBLE_PI*.5,.85});
    }
    // The big drum of the supporters, before the stand on the other side: he looks over it at all of them (IslandTrom.h, AnimatePubliek).
    {
        auto& Fans=Pawn->Grounds->Volk; Fans.DrumAt=FVector(Stadion::TromX,Stadion::TromY,G+.16);
        Fans.Drum=KitPiece(nullptr,Kit,TEXT("Trom"),Fans.DrumAt,180.);
        if(Fans.Drum) {
            Walls.push_back({Stadion::TromX,Stadion::TromY,Stadion::TromR,Stadion::TromR,G+.80});
            Spots.push_back({"stadion_trommel",Stadion::TromX,Stadion::TromY-1.35,G+.16,UE_DOUBLE_PI*.5,1.15});
        }
    }
    // The television camera: beside the goal under the big screen, so that he sees himself above it.
    {
        auto& Tv=Pawn->Grounds->Tv; Tv.At=FVector(X+57.9,11.5,G+.16);
        if(KitPiece(nullptr,Kit,TEXT("TvPoot"),Tv.At,0.)) { Tv.Head=KitPiece(nullptr,Kit,TEXT("TvCamera"),Tv.At+FVector(0.,0.,1.02),180.); Walls.push_back({Tv.At.X,Tv.At.Y,.36,.36,G+1.45}); }
    }
    // The lamps inside: they burn when he is near (IslandStadionHuis.cpp).
    Huis.Lamps={{At(0.,10.,2.8),6.f,20.f},{At(0.,17.5,3.),8.f,32.f},{At(5.6,16.2,3.1),11.f,46.f},{At(11.2,17.2,3.1),11.f,46.f},{At(-5.6,17.2,3.1),11.f,40.f},{At(-11.2,17.2,3.1),11.f,40.f}};
    // Where his cups stand: six bays of three on four shelves, the row at the height of his eyes first.
    static const double Shelf[]={1.22,1.82,.62,2.42};
    for(double Z:Shelf) for(int i=0;i<18;i++) { const int k=(i%2?-(i+1)/2:i/2)+8; const double A=-Far+.3+(k+.5)*(Far-Half-.9)/18.; Huis.Shelves.Add(At(A,Y1-.42,Z)); }
    Huis.Pillar=At(-8.5,16.6,FloorZ+1.03);
    Huis.Cups=KitRow(Kit,TEXT("Beker"),70.f);
    if(Huis.Cups) Huis.Cups->SetCastShadow(false);
    Huis.Hook=Huis.Inside?PlekSkin(Huis.Inside,TEXT("hem")):nullptr;
    return true;
}

void FIslandBuilder::Plek6(const TCHAR* Name,const FVector& At,double Heading,float Cull,bool bShadow)
{
    UInstancedStaticMeshComponent*& Row=PlekRows.FindOrAdd(FString(TEXT("Stadion_"))+Name);
    if(!Row) { Row=KitRow(stadionbouw::Kit,Name,Cull); if(Row) Row->SetCastShadow(bShadow); }
    if(Row) Row->AddInstance(FTransform(FRotator(0.,Heading,0.),At*100.));
}

void FIslandBuilder::StadiumSquare()
{
    using namespace stadionbouw;
    const double X=PitchX, G=Ground;
    if(!KitMesh(Kit,TEXT("Halo"),true)) return;
    if(!Pawn->Grounds) Pawn->Grounds=MakeShared<FStadionShow>(*Pawn);
    auto& Huis=Pawn->Grounds->Huis;
    // ---- Lamps along the pitch and above the roofs.
    if(auto* Ring=KitPiece(nullptr,Kit,TEXT("Halo"),{X,0.,G},0.)) { Ring->SetCastShadow(false); Ring->SetAffectDynamicIndirectLighting(false); Huis.Boards.Add(PlekSkin(Ring,TEXT("led"))); }
    if(auto* Row=KitRow(Kit,TEXT("Led10"),420.f)) {
        for(double S:{1.,-1.}) for(int j=-6;j<=6;j++) if(S>0. || j) Row->AddInstance(FTransform(FRotator(0.,S>0.?0.:180.,0.),FVector(X+j*10.,S*Front,G)*100.));
        Row->SetCastShadow(false); Huis.Boards.Add(PlekSkin(Row,TEXT("led")));
    }
    if(auto* Row=KitRow(Kit,TEXT("Led11"),420.f)) {
        for(double S:{-1.,1.}) for(int i=0;i<3;i++) Row->AddInstance(FTransform(FRotator(0.,90.,0.),FVector(X-63.5,S*(16.333+i*10.667),G)*100.));
        Row->SetCastShadow(false); Huis.Boards.Add(PlekSkin(Row,TEXT("led")));
    }
    // Four beams into the evening sky from behind the corners.
    for(int i=0;i<4;i++) if(auto* One=KitPiece(nullptr,Kit,TEXT("Straal"),{X+(i%2?69.:-69.),i/2?54.:-54.,G+20.},0.)) {
        One->SetCastShadow(false); One->SetRelativeScale3D(FVector(38.,38.,170.)); One->SetVisibility(false); One->SetBoundsScale(1.2f);
        Huis.Beams.Add(One); Huis.BeamSkins.Add(PlekSkin(One,TEXT("straal")));
    }
    // ---- The pavement all round: wide in front, eleven metres beside the stands.
    const auto Pave=[&](double X0,double X1,double Q0,double Q1) { Put(Box,plekveld::Square,{(X0+X1)*.5,(Q0+Q1)*.5,G-.016},{X1-X0,Q1-Q0,.16}); };
    for(double S:{-1.,1.}) {
        const double Edge=S<0.?78.:75.7;
        const auto Row=[&](double X0,double X1,double Q0,double Q1) { Pave(X0,X1,FMath::Min(S*Q0,S*Q1),FMath::Max(S*Q0,S*Q1)); };
        Row(at::SX(657.),at::SX(681.6),9.3,Edge); Row(at::SX(681.6),X+79.5,64.3,Edge); Row(at::SX(681.6),X-65.,43.8,64.3); Row(X+65.,X+79.5,43.8,64.3); Row(X+79.5,X+88.5,0.,Edge);
        Row(at::SX(681.6),X-66.8,9.3,12.4);                                         // under the gate, on both sides of the lane: there lay bare earth
    }
    // Kerb stones in black and white where it meets a road: there lay a strip of bare earth.
    const auto Kerb=[&](double X0,double Q0,double X1,double Q1) {
        const double Long=FMath::Max(FMath::Abs(X1-X0),FMath::Abs(Q1-Q0)); const int n=FMath::Max(1,FMath::RoundToInt(Long/2.)); const bool bAlong=FMath::Abs(X1-X0)>FMath::Abs(Q1-Q0);
        for(int i=0;i<n;i++) { const double T=(i+.5)/n, Piece=Long/n-.02; Put(Box,i%2?0x1b1e22:0xeceeed,{X0+(X1-X0)*T,Q0+(Q1-Q0)*T,G+.0},bAlong?FVector(Piece,.5,.18):FVector(.7,Piece,.18)); }
    };
    for(double S:{-1.,1.}) {
        const double Edge=S<0.?78.15:75.85;
        Kerb(at::SX(657.),S*9.17,X-66.8,S*9.17); Kerb(at::SX(656.75),S*8.94,at::SX(656.75),S*(Edge-.22)); Kerb(at::SX(656.4),S*Edge,X+79.5,S*Edge);
    }
    // ---- What stands on it.
    auto& Walls=Pawn->Game.walls;
    const auto Stands=[&](const TCHAR* Name,double Px,double Py,double Turn,double Wide,double Deep,double Tall) {
        Plek6(Name,{Px,Py,G+.05},Turn,420.f); if(Wide>0.) Walls.push_back({Px,Py,Wide*.5,Deep*.5,G+Tall});
    };
    Stands(TEXT("Bus"),at::SX(664.8),at::SY(-21.),0.,12.,2.6,3.5);                       // between the ride that stands ready and the pins he bowls over
    Stands(TEXT("Snack"),at::SX(660.2),at::SY(-66.),-90.,2.7,4.6,3.); Stands(KitMesh(Kit,TEXT("IJskraam"),true)?TEXT("IJskraam"):TEXT("Snack"),at::SX(660.2),at::SY(38.5),-90.,2.7,4.6,3.);
    // Something nice from the counter: it goes into his hand like at the fair (IslandStadionHuis.cpp).
    Pawn->Game.spots.push_back({"stadion_friet",at::SX(662.5),at::SY(-66.9),G+.05,UE_DOUBLE_PI,1.5}); Pawn->Game.spots.push_back({"stadion_ijs",at::SX(662.5),at::SY(37.6),G+.05,UE_DOUBLE_PI,1.5});
    for(double Py:{-36.,-54.,62.}) { Plek(TEXT("Kassa"),{at::SX(660.),Py,G+.05},-90.); Walls.push_back({at::SX(660.),Py,2.1,2.5,G+3.2}); }
    // The tubs with flowers between the doors (Tools/plek/stadion.py, voorkant): he stood in the middle of them. Low enough to step onto.
    for(double S:{-1.,1.}) for(int i=0;i<4;i++) Walls.push_back({at::SX(681.15),S>0.?14.105+i*8.427:-16.905-i*8.427,.35,.90,G+.55});
    Stands(TEXT("Sokkel"),at::SX(669.),at::SY(-48.),0.,3.8,3.8,1.82);
    Huis.StatueAt=FVector(at::SX(669.),at::SY(-48.),G+.05+1.82);
    for(double S:{-1.,1.}) {
        // The turnstiles by the gate: four in a row under a small roof, he walks through them to the west front.
        const double Px=at::SX(675.4), Py=S*15.35;
        Plek6(TEXT("DraaiBoog"),{Px,Py,G+.05},90.,300.f);
        for(double T:{-1.,1.}) Walls.push_back({Px,Py+T*2.55,.5,.13,G+3.});
        for(int k=0;k<4;k++) {
            const double Q=Py-2.32+k*1.22;                                  // the axle of the arms; the box stands beside it
            Plek6(TEXT("DraaiHek"),{Px,Q,G+.05},90.,260.f);
            Walls.push_back({Px,Q+.28,.80,.20,G+1.15});
            if(auto* Arm=KitPiece(nullptr,Kit,TEXT("DraaiArm"),{Px,Q,G+.05},90.)) { Arm->SetCullDistance(16000.f); Huis.Arms.Add({Arm,FVector2D(Px,Q-.42),0.,-1}); }
        }
        // Strings of lamps over the square.
        const int From=S<0.?2:4;
        for(int k=From;k<8;k++) { Plek6(TEXT("LampBoog"),{at::SX(663.2),S*(7.+k*8.+(S>0.?1.:0.)),G+.05},k<7?S*90.:S*90.+180.,420.f,false); Walls.push_back({at::SX(663.2),S*(7.+k*8.+(S>0.?1.:0.)),.12,.12,G+5.}); }
    }
    // The fence with the scarves, with gaps to walk through.
    for(int i=0;i<13;i++) {
        const double Py=-35.-i*3.; if(i%5==4 || i==8 || FMath::Abs(Py+36.)<3.9 || FMath::Abs(Py+54.)<3.9) continue;      // the wide opening is for the popcorn cart (IslandWagensLots.inl); not before the paintings on the ticket booths
        Plek6(TEXT("SjaalHek"),{at::SX(657.6),Py,G+.05},90.,320.f); Walls.push_back({at::SX(657.6),Py,.10,1.5,G+1.15});
    }
    for(int i=0;i<14;i++) { const double Py=33.5+i*3.; if(i%5==4 || FMath::Abs(Py-62.)<3.9) continue; Plek6(TEXT("SjaalHek"),{at::SX(657.6),Py,G+.05},90.,320.f); Walls.push_back({at::SX(657.6),Py,.10,1.5,G+1.15}); }
    // Paintings on the walls that had nothing: the backs of the booths, and the blind sides of the front.
    { int k=0; for(double Py:{-36.,-54.,62.}) Plek6(*FString::Printf(TEXT("Muur%d"),k++),{at::SX(657.82),Py,G+.35},90.,420.f); }
    KitPiece(nullptr,Kit,TEXT("MuurGroot0"),{MuralX,-MuralY,G+MuralZ},180.); KitPiece(nullptr,Kit,TEXT("MuurGroot1"),{MuralX,MuralY,G+MuralZ},0.);
    // Bicycles along both ends.
    for(double Px:{at::SX(664.),at::SX(668.4),at::SX(672.8),at::SX(677.2)}) { Stands(TEXT("Fietsen"),Px,-74.6,0.,4.,1.9,1.1); if(Px>at::SX(666.)) Stands(TEXT("Fietsen"),Px,72.4,180.,4.,1.9,1.1); }
    // The cage for street football; its way in looks at the stadium.
    if(KitMesh(Kit,TEXT("Kooi"),true)) {
        constexpr double Cx=Stadion::CageX, Cy=Stadion::CageY, L=Stadion::CageLong, W=Stadion::CageWide;
        Plek6(TEXT("Kooi"),{Cx,Cy,G+.05},-90.,420.f); Pawn->Game.stadion.caged=true;
        const auto Side=[&](double Px,double Py,double Hx,double Hy,double Tall) { Walls.push_back({Px,Py,Hx,Hy,G+Tall}); };
        Side(Cx-W,Cy,.06,L,2.4); for(double S:{-1.,1.}) {
            Side(Cx+W,Cy+S*(L+.85)*.5,.06,(L-.85)*.5,2.4);
            for(double T:{-1.,1.}) { Side(Cx+T*(W+.75)*.5,Cy+S*L,(W-.75)*.5,.06,2.4); Side(Cx+T*.78,Cy+S*(L+.34),.03,.34,1.2); }
            Side(Cx,Cy+S*(L+.68),.80,.05,1.3);
        }
        Pawn->Galas.Add({FVector(Cx,Cy,G+5.),FLinearColor(1.f,.95f,.85f),1500.f,14.f,0});
    }
    // One stone with a star for every cup: from the gate to his plinth, and then round it (IslandStadionHuis.cpp fills them).
    for(int k=0;k<20;k++) Huis.Stones.Add(FVector(at::SX(673.5),at::SY(-21.6)-k*1.35,G+.06));
    for(int k=0;k<12;k++) { const double A=k*UE_DOUBLE_PI/6.; Huis.Stones.Add(FVector(at::SX(669.)+3.5*FMath::Cos(A),-48.-3.5*FMath::Sin(A),G+.06)); }
    for(const FVector& At:Huis.Stones) Plek6(TEXT("Tegel"),At,-90.,200.f,false);
    Huis.Stars=KitRow(Kit,TEXT("TegelSter"),240.f); if(Huis.Stars) Huis.Stars->SetCastShadow(false);
    // The lamps of the square, in the evening.
    for(double Py:{-62.,-36.,-20.,24.,44.,64.}) Pawn->Galas.Add({FVector(at::SX(668.),Py,G+5.2),FLinearColor(1.f,.86f,.62f),1400.f,24.f,0});
    Huis.bReady=true;
    Pawn->Grounds->RaiseAvond();
}

// What the supporters have with them: the cards of the south stand (`Laps`: where its seats are, metres), the rolls of paper, and the blades of grass close by.
void FIslandBuilder::StadiumPeople(const TArray<FTransform>& Laps)
{
    using namespace stadionbouw;
    if(!KitMesh(Kit,TEXT("Kaart"),true)) return;
    if(!Pawn->Grounds) Pawn->Grounds=MakeShared<FStadionShow>(*Pawn);
    auto& Volk=Pawn->Grounds->Volk;
    const double X=PitchX, G=Ground;
    const auto Row=[&](const TCHAR* Name,int Floats) {
        auto* It=KitRow(Kit,Name); if(!It) return It;
        It->SetNumCustomDataFloats(Floats); It->SetCastShadow(false); It->SetAffectDynamicIndirectLighting(false); It->bAffectDistanceFieldLighting=false; It->SetReceivesDecals(false);
        return It;
    };
    if(auto* Cards=Row(TEXT("Kaart"),5)) {
        TArray<FTransform> At; TArray<float> Data; FRandomStream Luck(77);
        for(const FTransform& Lap:Laps) {
            const FVector P=Lap.GetLocation(); const double A=FMath::DegreesToRadians(Lap.Rotator().Yaw);
            // Which row: the ten below and the ten above, from how far back it lies.
            const double Deep=P.Y-Front; const int Line=Deep<10.6?FMath::RoundToInt((Deep-1.82)/.95):10+FMath::RoundToInt((Deep-11.02)/.95);
            At.Add(FTransform(Lap.GetRotation(),P*100.)); Data.Append({float(FMath::Cos(A)),float(FMath::Sin(A)),float(Luck.FRand()),float(Line),float(P.X-X)});
        }
        Cards->AddInstances(At,false,false,false); Cards->SetCustomData(0,At.Num()-1,TConstArrayView<float>(Data),true);
        Cards->SetVisibility(false); Volk.Cards=Cards; Volk.CardSkin=PlekSkin(Cards,TEXT("kaart"));
    }
    if(auto* Rolls=Row(TEXT("Slinger"),5)) {
        // From all sides, most of them from the banks and the south stand, in a high arc onto the grass.
        TArray<FTransform> At; TArray<float> Data; FRandomStream Luck(41);
        for(int i=0;i<230;i++) {
            const int Side=i%5; const double Along=Luck.FRandRange(-1.,1.), Up=Luck.FRandRange(0.,1.);
            const FVector From=Side<2?FVector(X+Along*60.,43.5+Up*7.,G+2.8+Up*3.2):Side==2?FVector(X+Along*60.,-43.5-Up*7.,G+2.8+Up*3.2):Side==3?FVector(X+66.5+Up*8.,Along*38.,G+2.9+Up*4.4):FVector(X-65.5-Up*8.,(Along>0.?1.:-1.)*(13.+FMath::Abs(Along)*24.),G+2.9+Up*4.4);
            const FVector2D In=(FVector2D(X,0.)-FVector2D(From.X,From.Y)).GetSafeNormal().GetRotated(Luck.FRandRange(-22.,22.)); const double V=Luck.FRandRange(14.,27.);
            At.Add(FTransform(From*100.)); Data.Append({float(In.X*V),float(In.Y*V),float(Luck.FRandRange(11.,19.)),float(Luck.FRand()),float(Luck.FRandRange(0.,1.5))});
        }
        Rolls->AddInstances(At,false,false,false); Rolls->SetCustomData(0,At.Num()-1,TConstArrayView<float>(Data),true);
        Rolls->SetVisibility(false); Rolls->SetBoundsScale(1.3f); Volk.Rolls=Rolls; Volk.RollSkin=PlekSkin(Rolls,TEXT("slinger"));
    }
    if(auto* Grass=KitRow(Kit,TEXT("Gras"))) {
        TArray<FTransform> At; FRandomStream Luck(5);
        for(int i=-60;i<60;i++) for(int j=-38;j<38;j++) {
            const double Px=i+.5,Py=j+.5; if(FMath::Abs(Px)<3.4 && Py<-33.5) continue;           // the red mat of the teams
            At.Add(FTransform(FRotator(0.,90.*Luck.RandRange(0,3),0.),FVector(X+Px,Py,G+.16)*100.));
        }
        Grass->SetCullDistances(760,1040); Grass->AddInstances(At,false,false,false);
        Grass->SetCastShadow(false); Grass->SetAffectDynamicIndirectLighting(false); Grass->bAffectDistanceFieldLighting=false; Grass->SetReceivesDecals(false);
        Volk.Grass=Grass; Volk.GrassSkin=PlekSkin(Grass,TEXT("gras"));
    }
    Volk.bReady=true;
}
