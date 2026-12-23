// What moves in the great buildings: the supporters of the stadium who sing, wave and jump, the big screen above them, the nets.
#include "IslandGame.h"
#include "IslandStadionShow.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TextureResource.h"

using namespace island;

namespace plekshow
{
#include "IslandPlekLetters.inl"
enum Page { Club, Scored, Welcome, Score, Save, Clap, Pages, RaceDay=100 };
constexpr int Wide=1024, High=324;
float WideOf(int Code) { for(const auto& L:PlekLetters) if(L.Code==Code) return L.Wide; return .32f; }
int CellOf(int Code) { for(int i=0;i<int(UE_ARRAY_COUNT(PlekLetters));i++) if(PlekLetters[i].Code==Code) return i; return -1; }
// Letters in the middle of X, as high as Size, never wider than Most.
void Write(FCanvas& Canvas,UTexture2D* Letters,const FString& Words,double X,double Y,double Size,const FLinearColor& Tint,double Most)
{
    if(!Letters || !Letters->GetResource()) return;
    double Long=0.;
    for(const TCHAR C:Words) Long+=WideOf(int(C));
    if(Long<=0.) return;
    const double S=FMath::Min(Size,Most/Long);
    double At=X-Long*S*.5;
    for(const TCHAR C:Words) {
        const double W=WideOf(int(C)); const int Cell=CellOf(int(C));
        if(Cell>=0) {
            const FVector2D Uv(Cell%10*.1,Cell/10*.2);
            FCanvasTileItem Item(FVector2D(At+(W-1.)*.5*S,Y-S*.56),Letters->GetResource(),FVector2D(S,S),Uv,Uv+FVector2D(.1,.2),Tint);
            Item.BlendMode=SE_BLEND_Translucent;
            Canvas.DrawItem(Item);
        }
        At+=W*S;
    }
}
}

void AIslandPilot::AnimatePlek(double Dt)
{
    AnimateStadium(Dt);
    AnimateCastle(Dt);
    AnimateLight(Dt);
    AnimateBridges(Dt);
    AnimateRaces(Dt);
    AnimateShip(Dt);
    AnimateField(Dt);
    AnimateRig(Dt);
    AnimatePlanets(Dt);
}

