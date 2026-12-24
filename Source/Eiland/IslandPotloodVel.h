#pragma once
// How the pencil's own files draw: sheets of triangles pulled along a line, in metres. Only for IslandPotloodShow.cpp and IslandPotloodGrond.cpp.
#include "CoreMinimal.h"
#include "IslandPotloodLijn.h"
#include "ProceduralMeshComponent.h"

namespace penshow
{
using namespace island;
using pen::Line; using pen::Node; using pen::Did;
constexpr int SlabLong=40;                                       // metres in one piece of mesh
enum : int32 { HitUndo=100, HitWild, HitRide, HitShut, HitTake=200 };       // a click on the row: a sort by its number, or one of these
// The colours of a line, as they look on a screen: rails, the big tube, and what else there is to it.
struct FCoat { uint32 Rail,Tube,Edge; };
inline const FCoat Coats[6]={{0xffc21a,0xffc21a,0xe5322d},{0xff4a2e,0xffffff,0xffc21a},{0x2f8dff,0xffd02e,0xff5a36},{0xff5fb0,0x7b4be0,0xffd92e},{0x35c96a,0xffffff,0xff7a1a},{0xff8a1c,0x1fb5d8,0xffffff}};
inline FLinearColor Dye(uint32 C,float Shines=0.f) { return FLinearColor(((C>>16)&255)/255.f,((C>>8)&255)/255.f,(C&255)/255.f,1.f-Shines); }
inline FVector V(double X,double Y,double Z) { return FVector(X,Y,Z); }
inline FVector At(const Node& N) { return V(N.x,N.y,N.z); }
inline FVector Way(const Node& N) { return V(N.fx,N.fy,N.fz); }
inline FVector High(const Node& N) { return V(N.ux,N.uy,N.uz); }
inline FVector Side(const Node& N) { return FVector::CrossProduct(High(N),Way(N)); }
inline FTransform Set(const Node& N,double Down) { return FTransform(FRotationMatrix::MakeFromXZ(Way(N),High(N)).ToQuat(),(At(N)-High(N)*Down)*100.); }

struct FSheet {
    TArray<FVector> P,N; TArray<FVector2D> UV; TArray<FLinearColor> C; TArray<int32> I;
    void Quad(int A,int B,int D,int E) { I.Append({A,B,E,A,E,D}); }              // A, B behind; D, E before them
    void Add(const FVector& At1,const FVector& Normal,double U,double W,const FLinearColor& Color) { P.Add(At1*100.); N.Add(Normal); UV.Add({U,W}); C.Add(Color); }
};
struct FRim { double Off,Up,Nx,Ny; FLinearColor Color; };                         // a point of a profile: beside the line, above it, and which way it faces
// Pulls a profile along the line. Points come from left to right over the top.
inline void Pull(FSheet& S,const Line& L,int From,int To,TConstArrayView<FRim> Rim,double Tile=.5,bool bAlong=false)
{
    const int M=Rim.Num(),n=int(L.nodes.size());
    for(int k=From;k<=To;k++) {
        const Node& Q=L.nodes[size_t(k%n)]; const FVector O=At(Q),R=Side(Q),U=High(Q);
        for(int i=0;i<M;i++) S.Add(O+R*Rim[i].Off+U*Rim[i].Up,R*Rim[i].Nx+U*Rim[i].Ny,bAlong?Rim[i].Off*Tile:double(i)/M,bAlong?-k*Tile:k*Tile,Rim[i].Color);
        if(k>From) for(int i=0;i+1<M;i++) { const int A=S.P.Num()-2*M+i; S.Quad(A,A+1,A+M,A+M+1); }
    }
}
inline TArray<FRim> Tube(double Off,double Up,double Round,int Parts,const FLinearColor& Color)
{
    TArray<FRim> Out;
    for(int i=0;i<=Parts;i++) { const double A=2.*PI*i/Parts,Sn=FMath::Sin(A),Cs=FMath::Cos(A); Out.Add({Off+Round*Sn,Up+Round*Cs,Sn,Cs,Color}); }
    return Out;
}
// A bar from one point to another.
inline void Bar(FSheet& S,const FVector& A,const FVector& B,const FVector& Up,double Wide,double Tall,const FLinearColor& Color)
{
    const FVector X=(B-A).GetSafeNormal(),Y=FVector::CrossProduct(Up,X).GetSafeNormal(),Z=FVector::CrossProduct(X,Y);
    const FVector Ring[4]={Y*-Wide+Z*Tall,Y*Wide+Z*Tall,Y*Wide-Z*Tall,Y*-Wide-Z*Tall}; const FVector Face[4]={Z,Y,-Z,-Y};
    for(int i=0;i<4;i++) {
        const int k=S.P.Num(); const FVector &P=Ring[i],&Q=Ring[(i+1)%4];
        S.Add(A+P,Face[i],0.,0.,Color); S.Add(A+Q,Face[i],Wide*2.,0.,Color); S.Add(B+P,Face[i],0.,(B-A).Size(),Color); S.Add(B+Q,Face[i],Wide*2.,(B-A).Size(),Color);
        S.Quad(k,k+1,k+2,k+3);
    }
}
// A round plate, for where two lengths of the big tube are bolted together.
inline void Disc(FSheet& S,const FVector& O,const FVector& Axis,const FVector& R,const FVector& U,double Round,double Half,const FLinearColor& Color)
{
    constexpr int Parts=14;
    for(double E:{-1.,1.}) { const int q=S.P.Num(); for(int i=0;i<Parts;i++) { const double A=2.*PI*i/Parts; S.Add(O+Axis*E*Half+(R*FMath::Sin(A)+U*FMath::Cos(A))*Round,Axis*E,0.,0.,Color); } for(int i=1;i+1<Parts;i++) { if(E<0.) S.I.Append({q,q+i,q+i+1}); else S.I.Append({q,q+i+1,q+i}); } }
    const int q=S.P.Num(); for(int i=0;i<=Parts;i++) { const double A=2.*PI*i/Parts; const FVector D=R*FMath::Sin(A)+U*FMath::Cos(A); S.Add(O-Axis*Half+D*Round,D,0.,0.,Color); S.Add(O+Axis*Half+D*Round,D,0.,0.,Color); }
    for(int i=0;i<Parts;i++) S.Quad(q+2*i,q+2*i+2,q+2*i+1,q+2*i+3);
}
inline FVector Level(const Node& N) { const double L=FMath::Max(.05,FMath::Sqrt(N.fx*N.fx+N.fy*N.fy)); return V(-N.fy/L,N.fx/L,0.); }     // to the right, and flat
enum EStand : int { Pillar, Sole, Trunk, Column, Bunch, Lamp, Flag, Puff, Gold, Gate, StandCount };
enum EShape : int { Head, CarA, CarB, Tail, MineHead, MineCar, MineTail, Duck, Flamingo, Cloud, Bee, Gum, Lapbar, Chair, ChairB, ShapeCount };
// The row: the pictures of pen::Row, and behind them the rubber.
constexpr int RowCount=int(sizeof(island::pen::Row)/sizeof(island::pen::Sort)),RowGum=RowCount,RowAll=RowCount+1;
constexpr double RowTall=150.;                                               // the strip at the bottom where the pictures are
inline int RowOf(island::pen::Sort S) { for(int i=0;i<RowCount;i++) if(island::pen::Row[i]==S) return i; return 0; }
// A lift: his cable, and beside it the one on which the chairs come back. Metres to the right of the line, above it, and round.
constexpr double BackAside=2.8,CableUp=2.3,WheelRound=BackAside*.5;
inline double Bounce(double T) { return T<=0.?0.:T>=1.?1.:1.-FMath::Exp(-7.*T)*FMath::Cos(T*9.); }
}
