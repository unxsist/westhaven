#include "IslandGame.h"
#include "IslandSamenBank.h"
#include "IslandShape.h"
#include "IslandCityPlan.h"

using namespace island;

namespace
{
// What the guide calls out when he gets into a ride.
FName RideLine(const Model& M,Service Duty)
{
    const auto Is=[&](std::initializer_list<const char*> Names) {
        for(const char* Name:Names) if(!FCStringAnsi::Strcmp(M.id,Name)) return true;
        return false;
    };
    if(M.wagen) return NAME_None;                    // no words that do not fit: a bath is no car
    switch(M.kind) {
    case Kind::Car:
        if(M.trick==Trick::Gift) return TEXT("ride_slee");
        if(M.shifts) return TEXT("ride_vliegauto");
        if(Is({"RedBullF1"})) return TEXT("ride_f1");
        if(Is({"Kart"})) return TEXT("ride_kart");
        if(Is({"Graafmachine","Hijskraan","Vuilniswagen"})) return NAME_None;        // the work has its own line
        if(Is({"Tractor"})) return TEXT("ride_tractor");
        if(Is({"MonsterTruck"})) return TEXT("ride_monster");
        if(Is({"Schoolbus","Bus","Borismaster"})) return TEXT("ride_bus");
        if(Duty==Service::Police) return TEXT("ride_police");
        if(Duty==Service::Fire) return TEXT("ride_fire");
        if(Duty==Service::Medic) return TEXT("ride_medic");
        if(Is({"Scania"})) return TEXT("ride_truck");
        if(Is({"GKlasse","Raptor","Suv","Dinojeep","Buggy","Quad","Rally","Crossmotor"})) return TEXT("ride_offroad");
        if(M.drive.top>=62.) return TEXT("ride_sport");
        return TEXT("ride_car");
    case Kind::Plane:
        if(Is({"Boeing747"})) return TEXT("ride_jumbo");
        if(Is({"Gulfstream"})) return TEXT("ride_jet");
        return TEXT("ride_plane");
    case Kind::Heli:
        if(M.drive.top<20.) return NAME_None;      // the balloon
        return Duty==Service::Medic?TEXT("ride_rescue"):TEXT("ride_heli");
    case Kind::Boat:
        if(Is({"Waverunner"})) return TEXT("ride_jetski");
        if(Is({"Yacht","SeaRay"})) return TEXT("ride_yacht");
        if(Is({"Ferry","Sail","Duikboot"})) return NAME_None;
        return TEXT("ride_speedboat");
    default: return NAME_None;
    }
}
}

