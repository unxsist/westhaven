// What the story puts on the screen: who speaks, what he is asked to do and which way it is, his
// level, everything he wins, the race, and the words under the opening film.
#include "IslandPaint.h"
#include "IslandSamenGame.h"
#include "IslandBlokShow.h"

using namespace island;

namespace
{
FString Text(const char* Words) { return FString(UTF8_TO_TCHAR(Words)); }
double Bump(double Age,double Life) { return FMath::Sin(PI*FMath::Clamp(Age/Life,0.,1.)); }
enum EStory : uint32 { SWho=60, SLevel, SCard, SPress, SBanner, SPlace };
// The picture that goes with a goal.
Dash::Part Errand(const Goal& G)
{
    switch(G.what) {
    case Do::Talk: return Dash::Play::Speech;
    case Do::Race: return Dash::Play::Flag;
    case Do::Rings: return Dash::Play::Hoop;
    case Do::Gather: return G.a?Dash::Play::Chest:Dash::Play::Coin;
    case Do::Dive: return Dash::Play::Diver;
    case Do::Swim: return Dash::Play::Swimmer;
    case Do::OnWater: return Dash::Play::Boat;
    case Do::Smash: return Dash::Play::Boom;
    case Do::Leap: return Dash::Play::Car;
    case Do::Climb: return Dash::Play::Plane;
    case Do::Drop: return Dash::Play::Glide;
    case Do::Rescue: return G.a==int(Service::Fire)?Dash::Play::Flame:Dash::Play::Siren;
    case Do::Follow: return Dash::Play::Dolphin;
    case Do::Rocket: case Do::Orbit: return Dash::Play::Rocket;
    case Do::Drive: return Dash::Play::Train;
    case Do::Party: return Dash::Play::Fireworks;
    case Do::Board: return G.ride?FCStringAnsi::Strcmp(G.ride,"Vliegauto")?Dash::Play::Siren:Dash::Play::Rocket:Family(Kind(G.a));
    default: return Dash::Play::Pin;
    }
}
}

