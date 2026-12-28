// Playing together: what the friends do with each other. The line brings what they say (IslandSamen.h), the rules of his own island
// know who stands where (Game.company), and this puts the two together: the same evening and the same rain, a horn that is heard,
// fireworks that everybody sees, riding along, a hand to clap, and one press that brings him to his friend.
#include "IslandSamenGame.h"
#include "IslandSamenBrug.h"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "IslandSamenHelft.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

using namespace island;

namespace samenplay
{
using samen::Say; using samen::Mode;
samen::Event Word(Say What,int To=samen::Everybody,int K=0,int M=0) { samen::Event E; E.say=What; E.to=uint8(To); E.k=uint8(K); E.m=uint8(M); return E; }
double Turned(double Hours) { return std::remainder(Hours,24.); }
// The four sounds that were made for this (IslandSounds.h: samen_erbij, samen_weg, samen_highfive, samen_roep), or the nearest there was before.
#define SAMEN_VOICE(Name) template<class E,class T> E Name(T& Set,E Else) { if constexpr(requires { Set.Or(E::samen_##Name,Else); }) return Set.Or(E::samen_##Name,Else); else { (void)Set; return Else; } }
SAMEN_VOICE(erbij) SAMEN_VOICE(weg) SAMEN_VOICE(highfive) SAMEN_VOICE(roep)
#undef SAMEN_VOICE
}
using namespace samenplay;

// One press: in, or the screen with everybody's faces.
void AIslandPilot::SamenPress()
{
    if(!Samen) return;
    FSamen& S=*Samen;
    ButtonAge=0.;
    if(S.Invite.Who>=0) { SamenYes(); return; }
    if(S.Link.In() && Contest.Podium()>=0.) { if(SamenAgain()) SamenRace(int(Contest.arena)); return; }
    if(S.Link.In() && !InMenu() && Game.twosome.Busy()) { Game.twosome.Let(Game); return; }
    // Beside a friend: the row of what they can do together. Once more: everybody's faces.
    if(S.Link.In() && !InMenu() && !S.Hand.bRow && Game.twosome.Near(Game)>=0) { S.Hand.bRow=true; S.Hand.Age=0.; S.Hand.With=Game.twosome.Near(Game); Sounds.Click(ESound::pop,.35,1.25); return; }
    S.Hand.bRow=false;
    if(S.Link.In()) { bSamen=!bSamen; bHelp=false; S.Pick=-1; return; }
    if(S.Link.Wants()) return;                       // already on his way
    // Nobody plays anywhere in the house: then with two on the sofa, if this PC can do that.
    if(FString Program; !S.Link.found.here && !bank::On() && bank::Starter(Program)) { bSamen=!bSamen; bHelp=false; S.Pick=-1; return; }
    if(S.Link.found.here && !S.Link.found.fits) { SamenNote(-1,FSamen::Trouble,6.); Sounds.Play(ESound::pop,.3,0.,.7); return; }
    const Weather& His=bTitle?Intro.Outside:Game.weather;      // behind the title it is always a fine morning
    S.Link.Join({His.warp>=0.?His.warp:His.hour,uint8(His.now),His.winter,0});
    S.Asked=S.Clock;
    Sounds.Play(ESound::magic_sparkle,.4);
}

void AIslandPilot::SamenOff()
{
    if(!Samen) return;
    if(Game.company.Busy()) Game.company.Out(Game);
    Samen->Link.Leave(); bSamen=false;
}

// The invitation: one press and he is there.
void AIslandPilot::SamenYes()
{
    FSamen& S=*Samen; const int Who=S.Invite.Who; S.Invite.Who=-1;
    if(Who<0) return;
    if(S.Invite.What==FSamen::Mission) { bSamen=bHelp=bMap=false; S.Duet.Join(Saga,Game); Sounds.Play(ESound::chime_win,.5); return; }
    if(S.Invite.What<0) { SamenGives(Who); return; }
    if(S.Invite.What>=2) { S.Link.Tell(Word(Say::Yes,samen::Everybody,S.Link.round.id,1)); bSamen=bHelp=bMap=false; Sounds.Play(ESound::chime_win,.4); return; }
    if(S.Invite.What==1) { S.Link.Tell(Word(Say::In,samen::Everybody,S.Link.meet.id)); bSamen=bHelp=bMap=false; Sounds.Play(ESound::chime_win,.4); return; }
    S.Link.Tell(Word(Say::Answer,Who,1));
    bSamen=bHelp=false;
    SamenGo(Who);
}

// The screen with everybody: left and right choose, and then one press.
void AIslandPilot::BrowseSamen(int Step,bool bYes,bool bBack,bool bClick)
{
    FSamen& S=*Samen;
    // On the sofa the press opens the book when it is open or chosen, else it begins.
    FString Program; const bool bSofa=!S.Book.bOpen && !S.Link.In() && !bank::On() && bank::Starter(Program);
    if(bSofa && !Erbij) ErbijRoep();
    if(bSofa && Erbij) {
        // Who comes and sits beside him? One step along the faces, and one press (IslandSpelersErbij.cpp).
        const bool bFace=bClick && Target.Act==EAct::ErbijKies; if(bFace) Erbij->At=Target.Value;
        if(Step || bYes || bFace || (bClick && Target.Act==EAct::Sofa)) { ButtonAge=0.; ErbijKies(Step,bYes || bFace || (bClick && Target.Act==EAct::Sofa),false); return; }
    }
    if(S.Book.bOpen) {
        if(bClick && Target.Act==EAct::SamenPlak) { SamenPlak(Target.Value); return; }
        // Left and right turn a leaf, as far as there are any.
        const int To=S.Book.Leaf+(Step?Step:bClick && Target.Act==EAct::SamenBook?Target.Value:0);
        if(To!=S.Book.Leaf) { ButtonAge=0.; if(To>=0 && To<Gedaan::Leaves) { S.Book.Way=To>S.Book.Leaf?1:-1; S.Book.Leaf=To; S.Book.Turned=S.Clock; Sounds.Click(ESound::whoosh,.3,1.5); } else Sounds.Click(ESound::pop,.2,.8); return; }
        if(bBack || bYes) { ButtonAge=0.; S.Book.bOpen=false; SamenDeeds.fresh=false; Sounds.Click(ESound::pop,.3); }
        return;
    }
    if(bClick && Target.Act==EAct::SamenBook) { ButtonAge=0.; S.Book.bOpen=true; if(SamenDeeds.fresh && SamenDeeds.newest>=0) S.Book.Leaf=SamenDeeds.newest/(2*Gedaan::Page); Sounds.Click(ESound::whoosh,.35,1.3); return; }
    if(bSofa) { if(bBack) { ButtonAge=0.; bSamen=false; } return; }
    if(bClick && Target.Act==EAct::Swap) { bank::Swap(); return; }
    TArray<int> Who; for(int i=0;i<samen::Most;i++) if(S.Buddies[i].bHere) Who.Add(i);
    if(!Who.Contains(S.Pick)) S.Pick=Who.Num()?Who[0]:-1;
    if(Step && Who.Num()) { S.Pick=Who[(Who.IndexOfByKey(S.Pick)+Step+Who.Num())%Who.Num()]; ButtonAge=0.; }
    if(bClick && Target.Act==EAct::SamenGo) { SamenGo(Target.Value); return; }
    if(bClick && Target.Act==EAct::SamenCall) { SamenCall(Target.Value); bSamen=false; return; }
    if(bClick && Target.Act==EAct::SamenOff) { SamenOff(); return; }
    if(bClick && Target.Act==EAct::SamenRace) { SamenRace(Target.Value); return; }
    if(bClick && Target.Act==EAct::SamenFun) { SamenFun(Target.Value); return; }
    if(bYes && S.Pick>=0) { ButtonAge=0.; SamenGo(S.Pick); return; }
    if(bBack || !S.Link.In()) { ButtonAge=0.; bSamen=false; }
}

