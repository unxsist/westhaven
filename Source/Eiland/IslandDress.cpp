// The dressing room: his face, his clothes, his hat, every colour, and his name. What he changes
// shows on him at once. New things come with the levels and with what the friends give him.
#include "IslandPaint.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

#include "IslandSamenBank.h"
using namespace island;

namespace
{
constexpr uint32 Skins[]={0xfbdcc4,0xf2c49b,0xdba274,0xb87a4c,0x8a5636,0x5c3822};
constexpr uint32 Hairs[]={0x5a3820,0x2a1c14,0x8f5a2a,0xd9a441,0xf3d98a,0xc4461f,0x15171c,0x9aa3ad,0x2f7dff,0xff5fa2};
constexpr uint32 Cloths[]={0xe0322b,0xff7a1a,0xffcf1f,0x2fae4a,0x17a3a8,0x1f63d8,0x1d2c5c,0x7a3fc4,0xff5fa2,0xf4f4f2,0x7d858f,0x1b1e24};
constexpr uint32 Trousers[]={0x35558a,0x1b2436,0x8f7650,0x5b6470,0xf0f0ee,0xc02a26,0x2b7d42,0x1f63d8};
constexpr uint32 Soles[]={0xf4f4f2,0x1b1e24,0xe0322b,0x1f63d8,0xffcf1f,0x2fae4a,0xff5fa2,0x7a4a26};
constexpr uint32 Collars[]={0xe0322b,0x1f63d8,0xffcf1f,0x2fae4a,0xff5fa2,0xff7a1a,0x7a3fc4,0x17a3a8};
struct FTabs { const TCHAR* Word; };
constexpr int Tabs=5;
constexpr int PerLine=10;          // letters on one line
}

int AIslandPilot::DyeCount(EDye List)
{
    switch(List) {
    case EDye::Skin: return UE_ARRAY_COUNT(Skins);
    case EDye::Hair: return UE_ARRAY_COUNT(Hairs);
    case EDye::Lower: return UE_ARRAY_COUNT(Trousers);
    case EDye::Shoes: return UE_ARRAY_COUNT(Soles);
    case EDye::Collar: return UE_ARRAY_COUNT(Collars);
    default: return UE_ARRAY_COUNT(Cloths);
    }
}
uint32 AIslandPilot::Dye(EDye List,int Index)
{
    Index=FMath::Clamp(Index,0,DyeCount(List)-1);
    switch(List) {
    case EDye::Skin: return Skins[Index];
    case EDye::Hair: return Hairs[Index];
    case EDye::Lower: return Trousers[Index];
    case EDye::Shoes: return Soles[Index];
    case EDye::Collar: return Collars[Index];
    default: return Cloths[Index];
    }
}

TArray<AIslandPilot::FRow> AIslandPilot::WardrobeRows()
{
    Look& L=Saga.look;
    const auto Colour=[](int& Value,EDye Of) { FRow R; R.Value=&Value; R.Count=DyeCount(Of); R.bColour=true; R.Dye=Of; return R; };
    const auto Thing=[](int& Value,int Count,int Sort) { FRow R; R.Value=&Value; R.Count=Count; R.Sort=Sort; return R; };
    switch(Wardrobe.Tab) {
    case 0: {
        TArray<FRow> All={Thing(L.head,9,-1),Colour(L.skin,EDye::Skin),Colour(L.hair,EDye::Hair)};
        if(bank::On() || L.grown || SamenGathered()) { FRow R; R.Value=&L.grown; R.Count=2; R.bColour=true; R.Sort=-3; All.Add(R); }     // boy or father
        return All;
    }
    case 1:
        // Behind his nine sets of clothes hang the three suits, each with its own colours (IslandHeldKast.cpp).
        Wardrobe.Kast=Wardrobe.Pak>0?8+Wardrobe.Pak:L.outfit;
        if(Wardrobe.Pak>0) { FRow R; R.Value=&HeldKeus.Kleur[Wardrobe.Pak-1]; R.Count=HeldKleuren; R.bColour=true; R.Sort=-4; return {Thing(Wardrobe.Kast,12,Prize::Outfit),R}; }
        return {Thing(Wardrobe.Kast,12,Prize::Outfit),Colour(L.top,EDye::Top),Colour(L.lower,EDye::Lower),Colour(L.shoes,EDye::Shoes)};
    case 2: return {Thing(L.hat,11,Prize::Hat),Colour(L.hatTint,EDye::Hat)};
    case 4: return {Thing(Game.pet.breed,Pet::Breeds,-2),Colour(Game.pet.collar,EDye::Collar)};     // his dog
    default: return {};
    }
}

