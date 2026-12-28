// Moving pictures for the tests: a line of the shot list with `act=` plays a small script of inputs in the real game
// and takes a picture every few frames, from his own camera or from beside his wheels. Whatever moves is written to
// Saved/Screenshots/Motion.csv every frame, so that a jump, a tremble or a wheel off the ground can be counted.
//
//   corner,13,0,,,,,,,,,model=21,atx=-600,aty=0,yaw=0,act=.5 go 1;2 steer 1;4 brake 1,from=1,n=12,every=6,view=1
//
//   act    `seconds channel value` steps, separated by ; (the channels are in FilmInput below)
//   n, every, from   how many pictures, every how many frames, and after how many seconds the first one is taken
//   view   0 his own camera with the dashboard, 1 beside him at wheel height, 2 in front, 3 behind, 4 from above;
//          va (degrees), vd (metres) and vz (height) change it, vh=1 keeps the direction it started with,
//          vt is the height it looks at and vx how far ahead of the middle
//   fps    frames a second of the game (30)
//   cam    a camera that glides, for a trailer: `seconds x y z  X Y Z fov` points separated by ; (where it is and where it looks, metres)
//          on=0 points on the map, 1 beside what he rides (ahead, right, up; it turns along with him), 2 as 1 but it stays where he began;
//          aim=1 it looks at him whatever it stands on, dino=n at that dinosaur, tilt= leans it (degrees), hand= the unrest of a hand (degrees),
//          mb= the smear of what moves fast, dof= how much is sharp (f-number), calm= seconds in which it follows his turns, quiet=1 without music and voices
//   pet=1  his dog is with him (2: it waits by its kennel), gulls=1 the gulls are there, breed= and collar= choose it, dog=1 turns view= round the dog
#include "IslandGame.h"
#include "IslandDierenWild.h"
#include "IslandCityPlan.h"
#include "IslandSamenGame.h"
#include "IslandGrounding.h"
#include "IslandPotloodShow.h"
#include "IslandBlokShow.h"
#include "IslandRegieSpeler.h"
#include "IslandTochtSpeler.h"
#include "IslandGeheim.h"
#include "IslandView.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace island;
namespace stadionfilm { double Play(Game& G,Control& Input,double Pace,double Dt); void Ball(Game& G); }      // IslandStadionAvondShow.cpp

namespace
{
struct FFilmStep { double At; FString Channel; double Value,Second; };
struct FFilmRail { double T; FVector At,Aim; double Fov; };
struct FFilmRoll {
    TArray<FFilmRail> Rail; double Turned=0.; FVector Seen=FVector::ZeroVector; bool bRail=false;
    FString Name;
    TArray<FFilmStep> Steps;
    TMap<FString,double> Held;
    TMap<FString,double> Keys;
    int Next=0,Taken=0,Frame=0;
    bool bOn=false,bNew=true;
    FTransform Own; float OwnFov=80.f;
    double Heading=0.,Pressed=-1.,Way=0.;
    FVector From=FVector::ZeroVector;
    FString Log;
    TArray<int> Drivers; TArray<FVector> Places;
    double Low=1.e9,High=-1.e9,Sum=0.; int Tyres=0, Beside=-1;
    double Get(const TCHAR* Key,double Else) const { const double* V=Keys.Find(Key); return V?*V:Else; }
    double Hold(const TCHAR* Key,double Else=0.) const { const double* V=Held.Find(Key); return V?*V:Else; }
} Roll;
FString FilmFile() { return FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("Motion.csv"); }
// The height of the lowest point of a wheel, from the size of its mesh.
bool TyreOf(const USceneComponent* Hub,FVector& Foot,double& Radius)
{
    if(!Hub) return false;
    const UStaticMeshComponent* Solid=Cast<UStaticMeshComponent>(Hub);
    for(int i=0;!Solid && i<Hub->GetNumChildrenComponents();i++) Solid=Cast<UStaticMeshComponent>(Hub->GetChildComponent(i));
    if(!Solid || !Solid->GetStaticMesh()) return false;
    const FBox Size=Solid->GetStaticMesh()->GetBoundingBox();
    Radius=Size.GetExtent().Z*FMath::Abs(Solid->GetComponentScale().Z)*.01;
    Foot=Hub->GetComponentLocation()*.01;
    return true;
}
}

