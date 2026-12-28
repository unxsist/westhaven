// The paper of the map: who paints it, when, and how it gets to the card without anybody noticing. See IslandChartRoom.h.
#include "IslandChartRoom.h"
#include "IslandSamenBank.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Tasks/Task.h"
#include "TextureResource.h"
#include "Dashboard.inl"
#include "ChartArt.inl"

using namespace island;

namespace chartroom
{
constexpr int Steps=4;                    // a piece of paper and three smaller copies of it, so that it stays calm from far away
int Bytes(int Size,int Deep) { int All=0; for(int i=0;i<Steps;i++) All+=(Size>>i)*(Size>>i)*Deep; return All; }
// Half as large: the middle of every four points.
void Halve(const uint8* From,int W,int H,int Deep,uint8* To)
{
    const int Row=W*Deep;
    for(int J=0;J<H/2;J++) for(int I=0;I<W/2;I++) for(int K=0;K<Deep;K++) {
        const uint8* P=From+J*2*Row+I*2*Deep+K;
        *To++=uint8((P[0]+P[Deep]+P[Row]+P[Row+Deep]+2)>>2);
    }
}
void Copies(TArray<uint8>& All,int Size,int Deep)
{
    int At=0;
    for(int i=0;i+1<Steps;i++) { const int S=Size>>i, Next=At+S*S*Deep; Halve(&All[At],S,S,Deep,&All[Next]); At=Next; }
}
FTexturePlatformData* Blank(int W,int H,EPixelFormat Format)
{
    auto* Data=new FTexturePlatformData; Data->SizeX=W; Data->SizeY=H; Data->SetNumSlices(1); Data->PixelFormat=Format;
    return Data;
}
void AddStep(FTexturePlatformData* Data,int W,int H,int Deep,const uint8* From)
{
    auto* Mip=new FTexture2DMipMap(W,H,1); Data->Mips.Add(Mip);
    Mip->BulkData.Lock(LOCK_READ_WRITE);
    void* To=Mip->BulkData.Realloc(int64(W)*H*Deep);
    if(From) FMemory::Memcpy(To,From,int64(W)*H*Deep); else FMemory::Memzero(To,int64(W)*H*Deep);
    Mip->BulkData.Unlock();
}
// A large sheet with all its smaller copies.
FTexturePlatformData* Pressed(TArray<uint8>&& Now,int W,int H,int Deep,int Many)
{
    auto* Data=Blank(W,H,Deep==4?PF_B8G8R8A8:PF_G8);
    for(int i=0;i<Many;i++) {
        AddStep(Data,W,H,Deep,Now.GetData());
        if(i+1==Many) break;
        TArray<uint8> Half; Half.SetNumUninitialized(W/2*(H/2)*Deep); Halve(Now.GetData(),W,H,Deep,Half.GetData());
        Now=MoveTemp(Half); W/=2; H/=2;
    }
    Now.Empty();
    return Data;
}
FTexturePlatformData* Stack(const TArray<uint8>* From,int Size,int Deep)
{
    auto* Data=Blank(Size,Size,Deep==4?PF_B8G8R8A8:PF_G8); int At=0;
    for(int i=0;i<Steps;i++) { const int S=Size>>i; AddStep(Data,S,S,Deep,From?&(*From)[At]:nullptr); At+=S*S*Deep; }
    return Data;
}
int Mod(int A,int B) { const int R=A%B; return R<0?R+B:R; }
void Crew(int Count,const std::function<void(int)>& Job) { ParallelFor(Count,[&](int32 i) { Job(i); },EParallelForFlags::BackgroundPriority|EParallelForFlags::Unbalanced); }
}

FChartRoom::FChartRoom()
{
    Rolls[0].Cell=.5; Rolls[1].Cell=1.;
    Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Kaart.M_Kaart"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    Art=LoadObject<UTexture2D>(nullptr,Dash::Kaart::Asset,nullptr,LOAD_NoWarn|LOAD_Quiet);
}
FChartRoom::~FChartRoom() { Stop(); delete NewLook; delete NewLit; delete OldLook; delete OldLit; }

void FChartRoom::Stop()
{
    bStop=true;
    if(Work.IsValid()) Work.Wait();
    while(Busy>0) FPlatformProcess::Sleep(.001f);
}