FString AIslandPilot::LetterAt(int Index)
{
    if(Index<26) return FString::Chr(TCHAR('A'+Index));
    return Index==26?TEXT(" "):Index==27?TEXT("-"):Index==28?TEXT("<"):TEXT("OK");
}

void AIslandPilot::PressLetter(int Index)
{
    FString& N=Wardrobe.Name;
    if(Index<28) {
        if(N.Len()<12) N+=LetterAt(Index); else Wardrobe.Denied=0.;
        if(N==TEXT(" ") || N==TEXT("-")) N.Reset();
    } else if(Index==28) N.LeftChopInline(1);
    ButtonAge=0.;
    Sounds.Play(Index==28?ESound::pop:ESound::ding,.3,0.,Index==28?.8:1.1+.02*Index);
}

void AIslandPilot::OpenWardrobe(bool bFirst)
{
    if(!Stage) return;
    LiftVeil();
    auto& W=Wardrobe;
    bDress=true; bHelp=bBrowse=bMap=false;
    W.Tab=W.Row=0; W.Key=0; W.Pak=int(Game.heldpak.pak); W.bFirst=bFirst; W.bStick=true; W.Turn=0.; W.Time=0.; W.Swap=9.; W.Cheer=9.;
    W.Was=Saga.look;
    W.Name=FString(UTF8_TO_TCHAR(Saga.look.name.c_str())).ToUpper();
    ButtonAge=0.;
    Stage->SetVisibility(true,true);
    MirrorRoom(true);
    for(int i=1;i<Stock.Num();i++) if(Stock[i].Root && Stock[i].Root->IsVisible()) Stock[i].Root->SetVisibility(false,true);
    GarageShown=-1;
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    Voice.Say(bFirst?TEXT("kleding_eerste"):TEXT("kleding"),60.,2.);
    PoseWardrobe(0.);
}

void AIslandPilot::CloseWardrobe()
{
    auto& W=Wardrobe;
    bDress=false; ButtonAge=0.;
    // What he has not earned yet stays in the wardrobe.
    Look& L=Saga.look;
    if(!Saga.Owns(Prize::Outfit,L.outfit)) L.outfit=Saga.Owns(Prize::Outfit,W.Was.outfit)?W.Was.outfit:0;
    if(!Saga.Owns(Prize::Hat,L.hat)) L.hat=Saga.Owns(Prize::Hat,W.Was.hat)?W.Was.hat:0;
    L.name=TCHAR_TO_UTF8(*W.Name.TrimStartAndEnd());
    for(auto* Lamp:Heavens.Show) if(Lamp) Lamp->SetVisibility(false);
    Stage->SetVisibility(false,true);
    MirrorRoom(false);
    Sounds.Play(ESound::chime_win,.6);
    if(W.bFirst) {
        W.bFirst=false;
        Saga.Start(0,Game);
        Lore.CardAge=0.;
    }
    if(W.Pak!=int(Game.heldpak.pak)) HeldTrek(W.Pak);      // then it comes on outside, before his eyes
    ViewYaw=Game.Player().yaw; ViewPitch=-.146;
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    UpdateWorld(0.);
    Lore.Saved.Reset();
}

