// Friends of tin for the films: each has a whole game of his own beside this one, and the two talk over the same bad line as two PCs do. So a
// film shows what happens in the game of a real child, not a copy of him.
//   samen=1,speel=2      that friend goes to the board (1..5 the meadow, 11 De Draak ... 18 the logs), speelkant= his side, speelna= after so many seconds
//   ballen=1             the friend already has every ball for the gate but the one of this toy; speelgroot=1: the friend is a father
//   act=0 robot 2        and he himself plays along as well as he can (robotkant=); robot 21: he drives in the race that is on (race=1,laps=2, or samenrace=2); robot 22 the same, with three balloons in his hands again and again
#include "IslandGame.h"
#include "IslandSamenGame.h"
#include "IslandSpelRobot.h"
#include "IslandSpelSport.h"
#include "IslandHero.inl"

using namespace island;

namespace spelfilm
{
struct FTin { TUniquePtr<island::Game> Own; SpelRobot Does; double Now=0., Born=-1.; };
TMap<int,FTin> Tins;
SpelRobot Himself; int Asked=0; double Plays=0.;
}
using namespace spelfilm;

bool AIslandPilot::SpelBot(int Slot,samen::State& M,double Dt)
{
    const FSamen& All=*Samen; const double* What=All.Wish.Find(TEXT("speel")); if(!What || *What<1.) return false;
    const auto Ask=[&](const TCHAR* Key,double Else) { const double* V=All.Wish.Find(Key); return V?*V:Else; };
    auto& Bot=*Samen->Bots[Slot-1]; FTin& Tin=Tins.FindOrAdd(Slot);
    if(!Tin.Own || Bot.Gone<=Dt*1.5) {
        Tin=FTin(); Tin.Own=MakeUnique<class island::Game>(); Tin.Own->SetActiveForTest(Foot);
        Tin.Own->walls.push_back(Block{(Park::DeckX0+Park::DeckX1)*.5,(Park::DeckY0+Park::DeckY1)*.5,(Park::DeckX1-Park::DeckX0)*.5,(Park::DeckY1-Park::DeckY0)*.5,Dragon::DeckZ,2.,true});
        Tin.Does.wants=int(*What)+int(Ask(TEXT("speelstap"),0.))*(Slot-1); Tin.Does.side=int(Ask(TEXT("speelkant"),1.))^((Slot-1)&1); Tin.Does.from=Ask(TEXT("speelna"),1.); Tin.Does.skill=Ask(TEXT("speelkunst"),1.); Tin.Does.luck=uint32(11+Slot*97);
        Pose P=Game.Player(); P.x+=Ask(TEXT("samenx"),0.); P.y+=Ask(TEXT("sameny"),3.); P.speed=P.vz=0.; Tin.Own->fleet[Foot]=P;
        if(Slot==1) Game.spel.Play().gate=SpelLampen();                  // every film begins with an empty gate
        if(Ask(TEXT("ballen"),0.)>0.) Tin.Own->spel.Play().gate.Gets(SpelLampen::All&~(1<<Tin.Does.wants));
    }
    class Game& G=*Tin.Own; Tin.Now+=Dt;
    if(Ask(TEXT("speelgroot"),0.)>0.) { G.twosome.grown=true; if(const int His=Bot.Link.slot; His>=0 && His<samen::Most) Samen->Buddies[His].Face.tall=56; }
    Carry(G.words,Bot.Link,Samen->Clock);
    G.company.all.fill(Company::Friend());
    if(Samen->Link.In()) { auto& F=G.company.all[size_t(Samen->Link.slot)]; const Pose& P=Game.Player(); F.here=!Game.fair.Busy(); F.x=P.x; F.y=P.y; F.z=P.z; F.yaw=P.yaw; }
    Control C; Tin.Does.Step(G,C,Tin.Now,Dt);
    if(const double Raises=Ask(TEXT("speelhanden"),-1.); Raises>=0.) C.up=Raises;
    G.Step(C,Dt);
    const Pose& P=G.Player(); const uint16 Jump=M.jump; M=samen::State(); M.jump=Jump; M.mode=samen::Mode::Foot; M.x=P.x; M.y=P.y; M.z=P.z; M.vx=FMath::Cos(P.yaw)*P.speed; M.vy=FMath::Sin(P.yaw)*P.speed; M.vz=P.vz;
    const FQuat Q=FRotator(0.,FMath::RadiansToDegrees(P.yaw),0.).Quaternion(); M.q={Q.X,Q.Y,Q.Z,Q.W}; M.clip=uint8(IslandHero::EClip::Idle); M.frame=FMath::Fmod(Tin.Now*30.,60.);
    if(G.fair.Busy()) M.flags|=samen::Flag::Hides;
    return true;
}

void AIslandPilot::SpelRobotPlays(Control& C,int What,int Side,double Dt)
{
    if(What!=Asked || Dt<=0.) { Asked=What; Plays=0.; Himself=SpelRobot(); Himself.wants=What; Himself.side=Side; Himself.luck=77u; }
    Plays+=Dt;
    if(What>=20) { if(Contest.stage==Contest::Running) { Himself.Drives(Game,Contest,C,Plays); if(Karts& K=Game.spel.Play().kart; What==22 && K.on && K.me.holds==Karts::None && K.now-K.me.lifted>5.5) { K.me.holds=Karts::Zweef; K.me.got=K.now; } } else if(!Contest.Active() && Samen && Samen->Invite.Who>=0 && Plays>1.2) { SamenYes(); Plays=0.; } return; }      // robot 21: he drives in the race that is on
    Himself.Step(Game,C,Plays,Dt);
}
