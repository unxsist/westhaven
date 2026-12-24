#pragma once
// What is to be seen and heard of the stadium's evenings: the two teams, the ball, the cup, his shirt, the replay on the big screen.
// What happens is decided without the engine (IslandStadion.cpp, IslandVoetbal.cpp); this only looks at it. It belongs to the pilot.
#include "CoreMinimal.h"
#include "IslandDuo.h"
#include "IslandStadion.h"

class AIslandPilot;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTextureRenderTarget2D;
class USceneCaptureComponent2D;
class UTexture2D;
class UPointLightComponent;
class FCanvas;

struct FStadionShow
{
    explicit FStadionShow(AIslandPilot& In) : Pawn(In) {}
    void Animate(double Dt);                          // once a picture
    bool Kit(UMaterialInstanceDynamic* Skin);         // his shirt: name, number and the colours of his team
    void Fellow(int Who,class UInstancedStaticMeshComponent*& Part,bool& bSeen,bool& bDressed);      // the shirt of a friend who plays along (called for him by IslandSamenShow.cpp)
    int KitMark() const;                              // changes when the shirt has to be painted again; 0: his own clothes
    bool Screen(FCanvas& Canvas,int Wide,int High,double Age);       // the big screen: the replay, his face, the score. False: nothing of mine now
    bool Moving() const;                 // and it moves: draw it often
    bool StandsIn() const { return Double.bShown; }                  // he does something only his double can do: the hero himself is not drawn
    static const TCHAR* Shirt();
    const TCHAR* MascotWords() const;                 // what he can do with the zebra now, nullptr: nothing (IslandStadionMascotte.cpp)
    bool MascotJoins(island::Control& Input);         // his button and his keys while they do it
    bool MascotBusy() const;
    static FLinearColor Colour(int Team,int Kit,int Which);          // 0 the shirt, 1 the stripes

    static constexpr int Floats=16;                   // what M_Speler reads for each of them: see Tools/StadionArt.py
    // One of them in his movement, and in the one before it.
    struct FActor
    {
        int Force=-1; double ForceAt=0.;                // a movement that somebody else chooses: the band
        int Pas=-1, Old=-1; double At=0., OldAt=0., OldRate=0., Mix=1., Phase=0., Ease=0., Look=0., Nod=0., Fade=.15; uint8 Doing=255; bool bNew=true;
        FVector Was=FVector::ZeroVector;
    };
    struct FLine                                      // everybody with the same face and hair: one row of instances
    {
        UInstancedStaticMeshComponent* Body=nullptr; TArray<int> Who; TArray<FTransform> Now,Before; TArray<float> Rows;
    };
    // He himself, with the movements of football: in the replay, and on the pitch for a header, a dive, the cup.
    struct FDouble { UInstancedStaticMeshComponent* Body[3]{}; UStaticMesh* From[3]{}; FActor Act; FTransform Was=FTransform::Identity; float Rows[9]={.3f,1.f,-1.f,-1.f,-1.f,-1.f,0.f,0.f,0.f}; int Mark=-1; bool bShown=false; double Left=0.; };
    // The rooms, the lever, the lamps and the square: filled in by IslandStadionBouw.inl, moved by IslandStadionHuis.cpp.
    struct FHuis
    {
        struct FArm { UStaticMeshComponent* Body; FVector2D Lane; double Turn; int Third; };
        struct FLamp { FVector At; float Reach,Power; };
        UStaticMeshComponent *Inside=nullptr,*Lever=nullptr; UInstancedStaticMeshComponent *Cups=nullptr,*Stars=nullptr;
        UMaterialInstanceDynamic *Choice=nullptr,*Hook=nullptr;
        FVector LeverAt=FVector::ZeroVector,PopAt[3]{},StatueAt=FVector::ZeroVector,Pillar=FVector::ZeroVector;
        TArray<FLamp> Lamps; TArray<UPointLightComponent*> Lights; TArray<FVector> Shelves,Stones;
        TArray<UMaterialInstanceDynamic*> Boards,BeamSkins; TArray<UStaticMeshComponent*> Beams; TArray<FArm> Arms;
        double LeverAge=99.,Feest=0.,Hoist=99.,Unveil=99.; int CupsWas=-1, Mast=-1; int Shown=-1,Pick=-1,StarsShown=-1,CageWas=0; double StarAge=99.; bool bReady=false,bLit=false;
    } Huis;
    // The television camera behind the goal, under the big screen: it follows the ball, and whoever stands before it sees himself up there (IslandStadionHuis.cpp).
    struct FTv { UStaticMeshComponent* Head=nullptr; FVector At=FVector::ZeroVector; double Yaw=UE_DOUBLE_PI, Tip=0., Sees=0., On=0., Quiet=0.; } Tv;
    // The supporters: what they hold and throw, and what they are doing (IslandStadionPubliek.cpp).
    struct FVolk
    {
        UInstancedStaticMeshComponent *Cards=nullptr,*Rolls=nullptr,*Grass=nullptr;
        UMaterialInstanceDynamic *CardSkin=nullptr,*RollSkin=nullptr,*GrassSkin=nullptr;
        UTextureRenderTarget2D* Tifo=nullptr; FString TifoName; int TifoNumber=-1;
        double Up=0., Hold=0., RollAge=99., Beat=0., Clap=0., Sing=0., Push=0., Look=0., Next=9., Left=0., Lamps=0., Away=99., Under=0., Steps=0., Thump=0.; int Song=0, Tact=-1, Was=0;
        bool bReady=false, bGold=false;
        UStaticMeshComponent* Drum=nullptr; FVector DrumAt=FVector::ZeroVector; double DrumAge=9., DrumYaw=0., Flits=0.; int DrumSaid=0; bool bDrums=false;      // the big drum, and he at it
    } Volk;
    void RaiseAvond();                                // the other evenings (IslandStadionAvondShow.cpp): made while the island is built
    struct FTeam { TArray<FLine> Lines; FActor Actors[island::voetbal::Men]; bool bShown=false, bSome=false; };
private:
    AIslandPilot& Pawn;
    bool bReady=false, bMissing=false;
    FTeam Live, Film;                                 // on the pitch, and once more for the replay
    FDouble Double, FilmDouble, Golden;                // Golden: his statue on the square, after his first cup
    USceneCaptureComponent2D* Lens=nullptr; UTextureRenderTarget2D* Roll=nullptr; UTexture2D *Bones=nullptr, *Letters=nullptr;
    bool bReplay=false, bFace=false; double NextFrame=0., Since=99.; int Lap=0, FilmSeen=-1;
    UInstancedStaticMeshComponent *Ball=nullptr, *FilmBall=nullptr;
    UStaticMeshComponent *Cup=nullptr, *GoldCup=nullptr;
    FVector BallWas=FVector::ZeroVector; FQuat BallTurn=FQuat::Identity; bool bBall=false; UStaticMesh* Balls[2]{}; bool bSnowBall=false;      // white, and orange when snow lies
    UTextureRenderTarget2D* Back=nullptr; FString BackName; int BackNumber=-1;
    double CupTurn=0., Puff=0., NextCall=3., NextDrum=5., Quiet=0.; int Doubt=0; bool bPlayed=false;

