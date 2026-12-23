// The flowers that stand in the grass all over the island: a patch of daisies and a patch of poppies. Real
// petals, hearts, stems and leaves. Those of the library are cut from a few flat cards, and at the height of
// his eyes they looked like torn rags. Each patch is some 400 triangles and wears M_Leaf (IslandKit.inl,
// Dressed), so it moves in the wind, catches the snow and goes dark at night like all that grows.
#include "IslandGame.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace
{
// The paints: from deep in the flower to the tip of the petal.
enum { Stem,Leafy,Snowy,Sunny,Rosy,Lilac,Sky,Amber,Honey,Cocoa,Own,Dusk,Paintpots };
constexpr int Pots[Paintpots][2]={{0x274a1a,0x7ba644},{0x34581e,0x86ab46},{0xc4bda8,0xf6f3ea},{0xd08a12,0xf7cf3a},{0xbe4a80,0xf29cc2},{0x744ab4,0xb894ea},
    {0x3a5cc0,0x86a9f4},{0xc25414,0xf59a4c},{0xb87010,0xf5bd2c},{0x4a2410,0x96521e},{0xb4b4b4,0xffffff},{0x141a0e,0x303c1e}};

struct FPetals
{
    FMeshDescription Desc;
    FStaticMeshAttributes Parts{Desc};
    FPolygonGroupID Whole;
    explicit FPetals(FName Slot)
    {
        Parts.Register();
        Parts.GetVertexInstanceUVs().SetNumChannels(1);
        Whole=Desc.CreatePolygonGroup();
        Parts.GetPolygonGroupMaterialSlotNames()[Whole]=Slot;
    }
    // One triangle in metres, its front to the side of its normals; `Light` is how far from deep to tip each corner is.
    void Face(int Pot,const FVector& A,const FVector& B,const FVector& C,const FVector& Na,const FVector& Nb,const FVector& Nc,double La,double Lb,double Lc)
    {
        struct FCorner { FVector At,Out; double Light; } Corner[3]={{A,Na,La},{B,Nb,Lb},{C,Nc,Lc}};
        if(FVector::DotProduct(FVector::CrossProduct(C-A,B-A),Na+Nb+Nc)<0.) Swap(Corner[1],Corner[2]);
        FVertexInstanceID Ids[3];
        for(int k=0;k<3;k++) {
            const FVertexID Point=Desc.CreateVertex();
            Parts.GetVertexPositions()[Point]=FVector3f(Corner[k].At*100.);
            Ids[k]=Desc.CreateVertexInstance(Point);
            const FVector Out=Corner[k].Out.GetSafeNormal();
            Parts.GetVertexInstanceNormals()[Ids[k]]=FVector3f(Out);
            Parts.GetVertexInstanceTangents()[Ids[k]]=FVector3f(FVector::CrossProduct(FVector(.02,1.,.01),Out).GetSafeNormal());
            Parts.GetVertexInstanceBinormalSigns()[Ids[k]]=1.f;
            Parts.GetVertexInstanceUVs().Set(Ids[k],0,FVector2f(float((Pot+.5)/double(Paintpots)),float(.07+.86*Corner[k].Light)));
            Parts.GetVertexInstanceColors()[Ids[k]]=FVector4f(1.f,1.f,1.f,1.f);
        }
        Desc.CreateTriangle(Whole,MakeArrayView(Ids,3));
    }
};
}

UTexture2D* FlowerPaints()
{
    constexpr int Steps=16;
    auto* Sheet=UTexture2D::CreateTransient(Paintpots,Steps,PF_B8G8R8A8);
    if(!Sheet) return nullptr;
    Sheet->SRGB=true; Sheet->NeverStream=true; Sheet->AddressX=TA_Clamp; Sheet->AddressY=TA_Clamp;
    auto& Bulk=Sheet->GetPlatformData()->Mips[0].BulkData;
    auto* Dots=static_cast<FColor*>(Bulk.Lock(LOCK_READ_WRITE));
    for(int y=0;y<Steps;y++) for(int x=0;x<Paintpots;x++) {
        const auto Mix=[&](int Shift) { return uint8(FMath::Lerp(double((Pots[x][0]>>Shift)&255),double((Pots[x][1]>>Shift)&255),y/(Steps-1.))); };
        Dots[y*Paintpots+x]=FColor(Mix(16),Mix(8),Mix(0),255);
    }
    Bulk.Unlock();
    Sheet->UpdateResource();
    return Sheet;
}

