// The warm half (natuur-zuid): the great rocks, the cliffs of the whole world, the wonders and their water. Included by IslandWorld.cpp.
// What grows there comes from the tables (IslandBiomeZuid.inl); what moves is drawn by IslandZuid.cpp.
#include "IslandZuidHart.h"
#include "Async/Async.h"

namespace zuidland
{
const TCHAR* const Skins[island::zuid::Skins]={TEXT("strata_rood"),TEXT("strata_kalk"),TEXT("strata_zwart"),TEXT("strata_grijs"),TEXT("strata_mos"),TEXT("strata_ijs"),TEXT("strata_rif")};
}

// What Mark leaves on the ground for a wonder: no trees and bushes, or no grass either. (1 and 2 mean a road or a floor: those paint gravel round themselves.)
namespace zuidland { constexpr uint8 Glade=8,Clear=24; }

// First the stone, before anything grows: nothing takes root under it.
void FIslandBuilder::ZuidVoor()
{
    using namespace island::zuid;
    const double Began=FPlatformTime::Seconds(); const int Before=int(Pawn->Game.walls.size());
    RockWalls(Pawn->Game.walls);
    if(bDry) return;
    Async(EAsyncExecution::ThreadPool,[] { Ledges(); });      // half a second of thinking, done beside the rest: Zuid() asks for it
    TMap<FString,TArray<FTransform>> Rows; TMap<FString,int> Dress;
    const auto Turn=[](double Yaw) { return FRotator(0.,FMath::RadiansToDegrees(Yaw),0.); };
    for(const island::zuid::Rock& R:island::zuid::Rocks()) {
        const FString Name=FString(TEXT("stone_rots_"))+ANSI_TO_TCHAR(RockName(R.kind))+(R.skin<0?FString():FString::Printf(TEXT("|%d"),R.skin)); if(R.skin>=0) Dress.Add(Name,R.skin);
        Rows.FindOrAdd(Name).Add(FTransform(Turn(R.yaw),Point(R.x,R.y,R.z),FVector(R.size)));
        if(R.skin!=Reefstone) Mark(R.x,R.y,RockWide(R.kind)*R.size*.8,RockWide(R.kind)*R.size*.8,0.,zuidland::Clear);
    }
    for(const island::zuid::Cliff& C:island::zuid::Cliffs()) {
        const FString Name=FString(TEXT("stone_rots_"))+ANSI_TO_TCHAR(RockName(C.kind))+FString::Printf(TEXT("|%d"),C.skin); Dress.Add(Name,C.skin);
        Rows.FindOrAdd(Name).Add(FTransform(Turn(C.yaw),Point(C.x,C.y,C.z),FVector(C.size*C.deep,C.size,C.size)));
    }
    int Drawn_=0; FString Missing;
    for(auto& Row:Rows) {
        FString Model=Row.Key,Rest; Row.Key.Split(TEXT("|"),&Model,&Rest);
        if(!AIslandPilot::LandModel(Model)) { Missing+=TEXT(" ")+Model; continue; }
        // Cliffs are great and far to be seen: no end to how far they are drawn; the card leaves out what is hidden or small.
        auto* Group=Pawn->LandRow(Model,true,0.f); if(!Group) continue;
        if(const int* Skin=Dress.Find(Row.Key)) if(auto* Cloth=MaterialAt(*FString::Printf(TEXT("Skins/MI_Z_%s"),zuidland::Skins[*Skin]))) Group->SetMaterial(0,Pawn->Living(Cloth));
        Group->AddInstances(Row.Value,false,false); Drawn_+=Row.Value.Num();
    }
    Gloed(); Duinzand(); LavaStroom();
    // Down the great dunes on a sled: a gate with flags on the crest for every lane, and one of the game's own slides for each (IslandRooms.inl). The sleds themselves move: AnimateZuid draws them.
    if(auto* Gate=SandLanes().empty()?nullptr:Pawn->LandRow(TEXT("duin_vlag"),true,1600.f)) {
        TArray<FTransform> Gates; Gate->ComponentTags.AddUnique(TEXT("Zacht"));
        for(size_t K=0;K<SandLanes().size();K++) {
            const SandLane& L=SandLanes()[K]; Chute Down{"duinglijbaan",{},L.far,L.great?11.5:9.,false}; for(const auto& D:L.line) { Down.line.push_back({D.x,D.y,D.z}); Mark(D.x,D.y,2.,2.,0.,zuidland::Clear); }
            const auto& D=L.line[0]; Gates.Add(FTransform(Turn(L.yaw),Point(D.x,D.y,D.z-.12),FVector(1.))); FZuidShow::FSled Sled; Sled.Lane=int(K); Sled.Chute=int(Pawn->Game.chutes.size()); Pawn->ZuidShow.Sleds.Add(Sled); Pawn->Game.chutes.push_back(std::move(Down)); }
        Gate->AddInstances(Gates,false,false);
    } else if(!SandLanes().empty()) Missing+=TEXT(" duin_vlag");
    for(const auto& L:island::zuid::Lilies()) {
        if(!L.kind) Pawn->ZuidShow.Pads.Add({FVector(L.x,L.y,L.z),L.yaw,L.size});      // the trays move: AnimateZuid draws them
        else if(auto* Row=Bed(L.kind==1?TEXT("lelie_a"):TEXT("lelie_b"),false,260.f)) Row->AddInstance(FTransform(Turn(L.yaw),Point(L.x,L.y,L.z+.004),FVector(L.size)));
    }
    for(const Wonder& W:Wonders()) {
        if(W.what==Find::Pool) { const double Bare_=!FCStringAnsi::Strcmp(W.name,"drink")?1.5:.9; Mark(W.x,W.y,W.size*Bare_,W.size*Bare_,0.,zuidland::Clear); Spring(W); }
        else if(W.what==Find::Geyser) { Pawn->ZuidShow.Warm.geysers.push_back({W.x,W.y,W.z,W.size}); Pawn->ZuidShow.Warm.geysers.back().sea=!FCStringAnsi::Strcmp(W.name,"spuitgat"); Mark(W.x,W.y,5.,5.,0.,3); }
        else if(W.what==Find::Liana) {
            // A tree with a great arm over the water, and the liana under it: 7.5 metres out, `a` high, `b` long down to his feet.
            const FString Name(ANSI_TO_TCHAR(W.name)); const FTransform At(Turn(W.yaw),Point(W.x,W.y,W.z),FVector(W.size)); bool bAny=false;
            for(const TCHAR* Part_:{TEXT(""),TEXT("_wood"),TEXT("_foliage")}) if(AIslandPilot::LandModel(Name+Part_)) if(auto* Row=Bed(Name+Part_,true,0.f)) { Row->AddInstance(At); bAny=true; }
            if(!bAny) Missing+=TEXT(" ")+Name;
            const double X=W.x+FMath::Cos(W.yaw)*7.5*W.size,Y=W.y+FMath::Sin(W.yaw)*7.5*W.size,Top=W.z+W.a*W.size; auto& All=Pawn->Game.chutes;
            All.push_back({"liaan",{{X-1.,Y,Top-W.b},{X,Y,Top},{X+1.,Y,Top-W.b}},{0.,1.,2.},1.,false,true,true,W.b}); Pawn->ZuidShow.Vines.Add({FVector(X,Y,Top),W.b,int(All.size())-1});
            Mark(W.x,W.y,2.2,2.2,0.,zuidland::Clear); Mark(X,Y,7.2,7.2,0.,zuidland::Glade);
        }
        else if(W.what==Find::Model) {
            const FString Name(ANSI_TO_TCHAR(W.name)); const FTransform At(Turn(W.yaw),Point(W.x,W.y,W.z),FVector(W.size)); bool bAny=false;
            for(const TCHAR* Part_:{TEXT(""),TEXT("_wood"),TEXT("_foliage"),TEXT("_blossom")}) if(AIslandPilot::LandModel(Name+Part_)) if(auto* Row=Bed(Name+Part_,true,0.f)) { Row->AddInstance(At); bAny=true; if(const TCHAR* Skin=Name==TEXT("stone_rots_tempel") || Name==TEXT("stone_rots_hoofd")?TEXT("Skins/MI_Z_strata_houw"):Name.StartsWith(TEXT("stone_rots_basalt"))?TEXT("Skins/MI_Z_strata_basalt"):nullptr) if(auto* Own=MaterialAt(Skin)) Row->SetMaterial(0,Pawn->Living(Own)); }      // cut by people: fine stone, or its face cannot be read; and basalt is smooth
            if(!bAny) Missing+=TEXT(" ")+Name;
            const double Half=Name.StartsWith(TEXT("stone_rots_"))?RockWide(FMath::Max(0,RockKind(TCHAR_TO_ANSI(*Name.Mid(11)))))*.85:W.a>0.?W.a:2.;
            if(W.z>-1.) Mark(W.x,W.y,Half*W.size,Half*W.size,0.,zuidland::Clear);
            if(Name==TEXT("stone_rots_zaal")) if(auto* Light=MaterialAt(TEXT("Skins/MI_Z_bundel"))) {      // where its roof is open (zuid_rots_meer.py), 26 metres up
                const double C=FMath::Cos(W.yaw),S=FMath::Sin(W.yaw); auto& Show=Pawn->ZuidShow; Show.BeamAt=FVector(W.x-3.*C-2.*S,W.y-3.*S+2.*C,W.z+26.);
                TArray<FVector> P,N; TArray<FVector2D> UV; TArray<int32> I; constexpr int Round=28; for(int J=0;J<=6;J++) for(int K=0;K<=Round;K++) { const double A=K*2.*PI/Round; P.Add(FVector(FMath::Cos(A)*620.,FMath::Sin(A)*620.,300.-J*800.)); N.Add(FVector(FMath::Cos(A),FMath::Sin(A),0.)); UV.Add(FVector2D(double(K)/Round,J/6.)); if(J && K) { const int T=J*(Round+1)+K; for(const int E:{T-Round-2,T-1,T,T-Round-2,T,T-Round-1}) I.Add(E); } }
                Show.Beam=Part<UProceduralMeshComponent>(); Show.Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision); Show.Beam->SetCastShadow(false); Show.Beam->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Show.Beam->SetMaterial(0,Pawn->Living(Light)); Show.Beam->SetWorldLocation(Show.BeamAt*100.); Show.Beam->SetCullDistance(40000.f);
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("ZUID %d great rocks and cliffs in %d rows, %d walls, %d wonders, %.2f s"),Drawn_,Rows.Num(),int(Pawn->Game.walls.size())-Before,int(Wonders().size()),FPlatformTime::Seconds()-Began);
    if(!Missing.IsEmpty()) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING zuid%s"),*Missing);
}

// The fire in the cracks of the young lava, as ribbons on the ground, a sheet for every 220 metres: seen from the air at night the mountain wears a web of light.
void FIslandBuilder::Gloed()
{
    auto* Skin=MaterialAt(TEXT("Skins/MI_Z_gloed")); if(!Skin) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING zuid MI_Z_gloed")); return; }
    struct FSheet { TArray<FVector> P,N; TArray<FVector2D> UV; TArray<int32> I; TArray<FLinearColor> C; }; TMap<FIntPoint,FSheet> Sheets; const auto All=island::zuid::Cracks(); int Bits=0;
    for(const auto& One:All) {
        auto& S=Sheets.FindOrAdd(FIntPoint(FMath::FloorToInt(One.line[0].x/220.f),FMath::FloorToInt(One.line[0].y/220.f))); double Run=0.;
        for(int K=0;K<int(One.line.size());K++) {
            const auto &D=One.line[size_t(K)],&A=One.line[size_t(FMath::Max(0,K-1))],&B=One.line[size_t(FMath::Min(int(One.line.size())-1,K+1))]; FVector2D Way(B.x-A.x,B.y-A.y); Way.Normalize(); const FVector2D Side(-Way.Y,Way.X); Run+=FVector2D(D.x-A.x,D.y-A.y).Size();
            for(int E=-1;E<=1;E+=2) { const double X=D.x+Side.X*D.wide*E,Y=D.y+Side.Y*D.wide*E; S.P.Add(Point(X,Y,Drawn(X,Y)+.035)); S.N.Add(FVector::UpVector); S.UV.Add(FVector2D(Run,E)); S.C.Add(FLinearColor(D.hot,0.f,0.f,1.f)); }
            if(K) { const int T=S.P.Num()-4; for(const int Q:{0,1,2,1,3,2}) S.I.Add(T+Q); Bits++; }
        }
    }
    for(auto& Pair:Sheets) { auto& S=Pair.Value; auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false); Sheet->SetCullDistance(260000.f); Sheet->CreateMeshSection_LinearColor(0,S.P,S.I,S.N,S.UV,S.C,TArray<FProcMeshTangent>(),false,false); Sheet->SetMaterial(0,Pawn->Living(Skin)); }
    UE_LOG(LogTemp,Display,TEXT("ZUID %d cracks with fire, %d pieces in %d sheets"),int(All.size()),Bits,Sheets.Num());
    // The wet road that is not there (M_Luchtspiegel): a ribbon on the asphalt, a mirror that shows itself only from far off and from low down.
    if(auto* Air=MaterialAt(TEXT("Skins/MI_Z_luchtspiegel"))) {
        const auto Roads=island::zuid::Sheens(); for(const auto& One:Roads) {
            FSheet S; double Run=0.; for(int K=0;K<int(One.line.size());K++) {
                const auto &D=One.line[size_t(K)],&A=One.line[size_t(FMath::Max(0,K-1))],&B=One.line[size_t(FMath::Min(int(One.line.size())-1,K+1))]; FVector2D Way(B.x-A.x,B.y-A.y); Way.Normalize(); const FVector2D Side(-Way.Y,Way.X); Run+=FVector2D(D.x-A.x,D.y-A.y).Size();
                for(int E=-1;E<=1;E+=2) { S.P.Add(Point(D.x+Side.X*D.wide*E,D.y+Side.Y*D.wide*E,D.z)); S.N.Add(FVector::UpVector); S.UV.Add(FVector2D(Run,E)); S.C.Add(FLinearColor(D.much,0.f,0.f,1.f)); }
                if(K) { const int T=S.P.Num()-4; for(const int Q:{0,1,2,1,3,2}) S.I.Add(T+Q); }
            }
            auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false); Sheet->SetCullDistance(45000.f); Sheet->CreateMeshSection_LinearColor(0,S.P,S.I,S.N,S.UV,S.C,TArray<FProcMeshTangent>(),false,false); Sheet->SetMaterial(0,Pawn->Living(Air));
        }
        UE_LOG(LogTemp,Display,TEXT("ZUID %d stretches of road that look wet"),int(Roads.size()));
    } else UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING zuid MI_Z_luchtspiegel"));
}