void AIslandPilot::DrawPlekScreen()
{
    using namespace plekshow;
    auto& S=Plek;
    if(!S.Film) {
        const auto Picture=[](const TCHAR* Path) { auto* T=LoadObject<UTexture2D>(nullptr,Path); if(T) T->AddToRoot(); return T; };
        S.Pages=Picture(TEXT("/Game/Plek/T_PlekScherm.T_PlekScherm")); S.Letters=Picture(TEXT("/Game/Plek/T_PlekLetters.T_PlekLetters")); S.Paintings=Picture(TEXT("/Game/Island/Stad/T_StadBord_D.T_StadBord_D"));
        S.Film=NewObject<UTextureRenderTarget2D>(this);
        S.Film->RenderTargetFormat=RTF_RGBA8_SRGB; S.Film->ClearColor=FLinearColor::Black; S.Film->bAutoGenerateMips=true; S.Film->MipsSamplerFilter=TF_Bilinear; S.Film->Filter=TF_Trilinear;
        S.Film->InitAutoFormat(Wide,High); S.Film->UpdateResourceImmediate(true);
        S.Film->AddToRoot();
        S.Board->SetTextureParameterValue(TEXT("Map"),S.Film);
    }
    if(!S.Pages || !S.Pages->GetResource() || !S.Film->GetResource()) return;
    FCanvas Canvas(S.Film->GameThread_GetRenderTargetResource(),nullptr,GetWorld(),GMaxRHIFeatureLevel);
    Canvas.Clear(FLinearColor::Black);
    // While they play: the replay, his face and the score (IslandStadionShow.cpp). The word after a goal and the welcome come first.
    if(Grounds && (S.Page!=Scored || S.PageAge>1.7) && S.Page!=Welcome && S.Page!=RaceDay && Grounds->Screen(Canvas,Wide,High,S.PageAge)) { Canvas.Flush_GameThread(true); S.Film->UpdateResourceImmediate(false); return; }
    const auto Tile=[&](UTexture2D* From,const FVector2D& At,const FVector2D& Size,const FVector2D& A,const FVector2D& B,const FLinearColor& Tint=FLinearColor::White) {
        if(!From || !From->GetResource()) return;
        FCanvasTileItem Item(At,From->GetResource(),Size,A,B,Tint); Item.BlendMode=SE_BLEND_Opaque; Canvas.DrawItem(Item);
    };
    const double Age=S.PageAge;
    // A page comes in from the side; the loud ones beat.
    const bool bLoud=S.Page==Scored || S.Page==Save || S.Page==Clap;
    const double Slide=(1.-FMath::SmoothStep(0.,.35,Age))*Wide, Beat=bLoud?1.+.06*FMath::Abs(FMath::Sin(Age*7.)):1.;
    const FVector2D Uv(S.Page%2*.5,S.Page/2*(324./1024.)), Part(.5,324./1024.);
    if(Slide>0. && S.PageWas>=0 && S.PageWas<Pages) Tile(S.Pages,{Slide-Wide,0.},{double(Wide),double(High)},FVector2D(S.PageWas%2*.5,S.PageWas/2*(324./1024.)),FVector2D(S.PageWas%2*.5,S.PageWas/2*(324./1024.))+Part);   // the page before it goes out on the other side
    else if(Slide>0. && S.PageWas>=Pages && S.PageWas<RaceDay) { const FVector2D Old((S.PageWas-Pages)%2*.5,(S.PageWas-Pages)/2*.2+.021); Tile(S.Paintings,{Slide-Wide,0.},{double(Wide),double(High)},Old,Old+FVector2D(.5,.2*.79)); }
    if(S.Page==RaceDay) {
        // A circuit: the racing cars, his name, and the number of his place while he races.
        const FVector2D Cell(0.,.2);
        const double Move=.2*.21*(.5+.5*FMath::Sin(Age*.4));
        Tile(S.Paintings,{0.,0.},{double(Wide),double(High)},Cell+FVector2D(0.,Move),Cell+FVector2D(.5,Move+.2*.79));
    } else if(S.Page>=Pages) {
        // One of the paintings of the town, slowly moving.
        const int n=S.Page-Pages; const FVector2D Cell(n%2*.5,n/2*.2);
        const double Crop=.2*(1.-.79), Move=Crop*(.5+.5*FMath::Sin(Age*.5));
        Tile(S.Paintings,{Slide,0.},{double(Wide),double(High)},Cell+FVector2D(0.,Move),Cell+FVector2D(.5,Move+.2*.79));
    } else {
        const FVector2D In=Part*(1.-1./Beat)*.5;
        Tile(S.Pages,{Slide,0.},{double(Wide),double(High)},Uv+In,Uv+Part-In);
    }
    const FString Name=FString(UTF8_TO_TCHAR(Saga.look.name.c_str())).ToUpper();
    const FLinearColor Gold(1.f,.52f,.012f);
    if(S.Page==Scored && Age>1.5) {
        // After the word his own name, big, and then the number.
        const bool bName=!Name.IsEmpty() && FMath::Fmod(Age-1.5,3.)<2.;
        const float Night=.02f;
        Tile(S.Pages,{0.,0.},{double(Wide),double(High)},FVector2D(.0,324./1024.),FVector2D(.5,648./1024.),FLinearColor(Night,Night,Night));
        Write(Canvas,S.Letters,bName?Name:FString::FromInt(Game.goals),Wide*.5,High*.55,(bName?250.:320.)*Beat,bName?FLinearColor::White:Gold,Wide*.92);
    }
    if(S.Page==RaceDay) {
        const bool bRuns=Contest.stage==Contest::Running || Contest.stage==Contest::Finished;
        const int Place=Contest.stage==Contest::Finished?Contest.result:Contest.place;
        if(bRuns && Place>0) Write(Canvas,S.Letters,FString::FromInt(Place),Wide*.5,High*.52,330.*(Place==1?1.+.05*FMath::Abs(FMath::Sin(Age*5.)):1.),Place==1?Gold:FLinearColor::White,Wide*.9);
        else if(FMath::Fmod(Age,9.)>4.) { FCanvasTileItem Dark({0.,High*.34},GWhiteTexture,{double(Wide),High*.44},FLinearColor(.004f,.008f,.035f,.62f)); Dark.BlendMode=SE_BLEND_Translucent; Canvas.DrawItem(Dark); }
        if(!(bRuns && Place>0) && FMath::Fmod(Age,9.)>4.) Write(Canvas,S.Letters,Name.IsEmpty()?FString(TEXT("KAMPIOEN")):Name,Wide*.5,High*.55,250.,FLinearColor::White,Wide*.92);
    }
    if(S.Page==Welcome) Write(Canvas,S.Letters,Name.IsEmpty()?FString(TEXT("KAMPIOEN")):Name,Wide*.5,High*.68,190.*(1.+.03*FMath::Sin(Age*5.)),FLinearColor::White,Wide*.9);
    if(S.Page==Score) {
        Write(Canvas,S.Letters,FString::FromInt(Game.goals),Wide*.355,High*.54,250.,FLinearColor::White,240.);
        Write(Canvas,S.Letters,FString::FromInt(Game.keeper.saves),Wide*.645,High*.54,250.,Gold,240.);
    }
    Canvas.Flush_GameThread(true);
    S.Film->UpdateResourceImmediate(false);
}