// The engine of the friend who is heard best.
void AIslandPilot::SamenLoud()
{
    if(!Samen || Samen->Loud<.01 || InMenu()) return;
    using S=ESound;
    // Never the very sound his own ride makes: then there would be one engine instead of two.
    const Kind Own=Game.active==Foot?Kind::Walk:Game.KindOf(Game.active), Theirs=Samen->Voice;
    const S Which=Theirs==Kind::Boat?S::boat_motor:Theirs==Kind::Plane?S::plane_prop:Theirs==Kind::Heli?S::heli_rotor:Own==Kind::Car && Game.Ride().drive.top<68.?S::engine_super:S::engine_sport;
    if(Own==Theirs && Own!=Kind::Car) return;
    Sounds.Hold(Which,Samen->Loud,Samen->Tone);
}

// To his friend: beside him, or in with him when he is under way.
void AIslandPilot::SamenGo(int Who)
{
    if(!Samen || Who<0 || Who>=samen::Most) return;
    FSamen& S=*Samen; const auto& B=S.Buddies[Who];
    if(!B.bHere || !B.bKnown || !S.Link.In()) return;
    if(bMap) { bMap=false; Lore.bPin=false; }
    bSamen=false;
    if(Contest.Active()) Contest.Quit(Game);
    if(Game.company.Busy()) Game.company.Out(Game);
    const auto& M=B.Raw;
    const int Host=M.mode==Mode::Guest?int(M.host):Who;
    const auto& H=S.Buddies[Host].Raw; const bool bDeck=S.Buddies[Host].bDeck;
    const bool bRides=H.mode==Mode::Ride && S.Buddies[Host].bKnown;
    const double Fast=std::hypot(H.vx,H.vy);
    const FVector Nose=FQuat(H.q.x,H.q.y,H.q.z,H.q.w).GetForwardVector();
    const double Yaw=FMath::Atan2(Nose.Y,Nose.X), Wide=bRides?ModelAt(H.model).width*.5:.5;
    const bool bDeep=(H.flags&(samen::Flag::Aloft|samen::Flag::Swims|samen::Flag::Under))!=0;
    const bool bAlong=bRides && (Fast>6. || bDeep) && Company::Seats(H.model)>0;
    if(bAlong && Game.active!=Foot) Game.SetActiveForTest(Foot);       // his own ride waits where it is
    // On foot two steps beside him, and a ride needs more room than that.
    const double Off=Wide+(Game.active==Foot?1.7:3.+Game.Ride().width*.5), X=H.x-FMath::Sin(Yaw)*Off, Y=H.y+FMath::Cos(Yaw)*Off;
    if(!bAlong) {
        if(bDeck) { Pose At; At.x=H.x; At.y=H.y; At.z=H.z; At.yaw=Yaw; Game.JoinAboard(At); } else Game.Teleport(X,Y,Yaw);      // aboard the ship that sails, beside him
        // Teleport looks for the ground: a friend on a bridge, in the house or on a ship stands higher than that.
        // Two steps beside him, or else before or behind him, or nearer; best where no wall stands between them. In a narrow room there is
        // sometimes nowhere at all: then on the very spot, for that is better than one floor below.
        if(Game.active==Foot && !bDeck) {
            Pose& Me=Game.fleet[Foot]; bool bStands=false;
            for(int Try=0;Try<32 && !bStands;Try++) {
                static constexpr double Round[]={1.,-1.,2.,0.,1.5,-1.5,.5,-.5};      // quarter turns from where he looks
                const double Far=(Try/8)%2?FMath::Max(Wide+.5,1.):Off, A=Yaw+Round[Try%8]*HALF_PI, Xs=H.x+FMath::Cos(A)*Far, Ys=H.y+FMath::Sin(A)*Far, Z=Game.Floor(Xs,Ys,H.z+.8);
                if(FMath::Abs(Z-H.z)>1.5 || Game.Obstructed(Xs,Ys,Z,.4)) continue;
                if(Try<16 && Game.Obstructed(FMath::Lerp(H.x,Xs,.65),FMath::Lerp(H.y,Ys,.65),Z,.1)) continue;
                Me.x=Xs; Me.y=Ys; Me.z=Z; Me.yaw=Yaw; bStands=true;
            }
            if(!bStands && !bRides && !bDeep && FMath::Abs(Me.z-H.z)>1.5) { Me.x=H.x; Me.y=H.y; Me.z=H.z; Me.yaw=Yaw; }
        }
    } else {
        Pose& Me=Game.fleet[Foot]; Me=Pose(); Me.x=H.x; Me.y=H.y; Me.z=H.z+.5; Me.yaw=Yaw;
        Game.company.all[size_t(Host)].here=true;
        S.Link.Tell(Word(Say::Board,Host,Company::Seats(H.model)));
        S.Boards=S.Clock;
    }
    ViewYaw=Yaw; ViewPitch=-.17;
    Globe.Veil.Fall(.45,.95);
    Sounds.Play(ESound::magic_sparkle,.6); Sounds.Play(ESound::whoosh,.5,0.,.8);
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    UpdateWorld(0.);
}

void AIslandPilot::SamenCall(int Who)
{
    if(!Samen || !Samen->Link.In()) return;
    Samen->Link.Tell(Word(Say::Fetch,Who)); SamenNote(Who,FSamen::Asked1,4.);
    Sounds.Play(ESound::ding,.4,0.,1.2);
}

// A race: he asks, and whoever presses yes stands beside him on the grid. The server gives the places and the moment of the green light.
void AIslandPilot::SamenRace(int Arena1)
{
    if(!Samen || !Samen->Link.In() || Arena1<0 || Arena1>=int(Arena::Count)) return;
    bSamen=bHelp=bMap=false;
    const Arena Course1=Arena(Arena1);                // about two minutes each: a lap of the racetrack or of the bay is that long by itself
    Samen->Link.Tell(Word(Say::Race,samen::Everybody,Arena1,Course1==Arena::Oval?3:Course1==Arena::Sky?2:1));
    Sounds.Play(ESound::ding,.4,0.,1.2);
}

