// The controllers (IslandSamenGreep.h): what the PlayStation 4 and 5 send, by cable and without, and who of the two holds which.
#include "IslandSamenGreep.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace island::samen;
static int Bad=0;
static void Check(bool good,const char* what) { if(!good) { std::printf("FAILED: %s\n",what); Bad++; } }
// One report: the left stick up, the right one to the right, cross and L1 pressed, the hat to the left, the right trigger half in.
static std::vector<uint8_t> Say(int shape)
{
    const int size[]={64,547,547,64,78,78,10}; std::vector<uint8_t> r(size_t(size[shape]),0);
    const uint8_t lever[]={128,0,255,128},face[]={0x26,0x01,0x00},pull[]={0,128};
    int at=1,buttons=5,pulls=8; r[0]=1;
    if(shape==2) { r[0]=0x11; r[1]=0xc0; at=3; buttons=7; pulls=10; }
    if(shape==3) { buttons=8; pulls=5; }
    if(shape==5) { r[0]=0x31; r[1]=0x71; at=2; buttons=9; pulls=6; }
    std::memcpy(&r[size_t(at)],lever,4); std::memcpy(&r[size_t(buttons)],face,shape==4 || shape==6?2:3); std::memcpy(&r[size_t(pulls)],pull,2);
    return r;
}
int main()
{
    const char* name[]={"4 by cable","4 without","4 without, long","5 by cable","5 without","5 without, long","5, ten bytes"};
    for(int i=0;i<7;i++) {
        Greep g; const auto r=Say(i); const bool good=g.Read(r.data(),int(r.size()),i>=3);
        Check(good,name[i]); Check(g.buttons==(Greep::A|Greep::ShoulderL|Greep::Left),name[i]);
        Check(std::fabs(g.axis[0])<.01 && g.axis[1]>.99 && g.axis[2]>.99 && std::fabs(g.axis[3])<.01 && g.axis[4]==0. && std::fabs(g.axis[5]-.5)<.01,name[i]);
    }
    // At rest nothing is pressed, in every shape: a hat that points up would keep opening his map.
    for(int i=0;i<7;i++) {
        auto r=Say(i); const int at=i==2?3:i==5?2:1,face=i==2?7:i==3?8:i==5?9:5,pull=i==2?10:i==3?5:i==5?6:8;
        for(int k=0;k<4;k++) r[size_t(at+k)]=uint8_t(k%2?127:128);
        r[size_t(face)]=8; r[size_t(face+1)]=0; r[size_t(pull)]=r[size_t(pull+1)]=0;
        Greep g; Check(g.Read(r.data(),int(r.size()),i>=3) && !g.buttons && !Verdeler::Busy(g),name[i]);
    }
    // Rubbish, reports of something else and half ones change nothing.
    Greep keep; keep.buttons=Greep::B; uint8_t r[600]; uint32_t dice=7;
    for(int n=0;n<200000;n++) { for(int i=0;i<40;i++) { dice=dice*1664525u+1013904223u; r[i]=uint8_t(dice>>24); } const int size=int(dice>>16)%600; if(r[0]==1 || r[0]==0x31 || (r[0]>=0x11 && r[0]<=0x19)) { Greep g; g.Read(r,size,n&1); for(double v:g.axis) Check(v>=-1. && v<=1.,"an axis stays an axis"); } else Check(!keep.Read(r,size,n&1) && keep.buttons==Greep::B,"rubbish"); }
    { auto gone=Say(0); gone[31]=4; Greep g; Check(!g.Read(gone.data(),64,false),"the little receiver with nobody there"); }

    // The PS button and the microphone: whoever leans on them notices nothing, in every shape of the 5. The click of the touch pad is his map.
    for(int i=3;i<6;i++) for(int bit=1;bit<8;bit*=2) {
        auto one=Say(i); const size_t third=i==3?10u:i==5?11u:7u; one[third]=uint8_t(one[third]|bit);
        Greep g; Check(g.Read(one.data(),int(one.size()),true) && g.buttons==(Greep::A|Greep::ShoulderL|Greep::Left|(bit&2?Greep::Touch:0)),"PS and microphone are nobody's, the touch pad is a button");
    }
    { // Every button of the 5 by itself, as Linux (hid-playstation.c) and SDL number them, in its three shapes.
      const struct { int byte,bit; uint16_t is; const char* name; } each[]={{0,0x10,Greep::X,"square"},{0,0x20,Greep::A,"cross"},{0,0x40,Greep::B,"circle"},{0,0x80,Greep::Y,"triangle"},{1,0x01,Greep::ShoulderL,"L1"},{1,0x02,Greep::ShoulderR,"R1"},
          {1,0x04,0,"L2 (that one is a lever)"},{1,0x08,0,"R2"},{1,0x10,Greep::Back,"create"},{1,0x20,Greep::Start,"options"},{1,0x40,Greep::ThumbL,"L3"},{1,0x80,Greep::ThumbR,"R3"}};
      const int size[]={64,78,78},id[]={1,1,0x31},lever[]={1,1,2},face[]={8,5,9};
      for(int s=0;s<3;s++) {
          std::vector<uint8_t> r1(size_t(size[s]),0); r1[0]=uint8_t(id[s]); for(int k=0;k<4;k++) r1[size_t(lever[s]+k)]=128; r1[size_t(face[s])]=8; Greep g;
          for(const auto& e:each) { auto one=r1; one[size_t(face[s]+e.byte)]=uint8_t(one[size_t(face[s]+e.byte)]|e.bit); Check(g.Read(one.data(),size[s],true) && g.buttons==e.is,e.name); }
          for(int h=0;h<8;h++) { auto one=r1; one[size_t(face[s])]=uint8_t(h); const uint16_t want=uint16_t((h==7 || h<2?Greep::Up:0)|(h>0 && h<4?Greep::Right:0)|(h>2 && h<6?Greep::Down:0)|(h>4?Greep::Left:0)); Check(g.Read(one.data(),size[s],true) && g.buttons==want,"the cross"); }
          // The counter of the cable shape and the packets of the other: they change all the time and may not look like a button.
          if(s==0) for(int n=0;n<256;n++) { auto one=r1; one[7]=uint8_t(n); Check(g.Read(one.data(),64,true) && !g.buttons,"the counter"); }
          Check(Greep::Steady(r1.data(),size[s])==(s!=1),"which of them keep speaking");
      } }

    // Who holds which. Four places: 0 and 1 are real ones of the PlayStation sort, 2 and 3 of the Xbox sort, and there stands a copy as well.
    const double dt=1./60.;
    struct Pair { Verdeler left,right; Greep g[4]; bool here[4]{}; double silent[4]{}; int L=-1,R=-1; int keys=0; void Go(double secs) { for(double t=0.;t<secs;t+=1./60.) { L=left.Of(g,here,silent,4,keys==0,1./60.); R=right.Of(g,here,silent,4,keys==1,1./60.); } } };
    { Pair p; p.Go(1.); Check(p.L<0 && p.R<0,"nobody has one"); p.here[0]=true; p.Go(1.); Check(p.L<0 && p.R==0,"one: for his father"); p.keys=1; p.Go(1.); Check(p.L==0 && p.R<0,"they swap");
      p.g[0].axis[1]=1.; p.silent[0]=20.; p.Go(20.); Check(p.L==0 && p.R<0,"held still for twenty seconds, and silent"); p.here[0]=false; p.Go(.1); Check(p.L<0,"it fell asleep"); p.here[0]=true; p.silent[0]=0.; p.Go(.1); Check(p.L==0,"and is back");
      p.keys=0; p.Go(1.); Check(p.L<0 && p.R==0,"and they swap back"); }
    { Pair p; p.here[0]=p.here[1]=true; p.g[1].axis[1]=1.; p.Go(3.); Check(p.R==1 && p.L<0,"another one sleeps on its cable: his is the one he uses"); }
    for(const bool real:{false,true}) { // The same one twice in the list, one of them two pictures later: a whole minute of pressing and steering, and the other half gets nothing.
      Pair p; p.here[0]=p.here[2]=true; std::vector<Greep> past; bool never=true; for(int n=0;n<3600;n++) { Greep g; g.axis[0]=std::sin(n*.05); g.axis[1]=std::cos(n*.031); if(n/20%3==0) g.buttons=Greep::A; if(n/33%4==1) g.buttons|=Greep::X; past.push_back(g); const Greep late=n>1?past[size_t(n-2)]:Greep(); p.g[0]=real?g:late; p.g[2]=real?late:g; p.Go(dt*.5); never&=p.L<0 && p.R>=0; }
      Check(never,"a copy of the same controller is nobody"); p.g[0]=p.g[2]=Greep(); p.g[0].axis[1]=p.g[2].axis[1]=1.; p.Go(.2); Check(p.R==0 && p.L<0,"and of the two the real one is taken"); p.silent[0]=9.; p.Go(9.); Check(p.R==0 && p.L<0,"also when he holds it still"); }
    { // Without a cable and just switched off: its last stick seems to be held on. The other one that he picks up is his at once.
      Pair p; p.here[0]=p.here[1]=true; p.g[0].axis[1]=1.; p.Go(1.); p.silent[0]=5.; p.g[1].buttons=Greep::A; p.Go(.1); Check(p.R==1 && p.L<0,"the battery is empty and he takes the other one"); }
    { // Two of them: whoever began keeps his own, the other half gets the second one, and that stays so when both rest.
      Pair p; p.here[0]=p.here[2]=true; p.g[0].axis[1]=1.; p.Go(1.); p.g[2].axis[0]=-1.; p.Go(1.); Check(p.R==0 && p.L==2,"two: each his own"); p.g[2]=p.g[0]=Greep(); p.Go(9.); Check(p.R==0 && p.L==2,"and it stays so");
      p.here[0]=false; p.Go(.1); Check(p.R==2 && p.L<0,"his father's falls asleep: the other one is for him"); }

    // Playing alone: the engine reads the Xbox sort itself. Nothing beside his: at once. A copy beside it: never twice. Somebody else's that lies there: his own counts.
    { Kopie k; Greep his,others[4]; bool here[4]{}; his.buttons=Greep::A; Check(k.Look(his,others,here,4,dt),"alone: from the first press"); }
    { Kopie k; Greep others[4]; bool here[4]{}; here[1]=true; std::vector<Greep> past; int told=0; for(int n=0;n<3600;n++) { Greep g; g.axis[0]=std::sin(n*.05); if(n/20%3==0) g.buttons=Greep::A; past.push_back(g); others[1]=n?past[size_t(n-1)]:Greep(); if(k.Look(g,others,here,4,dt)) told++; } Check(!told,"beside a copy: not one press twice"); }
    { Kopie k; Greep his,others[4]; bool here[4]{}; here[0]=true; his.axis[1]=1.; int late=0; while(late<60 && !k.Look(his,others,here,4,dt)) late++; Check(late<12,"an Xbox controller lies beside it: his own within a fifth of a second"); his=Greep(); Check(k.Look(his,others,here,4,dt),"and it stays his"); }
    if(Bad) { std::printf("%d THINGS WRONG\n",Bad); return 1; }
    std::printf("controllers: seven shapes, every button of the 5 in three of them, 200000 pieces of rubbish, one, two, a copy and playing alone: PASS\n");
}
