// What grows on the land, and how it answers. One picture tells the ground and the plants where the roads, the woods, the wild
// meadows and the fields are. Another one, 128 metres round him, tells where he, his dog, a ball or a car went by: there the
// grass lies down and sand and snow keep a track. The grass itself travels with him, patch by patch. The plan for what grows
// where is in Sow(); what stands fast (bushes, stumps, cliffs) is in IslandGrowth.inl.
#include "IslandGame.h"
#include "IslandPotloodLijn.h"
#include "IslandBiomes.h"
#include "Async/ParallelFor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "TextureResource.h"

using namespace island;

namespace growth
{
constexpr int Span=512;                       // FGrowth::TrailSpan
constexpr double Texel=.25;                   // metres
double Chance(uint32 Seed) { Seed^=Seed>>16; Seed*=0x7feb352du; Seed^=Seed>>15; Seed*=0x846ca68bu; Seed^=Seed>>16; return (Seed&0xffffff)/16777216.; }
double Hills(double X,double Y,double Size) { return FMath::PerlinNoise2D(FVector2D(X,Y)/Size); }
int Turned(int V,int N) { return ((V%N)+N)%N; }
UTexture2D* Picture(int W,int H,const TArray<FColor>& From,TextureAddress Edge)
{
    auto* Sheet=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
    if(!Sheet) return nullptr;
    Sheet->SRGB=false; Sheet->Filter=TF_Bilinear; Sheet->AddressX=Edge; Sheet->AddressY=Edge; Sheet->NeverStream=true;
    Sheet->CompressionSettings=TC_VectorDisplacementmap;
    auto& Mip=Sheet->GetPlatformData()->Mips[0];
    FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE),From.GetData(),From.Num()*sizeof(FColor));
    Mip.BulkData.Unlock();
    Sheet->UpdateResource();
    return Sheet;
}
// What the ground is made of, for the materials: every 10 m the kind of country, the one it borders on, how much of that, and from how high there is snow;
// and a small table with a column for each kind (flora::Soil): M_Meadow in Tools/Land.py reads both, the plants and stones only the snow.
TArray<FColor> Climate(int W,int H)
{
    TArray<FColor> Out; Out.SetNumUninitialized(W*H);
    ParallelFor(H,[&](int32 J) { for(int I=0;I<W;I++) {
        const double X=-6400.+I*10.,Y=-4900.+J*10.; shape::Country C=shape::CountryAt(X,Y); const shape::Seabed Bed=shape::SeabedAt(X,Y);
        // Mud flats that stand a hand above the sea count as land in the map of the biomes and wore the pale sand of a beach. Up to where the salt plants end they are mud (natuur-noord).
        if(Bed==shape::Seabed::Mud && C.first!=shape::Biome::Sea) if(const double Mud=FMath::Clamp((1.2-Terrain(X,Y))/.5,0.,1.); Mud>0.) C=Mud>=.5?shape::Country{shape::Biome::Sea,C.first,1.-Mud}:shape::Country{C.first,shape::Biome::Sea,Mud};
        Out[J*W+I]=FColor(uint8(int(C.first)|int(Bed)<<5),uint8(C.second),uint8(FMath::Clamp(C.share*2.,0.,1.)*255.+.5),uint8(FMath::Clamp((Snowline(X,Y)+100.)/900.,0.,1.)*255.+.5));
    } });
    return Out;
}
TArray<FColor> Soils()
{
    TArray<FColor> Out; Out.SetNumZeroed(shape::Biomes*7);
    const auto Half=[](const flora::Rgb& C) { const auto V=[](float F) { return uint8(FMath::Clamp(F*.5f,0.f,1.f)*255.f+.5f); }; return FColor(V(C.r),V(C.g),V(C.b),255); };
    for(int B=0;B<shape::Biomes;B++) {
        const flora::Soil& S=flora::SoilOf(shape::Biome(B)); const int F=S.floor; FColor* To=&Out[B]; constexpr int N=shape::Biomes;
        const bool bSand=F==8 || F==9 || F==13 || (F>=22 && F!=26), bBlack=F==15 || F==24, bSnow=F==12 || F==16, bGreen=F<=2;
        const float Lawn=bGreen?1.f:bSand || bBlack || bSnow?0.f:.35f, Moss=bSand || bBlack || bSnow || F==2 || F==17?0.f:1.f, Grit=F==13 || F==14?0.f:bBlack?.2f:1.f;
        const auto Part=[](double V) { return uint8(FMath::Clamp(V,0.,1.)*255.+.5); };
        To[0]=FColor(uint8(S.floor),uint8(S.patch),uint8(S.shade),uint8(S.wet)); To[N]=FColor(uint8(S.earth),uint8(S.rock),uint8(S.rock2),uint8(S.sand));
        To[2*N]=FColor(Part(S.patches),Part(Lawn),Part(Moss),Part(Grit)); To[3*N]=Half(S.grass); To[4*N]=Half(S.dirt); To[5*N]=Half(S.stone); To[6*N]=Half(S.beach);
    }
    return Out;
}
void Wear(UMaterialInstanceDynamic* Own,const TArray<TObjectPtr<UTexture2D>>& Sheets)
{
    static const TCHAR* const Names[]={TEXT("Map"),TEXT("Trail"),TEXT("Climate"),TEXT("Soils")};
    for(int i=0;i<Sheets.Num() && i<4;i++) if(Sheets[i]) Own->SetTextureParameterValue(Names[i],Sheets[i]);
}
// What can grow round him. The order is free: nothing of it is saved.
enum Sort : uint8 { ShortA,ShortB,LushA,LushB,LushC,TallA,TallB,DuneA,DuneB,Dry,FernA,FernB,Leaves,Cones,Red,Brown,Clover,Daisy,Butter,Poppy,Corn,Mix,Lupin,Puff,Heath,SortCount };
const TCHAR* const Models[SortCount]={TEXT("grass_short_a"),TEXT("grass_short_b"),TEXT("grass_lush_a"),TEXT("grass_lush_b"),TEXT("grass_lush_c"),TEXT("grass_tall_a"),TEXT("grass_tall_b"),TEXT("grass_dune_a"),TEXT("grass_dune_b"),TEXT("grass_dry_a"),
    TEXT("fern_a"),TEXT("fern_b"),TEXT("leaves_flat"),TEXT("needles_flat"),TEXT("mushroom_red"),TEXT("mushroom_brown"),TEXT("clover_a"),TEXT("flowers_daisy"),TEXT("flowers_butter"),TEXT("flowers_poppy"),TEXT("flowers_corn"),TEXT("flowers_mix"),TEXT("flowers_lupin"),TEXT("flowers_puff"),TEXT("bush_heath_foliage")};
}
namespace growth
{
// The verges flower in bands: here a stretch full of poppies, there one of daisies, and in between only a few.
static double Verge(double X,double Y) { return FMath::Clamp(.26+1.5*Hills(X+40.,Y+90.,15.)+.8*Hills(X,Y,61.),.07,.72); }
static int VergeKind(double X,double Y,double Luck)
{
    const double Kin=Hills(X+700.,Y+200.,52.)+(Luck-.5)*.34;
    return Kin<-.24?Lupin:Kin<-.08?Butter:Kin<.04?Daisy:Kin<.24?Poppy:Kin<.34?Mix:Corn;
}
}
// The height of the land as it is drawn, not as it is meant: on a coarse square the two may lie apart.
double AIslandPilot::DrawnLand(double X,double Y) const
{
    const FGrowth& Gr=Growth;
    if(!Gr.Z.Num()) return Terrain(X,Y);
    const auto Index=[](double V) { const double A=FMath::Abs(V); return (V<0.?-1.:1.)*(A<896.?A*.25:224.+(A-896.)/12.); };
    const double Ix=FMath::Clamp(Index(X)+Gr.NX/2,0.,Gr.NX-1.e-6),Iy=FMath::Clamp(Index(Y)+Gr.NY/2,0.,Gr.NY-1.e-6);
    const int Cx=int(Ix),Cy=int(Iy),Cut=Gr.Cut[Cy*Gr.NX+Cx],Step=4/Cut;
    const double Fx=(Ix-Cx)*Cut,Fy=(Iy-Cy)*Cut;
    const int Sx=FMath::Min(int(Fx),Cut-1),Sy=FMath::Min(int(Fy),Cut-1);
    const double U=Fx-Sx,V=Fy-Sy;
    const int Gx=Cx*4+Sx*Step,Gy=Cy*4+Sy*Step;
    // The edge of a square may follow a coarser neighbour; for grass the corners inside this square are near enough.
    const auto At=[&](int Px,int Py)->double {
        if(!((Px|Py)&3)) return Gr.Z[(Py>>2)*(Gr.NX+1)+(Px>>2)];
        if((Px&3) && (Py&3)) return Gr.Fine[Py*Gr.Row+Px];
        if(Px&3) { const int K=(Py>>2)*(Gr.NX+1)+(Px>>2); return FMath::Lerp(double(Gr.Z[K]),double(Gr.Z[K+1]),(Px&3)*.25); }
        const int K=(Py>>2)*(Gr.NX+1)+(Px>>2); return FMath::Lerp(double(Gr.Z[K]),double(Gr.Z[K+Gr.NX+1]),(Py&3)*.25);
    };
    double H=At(Gx,Gy)*(1.-FMath::Max(U,V))+At(Gx+Step,Gy+Step)*FMath::Min(U,V);
    if(U<V) H+=At(Gx,Gy+Step)*(V-U); else H+=At(Gx+Step,Gy)*(U-V);
    return H+Game.pencil.Raise(X,Y);           // and the hill he drew there
}