void AIslandPilot::SamenMeets()
{
    FSamen& S=*Samen; const auto& L=S.Link; const auto& M=L.meet;
    const double Left=(double(M.green)-L.Clock(S.Clock))*.001;
    const bool bMine=L.In() && M.id && (M.in>>L.slot&1); Game.kindness=0.;
    if(M.id!=S.Meeting) {
        S.Meeting=M.id; S.bGrid=S.bDone=false; S.Placed=0;
        if(M.id && L.In() && !bMine && S.Duet.On() && Saga.Now() && Saga.Now()->what==Do::Race) S.Link.Tell(Word(Say::In,samen::Everybody,M.id));      // it belongs to their mission
        else if(M.id && L.In() && !bMine && M.count>0 && Left>3.) { S.Invite={int(M.order[0]),0.,1}; Sounds.Play(ESound::chime_win,.4,0.,1.1); }
    }
    if(S.Invite.What==1 && S.Invite.Who>=0 && (!M.id || bMine || Left<3.)) S.Invite.Who=-1;
    if(!bMine) { if(S.bGrid) { S.bGrid=false; if(Contest.Shared()) Contest.Quit(Game); } return; }
    if((!S.bGrid && Left>0. && !InMenu() && LaunchCam<0.) || (S.bGrid && Contest.Shared() && Contest.Holding() && M.count>S.Placed)) {
        // Onto the grid. Who comes later gets a place behind the others; nobody moves for him.
        std::vector<Contest::Rival> Spots;
        for(int i=0;i<M.count;i++) {
            const int Who=M.order[size_t(i)];
            if(Who==L.slot) { Spots.push_back({-1,0,-1}); continue; }
            const auto& B=S.Buddies[Who];
            Spots.push_back({Who,B.bKnown && B.Now.mode==Mode::Ride?int(B.Now.model):Contest::RideFor(Arena(M.arena)),int(samen::Colours[Who])});
        }
        if(Game.company.Busy()) Game.company.Out(Game);
        if(Game.toybox.open) Game.toybox.Shut(Game);
        const bool bFirst=!S.bGrid;
        if(!Contest.Meet(Game,Arena(FMath::Min(int(M.arena),int(Arena::Count)-1)),M.laps,Spots,Left)) { S.Link.Tell(Word(Say::Out,samen::Everybody,M.id)); return; }
        S.bGrid=true; S.Placed=M.count;
        if(bFirst) { Globe.Veil.Fall(.45,.95); if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame(); }
        else Contest.events=0;
    }
    if(!S.bGrid) {
        if(Left<=0. && !S.bDone) { S.bDone=true; S.Link.Tell(Word(Say::Out,samen::Everybody,M.id)); }      // he was in a menu: they went without him
        return;
    }
    if(!Contest.Shared()) {                        // he stopped, or it is over
        S.bGrid=false; S.Link.Tell(Word(Say::Out,samen::Everybody,M.id)); return;
    }
    Contest.wait=Left; Game.kindness=Contest.Wind(Saga.look.grown!=0);
    for(int i=0;i<samen::Most;i++) if(i!=L.slot) {
        const auto& B=S.Buddies[i];
        if(!B.bHere || !(M.in>>i&1)) { Contest.Drop(i); continue; }
        if(!B.bKnown || B.Now.mode!=Mode::Ride) continue;
        const auto& N=B.Now; const FVector Nose=FQuat(N.q.x,N.q.y,N.q.z,N.q.w).GetForwardVector();
        Pose P; P.x=N.x; P.y=N.y; P.z=N.z; P.yaw=FMath::Atan2(Nose.Y,Nose.X); P.speed=N.vx*Nose.X+N.vy*Nose.Y;
        Contest.Follow(i,P,N.model);
    }
    if(Contest.stage==Contest::Finished && !S.bDone) {
        S.bDone=true; samen::Event E=Word(Say::Done,samen::Everybody,M.id); E.n=uint32(FMath::Max(0.,Contest.finishTime)*1000.); S.Link.Tell(E);
    }
}

void AIslandPilot::SamenNote(int Who,int Sort,double Life)
{
    auto& All=Samen->Notes;
    for(int i=All.Num()-1;i>=0;i--) if(All[i].Who==Who && All[i].Sort==Sort) All.RemoveAt(i);
    if(All.Num()>3) All.RemoveAt(0);
    All.Add({Who,Sort,0.,Life});
}

// The small button on the left of a pad. A PlayStation controller has its map on the touchpad: there it is always "Samen" (2). The other sort has no
// such pad: a tap is the map (1) and held for half a second it is "Samen". With the cross it points: look over there!
int AIslandPilot::SamenView(APlayerController* PC,double Dt)
{
    const bool bPress=PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Left), bSony=bank::Sony();
    FString Program;
    if(!Samen || Samen->bFilm || !(Samen->Link.In() || Samen->Link.Wants() || Samen->Link.found.here || bank::Starter(Program))) return bPress?(bSony?2:1):0;
    double& Held=Samen->Pressed;
    if(bPress) Held=0.;
    if(Held<0.) return 0;
    if(Samen->Link.In() && PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) { Held=-1.; if(!InMenu()) SamenPoint(); return 0; }
    if(!PC->IsInputKeyDown(EKeys::Gamepad_Special_Left)) { const bool bTap=Held<.45; Held=-1.; return bTap?(bSony?2:1):0; }
    Held+=Dt;
    if(Held<.45 && Samen->Invite.Who<0) return 0;
    Held=-1.; return 2;
}

// Changing places while it goes on. Held for a moment, the button that turns the picture inside out asks for the wheel, or gives it.
void AIslandPilot::SamenWheel(double Dt)
{
    FSamen& S=*Samen; auto& L=S.Link; auto& C=Game.company;
    S.Swaying=FMath::Max(0.,S.Swaying-Dt);
    const auto* PC=Cast<APlayerController>(GetController());
    const bool bDown=PC && !InMenu() && L.In() && (PC->IsInputKeyDown(EKeys::Q) || PC->IsInputKeyDown(EKeys::Gamepad_RightThumbstick));
    int With=C.Busy()?C.host:-1;                   // the one he sits with, or the first one that sits with him
    if(With<0 && Game.active!=Foot) for(int i=samen::Most-1;i>=0;i--) if(const auto& B=S.Buddies[i]; B.bHere && B.bKnown && B.Now.mode==Mode::Guest && int(B.Now.host)==L.slot) With=i;
    if(!bDown || With<0) { S.Turns=0.; return; }
    const double Was=S.Turns; S.Turns+=Dt;
    if(Was>=.8 || S.Turns<.8) return;
    if(C.Busy()) { L.Tell(Word(Say::Crew,With,1)); SamenNote(With,FSamen::Asked1,3.); Sounds.Play(ESound::ding,.4,0.,1.3); }
    else SamenGives(With);
}

void AIslandPilot::SamenGives(int Who)
{
    if(Game.active==Foot || !Samen->Link.In()) return;
    Samen->Link.Tell(Word(Say::Swap,Who)); Sounds.Play(ESound::ding,.4,0.,1.3);
}

// The server says it: he drives now, or he sits beside.
void AIslandPilot::SamenSwaps(const samen::Event& E)
{
    FSamen& S=*Samen; auto& C=Game.company; const int Old=E.from, New=E.k;
    if(Old>=samen::Most || New>=samen::Most) return;
    if(New==S.Link.slot) {
        const auto& M=S.Buddies[Old].Now; const FVector Nose=FQuat(M.q.x,M.q.y,M.q.z,M.q.w).GetForwardVector();
        // Where his friend's ride is now, and not where it is shown: that is a moment ago.
        const double Late=S.Link.friends[size_t(Old)].track.Delay()*.001;
        Pose At; At.x=M.x+M.vx*Late; At.y=M.y+M.vy*Late; At.z=M.z+M.vz*Late; At.yaw=FMath::Atan2(Nose.Y,Nose.X); At.pitch=FMath::Asin(FMath::Clamp(Nose.Z,-1.,1.)); At.speed=M.vx*Nose.X+M.vy*Nose.Y+M.vz*Nose.Z; At.vz=M.vz;
        const Model& T=ModelAt(FMath::Clamp(int(M.model),0,ModelCount()-1));
        const bool bAloft=(M.flags&samen::Flag::Aloft)!=0;
        if(T.kind==Kind::Car && !bAloft) { At.pitch=0.; At.z=Game.Floor(At.x,At.y,At.z+.6); }
        C.Take(Game,M.model,M.paint,At,bAloft); Game.siren=(M.flags&samen::Flag::Siren)!=0;
        SamenNote(Old,FSamen::Wheel,3.); Lore.Cheered++;
    } else if(Old==S.Link.slot) { C.Give(Game,New,E.m); SamenNote(New,FSamen::Wheel,3.); }
    else { if(C.host==Old) C.host=New; return; }
    S.Swaying=.5; Sounds.Play(ESound::magic_sparkle,.5,0.,1.1); Globe.Veil.Fall(.12,.32);
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    UpdateWorld(0.);
}