void AIslandPilot::BrowseWardrobe(double Dt,APlayerController* PC,FVector2D Step,bool bGo,bool bBack,int TabStep,double Spin,bool bClick)
{
    auto& W=Wardrobe;
    W.Turn+=Spin;
    for(double* Age:{&W.Swap,&W.Cheer,&W.Denied}) *Age+=Dt;
    const auto Turned=[&] { W.Swap=0.; ButtonAge=0.; Sounds.Play(Sounds.Or(ESound::kleren,ESound::pop),.4,0.,Sounds.Has(ESound::kleren)?1.:1.1); };
    const int Last=Game.pet.on?Tabs:Tabs-1;             // the dog comes with the house
    const auto Tab=[&](int To) { W.Tab=(To+Last)%Last; W.Row=0; W.Key=bPad && W.Tab==3?LetterCount-1:0; ButtonAge=0.; Sounds.Play(ESound::whoosh,.2,0.,1.5); if(W.Tab==3) Voice.Say(TEXT("naam"),40.,3.); if(W.Tab==4) { Voice.Say(TEXT("hond_kiezen"),40.,3.); Sounds.Play(ESound::dog_bark,.25,0.,1.1); } };
    if(bClick && Target.Act==EAct::Tab) Tab(Target.Value);
    if(TabStep) Tab(W.Tab+TabStep);
    auto Rows=WardrobeRows();
    const bool Naming=W.Tab==3;
    if(Naming) {
        // On the keyboard he just types. With the pad, or the mouse, he picks the letters on the screen.
        bool Typed=false;
        if(PC && !bTest) {
            static const FKey Keys[]={EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,EKeys::J,EKeys::K,EKeys::L,EKeys::M,
                EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z,EKeys::SpaceBar,EKeys::Hyphen,EKeys::BackSpace};
            for(int i=0;i<int(UE_ARRAY_COUNT(Keys));i++) if(PC->WasInputKeyJustPressed(Keys[i])) { PressLetter(i); Typed=true; }
        }
        if(!Typed && !Step.IsNearlyZero()) {
            const int Lines=(LetterCount+PerLine-1)/PerLine;
            int X=W.Key%PerLine, Y=W.Key/PerLine;
            X=(X+int(Step.X)+PerLine)%PerLine; Y=(Y+int(Step.Y)+Lines)%Lines;
            W.Key=FMath::Min(LetterCount-1,Y*PerLine+X);
            ButtonAge=0.;
        }
        if(bClick && Target.Act==EAct::Letter) { W.Key=Target.Value; if(W.Key<29) PressLetter(W.Key); else bGo=true; }
        else if(bGo && bPad && W.Key<29) { PressLetter(W.Key); bGo=false; }
    } else if(Rows.Num()) {
        if(Step.Y!=0.) { W.Row=(W.Row+int(Step.Y)+Rows.Num())%Rows.Num(); ButtonAge=0.; }
        const FRow& R=Rows[FMath::Clamp(W.Row,0,Rows.Num()-1)];
        if(Step.X!=0.) { *R.Value=(*R.Value+int(Step.X)+R.Count)%R.Count; Turned(); }
        if(bClick && Target.Act==EAct::Wear) { W.Row=0; *Rows[0].Value=Target.Value; Turned(); }
        if(bClick && Target.Act==EAct::Tone && Rows.IsValidIndex(Target.Value/100)) { W.Row=Target.Value/100; *Rows[W.Row].Value=Target.Value%100; Turned(); }
        if(W.Tab==1) { if(W.Kast<9) { Saga.look.outfit=W.Kast; W.Pak=0; } else W.Pak=W.Kast-8; }
        if(W.Swap==0. && R.Sort>=0) {
            const bool Mine=HeldOwns(R.Sort,*R.Value);
            if(Mine && FMath::FRand()<.4f) W.Cheer=0.;
            if(!Mine) { W.Denied=0.; Voice.Say(TEXT("kleding_slot"),25.,2.); }
        }
    }
    if(bClick && Target.Act==EAct::Ready) bGo=true;
    if(bGo && W.Tab<Last-1 && W.bFirst) { Tab(W.Tab+1); bGo=false; }     // the first time he sees everything
    if(bGo || (bBack && !W.bFirst)) { CloseWardrobe(); return; }
    if(bBack && W.bFirst && W.Tab>0) Tab(W.Tab-1);
    PoseWardrobe(Dt);
}


