#include "IslandGame.h"
#include "IslandAlbum.h"
#include "IslandThuis.h"
#include "IslandView.h"
#include "Async/Async.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "RHIGPUReadback.h"
#include "RenderingThread.h"
#include "TextureResource.h"
#if __has_include("IslandSamenBank.h")
#include "IslandSamenBank.h"
#define ALBUM_SAVED bank::Folder()                                                       // his father keeps his own book
#else
#define ALBUM_SAVED FPaths::ProjectSavedDir()
#endif

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)
using namespace island;

namespace AlbumWork
{
// Half as wide and half as high, down to a few pixels: without these a photograph on a wall far away glitters.
void Smaller(FAlbum::FMade& M)
{
    int W=M.W, H=M.H; int64 From=0;
    while(W>4 && H>4) {
        const int w=W/2, h=H/2; const int64 To=From+int64(W)*H*4;
        M.Pixels.SetNumUninitialized(int(To+int64(w)*h*4));
        const uint8* A=M.Pixels.GetData()+From; uint8* B=M.Pixels.GetData()+To;
        for(int y=0;y<h;y++) for(int x=0;x<w;x++) for(int c=0;c<4;c++) {
            const uint8* P=A+(int64(y*2)*W+x*2)*4+c;
            *B++=uint8((int(P[0])+P[4]+P[int64(W)*4]+P[int64(W)*4+4]+2)>>2);
        }
        From=To; W=w; H=h;
    }
}
// The picture was made twice as large as it is kept: that takes the jagged edges away.
void Shrink(const TArray<uint8>& In,int W,int H,TArray<uint8>& Out)
{
    Out.SetNumUninitialized(W*H);                                                   // (W/2)*(H/2)*4
    uint8* B=Out.GetData();
    for(int y=0;y<H/2;y++) for(int x=0;x<W/2;x++) {
        for(int c=0;c<3;c++) { const uint8* P=In.GetData()+(int64(y*2)*W+x*2)*4+c; *B++=uint8((int(P[0])+P[4]+P[int64(W)*4]+P[int64(W)*4+4]+2)>>2); }
        *B++=255;
    }
}
UTexture2D* Texture(const FAlbum::FMade& M)
{
    UTexture2D* T=UTexture2D::CreateTransient(M.W,M.H,PF_B8G8R8A8);
    if(!T) return nullptr;
    T->SRGB=true; T->NeverStream=true; T->Filter=TF_Trilinear; T->AddressX=T->AddressY=TA_Clamp;
    FTexturePlatformData* D=T->GetPlatformData();
    int W=M.W, H=M.H; int64 From=0;
    for(int Level=0;;Level++) {
        const int64 Size=int64(W)*H*4;
        if(From+Size>M.Pixels.Num()) break;
        if(Level) D->Mips.Add(new FTexture2DMipMap(W,H,1));
        auto& Mip=D->Mips[Level];
        Mip.BulkData.Lock(LOCK_READ_WRITE);
        FMemory::Memcpy(Mip.BulkData.Realloc(Size),M.Pixels.GetData()+From,Size);
        Mip.BulkData.Unlock();
        if(W<=4 || H<=4) break;
        From+=Size; W/=2; H/=2;
    }
    T->UpdateResource();
    return T;
}
const FName Sorts[]={TEXT("plek"),TEXT("ster"),TEXT("taart"),TEXT("hockey"),TEXT("rit"),TEXT("schip"),TEXT("reis"),TEXT("highfive"),TEXT("race"),TEXT("samenrit"),TEXT("selfie"),TEXT("vuurwerk"),TEXT("bouwen"),TEXT("trampoline"),TEXT("golf"),TEXT("toneel"),TEXT("ijs"),TEXT("ballon"),TEXT("boer"),TEXT("vloer"),TEXT("knuffel"),TEXT("hokje"),TEXT("zwemdier"),TEXT("kussen")};
}

// ---- Taking one

void AIslandPilot::AlbumSnap(FName Why,int With) { AlbumAsk(Why,With,-1,.25); }

void AIslandPilot::AlbumAsk(FName Why,int With,int Place,double Wait)
{
    if(!Album || Album->SoonIn>=0. || Album->Stage) return;
    if(Game.time-Album->Last<20. && Album->Last<=Game.time) return;
    FAlbum& A=*Album;
    A.Soon=Why; A.SoonWith=With; A.SoonPlace=Place; A.SoonIn=Wait;
}