UStaticMesh* FlowerBed(bool Poppies)
{
    const FName Slot(Poppies?TEXT("foliage_herbs_own"):TEXT("foliage_flowers_own"));
    FPetals Bed(Slot);
    FRandomStream Luck(Poppies?41:40);
    const FVector Up(0.,0.,1.);
    const int Flowers=Poppies?9:12;
    static const int Daisy[]={Snowy,Sunny,Rosy,Snowy,Lilac,Sunny,Rosy,Snowy,Sky,Amber};
    for(int i=0;i<Flowers;i++) {
        // Spread over a round patch, the tall ones in the middle; every stem leans a little outward.
        const double Way=i*2.39996+Luck.FRandRange(-.3,.3), Far=.62*FMath::Sqrt((i+.35)/Flowers);
        const double High=(Poppies?.74:.56)*(1.-.4*Far)*Luck.FRandRange(.8,1.08);
        const FVector Foot(Far*.8*FMath::Cos(Way),Far*.8*FMath::Sin(Way),-.06), Head(Far*1.12*FMath::Cos(Way),Far*1.12*FMath::Sin(Way),High);
        for(int k=0;k<2;k++) {
            const FVector Wide=FVector(FMath::Cos(Way+k*HALF_PI),FMath::Sin(Way+k*HALF_PI),0.)*(Poppies?.0085:.007);
            const FVector Side=Up+FVector(-Wide.Y,Wide.X,0.)*60.;
            Bed.Face(Stem,Foot-Wide,Foot+Wide,Head+Wide*.7,Side,Side,Side,0.,0.,.6);
            Bed.Face(Stem,Foot-Wide,Head+Wide*.7,Head-Wide*.7,Side,Side,Side,0.,.6,.6);
        }
        // Two leaves low on the stem, folded along the middle.
        for(int k=0;k<2;k++) {
            const double Turn=Way+1.1+k*PI+Luck.FRandRange(-.5,.5), Long=Luck.FRandRange(.16,.25);
            const FVector Along(FMath::Cos(Turn),FMath::Sin(Turn),0.), Wide(-Along.Y,Along.X,0.);
            const FVector Root=FMath::Lerp(Foot,Head,.16+.18*k), Tip=Root+Along*Long+Up*(Long*.35), Mid=Root+Along*(Long*.5)+Up*(Long*.42);
            for(double E:{-1.,1.}) Bed.Face(Leafy,Root,Mid+Wide*(E*Long*.2)+Up*.012,Tip,Up,Up-Wide*(E*.35),Up+Along*.3,.1,.6,1.);
        }
        // The flower looks up, and a little to the outside.
        const FVector Axis=(Up+FVector(FMath::Cos(Way),FMath::Sin(Way),0.)*Luck.FRandRange(.15,.55)).GetSafeNormal();
        const FVector Right=FVector::CrossProduct(Axis,FVector(-FMath::Sin(Way),FMath::Cos(Way),0.)).GetSafeNormal(), Front=FVector::CrossProduct(Axis,Right);
        const double Size=(Poppies?.112:.098)*Luck.FRandRange(.85,1.15);
        const auto At=[&](double Round,double Reach,double Lift) { return Head+(Right*FMath::Cos(Round)+Front*FMath::Sin(Round))*(Reach*Size)+Axis*(Lift*Size); };
        const auto Lean=[&](double Round,double Open) { return Axis*Open-(Right*FMath::Cos(Round)+Front*FMath::Sin(Round))*(1.-Open); };
        if(Poppies) {
            // Five broad petals in a cup. White here: each patch picks its own colour (M_Leaf, Petals).
            for(int k=0;k<5;k++) {
                const double A=k*2.*PI/5., W=.66, Skew=.10*(k%2?1.:-1.);
                const FVector Root=At(A,.10,0.), L=At(A-W,.78,.42+Skew), R=At(A+W,.78,.42-Skew), Tl=At(A-W*.52,1.06,.86+Skew), Tr=At(A+W*.52,1.06,.86-Skew), Top=At(A,1.16,.80);
                const FVector Low=Lean(A,.8), Rim=Lean(A,.55);
                Bed.Face(Own,Root,L,R,Low,Rim,Rim,0.,.7,.7); Bed.Face(Own,L,Tl,Top,Rim,Rim,Rim,.7,1.,1.);
                Bed.Face(Own,L,Top,R,Rim,Rim,Rim,.7,1.,.7); Bed.Face(Own,R,Top,Tr,Rim,Rim,Rim,.7,1.,1.);
            }
            for(int k=0;k<6;k++) Bed.Face(Dusk,At(k*PI/3.,.24,.10),At((k+1)*PI/3.,.24,.10),At(0.,0.,.40),Lean(k*PI/3.+PI,.6),Lean((k+1)*PI/3.+PI,.6),Axis,0.,0.,1.);
        } else {
            const int Pot=Daisy[i%10], Heart=Pot==Sunny?Cocoa:Honey;
            for(int k=0;k<9;k++) {
                const double A=k*2.*PI/9.+Luck.FRandRange(-.06,.06), W=.27, Drop=Luck.FRandRange(-.10,.06);
                const FVector Root=At(A,.12,0.), L=At(A-W,.72,.13+Drop*.5), R=At(A+W,.72,.13+Drop*.5), Tip=At(A,1.08,.08+Drop);
                Bed.Face(Pot,Root,L,R,Lean(A,.9),Lean(A-.8,.8),Lean(A+.8,.8),0.,.8,.8); Bed.Face(Pot,L,Tip,R,Lean(A-.8,.8),Axis,Lean(A+.8,.8),.8,1.,.8);
            }
            for(int k=0;k<6;k++) Bed.Face(Heart,At(k*PI/3.,.30,.05),At((k+1)*PI/3.,.30,.05),At(0.,0.,.22),Lean(k*PI/3.+PI,.6),Lean((k+1)*PI/3.+PI,.6),Axis,.2,.2,1.);
        }
    }
    // Blades of grass between the stems, so that the patch stands in the meadow and not on it.
    for(int i=0;i<(Poppies?14:10);i++) {
        const double Way=Luck.FRandRange(0.,6.283), Far=.64*FMath::Sqrt(Luck.FRand()), Turn=Luck.FRandRange(0.,6.283), High=Luck.FRandRange(.2,.42);
        const FVector Foot(Far*FMath::Cos(Way),Far*FMath::Sin(Way),-.04), Wide=FVector(FMath::Cos(Turn),FMath::Sin(Turn),0.)*.011, Bend=FVector(-FMath::Sin(Turn),FMath::Cos(Turn),0.)*(High*.4);
        const FVector Mid=Foot+Bend*.3+Up*(High*.6), Tip=Foot+Bend+Up*High;
        Bed.Face(Stem,Foot-Wide,Foot+Wide,Mid,Up,Up,Up,.1,.1,.6); Bed.Face(Stem,Foot+Wide,Tip,Mid,Up,Up,Up,.1,1.,.6);
    }
    auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Mesh->NeverStream=true;
    Mesh->GetStaticMaterials().Add(FStaticMaterial(nullptr,Slot));
    Mesh->GetStaticMaterials().Last().UVChannelData=FMeshUVChannelInfo(1.f);      // else the texture streaming stops over it at the first picture
    UStaticMesh::FBuildMeshDescriptionsParams How;
    How.bFastBuild=true; How.bMarkPackageDirty=false; How.bBuildSimpleCollision=false; How.bCommitMeshDescription=false;
    Mesh->BuildFromMeshDescriptions({&Bed.Desc},How);
    return Mesh;
}
