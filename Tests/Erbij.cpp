// A brother who wants to join (IslandSamenErbij.h): when the game sees that somebody else holds the other controller, and above all when it does not.
#include "IslandSamenErbij.h"
#include <cstdio>
#include <cmath>
#include <functional>
using namespace island::samen;
static int Bad=0;
static void Check(bool good,const char* what) { if(!good) { std::printf("FAILED: %s\n",what); Bad++; } }
struct Room
{
    Erbij e; Greep g[8]; bool here[8]{}; double t=0.; static constexpr double dt=1./60.; bool board=false; double opened=-1.;
    // so many seconds, and in every picture somebody says what the hands do
    void Go(double s,const std::function<void(double)>& hands) { for(double a=0.;a<s;a+=dt) { hands(a); e.Look(g,here,8,board,dt); t+=dt; if(e.his>=0 && opened<0.) opened=t; } }
};
static bool Tap(double a,double at,double for_=.1) { return a>=at && a<at+for_; }
int main()
{
    // Two controllers of the PlayStation sort, one plays, the other presses once.
    { Room r; r.here[0]=r.here[1]=true; r.Go(3.,[&](double a) { r.g[0].axis[1]=1.; r.g[1].buttons=Tap(a,2.)?Greep::A:0; });
      Check(r.e.his==1 && r.e.lead==0,"the other controller presses: he wants to join"); Check(r.opened>2. && r.opened<2.3,"and within a quarter of a second"); Check(!r.e.Speelt(1) && r.e.Speelt(0),"his presses are not the game's");
      r.Go(1.,[&](double a) { r.g[1].buttons=Tap(a,.3)?Greep::Right:0; if(Tap(a,.3,Room::dt*.5)) { r.e.Look(r.g,r.here,8,false,0.); Check((r.e.press&Greep::Right)!=0,"and they are told to the row with the faces"); } });
      r.Go(12.5,[&](double) { r.g[1]=Greep(); }); Check(r.e.his<0,"nobody chooses any more: the row goes away"); Check(r.e.lead==0,"and the game went on under the first one"); }
    // The stick alone, bumped on the sofa: nothing.
    { Room r; r.here[0]=r.here[1]=true; r.Go(4.,[&](double a) { r.g[0].axis[1]=1.; r.g[1].axis[0]=a>2.?.6:0.; }); Check(r.opened<0.,"a stick that is bumped is nobody"); }
    // A child by himself changes from one controller to the other after a while.
    { Room r; r.here[0]=r.here[1]=true; r.Go(3.,[&](double) { r.g[0].axis[1]=1.; }); r.g[0]=Greep(); r.Go(5.,[&](double) {}); r.Go(3.,[&](double a) { r.g[1].buttons=Tap(a,.2)?Greep::A:0; });
      Check(r.opened<0. && (r.e.lead<0 || r.e.lead==1),"by himself he may take the other one"); }
    // At once: then the faces come, and he says that it is he.
    { Room r; r.here[0]=r.here[1]=true; r.Go(3.,[&](double) { r.g[0].axis[1]=1.; }); r.g[0]=Greep(); r.Go(1.,[&](double a) { r.g[1].buttons=Tap(a,.2)?Greep::A:0; }); Check(r.e.his==1,"at once: who are you?"); r.e.Ik();
      Check(r.e.his<0 && r.e.lead==1 && r.e.Speelt(1),"it is me: that one plays from now on"); r.Go(2.,[&](double) { r.g[1].axis[1]=1.; }); Check(r.e.his<0 && r.e.lead==1,"and it stays so"); }
    // A copy of the same hands (Steam, DS4Windows), a few hundredths later: one child, whatever he presses, for minutes.
    { Room r; r.here[0]=r.here[4]=true; Greep late[4]; int k=0; r.Go(120.,[&](double a) { Greep now; now.axis[1]=std::fmod(a,7.)<5.?1.:0.; const int n=int(a*1.7); now.buttons=std::fmod(a*1.7,1.)<.2?uint16_t(n%3==0?Greep::A:n%3==1?Greep::X:Greep::B):0; r.g[0]=now; r.g[4]=late[k]; late[k]=now; k=(k+1)%4; });
      Check(r.opened<0.,"a copy of his own controller is not his brother"); }
    // And the brother has a copy as well.
    { Room r; r.here[0]=r.here[1]=r.here[4]=true; r.Go(3.,[&](double a) { r.g[0].axis[1]=1.; r.g[1].buttons=Tap(a,2.)?Greep::A:0; r.g[4].buttons=Tap(a,2.05)?Greep::A:0; });
      Check(r.e.his==1 || r.e.his==4,"a brother with a copy"); Check(!r.e.Speelt(1) && !r.e.Speelt(4) && r.e.Speelt(0),"and the game hears neither of the two"); }
    // Both press the same button in the same tenth of a second, by chance: the next press decides.
    { Room r; r.here[0]=r.here[1]=true; r.Go(8.,[&](double a) { r.g[0].axis[1]=1.; r.g[0].buttons=Tap(a,2.)?Greep::A:0; r.g[1].buttons=Tap(a,2.05) || Tap(a,3.) || Tap(a,4.)?Greep::A:0; });
      Check(r.e.his==1,"the same button at the same moment, by chance, is forgotten by the next press"); }
    // The keyboard and one controller. A child by himself takes the controller: nothing.
    { Room r; r.here[0]=true; r.Go(5.,[&](double a) { r.board=a<2.2; r.g[0].buttons=Tap(a,2.) || Tap(a,3.)?Greep::A:0; r.g[0].axis[1]=a>2.5?1.:0.; }); Check(r.opened<0. && r.e.lead==0,"from the keys to the controller, by himself"); }
    { Room r; r.here[0]=true; r.Go(5.,[&](double a) { r.board=a>2.; r.g[0].axis[1]=a<2.1?1.:0.; r.g[0].buttons=Tap(a,1.)?Greep::A:0; }); Check(r.opened<0.,"and back to the keys"); }
    // His brother takes it while he drives on with the keys.
    { Room r; r.here[0]=true; r.Go(5.,[&](double a) { r.board=std::fmod(a,.9)<.7; r.g[0].buttons=a>2. && std::fmod(a,.5)<.12?Greep::A:0; r.g[0].axis[0]=a>2.?.8:0.; });
      Check(r.e.his==0,"keys and controller at the same time are two"); Check(r.opened>3. && r.opened<4.2,"after a second or so"); Check(!r.e.Speelt(0),"then that controller no longer steers his brother"); }
    // It is switched off, or the cable goes out, while the faces are there.
    { Room r; r.here[0]=r.here[1]=true; r.Go(3.,[&](double a) { r.g[0].axis[1]=1.; r.g[1].buttons=Tap(a,2.)?Greep::A:0; }); r.here[1]=false; r.g[1]=Greep(); r.Go(.1,[&](double) {}); Check(r.e.his<0 && r.e.lead==0,"gone is gone"); }
    // Nobody plays: whoever presses first plays the game.
    { Room r; r.here[5]=true; r.Go(1.,[&](double a) { r.g[5].buttons=Tap(a,.3)?Greep::A:0; }); Check(r.e.his<0 && r.e.lead==5,"the first press is of whoever plays"); }
    std::printf(Bad?"%d NOT GOOD\n":"a brother who joins: ok\n",Bad); return Bad?1:0;
}
