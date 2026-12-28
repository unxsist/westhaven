// How the game comes up: a painting of the island while the real one is built, a star that opens on it from the air, and
// the name of the game that drops in. Whatever he presses goes on at once, and it goes on by itself as well. The same star
// closes and opens again to bring him home. Between two jumps over the map the name stands on the dark for a moment.
// Tests, films and measurements never see any of it (Intro.Stage stays 5), unless they ask: -IslandTitle, or title=1.
#include "IslandPaint.h"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "IslandPace.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformSplash.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "RenderingThread.h"
#include "UnrealClient.h"
#include "Widgets/SLeafWidget.h"

#if PLATFORM_WINDOWS
extern "C" __declspec(dllimport) void __stdcall DisableProcessWindowsGhosting();
#endif

using namespace island;

namespace
{
constexpr double Closing=.34, Opening=.55;
// What the camera looks at, how far away it stands, from which side and how high.
constexpr double TitleX=-560., TitleY=470., TitleZ=10., TitleFar=430., TitleFrom=2.3, TitleUp=120.;
// Where the car drives while everything is built, on the desk of 720 high: from the left end to the flag.
constexpr double RoadHalf=250., RoadUp=62.;

// The painting while the machine is still too busy building to draw anything else: Slate draws it by hand.
class SPainting : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SPainting) {} SLATE_END_ARGS()
    void Construct(const FArguments&,UTexture2D* Picture,UTexture2D* Signs)
    {
        SetCanTick(false);
        Painting.SetResourceObject(Picture);
        Plain.TintColor=FLinearColor::White; Plain.DrawAs=ESlateBrushDrawType::RoundedBox; Plain.OutlineSettings.RoundingType=ESlateBrushRoundingType::HalfHeightRadius;
        const auto Sign=[&](FSlateBrush& Into,Dash::Part P) {
            Into.SetResourceObject(Signs); const float N=Dash::Play::Size;
            Into.SetUVRegion(FBox2f(FVector2f(P.X/N,P.Y/N),FVector2f((P.X+P.W)/N,(P.Y+P.H)/N)));
        };
        Sign(Car,Dash::Play::Car); Sign(Flag,Dash::Play::Flag);
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1280.,720.); }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FVector2D Whole(G.GetLocalSize());
        const double S=FMath::Min(Whole.X/1280.,Whole.Y/720.), W=Whole.X/S, H=Whole.Y/S;
        const auto Box=[&](const FSlateBrush& B,double X,double Y,double A,double C,FLinearColor Tint) {
            FSlateDrawElement::MakeBox(Out,Layer++,G.ToPaintGeometry(FVector2D(A*S,C*S),FSlateLayoutTransform(FVector2D((X-A*.5)*S,(Y-C*.5)*S))),&B,ESlateDrawEffect::None,Tint);
        };
        const double Fit=FMath::Max(W/Dash::Logo::PictureWide,H/Dash::Logo::PictureHigh);
        if(Painting.GetResourceObject()) Box(Painting,W*.5,H*.5,Dash::Logo::PictureWide*Fit,Dash::Logo::PictureHigh*Fit,FLinearColor::White);
        const double Y=H-RoadUp, X=W*.5-RoadHalf+2.*RoadHalf*Part;
        Box(Plain,W*.5,Y,2.*RoadHalf+52.,30.,Ink(0x04102d,.72f));
        Box(Plain,(W*.5-RoadHalf-20.+X)*.5,Y,X-W*.5+RoadHalf+20.,18.,Ink(0xffd92e));
        if(Sheet.GetResourceObject()) {              // whose game it is, where FSketch::WieGezicht had him too
            const double D=FMath::Min(210.,H*.29), Fy=H-62.-D*.5-74.; Box(Plain,W*.5,Fy,D+26.,D+26.,FLinearColor::White); Box(Plain,W*.5,Fy,D+14.,D+14.,Frame); Box(Plain,W*.5,Fy,D+7.,D+7.,FLinearColor::White); Box(Plain,W*.5,Fy,D,D,Ink(0x72b4f5));
            Layer=wie::Schilder(Out,Layer,G,Sheet,Face,FVector2D(W*.5,Fy),D,S);
        }
        if(!Car.GetResourceObject()) return Layer;
        Box(Flag,W*.5+RoadHalf+20.,Y-24.,62.,62.*Dash::Play::Flag.H/Dash::Play::Flag.W,FLinearColor::White);
        Box(Car,X,Y-17.,92.,92.*Dash::Play::Car.H/Dash::Play::Car.W,FLinearColor::White);
        return Layer;
    }
    double Part=0.; Look Face; FLinearColor Frame;
    FSlateBrush Painting,Plain,Car,Flag,Sheet;
};
TSharedPtr<SPainting> Wall;
TArray<UTexture2D*> Paints;