// Two halves of one screen: his father comes and stands beside him, and whoever gets the keyboard is told so.
void AIslandPilot::SamenBank(double Dt)
{
    // The test of a controller (Tools/samen/invoer.ps1) reads here what came of it.
    if(bank::Piped()) {
        static FString Was; static double Next=0.; const FString Is=bTitle?TEXT("titel"):bMap?TEXT("kaart"):bGarage?TEXT("garage"):bDress?TEXT("kleren"):bSamen?TEXT("samen"):bHelp?TEXT("pauze"):bWie?TEXT("wie"):bPapa?TEXT("papa"):Wiel.Ring.open?TEXT("wiel"):Wiel.bSky?TEXT("weer"):bWaking || bFilm?TEXT("nog niet"):TEXT("spel");
        Next-=Dt; if(Is!=Was || Next<=0.) { Was=Is; Next=.25; UE_LOG(LogTemp,Display,TEXT("SONY_IS %s %.2f %.2f %.3f ride %d sort %d pad %d helper %d"),*Is,Game.Player().x,Game.Player().y,ViewYaw,int(Game.active),bank::Sony()?bank::Five()?3:2:bank::Pads()?1:0,int(bPad),bank::Helper()); }
    }
    if(!bank::On()) return;
    FSamen& S=*Samen;
    bank::Told(S.Link.In()?S.Link.slot:-1);
    bank::Where(Game.Player().x,Game.Player().y,ViewYaw,InMenu() || Wiel.Busy());
    const int He=bank::Beside();
    // klank's sounds know what a half is; without them both of them are heard whole.
    [He](auto& Set) { if constexpr(requires { Set.Half(1); }) Set.Half(bank::Right()?1:He>=0?-1:0); }(Sounds);
    S.Swapped+=Dt;
    if(!bank::Keys()) bPad=true;                                  // the names of the buttons that he holds, before he has touched one
    else if(S.Swapped<.1) bPad=false;
    if(const auto* Both=bank::Shared()) if(const int N=int(Both->swaps.load()); N!=S.Swaps) { if(S.Swaps>=0) { S.Swapped=0.; bHelp=bSamen=false; Sounds.Click(ESound::door_slide,.4,1.2); } S.Swaps=N; }
    if(S.bBeside || !bank::Right()) return;
    S.Waited+=Dt;
    if(S.Link.In() && He>=0 && He!=S.Link.slot && S.Buddies[He].bHere && S.Buddies[He].bKnown) { S.bBeside=true; SamenGo(He); bank::Ready(); }
    else if(S.Waited>14.) { S.bBeside=true; bank::Ready(); }
    else Globe.Veil.Fall(.1,1.);
}

// How loud something is from there, and on which side.
double AIslandPilot::SamenNear(const FVector& At,double Reach,double& Pan) const
{
    if(bank::Right()) { Pan=0.; return 0.; }       // out of one pair of speakers comes one world: that of the left half
    const FVector Way=At-Camera->GetComponentLocation()*.01;
    Pan=FMath::Clamp(FVector::DotProduct(Way.GetSafeNormal(),Camera->GetRightVector()),-1.,1.)*.75;
    return FMath::Square(FMath::Clamp(1.-Way.Size()/Reach,0.,1.));
}

void AIslandPilot::SamenPlop(const FVector& At,int Who)
{
    const FLinearColor Tint=FLinearColor::FromSRGBColor(FColor((samen::Colours[Who]>>16)&255,(samen::Colours[Who]>>8)&255,samen::Colours[Who]&255));
    auto& R=Effects.Random;
    for(int i=0;i<22;i++) {
        const double A=R.FRandRange(0.f,6.283f);
        const FVector Out(FMath::Cos(A),FMath::Sin(A),R.FRandRange(-.2f,.9f));
        Effects.Emit(At+Out*.35,Out*R.FRandRange(1.4f,3.4f),i%2?Tint.CopyWithNewOpacity(.95f):FLinearColor(1.f,.93f,.6f,.95f),i%3?EIslandMask::Halo:EIslandMask::Paper,R.FRandRange(.45f,.9f),i%3?.09:.05,.05,1.2,R.FRandRange(-6.f,6.f));
    }
    double Pan=0.; const double Loud=SamenNear(At,70.,Pan);
    if(Loud>.01) Sounds.Play(ESound::poof_new,.4*Loud,Pan,1.25);
}

// Splashes and prints of a friend on foot.
void AIslandPilot::SamenFeet(FSamen& S,int Which,double Dt)
{
    auto& B=S.Buddies[Which]; const auto& M=B.Raw;
    if(Dt<=0. || B.Far>70. || !(M.flags&samen::Flag::Swims) || (M.flags&samen::Flag::Under) || B.Pace<.5 || S.Clock<B.Emitted) return;
    B.Emitted=S.Clock+.09;
    auto& R=Effects.Random;
    const FVector Top(M.x,M.y,FMath::Max(WaterTop(FVector(M.x,M.y,0.)),M.z+.9)), Way(M.vx,M.vy,0.);
    for(int i=0;i<2;i++) Effects.Emit(Top-Way.GetSafeNormal()*R.FRandRange(.3f,.8f)+FVector(R.FRandRange(-.3f,.3f),R.FRandRange(-.3f,.3f),.05),-Way*.15+FVector(R.FRandRange(-.5f,.5f),R.FRandRange(-.5f,.5f),R.FRandRange(.8f,1.9f)),
        FLinearColor(.9f,.97f,1.f,.5f),i?EIslandMask::Drop:EIslandMask::Spray,R.FRandRange(.3f,.6f),i?.03:.14,.3,9.);
}