// He stands on the round stage, in good light, and looks at himself from all sides.
void AIslandPilot::PoseWardrobe(double Dt)
{
    auto& W=Wardrobe;
    W.Time+=Dt;
    const FVector Base=Stage->GetRelativeLocation()+FVector(0.,0.,MirrorFloor);
    const double Hop=12.*FMath::Max(0.,FMath::Sin(PI*FMath::Clamp(W.Swap/.22,0.,1.)));
    W.Stand=FTransform(FRotator(0.,180.+16.*FMath::Sin(W.Time*.5)+FMath::RadiansToDegrees(W.Turn),0.),Base+FVector(0.,0.,Hop));
    const bool Close=(W.Tab==0 && W.Row<3) || W.Tab==2;     // boy or father: then he is seen whole
    static double Low=0.; Low+=((W.Tab==4?1.:0.)-Low)*(Dt<=0.?1.:1.-FMath::Exp(-Dt*5.));      // down to his dog
    // Smoothly closer for the face and the hat, further back for the clothes. He stands right of the middle.
    static double Near=0.; Near+=((Close?1.:0.)-Near)*(Dt<=0.?1.:1.-FMath::Exp(-Dt*5.));
    const FVector Aim=FMath::Lerp(Base+FVector(0.,FMath::Lerp(-62.,-38.,Near)*HeroTall,FMath::Lerp(76.,118.,Near)*HeroTall),Base+FVector(-55.,10.,52.),Low);
    const FVector Eye=FMath::Lerp(Base+FVector(-FMath::Lerp(378.*HeroTall,205.*HeroTall,Near),FMath::Lerp(-62.,-38.,Near)*HeroTall,FMath::Lerp(104.,132.*HeroTall,Near)),Base+FVector(-290.,10.,88.),Low);
    Camera->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
    Camera->SetFieldOfView(46.f);
    Camera->PostProcessSettings.MotionBlurAmount=0.f;
    static const FVector From[]={{-.75,-.85,.95},{-.9,.95,.4},{.85,.55,.9}};
    static const double Power[]={7.,3.4,8.};
    const double Level=(1.-.85*Game.weather.Daylight())*FMath::Pow(2.,-double(Camera->PostProcessSettings.AutoExposureBias));
    for(int k=0;k<3;k++) if(auto* Lamp=Heavens.Show[k]) {
        const FVector At=Base+From[k]*520.+FVector(0.,0.,60.), Mid=Base+FVector(0.,0.,80.);
        Lamp->SetWorldLocationAndRotation(At,(Mid-At).Rotation());
        Lamp->SetIntensity(float(Power[k]*Level*FMath::Square(FVector::Dist(At,Mid)*.01)));
        Lamp->SetVisibility(true);
    }
    AnimateHero(Dt,true);
    AnimatePet(Dt);
}