// A star of ten points round the middle of the desk, big enough to have the whole desk in it when it is open.
struct FStar
{
    TArray<FVector2D> Edge;
    FStar(double X,double Y,double R,double Turn) { for(int i=0;i<=40;i++) {
        // Between a point and a notch the edge bows a little, so that it stays a friendly star.
        const double At=i*.25, Tip=1.-FMath::Abs(FMath::Frac(At*.5)*2.-1.), Reach=FMath::Lerp(1.,.62,FMath::Pow(FMath::Sin(Tip*PI*.5),1.25)), A=FMath::DegreesToRadians(Turn-90.+At*36.);
        Edge.Add(FVector2D(X+FMath::Cos(A)*R*Reach,Y+FMath::Sin(A)*R*Reach));
    } }
};
}

void AIslandPilot::ShowLoading(double Part)
{
    bank::Loaded(Part); wie::Hap();
    if(Part<=0.) {
#if PLATFORM_WINDOWS
        DisableProcessWindowsGhosting();        // or Windows lays a white sheet with "not responding" over the painting when he presses something while the island is being built
#endif
        const bool Asked=FParse::Param(FCommandLine::Get(),TEXT("IslandTitle"));
        bTitle=!FParse::Param(FCommandLine::Get(),TEXT("IslandNoWake")) && !bTest && !bank::On() && (Asked || !bSession);      // two halves have one picture over both of them (Tools/samen/starter)
        // A half that chose who plays has its own painting now: the picture over both of them has gone by then.
        const bool bPainted=bTitle || (bank::On() && Wie.IsValid());
        if(!bPainted) return;
        Intro.Stage=0;
        if(!GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) return;
        for(const TCHAR* Name:{Dash::Logo::Picture,Dash::Play::Asset}) { auto* Each=LoadObject<UTexture2D>(nullptr,Name); if(Each) Each->AddToRoot(); Paints.Add(Each); }
        if(!Paints[0]) return;
        Wall=SNew(SPainting,Paints[0],Paints[1]);
        if(spelers::Card His; wie::Mijn(His) && wie::Koppen()) { Wall->Sheet.SetResourceObject(wie::Koppen()); Wall->Face=His.look; Wall->Frame=Ink(spelers::Tint[FMath::Clamp(His.kleur,0,spelers::Tints-1)]); }
        GEngine->GameViewport->AddViewportWidgetContent(Wall.ToSharedRef(),100);
    }
    if(!Wall) return;
    Intro.Load=Wall->Part=Part;
    Wall->Invalidate(EInvalidateWidgetReason::Paint);
    // Only the drawing, twice: what Windows has to say waits until there is a game to say it to.
    auto& App=FSlateApplication::Get();
    for(int i=0;i<2;i++) { App.Tick(ESlateTickType::TimeAndWidgets); FlushRenderingCommands(); }
    if(Part<=0.) FPlatformSplash::Hide();       // the small picture Windows shows makes room for the big one
    if(FParse::Param(FCommandLine::Get(),TEXT("IslandTitle"))) {
        TArray<FColor> Seen; FIntVector Size(0,0,0);
        const bool bSeen=App.TakeScreenshot(Wall.ToSharedRef(),Seen,Size);
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_TITLE photograph %d, %d x %d, %d points"),bSeen,Size.X,Size.Y,Seen.Num());
        if(bSeen && Seen.Num()==Size.X*Size.Y && Seen.Num()) { for(FColor& C:Seen) C.A=255; TArray64<uint8> File; FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Seen,File); FFileHelper::SaveArrayToFile(File,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/laden%02d.png"),int(Part*100.)))); }
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_TITLE building, %.0f%%"),Part*100.);
    }
}

void AIslandPilot::HideLoading()
{
    if(!Wall) return;
    if(GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Wall.ToSharedRef());
    Wall.Reset();
    for(auto* Each:Paints) if(Each) Each->RemoveFromRoot();
    Paints.Reset();
}

// Everything has been warmed up. While the last of it comes in, the camera stands where the title will be.
void AIslandPilot::OpenTitle(bool bThenFilm)
{
    Intro.Outside=Game.weather; Intro.Yaw=ViewYaw; Intro.Pitch=ViewPitch; Intro.bFilm=bThenFilm; Intro.bGo=false; Intro.Age=0.;
    Game.weather.Set(Climate::Sunny,10.4);
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}

void AIslandPilot::DropTitle()
{
    Intro.Stage=1; Intro.Age=0.; Intro.Load=1.; bFilm=false;
    Globe.Veil.cover=0.;                     // the star opens on it, so nothing dark has to go away
    Voice.Music(TEXT("mu_walk"));
}

// His own bay from the air: the camera drifts along the coast.
void AIslandPilot::TitleView()
{
    const double T=Intro.Stage==1?Intro.Age:Intro.Stage==2?Intro.Life+Intro.Age:0.;
    const double A=TitleFrom+T*.012, R=TitleFar-T*1.6;
    const FVector Mid(TitleX,TitleY,TitleZ), Eye=Mid+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,TitleUp-T*.7);
    Camera->SetWorldLocationAndRotation(Eye*100.,(Mid-Eye).Rotation());
    Camera->SetFieldOfView(64.f);
    Camera->PostProcessSettings.MotionBlurAmount=0.f;
    ViewClip=.1;
}