// ---------------------------------------------------------------- what came in
void AIslandPilot::SamenNews(double Dt)
{
    FSamen& S=*Samen; auto& L=S.Link; auto& C=Game.company;
    for(int i=S.Notes.Num()-1;i>=0;i--) if((S.Notes[i].Age+=Dt)>S.Notes[i].Life) S.Notes.RemoveAt(i);
    if(L.In()!=S.bIn) {
        S.bIn=L.In();
        if(S.bIn) { S.Turn=L.sky.turn; S.HoldSky=0.; S.SentPieces.Reset(); S.Edits=-1; L.Tell(Word(Say::Clear)); Sounds.Play(erbij(Sounds,ESound::chime_win),.45); SamenNote(-1,FSamen::Together,3.5); }
        else {
            // The line is gone. He plays on; the weather is his own again, and what the others built goes with them.
            if(C.Busy()) C.Out(Game);
            C.Forget(); Game.weather.hold=FMath::Min(Game.weather.hold,140.); S.Invite.Who=-1; bSamen=false;
            SamenUnbuild(-1);
        }
    }
    // Where they are, for the rules.
    int Guests[samen::Most]{};
    for(const auto& B:S.Buddies) if(B.bHere && B.bKnown && B.Now.mode==Mode::Guest) Guests[B.Now.host]++;
    for(int i=0;i<samen::Most;i++) {
        const auto& B=S.Buddies[i]; const auto& M=B.Now; auto& F=C.all[size_t(i)];
        const bool bOn=L.In() && B.bHere && B.bKnown && B.Size>.5 && !(M.flags&samen::Flag::Hides);
        if(!bOn) { if(F.here) F=Company::Friend(); continue; }
        F.here=true; F.rides=M.mode==Mode::Ride; F.guest=M.mode==Mode::Guest;
        F.aloft=(M.flags&samen::Flag::Aloft)!=0; F.swims=(M.flags&samen::Flag::Swims)!=0; F.still=(M.flags&samen::Flag::Menu)!=0;
        F.model=M.model; F.x=M.x; F.y=M.y; F.z=M.z; F.vx=M.vx; F.vy=M.vy; F.vz=M.vz; F.guests=Guests[i]; if(M.guise || (Game.twosome.Busy() && Game.twosome.with==i)) F.solid=0.;
        const FVector Nose=FQuat(M.q.x,M.q.y,M.q.z,M.q.w).GetForwardVector(); F.yaw=FMath::Atan2(Nose.Y,Nose.X);
        if(F.rides) { const Model& T=ModelAt(FMath::Clamp(F.model,0,ModelCount()-1)); F.length=T.length; F.width=T.width; F.high=FMath::Clamp(T.length*.34,1.2,4.); }
        else { F.length=F.width=.5; F.high=1.3; }
        F.dog=M.dog.on && !(M.dog.doing&3u) && FMath::Abs(M.dog.speed)<1. && !F.rides && !F.guest; F.dogX=M.x+M.dog.x; F.dogY=M.y+M.dog.y; F.dogZ=M.z+M.dog.z;
    }
    S.Invite.Age+=Dt;
    if(S.Invite.Age>14. && S.Invite.Who>=0) { if(S.Invite.What==1) L.Tell(Word(Say::Out,samen::Everybody,L.meet.id)); if(S.Invite.What>=2) L.Tell(Word(Say::Yes,samen::Everybody,L.round.id,0)); S.Invite.Who=-1; }
    SamenMeets();
    if(L.In() && Dt>0.) for(int i=0;i<samen::Most;i++) if(const auto& B=S.Buddies[i]; B.bHere && B.bKnown) for(int t=0;t<B.Now.things;t++) C.Roll(Game,i,B.Now.thing[t],Dt);
    // The same evening and the same weather for everybody.
    if(L.In() && L.sky.hour>=0. && !InMenu()) {
        Weather& W=Game.weather;
        if(L.sky.turn!=S.Turn) { S.Turn=L.sky.turn; S.HoldSky=0.; }
        S.HoldSky-=Dt;
        if(S.HoldSky<=0.) {
            if(int(W.now)!=int(L.sky.climate)) {
                if((W.now==Climate::Rain || W.now==Climate::Storm) && L.sky.climate<uint8(Climate::Rain)) { W.bowTime=55.; W.bowShown=false; }
                W.now=Climate(L.sky.climate); W.rush=9.;
            }
            W.hold=600.;
            const double Off=Turned(L.sky.hour-W.hour);
            if(W.warp<0.) {
                if(FMath::Abs(Off)<.35) W.hour=FMath::Fmod(W.hour+Off*FMath::Min(1.,Dt*.6)+24.,24.);
                else W.warp=L.sky.hour;                    // the sun races there, as with his own button
            } else W.warp=L.sky.hour;
        }
    }
    for(const samen::Event& E:L.news) {
        const int Who=E.from;
        if(E.say==Say::Seat) {
            if(E.from==uint8(L.slot)) {
                if(E.k) { if(Game.active==Foot) C.Sit(Game,E.m,E.k); else L.Tell(Word(Say::Alight)); }
                else if(S.Clock-S.Boards<3.) { S.Boards=-9.; Game.Teleport(Game.fleet[Foot].x,Game.fleet[Foot].y,Game.fleet[Foot].yaw); }      // no room: then on the ground below
            } else if(E.k && E.m==uint8(L.slot)) { SamenNote(Who,FSamen::Rides,3.5); Sounds.Play(ESound::door_slide,.3); }
            continue;
        }
        if(E.say==Say::Swap) { SamenSwaps(E); continue; }
        if(Who>=samen::Most || Who==L.slot) continue;
        auto& B=S.Buddies[Who];
        const FVector At=B.Real+FVector(0.,0.,1.);
        double Pan=0.;
        switch(E.say) {
        case Say::Face: if(!S.Told[Who]) { S.Told[Who]=true; if(S.bIn && !bTitle) { SamenNote(Who,FSamen::Came,4.); Sounds.Play(erbij(Sounds,ESound::kids_yay),.35); } } break;
        case Say::Gone: S.Told[Who]=false; SamenUnbuild(Who); SamenNote(Who,FSamen::Left,4.); Sounds.Play(weg(Sounds,ESound::poof_new),.3); if(S.Invite.Who==Who) S.Invite.Who=-1; break;
        case Say::Toot: {
            if(!B.bKnown || Who==bank::Beside() || bank::Right()) break;
            const Model& T=ModelAt(FMath::Clamp(int(E.k),0,ModelCount()-1)); const double Loud=SamenNear(At,260.,Pan);
            if(Loud>.004) Sounds.Play(T.kind==Kind::Boat || T.length>6.?ESound::horn_truck:ESound::horn_car,.55*Loud,Pan,T.length<3.3?1.5:T.kind==Kind::Boat?.7:.92+.03*(E.k%6));
            break; }
        case Say::Fire: {
            S.Book.Fires[1]=S.Clock;
            FHeavens::FShell Shell;
            Shell.From=FVector(E.x,E.y,E.z); Shell.Born=Game.time; Shell.Height=FMath::Clamp(E.a,4.,120.); Shell.Seed=E.n|1u; Shell.Size=FMath::Clamp(E.m/100.,.1,1.3);
            Shell.Lean=FVector(FMath::Clamp(E.b,-100.,100.),FMath::Clamp(E.c,-100.,100.),0.);
            samenbrug::Whose(Shell,Who); if(Heavens.Shells.Num()<16) { Heavens.Shells.Add(Shell); S.Seeds.Add(Shell.Seed); if(S.Seeds.Num()>64) S.Seeds.Reset(); }
            if(const double Loud=SamenNear(Shell.From,220.,Pan); Loud>.01) Sounds.Play(ESound::firework_launch,.5*Loud,Pan);
            break; }
        case Say::Five:
            // Two hands that meet: both of them clap, wherever this is seen.
            SamenClap(Who,E.to);
            break;
        case Say::Show: if(E.k==1) { S.Buddies[Who&7].Waves=3.; Sounds.Play(ESound::pop,.35,0.,1.3); Sounds.Play(ESound::ding,.22,0.,1.6); } break;      // he waves
        case Say::Duo: {
            const int With=E.m>>4, Means=E.m&7;
            if(With==L.slot) { Game.twosome.Hears(E,Game); break; }
            if(With>=samen::Most || With==Who) break;
            // The two of them do something together: he sees that as well.
            auto &One=S.Pairs[Who], &Other=S.Pairs[With];
            if(Means==Twosome::LetsGo) { if(One.With==With) One.What=0; if(Other.With==Who) Other.What=0; }
            else if(Means==Twosome::Throws) { One.bFirst=One.bThrows=true; Other.bFirst=false; Other.bThrows=true; One.Thrown=Other.Thrown=E.n; }
            else if(E.k>0 && E.k<uint8(Twosome::Does::Count)) {
                One={E.k,uint8(With),uint8(Who),(E.m&8)!=0,false,E.n,0u}; Other={E.k,uint8(Who),uint8(Who),(E.m&8)==0,false,E.n,0u};
            }
            break; }
        case Say::Crew: if(E.k==1 && Game.active!=Foot) { S.Invite={Who,0.,-1}; Sounds.Play(ESound::ding,.45,0.,1.3); } break;
        case Say::Done: if(E.k==L.meet.id) Contest.Arrives(Who,E.n*.001); break;
        case Say::Tale: S.Duet.Hears(E,Saga,Game); break;
        case Say::Alarm: S.Alarm.Hears(E,Game,uint8(S.Duet.crew|SamenNear2())); break;
        case Say::Fetch: S.Invite={Who,0.,0}; S.Buddies[Who&7].Ray.Until=S.Clock+45.; Sounds.Play(roep(Sounds,ESound::ding),.5,0.,1.); break;
        case Say::Answer: if(E.k) S.Buddies[Who&7].Ray.Until=S.Clock+30.; if(E.k) SamenNote(Who,FSamen::Comes,3.); break;
        case Say::Put: case Say::Take: case Say::Clear: SamenBuild(E); break;
        case Say::Throw: if(Game.kerst.balls.size()<40) Game.kerst.balls.push_back({E.x,E.y,E.z,FMath::Clamp(E.a,-30.,30.),FMath::Clamp(E.b,-30.,30.),FMath::Clamp(E.c,-30.,30.),0.,2}); break;
        case Say::Knock: {
            // A stone fell over there. When it is one of his own, or of somebody else, it falls here too.
            const int Builder1=E.m==uint8(L.slot)?-1:int(E.m); if(Builder1>=samen::Most) break;
            S.Still[Builder1+1]=S.Clock+.6;
            Game.toybox.Topple(Game,Builder1,E.n,E.yaw,E.k!=0);
            break; }
        default: break;
        }
    }
}