// Where the photographer stands: before his face when that is possible, with the place behind him, and never with a wall in between.
bool AIslandPilot::AlbumStand(int With,int Place,FVector& From,FVector& To) const
{
    if(Album->Why==TEXT("wonder") && RegieStand(From,To)) return true;                 // with what he met beside him (IslandRegieShow.cpp)
    const bool bWalks=Game.active==Foot;
    const Pose& P=Game.Player();
    const double Long=bWalks?0.:Game.Ride().length;
    FVector At(P.x,P.y,P.z+(bWalks?.86:FMath::Min(1.6,.35+Long*.12)));
    double Face=P.yaw, Off=bWalks?2.55:1.6+Long*1.05, Up=bWalks?.35:.5+Long*.10;
    if(const auto& Two=Game.twosome; Album->Why==TEXT("samen") && Two.Busy() && Two.what==Twosome::Does::Selfie) Face=(Two.first?Two.me:Two.you).yaw;      // both look into the camera of whoever holds it
    if(Album->Why==TEXT("taart")) Face+=1.35;                                       // from the side: before him stands the oven
    if(HomeOthers.IsValidIndex(With)) {                                             // both of them, side by side in the picture
        const FVector Him=HomeOthers[With].At;
        const double Apart=FVector::Dist2D(Him,At);
        if(Apart<9.) { At=(At+Him+FVector(0.,0.,.86))*.5; Off=FMath::Max(Off,1.9+Apart*1.15); }
    }
    const double Behind=Place>=0?[&] { const Pose Q=Trip(Place).start; return FMath::Atan2(Q.y-P.y,Q.x-P.x); }():0.;
    const bool bPlace=Place>=0 && FMath::Square(Trip(Place).start.x-P.x)+FMath::Square(Trip(Place).start.y-P.y)>100.;
    double Best=-9.;
    for(int i=0;i<24;i++) {
        const double Yaw=Face+(i+.5)*UE_DOUBLE_PI/12., C=FMath::Cos(Yaw-Face);
        double Good=.9*C+(bPlace?-.5*FMath::Cos(Yaw-Behind):0.);
        if(!bWalks) Good=1.-FMath::Abs(FMath::Abs(Wrap(Yaw-Face))-.62);               // a ride looks best from in front, a little aside
        if(Good<=Best) continue;
        FVector Eye=At+FVector(FMath::Cos(Yaw)*Off,FMath::Sin(Yaw)*Off,Up);
        Eye.Z=FMath::Max(Eye.Z,FMath::Max(Terrain(Eye.X,Eye.Y),0.)+.45);
        const double Free=sight::Open(Game,{At.X,At.Y,At.Z+.15},{Eye.X,Eye.Y,Eye.Z});
        if(Free<.62) continue;
        if(Free<.98) { Eye=At+(Eye-At)*(Free-.05); Good-=.35; if(Good<=Best) continue; }
        Best=Good; From=Eye;
    }
    To=At+FVector(0.,0.,bWalks?.06:0.);
    return Best>-9.;
}

void AIslandPilot::AlbumShoot()
{
    FAlbum& A=*Album;
    FVector From,To;
    if(!AlbumStand(A.With,A.Place,From,To)) { A.Stage=0; return; }
    if(!A.Lens.IsValid()) {
        auto* Film=NewObject<UTextureRenderTarget2D>(this);
        Film->RenderTargetFormat=RTF_RGBA8_SRGB; Film->ClearColor=FLinearColor::Black;
        Film->InitAutoFormat(FAlbum::Wide*2,FAlbum::High*2); Film->UpdateResourceImmediate(true);
        auto* Filmer=NewObject<USceneCaptureComponent2D>(this);
        Filmer->bCaptureEveryFrame=false; Filmer->bCaptureOnMovement=false; Filmer->bAlwaysPersistRenderingState=true;
        Filmer->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR; Filmer->TextureTarget=Film;
        Filmer->ShowFlags.SetLumenGlobalIllumination(false); Filmer->ShowFlags.SetLumenReflections(false);
        Filmer->ShowFlags.SetMotionBlur(false); Filmer->ShowFlags.SetVolumetricFog(false); Filmer->ShowFlags.SetDepthOfField(false); Filmer->ShowFlags.SetTemporalAA(false);
        Filmer->RegisterComponent();
        A.Lens=TStrongObjectPtr<USceneCaptureComponent2D>(Filmer);
    }
    auto* Kiek=A.Lens.Get();
    Kiek->PostProcessSettings=Camera->PostProcessSettings; Kiek->PostProcessBlendWeight=1.f;
    auto& Look=Kiek->PostProcessSettings;
    Look.bOverride_AutoExposureSpeedUp=Look.bOverride_AutoExposureSpeedDown=true; Look.AutoExposureSpeedUp=Look.AutoExposureSpeedDown=60.f;
    Look.AutoExposureBias-=float(.9*Game.weather.Night()); Look.BloomIntensity*=.5f;
    // The capture does without bounced light, so its shadows get a little help.
    Look.bOverride_ColorGammaShadows=Look.bOverride_ColorCorrectionShadowsMax=true; Look.ColorGammaShadows=FVector4(1.,1.,1.,1.3); Look.ColorCorrectionShadowsMax=.35f;
    Kiek->FOVAngle=Game.active==Foot?58.f:62.f;
    Kiek->SetWorldTransform(Aan(FTransform((To-From).Rotation(),From*100.),Game.aboard));
    Kiek->CaptureSceneDeferred();
}