void FSketch::Tale()
{
    auto& L=Pawn->Lore;
    const auto& Q=Pawn->Saga;
    const auto& G=Pawn->Game;
    const bool Racing=Pawn->Contest.Active();
    const FLinearColor Lost(.10f,.17f,.36f,.95f);
    // ---- Who he is: his shield with the level, his name, and how far it is to the next one. It steps aside while he goes.
    const double Here=glass::Slide(glass::Id(SWho),Pawn->bStory && !Racing && !G.toybox.open && (bCalm || L.EarnAge<3.4 || L.LevelAge<4.)?1.:0.,9.);
    if(Here>.01) {
        const int Level=Saga::LevelAt(int(L.Shown+.5));
        const double Low=Saga::PointsFor(Level), High=Saga::PointsFor(Level+1), Full=FMath::Clamp((L.Shown-Low)/FMath::Max(1.,High-Low),0.,1.);
        const double Pop=Bump(L.LevelAge,.5)*.35+Bump(L.EarnAge,.35)*.12, In=-340.*(1.-Here);
        Card(158.+In,50.,248.,62.,Glass,31.);
        const FString Name=Q.look.name.empty()?FString(TEXT("Westhaven")):Text(Q.look.name.c_str());
        Label(Name,98.+In,38.,21.,White,false,170.,-1);
        Bar(180.+In,62.,166.,16.,Full,L.EarnAge<1.2?White:Lemon);
        const double D=88.*(1.+Pop);
        if(L.LevelAge<1.2) Stamp(Dash::Rays,50.+In,50.,260.*Bump(L.LevelAge,1.2),260.*Bump(L.LevelAge,1.2),Ink(0xffe15a),Now*40.);
        Mark(Dash::Play::Shield,50.+In,50.,D,D,Pop*20.);
        Label(FString::FromInt(Level),48.+In,47.,33.*(1.+Pop),White,true,46.);
        if(L.EarnAge<2.2) {
            const double Up=FMath::Min(1.,L.EarnAge/.5), Gone=FMath::Clamp((2.2-L.EarnAge)/.4,0.,1.);
            Shout(FString::Printf(TEXT("+%d"),L.Earned),290.+18.*Up+In,48.,32.*(1.+.2*Bump(L.EarnAge,.3)),Faded(Lemon,Gone),130.,-1);
        }
        // The six pieces of the Golden Star.
        const int Found=Q.Stars();
        Card(126.+In,104.,184.,36.,Glass,18.);
        for(int i=0;i<StarPieces;i++) {
            const double X=50.+i*30.+In;
            if(i<Found) Mark(Dash::Play::Star,X,102.5,33.,33.,0.); else Stamp(Dash::Outline,X,102.,26.,26.,Lost);
        }
    }
    // ---- The task, with the way to go. Full of words when it is new or when he stands still; on the way there only who, what and where.
    const Goal* Task=Pawn->bStory?Q.Now():nullptr;
    const bool Alarm=G.call.stage>0 && G.call.stage<4 && G.call.story>=0;
    FVector At; double Reach=0.;
    const bool Led=Pawn->LedTo(At,Reach);
    // Not while he is in a ride of the fair or on a toy of the meadow: those have their own ribbon, clock or splashes in that place, and lay behind the card.
    if(!Racing && !Alarm && !G.space.Busy() && !OnDuty() && !G.romp.In() && !G.fair.Busy() && !G.spel.busy && (Task || L.bPin || Led)) {
        const bool Own=L.bPin;
        const double Pop=Bump(L.CardAge,.4), Y=56.-110.*FMath::Square(FMath::Max(0.,1.-L.CardAge*4.));
        const int Offer=Q.Next();
        FString Line,Title; Who Friend2=Who::None;
        Dash::Part Pic=Dash::Play::Pin;
        if(Own) { Line=L.PinName.IsEmpty()?FString(TEXT("Jouw plek")):L.PinName; Title=TEXT("Volg de pijlen"); }
        else if(Task) {
            const Quest& Job=Quests()[Q.quest];
            Line=Text(Task->task); Title=Text(Job.title); Friend2=Job.giver; Pic=Errand(*Task);
        } else {
            // Nothing to do right now: whoever has the next piece of the story waits for him.
            const int Wish=Q.wish>=0?Q.wish:Offer;
            if(Wish>=0) { const Quest& Job=Quests()[Wish]; Friend2=Job.giver; Title=Text(Job.title); Line=TEXT("Ga naar ")+Text(FriendOf(Job.giver).name); Pic=Dash::Play::Speech; }
        }
        const bool Way=Pawn->Scout.on && !Pawn->Scout.there;
        const double Full=glass::Slide(glass::Id(SCard),bCalm || L.CardAge<6. || !Way?1.:0.,7.), Say=FMath::Clamp((Full-.7)/.3,0.,1.);
        const double Said=FMath::Max(Length(Line,22.),Length(Title.ToUpper(),13.));
        const double Room=FMath::Clamp(Said+8.,170.,372.), Wide=(FMath::Lerp(206.,Room+(Way?238.:136.),Full))*(1.+.05*Pop), Left=X0-Wide*.5, Right=X0+Wide*.5;
        if(L.CardAge<1.6) Plate(X0,Y,Wide+9.,87.,Faded(Lemon,FMath::Min(1.,(1.6-L.CardAge)*3.)),32.);
        Card(X0,Y,Wide,78.,Glass,30.);
        if(Friend2!=Who::None) { Face(Friend2,Left+46.,Y,78.,Ink(0xffc27a)); Mark(Pic,Left+86.,Y+22.,50.,50.,Beat*4.); }
        else { Coin(Left+46.,Y,82.,White); Coin(Left+46.,Y,74.,Own?Coral:Blue); Mark(Pic,Left+46.,Y-3.,66.,66.,Beat*4.); }
        if(Say>0.) {
            Label(Title.ToUpper(),Left+118.,Y-17.,13.,Faded(Mint,Say),false,Room,-1);
            Label(Line,Left+118.,Y+8.,22.,Faded(White,Say),false,Room,-1);
        }
        // How much of it is done already hangs below it.
        if(Task && !Own) {
            const int Parts=int(Q.got.size());
            int Done=0; for(uint8 Each:Q.got) Done+=Each;
            if((Task->what==Do::Rings || Task->what==Do::Gather) && Parts>1) {
                const double Gap=FMath::Min(28.,330./Parts), Long=Parts*Gap+18.;
                Card(X0,Y+50.,Long,30.,Glass,15.);
                for(int i=0;i<Parts;i++) {
                    const double X=X0+(i-(Parts-1)*.5)*Gap, D=Gap*.62*(i==Done-1 && L.GotAge<.5?1.+Bump(L.GotAge,.5):1.);
                    if(i<Done) Mark(Task->what==Do::Rings?Dash::Play::Hoop:Pic,X,Y+49.,D*1.5,D*1.5); else Disc(X,Y+50.,D*.8,Lost);
                }
            } else if(Task->what==Do::Smash || (Task->what==Do::Rescue && Task->b>1)) {
                const int Need=Task->what==Do::Smash?Task->a:Task->b;
                Card(X0,Y+50.,250.,32.,Glass,16.); Bar(X0-28.,Y+50.,170.,16.,double(Q.count+Q.others)/FMath::Max(1,Need),Lemon);
                Label(FString::Printf(TEXT("%d/%d"),FMath::Min(Q.count+Q.others,Need),Need),X0+90.,Y+50.,17.,White,true,50.);
            }
        }
        if(Way) {
            // The next turn when he drives the right way, otherwise simply the direction.
            const auto& Scout=Pawn->Scout;
            const double X=Right-48.;
            const double Aim=FMath::RadiansToDegrees(Wrap(Pawn->WayHeading()-Pawn->ViewYaw))-90.;
            const bool Bend=Scout.route.roads && G.Driving() && Scout.turnIn>0. && Scout.turnIn<170. && FMath::Abs(Aim+90.)<26.;
            const double Metres=Bend?Scout.turnIn:Scout.left;
            if(Bend) {
                // Up, and then off to one side.
                const double Dir=Scout.turn>0.?1.:-1., Hop=2.5+2.5*FMath::Sin(Now*6.);
                Pointer(X,Y-7.,66.,0.,Metres,Coral);
                Coin(X,Y-7.,66.,Coral);
                Stroke({{X-Dir*11.,Y+13.},{X-Dir*11.,Y-10.},{X+Dir*(4.+Hop*.5),Y-10.}},10.,White); Stamp(Dash::Next,X+Dir*(12.+Hop*.5),Y-10.,34.,34.,White,Dir>0.?0.:180.);
            } else Pointer(X,Y-7.,66.,Aim,Metres,Blue);
        }
    }
    // ---- Standing in a blue ring.
    if(L.Dwelling>=0 && L.CircleJob.IsValidIndex(L.Dwelling)) {
        const Quest& Job=Quests()[L.CircleJob[L.Dwelling]];
        const double Y=H*.5+110.;
        Card(X0,Y,420.,92.,Glass,34.);
        Mark(Dash::Play::Gift,X0-164.,Y-8.,104.,104.,Beat*6.);
        Label(Text(Job.title).ToUpper(),X0+34.,Y-16.,26.,Lemon,true,280.);
        Bar(X0+34.,Y+18.,276.,20.,L.Dwell,Mint);
    }
    // ---- In the water: up and down.
    if(G.Swimming() && L.WordsTime<=0.) {
        const bool Below=G.Under()>.35; const double Lift=Pawn->BlokShow->Ruimte();
        const auto Go=[&](const TCHAR* Button,Dash::Part Picture,double X,FLinearColor Tone,double Turn,bool Rat) {
            Card(X,H-60.-Lift,206.,62.,Tone,31.); Key(Button,X-90.+KeyWide(Button,38.)*.5,H-61.-Lift,38.); Mark(Picture,X+(Rat?20.:44.),H-74.-Lift+Beat*2.,96.,88.,Turn); if(Rat && Lift<1.) Mark(Dash::Play::MouseRight,X+80.,H-62.,36.,46.);
        };
        if(Below) Go(Pad?TEXT("A"):TEXT("Spatie"),Dash::Play::Swimmer,X0-112.,White,-12.,false);
        Go(Pad?TEXT("B"):TEXT("C"),Dash::Play::Diver,X0+(Below?112.:0.),Lemon,18.,!Pad);
    }
    // ---- Somebody in the street who says hello.
    if(const auto& Chat=Pawn->SmallLife.Chat; Chat.Who>=0 && Pawn->Folk.IsValidIndex(Chat.Who)) {
        const auto& F=Pawn->Folk[Chat.Who];
        const FVector Seen=Hud->Project(Pawn->AanM(FVector(F.Spot.X,F.Spot.Y,F.Height+(Chat.bHappy?1.6:2.1)),AIslandPilot::OfShip(F.Spot.X,F.Spot.Y,F.Height))*100.);
        if(Seen.Z>0.) {
            const double Pop=FMath::Min(1.,Chat.Age*6.)*FMath::Clamp((Chat.Life-Chat.Age)*5.,0.,1.), Rise=1.+.18*FMath::Sin(PI*FMath::Min(1.,Chat.Age*4.));
            const double Tall=22.*Rise, Wide=(Length(Chat.Words,Tall,true)+38.)*Pop, High=44.*Rise*Pop;
            const double X=FMath::Clamp(Seen.X/S,Wide*.5+12.,W-Wide*.5-12.), Y=FMath::Clamp(Seen.Y/S-38.,150.,H-220.);
            if(Pop>.05) {
                Soft(X,Y,Wide,High,20.); Stamp(Dash::Tail,FMath::Clamp(Seen.X/S,X-Wide*.5+24.,X+Wide*.5-24.),Y+High*.5+8.,24.*Pop,20.*Pop,White); Plate(X,Y,Wide,High,White,20.);
                if(Pop>.3) Label(Chat.Words,X,Y,Tall*Pop,Navy,true,Wide-18.*Pop);      // the words grow along: never an empty balloon
            }
        }
    }
    // ---- Who is speaking: a balloon beside a large face.
    if(L.WordsTime>0. && !L.Words.IsEmpty()) {
        const double Age=L.WordsLife-L.WordsTime, T=FMath::Clamp(Age*4.,0.,1.), In=1.-FMath::Pow(1.-T,3.);
        const auto Lines=Wrapped(L.Words,23.,600.);
        double Longest=0.; for(const FString& Each:Lines) Longest=FMath::Max(Longest,Length(Each,23.));
        const double High=FMath::Max(92.,40.+Lines.Num()*31.), Wide=FMath::Clamp(Longest+60.,240.,664.), Y=H-26.-High*.5+190.*(1.-In), All=Wide+150., Left=X0-All*.5;
        const double Bx=Left+150.+Wide*.5;
        Soft(Bx,Y,Wide,High,30.,In); Stamp(Dash::Tail,Left+144.,Y+4.,30.,30.,White,90.); Plate(Bx,Y,Wide,High,White,30.);
        const double Talk=1.+.045*FMath::Abs(FMath::Sin(Now*11.))*(FMath::Sin(Now*2.3)>-.4?1.:0.);
        if(L.Speaker!=Who::None) {
            Face(L.Speaker,Left+66.,Y-6.,134.*Talk,Ink(0xffc27a));
            const FString Name=Text(FriendOf(L.Speaker).name);
            const double Tag=Length(Name,17.)+34.;
            Card(Left+66.,Y+58.,Tag,32.,Blue,16.); Label(Name,Left+66.,Y+57.5,17.,White);
        } else Mark(Dash::Play::Speech,Left+66.,Y,118.*Talk,104.,Beat*3.);
        for(int i=0;i<Lines.Num();i++) Label(Lines[i],Left+180.,Y+(i-(Lines.Num()-1)*.5)*31.,23.,Navy,false,Wide-50.,-1);
    }
    // ---- The big moments, one after the other.
    if(L.Banners.Num()) {
        const auto& B=L.Banners[0];
        const double In=FMath::Min(1.,B.Age*3.4), Out=FMath::Clamp((B.Life-B.Age)*3.5,0.,1.), K=(In<1.?.4+.6*(1.-FMath::Pow(1.-In,3.))+.20*FMath::Sin(PI*In):1.)*(.75+.25*Out), A=Out;
        const bool Small=B.Kind>=3;          // 5: the story, 6: winter, with Value 0 when it is off
        const double Y=Small?176.:222.;
        const FLinearColor Clear(1.f,1.f,1.f,float(A));
        static uint32 Thrown=0;
        if(const uint32 Which=GetTypeHash(B.Title)*7u+uint32(B.Kind)*31u+uint32(B.Value); Which!=Thrown) { Thrown=Which; if(!Small && B.Age<.5) { glass::Burst(X0-220.,Y,46,760.,0); glass::Burst(X0+220.,Y,46,760.,0); glass::Burst(X0,Y,10,620.,1); } }
        if(Small) {
            const double Wide=FMath::Max(330.,FMath::Max(Length(B.Title.ToUpper(),31.,true),Length(B.Under,15.))+150.)*K;
            Card(X0,Y,Wide,78.*K,Glass,32.*K,A);
            Mark(B.Kind==3?Dash::Play::Look:B.Kind==5?Dash::Play::Star:B.Kind==6?Dash::Play::Snowman:Dash::Play::Pin,X0-Wide*.5+48.*K,Y-8.*K,104.*K,104.*K,Beat*6.,Clear);
            if(B.Kind>=5 && !B.Value) Stamp(Dash::Cross,X0-Wide*.5+72.*K,Y+16.*K,46.*K,46.*K,Faded(Coral,A));
            Label(B.Title.ToUpper(),X0+42.*K,Y-11.*K,31.*K,Faded(Lemon,A),true,Wide-126.*K);
            Label(B.Under,X0+42.*K,Y+20.*K,15.*K,Faded(White,A),false,Wide-126.*K);
        } else {
            Stamp(Dash::Glow,X0,Y,980.*K,620.*K,Ink(0xffe15a,float(.55*A))); Stamp(Dash::Rays,X0,Y,840.*K,840.*K,Ink(0xffe15a,float(.85*A)),Now*20.);
            const double Wide=FMath::Clamp(Length(B.Title.ToUpper(),46.,true)+230.,480.,780.)*K, High=126.*K;
            Soft(X0,Y,Wide+10.,High+10.,40.*K,A); Plate(X0,Y,Wide+12.*K,High+12.*K,Faded(White,A),42.*K);
            Plate(X0,Y,Wide,High,Faded(B.Kind==1?Blue:Lemon,A),36.*K); Shine(X0,Y,Wide,High,36.*K,A);
            const FLinearColor Word=B.Kind==1?White:Navy;
            const double Px=X0-Wide*.5+30.*K;
            if(B.Kind==1) { Mark(Dash::Play::Shield,Px,Y-8.*K,190.*K,190.*K,-7.+Beat*4.,Clear); Label(FString::FromInt(B.Value),Px-2.,Y-14.*K,72.*K,Faded(White,A),true); }
            else Mark(B.Kind==2?Dash::Play::Star:Dash::Play::Trophy,Px,Y-10.*K,190.*K,190.*K,-7.+Beat*5.,Clear);
            Label(B.Title.ToUpper(),X0+58.*K,Y-20.*K,45.*K,Faded(Word,A),true,Wide-190.*K);
            if(B.Kind==2) for(int i=0;i<StarPieces;i++) {
                const double Drop=i==B.Value-1?1.+1.6*FMath::Max(0.,1.-FMath::Max(0.,B.Age-.6)*3.):1., X=X0+58.*K+(i-2.5)*50.*K;
                if(i<B.Value && (i<B.Value-1 || B.Age>.6)) Mark(Dash::Play::Star,X,Y+33.*K,50.*K*Drop,50.*K*Drop,0.,Clear); else Stamp(Dash::Outline,X,Y+33.*K,38.*K,38.*K,Faded(Ink(0x173780,.55f),A));
            } else Label(B.Under,X0+58.*K,Y+31.*K,20.*K,Faded(Word,A),false,Wide-190.*K);
        }
    }
}