// One frame of the script: what he presses, and the picture when it is time for one. False when the strip is full.
bool AIslandPilot::FilmInput(Control& Input,bool First,const TArray<FString>& Cells)
{
    if(First) {
        static bool bFresh=true;
        if(bFresh) { bFresh=false; IFileManager::Get().Delete(*FilmFile()); }
        Roll=FFilmRoll();
        Roll.Name=Cells[0]; Roll.bOn=true;
        for(const FString& Each:Cells) {
            FString Key,Value;
            if(!Each.Split(TEXT("="),&Key,&Value)) continue;
            Key=Key.TrimStartAndEnd();
            Roll.Keys.Add(Key,FCString::Atod(*Value));
            if(Key==TEXT("cam")) {
                TArray<FString> Points;
                Value.ParseIntoArray(Points,TEXT(";"));
                for(const FString& Each2:Points) {
                    TArray<FString> W;
                    Each2.ParseIntoArrayWS(W);
                    const auto N=[&W](int i,double Else) { return W.IsValidIndex(i)?FCString::Atod(*W[i]):Else; };
                    if(W.Num()>3) Roll.Rail.Add({N(0,0.),FVector(N(1,0.),N(2,0.),N(3,0.)),FVector(N(4,0.),N(5,0.),N(6,0.)),N(7,50.)});
                }
            }
            if(Key!=TEXT("act")) continue;
            TArray<FString> Lines;
            Value.ParseIntoArray(Lines,TEXT(";"));
            for(const FString& Line:Lines) {
                TArray<FString> Words;
                Line.ParseIntoArrayWS(Words);
                if(Words.Num()>1) Roll.Steps.Add({FCString::Atod(*Words[0]),Words[1],Words.Num()>2?FCString::Atod(*Words[2]):1.,Words.Num()>3?FCString::Atod(*Words[3]):0.});
            }
        }
        Game.toybox.Shut(Game); Game.toybox.round=build::Round(); Game.toybox.Clear(Game); if(Roll.Get(TEXT("clean"),1.)>0.) Game.toybox.Upright(Game);
        PenShow->FilmStart(); { Control Los; BlokShow->FilmStep(TEXT("bloklos"),0.,0.,Los); }
        TestStep=1./FMath::Clamp(Roll.Get(TEXT("fps"),30.),10.,240.);
        FApp::SetFixedDeltaTime(TestStep);
        Roll.Heading=Game.Player().yaw; Roll.From=FVector(Game.Player().x,Game.Player().y,Game.Player().z);
        Roll.Own=Camera->GetComponentTransform(); Roll.OwnFov=Camera->FieldOfView;
        bAlone=Roll.Get(TEXT("alone"),0.)>0.;
        // samen=3: so many friends, who do what he does, a moment later (samenlaat) and beside him (samenx, sameny), over a line that is late, shakes and loses.
        SamenFilm(int(Roll.Get(TEXT("samen"),-1.)),Roll.Get(TEXT("samenx"),0.),Roll.Get(TEXT("sameny"),3.),Roll.Get(TEXT("samenlaat"),1.),Roll.Get(TEXT("samentraag"),.02),Roll.Get(TEXT("samenschud"),.01),Roll.Get(TEXT("samenweg"),0.));
        if(Samen) { for(const auto& Each:Roll.Keys) Samen->Wish.Add(FString(Each.Key),Each.Value); Samen->Heading=Roll.Heading; Samen->Began=Roll.From; }
        // decks=1: every place where a road is drawn higher above what he drives on than his wheels are lifted.
        if(Roll.Get(TEXT("decks"),0.)>0.) for(const auto& S:RoadDeck.Strips) {
            double Worst=0.; FVector Where=FVector::ZeroVector; int Bad=0,All=0;
            for(double A=-S.HalfLength+.5;A<S.HalfLength;A+=2.) for(double B=-S.HalfWidth+.5;B<S.HalfWidth;B+=1.5) {
                const FVector At=S.Top+S.Long*A+S.Across*B;
                const double Over=At.Z-Game.Floor(At.X,At.Y,At.Z+.2)-RoadDeck.Rise(At.X,At.Y,Game.Floor(At.X,At.Y,At.Z+.2));
                ++All; if(Over>.06) ++Bad;
                if(Over>Worst) { Worst=Over; Where=At; }
            }
            if(Bad) UE_LOG(LogTemp,Display,TEXT("ISLAND_DECK %.1f %.1f %.2f over %.2f in %d of %d, strip %.0f x %.0f"),Where.X,Where.Y,Where.Z,Worst,Bad,All,S.HalfLength*2.,S.HalfWidth*2.);
        }
        if(Roll.Get(TEXT("folk"),0.)>0.) { UE_LOG(LogTemp,Display,TEXT("ISLAND_FOLK %d people and animals"),Folk.Num()); }
        // folk=1: everybody who walks or stands in a wall, on the water, or well above or under the ground.
        if(Roll.Get(TEXT("folk"),0.)>0.) for(int n=0;n<Folk.Num();n++) {
            const FFolk& F=Folk[n];
            const double A=FMath::DegreesToRadians(F.Heading);
            double Off=0.,Lowest=1.e9; int Hits=0; FVector Where=FVector::ZeroVector,Hit=FVector::ZeroVector;
            const int Last=F.Reach>0.?FMath::CeilToInt(F.Reach):0;
            for(int i=0;i<=Last;i++) {
                const double K=Last?double(i)/Last:0., X=F.Home.X+FMath::Cos(A)*F.Reach*K, Y=F.Home.Y+FMath::Sin(A)*F.Reach*K, Feet=FMath::Lerp(F.Z,F.ZEnd,K);
                const double Soil=Game.Floor(X,Y,Feet+.3);
                if(FMath::Abs(Feet-Soil)>FMath::Abs(Off)) { Off=Feet-Soil; Where=FVector(X,Y,Feet); }
                Lowest=FMath::Min(Lowest,Terrain(X,Y));
                if(Game.Obstructed(X,Y,Feet+.5,.12,1.)) { ++Hits; Hit=FVector(X,Y,Feet); }
            }
            const bool Wet=Lowest<-.3 && !F.bDeck && F.Z<1.;
            if(FMath::Abs(Off)>.15 || Hits || Wet)
                UE_LOG(LogTemp,Display,TEXT("ISLAND_FOLK %d set %d deck %d act %d at %.1f %.1f %.2f reach %.0f heading %.0f: off %.2f at %.1f %.1f, walls %d at %.1f %.1f %.2f, lowest %.2f"),n,int(F.Set),int(F.bDeck),int(F.bAct),F.Home.X,F.Home.Y,F.Z,F.Reach,F.Heading,Off,Where.X,Where.Y,Hits,Hit.X,Hit.Y,Hit.Z,Lowest);
        }
        bPad=Roll.Get(TEXT("pad"),0.)>0.; bScripted=true;
        Game.pet.on=Roll.Get(TEXT("pet"),0.)>0.;
        if(Roll.Get(TEXT("gulls"),0.)>0.) Game.gulls.Settle(Game); else Game.gulls.on=false;
        if(Game.pet.on) {
            auto& Dog=Game.pet;
            FurnishPet();
            Dog.breed=int(Roll.Get(TEXT("breed"),0.)); Dog.collar=int(Roll.Get(TEXT("collar"),0.));
            const Pose& He=Game.Player();
            if(Roll.Get(TEXT("pet"),0.)>1.) { Dog.met=false; Dog.Settle(Game); }
            else {
                Dog.met=true;
                const double A=He.yaw+Roll.Get(TEXT("da"),-.5), D=Roll.Get(TEXT("dd"),1.5);
                const double X=He.x+D*FMath::Cos(A), Y=He.y+D*FMath::Sin(A);
                Dog.Place(Game,X,Y,Game.Stand(X,Y,He.z+.6),He.yaw);
                if(Game.active!=Foot) Dog.Join(Game);
            }
        }
    }
    // His own camera goes on from where it was, whatever picture was taken last.
    if(!First) { Camera->SetWorldTransform(Roll.Own); Camera->SetFieldOfView(Roll.OwnFov); }
    const double T=Roll.Frame*TestStep;
    // Straight from the project things are grey or black until they are made: first everything finished, then a picture.
    if(Roll.Frame<3 || Roll.Frame==int(Roll.Get(TEXT("from"),.5)/TestStep)-4) Unmade();
    Roll.Frame++;
    const Pose& P=Game.Player();
    if(First) CameraWait=0.;
    while(Roll.Next<Roll.Steps.Num() && Roll.Steps[Roll.Next].At<=T+1.e-6) {
        const FFilmStep S=Roll.Steps[Roll.Next++];
        const FString& C=S.Channel;
        const bool On=S.Value>0.;
        if(C==TEXT("use")) Input.use=On; else if(C==TEXT("jump")) Input.jump=On; else if(C==TEXT("horn")) Input.horn=On;
        else if(C==TEXT("reset")) Input.reset=On; else if(C==TEXT("build")) Input.build=On; else if(C==TEXT("whistle")) Input.whistle=On;
        // The toy box: which picture, put one down, turn it, take it back, put everything upright; `aim` points with the mouse
        // at a place (metres ahead of where the film began and to its right), and `spot` with `set` lays a finished thing there.
        else if(C==TEXT("pick")) Input.make.pick=int(S.Value); else if(C==TEXT("place")) Input.make.place=On; else if(C==TEXT("spin")) Input.make.turn=On;
        else if(C==TEXT("undo")) Input.make.undo=On; else if(C==TEXT("upright")) Input.make.upright=On;
        else if(C==TEXT("spot") || C==TEXT("aim")) { Roll.Held.Add(C+TEXT("U"),S.Value); Roll.Held.Add(C+TEXT("V"),S.Second); }
        else if(C==TEXT("set")) {
            const double U=Roll.Hold(TEXT("spotU")), V=Roll.Hold(TEXT("spotV")), X=Roll.From.X+U*FMath::Cos(Roll.Heading)-V*FMath::Sin(Roll.Heading), Y=Roll.From.Y+U*FMath::Sin(Roll.Heading)+V*FMath::Cos(Roll.Heading);
            static int Look=0;
            Game.toybox.Add(Game,build::Part(int(S.Value)),X,Y,FMath::Max(0.,Game.Floor(X,Y,Roll.From.Z+1.2)),Wrap(Roll.Heading+FMath::DegreesToRadians(S.Second)),0.,Look++%20);
        }
        else if(C==TEXT("pak")) Game.heldpak.Trek(Game,island::held::Pak(FMath::Clamp(int(S.Value),0,3)));      // one of his three suits on, 0: off
        else if(C==TEXT("summon")) { Game.Summon(int(S.Value)); GarageShown=-1; ViewYaw=Game.Player().yaw; ViewPitch=-.15; UpdateWorld(0.); }
        else if(C==TEXT("shop")) { if(On && !bGarage) OpenGarage(); else if(!On && bGarage) BrowseGarage(0.,0,0,false,false,true); }
        else if(C==TEXT("pauze")) bHelp=On;                               // the menu over a world that stands still
        // The map: open or shut, how close, and where the hand of the mouse is (in steps of the desk).
        else if(C==TEXT("map")) { if(On && !bMap) OpenMap(); else if(!On) bMap=false; }
        else if(C==TEXT("mapzoom")) Globe.ZoomAim=S.Value; else if(C==TEXT("mapto")) Globe.Aim=FVector2D(S.Value,S.Second);
        else if(C==TEXT("point")) { Pointer=FVector2D(S.Value,S.Second); PointerAge=0.; }
        else if(C==TEXT("shelf")) { const int At=Shelf.Find(int(S.Value)); if(At>=0) { ShelfIndex=At; ShelfSwap=0.; } }
        else if(C==TEXT("step")) BrowseGarage(TestStep,int(S.Value),0,false,false,false);
        else if(C==TEXT("paint")) BrowseGarage(TestStep,0,0,On,false,false);
        else if(C==TEXT("take")) BrowseGarage(TestStep,0,0,false,true,false);
        else if(C==TEXT("speed")) Game.fleet[Game.active].speed=S.Value;
        else if(C==TEXT("fly")) { Game.fleet[Game.active].z+=S.Value; if(Game.Shifter()) Game.TakeOff(); Game.airborne=true; }
        else if(C==TEXT("train")) {                      // the first train comes, so many metres before him
            double At=0.,Side=0.,Rails=0.;
            if(RailNear(P.x,P.y,60.,At,Side,Rails) && !Game.rail.trains.empty()) { Train& Comes=Game.rail.trains[0]; Comes.s=At-S.Value; Comes.speed=S.Second; Comes.stop=-1; Comes.dwell=0.; }
        }
        else if(C.Len()==6 && C.StartsWith(TEXT("train")) && !Game.rail.trains.empty()) {      // train0=40;12 ... train3: that train (express, steam, sun, goods), its nose so many metres before him on the line, so fast; a negative distance: past him already
            double At=0.,Side=0.,Rails=0.;
            if(RailNear(P.x,P.y,60.,At,Side,Rails)) { Train& Comes=Game.rail.trains[size_t(FMath::Clamp(int(C[5]-TCHAR('0')),0,TrainCount-1))]; Comes.s=At-S.Value; Comes.speed=S.Second; Comes.stop=-1; Comes.dwell=0.; }
        }
        else if(C==TEXT("window")) { if(On) RailSeatKey(true); }                                  // Q in the train
        else if(C==TEXT("boom")) { Game.crash.fused=Game.active; Game.crash.fuse=1.e-4; }      // in the next step, as in the game: what happens between two steps is never drawn
        else if(C==TEXT("ogen")) { for(bool& b:OwnPerch.wish) b=On; }              // the same where something carries him
        else if(C==TEXT("binnen")) { if((OwnSeat.Seated(Game)?OwnSeat.Wants(Game):OwnEyes.wish)!=On) SeatToggle(); }          // the button for his own seat
        else if(C==TEXT("toeter")) SeatHorn();
        else if(C==TEXT("bal")) stadionfilm::Ball(Game);                       // the ball of the match at his feet
        else if(C==TEXT("stadion")) { Game.stadion.evenings=255u; Game.stadion.Choose(Stadion::Show(int(S.Value))); }      // the lever: which evening (IslandStadion.h)
        else if(C==TEXT("dino")) {                       // beside dinosaur number so many (IslandDino.h), so many metres from its side, face to face with it
            const auto& B=Game.dinos.all[size_t(FMath::Clamp(int(S.Value),0,Dinos::Count-1))]; Pose& He=Game.fleet[Foot];
            const double A=B.yaw+.75, Off=S.Second!=0.?S.Second:4.;
            He.x=B.x+Off*FMath::Cos(A); He.y=B.y+Off*FMath::Sin(A); He.z=Game.Floor(He.x,He.y,B.z+3.); He.yaw=FMath::Atan2(B.y-He.y,B.x-He.x); He.speed=0.;
            ViewYaw=He.yaw; ViewPitch=-.12; CameraWait=1.35;
        }
        else if(C==TEXT("dier")) {                       // beside his own animal number so many (IslandDieren.h), so many metres from its flank; `dierhier` puts it so many metres before him
            const auto& B=Game.dieren.all[size_t(FMath::Clamp(int(S.Value),0,Dieren::Count-1))]; Pose& He=Game.fleet[Foot]; const double Off=(S.Second!=0.?S.Second:1.)+Dieren::Van(int(S.Value)).half*B.scale;
            He.x=B.x-Off*FMath::Sin(B.yaw); He.y=B.y+Off*FMath::Cos(B.yaw); He.z=Dieren::Van(int(S.Value)).waar==Dieren::Waar::Zee?-1.:Game.Floor(He.x,He.y,B.z+2.); He.yaw=B.yaw-1.57; He.speed=0.; ViewYaw=He.yaw+.5; ViewPitch=-.12; CameraWait=1.35;
        }
        else if(C==TEXT("dierhier")) { const Pose He=Game.Player(); const double Off=S.Second!=0.?S.Second:3.; Game.dieren.PutForTest(FMath::Clamp(int(S.Value),0,Dieren::Count-1),He.x+Off*FMath::Cos(He.yaw),He.y+Off*FMath::Sin(He.yaw),He.yaw+1.57,Game); }
        else if(C==TEXT("dierwild")) {                   // a wild family (IslandDierenWild.h) so many metres before him; it trusts him. `dierkent`: the bits of who knows him, and everybody goes where he belongs
            const Pose He=Game.fleet[Foot]; const double Off=S.Second!=0.?S.Second:9.; const int Volk=FMath::Clamp(int(S.Value),0,Dieren::Wild::Volken-1); auto& W=*Game.dieren.wild; for(int i=0;i<Dieren::Wild::Volken;i++) if(i!=Volk) { W.Weg(i); W.troepen[size_t(i)].rust=600.; }
            W.Zet(Game,Game.dieren,Volk,He.x+Off*FMath::Cos(He.yaw),He.y+Off*FMath::Sin(He.yaw)); W.troepen[size_t(Volk)].vertrouwen=1.; }
        else if(C==TEXT("dierthuis")) {                  // to the home of a wild family: number + 100 for the next one from his house; he stands so many metres from it and looks at it
            double X=0.,Y=0.,Hx=0.,Hy=0.; if(Game.dieren.wild->ThuisVan(Game,int(S.Value)%100,int(S.Value)/100,S.Second!=0.?S.Second:24.,X,Y,Hx,Hy)) { const double Way=FMath::Atan2(Y-Hy,X-Hx); Game.Teleport(Hx,Hy,Way); ViewYaw=Way; ViewPitch=-.10; CameraWait=1.35; UE_LOG(LogTemp,Display,TEXT("ISLAND_THUIS %d at %.0f %.0f, he at %.0f %.0f"),int(S.Value),X,Y,Hx,Hy); }
            else UE_LOG(LogTemp,Display,TEXT("ISLAND_THUIS %d: lives nowhere"),int(S.Value)); }
        else if(C==TEXT("dierval")) { Pose& He=Game.fleet[Foot]; He.z=FMath::Max(0.,Terrain(He.x,He.y))+S.Value; He.speed=10.; He.vz=-20.; Game.airborne=Game.skydive=true; Game.chute=false; Game.dieren.last=Dieren::Draak; }      // he falls from so high; then he whistles
        else if(C==TEXT("dierbij")) { DierShow.Nep=int(S.Value); DierShow.NepOpzij=S.Second!=0.?S.Second:7.; }      // somebody rides along beside him on that animal, with the parade of his own behind it (below nought: gone)
        else if(C==TEXT("dierkent")) { Game.dieren.kent=unsigned(S.Value); Game.dieren.wild->kent2=S.Value>2.e8?~0u:0u; Game.dieren.Settle(Game); }
        else if(C==TEXT("diervlinder")) DierShow.VlinderRust[0]=DierShow.VlinderRust[1]=0.;       // it need not wait for the rare butterfly
        else if(C==TEXT("dierdak")) DierDaken();         // for tests: how high the roofs are, in the log
        else if(C==TEXT("dierappel")) Game.dieren.appel=S.Value;      // an apple in his hand; `dierkist`: beside the crate
        else if(C==TEXT("dierkist")) { double Kx=0.,Ky=0.,Kz=0.; if(Game.dieren.Kist(Kx,Ky,Kz)) { Pose& He=Game.fleet[Foot]; He.x=Kx-.5; He.y=Ky-1.3; He.z=Game.Floor(He.x,He.y,Kz+1.); He.yaw=1.2; He.speed=0.; } }
        else if(C==TEXT("dierei")) { Game.dieren.uit=S.Value>0.; Game.dieren.groei=S.Second; Game.dieren.Settle(Game); }          // the little one is out, and so big
        else if(C==TEXT("star")) {                       // star number so many comes to lie so far in front of his nose
            int k=0; for(Pickup& Each:Game.pickups) if(Each.kind==Item::Star && k++==int(S.Value)) { const Pose& He=Game.fleet[Game.active]; Each.x=He.x+FMath::Cos(He.yaw)*S.Second; Each.y=He.y+FMath::Sin(He.yaw)*S.Second; Each.z=He.z+1.; break; }
        }
        else if(C==TEXT("point")) { Pointer=FVector2D(S.Value,S.Second); PointerAge=0.; }      // the glove, on the desk of 720 high
        else if(C==TEXT("ball")) {
            // A small ball in front of his feet, kicked away as fast as the number says.
            // 0 puts it there; the next one is the kick.
            const int Which=S.Value<=0.?Game.AddProp(Toy::Ball,P.x+.8*FMath::Cos(P.yaw),P.y+.8*FMath::Sin(P.yaw),0.,.24,-1,P.z):int(Game.props.size())-1;
            if(const int Body=S.Value<=0.?-1:Game.props[size_t(Which)].body; Body>=0) {
                auto& B=Game.bodies.bodies[size_t(Body)];
                B.v={S.Value*FMath::Cos(P.yaw+.12),S.Value*FMath::Sin(P.yaw+.12),S.Value*.22}; B.touched=true; Game.bodies.Wake(Body);
                Game.props[size_t(Which)].awake=true;
            }
        }
        else if(C==TEXT("prop")) Game.AddProp(Toy(FMath::Clamp(int(S.Value),0,int(Toy::Count)-1)),P.x+S.Second*FMath::Cos(P.yaw),P.y+S.Second*FMath::Sin(P.yaw),P.yaw+.2,1.,-1,P.z);      // a loose thing so far ahead of him
        else if(C==TEXT("treat")) { auto& Q=Game.fair.treats; Q.holds=Treats::Kind(FMath::Clamp(int(S.Value),0,int(Treats::Kinds)-1)); Q.left=1.; ++Q.gifts; }      // in his hand
        else if(C==TEXT("dress")) { if(On && !bDress) OpenWardrobe(false); else if(!On && bDress) CloseWardrobe(); }
        else if(C==TEXT("tab") && bDress) BrowseWardrobe(0.,nullptr,FVector2D::ZeroVector,false,false,int(S.Value),0.,false);
        else if(C==TEXT("wear") && bDress) BrowseWardrobe(0.,nullptr,FVector2D(S.Value,S.Second),false,false,0,0.,false);
        else if(C==TEXT("heading")) { Roll.Held.Remove(TEXT("toX")); Roll.Held.Remove(TEXT("road")); Roll.Held.Add(C,S.Value); }
        else if(C==TEXT("to")) { Roll.Held.Remove(TEXT("heading")); Roll.Held.Add(TEXT("toX"),S.Value); Roll.Held.Add(TEXT("toY"),S.Second); }
        else if(KleinFilm(C,S.Value,S.Second)) {}                                                            // tiny and gigantic: IslandKleinShow.cpp
        else if(BlokShow->FilmStep(C,S.Value,S.Second,Input)) {}                                              // digging and building on the island of blocks
        else if(PenShow->FilmStep(C,S.Value,S.Second,Input,Roll.From,Roll.Heading)) {}                         // the magic pencil: IslandPotloodFilm.cpp
        else if(C==TEXT("free")) { Roll.Held.Remove(TEXT("toX")); Roll.Held.Remove(TEXT("heading")); Roll.Held.Remove(TEXT("road")); }
        else if(C==TEXT("look")) { ViewYaw=P.yaw+S.Value; CameraWait=1.35; }
        else if(C==TEXT("oud")) Game.wens.oud=On; else if(C==TEXT("hulp")) Game.wens.hulp=On?speler::Gewoon:speler::Groot;      // rides as in package 8; and the light hand (IslandHulp.h)
        else if(C==TEXT("hold")) { Roll.Held.Add(TEXT("pace"),S.Value); Roll.Held.Remove(TEXT("go")); Roll.Held.Remove(TEXT("brake")); }
        else {
            if(C==TEXT("go") || C==TEXT("brake")) Roll.Held.Remove(TEXT("pace"));
            Roll.Held.Add(C,S.Value);          // go, brake, steer, up, boost, turn (the right stick), road
        }
    }
    Input.go=Roll.Hold(TEXT("go")); Input.brake=Roll.Hold(TEXT("brake")); Input.steer=Roll.Hold(TEXT("steer")); Input.up=Roll.Hold(TEXT("up"));
    Input.boost=Roll.Hold(TEXT("boost"))>0.;
    if(const int Plays=int(Roll.Hold(TEXT("robot"))); Plays>0) SpelRobotPlays(Input,Plays,int(Roll.Get(TEXT("robotkant"),0.)),TestStep);      // on the fair or the meadow by himself (IslandSpelFilm.cpp)
    PenShow->FilmDraw(Input,Roll.From,Roll.Heading,TestStep); BlokShow->FilmDraw(Input,TestStep);
    if(Roll.Held.Contains(TEXT("werk"))) MaatPress(Input,Roll.Hold(TEXT("werk"))>0.,TestStep);          // F held: water, or throwing out of the window
    Input.make.hold=Roll.Hold(TEXT("holds"))>0.; Input.make.clear=Roll.Hold(TEXT("clear"));
    if(Game.toybox.open && Roll.Held.Contains(TEXT("aimU"))) {
        const double U=Roll.Hold(TEXT("aimU")), V=Roll.Hold(TEXT("aimV"));
        const FVector Eye=Camera->GetComponentLocation()*.01;
        FVector To(Roll.From.X+U*FMath::Cos(Roll.Heading)-V*FMath::Sin(Roll.Heading),Roll.From.Y+U*FMath::Sin(Roll.Heading)+V*FMath::Cos(Roll.Heading),0.);
        To.Z=FMath::Max(0.,Game.Floor(To.X,To.Y,Roll.From.Z+3.));
        const FVector Way=(To-Eye).GetSafeNormal();
        auto& M=Input.make;
        M.aimed=true; M.eye[0]=Eye.X; M.eye[1]=Eye.Y; M.eye[2]=Eye.Z; M.line[0]=Way.X; M.line[1]=Way.Y; M.line[2]=Way.Z;
    }
    if(const double Turn=Roll.Hold(TEXT("turn")); Turn!=0.) { ViewYaw=Wrap(ViewYaw+Turn*TestStep); CameraWait=1.35; }
    if(const double* Pace=Roll.Held.Find(TEXT("pace"))) {
        Input.go=FMath::Clamp((*Pace-P.speed)*.35,0.,1.);
        Input.brake=FMath::Clamp((P.speed-*Pace-1.5)*.2,0.,1.);
    }
    // To a place, in a direction or along a road, the way a child holds the stick.
    double Aim=1.e9;
    if(const double* H=Roll.Held.Find(TEXT("heading"))) Aim=*H;
    if(const double* X=Roll.Held.Find(TEXT("toX"))) Aim=FMath::Atan2(Roll.Hold(TEXT("toY"))-P.y,*X-P.x);
    if(const double* Way=Roll.Held.Find(TEXT("road"))) {
        // 1 the mountain road, 2 to 4 the side roads, 5 and 6 the drives, 7 the racetrack, 8 the way round on Dino-eiland, 97 and 98 the race through the old and the new city; minus the other way.
        const int Which=FMath::Abs(int(*Way));
        const double Dir=*Way<0.?-1.:1., Ahead=7.+FMath::Abs(P.speed)*.55;
        {
            // And from 10 on: every road outside the cities, in the order of CountryRoads().
            static const std::vector<Waypoint> Through[2]={island::wijk::RaceCourse(island::wijk::OldTown).line,island::wijk::RaceCourse(island::wijk::NewTown).line};
            const std::vector<Waypoint>& Line=Which==97 || Which==98?Through[Which-97]:Which==1?RoadOf("pas").line:Which>=10?CountryRoads()[FMath::Min(Which-10,int(CountryRoads().size())-1)].line:Which<=4?SideRoad(Which-2):Which<=6?Drive(Which-5):Which==8?dino::Track():TrackLine();
            int Near=0; double Best=1.e18;
            for(int i=0;i<int(Line.size());i++) { const double D=FMath::Square(Line[i].x-P.x)+FMath::Square(Line[i].y-P.y); if(D<Best) { Best=D; Near=i; } }
            int At=Near; double Gone=0.;
            while(Gone<Ahead) {
                const int On=At+int(Dir);
                if(On<0 || On>=int(Line.size())) break;
                Gone+=FMath::Sqrt(FMath::Square(Line[On].x-Line[At].x)+FMath::Square(Line[On].y-Line[At].y)); At=On;
            }
            Aim=FMath::Atan2(Line[At].y-P.y,Line[At].x-P.x);
        }
    }
    // "job 1": he works (IslandWork.h). After the arrow, and the button once there is something to do.
    if(Roll.Hold(TEXT("job"))>0.) {
        Waypoint To{}; double Reach=0.;
        if(Game.yards.Goal(Game,To,Reach)) {
            Aim=FMath::Atan2(To.y-P.y,To.x-P.x);
            const double Far=FMath::Sqrt(FMath::Square(To.x-P.x)+FMath::Square(To.y-P.y)), Want=FMath::Min(Far*.9+1.5,FMath::Abs(Wrap(Aim-P.yaw))>.7?3.6:10.);
            Input.go=P.speed<Want?1.:0.; Input.brake=P.speed>Want+2.5?1.:0.;
        } else { Input.go=0.; Input.brake=P.speed>.8?1.:0.; Input.horn=Roll.Frame%70==0; }
    }
    if(const double Asked1=Roll.Hold(TEXT("geheim")); Asked1>0.) {
        // Before secret so many (from 1), as if he had come walking there: where they lie, the island knows only here. geheimvan= metres away, geheimdag 1: he found it before.
        static double Went=0.; if(First) Went=0.; auto& Q=Game.regie; if(Q.geheim && Went!=Asked1) {
            Went=Asked1; for(size_t k=0;k<Q.geheim->spots.size();k++) Q.geheim->Place(Game,int(k)); Q.geheim->placed=Q.geheim->spots.size(); const int k=FMath::Clamp(int(Asked1)-1,0,int(Q.geheim->spots.size())-1); const auto& A=Q.geheim->spots[size_t(k)];
            if(Roll.Hold(TEXT("geheimdag"))>0.) { const int Chain1=k<Geheim::Chains()*Geheim::Chain?-1:k-Geheim::Chains()*Geheim::Chain; for(int i=0;i<Geheim::Chains()*Geheim::Chain;i++) if(i==k || i/Geheim::Chain==Chain1) Q.geheim->found[size_t(i/64)]|=uint64_t(1)<<(i%64); }
            const double Far1=Roll.Hold(TEXT("geheimvan"))>0.?Roll.Hold(TEXT("geheimvan")):9.; if(A.here) { Game.Teleport(A.x+Far1*FMath::Cos(A.yaw),A.y+Far1*FMath::Sin(A.yaw),A.yaw+PI); ViewYaw=A.yaw+PI; } UE_LOG(LogTemp,Display,TEXT("ISLAND_GEHEIM %d %s at %.0f %.0f %.1f"),k,A.here?TEXT("lies"):TEXT("lies nowhere"),A.x,A.y,A.z);
        }
    }
    if(Roll.Hold(TEXT("regiespeelt"))>0.) { static RegieKid Kid; if(First) Kid=RegieKid(); Control Played; Kid.Play(Game,Played,TestStep); if(Played.go>0.) { Aim=Played.viewYaw; Input.go=1.; Input.boost=Played.boost; } Input.use|=Played.use; }      // he plays along in the story (IslandRegieSpeler.h)
    if(Roll.Hold(TEXT("lichtje"))>0.) if(const auto& Q=Game.regie; Q.geheim && Q.geheim->wisp.On()) { const auto& W=Q.geheim->wisp; Aim=FMath::Atan2(W.y-P.y,W.x-P.x); Input.go=FMath::Square(W.x-P.x)+FMath::Square(W.y-P.y)>10.?1.:0.; Input.boost=true; }      // he goes after the little light
    if(Roll.Hold(TEXT("tochtgang"))>0.) {      // he does the whole ring of the long adventure by himself (IslandTochtSpeler.h); tochtdeel= where he begins
        static tocht::Ganger Kind; static int Deel1=-1; if(First) { Kind=tocht::Ganger(); Kind.deel=int(Roll.Get(TEXT("tochtdeel"),0.)); Deel1=-1; } Control Played; Kind.Play(Game,Played,TestStep);
        if(Kind.deel!=Deel1) { Deel1=Kind.deel; UE_LOG(LogTemp,Display,TEXT("ISLAND_GANG %s: %s after %.1f s, picture %d, at %.0f %.0f %.1f"),*Roll.Name,ANSI_TO_TCHAR(tocht::Ganger::Naam(Deel1)),T,Roll.Taken,P.x,P.y,P.z); }
        if(Played.go>0. && !Game.tocht.Busy()) Aim=Played.viewYaw; Input.go=Played.go; Input.boost=Played.boost; Input.up=Played.up; Input.use|=Played.use; }
    if(First && Roll.Hold(TEXT("totmorgen"))>0.) { Game.regie.morgen.reset(); Goodnight(true); }      // he stops for today: the lamps in his garden (IslandMorgen.h)
    if(Roll.Hold(TEXT("voetbal"))>0.) Aim=stadionfilm::Play(Game,Input,Roll.Hold(TEXT("voetbal")),TestStep);      // he joins in with whatever goes on in the stadium
    if(Aim<1.e8) {
        if(Game.active==Foot) {
            // The way a child does it: the key that points there on the screen, and another one when that goes wrong.
            const double Off=Wrap(Aim-ViewYaw), Wrong=FMath::Abs(Wrap(Aim-P.yaw)), Pace=FMath::Max(Input.go,.02);
            if(Roll.Pressed<0. || (Wrong>.3 && T-Roll.Pressed>.35)) { Roll.Pressed=T; Roll.Way=FMath::RoundToDouble(Off/(PI*.25))*PI*.25; }
            Input.go=Pace*FMath::Max(0.,FMath::Cos(Roll.Way)); Input.brake=Pace*FMath::Max(0.,-FMath::Cos(Roll.Way)); Input.steer=Pace*FMath::Sin(Roll.Way);
            for(double* Each:{&Input.go,&Input.brake,&Input.steer}) if(FMath::Abs(*Each)<.01) *Each=0.;
        } else Input.steer=FMath::Clamp(Wrap(Aim-P.yaw)*2.6,-1.,1.);
    }
    // `keys 1`: what steers him are keys, all or nothing. `keys .3`: a child on those keys, that sees three tenths of a second too late where the road goes.
    if(const double Late=Roll.Hold(TEXT("keys")); Late>0. && Game.active!=Foot) {
        static std::vector<double> Seen; static double Pressed=0.; if(First) { Seen.clear(); Pressed=0.; }
        if(Late<1. && Aim<1.e8) {
            Seen.push_back(Wrap(Aim-P.yaw)); const double Off=Seen[size_t(FMath::Max(0,int(Seen.size())-1-int(Late/TestStep)))];
            Pressed=Pressed!=0.?(FMath::Abs(Off)>.03?(Off>0.?1.:-1.):0.):FMath::Abs(Off)>.1?(Off>0.?1.:-1.):0.; Input.steer=Pressed;
        }
        Input.by=Input.steer!=0.?handje::Keys:handje::Number;
    }
    // mx, my: the mouse in radians a second; press: its button; turn: the right stick.
    Chase.Look(Game,Input,{Roll.Hold(TEXT("mx"))*TestStep,Roll.Hold(TEXT("my"))*TestStep,Roll.Hold(TEXT("turn"))*TestStep,0.,Roll.Hold(TEXT("press"))>0. && Game.active!=Foot,0},TestStep);
    OwnSeat.Look(Game,(Roll.Hold(TEXT("mx"))+Roll.Hold(TEXT("turn")))*TestStep,Roll.Hold(TEXT("my"))*TestStep,Chase.Aiming(),Chase.yaw,TestStep);
    OwnEyes.Look(Game,0.,Roll.Hold(TEXT("my"))*TestStep,TestStep);
    if(bGarage) BrowseGarage(TestStep,0,0,false,false,false);
    if(bDress) BrowseWardrobe(TestStep,nullptr,FVector2D::ZeroVector,false,false,0,0.,false);
    const int Every=FMath::Max(1,int(Roll.Get(TEXT("every"),6.))), Count=int(Roll.Get(TEXT("n"),12.));
    const int From=int(Roll.Get(TEXT("from"),.5)/TestStep), Total=FMath::Max(From+Every*Count,int(Roll.Get(TEXT("len"),0.)/TestStep));
    if(Roll.Frame>=From && (Roll.Frame-From)%Every==0 && Roll.Taken<Count) {
        if(!Roll.Taken) { UE_LOG(LogTemp,Display,TEXT("ISLAND_CLIP %s at %.4f s of the tape, %d pictures of %.5f s"),*Roll.Name,TapeSamples/double(klank::Rate),Count,Every*TestStep); }
        Capture(FString::Printf(TEXT("%s-%02d"),*Roll.Name,Roll.Taken));
        Roll.Taken++;
    }
    if(Roll.Frame<=Total) return true;
    Camera->SetWorldTransform(Roll.Own); Camera->SetFieldOfView(Roll.OwnFov);
    if(bGarage) BrowseGarage(0.,0,0,false,false,true);
    FFileHelper::SaveStringToFile(Roll.Log,*FilmFile(),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    UE_LOG(LogTemp,Display,TEXT("ISLAND_FILM %s %d pictures, %d frames"),*Roll.Name,Roll.Taken,Roll.Frame);
    // What a picture costs here, the last two thirds of the film: for comparing two films of the same thing.
    if(Roll.Frame>300 && TestTimes.Num()>Roll.Frame*2/3) {
        TArray<double> Costs(TestTimes.GetData()+TestTimes.Num()-Roll.Frame*2/3,Roll.Frame*2/3);
        Costs.Sort(); double Sum=0.; const int Most=Costs.Num()*9/10;
        for(int i=0;i<Most;i++) Sum+=Costs[i];
        UE_LOG(LogTemp,Display,TEXT("ISLAND_FILM_COST %s median %.2f ms, mean without the slowest tenth %.2f ms, p99 %.2f ms"),*Roll.Name,Costs[Costs.Num()/2],Sum/Most,Costs[Costs.Num()*99/100]);
    }
    if(Roll.Tyres) { UE_LOG(LogTemp,Display,TEXT("ISLAND_TYRES %s traffic wheels above the road: %.3f to %.3f, on average %.3f"),*Roll.Name,Roll.Low,Roll.High,Roll.Sum/Roll.Tyres); }
    Roll=FFilmRoll(); bAlone=bPad=bScripted=false;
    TestStep=1./30.; FApp::SetFixedDeltaTime(TestStep);
    return false;
}

// After the world has moved: what did everything do in this frame, and from where is the picture taken?
void AIslandPilot::FilmFrame()
{
    if(!Roll.bOn) return;
    Roll.Own=Camera->GetComponentTransform(); Roll.OwnFov=Camera->FieldOfView;
    const Pose& P=Game.Player();
    const Model& Type=Game.Ride();
    const bool Walking=Game.active==Foot;
    const Kind Family=Game.KindOf(Game.active);
    const USceneComponent* Ride=Rides[Game.active];
    const FVector Body=Ride->GetComponentLocation()*.01, Eye=Roll.Own.GetLocation()*.01;
    const FRotator Tilt=Ride->GetComponentRotation(), Look=Roll.Own.Rotator();
    const sight::Point Pupil{Eye.X,Eye.Y,Eye.Z};
    // Is the lens in a wall, under the ground, in what he sits in, or is something between it and him?
    int Wall=0;
    Game.crash.Walls(Game.walls).Near(Eye.X,Eye.Y,.3,[&](int i) { if(!sight::Post(Game.walls[i]) && sight::Within(Game.walls[i],Pupil,0.)) Wall=1; });
    const double Above=Eye.Z-sight::Bottom(Pupil,-1.e9);
    const double Reach=sight::Walls(Game,Pupil,{P.x,P.y,P.z+(Walking?1.1:1.2)},.02);
    const FVector In=Ride->GetComponentTransform().InverseTransformPosition(Eye*100.)*.01;
    const int Inner=!Walking && FMath::Abs(In.X)<Type.length*.5 && FMath::Abs(In.Y)<FMath::Min(Type.width*.5,3.) && In.Z>0. && In.Z<(Type.length<5.6?1.4:Type.length<7.5?2.2:3.1)?1:0;
    Roll.Log+=FString::Printf(TEXT("%s,%d,%.4f,%d,%d,%d,"),*Roll.Name,Roll.Frame,TestStep,int(Game.active),Game.model[Game.active],int(Family));
    Roll.Log+=FString::Printf(TEXT("%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.2f,"),Eye.X,Eye.Y,Eye.Z,Look.Pitch,Look.Yaw,Look.Roll,Roll.OwnFov);
    Roll.Log+=FString::Printf(TEXT("%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.3f,%.3f,%d,"),P.x,P.y,P.z,P.yaw,P.pitch,P.bank,P.speed,P.vz,int(Game.airborne));
    Roll.Log+=FString::Printf(TEXT("%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,"),Body.X,Body.Y,Body.Z,Tilt.Pitch,Tilt.Yaw,Tilt.Roll);
    Roll.Log+=FString::Printf(TEXT("%d,%.3f,%.3f,%d,%.3f,%.3f,"),Wall,Above,Reach,Inner,Chase.arm,ViewClip);
    // The wheels: how far their lowest point is above the road that is drawn there.
    const FRig* Rig=Game.active>=Garage?RigOf(Game.active):nullptr;
    const int Story=Game.active==Trail?0:Game.active==Striker?1:Game.active==Rally?2:Game.active==Rio?3:-1;
    for(int j=0;j<4;j++) {
        const USceneComponent* Hub=Rig?Rig->Axle[j]:Story>=0?Wheels[Story][j]:nullptr;
        FVector At; double Radius=0.;
        if(Walking || !TyreOf(Hub,At,Radius)) { Roll.Log+=TEXT(",,"); continue; }
        const FVector Axis=Hub->GetComponentTransform().GetUnitAxis(EAxis::Y);
        const double Foot2=At.Z-Radius*FMath::Sqrt(FMath::Max(0.,1.-Axis.Z*Axis.Z));
        const double Floor=Game.Floor(At.X,At.Y,FMath::Max(Foot2,P.z)+.3);
        Roll.Log+=FString::Printf(TEXT("%.4f,%.2f,"),Foot2-Floor-RoadDeck.Rise(At.X,At.Y,Floor),Hub->GetRelativeRotation().Yaw);
    }
    // The bodywork on its springs, and where the driver sits in it.
    const USceneComponent* Shell=Rig?Rig->Body:Story>=0?Bodies[Story]:nullptr;
    const FVector Sits=Cast2.Hero.bSeen?Ride->GetComponentTransform().InverseTransformPosition(Cast2.Hero.Was.GetLocation())*.01:FVector::ZeroVector;
    Roll.Log+=FString::Printf(TEXT("%.4f,%.3f,%.3f,%d,%.4f,%.4f,%.4f,%.4f,%d"),Shell?Shell->GetRelativeLocation().Z*.01:0.,Shell?Shell->GetRelativeRotation().Pitch:0.,Shell?Shell->GetRelativeRotation().Roll:0.,
        int(Cast2.Hero.bSeen),Sits.X,Sits.Y,Sits.Z,Game.motion.compression,int(Game.sound));
    Roll.Log+=LINE_TERMINATOR;
    // Traffic that appears, vanishes or leaps where he can see it.
    const FVector Way=Look.Vector();
    Roll.Drivers.SetNum(Cars.Num()); Roll.Places.SetNum(Cars.Num());
    for(int i=0;i<Cars.Num();i++) {
        const FVector Now=Cars[i].Root->GetComponentLocation()*.01, Was=Roll.Places[i];
        const int Driver=Cars[i].Driver, Old=Roll.Drivers[i];
        Roll.Places[i]=Now; Roll.Drivers[i]=Driver;
        if(Roll.bNew) continue;
        const auto Seen=[&](const FVector& At) { const FVector D=At-Eye; const double L=D.Size(); return L<400. && FVector::DotProduct(D/FMath::Max(1.,L),Way)>.62 && sight::Walls(Game,Pupil,{At.X,At.Y,At.Z+1.},.02)>=.98; };
        if(Driver!=Old && ((Driver>=0 && Seen(Now)) || (Old>=0 && Seen(Was)))) {
            UE_LOG(LogTemp,Display,TEXT("ISLAND_POP %s frame %d car %d: driver %d to %d at %.0f m / %.0f m"),*Roll.Name,Roll.Frame,i,Old,Driver,FVector::Dist(Was,Eye),FVector::Dist(Now,Eye));
        }
        else if(Driver>=0 && Driver==Old && FVector::Dist(Was,Now)>60.*TestStep+.6 && Seen(Now)) {
            UE_LOG(LogTemp,Display,TEXT("ISLAND_LEAP %s frame %d car %d: %.1f m at %.0f m"),*Roll.Name,Roll.Frame,i,FVector::Dist(Was,Now),FVector::Dist(Now,Eye));
        }
    }
    // How far the wheels of the traffic near him are above the road as it is drawn.
    for(const auto& Auto:Cars) if(Auto.Driver>=0 && FVector::Dist(Auto.Root->GetComponentLocation()*.01,Body)<60.) for(const auto* Hub:Auto.Axle) {
        FVector At; double Radius=0.;
        if(!TyreOf(Hub,At,Radius)) continue;
        const double Floor=Game.Floor(At.X,At.Y,At.Z), Gap=At.Z-Radius-Floor-RoadDeck.Rise(At.X,At.Y,Floor);
        Roll.Low=FMath::Min(Roll.Low,Gap); Roll.High=FMath::Max(Roll.High,Gap); Roll.Sum+=Gap; ++Roll.Tyres;
    }
    Roll.bNew=false;
    Riders.Eye=FVector::ZeroVector;
    const int View=int(Roll.Get(TEXT("view"),0.));
    if(Roll.Rail.Num()) { Glide(); return; }
    // auto=1: beside the nearest car of the traffic, auto=2: beside the nearest bus (va, vd, vz, vt, vx as with him).
    if(const int Whose=int(Roll.Get(TEXT("auto"),0.));Whose>0) {
        const auto Goes=[&](int k) { return Cars.IsValidIndex(k) && Cars[k].Driver>=0 && Cars[k].Root->IsVisible(); };
        if(!Goes(Roll.Beside)) {
            Roll.Beside=-1; double Best=1.e9;
            for(int i=0;i<Cars.Num();i++) if(Goes(i) && (Whose==1 || (Cars[i].Model>=0 && ModelAt(Cars[i].Model).length>9.))) { const double D=FVector::Dist(Cars[i].Root->GetComponentLocation()*.01,Body); if(D<Best) { Best=D; Roll.Beside=i; } }
        }
        if(Roll.Beside>=0) {
            const FTransform& There=Cars[Roll.Beside].Root->GetComponentTransform(); const double Yaw=FMath::DegreesToRadians(There.Rotator().Yaw), A=Yaw+FMath::DegreesToRadians(Roll.Get(TEXT("va"),60.)), D=Roll.Get(TEXT("vd"),4.);
            const FVector Mid=There.GetLocation()*.01+FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.)*Roll.Get(TEXT("vx"),.3), Spot=Mid+FVector(FMath::Cos(A)*D,FMath::Sin(A)*D,Roll.Get(TEXT("vz"),1.4));
            Riders.Eye=Spot*100.; Camera->SetWorldLocationAndRotation(Riders.Eye,(Mid+FVector(0.,0.,Roll.Get(TEXT("vt"),1.))-Spot).Rotation()); Camera->SetFieldOfView(float(Roll.Get(TEXT("vf"),50.))); Camera->PostProcessSettings.MotionBlurAmount=0.f;
        }
        return;
    }
    if(bGarage || bDress || View==0) return;
    const bool OnDog=Roll.Get(TEXT("dog"),0.)>0. && Game.pet.on;
    const Pose Dog=Game.pet.World(Game);
    // From outside: beside his wheels, in front, behind or above.
    static const double Angles[]={0.,90.,28.,180.,90.};
    const double Long=Walking?1.5:FMath::Max(Type.length,Type.width);
    const double Angle=(Roll.Get(TEXT("vh"),0.)>0.?Roll.Heading:Roll.Get(TEXT("dog"),0.)>0.?Dog.yaw:P.yaw)+FMath::DegreesToRadians(Roll.Get(TEXT("va"),Angles[FMath::Clamp(View,0,4)]));
    const double Far=Roll.Get(TEXT("vd"),Walking?3.2:1.15*Long+1.8), High=Roll.Get(TEXT("vz"),View==4?Long*1.2:Walking?.75:View==1?.45:1.1);
    const double Mid=Walking?.7:Family==Kind::Plane || Family==Kind::Heli?Long*.1+.6:FMath::Min(1.2,Type.length*.14);
    const double Ahead=Roll.Get(TEXT("vx"),0.);
    const FVector Centre=OnDog?FVector(Dog.x,Dog.y,Dog.z):FVector(Walking?P.x:Body.X,Walking?P.y:Body.Y,Walking?P.z:Body.Z)+FVector(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.)*Ahead;
    FVector Stand=Centre+FVector(FMath::Cos(Angle)*Far,FMath::Sin(Angle)*Far,High);
    const double Land=FMath::Max3(0.,sight::Bottom({Stand.X,Stand.Y,Stand.Z+.5},-1.e9),Terrain(Stand.X,Stand.Y));
    if(Roll.Get(TEXT("wet"),0.)<=0.) Stand.Z=FMath::Max(Stand.Z,Land+.22);
    const FVector Aim=Centre+FVector(0.,0.,Roll.Get(TEXT("vt"),Mid));
    Camera->SetWorldLocationAndRotation(Stand*100.,(Aim-Stand).Rotation());
    Camera->SetFieldOfView(float(Roll.Get(TEXT("vf"),50.)));
    Camera->PostProcessSettings.MotionBlurAmount=0.f;
}