// Red: metres from the edge of the nearest road or floor. Green: woods. Blue: how wild the grass is. Alpha: ploughed land, and damp ground below that.
void AIslandPilot::MapLand(const TArray<FVector>& Trees)
{
    constexpr int W=FGrowth::MapW,H=FGrowth::MapH,Reach=5;
    static_assert(growth::Span==FGrowth::TrailSpan);
    FGrowth& Gr=Growth;
    Gr.Map.SetNumZeroed(W*H);
    if(Cover.IsEmpty()) return;
    // How far to the nearest covered square: first along every row, then across them.
    // Twice: for what grows (`Near`: nothing comes through the stone) and for how the ground looks (`Look`: only what is really bare. Beside a road the grass runs on to the
    // very edge of the stone; the squares of this map are too coarse to say that a road ends there, and it used to lie in a brown strip).
    TArray<uint8> Near,Look; Near.SetNumUninitialized(CoverW*CoverH); Look.SetNumUninitialized(CoverW*CoverH);
    ParallelFor(CoverH,[&](int32 J) {
        const uint8* From=&Cover[J*CoverW]; uint8 *To=&Near[J*CoverW],*Seen=&Look[J*CoverW];
        // Bit 8: nothing grows there, but it is still sand. And the narrow strip that is kept free beside a road or a square is no bare gravel: a green verge.
        const auto Bare=[&](int I) {
            if(From[I]&32) return true; if(!(From[I]&3) || (From[I]&8)) return false;       // stone is stone, also where a place keeps the trees away: or its roads have no verge
            for(int B=FMath::Max(0,J-1);B<=FMath::Min(CoverH-1,J+1);B++) for(int A=FMath::Max(0,I-1);A<=FMath::Min(CoverW-1,I+1);A++) if(Cover[B*CoverW+A]&32) return false;
            return true;
        };
        int Last=99,Mud=99;
        for(int I=0;I<CoverW;I++) { const bool bBare=Bare(I); Last=bBare?0:FMath::Min(Last+1,99); To[I]=uint8(Last); Mud=bBare && !(From[I]&32)?0:FMath::Min(Mud+1,99); Seen[I]=uint8(Mud); }
        Last=Mud=99;
        for(int I=CoverW-1;I>=0;I--) { Last=To[I]==0?0:FMath::Min(Last+1,99); To[I]=uint8(FMath::Min<int>(To[I],Last)); Mud=Seen[I]==0?0:FMath::Min(Mud+1,99); Seen[I]=uint8(FMath::Min<int>(Seen[I],Mud)); }
    });
    const auto Away=[&](const TArray<uint8>& Rows,int I,int J) {
        int Best=99999;
        for(int K=-Reach;K<=Reach;K++) { const int Row=J+K; if(Row<0 || Row>=CoverH) continue; const int D=Rows[Row*CoverW+I]; Best=FMath::Min(Best,D*D+K*K); }
        return Best;
    };
    TArray<FColor> Skin; Skin.SetNumUninitialized(W*H);
    TArray<float> Wood; Wood.SetNumZeroed(W*H);
    for(const FVector& Stem:Trees) {
        const double Cx=Stem.X/FGrowth::MapCell+W/2,Cy=Stem.Y/FGrowth::MapCell+H/2; const double Wide=FMath::Clamp(Stem.Z*.42,2.5,7.5)/FGrowth::MapCell;
        for(int J=int(Cy)-5;J<=int(Cy)+5;J++) for(int I=int(Cx)-5;I<=int(Cx)+5;I++) if(I>=0 && J>=0 && I<W && J<H)
            Wood[J*W+I]+=float(.46*FMath::Exp(-(FMath::Square(I+.5-Cx)+FMath::Square(J+.5-Cy))/(2.*Wide*Wide)));
    }
    ParallelFor(H,[&](int32 J) {
        for(int I=0;I<W;I++) {
            const double X=(I+.5-W/2)*FGrowth::MapCell,Y=(J+.5-H/2)*FGrowth::MapCell;
            double Edge=0.,Mud=0.;
            for(int B=0;B<2;B++) for(int A=0;A<2;A++) { const int Ci=FMath::Min(I*2+A,CoverW-1),Cj=FMath::Min(J*2+B,CoverH-1); Edge+=FMath::Sqrt(double(Away(Near,Ci,Cj)))*CoverCell-1.; Mud+=FMath::Sqrt(double(Away(Look,Ci,Cj)))*CoverCell-1.; }
            Edge*=.25; Mud*=.25;
            const double Wide=growth::Hills(X,Y,310.),Fine=growth::Hills(X,Y,74.),Small=growth::Hills(X+91.,Y,23.);
            double Wild=.52+Wide*.55+Fine*.38+Small*.16;
            Wild-=.5*(1.-FMath::SmoothStep(1.,10.,Edge)); if(Tended(X,Y)) Wild=FMath::Min(Wild,.20+.06*Fine);        // mown, never a bare patch
            double Damp=0.;
            for(const Lake& L:Lakes) if(FMath::Abs(X-L.x)<L.rx+260. && FMath::Abs(Y-L.y)<L.ry+260.) Damp=FMath::Max(Damp,1.-FMath::Max(0.,shape::Shore(X,Y))/150.);
            Damp=FMath::Max(Damp,1.-FMath::Max(0.,shape::Stream(X,Y)-1.)*.45);                              // and along the rivers
            if(dino::Near(X,Y)) dino::Soil(X,Y,DrawnLand(X,Y),Edge,Wild,Damp);
            // Round his house somebody mows: a green lawn up to the trees, also in their shade, where the wood would lay bare earth and needles.
            const double Mown=1.-FMath::SmoothStep(0.,16.,FVector2D(FMath::Max(0.,FMath::Abs(X-island::HomeX)-48.),FMath::Max(0.,FMath::Abs(Y-island::HomeY-2.)-48.)).Size()-22.+Small*6.);      // the level ground: 140 m to every side, with round corners
            Wild=FMath::Lerp(Wild,.10+.08*Fine,Mown);
            FColor& Out=Gr.Map[J*W+I];
            Out.R=uint8(FMath::Clamp((Edge+4.)*15.9,0.,255.)); Out.G=uint8(FMath::Clamp(Wood[J*W+I],0.f,1.f)*(1.-.88*Mown)*255.f);
            Out.B=uint8(FMath::Clamp(Wild,0.,1.)*255.); Out.A=uint8(FMath::Clamp(Damp,0.,1.)*185.);
            for(const FBox2D& F:Gr.Fields) if(F.IsInside(FVector2D(X,Y))) { Out.A=255; Out.B=60; Out.G=0; }
            Skin[J*W+I]=Out; Skin[J*W+I].R=uint8(FMath::Clamp((Mud+4.)*15.9,0.,255.));
            // And through a wood or a jungle a road has a green verge, no brown floor of dead leaves: a B of nothing says lawn, whatever the country (M_Meadow, `tidy`).
            if(Edge<Mud-.5) { Skin[J*W+I].G=uint8(Out.G*FMath::Lerp(.15,1.,FMath::SmoothStep(2.,9.,Edge))); Skin[J*W+I].B=uint8(Out.B*FMath::SmoothStep(4.,8.,Edge)); }
        }
    });
    if(!FApp::CanEverRender()) return;
    GrowthSheets.SetNum(4);
    GrowthSheets[0]=growth::Picture(W,H,Skin,TA_Clamp);
    GrowthSheets[2]=growth::Picture(1281,981,growth::Climate(1281,981),TA_Clamp); GrowthSheets[3]=growth::Picture(shape::Biomes,7,growth::Soils(),TA_Clamp);
    Gr.Trail.Init(FColor(128,128,0,0),growth::Span*growth::Span);
    GrowthSheets[1]=growth::Picture(growth::Span,growth::Span,Gr.Trail,TA_Wrap);
    Gr.Dials=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Land/MPC_Land.MPC_Land"));
    for(auto& Skin:GrowthSkins) if(auto* Own=Cast<UMaterialInstanceDynamic>(Skin)) growth::Wear(Own,GrowthSheets);
}