void AIslandPilot::SamenClap(int From,int To)
{
    FSamen& S=*Samen;
    const auto Where=[&](int Who) { const auto& M=S.Buddies[FMath::Clamp(Who,0,samen::Most-1)].Now; const Pose& P=Game.fleet[Foot]; return AanM(Who==S.Link.slot?FVector(P.x,P.y,P.z):FVector(M.x,M.y,M.z),Game.aboard); };
    for(int Who:{From,To}) if(Who>=0 && Who<samen::Most) { if(Who==S.Link.slot) { Lore.Cheered++; } else S.Buddies[Who].Claps=1.6; }
    if(To>=samen::Most) return;
    const FVector At=(Where(From)+Where(To))*.5+FVector(0.,0.,1.15);
    double Pan=0.; const double Loud=SamenNear(At,60.,Pan);
    if(Loud>.01) { Sounds.Play(highfive(Sounds,ESound::pop),.6*Loud,Pan,1.); Sounds.Play(ESound::magic_sparkle,.2*Loud,Pan,1.2); }
    auto& R=Effects.Random;
    for(int i=0;i<26;i++) { const double A=R.FRandRange(0.f,6.283f); Effects.Emit(At,FVector(FMath::Cos(A),FMath::Sin(A),R.FRandRange(.1f,1.2f))*R.FRandRange(1.f,3.2f),i%2?FLinearColor(1.f,.85f,.2f,1.f):FLinearColor(.5f,.95f,1.f,1.f),i%2?EIslandMask::Halo:EIslandMask::Paper,R.FRandRange(.4f,.9f),.06,.02,3.,R.FRandRange(-8.f,8.f)); }
}

// ---------------------------------------------------------------- and what he does that the others should know. After his own step.
void AIslandPilot::SamenTells(double Dt)
{
    FSamen& S=*Samen; auto& L=S.Link; auto& C=Game.company;
    if(!L.In()) { C.asks=C.claps=-1; C.leaves=false; if(S.Waiting.Num()) SamenPieces(); return; }
    if(Game.sound==Cue::Horn && Game.active!=Foot) L.Tell(Word(Say::Toot,samen::Everybody,Game.model[Game.active]));
    if(C.asks>=0) { L.Tell(Word(Say::Board,C.asks,Company::Seats(C.all[size_t(C.asks)].model))); C.asks=-1; }
    if(C.leaves) { L.Tell(Word(Say::Alight)); C.leaves=false; }
    if(C.claps>=0) { Game.twosome.Ask(Twosome::Does::Five,C.claps,Game); C.claps=-1; }
    if(C.knocks!=S.Knocks) { S.Knocks=C.knocks; double Pan=0.; SamenNear(FVector(C.knockX,C.knockY,Game.Player().z),60.,Pan); Sounds.Play(ESound::crunch_small,FMath::Min(.5,.12+C.knock*.05),Pan,1.15); }
    if(C.leaps!=S.Leaps) { S.Leaps=C.leaps; Sounds.Play(ESound::boing,.35,0.,1.3); }
    // The two buttons of the sky ask for everybody.
    if(Chase.given.weather || Chase.given.clock || Wiel.bTell) {
        Wiel.bTell=false;
        samen::Event E=Word(Say::Sky,samen::Everybody,int(Game.weather.now),Game.weather.winter?1:0);
        E.a=Game.weather.warp>=0.?Game.weather.warp:Game.weather.hour;
        L.Tell(E); S.HoldSky=1.5;
    }
    // A rocket out of his toy box, and whatever else he sets off.
    for(const auto& Each:Heavens.Shells) if(Each.Born>S.Fired && Each.Size<.6 && !S.Seeds.Contains(Each.Seed)) {
        S.Book.Fires[0]=S.Clock; samen::Event E=Word(Say::Fire,samen::Everybody,0,int(Each.Size*100.)); E.n=Each.Seed; E.x=Each.From.X; E.y=Each.From.Y; E.z=Each.From.Z; E.a=Each.Height; E.b=Each.Lean.X; E.c=Each.Lean.Y;
        L.Tell(E);
    }
    S.Fired=Game.time;
    // A snowball flies on all islands.
    for(const auto& Ball:Game.kerst.balls) if(Ball.from==0 && Ball.age>0. && Ball.age<=Dt*1.01) {
        samen::Event E=Word(Say::Throw); E.x=Ball.x; E.y=Ball.y; E.z=Ball.z; E.a=Ball.vx; E.b=Ball.vy; E.c=Ball.vz; L.Tell(E);
    }
    if(Game.kerst.hit!=S.Hit) { S.Hit=Game.kerst.hit; Sounds.Play(ESound::poof_new,.4,0.,1.5); Sounds.Play(ESound::kids_yay,.3); Lore.Cheered++; }
    // The football: his as long as he is the nearest.
    S.Mine.things=C.Balls(Game,S.Mine.thing,samen::MostThings);
    SamenPieces();
}

// ---------------------------------------------------------------- building
// What he built is told when it changes. The first time that is all of it, also of last week: a town grows out of what everybody has.
void AIslandPilot::SamenPieces()
{
    FSamen& S=*Samen; auto& B=Game.toybox;
    if(S.Clock<S.NextPieces) return;
    S.NextPieces=S.Clock+.1;
    if(B.shared) B.Unshare(Game,build::Builder::Nobody);          // the loop he was in when its builder left
    if(S.Link.In() && B.edits!=S.Edits) {
        bool bAll=true;
        TSet<uint32> Here;
        for(const build::Piece& P:B.pieces) if(!P.given) {
            Here.Add(P.tag);
            uint32 Is=2166136261u;
            for(int V:{int(P.part),int(P.look),int(std::lround(P.x*200.)),int(std::lround(P.y*200.)),int(std::lround(P.z*200.)),int(std::lround(P.yaw*500.)),int(std::lround(P.rise*200.))}) Is=(Is^uint32(V))*16777619u;
            if(const uint32* Was=S.SentPieces.Find(P.tag); Was && *Was==Is) continue;
            samen::Event E=Word(Say::Put,samen::Everybody,int(P.part),int(P.look));
            E.n=P.tag; E.x=P.x; E.y=P.y; E.z=P.z; E.yaw=P.yaw; E.a=P.rise;
            if(!S.Link.Tell(E)) { bAll=false; break; }
            S.SentPieces.Add(P.tag,Is);
        }
        if(bAll) for(auto It=S.SentPieces.CreateIterator();It;++It) if(!Here.Contains(It.Key())) {
            samen::Event E=Word(Say::Take); E.n=It.Key();
            if(!S.Link.Tell(E)) { bAll=false; break; }
            It.RemoveCurrent();
        }
        if(bAll) S.Edits=B.edits;
    }
    // What falls over, falls over for everybody.
    if(S.Link.In()) for(build::Piece& P:B.pieces) if(!P.toys.empty() && (!P.given || P.from>=0) && P.from<samen::Most) {
        const island::Prop& First=Game.props[size_t(P.toys[0])];
        bool bDown=false; for(int i:P.toys) bDown|=Game.props[size_t(i)].moved && !Game.props[size_t(i)].held;
        if(bDown==P.down) continue;
        P.down=bDown;
        if(S.Clock<S.Still[P.from+1]) continue;
        samen::Event E=Word(Say::Knock,samen::Everybody,bDown?1:0,P.from<0?S.Link.slot:int(P.from));
        E.n=P.tag; E.yaw=bDown && FMath::Abs(First.vx)+FMath::Abs(First.vy)>.05?FMath::Atan2(First.vy,First.vx):P.yaw;
        S.Link.Tell(E);
    }
    // What came in: a few at a time, and what does not fit now is tried again.
    int Tries=12, Done=0;
    for(int i=0;i<S.Waiting.Num() && Tries>0 && Done<5;Tries--) {
        const samen::Event E=S.Waiting[i];
        build::Ghost G; G.part=build::Part(E.k); G.look=E.m; G.x=E.x; G.y=E.y; G.z=E.z; G.yaw=E.yaw; G.rise=E.a; G.shown=G.fits=true;
        const bool bOk=E.say==Say::Put?B.Share(Game,E.from,E.n,G):B.Unshare(Game,E.from,E.say==Say::Take?E.n:0u);
        if(bOk) { S.Waiting.RemoveAt(i); Done++; } else { S.Waiting.RemoveAt(i); S.Waiting.Add(E); }
    }
}