// The guide leaves him alone while he is playing. She reads out the emergency calls, counts down
// for a launch of his own, and explains a control when he sits or stands there and it does not
// work out: whoever can do it already never hears it. Now and then she cheers for something big.
// With more guidance she also names rides and places. What is asked for here is only said when
// SpeechRules (IslandVoice.h) finds it quiet enough. The music follows what he is doing. Nothing
// here changes the game itself.
void AIslandPilot::Narrate(double Dt)
{
    auto& G=Narrator;
    auto& V=Voice;
    auto& Need=Voice.Need;
    using About=island::SpeechTopic;
    V.Tick(Dt);
    if(!V.Loaded) return;
    const Pose& P=Game.Player();
    const Model& Type=Game.Ride();
    const Kind Family=Game.KindOf(Game.active);
    const bool Riding=Game.active!=Foot, Menu=InMenu();
    const bool Falling=!Riding && Game.airborne && (Game.skydive || Game.chute);
    const double Speed=FMath::Abs(P.speed);
    const Weather& Wx=Game.weather;
    const auto Near=[&](double X,double Y) { return FMath::Sqrt(FMath::Square(P.x-X)+FMath::Square(P.y-Y)); };
    const bool More=V.Mode()>=2;
    // Somebody who helped opa Kees can walk, drive and follow the arrows.
    const bool Knows=bStory && Saga.Done(0);
    const Goal* Task=bStory?Saga.Now():nullptr;
    // Some explanations name a button: there is one recording for the pad and one for the keys.
    const auto Button=[&](const TCHAR* Stem) { return FName(*(FString(Stem)+(bPad?TEXT("_pad"):TEXT("_key")))); };
    const auto Explain=[&](const TCHAR* Stem,double Patience=14.) {
        const FName Pad(*(FString(Stem)+TEXT("_pad"))), Keys(*(FString(Stem)+TEXT("_key")));
        if(V.Said(Pad) || V.Said(Keys)) return false;
        // These name the colour of a button, and on a controller of the PlayStation sort the green one is another one, or none has a colour: there the picture says it.
        if(bPad && bank::Sony()) for(const TCHAR* Coloured:{TEXT("enter"),TEXT("fly"),TEXT("heli"),TEXT("swim"),TEXT("vliegauto")}) if(!FCString::Strcmp(Stem,Coloured)) return false;
        return V.Once(bPad?Pad:Keys,Patience);
    };
    FRandomStream Luck(int32(Game.time*977.)+Game.stars*13+Game.smashed);
    const auto Any=[&](const TCHAR* Stem,int Count) { return FName(*FString::Printf(TEXT("%s_%d"),Stem,Luck.RandRange(1,Count))); };

    // The music.
    const TCHAR* Wanted=TEXT("mu_walk");
    if(Cinema.Shot>=0 && V.Knows(TEXT("mu_story"))) Wanted=TEXT("mu_story");
    else if(Contest.Active()) Wanted=V.Knows(TEXT("mu_race"))?TEXT("mu_race"):TEXT("mu_hero");
    else if((Ocean.bUnder || Game.Swimming()) && V.Knows(TEXT("mu_sea"))) Wanted=TEXT("mu_sea");
    else if(Game.call.stage>=1 && Game.call.stage<=3) Wanted=TEXT("mu_hero");
    else if(Game.active!=Foot && Game.Ride().trick==Trick::Gift && V.Knows(TEXT("mu_kerst"))) Wanted=TEXT("mu_kerst");      // the sleigh has its own songs
    else if(Family==Kind::Plane || Family==Kind::Heli || Falling) Wanted=TEXT("mu_fly");
    else if(Family==Kind::Boat) Wanted=TEXT("mu_boat");
    else if(P.z<WestHigh+90. && Desert(P.x,P.y)>.5 && V.Knows(TEXT("mu_west"))) Wanted=TEXT("mu_west");
    else if(KerstTune(P.x,P.y) && V.Knows(TEXT("mu_kerst"))) Wanted=TEXT("mu_kerst");          // IslandKerst.cpp
    else if(FMath::Square(P.x-WinterX)+FMath::Square(P.y-WinterY+30.)<230.*230. && V.Knows(TEXT("mu_winter"))) Wanted=TEXT("mu_winter");
    else if(Wx.Night()>.5) Wanted=TEXT("mu_night");
    else if(Family==Kind::Car) Wanted=TEXT("mu_drive");
    if(Game.stadion.open && Stadion::Bowl(P.x,P.y) && P.z<45. && !Contest.Active()) Wanted=TEXT("mu_stil");      // in the stadium the stand sings and the band plays: no second music (there is no such piece)
    const FName Next(Wanted);
    if(Next!=G.Next) { G.Next=Next; G.Steady=0.; }
    G.Steady+=Dt;
    // A short walk between two rides keeps the music of the ride.
    const bool Urgent=G.Track.IsNone() || G.Next==FName(TEXT("mu_stil")) || G.Next==FName(TEXT("mu_hero")) || Contest.Active() || G.Track==FName(TEXT("mu_hero"));
    if(G.Track!=G.Next && G.Steady>(Urgent?.25:Riding?1.5:6.)) G.Track=G.Next;
    if(!bFilm) V.Music(G.Track);
    double Trunk=0.; const FVector2D Circus=ParadeSpot(8.,0.,Trunk);                         // the parade of the circus has the organ with it
    V.Organ(TEXT("mu_fair"),P.z<60.?FMath::Max(1.2-Near(Park::HorseX,Park::HorseY)/170.,Game.kerst.now.what==Yule::Wonder::Circus?1.25-Near(Circus.X,Circus.Y)/95.:0.):0.);

    if(!bFilm) V.Moot(About::Film);           // he skipped the rest
    if(!Contest.Active()) V.Moot(About::Race);
    Need.bMap|=bMap; Need.bShop|=bGarage;      // nobody has to tell him where these are
    if(bGarage && More) V.Once(TEXT("garage_open"),4.);
    if(Menu) { Need.bMenu=true; return; }
    // Back in the game: what was said about the menu is over, and what changed meanwhile is no news.
    const bool Back=Need.bMenu;
    if(Back) {
        Need.bMenu=false;
        V.Moot(About::Menu);
        V.Settle(8.);
        G.Sky=Wx.now; G.Part=Wx.Part(); G.Toast=Game.toast; G.ToastTime=Game.toastTime; G.Show=Game.show;
        G.Idle=0.;
    }
    G.Played+=Dt;

    // The rocket: she counts down with him, one number at a time. It flies by itself every few
    // minutes as well, and then she only counts for somebody who wants to hear more.
    if(Spaceport& S=Game.space; S.aboard || (Near(RocketX,RocketY)<760. && (S.pressed || LaunchCam>=0. || (More && Near(RocketX,RocketY)<260.)))) {
        if(S.stage==Spaceport::Counting && S.clock<=10.2) {
            const int Left=FMath::CeilToInt(S.clock-.1);
            if(Left>=1 && Left<G.Count) { G.Count=Left; V.Say(FName(*FString::Printf(TEXT("count_%d"),Left)),.1,.3); }
        } else if(S.stage==Spaceport::Counting) {
            G.Count=11;
            if(S.aboard && !G.bBoarded) V.Say(TEXT("rocket_aboard"),240.,2.);
        } else if(S.stage==Spaceport::Rising && G.Count<11) { G.Count=11; V.Say(TEXT("count_0"),.1,1.); }
        if(S.aboard && S.stage==Spaceport::Rising && S.height>520.) V.Say(TEXT("rocket_high"),40.,2.);
        if(S.events&Spaceport::Hatch) V.Say(TEXT("rocket_jump"),20.,3.);
        else if(S.stage==Spaceport::Landing && !S.aboard && S.clock>2. && S.clock<3.) V.Say(TEXT("rocket_back"),240.,3.);
    } else G.Count=11;
    G.bBoarded=Game.space.aboard;
    // The rest of the trip to space: the suit, the button, the station, floating, and the way home.
    // She explains the suit and the button when he stands there for a while without using them.
    if(Spaceport& S=Game.space; S.Busy() || Near(RocketX,RocketY)<420.) {
        const bool Suits=S.AtSuit(Game) && !S.suit, Knob=S.AtButton(Game) && S.stage==Spaceport::Waiting;
        Need.Desk=Suits || Knob?Need.Desk+Dt:0.;
        const bool Waits=Need.Desk>(More?1.5:5.);
        if((S.events&Spaceport::Suited) && S.suit) V.Say(TEXT("space_suited"),120.,2.);
        else if(Suits && Waits) V.Say(TEXT("space_suit"),300.,4.);
        else if(Knob && Waits) V.Say(TEXT("space_button"),120.,4.);
        if((S.events&Spaceport::Button) && !S.aboard) V.Say(TEXT("space_lift"),60.,2.);
        if(S.aboard && S.bail && S.stage==Spaceport::Rising && S.height<Spaceport::Low) V.Say(TEXT("space_wait"),60.,1.);
        if(S.events&Spaceport::Orbiting) V.Say(TEXT("space_orbit"),60.,1.);
        if(S.trip==Spaceport::Floating) {
            if(S.tripClock>6.) V.Say(TEXT("space_float"),600.,6.);
            if(S.tripClock>18.) V.Say(TEXT("space_stars"),600.,8.);
            // In the story professor Pluis has told him this already.
            if(S.tripClock>12. && !Game.ruimte.rides && !Game.ruimte.walks && Game.ruimte.AtDoor(P) && !(Task && Task->what==Do::Rocket)) V.Say(TEXT("space_home"),150.,4.);
            if(FVector(P.x-Spaceport::StationX,P.y-Spaceport::StationY,P.z-Spaceport::StationZ).Size()>Spaceport::Roam) V.Say(TEXT("space_far"),40.,2.);
        }
        if(S.events&Spaceport::Parachutes) V.Say(TEXT("space_chutes"),60.,1.);
        if(S.events&Spaceport::Landed) V.Say(TEXT("space_landed"),60.,1.);
    }
    Game.space.events=0;
    // The railway: waiting on a platform, getting in, driving, and the name of every station on the way.
    {
        Railway& R=Game.rail;
        // In the cab, and the train does not move: then he may like to know how.
        const bool Waits=R.cab && R.aboard>=0 && FMath::Abs(R.trains[size_t(R.aboard)].speed)<.5;
        Need.Cab=Waits?Need.Cab+Dt:0.;
        if(Need.Cab>(More?1.5:8.)) V.Once(TEXT("rail_cab"),3.);
        if(R.aboard>=0) {
            if((R.events&Railway::Boarded) && !R.cab) V.Say(TEXT("rail_board"),120.,2.);
            if((R.events&Railway::Arriving) && R.next>=0 && R.next<StationCount)
                V.Say(FName(*(FString(TEXT("rail_st_"))+UTF8_TO_TCHAR(Stations()[R.next].id))),30.,1.);
            if(R.events&Railway::NiceStop) V.Say(TEXT("rail_nicestop"),90.,1.);
        } else if(Game.active==Foot && StationNear(P.x,P.y,P.z,1.)>=0) {
            if(R.events&Railway::Hurried) V.Say(TEXT("rail_hurry"),40.,1.);
            else V.Say(TEXT("rail_wait"),400.,8.);
        }
        if(R.events&(Railway::Hopped|Railway::Tossed)) V.Say(TEXT("rail_track"),60.,1.);
        R.events=0;
    }

    // Hello, and how to get into something.
    // In a race, or while one of his friends is talking, she keeps quiet.
    if(Lore.WordsTime>0. || Contest.Active()) return;
    if(G.Played>1. && !bStory) V.Once(TEXT("welcome"),30.);
    if(Riding) G.bRode=true;
    if(!Knows && G.Played>(More?12.:30.) && !G.bRode && !Game.Swimming()) Explain(TEXT("enter"));
    // In the water: which button dives, if he stays up there.
    Need.Swum=Game.Swimming()?Need.Swum+Dt:0.;
    Need.bDived|=Game.Under()>.8;
    if(!Need.bDived && Need.Swum>(More?2.:Task && Task->what==Do::Dive?6.:14.)) Explain(TEXT("swim"),5.);
    if(Ocean.bUnder && Game.Under()>2.5) V.Say(Any(TEXT("duiken"),3),240.,3.,true);
    // The arrows, unless somebody told him about them.
    if(!Knows && Scout.on && G.Played>(More?20.:40.) && !V.Said(TEXT("q_welkom_0")) && !V.Said(TEXT("kaart_weg"))) V.Once(TEXT("pijlen"),6.);

    // Another ride. What she was telling about the last one is no use any more. The flying car
    // stays the same ride, whatever it turns into.
    if((G.Ride==Foot)!=(Game.active==Foot) || G.Model!=Game.model[Game.active] || (G.Ride!=Game.active && !Type.shifts)) {
        G.Flown=G.Stuck=0.;
        Need.Seated=0.; Need.bTold=false;
        V.Moot(About::Ride);
    }
    G.Ride=Game.active; G.Model=Game.model[Game.active];
    if(Riding) {
        Need.Seated+=Dt;
        // Once he has moved something of this sort, or has flown it, he knows how.
        const bool Wings=Family==Kind::Plane || Family==Kind::Heli || Type.shifts;
        const uint32 Sort=Type.shifts?1u:1u<<int(Family);
        if(Wings?Game.airborne && Need.Seated>1.5:Speed>4.) Need.Able|=Sort;
        const auto How=[&] {
            if(Type.trick==Trick::Gift) return V.Once(TEXT("slee_uitleg"));
            if(Type.shifts) return Explain(TEXT("vliegauto"));
            switch(Family) {
            case Kind::Car: return Explain(TEXT("drive"));
            case Kind::Plane: return Explain(TEXT("fly"));
            case Kind::Heli: return Type.drive.top>20. && Explain(TEXT("heli"));      // the balloon rises by itself
            case Kind::Boat: return V.Once(TEXT("boat"));
            default: return false;
            }
        };
        if(More && !Need.bTold && Need.Seated>1.5) {
            Need.bTold=true;
            if(Game.yards.Claims(Game)) {}
            else if((Need.Able&Sort) || !How()) V.Say(RideLine(Type,Game.ServiceOf(Type)),120.,2.);
        }
        // He sits there and nothing happens. In a plane that is already rolling nothing has to be said either.
        const double Wait=Type.shifts?20.:Knows && Family==Kind::Car?25.:8.;
        if(!(Need.Able&Sort) && !Game.yards.Claims(Game) && Need.Seated>Wait && (Speed<6. || Need.Seated>Wait+20.)) How();
    }
    // The car that is everything at once.
    if(Riding && Type.trick==Trick::Gift) { if(Game.airborne && P.z>8.) V.Once(TEXT("slee_lucht"),4.); }
    else if(Riding && Type.shifts) {
        if(Family==Kind::Heli && Game.airborne && P.z>8.) V.Once(TEXT("vliegauto_lucht"),4.);
        else if(Family==Kind::Boat) V.Once(TEXT("vliegauto_water"),4.);
    }
    // Pushing against something without getting anywhere.
    const bool Quiet=V.Silence()>9. && Game.call.stage==0;
    if(Riding && Family==Kind::Car) {
        G.Driven+=Dt;
        G.Stuck=Speed<1.2 && Game.motion.throttle>.5 && !Game.airborne && !Game.yards.Busy()?G.Stuck+Dt:0.;
        if(G.Stuck>4. && !(bPad && bank::Sony())) V.Say(Button(TEXT("reset")),600.,4.);
    }
    if(Riding && Family==Kind::Plane) {
        G.Flown=Game.airborne?G.Flown+Dt:G.Flown;
        if(More && Game.airborne && G.Flown>22. && Quiet && P.z-Game.Floor(P.x,P.y,P.z)>70.) V.Once(TEXT("chute"),6.);
        if(!Game.airborne && G.Flown>9.) {
            G.Flown=0.;
            if(Speed<45.) V.Say(TEXT("landed"),90.,4.);
        }
    }
    // Ideas that come up while he plays, each one once. Only for who wants to hear more.
    if(More && Quiet) {
        if(Riding && Family==Kind::Car && G.Driven>60. && Speed>12.) Explain(TEXT("turbo"));
        // He drives with the keys and has not found out that the mouse can do it too.
        if(Riding && !bPad && !bMoused && G.Driven>150. && Speed>6.) V.Once(TEXT("mouse_key"),6.);
        if(G.Played>300. && Need.bShop) Explain(TEXT("sky"),8.);
    }
    // Standing about with nothing to do: one idea, and then she waits until he has been somewhere.
    G.Idle=!Riding && Speed<.3 && !Game.airborne && !Game.Hauled() && !Game.space.Busy()?G.Idle+Dt:0.;
    if(G.Idle<=0.) Need.bTipped=false;
    if(!Need.bTipped && Quiet && G.Idle>(More?45.:75.)) {
        // In the middle of a task she says once more what it was. What a friend will tell him, waits until he is there.
        if(Task) {
            if(Task->what!=Do::Talk) Need.bTipped=V.Say(FName(*FString::Printf(TEXT("q_%s_%d"),UTF8_TO_TCHAR(Quests()[size_t(Saga.quest)].id),Saga.goal)),120.,4.);
        } else if(!Need.bMap && Explain(TEXT("map"),4.)) Need.bTipped=true;
        else if(!Need.bShop && Explain(TEXT("garage"),4.)) Need.bTipped=true;
        else if(More && V.Say(TEXT("idle"),600.,4.)) Need.bTipped=true;
    }

    // What just happened.
    if(Game.toastTime>G.ToastTime+.5 || (Game.toast!=G.Toast && Game.toastTime>0.)) {
        switch(Game.toast) {
        case Toast::Star:
            if(Game.stars==10) V.Say(TEXT("stars_10"),1.e9,8.);
            else if(Game.stars==25) V.Say(TEXT("stars_25"),1.e9,8.);
            else if(Game.stars==50) V.Say(TEXT("stars_50"),1.e9,8.);
            else if(Game.stars%4==0) V.Say(Any(TEXT("praise"),4),40.,3.,true);
            break;
        case Toast::AllStars: V.Say(TEXT("stars_all"),1.e9,20.); break;
        case Toast::Ring: if(Game.toastValue==6) V.Say(Any(TEXT("praise"),4),40.,3.,true); break;
        case Toast::Strike: V.Say(TEXT("strike"),30.,4.); break;
        case Toast::Smash: if(Game.toastValue>=3) V.Say(Any(TEXT("smash"),2),50.,3.,true); break;
        case Toast::Goal: V.Say(TEXT("goal"),20.,5.); break;
        case Toast::Fire: V.Say(Any(TEXT("praise"),4),20.,4.); break;
        case Toast::Boom: V.Say(Surface(P.x,P.y)<.05?FName(TEXT("boom_water")):Any(TEXT("boom"),4),6.,3.); break;
        case Toast::Fresh: V.Say(Any(TEXT("fresh"),3),6.,5.); break;
        case Toast::Skydive: V.Say(TEXT("skydive"),120.,4.); break;
        case Toast::Landed: V.Say(Any(TEXT("praise"),4),30.,3.); break;
        case Toast::Rainbow: V.Say(TEXT("sky_rainbow"),120.,6.); break;
        default: break;
        }
    }
    G.Toast=Game.toast; G.ToastTime=Game.toastTime;

    // Bumps, beeps and barrels.
    for(const Happening& E:Game.crash.events) {
        if(E.type==Happening::Beep && E.mine && G.Fuse<=0.) V.Say(Any(TEXT("fuse"),2),20.,1.);
        if(E.type==Happening::Crunch && E.mine && E.power>15.) V.Say(Any(TEXT("crash"),3),30.,1.5,true);
        if(E.type==Happening::Blast) {
            G.Bangs=G.Bang>0.?G.Bangs+1:1; G.Bang=2.5;
            if(G.Bangs==4) V.Say(TEXT("chain_1"),40.,5.);
        }
    }
    G.Fuse=Game.crash.fuse; G.Bang-=Dt;
    if(More && Riding && Game.crash.Wear()>.5 && Game.crash.fuse<=0. && Quiet) V.Once(TEXT("smoke_1"),4.);
    if(Quiet && G.Played>20. && !V.Said(TEXT("barrels_1")))
        for(const island::Prop& Item:Game.props) if(Item.kind==Toy::Fuel && FMath::Abs(Item.x-P.x)+FMath::Abs(Item.y-P.y)<60.) { V.Once(TEXT("barrels_1"),4.); break; }

    // The control room: a new call, getting there, the second leg, and the thanks.
    const Call& Job=Game.call;
    if(Job.stage!=G.CallStage || Job.story!=G.CallStory) {
        const auto Numbered=[](const TCHAR* Stem,int Index) { return FName(*FString::Printf(TEXT("%s_%02d"),Stem,Index)); };
        // The stage goes back to 1 whenever he drives a little away from it: that is no new call.
        const bool Over=Job.stage==0 || Job.stage==4, Fresh=!Over && Job.story>=0 && (G.CallStage==0 || G.CallStage==4 || Job.story!=G.CallStory);
        if(Over || Fresh) V.Moot(About::Call);
        if(Fresh) V.Say(Numbered(TEXT("call"),Job.story),5.,8.);
        else if(Job.stage==2) V.Say(TEXT("call_there"),45.,3.);
        else if(Job.stage==3) V.Say(TEXT("call_bring"),45.,4.);
        else if(Job.stage==4 || (Job.stage==0 && G.CallStage>0 && G.CallStage<4 && Game.toast==Toast::Rescue)) {
            if(G.CallStory>=0) V.Say(Numbered(TEXT("done"),G.CallStory),5.,10.);
            if(Job.medals>=3) V.Say(TEXT("call_medal_3"),200.,8.);
        }
        G.CallStage=Job.stage;
        if(Job.story>=0) G.CallStory=Job.story;
    }

    // Jumps, splashes, races and the tow.
    if(Family==Kind::Car && Riding) {
        if(Game.airborne) G.Air=FMath::Max(G.Air,Game.airTime);
        else {
            if(G.Air>1.7) V.Say(Any(TEXT("jump"),3),30.,3.,true);
            G.Air=0.;
        }
    } else G.Air=0.;
    if(Game.splash>0. && G.Splash<=0.) V.Say(Any(TEXT("splash"),2),45.,4.);
    G.Splash=Game.splash;
    if(Game.show>G.Show+.5) {
        if(Game.personalBest) V.Say(TEXT("record"),15.,5.);
        else if(Game.result!=Jump) V.Say(TEXT("finish"),25.,4.);
    }
    G.Show=Game.show;
    if(Game.delivered>G.Delivered) V.Say(TEXT("tow"),60.,6.);
    G.Delivered=Game.delivered;
    if((Game.celebration>G.Party+1. || Heavens.Launched>G.Launched+2) && Wx.Night()>.3) V.Say(TEXT("fireworks"),150.,4.);
    G.Party=Game.celebration;
    if(V.Silence()>3.) G.Launched=Heavens.Launched;

    // The sky.
    if(Wx.now!=G.Sky) {
        G.Sky=Wx.now;
        const TCHAR* Skies[]={TEXT("sky_sunny"),TEXT("sky_cloudy"),TEXT("sky_rain"),TEXT("sky_storm"),TEXT("sky_mist")};
        if(G.Played>3. && int(Wx.now)<5) V.Say(Skies[int(Wx.now)],25.,5.);
    }
    if(Wx.Part()!=G.Part) {
        G.Part=Wx.Part();
        const TCHAR* Parts[]={TEXT("day_morning"),TEXT("day_noon"),TEXT("day_evening"),TEXT("day_night")};
        if(G.Played>3. && int(G.Part)<4) V.Say(Parts[int(G.Part)],40.,5.);
    }

    // Where he is. Each place is named when he arrives, and not again for a good while.
    int Here=-1;
    const auto Oval=[&](double X,double Y,double Rx,double Ry) { return FMath::Square((P.x-X)/Rx)+FMath::Square((P.y-Y)/Ry)<1.; };
    const double Above=P.z-Game.Floor(P.x,P.y,P.z);
    // The country itself says what it is: snow, the mountain road, one of the woods.
    const auto Snow=[](const Pose& p) { return shape::Part(shape::Biome::Snow,p.x,p.y)>.8 && p.z>40.; };
    const auto Mountain=[](const Pose& p) { double Away=0.,Z=0.,Along=0.; int Which=-1;
        return RoadNear(p.x,p.y,16.,Away,Z,Which,Along) && !std::strcmp(CountryRoads()[size_t(Which)].id,"pas"); };
    const auto Woods=[](const Pose& p) { return shape::Part(shape::Biome::Wood,p.x,p.y)+shape::Part(shape::Biome::Pine,p.x,p.y)+shape::Part(shape::Biome::Giants,p.x,p.y)>.9; };
    static const TCHAR* Places[]={TEXT("place_fair"),TEXT("place_harbour"),TEXT("place_airport"),TEXT("place_stadium"),
        TEXT("place_bridge"),TEXT("place_city"),TEXT("place_mountain"),TEXT("place_lake"),TEXT("place_beach"),TEXT("place_farm"),
        TEXT("place_island"),TEXT("place_circuit"),TEXT("place_castle"),TEXT("place_snow"),TEXT("place_village"),TEXT("place_forest"),
        TEXT("place_rocket"),TEXT("place_port"),TEXT("place_oldtown"),TEXT("place_west"),TEXT("place_winter"),TEXT("place_boom")};
    if(Above<25.) {
        if(Near(-601.,105.)<80.) Here=0;
        else if(Near(RocketX-150.,RocketY)<230.) Here=16;
        else if(Oval(PortEdge+70.,PortY,95.,225.)) Here=17;
        else if(Oval(TownX,TownY,165.,150.)) Here=18;
        else if(Oval(WestX,WestY,135.,90.)) Here=19;
        else if(Near(WinterX,WinterY-30.)<135. && FMath::Abs(P.z-WinterHigh)<30.) Here=20;
        else if(Oval(BoomX,BoomY,62.,122.)) Here=21;
        else if(Near(PierX,150.)<70.) Here=1;
        else if(Near(-190.,-10.)<110. || Near(JumboX,JumboY)<90.) Here=2;
        else if(Near(PitchX,0.)<125.) Here=3;
        else if((P.x>EastBridgeStart+40. && P.x<EastBridgeEnd-40. && FMath::Abs(P.y+90.)<12.) ||
                (P.x>-640. && P.x<-180. && FMath::Abs(P.y-242.)<9.)) Here=4;
        else if(wijk::Amid(P.x,P.y)>.7) Here=5;
        else if(Snow(P)) Here=13;
        else if(P.z>30. && Mountain(P)) Here=6;
        else if(Oval(Lakes[0].x,Lakes[0].y,Lakes[0].rx+60.,Lakes[0].ry+60.) || Oval(Lakes[1].x,Lakes[1].y,Lakes[1].rx+60.,Lakes[1].ry+60.)) Here=7;
        else if(Near(BeachX,BeachY)<170.) Here=8;
        else if(Oval(FarmX,FarmY,250.,160.)) Here=9;
        else if(Near(TreasureX,TreasureY)<190. || Near(VolcanoX,VolcanoY)<330.) Here=10;
        else if(Oval(CircuitX,CircuitY,390.,235.)) Here=11;
        else if(Near(CastleX,CastleY)<150.) Here=12;
        else if(Near(VillageX,VillageY)<130.) Here=14;
        else if(Woods(P)) Here=15;
    }
    if(Here!=G.Place) {
        G.Place=Here;
        if(Here>=0 && G.Played>14. && !Back) V.Say(Places[Here],300.,4.);
    }
}