FLinearColor AIslandPilot::LandAt(double X,double Y) const
{
    const FGrowth& Gr=Growth;
    if(!Gr.Map.Num()) return FLinearColor(1.f,0.f,.5f,0.f);
    const double Fx=FMath::Clamp(X/FGrowth::MapCell+FGrowth::MapW/2-.5,0.,FGrowth::MapW-1.001),Fy=FMath::Clamp(Y/FGrowth::MapCell+FGrowth::MapH/2-.5,0.,FGrowth::MapH-1.001);
    const int I=int(Fx),J=int(Fy); const float U=float(Fx-I),V=float(Fy-J);
    const FColor* C=&Gr.Map[J*FGrowth::MapW+I];
    return FMath::Lerp(FMath::Lerp(C[0].ReinterpretAsLinear(),C[1].ReinterpretAsLinear(),U),FMath::Lerp(C[FGrowth::MapW].ReinterpretAsLinear(),C[FGrowth::MapW+1].ReinterpretAsLinear(),U),V);
}

// The same material, but one that listens: the ground and every plant wear one of these.
UMaterialInterface* AIslandPilot::Living(UMaterialInterface* From)
{
    if(!From) return nullptr;
    for(auto& Skin:GrowthSkins) if(auto* Own=Cast<UMaterialInstanceDynamic>(Skin)) if(Own->Parent==From) return Own;
    auto* Own=UMaterialInstanceDynamic::Create(From,this);
    GrowthSkins.Add(Own);
    growth::Wear(Own,GrowthSheets);
    return Own;
}

UStaticMesh* AIslandPilot::LandModel(const FString& Name)
{
    // Forty thousand bushes ask for the same few models: looked up on disk once, not every time.
    static TMap<FString,TWeakObjectPtr<UStaticMesh>> Known;
    if(const auto* Row=Known.Find(Name)) if(auto* Mesh=Row->Get()) return Mesh;
    const FString Path=FString::Printf(TEXT("/Game/Land/Plants/SM_%s"),*Name);
    if(!FPackageName::DoesPackageExist(Path)) return nullptr;
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("%s.SM_%s"),*Path,*Name));
    if(Mesh) Known.Add(Name,Mesh);
    return Mesh;
}

// A row for one kind of plant. The low ones listen to what goes by.
UInstancedStaticMeshComponent* AIslandPilot::LandRow(const FString& Name,bool bShadow,float Cull)
{
    auto* Mesh=LandModel(Name);
    if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING land/%s"),*Name); return nullptr; }
    auto* Row=NewObject<UInstancedStaticMeshComponent>(this);
    Row->SetupAttachment(GetRootComponent());
    Row->SetMobility(EComponentMobility::Movable);
    Row->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Row->SetStaticMesh(Mesh);
    for(int i=0;i<Row->GetNumMaterials();i++) Row->SetMaterial(i,Living(Mesh->GetMaterial(i)));
    Row->SetCastShadow(bShadow);
    Row->bAffectDistanceFieldLighting=false;
    Row->SetAffectDynamicIndirectLighting(false);
    Row->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Static;
    if(Cull>0.f) Row->SetCullDistances(int(Cull*90.f),int(Cull*100.f));
    Row->RegisterComponent();
    return Row;
}