void AIslandPilot::SamenBuild(const samen::Event& E)
{
    FSamen& S=*Samen;
    if(E.from>=samen::Most || S.Waiting.Num()>3000) return;
    if(E.say==Say::Put && (E.k>=build::Parts || FMath::Abs(E.x)>4800. || FMath::Abs(E.y)>4800. || E.z<-70. || E.z>900. || FMath::Abs(E.a)>2.5)) return;
    // Whatever was still waiting under that number is old news.
    S.Waiting.RemoveAll([&](const samen::Event& Old) { return Old.from==E.from && (E.say==Say::Clear || Old.n==E.n); });
    S.Waiting.Add(E);
    // He sees it being put down.
    if(E.say==Say::Put) if(const auto& B=S.Buddies[E.from]; B.bKnown && (B.Now.flags&samen::Flag::Builds)) {
        double Pan=0.; const double Loud=SamenNear(FVector(E.x,E.y,E.z),45.,Pan);
        if(Loud>.01) Sounds.Play(ESound::pop,.4*Loud,Pan,.95);
    }
}

// Somebody went, or everybody: what they built goes with them.
void AIslandPilot::SamenUnbuild(int Who)
{
    FSamen& S=*Samen;
    for(int i=0;i<samen::Most;i++) if(Who<0 || Who==i) { samen::Event E=Word(Say::Clear); E.from=uint8(i); SamenBuild(E); }
}

FTransform AIslandPilot::SamenBody(int Who) const
{
    if(Samen && Who!=Samen->Link.slot && Who>=0 && Who<samen::Most) return Samen->Buddies[Who].Ride;
    const FRig* Own=RigOf(Game.active);
    if(Own && Own->Body && Own->Root) return FTransform(-Own->Rest)*Own->Body->GetComponentTransform();
    return (Own && Own->Root?Own->Root:Rides[Game.active])->GetComponentTransform();
}

FVector AIslandPilot::SamenLooks(const samen::State& M,const FVector& From,double Yaw) const
{
    const FRotator Way(FMath::RadiansToDegrees(M.lookPitch),Yaw+FMath::RadiansToDegrees(M.lookYaw),0.);
    return From+FVector(0.,0.,110.)+Way.Vector()*300.;
}

// Where a guest sits: beside the one at the wheel, and behind the two of them. In the world, as a figure stands there.
bool AIslandPilot::SamenSeat(int Host,int Place,FTransform& Where) const
{
    const FSamen& S=*Samen;
    const samen::State* M=nullptr; FTransform Ride;
    if(Host==S.Link.slot) { if(S.Mine.mode!=Mode::Ride) return false; M=&S.Mine; const FRig* Own=RigOf(Game.active); Ride=(Own && Own->Root?Own->Root:Rides[Game.active])->GetComponentTransform(); }
    else if(Host>=0 && Host<samen::Most && S.Buddies[Host].bRides && S.Buddies[Host].bDrawn) { M=&S.Buddies[Host].Raw; Ride=S.Buddies[Host].Ride; }
    if(!M || !(M->sits&1)) return false;           // behind dark glass: he is in there, nobody sees him
    const Model& T=ModelAt(FMath::Clamp(int(M->model),0,ModelCount()-1));
    FVector At(M->sx,M->sy,M->sz);
    if(FMath::Abs(At.Y)>.18) { if(Place==1) At.Y=-At.Y; else { At.X-=.95; At.Y=Place==2?At.Y:-At.Y; if(T.length<4.) return false; } }
    else if(T.length<3.6) { At.X-=.46; At.Z+=.06; if(Place>1) return false; }                       // on the back, behind him
    else At+=FVector(-.9,Place==1?.45:Place==2?-.45:0.,0.);
    Where=FTransform(FRotator(0.,-90.,0.))*FTransform(FRotator(FMath::Max(0.,FMath::RadiansToDegrees(M->back)),0.,0.),At*100.)*Ride;
    return true;
}