// -IslandTitle -IslandTitleShots: photographs of an ordinary start, from the painting to his own street.
static void StartPhoto(const TCHAR* Name)
{
    static const bool Asked=FParse::Param(FCommandLine::Get(),TEXT("IslandTitleShots")); static TSet<FString> Taken;
    if(!Asked || Taken.Contains(Name)) return;
    Taken.Add(Name); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/start-%s.png"),Name),true,false);
}

void AIslandPilot::PlayTitle(double Dt)
{
    auto& T=Intro;
    T.Age+=Dt;
    // In half a screen there is no title: the star opens on the island at once, and on his father's side as soon as he stands beside his child.
    if(T.Stage==0) { if(!bWaking && !Globe.Veil.shut) { T.Stage=4; T.Age=0.; Globe.Veil.cover=0.; } return; }      // and without the dark cloth behind it, as at Stage 3
    if(T.Stage==1) { if(T.Age>5.) StartPhoto(TEXT("5-lang")); else if(T.Age>2.) StartPhoto(TEXT("4-titel")); else if(T.Age>.62) StartPhoto(TEXT("3-valt")); else if(T.Age>.2) StartPhoto(TEXT("2-open")); }
    if(T.Stage==5 || (T.Stage==4 && T.Age>.35)) StartPhoto(TEXT("6-thuis"));
    if(T.Stage==1 && ((T.bGo && T.Age>.3) || T.Age>T.Life)) { T.Stage=2; T.Age=0.; Sounds.Click(ESound::whoosh,.5,1.15); }
    if(T.Stage==1 || T.Stage==2) {
        const Control Still;
        Game.Step(Still,Dt); UpdateWorld(Dt); TitleView();
        if(T.Stage==1 || T.Age<Closing) return;
        // The star is shut: home, to the weather and the time he left, and what he sees there comes in behind it.
        T.Stage=3; T.Age=0.; bTitle=false; bFilm=T.bFilm;
        Game.weather=T.Outside; ViewYaw=T.Yaw; ViewPitch=T.Pitch;
        if(bFilm) { Voice.Music(TEXT("mu_night")); T.Stage=4; return; }
        UpdateWorld(0.);
        if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        if(!bTest) Globe.Veil.Fall(.12,1.2);
        return;
    }
    if(T.Stage==3 && !Globe.Veil.shut) { T.Stage=4; T.Age=0.; Globe.Veil.cover=0.; }
    else if(T.Stage==4 && T.Age>Opening) T.Stage=5;
}

