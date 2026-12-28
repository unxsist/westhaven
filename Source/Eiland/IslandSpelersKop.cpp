// The faces on the cards: his own head, his clothes to the shoulders and his hat, laid over each other from one sheet (Tools/spelers/koppen.py). The skin,
// the hair and the cloth are white on it and take his colours here. His hair and his hat stand out above the frame, his shoulders stay inside it.
#include "IslandPaint.h"
#include "IslandSpelersSpel.h"
#include "Koppen.inl"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"

using namespace island;

namespace
{
UTexture2D* Sheet1=nullptr; bool bAsked=false;
constexpr double Frame=.275/.33, Low=(1.15-1.115)/.66;        // of the picture: how wide the round frame is, and how much lower than the middle its middle lies
// The shape that is cut out of a picture: the round frame below, and free above it.
TArray<FVector2D> Rand(double D)
{
    const double T=D/Frame, R=D*.5, Up=T*(.5+Low); TArray<FVector2D> Edge;
    for(int i=0;i<=24;i++) { const double A=PI*i/24.; Edge.Add(FVector2D(R*FMath::Cos(A),R*FMath::Sin(A))); }
    Edge.Append({FVector2D(-T*.5,-T*.16),FVector2D(-T*.5,-Up),FVector2D(T*.5,-Up),FVector2D(T*.5,-T*.16)}); return Edge;
}
FVector2D Uv(int Which,const FVector2D& At,double T)
{
    const double P=double(koppen::Px)/koppen::Sheet, Half=.75/koppen::Sheet, U=(Which%koppen::Side)*P, V=(Which/koppen::Side)*P;
    return FVector2D(U+FMath::Clamp((At.X/T+.5)*P,Half,P-Half),V+FMath::Clamp((At.Y/T+.5+Low)*P,Half,P-Half));
}
}

UTexture2D* wie::Koppen()
{
    if(!Sheet1 && !bAsked) { bAsked=true; Sheet1=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Island/Scenery/T_WesthavenKoppen.T_WesthavenKoppen")); if(Sheet1) Sheet1->AddToRoot(); }
    return Sheet1;
}
void wie::KoppenWeg() { if(!Sheet1) return; Sheet1->RemoveFromRoot(); Sheet1=nullptr; bAsked=false; }       // 22 MB that nobody looks at while he plays

// What lies over each other, from the back to the front, and in which colour.
TArray<TPair<int,FLinearColor>> FSketch::KopLagen(const Look& L,double Alpha)
{
    using EDye=AIslandPilot::EDye; const int Head=FMath::Clamp(L.head,0,koppen::Heads-1), Wears=FMath::Clamp(L.outfit,0,koppen::Clothes-1), Hat=FMath::Clamp(L.hat,0,koppen::Hats);
    const FLinearColor Plain(1.f,1.f,1.f,float(Alpha)), Flesh=Ink(AIslandPilot::Dye(EDye::Skin,L.skin),float(Alpha));
    const auto Dyed=[&](EDye List,int Value,unsigned Else) { return Ink(Value>0?AIslandPilot::Dye(List,Value):uint32(Else),float(Alpha)); };       // the first choice of clothes is how they were made
    const int Kind=Hat?FMath::Min(2,koppen::Hides[Hat-1]):0, One=(Kind*koppen::Heads+Head)*3, Two=koppen::Shirt+Wears*4, Three=koppen::Hat+(Hat-1)*3;
    TArray<TPair<int,FLinearColor>> Out{{One,Plain},{One+1,Flesh},{One+2,Ink(AIslandPilot::Dye(EDye::Hair,L.hair),float(Alpha))},
        {Two,Plain},{Two+1,Dyed(EDye::Top,L.top,koppen::ShirtDye[Wears][0])},{Two+2,Dyed(EDye::Lower,L.lower,koppen::ShirtDye[Wears][1])},{Two+3,Flesh}};
    if(Hat) Out.Append({{Three,Plain},{Three+1,Dyed(EDye::Hat,L.hatTint,koppen::HatDye[Hat-1][0])},{Three+2,Ink(koppen::HatDye[Hat-1][1],float(Alpha))}});
    return Out;
}
void FSketch::Kop(const Look& L,double X,double Y,double D,FLinearColor Rim,double Alpha) const
{
    UTexture2D* Page=wie::Koppen(); const FTexture* Skin=Page?Page->GetResource():nullptr;
    if(!Skin) {                                                        // the sheet is not there: as his friends see him on the map
        samen::Face F; F.head=uint8(FMath::Max(0,L.head)); F.hat=uint8(FMath::Max(0,L.hat)); F.skin=uint8(FMath::Max(0,L.skin)); F.hair=uint8(FMath::Max(0,L.hair)); F.top=uint8(FMath::Max(0,L.top)); F.hatTint=uint8(FMath::Max(0,L.hatTint)); Kid(F,0,X,Y,D,Alpha); return;
    }
    Stamp(Dash::Blur,X,Y+D*.03,D*1.34,D*1.34,Ink(0x030c24,float(.55*Alpha))); Disc(X,Y,D+7.,Faded(Rim,Alpha));
    Disc(X,Y,D,Ink(0x4f97ee,float(Alpha))); Stamp(Dash::Glow,X,Y-D*.06,D*.98,D*.98,Ink(0xbfe4ff,float(.75*Alpha)));
    const double T=D/Frame; const TArray<FVector2D> Edge=Rand(D);
    for(const auto& One:KopLagen(L,Alpha)) {
        TArray<FCanvasUVTri> List; const FVector2D Mid(X,Y), Zero(0.,0.);
        for(int i=0;i<Edge.Num();i++) { const FVector2D &A=Edge[i], &B=Edge[(i+1)%Edge.Num()]; FCanvasUVTri Tri; Tri.V0_Pos=Mid*S; Tri.V1_Pos=(Mid+A)*S; Tri.V2_Pos=(Mid+B)*S; Tri.V0_UV=Uv(One.Key,Zero,T); Tri.V1_UV=Uv(One.Key,A,T); Tri.V2_UV=Uv(One.Key,B,T); Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=One.Value; List.Add(Tri); }
        Triangles(List,Skin);
    }
}

// The same face on the painting that Slate draws while the island is being built (IslandTitle.cpp).
int32 wie::Schilder(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,const FSlateBrush& Page,const Look& L,FVector2D Mid,double D,double S)
{
    const FSlateResourceHandle Skin=FSlateApplication::Get().GetRenderer()->GetResourceHandle(Page); if(!Skin.IsValid()) return Layer;
    const double T=D/Frame; const TArray<FVector2D> Edge=Rand(D); const FSlateRenderTransform& Way=G.GetAccumulatedRenderTransform();
    for(const auto& One:FSketch::KopLagen(L,1.)) {
        TArray<FSlateVertex> Points; TArray<SlateIndex> Order; const FColor Tint=One.Value.ToFColor(false);
        const auto Add=[&](FVector2D At) { Points.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Way,FVector2f((Mid+At)*S),FVector2f(Uv(One.Key,At,T)),Tint)); };
        Add(FVector2D(0.,0.)); for(const FVector2D& E:Edge) Add(E);
        for(int i=0;i<Edge.Num();i++) { Order.Add(SlateIndex(0)); Order.Add(SlateIndex(1+i)); Order.Add(SlateIndex(1+(i+1)%Edge.Num())); }
        FSlateDrawElement::MakeCustomVerts(Out,Layer++,Skin,Points,Order,nullptr,0,0);
    }
    return Layer;
}