void AIslandPilot::StartGrowth()
{
    FGrowth& Gr=Growth;
    if(!FApp::CanEverRender()) return;
    // The first of them are named in this file; after those comes every model in the tables of the biomes (IslandBiomes.h) that is not among them.
    Gr.Sorts.SetNum(growth::SortCount); Gr.Kinds.Reset(); TArray<FString> Names; for(const TCHAR* Each:growth::Models) Names.Add(Each);
    for(const auto& Row:flora::Lows()) {
        const FString Name(ANSI_TO_TCHAR(Row.model)); int32 At=Names.Find(Name);
        if(At==INDEX_NONE) {
            const FString Own=LandModel(Name)?Name:Name+TEXT("_foliage");      // a low bush without a trunk comes out of the workshop as leaves alone
            if(!LandModel(Own) || Names.Num()>=250) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING gras %s"),*Name); Gr.Kinds.Add(growth::Dry); continue; }
            At=Names.Add(Name); Gr.Sorts.AddDefaulted(); Gr.Sorts[At].Row=LandRow(Own,Name.StartsWith(TEXT("fern")) || Name.StartsWith(TEXT("flowers")) || Name.StartsWith(TEXT("bush")),0.f);
        }
        Gr.Kinds.Add(uint8(At));
    }
    for(int k=0;k<growth::SortCount;k++) {
        // The flowers and ferns throw a shadow; a blade of grass is too thin to see one.
        Gr.Sorts[k].Row=LandRow(growth::Models[k],k==growth::FernA || k==growth::FernB || k==growth::Heath || k==growth::Red,0.f);
        if(!Gr.Sorts[k].Row) return;
    }
    Gr.Patches.SetNum(FGrowth::Side*FGrowth::Side);
    for(auto& Patch:Gr.Patches) Patch.At=FIntPoint(MAX_int32,MAX_int32);
    Gr.bReady=true;
}

// What grows in one square of 2.3 metres. The same every time he comes back.
void AIslandPilot::Sow(const FIntPoint& At,TArray<TPair<uint8,FTransform>,TInlineAllocator<6>>& Out) const
{
    const FGrowth& Gr=Growth;
    const uint32 Seed=HashCombine(GetTypeHash(At.X),GetTypeHash(At.Y));
    const auto Dice=[&](int K) { return growth::Chance(Seed+K*7919u); };
    const double X=(At.X+.5+(Dice(1)-.5)*.28)*FGrowth::PatchCell,Y=(At.Y+.5+(Dice(2)-.5)*.28)*FGrowth::PatchCell;
    const bool bLifted=!Game.pencil.Table().mounds.empty() && Game.pencil.Raise(X,Y)>.25;             // a hill he drew: a meadow, also where the asphalt was (potlood)
    if((!bLifted && (((GroundAt(X,Y)&2) && !Tended(X,Y)) || (GroundAt(X,Y)&16))) || Game.toybox.Covers(X,Y) || pen::Covers(Game.pencil,X,Y)) return;
    const double Z=DrawnLand(X,Y);
    { double Level,Half,Dx,Dy; if(Z>-.1 && shape::River(X,Y,Level,Half,Dx,Dy) && Level>Z+(shape::CountryAt(X,Y).first==shape::Biome::Swamp?.45:.05)) return; }      // no lupins on the bed of a river (vorm); in the swamp reeds may stand in it
    // Out in the country the tables of the biomes say what stands here. The meadows of the middle and the gardens of the places have the rules below, with their lawns, field edges and flowers that keep together.
    if(!dino::Near(X,Y) && (shape::Kept(X,Y)<.5 || island::zuid::Garden(X,Y))) {
        const shape::Country Land=shape::CountryAt(X,Y); const shape::Biome Here2=Z<-.1?shape::Biome::Sea:Dice(17)<Land.share?Land.second:Land.first;
        if(Here2!=shape::Biome::Meadow && Here2!=shape::Biome::Town) {
            const FLinearColor Soil=bLifted?FLinearColor(1.f,0.f,.42f,0.f):LandAt(X,Y); if(Soil.A>.86) return;
            // Flowers along the roads of every green country, not only in the meadows.
            const double Beside=Soil.R*16.-4.; const bool bGreen=Here2==shape::Biome::Palms || Here2==shape::Biome::Jungle || Here2==shape::Biome::Flowers || Here2==shape::Biome::Steppe || Here2==shape::Biome::Savanna || Here2==shape::Biome::Wood || Here2==shape::Biome::Giants;
            if(bGreen && Beside<6.5 && Beside>.2 && Z>2.35 && Soil.G<.93 && Strand(X,Y)<.26 && Dice(43)<growth::Verge(X,Y)) Out.Add({uint8(growth::VergeKind(X,Y,Dice(44))),FTransform(FQuat(FVector::UpVector,Dice(45)*6.2832),FVector(X,Y,Z-.02)*100.,FVector(1.+.3*Dice(46)))});
            const FVector Lean(DrawnLand(X-.9,Y)-DrawnLand(X+.9,Y),DrawnLand(X,Y-.9)-DrawnLand(X,Y+.9),1.8); const FVector Upright=Lean.GetSafeNormal(); const double Slope=Lean.Size2D()/1.8;
            for(int Turn=0;Turn<3;Turn++) {
                const double Throw[3]={Dice(17),Dice(18+Turn),Dice(22+Turn)}; const int Row=flora::LowAt(X,Y,Z,Slope,Turn,Soil.G,Throw); if(Row<0) continue;
                const flora::Low& L=flora::Lows()[size_t(Row)]; const double Off=Turn?1.3:0.,Px=X+(Dice(26+Turn*4)-.5)*Off,Py=Y+(Dice(27+Turn*4)-.5)*Off;
                const double Size=FMath::Lerp(L.small,L.big,Dice(28+Turn*4))*(Turn==0 && Soil.R*16.-4.<2.5?.75:1.);
                Out.Add({Gr.Kinds[Row],FTransform(FQuat::FindBetweenNormals(FVector::UpVector,Upright)*FQuat(FVector::UpVector,Dice(29+Turn*4)*6.2832),FVector(Px,Py,(Off>0.?DrawnLand(Px,Py):Z)-.02)*100.,FVector(Size))});
            }
            return;
        }
    }
    const bool Green=dino::Near(X,Y) && dino::Rim(X,Y)<.82;      // inland on the island of the dinosaurs: green down to the water
    if(Z<(Green?.28:.9)) return;
    const FLinearColor Here=bLifted?FLinearColor(1.f,0.f,.42f,0.f):LandAt(X,Y);
    const double Road=Here.R*16.-4.,Wood=Here.G,Wild=Here.B+.22*(Dice(3)-.5);
    if(Here.A>.86) return;                       // a field: that has plants of its own
    const FVector Slope(DrawnLand(X-.9,Y)-DrawnLand(X+.9,Y),DrawnLand(X,Y-.9)-DrawnLand(X,Y+.9),1.8);
    const FVector Up=Slope.GetSafeNormal();
    if(Up.Z<(bLifted?.60:.74)) return;
    const double Sandy=Strand(X,Y),Arid=Desert(X,Y),Frost=Snowfield(X,Y,Z);
    const auto Put=[&](int Kind,double Size,int K,double Off=0.) {
        const double Px=X+(Dice(K+1)-.5)*Off,Py=Y+(Dice(K+2)-.5)*Off,Pz=Off>0.?DrawnLand(Px,Py):Z;
        Out.Add({uint8(Kind),FTransform(FQuat::FindBetweenNormals(FVector::UpVector,Up)*FQuat(FVector::UpVector,Dice(K)*6.2832),FVector(Px,Py,Pz-.02)*100.,FVector(Size))});
    };
    if(Frost>.32) { if(Frost<.7 && Dice(4)<.22) Put(growth::Dry,.7+.4*Dice(5),20); return; }
    if(Arid>.42) { if(Dice(4)<.13+.2*FMath::Max(0.,growth::Hills(X,Y,27.))) Put(growth::Dry,.75+.6*Dice(5),20); return; }
    if((Z<2.35 && !Green) || Sandy>.26) {
        // The dunes: marram grass in tufts, thick on the tops and nothing near the water.
        if(Sandy>.08 && Sandy<.93 && Z>1.75 && growth::Hills(X,Y,19.)+.7*growth::Hills(X,Y,7.)+(Dice(4)-.5)*.5>.10) Put(Dice(5)<.6?growth::DuneA:growth::DuneB,.75+.45*Dice(6),20);
        return;
    }
    if(Up.Z<.84 && Dice(4)<.35) return;
    const double Size=.90+.24*Dice(6),Drift=growth::Hills(X,Y,17.)+.35*growth::Hills(X,Y,6.);
    if(Wood>.5) {
        // On the floor of the wood: leaves, ferns together in the damp hollows, moss, and here and there a ring of mushrooms.
        const double Hollow=growth::Hills(X,Y,21.),Luck=Dice(7);
        if(Hollow>.08 && Luck<.55) { Put(Dice(8)<.6?growth::FernA:growth::FernB,.8+.55*Dice(9),20,1.1); if(Dice(10)<.5) Put(growth::FernB,.6+.4*Dice(11),30,1.9); }
        else if(Luck<.34) Put(growth::Leaves,.9+.4*Dice(9),20);
        else if(Luck<.46) Put(growth::Cones,1.,20);
        else if(Luck<.64) Put(Dice(8)<.5?growth::LushA:growth::LushB,.65+.3*Dice(9),20);
        else if(Luck<.72) Put(growth::Clover,1.,20);
        if(Dice(12)<.022) Put(growth::Red,1.+.5*Dice(13),40,.9); else if(Dice(12)<.055) Put(growth::Brown,1.+.4*Dice(13),40,.9);
        return;
    }
    // Grass: short beside the road and round the houses, high where nobody comes.
    if(Wild<.36) Put(Dice(8)<.72?growth::ShortA:growth::ShortB,Size,20);
    else if(Wild<.68) Put(Dice(8)<.4?growth::LushA:Dice(8)<.75?growth::LushB:growth::LushC,Size*(Road<3.?.72:1.),20);
    else Put(Dice(8)<.55?growth::TallA:growth::TallB,Size*(.8+.45*FMath::Min(1.,(Wild-.68)*3.)),20);
    if(Wood>.16 && Dice(9)<.20) Put(Dice(10)<.5?growth::FernA:growth::Leaves,.75+.4*Dice(11),30,1.2);
    // Flowers stand together, one kind in this meadow and another in the next.
    // On a lawn they keep to a few big patches; in the meadow there are many.
    const double Bloom=Drift-(Wild<.30?.17:.05);
    if(Bloom>0. && Dice(13)<FMath::Min(.88,.25+Bloom*4.)) {
        const double Kin=growth::Hills(X+500.,Y,120.)+.3*growth::Hills(X,Y+300.,31.)+(Dice(14)-.5)*.10;
        const int Kind=Kin<-.30?growth::Lupin:Kin<-.16?growth::Daisy:Kin<-.04?growth::Butter:Kin<.08?growth::Mix:Kin<.2?growth::Poppy:Kin<.32?growth::Corn:growth::Puff;
        Put(Kind,1.02+.36*Dice(15),40,.7);
    } else if(Road<6.5 && Road>.2 && Dice(13)<growth::Verge(X,Y)) Put(growth::VergeKind(X,Y,Dice(14)),1.+.3*Dice(15),40,.6);
    else if(Dice(16)<.03) Put(growth::Puff,.9,40,1.);
}