// ---------------------------------------------------------------- how it looks
// A portrait of one of the dogs.
void FSketch::Dog(int Breed,double X,double Y,double D) const
{
    auto& Faces=Pawn->PetFaces;
    if(!Faces.Num()) for(const char* Id:paws::BreedId) {
        const FString Name=FString(TEXT("T_face_"))+ANSI_TO_TCHAR(Id);
        Faces.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Generated/Pet/Textures/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn|LOAD_Quiet));
    }
    if(Faces.IsValidIndex(Breed) && Faces[Breed]) Hud->DrawTexture(Faces[Breed],(X-D*.5)*S,(Y-D*.5)*S,D*S,D*S,0.f,0.f,1.f,1.f,FLinearColor::White,BLEND_Translucent);
}
void FSketch::Closet()
{
    auto& C=Pawn->Wardrobe;
    const Look& L=Pawn->Saga.look;
    const double Left=330., Wide=572.;
    const double Open=glass::Slide(glass::Id(500),1.,9.,0.), Off=-(1.-Open)*660.;
    const double Mid=Left+Off;
    // Everything he can choose from stands on one tall plate; beside it he sees himself.
    Card(Mid,H*.5+34.,Wide+56.,H-92.,Ink(0x14306e,.90f),44.);
    Mark(Dash::Play::Shirt,72.+Off,56.,116.,108.,-8.+Beat*3.);
    Shout(C.bFirst?TEXT("WIE BEN JIJ?"):TEXT("KLEEDKAMER"),138.+Off,48.,36.,Lemon,340.,-1);
    if(!C.bFirst) Action(Pad?TEXT("B"):TEXT("Esc"),TEXT("Klaar"),W-112.,54.,170.,White,EAct::Ready);
    // The drawers.
    const TCHAR* Names[]={TEXT("Gezicht"),TEXT("Kleren"),TEXT("Hoed"),TEXT("Naam"),TEXT("Hond")};
    const Dash::Part Signs[]={Dash::Play::Head[FMath::Clamp(L.head,0,8)],Dash::Play::Outfit[FMath::Clamp(L.outfit,0,8)],Dash::Play::Hat[L.hat>0?FMath::Clamp(L.hat,0,9):1],Dash::Play::Speech,Dash::Play::Speech};
    const int Drawers=Pawn->Game.pet.on?Tabs:Tabs-1; const double Apart=Drawers>4?108.:128.;
    for(int i=0;i<Drawers;i++) {
        const bool On=C.Tab==i; const double X=Mid-(Drawers-1)*.5*Apart+i*Apart, Y=152.;
        const bool Over=Spot(EAct::Tab,i,X,Y,Apart-6.,108.);
        const double Up=glass::Spring(glass::Id(501,i),On?1.:0.,260.,16.), D=(74.+16.*Up)*Lift(EAct::Tab,i,Over,.07);
        Coin(X,Y-4.*Up,D+8.,White); Coin(X,Y-4.*Up,D,On?Lemon:Over?Ink(0x5aa0ff):Ink(0x2f6fe0));
        if(i==4) Dog(Pawn->Game.pet.breed,X,Y-1.-4.*Up,D*.90); else Mark(Signs[i],X,Y-1.-4.*Up,D*.86,D*.84,On?Beat*3.:0.);
        if(On) { Card(X,Y+50.,Length(Names[i],15.)+28.,27.,White,13.); Label(Names[i],X,Y+49.5,15.,Navy); }
    }
    if(Pad || C.Tab!=3) { Key(Pad?TEXT("LB"):TEXT("Q"),Mid-Wide*.5+4.,152.,30.); Key(Pad?TEXT("RB"):TEXT("E"),Mid+Wide*.5-4.,152.,30.); }
    if(C.Tab==3) {
        // His name on a big sign, and the letters underneath.
        const double Down=FMath::Max(0.,H-720.)*.32;          // in the middle of the plate, however high it is
        Card(Mid,298.+Down,Wide-20.,94.,White,30.);
        const bool Blink=FMath::Frac(Now*1.4)<.5, Empty=C.Name.IsEmpty() && !Blink;
        Label(Empty?FString(TEXT("Hoe heet jij?")):C.Name+(Blink?TEXT("_"):TEXT(" ")),Mid,297.+Down,Empty?30.:58.,Empty?Ink(0x8ea2c8):Navy,true,Wide-80.);
        for(int i=0;i<AIslandPilot::LetterCount;i++) {
            const double X=Mid-Wide*.5+38.+(i%PerLine)*(Wide-76.)/(PerLine-1), Y=392.+Down+(i/PerLine)*63.;
            const bool Focus=Pad && C.Key==i, Over=Spot(EAct::Letter,i,X,Y,54.,60.);
            const double D=51.*Lift(EAct::Letter,i,Focus || Over,.12);
            const bool Ready=i==29;
            // They are keys of a keyboard: the same as the caps that stand beside every button.
            Nine(Dash::Body,X,Y+3.,D+6.,D+7.,17.,64.,Navy); Nine(Dash::Cap,X,Y+2.,D,D+3.,14.,46.,Ready?Grass:Focus || Over?Lemon:White);
            if(i==26) Plate(X,Y+7.,28.,5.,Navy,2.5); else if(i==28) Stamp(Dash::Next,X,Y-1.,34.,34.,Coral,180.); else if(Ready) Stamp(Dash::Tick,X,Y-1.,36.,36.,Navy);
            else Label(AIslandPilot::LetterAt(i),X,Y-2.,30.,Navy,true);
        }
    } else {
        const auto Rows=Pawn->WardrobeRows();
        const bool Full=Rows.Num()>3;         // with three rows of colours everything stands a little closer
        double Y=Full?234.:242.;
        // In half a screen the plate is high and not wide: fewer beside each other, and larger.
        const bool bTall=H>900.; int Colours=0; for(const auto& R:Rows) Colours+=R.bColour; const double Line=bTall?76.:Full?60.:68., Left1=H-96.-Y-Colours*Line-26.;
        for(int r=0;r<Rows.Num();r++) {
            const auto& R=Rows[r];
            const bool Here=C.Row==r;
            if(!R.bColour) {
                // Five across, with a lock on what still has to be earned.
                const bool Dogs=R.Sort==-2; const int Wide5=bTall?Dogs?2:R.Count>9?4:3:Dogs?3:R.Count>9?6:5;
                const int Lines=(R.Count+Wide5-1)/Wide5; const double Cell=bTall?FMath::Min(Dogs?232.:R.Count>9?136.:176.,Left1/FMath::Max(1,Lines)):Dogs?160.:R.Count>9?91.:Full?95.:106., High=Lines*Cell;
                for(int i=0;i<R.Count;i++) {
                    const double X=Mid+(i%Wide5-(Wide5-1)*.5)*Cell*1.03, Cy=Y+(i/Wide5+.5)*Cell;
                    const bool On=*R.Value==i, Mine=Pawn->HeldOwns(R.Sort,i), Over=Spot(EAct::Wear,i,X,Cy,Cell,Cell);
                    const double D=Cell*.87*Lift(EAct::Wear,i,Over || On,.07)+(On && C.Swap<.3?10.*FMath::Sin(PI*C.Swap/.3):0.);
                    Soft(X,Cy,D,D,20.); Plate(X,Cy,D+6.,D+6.,On?White:Over?Lemon:Ink(0xc8dbff),22.);
                    Plate(X,Cy,D,D,On?Lemon:Mine?Ink(0x4d86ee):Ink(0x53617f),19.); Shine(X,Cy,D,D,19.);
                    if(On && Here && Pad) Nine(Dash::Edge,X,Cy,D+12.,D+12.,24.,64.,White);
                    if(Dogs) { Dog(i,X,Cy,D*.92); continue; }
                    if(R.Count>9 && i>8) { HeldPlaat(i-8,X,Cy,D*.98); continue; }
                    const Dash::Part Pic=R.Sort<0?Dash::Play::Head[i]:R.Sort==Prize::Outfit?Dash::Play::Outfit[i]:i<int(UE_ARRAY_COUNT(Dash::Play::Hat))?Dash::Play::Hat[i]:Dash::Play::Gift;
                    if(R.Sort==Prize::Hat && i==0) Stamp(Dash::Cross,X,Cy,D*.62,D*.62,On?Navy:White);
                    else Mark(Pic,X,Cy-1.,D*.92,D*.92,0.,Mine?White:FLinearColor(.28f,.32f,.42f,1.f),true);
                    if(!Mine) Mark(Dash::Play::Lock,X+D*.28,Cy+D*.24,bTall?66.:46.,bTall?66.:46.,C.Denied<.4 && On?FMath::Sin(C.Denied*40.)*14.:0.);
                }
                Y+=High+(Full?22.:26.);
            } else {
                // Colours: pots for what is painted, and round ones for skin and hair.
                const double Gap=FMath::Min(bTall?62.:54.,(Wide-92.)/R.Count);
                Card(Mid,Y+6.,Wide-14.,bTall?62.:Full?52.:56.,Here && Pad?Ink(0x3a63bd):Ink(0x0c1f50,.9f),26.);
                // What the colours are for: his hand, his hair, his trousers ...
                using EWhat=AIslandPilot::EDye;
                const Dash::Part What=R.Dye==EWhat::Skin?Dash::Play::Skin:R.Dye==EWhat::Hair?Dash::Play::Hair:R.Dye==EWhat::Lower?Dash::Play::Trousers:R.Dye==EWhat::Shoes?Dash::Play::Shoes:R.Dye==EWhat::Hat?Dash::Play::Cap:R.Dye==EWhat::Collar?Dash::Play::Collar:Dash::Play::Shirt;
                if(R.Sort==-3) {
                    // As small as he is, or as big as his father.
                    for(int i=0;i<2;i++) {
                        const double X=Mid+(i?64.:-64.), Big=i?1.28:1.; const bool On=*R.Value==i, Over=Spot(EAct::Tone,r*100+i,X,Y+6.,118.,54.);
                        const double K=Lift(EAct::Tone,r*100+i,Over || On,On?.16:.08);
                        Plate(X,Y+6.,112.*K,46.*K,On?Lemon:Over?Ink(0x5aa0ff):Ink(0x2f6fe0),23.);
                        Mark(Dash::Play::Outfit[FMath::Clamp(L.outfit,0,8)],X,Y+9.-9.*Big,46.*Big,50.*Big,On?3.*Beat:0.);
                    }
                    Y+=Full?60.:68.; continue;
                }
                Mark(What,Mid-Wide*.5+34.,Y+4.,60.,58.,Here && Pad?4.*Beat:0.);
                for(int i=0;i<R.Count;i++) {
                    const double X=Mid+29.+(i-(R.Count-1)*.5)*Gap;
                    const bool On=*R.Value==i, Over=Spot(EAct::Tone,r*100+i,X,Y+6.,Gap,54.);
                    const double D=(bTall?37.:33.)*Lift(EAct::Tone,r*100+i,Over || On,On?.32:.16);
                    Coin(X,Y+6.,D+7.,On?Lemon:White); Coin(X,Y+6.,D,R.Sort==-4?AIslandPilot::HeldVerf(Pawn->Wardrobe.Pak,i,0):Ink(AIslandPilot::Dye(R.Dye,i))); if(R.Sort==-4) { Disc(X,Y+6.,D*.56,AIslandPilot::HeldVerf(Pawn->Wardrobe.Pak,i,1)); Disc(X,Y+6.,D*.24,AIslandPilot::HeldVerf(Pawn->Wardrobe.Pak,i,2)); }
                }
                Y+=Line;
            }
        }
        // What a locked thing asks of him.
        const auto& First=Rows[0];
        if(!Pawn->HeldOwns(First.Sort,*First.Value)) for(const Prize& P:Prizes()) if(P.sort==First.Sort && P.index==*First.Value) {
            const double X=W-250., Y2=H-150.;
            Card(X,Y2,410.,100.,Glass,36.);
            if(P.quest>=0) Face(Quests()[P.quest].giver,X-160.,Y2,92.,Ink(0xffc27a)); else { Mark(Dash::Play::Shield,X-160.,Y2-2.,104.,108.,Beat*4.); Label(FString::FromInt(P.level),X-162.,Y2-6.,40.,White,true); }
            Mark(Dash::Play::Lock,X-116.,Y2+30.,50.,50.,Beat*5.);
            Label(FString(UTF8_TO_TCHAR(P.name)).ToUpper(),X+46.,Y2-18.,25.,Lemon,true,280.);
            const FString How=P.quest>=0?TEXT("Help ")+FString(UTF8_TO_TCHAR(FriendOf(Quests()[P.quest].giver).name)):FString::Printf(TEXT("Word level %d"),P.level);
            Label(How,X+46.,Y2+17.,19.,White,false,280.);
        }
    }
    const bool Last=C.Tab==Drawers-1 || !C.bFirst;
    {
        const double X=Mid, Y=H-46.;
        const bool Over=Spot(EAct::Ready,0,X,Y,250.,70.);
        const double K=Lift(EAct::Ready,0,Over,.05)*(1.+.012*Beat);
        const TCHAR* Button=!Pad?TEXT("Enter"):C.Tab==3 && C.Key<AIslandPilot::LetterCount-1?TEXT("Menu"):TEXT("A"); const double Cap=KeyWide(Button,32.);
        Soft(X,Y,240.*K,64.*K,32.); Plate(X,Y,240.*K+8.,64.*K+8.,White,36.); Plate(X,Y,240.*K,64.*K,Over?Ink(0x5cf08c):Grass,32.); Shine(X,Y,240.*K,64.*K,32.);
        Key(Button,X-106.+Cap*.5,Y-1.,32.); Label(Last?TEXT("Klaar!"):TEXT("Verder"),X-106.+Cap+(216.-Cap)*.5,Y-1.,26.,Navy,true,116.);
    }
    if(!C.Name.IsEmpty() && C.Tab!=3) { const double Plaque=FMath::Max(170.,Length(C.Name,30.,true)+64.); Card(W*.5+190.,56.,Plaque,56.,White,28.); Label(C.Name,W*.5+190.,55.,30.,Navy,true); }
    Finger();
}