void AIslandPilot::AnimateStadium(double Dt)
{
    using namespace plekshow;
    auto& S=Plek;
    if(!S.bReady) return;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const double Far=FMath::Min(FVector2D::Distance({P.x,P.y},{PitchX,0.}),FVector2D::Distance({Eye.X,Eye.Y},{PitchX,0.}));
    if(Far>560.) { S.Away+=Dt; S.bIn=false; if(!S.Film && S.Board) { S.Page=Club; DrawPlekScreen(); } S.Goals=Game.goals; S.Held=Game.keeper.held; S.Kicks=Game.keeper.kicks; return; }
    const auto Show=[&](int Page,double) { S.PageWas=S.Page; S.Page=Page; S.PageAge=0.; S.NextDraw=0.; };
    const bool bIn=FMath::Abs(P.x-PitchX)<66. && FMath::Abs(P.y)<44. && P.z<Ground+26.;
    const double Near=FMath::Clamp(1.2-Far/170.,0.,1.);
    // ---- What happens.
    if(bIn && !S.bIn && S.Away>45.) { Show(Welcome,5.); S.Cheer=FMath::Max(S.Cheer,3.2); S.NextWave=5.5; Sounds.Play(ESound::crowd_cheer,.5); Sounds.Play(ESound::kids_yay,.25); }
    S.Away=bIn?0.:S.Away+Dt; S.bIn=bIn;
    if(Game.goals!=S.Goals) {
        S.Goals=Game.goals; S.Cheer=6.5; Show(Scored,7.5); S.NextWave=FMath::Max(S.NextWave,7.);
        Sounds.Play(Sounds.Has(ESound::stadium_roar)?ESound::stadium_roar:ESound::crowd_cheer,.8*FMath::Max(.3,Near)); Sounds.Play(ESound::kids_yay,.35*Near);
        // Paper round him, and fireworks behind the bank with the screen.
        Lore.Confetti=FMath::Max(Lore.Confetti,3.2);
        for(int i=0;i<5;i++) Heavens.Shells.Add({FVector(PitchX+92.+Effects.Random.FRandRange(-6.,6.),-36.+i*18.,Ground+4.),Game.time+.25+i*.32,52.+i%3*9.,uint32(1+Effects.Random.RandRange(1,1<<28))});
        Heavens.Launched+=5;
    }
    if(Game.keeper.held!=S.Held) { S.Held=Game.keeper.held; S.Cheer=FMath::Max(S.Cheer,1.6); Show(Save,3.4); Sounds.Play(Sounds.Has(ESound::stadium_ooh)?ESound::stadium_ooh:ESound::applause_short,.6*Near); Sounds.Play(ESound::ball_kick,.35*Near,0.,.8); }
    if(Game.keeper.kicks!=S.Kicks) { S.Kicks=Game.keeper.kicks; Sounds.Play(ESound::ball_kick,.8,0.,1.05); }
    // His horn, and his whistle: they answer with hands and drums, and a wave sets off.
    if((HornEcho>S.HornWas+.5 || (News.Whistle<Dt*1.5 && Game.active==Foot)) && Far<130.) {
        if(S.Page!=Scored) Show(Clap,3.4);
        S.Cheer=FMath::Max(S.Cheer,2.6); S.NextWave=FMath::Min(S.NextWave,1.8); Sounds.Play(ESound::applause_short,.5*Near); Sounds.Play(Sounds.Has(ESound::stadium_drum)?ESound::stadium_drum:ESound::drum_fill,.45*Near);
    }
    S.HornWas=HornEcho;
    // ---- The supporters.
    S.Cheer=FMath::Max(0.,S.Cheer-Dt);
    S.Joy+=(FMath::Clamp(S.Cheer*.55,0.,1.)-S.Joy)*(1.-FMath::Exp(-Dt*(S.Cheer>0.?7.:1.4)));
    S.NextWave-=Dt; S.WaveAge+=Dt;
    constexpr double Lap=8.;
    if(S.NextWave<=0. && Far<420.) { S.NextWave=24.; S.WaveAge=0.; }
    S.WaveOn=FMath::SmoothStep(0.,.6,S.WaveAge)*(1.-FMath::SmoothStep(Lap*1.55,Lap*1.75,S.WaveAge));
    const double Angle=2.4+S.WaveAge/Lap*2.*PI;
    if(S.FanSkin) {
        S.FanSkin->SetScalarParameterValue(TEXT("Joy"),float(S.Joy)); S.FanSkin->SetScalarParameterValue(TEXT("WaveOn"),float(S.WaveOn)); S.FanSkin->SetScalarParameterValue(TEXT("WaveAt"),float(FMath::Fmod(Angle,2.*PI)));
        S.FanSkin->SetVectorParameterValue(TEXT("Him"),bIn?FLinearColor(float(P.x-PitchX),float(P.y),0.f,0.f):FLinearColor(9999.f,9999.f,0.f,0.f));
    }
    if(S.WaveOn>.05) {
        // The whoosh of it, as it comes past.
        const double Off=FMath::Abs(FMath::FindDeltaAngleRadians(Angle,FMath::Atan2(P.y,P.x-PitchX)));
        Sounds.Hold(ESound::crowd_stadium,Near*S.WaveOn*(.35+.45*FMath::Exp(-FMath::Square(Off/.6))),1.12);
    }
    Sounds.Hold(ESound::crowd_stadium,Near*(.22+.5*S.Joy));
    if(S.Flags && S.FlagRest.Num() && Far<330.) {
        TArray<FTransform> Now; Now.Reserve(S.FlagRest.Num());
        for(int i=0;i<S.FlagRest.Num();i++) {
            const FTransform& R=S.FlagRest[i];
            const double A=(16.+16.*S.Joy)*FMath::Sin(Game.time*(1.7+.9*S.Joy+.13*(i%5))+i*1.9);
            Now.Add(FTransform(R.GetRotation()*FRotator(A,8.*FMath::Cos(Game.time*1.3+i),0.).Quaternion(),R.GetLocation()+FVector(0.,0.,12.*S.Joy*FMath::Abs(FMath::Sin(Game.time*6.+i))),R.GetScale3D()));
        }
        S.Flags->BatchUpdateInstancesTransforms(0,Now,false,true,false);
    }
    // ---- The nets: a bulge where the ball flew in, and out of the way of a car.
    for(int k=0;k<2;k++) if(auto* Net=S.Nets[k]) {
        const auto& N=Game.keeper.net[k];
        const double Line=Keeper::GoalX(k);
        const bool bCar=Game.active!=Foot && FMath::Abs(P.x-Line)<7.+FMath::Abs(P.speed)*.35 && FMath::Abs(P.y)<6.5 && P.z<Ground+4.;
        S.Lift[k]=FMath::FInterpTo(S.Lift[k],bCar?1.:0.,Dt,bCar?9.:1.7);
        if(N.hits!=S.Hits[k]) { S.Hits[k]=N.hits; S.Shake[k]=1.; }
        S.Shake[k]*=FMath::Exp(-Dt*2.6);
        Net->SetVectorParameterValue(TEXT("Hit"),FLinearColor(float(N.x*100.),float(N.y*100.),float(N.z*100.),0.f));
        Net->SetScalarParameterValue(TEXT("Push"),float(N.push*78.)); Net->SetScalarParameterValue(TEXT("Shake"),float(S.Shake[k])); Net->SetScalarParameterValue(TEXT("Lift"),float(S.Lift[k]));
    }
    // ---- The screen. Drawn ten times a second at most, and seldom when nothing on it moves.
    if(!S.Board) return;
    S.PageAge+=Dt; S.NextDraw-=Dt;
    const double Stay=S.Page==Scored?8.5:S.Page==Welcome?5.:S.Page==Save || S.Page==Clap?3.4:S.Page==Score?7.:9.;
    if(S.Page<0 || S.PageAge>Stay) {
        // The score after whatever happened, and by turns the club, the paintings and the score.
        const int Turn[]={Club,Score,Pages+9,Score,Pages+4,Club,Score,Pages+2};
        S.PageWas=S.Page;
        if(S.Page==Scored || S.Page==Save) S.Page=Score; else S.Page=Turn[S.PageNext++%UE_ARRAY_COUNT(Turn)];
        S.PageAge=0.; S.NextDraw=0.;
    }
    if(S.NextDraw<=0.) {
        const bool bMoves=(Grounds && Grounds->Moving()) || S.PageAge<.5 || S.Page==Scored || S.Page==Save || S.Page==Clap || S.Page==Welcome || S.Page>=Pages;
        S.NextDraw=bMoves?.033:1.;
        DrawPlekScreen();
    }
}