void AIslandPilot::UpdateLawn(const FVector& Eye)
{
    FGrowth& Gr=Growth;
    if(!Gr.bReady) return;
    const double Floor=Terrain(Eye.X,Eye.Y);
    const bool Up=Eye.Z-Floor<75.;
    if(Up!=Gr.bUp) { Gr.bUp=Up; for(auto& Kind:Gr.Sorts) Kind.Row->SetVisibility(Up); }
    // After a jump all of it is new. That waits one picture, until the curtain is down.
    if(!Up || (Globe.Veil.shut && Globe.Veil.age<=0. && !bTest)) return;
    const int Cx=FMath::FloorToInt(Eye.X/FGrowth::PatchCell),Cy=FMath::FloorToInt(Eye.Y/FGrowth::PatchCell);
    constexpr int Side=FGrowth::Side;
    TArray<FIntPoint> Fresh;
    for(int j=-Side/2;j<=Side/2;j++) for(int i=-Side/2;i<=Side/2;i++) {
        const FIntPoint Cell(Cx+i,Cy+j);
        if(Gr.Patches[growth::Turned(Cell.Y,Side)*Side+growth::Turned(Cell.X,Side)].At!=Cell) Fresh.Add(Cell);
    }
    if(!Fresh.Num()) return;
    TArray<TArray<TPair<uint8,FTransform>,TInlineAllocator<6>>> Grown; Grown.SetNum(Fresh.Num());
    ParallelFor(Fresh.Num(),[&](int32 n) { Sow(Fresh[n],Grown[n]); },Fresh.Num()<48?EParallelForFlags::ForceSingleThread:EParallelForFlags::None);
    // First everything that goes gives its place back, then what comes takes one.
    static TArray<TArray<int32>> Left; Left.SetNum(Gr.Sorts.Num()); for(auto& Each:Left) Each.Reset();
    for(const FIntPoint& Cell:Fresh) {
        auto& Patch=Gr.Patches[growth::Turned(Cell.Y,Side)*Side+growth::Turned(Cell.X,Side)];
        for(const auto& Old:Patch.Plants) Left[Old.Key].Add(Old.Value);
        Patch.Plants.Reset(); Patch.At=Cell;
    }
    TArray<TArray<FTransform>> New; New.SetNum(Gr.Sorts.Num());
    TArray<bool> Touched; Touched.Init(false,Gr.Sorts.Num());
    TArray<FTransform> One; One.SetNum(1);
    for(int n=0;n<Fresh.Num();n++) {
        auto& Patch=Gr.Patches[growth::Turned(Fresh[n].Y,Side)*Side+growth::Turned(Fresh[n].X,Side)];
        for(const auto& Plant:Grown[n]) {
            auto& Kind=Gr.Sorts[Plant.Key]; int32 Slot;
            One[0]=Plant.Value;
            if(Left[Plant.Key].Num()) { Slot=Left[Plant.Key].Pop(EAllowShrinking::No); Kind.Row->BatchUpdateInstancesTransforms(Slot,One,false,false,true); Touched[Plant.Key]=true; }
            else if(Kind.Free.Num()) { Slot=Kind.Free.Pop(EAllowShrinking::No); Kind.Row->BatchUpdateInstancesTransforms(Slot,One,false,false,true); Touched[Plant.Key]=true; }
            else { Slot=Kind.Row->GetInstanceCount()+New[Plant.Key].Num(); New[Plant.Key].Add(Plant.Value); }
            Patch.Plants.Add({Plant.Key,Slot});
        }
    }
    for(int k=0;k<Gr.Sorts.Num();k++) {
        auto& Kind=Gr.Sorts[k];
        // What is over becomes a speck under the ground right there, never far away.
        for(const int32 Slot:Left[k]) { FTransform Old; Kind.Row->GetInstanceTransform(Slot,Old,false); Old.SetScale3D(FVector(.001)); One[0]=Old; Kind.Row->BatchUpdateInstancesTransforms(Slot,One,false,false,true); Kind.Free.Add(Slot); Touched[k]=true; }
        if(New[k].Num()) Kind.Row->AddInstances(New[k],false,false);
    }
}