// The skin of the dunes: loose red sand with ripples, finer than the land itself, so that the crest is a knife. It lies on the land and is gone where the dune ends (M_Duin).
void FIslandBuilder::Duinzand()
{
    auto* Skin=MaterialAt(TEXT("Skins/MI_Z_duin")); if(!Skin) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING zuid MI_Z_duin")); return; }
    double X0=1.e9,X1=-1.e9,Y0=1.e9,Y1=-1.e9; for(const auto& W:island::zuid::Wonders()) if(W.what==island::zuid::Find::Dune) { X0=FMath::Min(X0,W.x-W.size*2.2); X1=FMath::Max(X1,W.x+W.size*2.2); Y0=FMath::Min(Y0,W.y-W.size*2.2); Y1=FMath::Max(Y1,W.y+W.size*2.2); }
    if(X1<X0) return; constexpr double Step=1.6; constexpr int Side=56; const int Nx=FMath::CeilToInt((X1-X0)/(Step*Side)),Ny=FMath::CeilToInt((Y1-Y0)/(Step*Side)); int Made=0,Faces=0;
    struct FSheet { TArray<FVector> P,N; TArray<FVector2D> UV; TArray<int32> I; }; TArray<FSheet> All; All.SetNum(Nx*Ny);
    ParallelFor(All.Num(),[&](int32 T) {
        FSheet& S=All[T]; const double Bx=X0+(T%Nx)*Side*Step,By=Y0+(T/Nx)*Side*Step; TArray<int32> Known; Known.Init(-1,(Side+1)*(Side+1)); TArray<float> High,Reach; High.SetNum((Side+1)*(Side+1)); Reach.SetNum((Side+1)*(Side+1)); bool bAny=false;
        for(int J=0;J<=Side;J++) for(int I=0;I<=Side;I++) { High[J*(Side+1)+I]=float(island::zuid::Dunes(Bx+I*Step,By+J*Step)); }
        // How far the sand runs out over the ground beside the dune: fourteen metres from where it is a hand thick, looked for a rim further than the sheet so that two sheets agree; none of it on a road.
        { constexpr int Rim=10,Big=Side+1+2*Rim; TArray<float> Off; Off.Init(1.e6f,Big*Big); for(int J=0;J<Big;J++) for(int I=0;I<Big;I++) { const int A=I-Rim,B=J-Rim; const bool bIn=A>=0 && B>=0 && A<=Side && B<=Side; if((bIn?double(High[B*(Side+1)+A]):island::zuid::Dunes(Bx+A*Step,By+B*Step))>.22) { Off[J*Big+I]=0.f; bAny=true; } } if(!bAny) return;
          constexpr float One=float(Step),Two=float(Step*1.4142); for(int J=1;J<Big;J++) for(int I=1;I<Big-1;I++) { float& O=Off[J*Big+I]; O=FMath::Min(O,FMath::Min(FMath::Min(Off[J*Big+I-1],Off[(J-1)*Big+I])+One,FMath::Min(Off[(J-1)*Big+I-1],Off[(J-1)*Big+I+1])+Two)); } for(int J=Big-2;J>=0;J--) for(int I=Big-2;I>0;I--) { float& O=Off[J*Big+I]; O=FMath::Min(O,FMath::Min(FMath::Min(Off[J*Big+I+1],Off[(J+1)*Big+I])+One,FMath::Min(Off[(J+1)*Big+I+1],Off[(J+1)*Big+I-1])+Two)); }
          for(int J=0;J<=Side;J++) for(int I=0;I<=Side;I++) { float C=FMath::Clamp(1.f-Off[(J+Rim)*Big+I+Rim]/14.f,0.f,1.f); if(C>0.f && C<1.f && island::zuid::Taken(Bx+I*Step,By+J*Step,1.5)) C=0.f; Reach[J*(Side+1)+I]=C; } }
        // Between two points of the sheet the coarse land below can still peep out: there both points go up. One row more to every side, so that two sheets find the same height at their seam.
        constexpr int Wide=Side+3; TArray<double> Z,Up; Z.SetNumUninitialized(Wide*Wide); Up.Init(0.,Wide*Wide); const auto Slot=[&](int I,int J) { return (J+1)*Wide+I+1; };
        for(int J=-1;J<=Side+1;J++) for(int I=-1;I<=Side+1;I++) { const double X=Bx+I*Step,Y=By+J*Step; Z[Slot(I,J)]=FMath::Max(Terrain(X,Y),Drawn(X,Y))+.045; }
        for(int J=-1;J<=Side;J++) for(int I=-1;I<=Side;I++) { const int Q[4]={Slot(I,J),Slot(I+1,J),Slot(I,J+1),Slot(I+1,J+1)}; double Need=0.;
            // The sheet lies there as two flat triangles, cut one way or the other: the lower of the two ways counts. Five by five spots, or a corner of the land peeps through between them.
            const double A=Z[Q[0]],B=Z[Q[1]],C=Z[Q[2]],D=Z[Q[3]]; for(int N=0;N<25;N++) { const double U=(N%5)*.25,V=(N/5)*.25,One=U>=V?(1.-U)*A+(U-V)*B+V*D:(1.-V)*A+(V-U)*C+U*D,Two=U+V<=1.?A+(B-A)*U+(C-A)*V:D+(C-D)*(1.-U)+(B-D)*(1.-V); Need=FMath::Max(Need,Drawn(Bx+(I+U)*Step,By+(J+V)*Step)+.05-FMath::Min(One,Two)); }
            if(Need>0.) for(const int K:Q) Up[K]=FMath::Max(Up[K],Need); }
        const auto Dot=[&](int I,int J) { int32& Id=Known[J*(Side+1)+I]; if(Id>=0) return Id; const double X=Bx+I*Step,Y=By+J*Step,E=.5; Id=S.P.Num(); S.P.Add(Point(X,Y,Z[Slot(I,J)]+Up[Slot(I,J)])); S.N.Add(FVector(Terrain(X-E,Y)-Terrain(X+E,Y),Terrain(X,Y-E)-Terrain(X,Y+E),2.*E).GetSafeNormal()); S.UV.Add(FVector2D(High[J*(Side+1)+I],Reach[J*(Side+1)+I])); return Id; };
        for(int J=0;J<Side;J++) for(int I=0;I<Side;I++) { const auto H=[&](int A,int B) { return High[(J+B)*(Side+1)+I+A]; }; const auto R=[&](int A,int B) { return Reach[(J+B)*(Side+1)+I+A]; }; if(FMath::Max(FMath::Max(R(0,0),R(1,0)),FMath::Max(R(0,1),R(1,1)))<=0.f) continue;
            const int A=Dot(I,J),B=Dot(I+1,J),C=Dot(I,J+1),D=Dot(I+1,J+1); if(FMath::Abs(H(0,0)-H(1,1))<FMath::Abs(H(1,0)-H(0,1))) for(const int Q:{A,D,B,A,C,D}) S.I.Add(Q); else for(const int Q:{A,C,B,B,C,D}) S.I.Add(Q); }
    });
    for(auto& S:All) if(S.I.Num()) { auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false); Sheet->CreateMeshSection_LinearColor(0,S.P,S.I,S.N,S.UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Sheet->SetMaterial(0,Pawn->Living(Skin)); Made++; Faces+=S.I.Num()/3; }
    UE_LOG(LogTemp,Display,TEXT("ZUID %d sheets of dune sand, %d triangles"),Made,Faces);
}