// The picture comes back from the card a few frames later, without anybody waiting for it, and is written beside the game.
void AIslandPilot::AlbumDevelop(double Dt)
{
    FAlbum& A=*Album;
    A.Wait+=Dt;
    if(A.Stage==1) {                                                                // the card is drawing it now
        if(A.Wait<.07) return;
        auto* Film=Cast<UTextureRenderTarget2D>(A.Lens->TextureTarget);
        FTextureRenderTargetResource* Card=Film?Film->GameThread_GetRenderTargetResource():nullptr;
        if(!Card) { A.Stage=0; return; }
        A.Back=MakeShared<FRHIGPUTextureReadback,ESPMode::ThreadSafe>(TEXT("Fotoboek"));
        A.Raw=MakeShared<FAlbum::FMade,ESPMode::ThreadSafe>(); A.Raw->W=FAlbum::Wide*2; A.Raw->H=FAlbum::High*2;
        ENQUEUE_RENDER_COMMAND(FotoboekCopy)([Card,Back=A.Back](FRHICommandListImmediate& RHICmdList) {
            FRHITexture* Source=Card->GetRenderTargetTexture();
            if(!Source) return;
            RHICmdList.Transition(FRHITransitionInfo(Source,ERHIAccess::Unknown,ERHIAccess::CopySrc));
            Back->EnqueueCopy(RHICmdList,Source);
            RHICmdList.Transition(FRHITransitionInfo(Source,ERHIAccess::CopySrc,ERHIAccess::SRVMask));
        });
        A.Stage=2; A.Wait=0.;
        return;
    }
    if(A.Stage==2) {
        if(A.Wait>3.) { A.Stage=0; A.Back.Reset(); return; }                         // it never came: no photograph
        ENQUEUE_RENDER_COMMAND(FotoboekFetch)([Back=A.Back,Raw=A.Raw](FRHICommandListImmediate&) {
            if(Raw->bReady || !Back->IsReady()) return;
            int32 Pitch=0,Rows=0;
            const uint8* From=static_cast<const uint8*>(Back->Lock(Pitch,&Rows));
            if(From && Pitch>=Raw->W && (Rows==0 || Rows>=Raw->H)) {
                Raw->Pixels.SetNumUninitialized(Raw->W*Raw->H*4);
                for(int y=0;y<Raw->H;y++) FMemory::Memcpy(Raw->Pixels.GetData()+int64(y)*Raw->W*4,From+int64(y)*Pitch*4,Raw->W*4);
                Raw->bReady=true;
            }
            if(From) Back->Unlock();
        });
        if(!A.Raw->bReady) return;
        // All black: the card had not got everything ready yet (the first picture after the start). Once more, and without one when it stays black.
        int Bright=0; const TArray<uint8>& Seen=A.Raw->Pixels; for(int k=0;k+2<Seen.Num();k+=4*997) Bright=FMath::Max(Bright,int(Seen[k])+int(Seen[k+1])+int(Seen[k+2]));
        if(Bright<24) {
            A.Back.Reset(); A.Raw.Reset(); A.Stage=0;
            if(++A.Again<4) { A.Stage=1; A.Wait=-.3; A.Age=FMath::Min(A.Age,.5); AlbumShoot(); } else A.Again=0;
            return;
        }
        A.Again=0;
        auto Photo=MakeShared<FAlbum::FPhoto>();
        Photo->Number=A.Next++; Photo->Why=A.Why; Photo->Place=A.Place; Photo->Used=Game.time;
        Photo->File=A.Folder/FString::Printf(TEXT("%04d-%s-%d.jpg"),Photo->Number,*A.Why.ToString().ToLower(),A.Place);
        Photo->Coming=MakeShared<FAlbum::FMade,ESPMode::ThreadSafe>();
        // The oldest that is not of a place makes room when the book is full.
        if(A.All.Num()>=FAlbum::Most) for(int i=0;i<A.All.Num();i++) if(A.All[i]->Place<0) { IFileManager::Get().Delete(*A.All[i]->File,false,true,true); A.All.RemoveAt(i); break; }
        A.All.Add(Photo);
        Async(EAsyncExecution::ThreadPool,[Raw=A.Raw,Made=Photo->Coming,File=Photo->File] {
            TArray<uint8> Small; AlbumWork::Shrink(Raw->Pixels,Raw->W,Raw->H,Small);
            const FImageView View(Small.GetData(),Raw->W/2,Raw->H/2,1,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
            TArray64<uint8> Packed;
            if(FImageUtils::CompressImage(Packed,TEXT("jpg"),View,90)) FFileHelper::SaveArrayToFile(Packed,*File);
            Made->W=Raw->W/2; Made->H=Raw->H/2; Made->Pixels=MoveTemp(Small); AlbumWork::Smaller(*Made); Made->bReady=true;
        });
        A.Back.Reset(); A.Raw.Reset(); A.Stage=0;
    }
}

// The picture of photograph i, or nothing while it is still being read.
UTexture2D* AIslandPilot::AlbumPicture(int i)
{
    FAlbum& A=*Album;
    if(!A.All.IsValidIndex(i)) return nullptr;
    auto& P=*A.All[i];
    P.Used=Game.time;
    if(P.Picture.IsValid()) return P.Picture.Get();
    if(P.bBad) return nullptr;
    if(P.Coming) {
        if(!P.Coming->bReady) return nullptr;
        if(P.Coming->W<8 || P.Coming->Pixels.Num()<P.Coming->W*P.Coming->H*4) P.bBad=true;
        else P.Picture=TStrongObjectPtr<UTexture2D>(AlbumWork::Texture(*P.Coming));
        P.Coming.Reset();
        return P.Picture.Get();
    }
    int Coming_=0; for(const auto& Each:A.All) Coming_+=Each->Coming.IsValid();
    if(Coming_>=2) return nullptr;
    P.Coming=MakeShared<FAlbum::FMade,ESPMode::ThreadSafe>();
    Async(EAsyncExecution::ThreadPool,[Made=P.Coming,File=P.File] {
        TArray<uint8> Packed; FImage Image;
        if(FFileHelper::LoadFileToArray(Packed,*File,FILEREAD_Silent) && FImageUtils::DecompressImage(Packed.GetData(),Packed.Num(),Image) && Image.SizeX>=8 && Image.SizeX<=4096 && Image.SizeY>=8 && Image.SizeY<=4096) {
            Image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
            Made->W=Image.SizeX; Made->H=Image.SizeY; Made->Pixels=TArray<uint8>(Image.RawData.GetData(),int(Image.RawData.Num())); AlbumWork::Smaller(*Made);
        }
        Made->bReady=true;
    });
    return nullptr;
}

// ---- The first time, and every frame

void AIslandPilot::AlbumOpen()
{
    Album=MakeShared<FAlbum>();
    FAlbum& A=*Album;
    FModuleManager::Get().LoadModule(TEXT("ImageWrapper"));
    // A test keeps its pictures apart, and begins with an empty book.
    A.Folder=ALBUM_SAVED/(bTest?TEXT("FotoboekTest"):TEXT("Fotoboek"));
    if(bTest && IslandTune(TEXT("oudboek"),0.)<.5) IFileManager::Get().DeleteDirectory(*A.Folder,false,true);
    IFileManager::Get().MakeDirectory(*A.Folder,true);
    TArray<FString> Files; IFileManager::Get().FindFiles(Files,*(A.Folder/TEXT("*.jpg")),true,false); Files.Sort();
    for(const FString& File:Files) {
        TArray<FString> Words; FPaths::GetBaseFilename(File).ParseIntoArray(Words,TEXT("-"));
        const int Number=Words.Num()?FCString::Atoi(*Words[0]):0;
        if(Number<=0 || Words.Num()<2) continue;
        auto Photo=MakeShared<FAlbum::FPhoto>();
        Photo->File=A.Folder/File; Photo->Number=Number; Photo->Why=FName(*Words[1]); Photo->Place=Words.Num()>2 && Words[1]==TEXT("plek")?FCString::Atoi(*Words[2]):-1;
        A.All.Add(Photo); A.Next=FMath::Max(A.Next,Number+1);
    }
}

void AIslandPilot::AnimateAlbum(double Dt)
{
    if(!Album) return;
    FAlbum& A=*Album;
    const double Now=Game.time;
    A.Age+=Dt;
    // ---- What is worth a picture.
    if(A.Stars<0 || Dt==0.) { A.Stars=Game.stars; A.Cakes=Huis.cakes; A.Won=Game.hockey.won; }
    const auto Quiet=[&] { return Now-A.Last>55. || A.Last>Now; };
    if(Game.stars>A.Stars) { A.Stars=Game.stars; if(Quiet()) AlbumAsk(TEXT("ster"),-1,-1,.7); }
    if(Huis.cakes>A.Cakes) { A.Cakes=Huis.cakes; if(Quiet() && Game.active==Foot) AlbumAsk(TEXT("taart"),-1,-1,.3); }
    if(Game.hockey.won>A.Won) { A.Won=Game.hockey.won; if(Quiet()) AlbumAsk(TEXT("hockey"),Game.hockey.side[1-FMath::Max(0,Game.hockey.mine)].who==Hockey::Who::Far?0:-1,-1,.9); }
    A.Stars=FMath::Min(A.Stars,Game.stars); A.Cakes=FMath::Min(A.Cakes,Huis.cakes); A.Won=FMath::Min(A.Won,Game.hockey.won);
    if(Game.active!=Foot && FMath::Abs(Game.Player().speed)>6.) A.Riding+=Dt;
    if(int(Game.active)!=A.Rode) { A.Rode=int(Game.active); A.Riding=0.; }
    if(A.Riding>14. && A.Riding-Dt<=14. && (Now-A.Last>240. || A.Last<0.)) AlbumAsk(TEXT("rit"),-1,-1,.1);
    if(bTest && !A.Stage && A.SoonIn<0. && A.All.Num()<int(IslandTune(TEXT("snap"),0.))) { A.Last=-99.; AlbumAsk(AlbumWork::Sorts[A.All.Num()%UE_ARRAY_COUNT(AlbumWork::Sorts)],-1,A.All.Num()<2?A.All.Num():-1,.05); }
    // ---- It is taken: a flash, a click, and the picture slides into the corner of the screen.
    if(A.SoonIn>=0. && !Game.hockey.count) {
        A.SoonIn-=Dt;
        const bool bCan=Game.riding<0 && !Game.space.Busy() && !Game.fair.Busy() && Game.rail.aboard<0 && Game.crash.fuse<=0.;
        if(A.SoonIn<0. && bCan) {
            A.Why=A.Soon; A.With=A.SoonWith; A.Place=A.SoonPlace; A.Stage=1; A.Wait=0.;
            AlbumShoot();
            if(A.Stage) { A.Last=Now; A.Age=0.; Sounds.Play(ESound::camera_flash,.5); }
        }
    }
    if(A.Stage) AlbumDevelop(Dt);
    // ---- Where they hang.
    const FVector Eye=Camera->GetComponentLocation()*.01-FVector(HomeX,HomeY,HomeZ);
    const bool bNear=FMath::Abs(Eye.X)<24. && FMath::Abs(Eye.Y)<30. && Eye.Z<12. && Eye.Z>-2.;
    const auto Hang=[&](FAlbum::FFrame& F,int Which,bool bShown) {
        if(!F.Body) return;
        UTexture2D* Picture=bShown && Which>=0?AlbumPicture(Which):nullptr;
        if(Picture && F.Skin && F.Shows!=A.All[Which]->Number) { F.Shows=A.All[Which]->Number; F.Skin->SetTextureParameterValue(TEXT("Picture"),Picture); }
        F.Body->SetVisibility(Picture!=nullptr);
    };
    const bool bHall=bNear && Eye.X<0. && Eye.Y>-6.;
    for(int i=0;i<A.Wall.Num();i++) Hang(A.Wall[i],A.All.Num()-1-i,bHall);
    const FVector Aboard=EyeIn(true)-FVector(LinerX,LinerY,9.);
    const bool bCabin=Aboard.X>-25. && Aboard.X<-8. && Aboard.Y>-7. && Aboard.Y<1. && Aboard.Z>-1. && Aboard.Z<4.;
    for(int i=0;i<A.Cabin.Num();i++) Hang(A.Cabin[i],A.All.Num()-1-i,bCabin);
    // The prize room: the newest picture of six different things he did.
    { const bool bPrize=bNear && Eye.Z>3.5 && Eye.X>-6. && Eye.X<3. && Eye.Y<-6.5 && Eye.Y>-22.;
      int Which=A.All.Num(); TArray<FName,TInlineAllocator<8>> Kinds;
      for(int i=0;i<A.Prize.Num();i++) { if(bPrize) for(--Which;Which>=0 && Kinds.Contains(A.All[Which]->Why);) --Which; if(bPrize && Which>=0) Kinds.Add(A.All[Which]->Why); Hang(A.Prize[i],bPrize?FMath::Max(-1,Which):-1,bPrize); } }
    if(const bool bRoom=bNear && Eye.Z>3. && Eye.Y>5.; bRoom || Dt==0.) for(int i=0;i<A.Room.Num();i++) {
        int Which=-1; for(int k=A.All.Num()-1;k>=0 && Which<0;k--) if(A.All[k]->Place==i) Which=k;
        const bool bSeen=bRoom && (Thuiswerk->Hung>>i&1u);
        Hang(A.Room[i],Which,bSeen);
        if(bSeen && Thuiswerk->Photos.IsValidIndex(i) && Thuiswerk->Photos[i]) Thuiswerk->Photos[i]->SetVisibility(!(A.Room[i].Body && A.Room[i].Body->IsVisible()));
    }
    // ---- The book. It lies open at the last two; with his keys he turns the leaves.
    auto& Read=Game.reading;
    Read.pages=FMath::Max(1,(A.All.Num()+1)/2);
    if(A.Spread<0 || (!Read.on && A.Flip<=0.)) { A.Spread=Read.page=Read.pages-1; }
    const bool bLanding=bNear && Eye.Z>3.5 && Eye.Y<3.5 && Eye.X>-14.;
    if(Read.page!=A.Spread && A.Flip<=0.) { A.FlipTo=Read.page>A.Spread?1:-1; A.Flip=1.; Sounds.Play(Klank(TEXT("bladzij"),ESound::leaf_burst),.4,0.,1.3); }
    if(A.Flip>0.) { A.Flip-=Dt/.52; if(A.Flip<=0.) { A.Flip=0.; A.Spread+=A.FlipTo; } }
    const FVector Mid=FVector(HomeX+3.,HomeY-4.15,HomeZ+5.+.355);
    const bool bTurns=A.Flip>0.;
    const double K=1.-A.Flip, Angle=UE_DOUBLE_PI*FMath::SmoothStep(0.,1.,A.FlipTo>0?K:1.-K);    // 0: on the right, a half turn: on the left
    const int Low=A.FlipTo>0?A.Spread:A.Spread-1;                                    // the spread before the turning leaf
    const int Which[4]={bTurns?Low*2:A.Spread*2,bTurns?Low*2+3:A.Spread*2+1,bTurns?Low*2+1:-1,bTurns?Low*2+2:-1};
    for(int i=0;i<4;i++) {
        Hang(A.Page[i],A.All.IsValidIndex(Which[i])?Which[i]:-1,bLanding && Which[i]>=0);
        if(A.Corner[i]) A.Corner[i]->SetVisibility(bLanding && (i<2 || bTurns));
        // A photograph lies on its page: its face up, its top away from the reader. The leaf turns about the spine.
        const double Turn=i<2?0.:Angle, Out=i==0?-.222:i==1?.222:i==2?.222:-.222;
        const FQuat Leaf(FVector(1.,0.,0.),-Turn-(i==3?UE_DOUBLE_PI:0.));
        const FQuat Lie=Leaf*FRotationMatrix::MakeFromXZ(FVector::UpVector,FVector(1.,0.,0.)).ToQuat();
        const FVector At=Mid+FVector(0.,0.,.046)+Leaf.RotateVector(FVector(0.,Out,.0028));
        if(A.Page[i].Body) A.Page[i].Body->SetRelativeLocationAndRotation(At*100.,Lie);
        if(A.Corner[i]) A.Corner[i]->SetRelativeLocationAndRotation((At+Leaf.RotateVector(FVector(0.,0.,.0009)))*100.,Lie);
    }
    if(A.Leaf) { A.Leaf->SetVisibility(bLanding && bTurns); A.Leaf->SetRelativeLocationAndRotation((Mid+FVector(0.,0.,.046))*100.,FQuat(FVector(1.,0.,0.),-Angle)); }
    // Pictures nobody has looked at for a while are forgotten again; the files stay.
    int Kept=0; double Oldest=1.e18; int Drop=-1;
    for(int i=0;i<A.All.Num();i++) if(A.All[i]->Picture.IsValid()) { Kept++; if(A.All[i]->Used<Oldest) { Oldest=A.All[i]->Used; Drop=i; } }
    if(Kept>44 && Drop>=0 && Now-Oldest>5.) {
        const int Number=A.All[Drop]->Number;
        for(auto* Frames:{&A.Wall,&A.Room,&A.Cabin,&A.Prize}) for(auto& F:*Frames) if(F.Shows==Number) F.Shows=-1;
        for(auto& F:A.Page) if(F.Shows==Number) F.Shows=-1;
        A.All[Drop]->Picture.Reset();
    }
}

// The flash, and the picture he just got: on white paper, a little askew, in the corner for a few seconds.
void AIslandPilot::DrawAlbum(UCanvas* Canvas)
{
    if(!Album || !Canvas || Album->Age>4.6 || !Album->Lens.IsValid()) return;
    FAlbum& A=*Album;
    const double W=Canvas->ClipX, H=Canvas->ClipY, S=H/720.;
    if(A.Age<.22) { FCanvasTileItem White(FVector2D::ZeroVector,GWhiteTexture,FVector2D(W,H),FLinearColor(1.f,1.f,1.f,float(.62*FMath::Square(1.-A.Age/.22)))); White.BlendMode=SE_BLEND_Translucent; Canvas->DrawItem(White); }
    if(A.Age<.30) return;
    const double In=FMath::Clamp((A.Age-.30)/.45,0.,1.), Gone=FMath::Clamp((A.Age-3.9)/.6,0.,1.);
    const double Ease=1.-FMath::Pow(1.-In,3.), Bounce=1.+.07*FMath::Sin(In*UE_DOUBLE_PI)*(1.-In);
    const double Pw=236.*S*Bounce, Ph=Pw*FAlbum::High/FAlbum::Wide, Edge=11.*S, Foot_=30.*S;
    const FVector2D Mid(W-(Pw*.5+44.*S)+(1.-Ease+Gone*Gone)*(Pw+120.*S),H*.52);
    const double Tilt=-6.+14.*(1.-Ease)+10.*Gone;
    const auto Layer=[&](const FVector2D& Size,const FVector2D& Off,const FTexture* Skin,const FLinearColor& Tint,bool bSolid) {
        FCanvasTileItem Item(Mid+Off-Size*.5,Skin,Size,Tint);
        Item.BlendMode=bSolid?SE_BLEND_Opaque:SE_BLEND_Translucent;
        Item.PivotPoint=FVector2D(.5-Off.X/Size.X,.5-Off.Y/Size.Y); Item.Rotation=FRotator(0.,Tilt,0.);
        Canvas->DrawItem(Item);
    };
    Layer({Pw+Edge*2.+10.*S,Ph+Edge+Foot_+10.*S},{3.*S,(Foot_-Edge)*.5+5.*S},GWhiteTexture,FLinearColor(0.f,0.f,0.f,.28f),false);
    Layer({Pw+Edge*2.,Ph+Edge+Foot_},{0.,(Foot_-Edge)*.5},GWhiteTexture,FLinearColor(.96f,.95f,.91f,1.f),false);
    if(auto* Film=Cast<UTextureRenderTarget2D>(A.Lens->TextureTarget)) if(Film->GetResource()) {
        // It develops as such a photograph does: milky first, then all its colours. Never black.
        const float Comes=float(FMath::SmoothStep(.5,1.35,A.Age));
        Layer({Pw,Ph},{0.,0.},Film->GetResource(),FLinearColor::White,true);
        if(Comes<1.f) Layer({Pw,Ph},{0.,0.},GWhiteTexture,FLinearColor(.70f,.72f,.66f,1.f-Comes),false);
    }
}