// Something pressed the plants down here: which way they lie, how flat, and how deep the track in sand or snow is (all 0 to 1).
void AIslandPilot::Tread(double X,double Y,double Radius,double Dx,double Dy,double Flat,double Dent)
{
    FGrowth& Gr=Growth;
    const int I0=FMath::FloorToInt((X-Radius)/growth::Texel),I1=FMath::CeilToInt((X+Radius)/growth::Texel),J0=FMath::FloorToInt((Y-Radius)/growth::Texel),J1=FMath::CeilToInt((Y+Radius)/growth::Texel);
    if(I1-I0>120 || J1-J0>120) return;
    for(int J=J0;J<=J1;J++) {
        const int Row=growth::Turned(J,growth::Span); Gr.Dirty[Row]=true;
        for(int I=I0;I<=I1;I++) {
            const double Ox=(I+.5)*growth::Texel-X,Oy=(J+.5)*growth::Texel-Y,D=FMath::Sqrt(Ox*Ox+Oy*Oy);
            if(D>Radius) continue;
            const double Soft=1.-FMath::SmoothStep(.55,1.,D/Radius);
            FColor& C=Gr.Trail[Row*growth::Span+growth::Turned(I,growth::Span)];
            const uint8 B=uint8(FMath::Clamp(Flat*Soft,0.,1.)*255.);
            if(B>=C.B) {
                // Along with it, and out to the side.
                FVector2D Way(Dx+Ox/Radius*.7,Dy+Oy/Radius*.7); if(!Way.Normalize()) Way=FVector2D(.8,.6);
                C.R=uint8(127.5+Way.X*127.); C.G=uint8(127.5+Way.Y*127.); C.B=B;
            }
            C.A=FMath::Max(C.A,uint8(FMath::Clamp(Dent*Soft,0.,1.)*255.));
        }
    }
}

void AIslandPilot::UpdateGrowth(double Dt,bool bOwn)
{
    FGrowth& Gr=Growth;
    if(GrowthSheets.Num()<2 || !GrowthSheets[1] || !Gr.Trail.Num()) return;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01;
    if(auto* Dial=Gr.Dials?GetWorld()->GetParameterCollectionInstance(Gr.Dials):nullptr) {
        Dial->SetVectorParameterValue(TEXT("Him"),FLinearColor(float(P.x),float(P.y),float(P.z+(Game.active==Foot?.7:.8)),float(Game.active==Foot?1.1:1.6)));
        Dial->SetVectorParameterValue(TEXT("Eye"),FLinearColor(float(Eye.X),float(Eye.Y),float(Eye.Z),bOwn?1.f:0.f));
    }
    // The square of 128 metres goes along with him. What comes in on one side is new land.
    const int Cx=FMath::FloorToInt(P.x/growth::Texel),Cy=FMath::FloorToInt(P.y/growth::Texel);
    if(FMath::Abs(Cx-Gr.Mid.X)>=growth::Span/2 || FMath::Abs(Cy-Gr.Mid.Y)>=growth::Span/2) { for(FColor& C:Gr.Trail) C=FColor(128,128,0,0); for(bool& D:Gr.Dirty) D=true; }
    else {
        for(int I=Gr.Mid.X;I!=Cx;I+=Cx>Gr.Mid.X?1:-1) { const int Col=growth::Turned(I+(Cx>Gr.Mid.X?growth::Span/2:-growth::Span/2),growth::Span); for(int J=0;J<growth::Span;J++) Gr.Trail[J*growth::Span+Col]=FColor(128,128,0,0); }
        for(int J=Gr.Mid.Y;J!=Cy;J+=Cy>Gr.Mid.Y?1:-1) { const int Row=growth::Turned(J+(Cy>Gr.Mid.Y?growth::Span/2:-growth::Span/2),growth::Span); for(int I=0;I<growth::Span;I++) Gr.Trail[Row*growth::Span+I]=FColor(128,128,0,0); Gr.Dirty[Row]=true; }
    }
    Gr.Mid=FIntPoint(Cx,Cy);
    // Grass gets up again in seven seconds; a track in sand stays a minute, and corn lies for five. An eighth of the rows every picture.
    constexpr int Parts=8,Rows=growth::Span/Parts;
    for(double& Each:Gr.Clock) Each+=Dt;
    const double Gone=Gr.Clock[Gr.Turn]; Gr.Clock[Gr.Turn]=0.;
    if(Gone>0.) {
        const int Rise=int(Gone*36.+growth::Chance(uint32(Game.time*977.))),Fill=int(Gone*4.2+growth::Chance(uint32(Game.time*613.))),Slow=int(Gone*.85+growth::Chance(uint32(Game.time*431.)));
        for(int J=Gr.Turn*Rows;J<(Gr.Turn+1)*Rows;J++) {
            bool Any=false; const double Wy=(Cy+growth::Turned(J-Cy+growth::Span/2,growth::Span)-growth::Span/2+.5)*growth::Texel;
            for(int I=0;I<growth::Span;I++) {
                FColor& C=Gr.Trail[J*growth::Span+I];
                if(!C.B && !C.A) continue;
                Any=true;
                const double Wx=(Cx+growth::Turned(I-Cx+growth::Span/2,growth::Span)-growth::Span/2+.5)*growth::Texel;
                bool bTilled=false; for(const FBox2D& F:Gr.Fields) bTilled|=F.IsInside(FVector2D(Wx,Wy));
                C.B=uint8(FMath::Max(0,C.B-(bTilled?Slow:Rise))); C.A=uint8(FMath::Max(0,C.A-(bTilled?Slow:Fill)));
            }
            if(Any) Gr.Dirty[J]=true;
        }
    }
    Gr.Turn=(Gr.Turn+1)%Parts;
    // He himself.
    const double C=FMath::Cos(P.yaw),S=FMath::Sin(P.yaw);
    const auto Lies=[&](const Pose& V) { return V.z<FMath::Max(Terrain(V.x,V.y),DrawnLand(V.x,V.y))+.7; };
    if(Game.active==Foot) {
        if(Lies(P) && !Game.swim) {
            Tread(P.x,P.y,.46,C*FMath::Min(1.,P.speed*.4),S*FMath::Min(1.,P.speed*.4),.86,0.);
            const double Foot2=FMath::Sin(Game.motion.stride*PI*2.)>0.?.13:-.13;
            if(P.speed>.2) Tread(P.x-S*Foot2,P.y+C*Foot2,.21,C,S,.9,.62);
        }
    }
    // His dog, and whatever rolls.
    const Pet& Dog=Game.pet;
    if(Dog.on && Dog.ride<0 && FMath::Abs(Dog.x-P.x)<58. && FMath::Abs(Dog.y-P.y)<58. && Dog.z<Terrain(Dog.x,Dog.y)+.4) {
        Tread(Dog.x,Dog.y,.34,FMath::Cos(Dog.yaw)*FMath::Min(1.,Dog.speed*.5),FMath::Sin(Dog.yaw)*FMath::Min(1.,Dog.speed*.5),.7,Dog.speed>.2?.35:0.);
    }
    for(const island::Prop& Toy2:Game.props) if(Toy2.awake && !Toy2.gone && FMath::Abs(Toy2.x-P.x)<50. && FMath::Abs(Toy2.y-P.y)<50. && Toy2.z<Terrain(Toy2.x,Toy2.y)+.5) {
        const double V=FMath::Max(.5,FMath::Sqrt(Toy2.vx*Toy2.vx+Toy2.vy*Toy2.vy));
        Tread(Toy2.x,Toy2.y,.36*FMath::Clamp(Toy2.size,.6,3.),Toy2.vx/V,Toy2.vy/V,.8,.25);
    }
    // Everything with wheels: flat under the body, flatter where the tyres went. What stands still is pressed again now and then.
    Gr.Parked+=Dt;
    const bool All=Gr.Parked>1.5 || Dt==0.; if(All) Gr.Parked=0.;
    for(int i=0;i<VehicleCount;i++) {
        const bool Mine=i==Game.active;
        if(i==Foot || (!Mine && (!All || !Game.present[i]))) continue;
        const Pose& V=Game.fleet[i];
        if(FMath::Abs(V.x-P.x)>56. || FMath::Abs(V.y-P.y)>56.) continue;
        const Model& Type=Game.Ride(Vehicle(i));
        const Kind Form=Game.KindOf(Vehicle(i));
        const double Vc=FMath::Cos(V.yaw),Vs=FMath::Sin(V.yaw);
        if(Form==Kind::Heli && Mine && Game.airborne) {
            // The wind of the rotor blows a ring in the grass.
            const double High=V.z-Terrain(V.x,V.y);
            if(High<13. && FMath::Abs(P.x)<world::HalfX) for(int k=0;k<9;k++) { const double A=k*.698+Game.time*3.,R=3.4+1.6*FMath::Sin(Game.time*5.+k); Tread(V.x+FMath::Cos(A)*R,V.y+FMath::Sin(A)*R,2.2,FMath::Cos(A),FMath::Sin(A),.55*(1.-High/13.),0.); }
            continue;
        }
        if(Form==Kind::Boat || !Lies(V)) continue;
        const double Way=V.speed<-.2?-1.:1.,Push=FMath::Min(1.,FMath::Abs(V.speed)*.25),Half=Type.length*.5,Wide=FMath::Min(Type.width*.5,3.);
        const double Front=Form==Kind::Plane?1.4:Half;
        const double Going=Mine?FMath::Min(1.8,FMath::Abs(V.speed)*.05):0.;
        for(double A=-Front;A<=Front+Going+.01;A+=.5) for(double B=-Wide+.35;B<=Wide-.34;B+=.45)
            Tread(V.x+(Vc*A-0.)*Way-Vs*B,V.y+(Vs*A)*Way+Vc*B,.52,Vc*Way*Push,Vs*Way*Push,.93,0.);
        for(double B:{-1.,1.}) for(double A:{-1.,-.5,0.,.5,1.}) {
            const double Bx=B*FMath::Max(.3,Type.track*.5),Ax=A*FMath::Max(.8,Type.wheelbase*.5);
            Tread(V.x+Vc*Ax-Vs*Bx,V.y+Vs*Ax+Vc*Bx,.30,Vc*Way*Push,Vs*Way*Push,1.,FMath::Abs(V.speed)>.3?.95:.5);
        }
    }
    PlayGrowth(Dt);
    // To the card: only the rows that changed.
    auto* Sheet=GrowthSheets[1].Get();
    for(int J=0;J<growth::Span;) {
        if(!Gr.Dirty[J]) { J++; continue; }
        const int From=J; while(J<growth::Span && Gr.Dirty[J]) Gr.Dirty[J++]=false;
        auto* Copy=static_cast<uint8*>(FMemory::Malloc((J-From)*growth::Span*4)); FMemory::Memcpy(Copy,&Gr.Trail[From*growth::Span],(J-From)*growth::Span*4);
        auto* Region=new FUpdateTextureRegion2D(0,From,0,0,growth::Span,J-From);
        Sheet->UpdateTextureRegions(0,1,Region,growth::Span*4,4,Copy,[](uint8* Data,const FUpdateTextureRegion2D* Regions) { FMemory::Free(Data); delete Regions; });
    }
}