// What the friends of the film tests do besides. samenrijd=<ride>: the first one drives past in that, straight on (samenvaart metres a second)
// or along the racetrack; samengast=1: he gets in with him and helps (until samentot, in seconds); samenmee=1: he himself gets in with the friend; samenbouw=1: the friend builds
// in front of him; samenspel, samenpaar: below; samenrace=1: they race; samenroep=1: he is called; samenvuur=1: a rocket; samenvijf=1: a high five.
void AIslandPilot::SamenBot(int Slot,samen::State& M,double Dt)
{
    FSamen& S=*Samen; auto& Bot=*S.Bots[Slot-1];
    if(!Bot.Link.In()) return;
    Bot.Gone+=Dt;
    if(SpelBot(Slot,M,Dt)) return;                                    // speel=: he plays in a game of his own (IslandSpelFilm.cpp)
    const double T=Bot.Gone;
    const auto Ask=[&](const TCHAR* Key,double Else=0.) { const double* V=S.Wish.Find(Key); return V?*V:Else; };
    const auto Once=[&](int Bit,double When) { if(T<When || (Bot.Did>>Bit&1)) return false; Bot.Did|=1<<Bit; return true; };
    const auto Rijdt=[&](int Model1,double X,double Y,double Z,double Yaw,double Pitch,double Speed) {
        const Model& Type=ModelAt(Model1);
        const double Lift=Type.kind==Kind::Car?RoadDeck.Rise(X,Y,Z)-WheelOrigin(Type):0.;
        const FQuat Q=FRotator(FMath::RadiansToDegrees(Pitch),FMath::RadiansToDegrees(Yaw),0.).Quaternion();
        M=samen::State(); M.mode=Mode::Ride; M.model=uint8(Model1); M.paint=samen::Colours[Bot.Link.slot&7]; M.x=X; M.y=Y; M.z=Z+Lift; M.vx=FMath::Cos(Yaw)*Speed; M.vy=FMath::Sin(Yaw)*Speed;
        M.q={Q.X,Q.Y,Q.Z,Q.W}; M.gas=.6; M.revs=.5; M.sits=3; M.sx=-.15; M.sy=-.38; M.sz=.25;
    };
    if(const int Model1=int(Ask(TEXT("samenrijd"))); Slot==1 && Model1>0 && Model1<ModelCount()) {
        // From a stand, and after three seconds off.
        const double V=Ask(TEXT("samenvaart"),14.), Off=FMath::Max(0.,T-Ask(TEXT("samenweg1"),3.)), Far=Off<3.?V*Off*Off/6.:V*1.5+V*(Off-3.), Now=FMath::Min(V,V*Off/3.);
        const double C=FMath::Cos(S.Heading), Si=FMath::Sin(S.Heading), A=Ask(TEXT("samenx"),2.)+Far, D=Ask(TEXT("sameny"),3.);
        const double X=S.Began.X+A*C-D*Si, Y=S.Began.Y+A*Si+D*C;
        Rijdt(Model1,X,Y,Game.Floor(X,Y,S.Began.Z+3.),S.Heading,0.,Now);
    }
    if(Contest.Shared()) {
        // Along the line of the race, in his own lane.
        const auto& Line=Contest.Line(); const auto& Meet=S.Link.meet;
        int Place1=0; for(int i=0;i<Meet.count;i++) if(Meet.order[size_t(i)]==Bot.Link.slot) Place1=i;
        const double Since=FMath::Max(0.,-Contest.wait), V=Line.kind==Kind::Boat?17.:Contest.arena==Arena::Oval?15.:31., Far=FMath::Min(S.Skip+(Since<4.?V*Since*Since/8.:V*2.+V*(Since-4.)),Line.length*Contest.laps+60.+22.*Place1), Side=Line.kind==Kind::Boat?9.:3.4;
        const auto At=Line.At(-6.-(Line.kind==Kind::Boat?17.:11.)*Place1+Far); const double Lane=(Place1%2?1.:-1.)*Side;
        const double X=At.x-Lane*FMath::Sin(At.yaw), Y=At.y+Lane*FMath::Cos(At.yaw);
        Rijdt(Contest::RideFor(Contest.arena),X,Y,Line.kind==Kind::Car?Surface(X,Y):At.z,At.yaw,At.pitch,FMath::Min(V,V*Since/4.));
        // samenbijna=1: the whole field is set down a little before the finish, so that a film shows how it ends.
        if(Slot==1 && Ask(TEXT("samenbijna"))>0. && S.Skip<=0. && Contest.stage==Contest::Running && Contest.clock>.4) {
            const double Whole=Line.length*Contest.laps; S.Skip=Whole-150.; Contest.along=Whole-120.; for(Racer& R:Contest.racers) R.along=Whole-150.;
            const auto Near=Line.At(Contest.along); Pose& P=Game.fleet[Game.active]; P.x=Near.x; P.y=Near.y; P.z=Line.kind==Kind::Car?Surface(Near.x,Near.y):Near.z; P.yaw=Near.yaw; P.speed=V;
        }
        if(Far-6.-11.*Place1>=Line.length*Contest.laps && Once(23,0.)) { samen::Event E=Word(Say::Done,samen::Everybody,Meet.id); E.n=uint32(Since*1000.); Bot.Link.Tell(E); }
    }
    // samenspel=<samen::Fun>: a game for all of them, and in a fight he is thrown at. samenpaar=<Twosome::Does>: something with two.
    if(const int Sort1=int(Ask(TEXT("samenspel"))); Sort1>0) {
        const auto& R=Bot.Link.round;
        if(Slot==1 && Once(20,.6)) SamenFun(Sort1);
        if(R.id && !(R.in>>Bot.Link.slot&1) && Once(21,.9)) Bot.Link.Tell(Word(Say::Yes,samen::Everybody,R.id,1));
        if(Slot==1 && R.id && samen::Fun(Sort1)==samen::Fun::Fight && R.phase==samen::Phase::Plays) {
            const auto At=Game.romp.Stand(Bot.Link.slot); const Pose& Me=Game.fleet[Foot]; M=samen::State(); M.x=At.x; M.y=At.y; M.z=At.z; const FQuat Q=FRotator(0.,FMath::RadiansToDegrees(At.yaw),0.).Quaternion(); M.q={Q.X,Q.Y,Q.Z,Q.W};
            const int Nth=int(T/1.1); if(Nth!=S.Thrown) { S.Thrown=Nth; const double Far=FMath::Max(2.,FVector2D(Me.x-At.x,Me.y-At.y).Size()), Fly=.35+Far*.045, Off=Nth%3==1?1.4:0.; samen::Event E=Word(Say::Throw,samen::Everybody); E.x=At.x+FMath::Cos(At.yaw)*.6; E.y=At.y+FMath::Sin(At.yaw)*.6; E.z=At.z+1.2; E.a=(Me.x+Off-E.x)/Fly; E.b=(Me.y-E.y)/Fly; E.c=(Me.z+.9-E.z)/Fly+4.9*Fly; Bot.Link.Tell(E); }
        }
    }
    if(const int Gift1=int(Ask(TEXT("samenschat"))); Slot==1 && Gift1>0) {
        // The chest for two: it comes, he stands before it, the friend opens a lock and then he does.
        Schat& C=Game.schat; if(T>.3 && !(Bot.Did&1<<23)) { Bot.Did|=1<<23; C.asks=Gift1; }
        if(C.phase==Schat::Phase::Stands && C.Age(Game)>.9 && Once(24,0.)) { const double A=S.Kist.Yaw; Game.Teleport(C.x+2.1*FMath::Cos(A),C.y+2.1*FMath::Sin(A),A+PI); ViewYaw=Wrap(A+PI); }
        if(C.phase==Schat::Phase::Stands && C.Age(Game)>2.4) C.locks|=uint8(1<<(Bot.Link.slot&7));
        if(C.phase==Schat::Phase::Stands && C.Age(Game)>4. && !C.mine) C.press=true;
    }
    if(const int Pair1=int(Ask(TEXT("samenpaar"))); Slot==1 && Pair1>0 && T>1.2 && Once(22,1.2)) Game.twosome.Ask(Twosome::Does(Pair1),Bot.Link.slot,Game);
    if(Slot!=1) { if(Contest.Shared()==false && S.Link.meet.id && Once(9,0.)) Bot.Link.Tell(Word(Say::In,samen::Everybody,S.Link.meet.id)); return; }
    if(Ask(TEXT("samenrace"))>0. && Once(0,.6)) Bot.Link.Tell(Word(Say::Race,samen::Everybody,int(Ask(TEXT("samenrace")))-1,1));
    if(const int Deed1=int(Ask(TEXT("samenplak"))); Deed1>0 && Once(6,.8)) SamenPlak(Deed1-1);      // one press in the picture book: Gedaan::Deed and one more
    if(Ask(TEXT("samenroep"))>0. && Once(1,.8)) Bot.Link.Tell(Word(Say::Fetch,S.Link.slot));
    if(Ask(TEXT("samenvijf"))>0. && Once(2,1.6)) Bot.Link.Tell(Word(Say::Five,S.Link.slot));
    if(Ask(TEXT("samengast"))>0. && Once(3,.6)) Bot.Link.Tell(Word(Say::Board,S.Link.slot,Company::Seats(Game.model[Game.active])));
    if(Ask(TEXT("samengast"))>0. && T>1.1 && T<Ask(TEXT("samentot"),1.e9)) {
        // And there he sits, on the first place beside him; after three seconds he works what there is to work (the hose, the drum), turning to and fro.
        M.mode=Mode::Guest; M.host=uint8(S.Link.slot); M.seat=1; M.guise=0; M.flags&=uint16(~samen::Flag::Hides);
        M.aim=Wrap(S.Heading+.9*FMath::Sin(T*.8)); M.lift=.3; M.does=uint8(T>3.?4:0);
    }
    if(Ask(TEXT("samenmee"))>0. && Once(4,1.)) { S.Link.Tell(Word(Say::Board,Bot.Link.slot,Company::Seats(M.model))); S.Boards=S.Clock; }
    if(Ask(TEXT("samenvuur"))>0. && Once(5,.8)) { samen::Event E=Word(Say::Fire,samen::Everybody,0,55); E.n=12345u; E.x=M.x+14.*FMath::Cos(S.Heading); E.y=M.y+14.*FMath::Sin(S.Heading); E.z=M.z; E.a=34.; Bot.Link.Tell(E); }
    if(Ask(TEXT("samenbouw"))>0. && T>.8) {
        const int Nth=int((T-.8)/.12); M.flags|=samen::Flag::Builds;
        if(Nth<40 && Once(10+Nth%16,0.)) {
            Bot.Did&=~(1<<(10+(Nth+8)%16));
            const double C=FMath::Cos(S.Heading), Si=FMath::Sin(S.Heading), A=6.+(Nth%20)*1.02, D=Nth<20?-1.5:2.5, X=S.Began.X+A*C-D*Si, Y=S.Began.Y+A*Si+D*C;
            samen::Event E=Word(Say::Put,samen::Everybody,int(build::Part::Domino),Nth%5); E.n=uint32(Nth+1); E.x=X; E.y=Y; E.z=Game.Floor(X,Y,S.Began.Z+2.); E.yaw=S.Heading; Bot.Link.Tell(E);
        }
        if(Once(30,7.)) { samen::Event E=Word(Say::Knock,samen::Everybody,1,Bot.Link.slot); E.n=1; E.yaw=S.Heading; Bot.Link.Tell(E); }
    }
}