// ---------------------------------------------------------------- the race
void FSketch::Grid()
{
    const auto& R=Pawn->Contest;
    const auto& Look=Pawn->Field;
    if(!R.Active()) return;
    const auto Order=R.Order();
    const FString Mine=Pawn->Saga.look.name.empty()?FString(TEXT("JIJ")):Text(Pawn->Saga.look.name.c_str()).ToUpper();
    constexpr uint32 Coats[]={0x2fbf3a,0xf2f2f2,0xff7a1a,0xe855b0,0x19b5c8,0x8a3fd0,0xf2c81e};
    const bool Over=R.stage==Contest::Finished;
    if(!Over) {
        // His place, as big as it gets. It jumps when he passes somebody.
        const double Pop=Bump(glass::Since(glass::Id(SPlace),R.place),.45);
        const FLinearColor Word=R.place==1?Navy:White;
        Card(112.,78.,196.,120.,R.place==1?Lemon:Glass,34.);
        Label(FString::FromInt(R.place),70.,76.,92.*(1.+.25*Pop),Word,true);
        Mark(R.place<=3?Dash::Play::Trophy:Dash::Play::Flag,152.,62.,86.,80.,Beat*4.+Pop*16.);
        Label(FString::Printf(TEXT("VAN %d"),R.starters),152.,116.,17.,Word,true,90.);
        // The order behind it. Whoever passes slides past.
        for(int i=0;i<int(Order.size());i++) {
            const bool Me=Order[i]<0; const double Y=glass::Slide(glass::Id(90,Me?40:Order[i]),163.+i*32.,10.);
            Card(112.,Y,196.,28.,Me?Lemon:Glass,14.);
            Label(FString::FromInt(i+1),30.,Y-.5,16.,Me?Navy:White,true);
            const uint32 Tint=Me?0xff5031:R.racers[Order[i]].paint>=0?uint32(R.racers[Order[i]].paint):Coats[Order[i]%7];
            Disc(52.,Y,17.,White); Disc(52.,Y,13.,Ink(Tint));
            if(!Me && R.racers[Order[i]].guest>=0 && Pawn->Samen) { Kid(Pawn->Samen->Buddies[R.racers[Order[i]].guest].Face,R.racers[Order[i]].guest,52.,Y,27.); continue; }
            Label(Me?Mine:Text(R.racers[Order[i]].name),68.,Y,15.,Me?Navy:White,false,132.,-1);
        }
        // Laps, and how far everybody is.
        if(R.stage==Contest::Running) {
            const FString Lap=R.laps>1?FString::Printf(TEXT("RONDE %d / %d"),FMath::Clamp(R.lap,1,R.laps),R.laps):FString(TEXT("NAAR DE FINISH!"));
            Card(X0,48.,380.,68.,Glass,30.);
            Label(Lap,X0,35.,23.,Lemon,true,320.);
            const double Whole=FMath::Max(1.,R.Line().length*R.laps), Part=FMath::Clamp(R.along/Whole,0.,1.);
            Bar(X0-6.,62.,316.,14.,Part,Mint);
            Mark(Dash::Play::Flag,X0+170.,52.,62.,56.,Beat*3.);
            for(int i=int(R.racers.size())-1;i>=0;i--) { const double X=X0-162.+312.*FMath::Clamp(R.racers[i].along/Whole,0.,1.); if(R.racers[i].guest>=0 && Pawn->Samen) { Kid(Pawn->Samen->Buddies[R.racers[i].guest].Face,R.racers[i].guest,X,58.,34.); continue; } Disc(X,62.,14.,White); Disc(X,62.,10.,Ink(Coats[i%7])); }
            Mark(Dash::Play::Helmet,X0-162.+312.*Part,60.,34.,34.);
            if(R.split.guest>=0 && R.split.ago<3.2 && Pawn->Samen) {
                // With a friend: how far apart they are, at a quarter, a half and three quarters.
                const double Rise=FMath::Min(1.,R.split.ago*5.), A=FMath::Clamp((3.2-R.split.ago)*3.,0.,1.), Y=116.-20.*(1.-Rise); const bool Ahead=R.split.behind<=0.; const int Which=R.split.guest&7;
                Card(X0,Y,236.,56.,Ahead?Mint:Coral,26.,A); Kid(Pawn->Samen->Buddies[Which].Face,Which,X0-84.,Y,44.,A);
                Stamp(Dash::Nav,X0-38.,Y,26.,26.,Faded(Ahead?Navy:White,A),Ahead?0.:180.); Label(FString::Printf(TEXT("%.1f"),FMath::Abs(R.split.behind)),X0+36.,Y,34.,Faded(Ahead?Navy:White,A),true,120.);
            }
        }
    }
    // Five red lamps, and green.
    if(R.stage==Contest::Lights || (R.green && R.clock<1.6)) {
        Card(X0,164.,452.,112.,Ink(0x0b1226,.96f),40.);
        for(int i=0;i<5;i++) {
            const double X=X0+(i-2)*82.; const bool On=R.green || i<R.lamps;
            if(On) Stamp(Dash::Glow,X,164.,170.,170.,R.green?Ink(0x2fe06a,.8f):Ink(0xff2a1a,.8f));
            Coin(X,164.,74.,Ink(0x27324f)); Disc(X,164.,64.,R.green?Ink(0x2fe06a):On?Ink(0xff2a1a):Ink(0x2a1216)); Stamp(Dash::Glint,X,164.,64.,64.,White);
        }
        if(R.stage==Contest::Lights && R.lamps<5) {
            Card(X0,262.,254.,60.,White,30.); Key(Pad?TEXT("RT"):TEXT("W"),X0-96.,261.,36.); Mark(Dash::Play::Gas,X0-34.,252.,72.,76.,Beat*3.); Label(TEXT("Bij groen!"),X0+58.,262.,19.,Navy,false,120.);
        }
    }
    if(R.stage==Contest::Grid) {
        const double In=1.-FMath::Pow(1.-FMath::Min(1.,R.since*2.6),3.), Y=H-124.+190.*(1.-In);
        Card(X0,Y,580.,104.,Glass,40.);
        Mark(Dash::Play::Helmet,X0-222.,Y-14.,150.,146.,-6.+Beat*4.);
        Label(Text(R.Line().name).ToUpper(),X0+56.,Y-17.,40.,Lemon,true,390.);
        Label(R.laps>1?FString::Printf(TEXT("%d rondes   %d racers"),R.laps,R.starters):FString::Printf(TEXT("%d racers"),R.starters),X0+56.,Y+25.,19.,White);
    }
    if(Look.Shout>=0. && Pawn->Game.time-Look.Shout<1.7 && !Look.Cry.IsEmpty()) {
        const double Age=Pawn->Game.time-Look.Shout, K=1.+.5*FMath::Max(0.,1.-Age*6.), A=FMath::Clamp((1.7-Age)*3.,0.,1.);
        Shout(Look.Cry,X0,288.,66.*K,Faded(Lemon,A),W-200.);
    }
    if(R.wrong && R.stage==Contest::Running) {
        Card(X0,H*.5,400.,120.,Coral,42.); Mark(Dash::Play::Again,X0-134.,H*.5,112.,112.,-Now*160.); Label(TEXT("DRAAI OM!"),X0+44.,H*.5-2.,46.,White,true,250.);
    }
    if(Over && R.Shared() && !R.racers.empty()) SamenCups();
    else if(Over) {
        // The result: the three on the podium, and where he came in.
        const double In=1.-FMath::Pow(1.-FMath::Min(1.,R.since*2.),3.);
        const double Y=H*.5-20.+80.*(1.-In);
        const bool Won=R.result<=3;
        static bool bThrown=false; if(R.since<.2) bThrown=false;
        if(!bThrown && R.since>.4 && Won) { bThrown=true; glass::Burst(X0-300.,Y-120.,60,820.,0); glass::Burst(X0+300.,Y-120.,60,820.,0); }
        if(Won) Stamp(Dash::Rays,X0,Y-60.,1100.,1100.,Ink(0xffe15a,float(.6*In)),Now*16.);
        Card(X0,Y,720.,372.,Ink(0x173780,.96f),44.,In);
        Mark(Won?Dash::Play::Trophy:Dash::Play::Flag,X0-278.,Y-140.,190.,186.,Beat*6.);
        Shout(R.result==1?FString(TEXT("GEWONNEN!")):FString::Printf(TEXT("%dE PLAATS!"),R.result),X0+62.,Y-138.,66.,Lemon,480.);
        const int Minutes=int(R.finishTime/60.);
        Label(Minutes>0?FString::Printf(TEXT("%d min %.1f sec"),Minutes,R.finishTime-Minutes*60.):FString::Printf(TEXT("%.1f sec"),R.finishTime),X0+62.,Y-84.,21.,White);
        const double Steps[]={92.,128.,68.}; const int Places[]={1,0,2};
        constexpr uint32 Metals[]={0xc9d3e6,0xffd21f,0xe09a5c};
        for(int i=0;i<3;i++) if(Places[i]<int(Order.size())) {
            const int Whose=Order[Places[i]]; const double X=X0+(i-1)*206., Foot=Y+168., Grow=FMath::Clamp(R.since*1.6-i*.2,0.,1.), High=FMath::Max(8.,Steps[i]*Grow);
            Card(X,Foot-High*.5,190.,High,Ink(Metals[i]),16.);
            if(High>50.) Label(FString::FromInt(Places[i]+1),X,Foot-High*.5,46.,Navy,true);
            const FString Name=Whose<0?Mine:Text(R.racers[Whose].name);
            if(Whose>=0 && R.racers[Whose].guest>=0 && Pawn->Samen) { Kid(Pawn->Samen->Buddies[R.racers[Whose].guest].Face,R.racers[Whose].guest,X,Foot-High-44.,78.); continue; }
            Card(X,Foot-High-24.,182.,36.,Whose<0?Coral:White,18.); Label(Name,X,Foot-High-24.,18.,Whose<0?White:Navy,false,160.);
        }
        if(R.since>2.) Action(Pad?TEXT("A"):TEXT("Enter"),TEXT("Verder"),X0,Y+232.,230.,Lemon,EAct::Leave);
        Finger();
    } else if(R.stage==Contest::Running && R.clock>8. && R.off>2.) {
        Card(X0,H-60.,300.,62.,White,31.); Key(Pad?TEXT("v"):TEXT("R"),X0-118.,H-61.,38.); if(Pad && Pawn->Fingers.Back.part>0.) Arc(Dash::Ring,X0-118.,H-61.,60.,-90.,-90.+360.*FMath::Min(1.,Pawn->Fingers.Back.part),Coral,Coral); Mark(Dash::Play::Again,X0-58.,H-66.,72.,72.,-Now*120.); Label(TEXT("Terug!"),X0+56.,H-60.,22.,Navy,false,150.);
    }
}