// The gliding camera: through its points in one smooth line, never through the ground.
void AIslandPilot::Glide()
{
    const Pose& P=Game.Player();
    const int On=int(Roll.Get(TEXT("on"),0.)), Which=int(Roll.Get(TEXT("dino"),-1.));
    const bool Tracks=Roll.Get(TEXT("aim"),0.)>0. || Which>=0;
    const FVector Now=Game.active==Foot?FVector(P.x,P.y,P.z):Rides[Game.active]->GetComponentLocation()*.01;
    if(!Roll.bRail) { Roll.bRail=true; Roll.Turned=P.yaw; }
    Roll.Turned=Wrap(Roll.Turned+Wrap(P.yaw-Roll.Turned)*(1.-FMath::Exp(-TestStep/FMath::Max(.01,Roll.Get(TEXT("calm"),.45)))));
    const auto Place=[&](const FVector& V,bool His) {
        if(!His && On==0) return V;
        const double Yaw=His || On==1?Roll.Turned:Roll.Heading; const FVector From=His || On==1?Now:Roll.From;
        return From+FVector(V.X*FMath::Cos(Yaw)-V.Y*FMath::Sin(Yaw),V.X*FMath::Sin(Yaw)+V.Y*FMath::Cos(Yaw),V.Z);
    };
    // Between two points as a curve through the ones around them; it starts and stops gently at the ends.
    const double T=Roll.Frame*TestStep-Roll.Get(TEXT("from"),.5);
    const auto& R=Roll.Rail; int k=0; while(k+1<R.Num() && R[k+1].T<=T) ++k;
    const int a=FMath::Max(0,k-1), c=FMath::Min(R.Num()-1,k+1), d=FMath::Min(R.Num()-1,k+2);
    const double U=c>k?FMath::Clamp((T-R[k].T)/FMath::Max(.001,R[c].T-R[k].T),0.,1.):0.;
    const auto Curve=[&](auto Of) {
        const auto Slope=[&](int i,int j,int m) { return m>i?(Of(R[m])-Of(R[i]))/FMath::Max(.001,R[m].T-R[i].T):(Of(R[j])-Of(R[j]))*1.; };
        const double L=R[c].T-R[k].T, U2=U*U, U3=U2*U;
        return Of(R[k])*(2.*U3-3.*U2+1.)+Slope(a,k,c)*(L*(U3-2.*U2+U))+Of(R[c])*(3.*U2-2.*U3)+Slope(k,c,d)*(L*(U3-U2));
    };
    FVector At=Place(Curve([](const FFilmRail& Q) { return Q.At; }),false), Aim=Curve([](const FFilmRail& Q) { return Q.Aim; });
    if(Which>=0) { const auto& B=Game.dinos.all[size_t(FMath::Clamp(Which,0,Dinos::Count-1))]; Aim+=FVector(B.x,B.y,B.z); }
    else Aim=Place(Aim,Tracks);
    if(Roll.Get(TEXT("wet"),0.)<=0.) At.Z=FMath::Max(At.Z,FMath::Max3(0.,sight::Bottom({At.X,At.Y,At.Z+.5},-1.e9),Terrain(At.X,At.Y))+.25);
    FRotator Way=(Aim-At).Rotation(); Way.Roll=Roll.Get(TEXT("tilt"),0.);
    if(const double Hand=Roll.Get(TEXT("hand"),0.); Hand>0.) { Way.Pitch+=Hand*FMath::PerlinNoise1D(float(T*1.7+31.)); Way.Yaw+=Hand*FMath::PerlinNoise1D(float(T*1.4+7.)); Way.Roll+=.5*Hand*FMath::PerlinNoise1D(float(T*1.1+53.)); }
    Camera->SetWorldLocationAndRotation(At*100.,Way);
    Camera->SetFieldOfView(float(Curve([](const FFilmRail& Q) { return Q.Fov; })));
    auto& Glass=Camera->PostProcessSettings;
    Glass.bOverride_MotionBlurAmount=true; Glass.MotionBlurAmount=float(Roll.Get(TEXT("mb"),.4));
    const double Stop=Roll.Get(TEXT("dof"),0.);
    Glass.bOverride_DepthOfFieldFstop=Glass.bOverride_DepthOfFieldFocalDistance=Stop>0.;
    if(Stop>0.) { Glass.DepthOfFieldFstop=float(Stop); Glass.DepthOfFieldFocalDistance=float(FMath::Max(.5,FVector::Dist(At,Aim))*100.); }
}
bool AIslandPilot::FilmQuiet() const { return Roll.bOn && Roll.Get(TEXT("quiet"),0.)>0.; }
double AIslandPilot::FilmKey(const TCHAR* Key,double Else) const { return Roll.bOn?Roll.Get(Key,Else):Else; }
FString AIslandPilot::FilmName() const { return Roll.bOn?Roll.Name:FString(); }
bool AIslandPilot::FilmWave() const { return (Roll.bOn && Roll.Hold(TEXT("wave"))>0.) || (Samen && Samen->Waving>0.); }       // act channel: he turns round and waves