    void Raise();
    void MakeTeam(FTeam& Team,bool bFilm,bool bSome=false);       // bSome: only the substitutes of the bus
    void Move(FActor& A,const island::voetbal::Shape& S,double Luck,bool bKeeper,double Forward,double Dt,float* C,double& Rise);
    void Draw(FTeam& Team,const island::voetbal::Moment& M,double Dt,bool bSeen);
    void Hide(FTeam& Team);
    void Words(double Dt);
    void AnimateHuis(double Dt);
    void AnimatePubliek(double Dt);
    void PaintTifo();
    void AnimateTrom(double Dt); void Drummer(double Dt);
    void NoDouble() { if(!Volk.bDrums) Act(Double,island::voetbal::Shape(),0.,false); }
    void Dress(FDouble& One,bool bFilm);
    void Act(FDouble& One,const island::voetbal::Shape& S,double Dt,bool bSeen);
    void Replay(double Dt); void AnimateTv(double Dt);
    bool OnTv() const; void FaceShot(double Dt);          // his own face on the big screen
    void MakeFilm(); void MakeLens(); int Warm=0;
    void Shoot(const FVector& From,const FVector& To,double Fov);
    void FeastFire();
    void PaintBack(); bool Paint(UTextureRenderTarget2D*& Into,const FString& Name,int Number); static bool Sharp(UTexture2D* Picture);
    struct FFellow { int Mark=0; UTextureRenderTarget2D* Back=nullptr; } Fellows[8];
    void Statue(double Dt);
    TSharedPtr<struct FBusShow> Bus;                  // the coach that brings the substitutes (IslandStadionBus.cpp)
    void AnimateBus(double Dt);
    struct FMascot; TSharedPtr<FMascot> Zebra;        // the zebra of the club (IslandMascotte.h, IslandStadionMascotte.cpp)
    void AnimateMascot(double Dt);
    island::EDuo MascotWould() const;
    TSharedPtr<struct FAvondShow> Avond; bool bIce=false;
    void AnimateAvond(double Dt);
    void HideAvond();
    void Concert(double Dt,double Rise,double Night);
    void DrawDinos(const island::voetbal::Moment& M,double Dt);
    bool ScreenAvond(FCanvas& Canvas,int Wide,int High,double Age);
};