// ---------------------------------------------------------------- the opening film
void FSketch::Cinema()
{
    const auto& F=Pawn->Cinema;
    const double Bar2=66.*FMath::Min(1.,F.Hold*1.5);
    Rect(Ink(0x03060f),0.,0.,W,Bar2); Rect(Ink(0x03060f),0.,H-Bar2*1.45,W,Bar2*1.45);
    const auto& L=Pawn->Lore;
    if(F.Shot==0 && F.Time<5.2) {
        const double A=FMath::SmoothStep(.4,1.2,F.Time)*(1.-FMath::SmoothStep(4.4,5.2,F.Time)), T=FMath::Clamp((F.Time-.4)/.8,0.,1.);
        Logo(X0,H*.40-60.*FMath::Pow(1.-T,3.),FMath::Min(720.,W*.55),A,(F.Time-1.5)/1.1);
        Shout(TEXT("DE GOUDEN STER"),X0,H*.40+FMath::Min(720.,W*.55)*.29,40.,Faded(Lemon,A*FMath::SmoothStep(1.6,2.2,F.Time)),W-160.);
    }
    const auto Lines=Wrapped(L.Words,24.,FMath::Min(W-320.,920.));
    for(int i=0;i<Lines.Num();i++) Label(Lines[i],X0,H-Bar2*.75+(i-(Lines.Num()-1)*.5)*30.,24.,White);
    if(F.Hold>1.5) Action(Pad?TEXT("A"):TEXT("Enter"),TEXT("Overslaan"),W-124.,34.,206.,Navy);
}
