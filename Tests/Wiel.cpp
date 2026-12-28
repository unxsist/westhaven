// The wheel (Source/Eiland/IslandWiel.h): every picture by stick, mouse and arrows, held or pressed; nothing by accident; and what the buttons teach.
#include "../Source/Eiland/IslandWiel.h"
#include <cstdio>
#include <random>
#include <vector>
using namespace island::wiel;
static int bad=0;
static void Is(bool good,const char* what,double was=0.) { if(!good) { ++bad; std::printf("FAIL %s: %.3f\n",what,was); } }

// Plays a hand: Do(t) says what it does at that moment, the answer is what was chosen (-1: nothing, -2: still open).
template<class F> static int Play(Ring& r,double hz,double long_,F Do,bool may=true,bool alone=true)
{
    int got=-2;
    for(int i=0;i<int(long_*hz);i++) { const Zegt z=r.Step(Do(i/hz),1./hz,may,alone); if(z==Zegt::Kiest) return r.chosen; if(z==Zegt::Dicht) return -1; if(z==Zegt::Open) got=-2; }
    return got;
}

int main()
{
    // ---- where they lie
    for(int i=0;i<Aantal;i++) Is(Toward(PlaceX(i),PlaceY(i))==i,"a picture does not lie where it lies",i);
    Is(Toward(0.,-1.)==Garage && Toward(1.,0.)==Speelgoed && Toward(0.,1.)==Kleren && Toward(-1.,0.)==Hond,"the four sides");
    // ---- arrows: from everywhere to everywhere in a few presses, and never round and round
    for(int from=-1;from<Aantal;from++) for(int to=0;to<Aantal;to++) {
        int cost[Aantal]; for(int& c:cost) c=99; int most=99; std::vector<int> row;
        const int way[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        if(from>=0) { cost[from]=0; row.push_back(from); } else for(const auto& w:way) { const int n=Walk(-1,w[0],w[1]); cost[n]=1; row.push_back(n); }
        for(size_t k=0;k<row.size();k++) for(const auto& w:way) { const int n=Walk(row[k],w[0],w[1]); if(cost[n]>cost[row[k]]+1) { cost[n]=cost[row[k]]+1; row.push_back(n); } }
        most=cost[to]; Is(most<=4,"too many presses to a picture",from*10+to);
    }
    Is(Walk(Garage,0,-1)==Garage && Walk(Garage,1,0)==Kaart && Walk(Garage,-1,0)==Huis && Walk(Garage,0,1)==Kleren,"from the top");
    for(double hz:{30.,60.,144.}) for(int i=0;i<Aantal;i++) {
        const double x=PlaceX(i),y=PlaceY(i);
        for(int which=0;which<2;which++) {
            const auto Stick=[&](Hands& h,double k) { (which?h.rx:h.lx)=x*k; (which?h.ry:h.ly)=-y*k; };
            // hold, push, let go
            { Ring r; const int got=Play(r,hz,2.,[&](double t) { Hands h; h.press=t<=0.; h.down=t<.8; if(t>.2 && t<.95) Stick(h,.9); return h; }); Is(got==i,"held, pushed, let go",got); Is(r.Mutes(which),"the stick that chose makes him walk"); }
            // the thumb is a moment earlier than the other one
            { Ring r; const int got=Play(r,hz,2.,[&](double t) { Hands h; h.press=t<=0.; h.down=t<.8; if(t>.2 && t<.65) Stick(h,.9); return h; }); Is(got==i,"the stick let go just before the button",got); }
            // back to the middle: nothing
            { Ring r; const int got=Play(r,hz,2.,[&](double t) { Hands h; h.press=t<=0.; h.down=t<1.3; if(t>.2 && t<.7) Stick(h,.9); return h; }); Is(got==-1,"back to the middle and let go",got); }
            // press, look, push, let the stick go, look, press
            { Ring r; const int got=Play(r,hz,6.,[&](double t) { Hands h; h.press=t<=0.; h.down=t<.12; if(t>1. && t<1.4) Stick(h,.8); h.yes=t>=3.; return h; }); Is(got==i,"pressed, chosen, pressed",got); }
        }
        // the mouse: held and let go; a click
        { Ring r; const int got=Play(r,hz,2.,[&](double t) { Hands h; h.press=t<=0.; h.down=t<.7; h.moved=t>.1 && t<.5; const double k=std::min(1.,std::max(0.,t-.1)*4.); h.mx=x*k; h.my=y*k; return h; }); Is(got==i,"mouse: held and let go",got); }
        { Ring r; const int got=Play(r,hz,3.,[&](double t) { Hands h; h.press=t<=0.; h.down=t<.1; h.moved=t>.3 && t<1.; const double k=std::min(1.3,std::max(0.,t-.3)*4.); h.mx=x*k; h.my=y*k; h.click=t>=1.5; return h; }); Is(got==i,"mouse: click",got); }
        // the arrows, a press each half second, then Enter
        { Ring r; int n=0; const int got=Play(r,hz,8.,[&](double t) { Hands h; h.press=t<=0.; h.down=t<.1; const int k=int(t*2.); if(k>n && r.pick!=i) { n=k; const double dx=x-(r.pick<0?0.:PlaceX(r.pick)),dy=y-(r.pick<0?0.:PlaceY(r.pick)); if(std::abs(dx)>std::abs(dy)) h.stepX=dx>0.?1:-1; else h.stepY=dy>0.?1:-1; } h.yes=r.pick==i && t>4.; return h; }); Is(got==i,"arrows and Enter",got); }
    }
    // ---- nothing: the circle, the same button again, a click in the middle, held for long without looking at anything
    { Ring r; Is(Play(r,60.,2.,[](double t) { Hands h; h.press=t<=0.; h.down=t<.1; h.no=t>.5; return h; })==-1,"the circle does not shut it"); }
    { Ring r; Is(Play(r,60.,2.,[](double t) { Hands h; h.press=t<=0. || std::abs(t-.5)<1.e-6; h.down=t<.1 || (t>=.5 && t<.6); return h; })==-1,"the button once more does not shut it"); }
    { Ring r; Is(Play(r,60.,2.,[](double t) { Hands h; h.press=t<=0.; h.down=t<.1; h.click=t>.5; return h; })==-1,"a click in the middle does not shut it"); }
    { Ring r; Is(Play(r,60.,2.,[](double t) { Hands h; h.press=t<=0.; h.down=t<1.; return h; })==-1,"held for a second and let go"); }
    { Ring r; Is(Play(r,60.,2.,[](double t) { Hands h; h.press=t<=0.; h.down=t<.5; return h; })==-2,"a slow little finger only opens it"); Is(r.open,"it is not open"); }
    { Ring r; Is(Play(r,60.,2.,[](double t) { Hands h; h.press=t<=0.; h.down=t<.15; h.moved=t<.15; h.mx=t*8.; return h; })==-2,"a tap while the mouse moves chooses"); }
    { Ring r; Is(Play(r,60.,40.,[](double t) { Hands h; h.press=t<=0.; h.down=t<.1; return h; })==-1,"it stays open for ever"); }
    { Ring r; Hands h; h.press=h.down=true; r.Step(h,.016,false,true); Is(!r.open,"it opens where it may not"); }
    // ---- who steers when he opens it goes on steering, and does not choose
    { Ring r; Is(Play(r,60.,1.5,[](double t) { Hands h; h.press=t<=0.; h.down=t<.1; h.lx=.9; return h; })==-2 && r.pick<0 && !r.Mine(0),"the stick he steers with chooses a picture",r.pick); }
    { Ring r; Play(r,60.,1.5,[](double t) { Hands h; h.press=t<=0.; h.down=t<.1; h.lx=t<.6?.9:-.9; return h; }); Is(r.pick==Hond,"steering, then clearly the other way",r.pick); }
    // ---- slow, and back again, without a jolt; not at all when somebody plays along
    for(bool alone:{true,false}) { Ring r; double was=1.,rough=0.,least=1.,back=0.; Play(r,60.,3.,[&](double t) { rough=std::max(rough,std::abs(r.pace-was)); was=r.pace; least=std::min(least,r.pace); if(!r.open && t>1. && r.pace<.98) back=t; Hands h; h.press=t<=0.; h.down=t<.1; return h; },true,alone);
        Is(alone?least<.13:least==1.,"how slow the world goes",least); Is(rough<.3,"the world stops with a jolt",rough);
        for(int i=0;i<60;i++) { Hands h; h.no=i==0; r.Step(h,1./60.,true,alone); if(i==29) Is(r.pace>.98,"half a second later the world is still slow",r.pace); } }
    // ---- a thumb that trembles on the edge between two does not flicker
    { Ring r; std::mt19937 dice(4); std::normal_distribution<double> n(0.,.05); int turns=0,was=-1; for(int i=0;i<600;i++) { Hands h; h.press=i==0; const double a=Tau/16.+n(dice); h.rx=.9*std::sin(a); h.ry=.9*std::cos(a); r.Step(h,1./60.,true,true); if(i>10 && r.pick!=was) ++turns; was=r.pick; } Is(turns<=2,"it flickers between two",turns); }
    // ---- wild hands: whatever is pressed, it ends, and always says one thing
    { std::mt19937 dice(11); std::uniform_real_distribution<double> u(-1.,1.); Ring r; int took=0; bool down=false;
      for(int i=0;i<200000;i++) { Hands h; const bool was=down; if(dice()%9==0) down=!down; h.down=down; h.press=down && !was; if(dice()%3==0) { h.lx=u(dice); h.ly=u(dice); } if(dice()%5==0) { h.rx=u(dice); h.ry=u(dice); } h.moved=dice()%4==0; h.mx=2*u(dice); h.my=2*u(dice); h.click=dice()%40==0; h.yes=dice()%30==0; h.no=dice()%60==0; h.stepX=dice()%20==0; h.stepY=-int(dice()%25==0);
          const Zegt z=r.Step(h,1./60.,dice()%10!=0,dice()%2==0); Is(z!=Zegt::Kiest || (r.chosen>=0 && r.chosen<Aantal && !r.open),"it chose nothing",r.chosen); took+=z==Zegt::Kiest; Is(r.pick>=-1 && r.pick<Aantal && r.pace>.1 && r.pace<=1.,"it lost its way",r.pick); }
      Is(took>500,"nobody ever chooses",took); for(int i=0;i<120;i++) { Hands h; h.no=i==0; r.Step(h,1./60.,true,true); } Is(!r.open && r.pace==1.,"afterwards the world is not itself",r.pace); }
    // ---- the arrow to the right
    { Laatst l; Is(l.Again()==-1,"nothing chosen yet"); l.Chose(Huis); l.Chose(Garage); l.Chose(Hond); Is(l.Again()==-1,"home under one arrow",l.Again()); l.Chose(Weer); Is(l.Again()==Weer,"the weather");
      l.Chose(Speelgoed); l.Chose(Potlood); Is(l.Again()==Weer,"never the toy box or the pencil",l.Again()); l.Chose(Kaart); Is(l.Again()==Kaart,"what he chose after it",l.Again()); }
    // ---- the lessons
    { Lessen l; const int d=20814; Is(!l.Knows(Instappen,d),"he knows it already"); for(int i=0;i<3;i++) { Is(!l.Knows(Instappen,d),"three times is three times",i); l.Did(Instappen,d); } Is(l.Knows(Instappen,d) && l.Knows(Instappen,d+5),"he knows it now"); Is(!l.Knows(Instappen,d+6),"after days it comes back");
      l.Did(Instappen,d+6); Is(!l.Knows(Instappen,d+6),"once more is enough"); l.Did(Instappen,d+6); Is(l.Knows(Instappen,d+6),"twice more"); l.Did(-1,d); l.Did(Lessen_,d);
      Vandaag v; v.Step(125.,d); v.Step(60.,d); Is(v.Minutes()==3,"minutes",v.Minutes()); const Lessen two[2]={l,{}}; const std::string s=Pack(v,two); Lessen m[2]; Vandaag w; Read(s.c_str(),w,m); Is(Pack(w,m)==s,"the save does not come back"); std::printf("save: wiel=%s\n",s.c_str());
      w.Step(1.,d+1); Is(w.Minutes()==0,"a new day"); for(const char* odd:{"","x","1","5,5","5,5;","5,5;9","9999999,-4;77:-3,,,,","1,1;;3:1","1,1;3:1,3:1,3:1,3:1,3:1,3:1,3:1,3:1,3:1,3:1,3:1,3:1,3:1"}) { Lessen a[2]; Vandaag b; Read(odd,b,a); for(const Lessen& e:a) for(int t:e.times) Is(t>=0 && t<=3,"nonsense in the save",t); }
      { Lessen other; other.Did(Doen,d); const Lessen both[2]={l,other}; Lessen a[2]; Vandaag b; Read(Pack(v,both).c_str(),b,a); Is(a[0].times[Instappen]==3 && a[1].times[Instappen]==0 && a[1].times[Doen]==1,"the controller and the keyboard are mixed up"); } Read(nullptr,w,m); }
    std::printf(bad?"WIEL_FAIL %d\n":"WIEL_PASS\n",bad); return bad!=0;
}