// Water that stands: a round sheet whose edge lies on the ground. How deep it is says what colour it has (M_Spring): r in the first UV, 1 at the edge.
void FIslandBuilder::Spring(const island::zuid::Wonder& W)
{
    auto* Skin=MaterialAt(*FString::Printf(TEXT("Skins/MI_Z_spring_%s"),ANSI_TO_TCHAR(W.name))); if(!Skin) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING zuid MI_Z_spring_%s"),ANSI_TO_TCHAR(W.name)); return; }
    const bool bMud=!FCStringAnsi::Strcmp(W.name,"drink");      // where everybody drinks the ground is trodden to mud, far beyond the water
    const double Level=W.z-W.b,R=W.size*(bMud?1.5:1.12); const int Rings=W.size>60.?40:bMud?22:16,Row=(W.size>60.?160:56)+1;
    TArray<FVector> P,N; TArray<FVector2D> UV; TArray<int32> I; TArray<FLinearColor> C;
    for(int J=0;J<=Rings;J++) for(int K=0;K<Row;K++) {
        const double A=K*2.*PI/(Row-1),D=R*FMath::Pow(double(J)/Rings,.8),X=W.x+FMath::Cos(A)*D,Y=W.y+FMath::Sin(A)*D,Ground=Drawn(X,Y),Deep=Level-Ground;
        // Under water by its depth, on the bank by how far it is from it.
        double Q=Deep>0.?1.-FMath::Clamp(Deep/FMath::Max(.05,W.a-W.b),0.,1.):1.+FMath::Min(.4,-Deep*(W.size>60.?3.:.7));
        // On level ground the bank is as low as at the water, and the sheet would end in the circle it was cut in: it runs out by itself before that, in tongues.
        if(Deep<=0.) Q=bMud?FMath::Max(1.+FMath::Min(.02,-Deep*.7),1.+.17*(D/W.size-1.02)/.40):FMath::Max(Q,1.+.22*(D/R-.88)/.12);
        P.Add(Point(X,Y,Deep>0.?Level:Ground+.025)); N.Add(FVector::UpVector); UV.Add(FVector2D(FMath::Cos(A),FMath::Sin(A))*FMath::Max(.001,Q)); C.Add(FLinearColor::White);
        if(K && J) { const int T=J*Row+K; for(const int E:{T-Row-1,T-1,T,T-Row-1,T,T-Row}) I.Add(E); }
    }
    for(int K=0;K<I.Num();K+=3) if(FVector::CrossProduct(P[I[K+2]]-P[I[K]],P[I[K+1]]-P[I[K]]).Z<0.) Swap(I[K+1],I[K+2]);
    auto* Sheet=Part<UProceduralMeshComponent>(); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false);
    Sheet->CreateMeshSection_LinearColor(0,P,I,N,UV,C,TArray<FProcMeshTangent>(),false,false); Sheet->SetMaterial(0,Pawn->Living(Skin));
}

