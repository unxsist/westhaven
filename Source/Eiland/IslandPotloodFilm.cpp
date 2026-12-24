// The magic pencil in the film tests (IslandFilmTest.cpp): a robot that draws, rides and rubs out. The channels all begin with `pen`:
//   pen 1          takes it or puts it away                 pensort n     what comes out (0 coaster 1 road 2 slide 3 mine 4 rainbow 5 zip 6 lamps 7 river 8 hill)
//   pendraw n s    draws figure n in s seconds, by mouse    penlay n k    figure n is there at once, as sort k
//   penwild n      surprise me                              pennext n     another sort      penundo 1     the rubber
//   penin 1        he sits in the last line                 penat m       the train is m metres from its beginning
//   peneyes 1      through his own eyes                     pentrail 1    the line comes out behind him (0 stops it)
//   peneasy 1      with one button, the way he has it in the game               pengum 1     the rubber in his hand (0 the pencil again)
//   penclear 1     everything gone                          penlook r u   turns his head on a ride (radians)
#include "IslandPotloodShow.h"
#include "IslandGame.h"
#include "Camera/CameraComponent.h"

using namespace island;

namespace
{
// Metres ahead of him, to his right and above the ground, for t from 0 to 1.
FVector PenFigure(int Which,double T)
{
    const double Tau2=2.*PI;
    switch(Which) {
    case 1: { const double A=FMath::Clamp((T-.32)/.36,0.,1.)*Tau2; return FVector(26.+T*3.,-34.+T*68.+9.5*FMath::Sin(A),3.+9.5*(1.-FMath::Cos(A))); }            // a round in the air
    case 2: return FVector(10.+90.*T,16.*FMath::Asin(FMath::Sin(T*22.)),1.5+7.*T);                                                                                // a scribble
    case 3: {                                                                                                                                                     // a big one: up, down, two rounds, a curl and home
        const double A=T*Tau2; return FVector(95.-85.*FMath::Cos(A)+18.*FMath::Sin(A*3.),75.*FMath::Sin(A),4.+30.*FMath::Max(0.,FMath::Sin(A*1.5+.2))+16.*FMath::Max(0.,FMath::Sin(A*4.))); }
    case 4: return FVector(8.+220.*T,24.*FMath::Sin(T*5.),FMath::Max(-3.4,26.*FMath::Sin(T*PI)*(1.-T)-4.*FMath::SmoothStep(.6,.8,T)));                             // up, and down into whatever lies ahead
    case 5: return FVector(6.+120.*T,0.,1.+8.*FMath::Sin(T*PI));                                                                                                  // straight on, with a hump
    case 6: { const double A=T*Tau2*3.; return FVector(40.+20.*FMath::Cos(A),20.*FMath::Sin(A),2.+30.*T); }                                                      // a curl upwards
    case 7: return FVector(26.+86.*T,-30.+52.*T+7.*FMath::Sin(T*7.),2.+FMath::Sin(T*PI)*(9.+9.*FMath::Square(FMath::Sin(T*2.*PI))));                                // a ridge with two tops, across the picture
    case 10: return FVector(60.+34.*FMath::Sin(T*PI),92.-64.*T,2.+10.*FMath::Square(FMath::Sin(T*PI*2.)));                                                          // from far on the right to where figure 9 ends
    case 11: { const double A=T*Tau2*3.,R=24.+3.*FMath::Sin(A*1.31)+2.*FMath::Sin(A*.37+1.); return FVector(46.+R*FMath::Sin(A),24.-R*FMath::Cos(A)-24.,2.); }    // round and round on one spot, as a child scribbles
    case 8: return FVector(70.-40.*T,-34.+68.*T+9.*FMath::Sin(T*8.),1.2+15.*FMath::Square(1.-T));                                                                 // from high to low, winding
    default: return FVector(12.+46.*T,-26.+52.*T,2.+11.*FMath::Sin(T*PI)*(1.+.5*FMath::Sin(T*9.)));                                                               // a wave across the picture
    }
}
// Somebody who draws along, without a second computer: his hand comes in as the words the wire would bring (IslandPotloodSamen.cpp).
struct FMate { int Figure=-1,Dots=0; uint32 Key=0x7000; double T=0.,Lasts=1.; std::vector<pen::Raw> Hand; } Mate1;
}