void FChartRoom::AddReferencedObjects(FReferenceCollector& Collector)
{
    const auto Keep=[&](FPaper& P) { Collector.AddReferencedObject(P.Look); Collector.AddReferencedObject(P.Lit); Collector.AddReferencedObject(P.Skin); };
    Collector.AddReferencedObject(Base); Collector.AddReferencedObject(Art);
    Keep(Whole); Keep(Coming); for(auto& Each:Rolls) Keep(Each.Paper);
    for(auto& Each:Tiles) Keep(Each.Value->Paper);
}

// ---- The sheet of last time. A file: a mark, how large, which land it is, how long both pictures are when packed, and the pictures.
namespace chartroom
{
constexpr uint32 Mark=0x3154524bu;
FString Drawer() { return bank::Folder()/TEXT("Kaart/Blad.bin"); }          // of whoever plays: the sheet shows what he built
// Which land it is: another island, another number.
uint32 Land()
{
    TArray<int32> All;
    for(int J=0;J<21;J++) for(int I=0;I<27;I++) All.Add(FMath::RoundToInt(Terrain(chart::MiddleX+(I-13)*chart::Wide/27.,chart::MiddleY+(J-10)*chart::High/21.)*2.));
    return FCrc::MemCrc32(All.GetData(),All.Num()*sizeof(int32));
}
}
void FChartRoom::Recall()
{
    TArray<uint8> Raw; int32 Head[7];
    if(!FFileHelper::LoadFileToArray(Raw,*chartroom::Drawer(),FILEREAD_Silent) && !FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Kaart/Blad.bin")),FILEREAD_Silent)) return;
    if(Raw.Num()<int(sizeof(Head))) return;
    FMemory::Memcpy(Head,Raw.GetData(),sizeof(Head));
    if(uint32(Head[0])!=chartroom::Mark || Head[1]!=W/2 || Head[2]!=H/2 || uint32(Head[3])!=chartroom::Land() || Head[4]<=0 || Head[5]<=0 || int64(sizeof(Head))+Head[4]+Head[5]!=Raw.Num()) return;
    TArray<uint8> Look1,Lit1; Look1.SetNumUninitialized(W/2*(H/2)*4); Lit1.SetNumUninitialized(W/2*(H/2));
    if(!FCompression::UncompressMemory(NAME_Oodle,Look1.GetData(),Look1.Num(),&Raw[sizeof(Head)],Head[4]) || !FCompression::UncompressMemory(NAME_Oodle,Lit1.GetData(),Lit1.Num(),&Raw[sizeof(Head)+Head[4]],Head[5])) return;
    OldLook=chartroom::Pressed(MoveTemp(Look1),W/2,H/2,4,6); OldLit=chartroom::Pressed(MoveTemp(Lit1),W/2,H/2,1,6);
    bOld=true;
}
void FChartRoom::Remember(const TArray<uint8>& Look1,const TArray<uint8>& Lit1) const
{
    TArray<uint8> Half[2],All; int32 Head[7]={int32(chartroom::Mark),W/2,H/2,int32(chartroom::Land()),0,0,0}; All.AddUninitialized(sizeof(Head));
    for(int i=0;i<2;i++) {
        const int Deep=i?1:4; Half[i].SetNumUninitialized(W/2*(H/2)*Deep); chartroom::Halve((i?Lit1:Look1).GetData(),W,H,Deep,Half[i].GetData());
        int32 Room=FCompression::CompressMemoryBound(NAME_Oodle,Half[i].Num()); const int32 At=All.AddUninitialized(Room);
        if(!FCompression::CompressMemory(NAME_Oodle,&All[At],Room,Half[i].GetData(),Half[i].Num())) return;
        Head[4+i]=Room; All.SetNum(At+Room);
    }
    FMemory::Memcpy(All.GetData(),Head,sizeof(Head));
    // Two games may be playing on this computer: each writes its own, and the last one done puts it in the drawer.
    const FString Own=chartroom::Drawer()+TEXT(".")+FGuid::NewGuid().ToString();
    if(FFileHelper::SaveArrayToFile(All,*Own) && !IFileManager::Get().Move(*chartroom::Drawer(),*Own,true,true,false,true)) IFileManager::Get().Delete(*Own,false,true,true);
}

// All that takes time, on the side: he is already playing, or looks at the title.
void FChartRoom::Begin(TSharedRef<FChartHarvest> All)
{
    if(bWorking || Stage || Ready()) return;
    bWorking=true;
    Work=Async(EAsyncExecution::ThreadPool,[this,All] {
        Recall();
        double T=FPlatformTime::Seconds();
        const auto Lap=[&](int i) { const double Next=FPlatformTime::Seconds(); Took[i]=(Next-T)*1000.; T=Next; };
        auto Making=MakeShared<chart::Plan>();
        chart::Plan& P=*Making;
        if(TArray<uint8> Raw; FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Kaart/Stempels.bin")),FILEREAD_Silent)) P.ReadStamps(Raw.GetData(),size_t(Raw.Num()));
        const auto One=[&](const FChartHarvest::FRow& Row,const FTransform& At) {
            const FVector X=At.GetLocation()*.01, S=At.GetScale3D(); const FQuat Q=At.GetRotation();
            const double Fx=1.-2.*(Q.Y*Q.Y+Q.Z*Q.Z), Fy=2.*(Q.X*Q.Y+Q.W*Q.Z), Size=FMath::Sqrt(Fx*Fx+Fy*Fy), Tilt=1.-2.*(Q.X*Q.X+Q.Y*Q.Y);
            const double Lo[]={Row.Box.Min.X*.01,Row.Box.Min.Y*.01,Row.Box.Min.Z*.01}, Hi[]={Row.Box.Max.X*.01,Row.Box.Max.Y*.01,Row.Box.Max.Z*.01}, Scale[]={S.X,S.Y,S.Z};
            P.Add(Row.Mesh.c_str(),Row.Skin.c_str(),Lo,Hi,X.X,X.Y,X.Z,Size>1.e-6?Fx/Size:1.,Size>1.e-6?Fy/Size:0.,Tilt,Scale);
        };
        for(const auto& Row:All->Rows) {
            if(bStop) return;
            if(!Row.bMany) One(Row,Row.At);
            else for(const auto& Each:Row.Each) One(Row,FTransform(Each.Transform)*Row.At);
        }
        for(const auto& Cloth:All->Cloths) P.AddFacets(Cloth.Skin.c_str(),&Cloth.Points.GetData()->X,Cloth.Points.Num(),Cloth.Corners.GetData(),Cloth.Corners.Num());
        P.lamps=MoveTemp(All->Lamps); P.pools=MoveTemp(All->Pools);
        P.AddRoads(All->Roads,All->Corners,All->Ways,All->Paved,All->Turns);
        for(chart::Course& Each:All->Runs) P.courses.push_back(MoveTemp(Each));
        Lap(0);
        if(bStop) return;
        P.Settle(chartroom::Crew);
        Lap(1);
        FindSeaFolk(P);
        Plan=Making; bSettled=true;
        TArray<uint8> Look1,Lit1; Look1.SetNumUninitialized(W*H*4); Lit1.SetNumUninitialized(W*H);
        constexpr int Part=256,Nx=W/Part,Ny=H/Part;
        chartroom::Crew(Nx*Ny,[&](int i) {
            if(bStop) return;
            const int A=i%Nx*Part, B=i/Nx*Part;
            P.Paint(chart::MiddleX+(A-W*.5)*Cell,chart::MiddleY+(B-H*.5)*Cell,Cell,Part,Part,&Look1[(B*W+A)*4],W*4,&Lit1[B*W+A],W);
        });
        if(bStop) return;
        Remember(Look1,Lit1);
        NewLook=chartroom::Pressed(MoveTemp(Look1),W,H,4,7); NewLit=chartroom::Pressed(MoveTemp(Lit1),W,H,1,7);
        Lap(2);
    });
}

UTexture2D* FChartRoom::Sheet(FTexturePlatformData* Data,bool bLook,bool bRound) const
{
    auto* T=NewObject<UTexture2D>(GetTransientPackage(),NAME_None,RF_Transient);
    T->SetPlatformData(Data);
    T->SRGB=bLook; T->NeverStream=true; T->LODGroup=TEXTUREGROUP_World; T->Filter=TF_Trilinear;
    if(!bLook) T->CompressionSettings=TC_Grayscale;
    T->AddressX=T->AddressY=bRound?TA_Wrap:TA_Clamp;
    T->UpdateResource();
    return T;
}
void FChartRoom::Clothe(FPaper& Paper)
{
    if(!Base) return;
    if(!Paper.Skin) Paper.Skin=UMaterialInstanceDynamic::Create(Base,GetTransientPackage());
    Paper.Skin->SetTextureParameterValue(TEXT("Look"),Paper.Look); Paper.Skin->SetTextureParameterValue(TEXT("Lit"),Paper.Lit);
    for(float& Each:Paper.Told) Each=-1.f;
}
void FChartRoom::Weather(double Night,double Snow,double Wet) { Now[0]=float(Night); Now[1]=float(Snow); Now[2]=float(Wet); }
UMaterialInterface* FChartRoom::Dress(FPaper& Paper)
{
    if(!Paper.Skin) return nullptr;
    static const FName Names[]={TEXT("Night"),TEXT("Snow"),TEXT("Wet")};
    for(int i=0;i<3;i++) if(FMath::Abs(Paper.Told[i]-Now[i])>.004f) { Paper.Told[i]=Now[i]; Paper.Skin->SetScalarParameterValue(Names[i],Now[i]); }
    return Paper.Skin;
}

void FChartRoom::Order(int Scroll,int Level,const FIntPoint& At,int Size,double Metres)
{
    ++Busy;
    UE::Tasks::Launch(UE_SOURCE_LOCATION,[this,Scroll,Level,At,Size,Metres,P=Plan] {
        if(!bStop) {
            const double T=FPlatformTime::Seconds();
            auto Out=MakeUnique<FPatch>();
            Out->Scroll=Scroll; Out->Level=Level; Out->Size=Size; Out->At=At;
            Out->Look.SetNumUninitialized(chartroom::Bytes(Size,4)); Out->Lit.SetNumUninitialized(chartroom::Bytes(Size,1));
            P->Paint(At.X*Size*Metres,At.Y*Size*Metres,Metres,Size,Size,Out->Look.GetData(),Size*4,Out->Lit.GetData(),Size);
            chartroom::Copies(Out->Look,Size,4); chartroom::Copies(Out->Lit,Size,1);
            if(Scroll>=0) Took[3]=(FPlatformTime::Seconds()-T)*1000.;
            Done.Enqueue(MoveTemp(Out));
        }
        --Busy;
    },UE::Tasks::ETaskPriority::BackgroundLow);
}

void FChartRoom::Lay(FPatch& Patch)
{
    if(Patch.Scroll>=0) {
        FScroll& Roll=Rolls[Patch.Scroll];
        const int Slot=chartroom::Mod(Patch.At.Y,Slots)*Slots+chartroom::Mod(Patch.At.X,Slots);
        if(Roll.Has[Slot]!=Patch.At || Roll.State[Slot]!=1 || !Roll.Paper.Look) return;      // he is somewhere else already
        const auto Send=[&](UTexture2D* To,TArray<uint8>&& All,int Deep) {
            auto* Kept=new TArray<uint8>(MoveTemp(All)); auto Left=MakeShared<int,ESPMode::ThreadSafe>(chartroom::Steps);
            int Start=0;
            for(int i=0;i<chartroom::Steps;i++) {
                const int S=Block>>i;
                auto* Where=new FUpdateTextureRegion2D(uint32(chartroom::Mod(Patch.At.X,Slots)*S),uint32(chartroom::Mod(Patch.At.Y,Slots)*S),0,0,uint32(S),uint32(S));
                To->UpdateTextureRegions(i,1,Where,uint32(S*Deep),uint32(Deep),Kept->GetData()+Start,[Kept,Left](uint8*,const FUpdateTextureRegion2D* Region) { delete Region; if(--*Left==0) delete Kept; });
                Start+=S*S*Deep;
            }
        };
        Send(Roll.Paper.Look,MoveTemp(Patch.Look),4); Send(Roll.Paper.Lit,MoveTemp(Patch.Lit),1);
        Roll.State[Slot]=2; Painted++;
        return;
    }
    const uint32 Key=uint32(Patch.Level)<<28|uint32(Patch.At.Y+8192)<<14|uint32(Patch.At.X+8192);
    auto* Found=Tiles.Find(Key);
    if(!Found) return;
    FTile& Tile=**Found;
    Tile.Paper.Look=Sheet(chartroom::Stack(&Patch.Look,TileSide,4),true,false); Tile.Paper.Lit=Sheet(chartroom::Stack(&Patch.Lit,TileSide,1),false,false);
    Clothe(Tile.Paper);
    Tile.bThere=true; Tile.Age=0.;
}

void FChartRoom::Step()
{
    Count++;
    const double T=FPlatformTime::Seconds();
    if(bOld && !Whole.Look) { bOld=false; Whole.Look=Sheet(OldLook,true,false); Whole.Lit=Sheet(OldLit,false,false); OldLook=OldLit=nullptr; Clothe(Whole); }
    if(bWorking && Work.IsReady()) { bWorking=false; Stage=NewLook && NewLit?1:0; }
    // The large sheet comes to the card first, then what shines on it, then both scrolls: each in a picture of its own.
    else if(Stage==1) { Coming.Look=Sheet(NewLook,true,false); NewLook=nullptr; Stage++; }
    else if(Stage==2) { Coming.Lit=Sheet(NewLit,false,false); NewLit=nullptr; Stage++; }
    else if(Stage>=3 && Stage<3+Scrolls) {
        FScroll& Each=Rolls[Stage++-3];
        for(int i=0;i<Slots*Slots;i++) { Each.Has[i]=FIntPoint(MAX_int32,0); Each.State[i]=0; }
        Each.Paper.Look=Sheet(chartroom::Stack(nullptr,Slots*Block,4),true,true); Each.Paper.Lit=Sheet(chartroom::Stack(nullptr,Slots*Block,1),false,true); Clothe(Each.Paper);
    } else if(Stage==3+Scrolls) {
        Stage=0; Whole.Look=Coming.Look; Whole.Lit=Coming.Lit; Coming.Look=Coming.Lit=nullptr; Clothe(Whole);
        UE_LOG(LogTemp,Display,TEXT("ISLAND_CHART %d things, %d facets, %d roads, %d stamps: gathered in %.0f ms, settled in %.0f, painted in %.0f, longest step of the game's thread %.1f ms, material %d"),
            int(Plan->pieces.size()),int(Plan->facets.size()),int(Plan->courses.size()),int(Plan->stamps.size()),Took[0],Took[1],Took[2],Took[4],int(Base!=nullptr));
    }
    Took[4]=FMath::Max(Took[4],(FPlatformTime::Seconds()-T)*1000.);
    // Nobody has looked at the big map for a while: its tiles go, one a picture, and the card has its memory back.
    if(Tiles.Num() && Count-LastLook>1800) for(auto It=Tiles.CreateIterator();It;++It) if(It.Value()->bThere) { It.RemoveCurrent(); break; }
    // One a picture: a tile of the big map is a new texture, a piece of a scroll only a few kilobytes.
    TUniquePtr<FPatch> Next;
    if(Done.Dequeue(Next)) Lay(*Next);
}

void FChartRoom::Follow(const FVector2D& Middle,const FVector2D& Speed,double Reach)
{
    if(!Ready() || !bSettled) return;
    for(int n=0;n<Scrolls;n++) {
        FScroll& Roll=Rolls[n];
        if(!Roll.Paper.Look) continue;
        const double B=Roll.Span(), Range=Roll.Range();
        // The one he looks at, and the next one as soon as he may need it.
        const bool bUsed=Reach<=Range && (n==0 || Reach>Rolls[n-1].Range()*.62);
        Roll.bGood=false;
        if(!bUsed) continue;
        // First what he sees, then what he will see: a strip all round, and farther where he goes to.
        const FVector2D Lead=Speed.GetClampedToMaxSize((Range-Reach)*.8);
        const double Room=Range-Reach;
        struct FWant { FIntPoint At; double Near; bool bSeen; };
        TArray<FWant,TInlineAllocator<80>> Want;
        const int X0=FMath::FloorToInt((Middle.X-Reach-Room*.8)/B), X1=FMath::FloorToInt((Middle.X+Reach+Room*.8)/B), Y0=FMath::FloorToInt((Middle.Y-Reach-Room*.8)/B), Y1=FMath::FloorToInt((Middle.Y+Reach+Room*.8)/B);
        bool bAll=true;
        for(int Y=Y0;Y<=Y1;Y++) for(int X=X0;X<=X1;X++) {
            const FVector2D Near(FMath::Clamp(Middle.X,X*B,(X+1)*B),FMath::Clamp(Middle.Y,Y*B,(Y+1)*B));
            const FVector2D Soon=Middle+Lead, Later(FMath::Clamp(Soon.X,X*B,(X+1)*B),FMath::Clamp(Soon.Y,Y*B,(Y+1)*B));
            const double D=FVector2D::Distance(Near,Middle); const bool bSeen=D<=Reach;
            const int Slot=chartroom::Mod(Y,Slots)*Slots+chartroom::Mod(X,Slots);
            const bool bHas=Roll.Has[Slot]==FIntPoint(X,Y);
            if(bSeen && !(bHas && Roll.State[Slot]==2)) bAll=false;
            if(!bHas && (bSeen || D<Reach+B*.5 || FVector2D::Distance(Later,Soon)<=Reach)) Want.Add({FIntPoint(X,Y),D,bSeen});
        }
        Roll.bGood=bAll;
        if(!Want.Num() || Busy>=2) continue;
        Want.Sort([](const FWant& A,const FWant& C) { return A.Near<C.Near; });
        for(const FWant& Each:Want) {
            if(Busy>=2) break;
            const int Slot=chartroom::Mod(Each.At.Y,Slots)*Slots+chartroom::Mod(Each.At.X,Slots);
            Roll.Has[Slot]=Each.At; Roll.State[Slot]=1;
            Order(n,-1,Each.At,Block,Roll.Cell);
        }
    }
}

TArray<FChartRoom::FTile*> FChartRoom::Look(const FBox2D& Part,double Metres,double Dt)
{
    TArray<FTile*> Out; LastLook=Count;
    if(!Ready() || !bSettled) return Out;
    // As fine as the screen is, or a little finer.
    int Level=-1;
    for(int i=0;i<Levels;i++) if(Metres<Cell*(i==0?.8:0.) || (i>0 && Metres<Fine[i-1]*.74)) Level=i;
    const auto KeyOf=[](int L,int X,int Y) { return uint32(L)<<28|uint32(Y+8192)<<14|uint32(X+8192); };
    if(Level>=0) {
        const double B=Fine[Level]*TileSide;
        const FVector2D Mid=Part.GetCenter();
        const double Ex=chart::Wide*.5, Ey=chart::High*.5;
        const int X0=FMath::FloorToInt(FMath::Max(Part.Min.X,chart::MiddleX-Ex)/B), X1=FMath::FloorToInt(FMath::Min(Part.Max.X,chart::MiddleX+Ex)/B), Y0=FMath::FloorToInt(FMath::Max(Part.Min.Y,chart::MiddleY-Ey)/B), Y1=FMath::FloorToInt(FMath::Min(Part.Max.Y,chart::MiddleY+Ey)/B);
        TArray<TPair<double,FIntPoint>> Want;
        for(int Y=Y0;Y<=Y1;Y++) for(int X=X0;X<=X1;X++) {
            if(auto* Found=Tiles.Find(KeyOf(Level,X,Y))) (*Found)->Used=Count;
            else Want.Emplace(FVector2D::Distance(FVector2D((X+.5)*B,(Y+.5)*B),Mid),FIntPoint(X,Y));
        }
        Want.Sort([](const auto& A,const auto& C) { return A.Key<C.Key; });
        const int Hands=FMath::Clamp(FPlatformMisc::NumberOfCoresIncludingHyperthreads()/2,2,8);
        for(const auto& Each:Want) {
            if(Busy>=Hands) break;
            auto Tile=MakeUnique<FTile>(); Tile->Level=Level; Tile->At=Each.Value; Tile->Used=Count;
            Tile->Area=FBox2D(FVector2D(Each.Value.X*B,Each.Value.Y*B),FVector2D((Each.Value.X+1)*B,(Each.Value.Y+1)*B));
            Tiles.Add(KeyOf(Level,Each.Value.X,Each.Value.Y),MoveTemp(Tile));
            Order(-1,Level,Each.Value,TileSide,Fine[Level]);
        }
    }
    // The oldest make room. Whoever is still being painted stays: the painter brings it.
    constexpr int Most=120;
    while(Tiles.Num()>Most) {
        uint32 Old=0; uint64 Least=MAX_uint64;
        for(const auto& Each:Tiles) if(Each.Value->bThere && Each.Value->Used<Least) { Least=Each.Value->Used; Old=Each.Key; }
        if(Least>=Count) break;
        Tiles.Remove(Old);
    }
    for(auto& Each:Tiles) {
        FTile& Tile=*Each.Value;
        if(!Tile.bThere || !Tile.Area.Intersect(Part) || Fine[Tile.Level]<Metres*.24) continue;
        Tile.Age+=Dt; Out.Add(&Tile);
    }
    Out.Sort([](const FTile& A,const FTile& B) { return A.Level<B.Level; });
    return Out;
}