void FSketch::Weg(double Alpha,double Part) const
{
    const double Y=H-RoadUp, X=X0-RoadHalf+2.*RoadHalf*Part;
    Plate(X0,Y,2.*RoadHalf+52.,30.,Ink(0x04102d,float(.72*Alpha)),15.); const double Long=X-X0+RoadHalf+20.;
    Plate(X0-RoadHalf-20.+Long*.5,Y,Long,18.,Faded(Lemon,Alpha),9.);
    const FLinearColor Seen(1.f,1.f,1.f,float(Alpha));
    Mark(Dash::Play::Flag,X0+RoadHalf+20.,Y-24.,62.,90.,3.*Beat,Seen); Mark(Dash::Play::Car,X,Y-17.-1.5*FMath::Abs(FMath::Sin(Now*13.)),92.,92.,FMath::Sin(Now*9.)*1.5,Seen);
}

void FSketch::Curtain()
{
    const auto& T=Pawn->Intro;
    if(T.Stage>=5) {
        // A jump over the map that takes a moment: his name for the place, on the dark.
        const auto& Veil=Pawn->Globe.Veil;
        const double On=glass::Slide(glass::Id(700),Veil.shut && Veil.age>.3?1.:0.,Veil.shut?9.:24.,0.);
        if(On<.02 || Pawn->bWaking || Pawn->bTest) return;
        if(On>.8) StartPhoto(TEXT("7-sprong"));
        Stamp(Dash::Glow,X0,H*.5,760.,520.,Ink(0x2f6fe0,float(.55*On)));
        Logo(X0,H*.5-12.*Beat*.3,400.*(.94+.06*On),On);
        for(int i=0;i<3;i++) { const double Hop=FMath::Max(0.,FMath::Sin(Now*7.-i*.8)); Mark(Dash::Play::Star,X0+(i-1)*52.,H*.5+142.-16.*Hop,42.,42.,0.,FLinearColor(1.f,1.f,1.f,float(On))); }
        return;
    }
    UTexture2D* Painted=T.Stage<=1?Hud->Album(3):nullptr;
    const FTexture* Skin=Painted?Painted->GetResource():nullptr;
    const double Fit=FMath::Max(W/Dash::Logo::PictureWide,H/Dash::Logo::PictureHigh);
    const auto Uv=[&](FVector2D P) { return FVector2D(.5+(P.X-X0)/(Dash::Logo::PictureWide*Fit),.5+(P.Y-H*.5)/(Dash::Logo::PictureHigh*Fit)); };
    const double Diag=FMath::Sqrt(W*W+H*H)*.5, Full=Diag/.60;
    const FLinearColor Night=Ink(0x1553c8);
    // Everything but the star, filled with the painting or with blue, and a bright edge along it.
    const auto Around=[&](double R,double Turn,bool bPainting) {
        const FStar In(X0,H*.5,R,Turn), Rim(X0,H*.5,R+16.,Turn), Out(X0,H*.5,Full*2.4,Turn);
        TArray<FCanvasUVTri> Field,Edge;
        const auto Quad=[&](TArray<FCanvasUVTri>& Into,const FStar& A,const FStar& B,int i,FLinearColor C,bool bUv) {
            const FVector2D P[4]={A.Edge[i],A.Edge[i+1],B.Edge[i+1],B.Edge[i]};
            const auto Tri=[&](int a,int b,int c) {
                FCanvasUVTri One; One.V0_Pos=P[a]*S; One.V1_Pos=P[b]*S; One.V2_Pos=P[c]*S;
                One.V0_UV=bUv?Uv(P[a]):FVector2D(.5,.5); One.V1_UV=bUv?Uv(P[b]):FVector2D(.5,.5); One.V2_UV=bUv?Uv(P[c]):FVector2D(.5,.5);
                One.V0_Color=One.V1_Color=One.V2_Color=C; Into.Add(One);
            };
            Tri(0,1,2); Tri(0,2,3);
        };
        const bool Real=bPainting && Skin;
        for(int i=0;i<40;i++) { Quad(Field,In,Out,i,Real?FLinearColor::White:Night,Real); Quad(Edge,In,Rim,i,Lemon,false); }
        Triangles(Field,Real?Skin:nullptr); Triangles(Edge,nullptr);
    };
    const auto Painting=[&] {
        if(!Skin) { Rect(Night,0.,0.,W,H); return; }
        FCanvasTileItem Item(FVector2D(0.,0.),Skin,FVector2D(W*S,H*S),Uv(FVector2D(0.,0.)),Uv(FVector2D(W,H)),FLinearColor::White);
        Item.BlendMode=SE_BLEND_Opaque; Canvas->DrawItem(Item);
    };
    const auto Road=[&](double Alpha,double Part) { Weg(Alpha,Part); };
    if(T.Stage==0) {
        Painting(); if(T.Load>.8) StartPhoto(TEXT("1-schilderij"));
        Road(1.,glass::Slide(glass::Id(701),T.Load,5.,.62));
        Pawn->HideLoading();
        return;
    }
    if(T.Stage==1 || T.Stage==2) {
        // The name drops in when the star is half open, bounces once and lies still; then the light runs over it.
        const double Age=T.Stage==1?T.Age-.38:9., Away=T.Stage==2?FMath::Clamp(T.Age/.26,0.,1.):0.;
        const double Broad=FMath::Min(760.,W*.60), Mid=H*.40;
        static bool bLanded=false; if(Age<.1) bLanded=false;
        if(Age>0.) {
            const double In=FMath::Clamp(Age/.34,0.,1.), Fall=In*In, After=FMath::Max(0.,Age-.34);
            const double Bounce=After>0.?FMath::Exp(-After*5.2)*FMath::Abs(FMath::Sin(After*9.5))*46.:0., Squash=After>0.?FMath::Exp(-After*9.)*FMath::Cos(After*24.)*.05:0.;
            const double Y=FMath::Lerp(-Broad*.32,Mid,Fall)-Bounce-(Mid+Broad*.4)*Away*Away+2.5*FMath::Sin(Now*1.3);
            if(After>0. && Away<=0.) Stamp(Dash::Rays,X0,Mid,Broad*1.55,Broad*1.55,Ink(0xfff2b0,float(.30*FMath::Min(1.,After*2.))),Now*7.);
            const double Light=FMath::Fmod(FMath::Max(0.,Age-.95),3.4)/.95;
            Logo(X0,Y,Broad*(1.+Squash),1.,Light<1.?Light:-1.);
            if(After>0. && !bLanded) {
                bLanded=true; Pawn->Sounds.Click(ESound::landing_thud,.45,1.2); Pawn->Sounds.Click(ESound::magic_sparkle,.6,1.);
                glass::Burst(X0-Broad*.42,Mid,26,520.,1); glass::Burst(X0+Broad*.42,Mid,26,520.,1);
            }
        }
        // On with it: the big green button beats, and a hand taps it.
        const double Hint=FMath::Clamp((T.Stage==1?T.Age-1.5:0.)*2.5,0.,1.);
        if(Hint>0.) {
            const double Pulse=FMath::Max(0.,FMath::Sin(Now*4.4)), D=(98.+9.*Pulse)*(.7+.3*Hint), Y=H-94.;
            Stamp(Dash::Glow,X0,Y,D*2.3,D*2.3,Ink(0xffffff,float(.5*Hint*Pulse)));
            Coin(X0,Y,D+10.,White,Hint); Coin(X0,Y,D,Grass,Hint); Stamp(Dash::Next,X0+D*.03,Y,D*.62,D*.62,Faded(White,Hint));
            if(Pad) Key(TEXT("A"),X0+D*.46,Y+D*.36,36.,Hint);
            else { const double Tapping=Pulse>.86?.9:1.; Mark(Dash::Play::Hand,X0+D*.46,Y+D*.44,62.*Tapping,62.*Tapping,0.,FLinearColor(1.f,1.f,1.f,float(Hint))); }
        }
        if(T.Stage==1 && T.Age>1.2) { SamenButton(W-130.,H-110.,176.,150.); Finger(); }
        if(T.Stage==1 && T.Age<Opening) { const double K=FMath::Clamp(T.Age/Opening,0.,1.); Around(Full*K*K*1.05,-40.+60.*K,true); Road(1.-FMath::Min(1.,K*2.5),1.); }
        if(T.Stage==2) { const double K=1.-FMath::Clamp(T.Age/Closing,0.,1.); Around(Full*K*K*1.05,50.*(1.-K),false); }
        return;
    }
    if(T.Stage==3) { Rect(Night,0.,0.,W,H); return; }
    const double K=FMath::Clamp(T.Age/Opening,0.,1.);
    Around(Full*K*K*1.05,-40.+60.*K,false);
}