bool UIslandPenShow::FilmStep(const FString& Channel,double Value,double Second,Control& Input,const FVector& Here,double Heading)
{
    if(!Channel.StartsWith(TEXT("pen"))) return false;
    auto& G=Pawn->Game; auto& P=G.pencil; auto& H=Input.pen;
    const auto Spot=[&](const FVector& F) { const double X=Here.X+F.X*FMath::Cos(Heading)-F.Y*FMath::Sin(Heading),Y=Here.Y+F.X*FMath::Sin(Heading)+F.Y*FMath::Cos(Heading); return FVector(X,Y,FMath::Max(0.,Surface(X,Y))+F.Z); };
    if(Channel==TEXT("pen")) H.take=true;
    else if(Channel==TEXT("pensort")) P.sort=pen::Sort(FMath::Clamp(int(Value),0,pen::Sorts-1));
    else if(Channel==TEXT("pennext")) H.next=int(Value);
    else if(Channel==TEXT("penundo")) H.undo=true;
    else if(Channel==TEXT("penwild")) P.Surprise(G,uint32(Value));
    else if(Channel==TEXT("penclear")) P.Read(G,"");
    else if(Channel==TEXT("pendraw")) { RobotFigure=int(Value); RobotLasts=FMath::Max(.5,Second); RobotTime=0.; }
    else if(Channel==TEXT("penmate")) { Mate1.Figure=int(Value); Mate1.Lasts=FMath::Max(.5,Second); Mate1.T=0.; Mate1.Dots=0; Mate1.Key++; Mate1.Hand.clear(); }
    else if(Channel==TEXT("peneasy")) bRobotEasy=Value>0.;
    else if(Channel==TEXT("pengum")) bGum=Value>0.;
    else if(Channel==TEXT("pentrail")) bRobotTrail=Value>0.;
    else if(Channel==TEXT("penlay")) {
        std::vector<pen::Raw> Hand; const pen::Sort Kind=pen::Sort(FMath::Clamp(int(Second),0,pen::Sorts-1));
        for(int i=0;i<=160;i++) { const FVector W=Spot(PenFigure(int(Value),i/160.)); Hand.push_back({W.X,W.Y,W.Z}); pen::Rounds(Hand,Kind,0); }
        pen::Thin(Hand);
        P.Add(G,Kind,-1,Hand,FMath::Square(Hand.front().x-Hand.back().x)+FMath::Square(Hand.front().y-Hand.back().y)<18.*18. && pen::Of(Kind).cars>0,true);
    }
    else if(Channel==TEXT("penin")) { P.Finish(G); if(!P.lines.empty()) P.Board(G,int(P.lines.size())-1); }
    else if(Channel==TEXT("penat") && !P.lines.empty()) {
        auto& L=P.lines.back(); double Lo=0.,Hi=L.lasts; for(int i=0;i<30;i++) { const double M=(Lo+Hi)*.5; if(pen::When(L,M)<Value) Lo=M; else Hi=M; }
        L.train.phase=pen::Train::Goes; L.train.clock=Lo;
    }
    else if(Channel==TEXT("peneyes")) Pawn->OwnPerch.wish[0]=Value>0.;            // the same as his own button (Q)
    else if(Channel==TEXT("penlook")) { RobotLookX=Value; RobotLookY=Second; }
    else UE_LOG(LogTemp,Warning,TEXT("ISLAND_FILM does not know %s"),*Channel);
    return true;
}