// What answers when he runs or drives through it: leaves fly up, mud splashes, petals and corn whirl, crystals wake up.
void AIslandPilot::PlayGrowth(double Dt)
{
    FGrowth& Gr=Growth;
    if(Dt<=0.) return;
    using Mask=EIslandMask;
    auto& Luck=Effects.Random;
    const auto Some=[&](double A,double B) { return A+(B-A)*Luck.FRand(); };
    const Pose& P=Game.Player();
    const double Speed=FMath::Abs(P.speed),Now=Game.time;
    const bool bFoot=Game.active==Foot;
    const FVector Way(FMath::Cos(P.yaw)*P.speed,FMath::Sin(P.yaw)*P.speed,0.);
    const double Reach=bFoot?.45:FMath::Max(.8,Game.Ride().length*.5);
    const double Under=P.z-FMath::Max(Terrain(P.x,P.y),DrawnLand(P.x,P.y));
    const bool Down=Under<(bFoot?.35:.9),Falls=Gr.bHigh && Down;
    Gr.bHigh=!Down;
    const Pet& Dog=Game.pet;
    const auto Has=[&](ESound S) { return Sounds.Waves[int(S)].Num()>0; };
    // The heaps.
    static const FLinearColor Autumn[]={FLinearColor(.72f,.10f,.03f),FLinearColor(.92f,.33f,.04f),FLinearColor(.96f,.60f,.07f),FLinearColor(.42f,.19f,.07f),FLinearColor(.90f,.44f,.05f)};
    for(int i=0;i<Gr.Heaps.Num() && Gr.HeapRow;i++) {
        auto& Heap=Gr.Heaps[i];
        const double Away=FVector2D(Heap.At.X-P.x,Heap.At.Y-P.y).Size();
        if(Heap.Gone<0.) {
            if(Away>70.) continue;
            const bool Mine=Away<Reach+.62*Heap.Size && FMath::Abs(P.z-Heap.At.Z)<1.6 && (Speed>.8 || Falls);
            const bool His=Dog.on && Dog.speed>1.2 && FVector2D(Heap.At.X-Dog.x,Heap.At.Y-Dog.y).Size()<.3+.5*Heap.Size;
            if(!Mine && !His) continue;
            Heap.Gone=0.;
            const double Power=Mine?FMath::Clamp(2.4+Speed*.34+(Falls?1.6:0.),2.6,9.):2.6;
            const FVector Along=(Mine?Way:FVector(FMath::Cos(Dog.yaw),FMath::Sin(Dog.yaw),0.)*Dog.speed)*.45;
            const int Count=int((Mine?95:55)*FMath::Min(1.5,Heap.Size));
            for(int k=0;k<Count;k++) {
                const double A=Some(0.,6.2832),R=FMath::Sqrt(Some(0.,1.))*Heap.Size*.85;
                const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                Effects.Emit(Heap.At+Out*R+FVector(0.,0.,Some(.08,.45)*Heap.Size),Out*Some(.2,.55)*Power+Along*Some(.3,1.2)+FVector(0.,0.,Some(.45,1.25)*Power),
                    Autumn[k%5]*float(Some(.8,1.15)),Mask::Leaf,Some(1.1,2.3),Some(.055,.095),0.,Some(5.,8.5),Some(-9.,9.));
            }
            const double Pan=0.;
            if(Has(ESound::leaf_burst)) Sounds.Play(ESound::leaf_burst,Mine?.5:.25,Pan,Some(.92,1.1));
            else { Sounds.Play(ESound::debris_patter,Mine?.20:.10,Pan,Some(1.7,2.1)); Sounds.Play(ESound::whoosh,Mine?.13:.06,Pan,Some(1.3,1.5)); }
        } else {
            // It lies flat now; when he has gone on for a bit the wind sweeps it together again.
            const double Before=Heap.Gone;
            if(Before<.5 || Away>9.) Heap.Gone+=Dt;
            const double Flat=FMath::Clamp(Heap.Gone/.35,0.,1.),Back=FMath::SmoothStep(14.,20.,Heap.Gone);
            if(Before<.5 || Heap.Gone>14.) {
                const double High=FMath::Lerp(1.,.14,Flat*(1.-Back)),Broad=FMath::Lerp(1.,1.32,Flat*(1.-Back));
                Gr.HeapRow->UpdateInstanceTransform(i,FTransform(FRotator(0.,Heap.Yaw,0.),Heap.At*100.,FVector(Heap.Size*Broad,Heap.Size*Broad,Heap.Size*High)),false,true,true);
            }
            if(Heap.Gone>=20.) Heap.Gone=-1.;
        }
    }
    // The mud.
    for(auto& Mud:Gr.Muds) {
        if(Now<Mud.Next) continue;
        const double Away=FVector2D(Mud.At.X-P.x,Mud.At.Y-P.y).Size();
        if(Away>50.) { Mud.Next=Now+.4; continue; }
        const auto Splash=[&](const FVector& At,double Power,const FVector& Along,int Count,double Loud) {
            for(int k=0;k<Count;k++) {
                const double A=Some(0.,6.2832); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                const bool Big=k%4==0;
                Effects.Emit(At+Out*Some(.05,.4),Out*Some(.3,1.)*Power+Along*Some(.1,.6)+FVector(0.,0.,Some(.6,1.5)*Power),
                    Mud.bClear?FLinearColor(.80f,.93f,1.f,Big?.45f:.8f):Big?FLinearColor(.17f,.105f,.055f,.8f):FLinearColor(.085f,.050f,.026f,.96f),Big?Mask::Spray:Mask::Drop,Some(.45,.85),Big?.12:Some(.022,.055),Big?.5:.01,13.);
            }
            if(Has(ESound::mud_splash) && !Mud.bClear) Sounds.Play(ESound::mud_splash,Loud,0.,Some(.88,1.14)); else Sounds.Play(ESound::splash_small,Loud*.7,0.,Mud.bClear?Some(1.,1.25):Some(.72,.9));
        };
        if(Down && Away<Mud.Size+(bFoot?0.:Reach*.7) && (Speed>.7 || Falls)) {
            const FVector Feet(P.x,P.y,Mud.At.Z+.04);
            if(bFoot) { Splash(Feet,Falls?4.2:1.5+Speed*.22,Way,Falls?46:16,Falls?.55:.30); Mud.Next=Now+(Falls?.4:FMath::Clamp(.75/FMath::Max(.8,Speed*.55),.16,.5)); }
            else {
                const FVector Side(-FMath::Sin(P.yaw),FMath::Cos(P.yaw),0.);
                for(double D:{-1.,1.}) Splash(Feet+Side*(D*Game.Ride().width*.45),1.6+FMath::Min(5.,Speed*.24),Side*(D*(2.+Speed*.25))+Way*.5,Speed>5.?26:9,.32);
                Mud.Next=Now+.09;
            }
        } else if(Dog.on && Dog.speed>1.5 && FVector2D(Mud.At.X-Dog.x,Mud.At.Y-Dog.y).Size()<Mud.Size) { Splash(FVector(Dog.x,Dog.y,Mud.At.Z+.03),1.5,FVector::ZeroVector,9,.12); Mud.Next=Now+.3; }
    }
    // The fields: what he runs through flies along with him.
    if(Down && Speed>1.) for(int f=0;f<Gr.Fields.Num();f++) if(Gr.Fields[f].IsInside(FVector2D(P.x,P.y))) {
        if(f) Sounds.Hold(ESound::crop_rustle,FMath::Min(.45,.12+Speed*.035),FMath::Clamp(.85+Speed*.02,.85,1.5));
        if(Speed<(bFoot?3.5:2.) || Now<Gr.Petal) break;
        Gr.Petal=Now+(bFoot?.12:FMath::Clamp(.5/Speed,.02,.08));
        static const FLinearColor Tulips[]={FLinearColor(.85f,.04f,.05f),FLinearColor(.95f,.70f,.04f),FLinearColor(1.f,.25f,.42f),FLinearColor(.32f,.08f,.62f),FLinearColor(1.f,.34f,.03f),FLinearColor(.95f,.92f,.84f)};
        static const FLinearColor Corn[]={FLinearColor(.16f,.34f,.05f),FLinearColor(.95f,.66f,.10f),FLinearColor(.28f,.44f,.09f)},Sun[]={FLinearColor(1.f,.62f,.02f),FLinearColor(1.f,.74f,.05f),FLinearColor(.17f,.34f,.06f)};
        for(int k=0;k<(bFoot?2:4);k++) {
            const FLinearColor Tint=f==0?Tulips[Luck.RandRange(0,5)]:f==1?Corn[Luck.RandRange(0,2)]:Sun[Luck.RandRange(0,2)];
            const double A=Some(0.,6.2832); const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
            Effects.Emit(FVector(P.x,P.y,P.z+(f==0?.25:bFoot?.9:1.1)-(bFoot?0.:.3))+Way.GetSafeNormal()*Reach+Out*Some(.2,bFoot?.5:1.2),Out*Some(.6,2.2)+Way*Some(.35,.75)+FVector(0.,0.,Some(1.6,3.6)+Speed*.10),
                Tint,Mask::Leaf,Some(.8,1.6),Some(.035,.075),0.,8.,Some(-10.,10.));
        }
        break;
    }
    // Behind the waterfall.
    if(Gr.Crystals.Num()) {
        const double Away=(FVector(P.x,P.y,P.z)-Gr.Cave).Size(),Before=Gr.Awake;
        if(Away<220.) {
            Gr.Awake=FMath::FInterpTo(Gr.Awake,Away<15.?1.:0.,Dt,Away<15.?1.6:.6);
            if(Before<.12 && Gr.Awake>=.12 && Away<15.) { Sounds.Play(ESound::magic_sparkle,.45); Sounds.Play(ESound::chime_star,.16,0.,.8); }
            for(int k=0;k<Gr.Crystals.Num();k++) if(Gr.Crystals[k]) Gr.Crystals[k]->SetScalarParameterValue(TEXT("Glow"),float(1.1+Gr.Awake*(5.5+1.5*FMath::Sin(Now*1.6+k*2.1))));
        }
    }
}