// After everything has taken root: which crowns there are for the birds, and which palms carry nuts.
void FIslandBuilder::Zuid()
{
    if(bDry) return;
    using namespace island::zuid; FString Missing;
    // Green on the ledges of the limestone.
    {
        TArray<FTransform> Rows_[UE_ARRAY_COUNT(LedgeModels)]; for(const auto& L:Ledges()) Rows_[L.row].Add(FTransform(FQuat::FindBetweenNormals(FVector::UpVector,FVector(L.nx,L.ny,1.).GetSafeNormal())*FQuat(FVector::UpVector,L.yaw),FVector(L.x,L.y,L.z)*100.,FVector(L.size)));
        for(int K=0;K<int(UE_ARRAY_COUNT(LedgeModels));K++) { const FString Name(ANSI_TO_TCHAR(LedgeModels[K])); bool bAny=false; for(const TCHAR* Part_:{TEXT(""),TEXT("_wood"),TEXT("_foliage")}) if(AIslandPilot::LandModel(Name+Part_)) if(auto* Row=Pawn->LandRow(Name+Part_,true,K==2?500.f:K==3 || K==6 || K==9?0.f:1500.f)) { Row->AddInstances(Rows_[K],false,false); bAny=true; } if(!bAny && K<6) Missing+=TEXT(" ")+Name; }
        UE_LOG(LogTemp,Display,TEXT("ZUID %d plants on ledges"),int(Ledges().size()));
    }
    if(!Missing.IsEmpty()) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING zuid%s"),*Missing);
    // Light through the leaves (LightJungle): a tube of one metre round and 24 long that stands on the ground, as often as there can be beams at once.
    if(auto* Light=MaterialAt(TEXT("Skins/MI_Z_loverlicht"))) {
        TArray<FVector> P,N; TArray<FVector2D> UV; TArray<int32> I; constexpr int Round=14; for(int J=0;J<=6;J++) for(int K=0;K<=Round;K++) { const double A=K*2.*PI/Round; P.Add(FVector(FMath::Cos(A)*100.,FMath::Sin(A)*100.,2400.-J*410.)); N.Add(FVector(FMath::Cos(A),FMath::Sin(A),0.)); UV.Add(FVector2D(double(K)/Round,J/6.)); if(J && K) { const int T=J*(Round+1)+K; for(const int E:{T-Round-2,T-1,T,T-Round-2,T,T-Round-1}) I.Add(E); } }
        auto* Alive=Pawn->Living(Light); for(auto*& Tube:Pawn->ZuidShow.Shafts) { Tube=Part<UProceduralMeshComponent>(); Tube->SetCollisionEnabled(ECollisionEnabled::NoCollision); Tube->SetCastShadow(false); Tube->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Tube->SetMaterial(0,Alive); Tube->SetVisibility(false); }
    }
    int Many=0;
    for(int K=Planted;K<Stems.Num();K++) {
        const FVector& S=Stems[K]; const auto B=island::shape::CountryAt(S.X,S.Y).first; using island::shape::Biome;
        const bool bPalm=B==Biome::Palms; if(!bPalm && B!=Biome::Savanna && B!=Biome::Jungle && B!=Biome::Swamp && B!=Biome::Desert) continue;
        Pawn->ZuidShow.Crowns.FindOrAdd(FIntPoint(FMath::FloorToInt(S.X/32.),FMath::FloorToInt(S.Y/32.))).Add({FVector(S.X,S.Y,Terrain(S.X,S.Y)+FMath::Clamp(S.Z*.7,3.,16.)),bPalm}); Many++;
    }
    UE_LOG(LogTemp,Display,TEXT("ZUID %d crowns to sit in"),Many);
}