// The lights on the bridges burn round him as he drives over; when he comes on, and when he sounds his horn, a wave of them runs away
// to both ends.
void AIslandPilot::AnimateBridges(double Dt)
{
    auto& S=Plek;
    const Pose& P=Game.Player();
    const bool bHorn=HornEcho>S.HornOnBridge+.5;
    S.HornOnBridge=HornEcho;
    for(int k=0;k<2;k++) if(S.Bulbs[k]) {
        const double A=k?EastBridgeStart:-680.,B=k?EastBridgeEnd:-141.,Y=k?-90.:242.,Deck=k?Crossing(P.x):Bridge(P.x);
        const bool bOver=P.x>A+4. && P.x<B-4., bOn=bOver && FMath::Abs(P.y-Y)<(k?12.5:9.2) && P.z>Deck-2. && P.z<Deck+7.;
        const bool bFlies=P.x>A && P.x<B && FMath::Abs(P.y-Y)<16. && P.z>Deck+7. && P.z<Deck+(k?112.:84.);
        const bool bCame=(bOn || bFlies) && !S.bOnBridge[k];
        if(bCame && S.RunAge[k]>6.) { S.RunAge[k]=0.; S.RunFrom[k]=P.x; Sounds.Play(ESound::magic_sparkle,.35); }
        if((bOn || bFlies) && bHorn) { S.RunAge[k]=0.; S.RunFrom[k]=P.x; Sounds.Play(ESound::magic_sparkle,.5,0.,1.15); }
        S.bOnBridge[k]=bOn || bFlies;
        const bool bBusy=S.RunAge[k]<9. || S.bOnBridge[k];
        S.RunAge[k]+=Dt;
        if(!bBusy) { S.Bulbs[k]->SetScalarParameterValue(TEXT("Run"),0.f); S.Bulbs[k]->SetScalarParameterValue(TEXT("Near"),0.f); continue; }
        S.Bulbs[k]->SetVectorParameterValue(TEXT("At"),FLinearColor(float(P.x),float(S.RunFrom[k]),float(S.RunAge[k]*105.),0.f));
        S.Bulbs[k]->SetScalarParameterValue(TEXT("Run"),float(FMath::SmoothStep(0.,.3,S.RunAge[k])*(1.-FMath::SmoothStep(5.,8.5,S.RunAge[k]))));
        S.Bulbs[k]->SetScalarParameterValue(TEXT("Near"),S.bOnBridge[k]?1.f:0.f);
    }
}