void UIslandPenShow::FilmDraw(Control& Input,const FVector& Here,double Heading,double Dt)
{
    auto& H=Input.pen;
    H.trail=bRobotTrail; H.easy=bRobotEasy; bRubs=false;
    if(Pawn->Game.pencil.Busy() && (RobotLookX!=0. || RobotLookY!=0.)) { View.lookX=RobotLookX; View.lookY=RobotLookY; View.still=0.; }
    if(Mate1.Figure>=0) {
        auto& P=Pawn->Game.pencil; Mate1.T+=Dt; char Text[96];
        const auto Hand=[&](double T1) { const FVector F=PenFigure(Mate1.Figure,T1); pen::Raw R; R.x=Here.X+F.X*FMath::Cos(Heading)-F.Y*FMath::Sin(Heading); R.y=Here.Y+F.X*FMath::Sin(Heading)+F.Y*FMath::Cos(Heading); R.z=FMath::Max(0.,Surface(R.x,R.y))+F.Z; return R; };
        const auto Long1=[](double A) { return long(FMath::RoundToInt(A*10.)); };
        for(;Mate1.Dots<=int(FMath::Min(1.,Mate1.T/Mate1.Lasts)*60.);Mate1.Dots++) {
            const pen::Raw R=Hand(Mate1.Dots/60.); Mate1.Hand.push_back(R); pen::Rounds(Mate1.Hand,P.sort,0);
            if(!Mate1.Dots) std::snprintf(Text,sizeof Text,"B %x %d 2 %ld %ld %ld",unsigned(Mate1.Key),int(P.sort),Long1(R.x),Long1(R.y),Long1(R.z));
            else std::snprintf(Text,sizeof Text,"D %x %ld,%ld,%ld",unsigned(Mate1.Key),Long1(R.x),Long1(R.y),Long1(R.z));
            P.Heard(Pawn->Game,1,Text);
        }
        if(Mate1.T>Mate1.Lasts) {
            Mate1.Figure=-1; pen::Line L; L.sort=P.sort; L.look=2; L.hand=Mate1.Hand; pen::Thin(L.hand); const std::string All=pen::Written(L); const int Count=1+int((All.size()-1)/800);
            for(int k=0;k<Count;k++) { std::snprintf(Text,sizeof Text,"L %x %d %d|",unsigned(Mate1.Key),k,Count); P.Heard(Pawn->Game,1,Text+All.substr(size_t(k)*800,800)); }
        }
    }
    if(RobotFigure<0) return;
    const double T=FMath::Clamp(RobotTime/RobotLasts,0.,1.); const FVector F=PenFigure(RobotFigure,T);
    const double X=Here.X+F.X*FMath::Cos(Heading)-F.Y*FMath::Sin(Heading),Y=Here.Y+F.X*FMath::Sin(Heading)+F.Y*FMath::Cos(Heading);
    const FVector Eye=Pawn->Camera->GetComponentLocation()*.01,Line=(FVector(X,Y,FMath::Max(0.,Surface(X,Y))+F.Z)-Eye).GetSafeNormal();
    H.aimed=true; H.eye[0]=Eye.X; H.eye[1]=Eye.Y; H.eye[2]=Eye.Z; H.line[0]=Line.X; H.line[1]=Line.Y; H.line[2]=Line.Z;
    H.draw=RobotTime>0. && RobotTime<RobotLasts; if(bGum) { H.rub=bRubs=H.draw; H.draw=false; }
    Pawn->CameraWait=1.35;
    RobotTime+=Dt;
    if(RobotTime>RobotLasts+.3) RobotFigure=-1;
}

void UIslandPenShow::FilmStart()
{
    auto& P=Pawn->Game.pencil;
    P.Read(Pawn->Game,""); P.open=false; P.sort=pen::Sort::Coaster;
    Mate1.Figure=-1; RobotFigure=-1; bRobotTrail=bRobotEasy=bGum=false; RobotLookX=RobotLookY=0.; View.own=false; View.zoom=1.; Pawn->OwnPerch.wish[0]=false;
}
