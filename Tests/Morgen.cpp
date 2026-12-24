// "Tot morgen" (IslandMorgen.h), without the engine: wherever he stops, on foot, in a car, in the air, at sea, in a train, in the middle of a surprise, a quarter of
// a minute later he lies in his own bed, the lamps are out, the dog lies down, and nothing he did is gone.
#include "IslandSim.h"
#include "IslandMorgen.h"
#include "IslandGeheim.h"
#include "IslandWeet.h"
#include "IslandRegieSpul.h"
#include "WonderWereld.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandHouse.inl"
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
using namespace island;
static int Bad=0; static void Check(bool good,const std::string& what) { if(!good) { std::printf("FAILED: %s\n",what.c_str()); std::fflush(stdout); Bad++; } }
static void Stops(const std::string& who,Vehicle ride,double x,double y,int side,bool dog,int warm=90,double go=0.)
{
    auto g=std::make_unique<Game>(); g->Furnish(HouseInside); wonderwereld::Lay(*g,HomeX,HomeY,150.); if(x<1.e8) wonderwereld::Lay(*g,x,y,150.); g->pet.on=dog; g->pet.met=dog; g->SetActiveForTest(ride); if(x<1.e8) g->Teleport(x,y,.4); g->regie.leads=true; Control c; c.go=go; for(int n=0;n<warm;n++) g->Step(c,1./60.);
    if(g->regie.geheim) g->regie.geheim->found[0]=0x35u; g->regie.gifts=0x1fu; const std::string kept=g->regie.Save(); const int stars=g->stars; const Pose was=g->fleet[ride]; const bool air=ride!=Foot && was.z-Surface(was.x,was.y)>3.;
    auto e=std::make_shared<Morgen>(); g->regie.morgen=e; e->Begin(*g,side); Check(e->found,who+": a place for the lamps"); size_t most=0; int stars1=0,near=0,steps=0; bool lay=false,slept=false,sane=true; double turned=0.,last=1.e9,dark=0.;
    for(int n=0;n<60*20 && !e->Done();n++) {
        g->Step({},1./60.); e->After(*g,1./60.); const auto& s=g->regie.scene; most=std::max(most,s.props.size()); steps++;
        for(const auto& p:s.props) sane&=std::isfinite(p.x+p.y+p.z+p.yaw+p.pitch+p.roll+p.size+p.squash) && p.size>-.01 && p.size<20.;
        if(e->Outside()) { int up=0; for(const auto& p:s.props) up+=p.what==regie::Model::Star; stars1=std::max(stars1,up); const Morgen::Lens l=e->View(*g); Check(!g->Obstructed(l.x,l.y,l.z-.4,.25,.8) || n>0,who+": the lens is free"); near+=std::hypot(g->Player().x-e->x,g->Player().y-e->y)<3.; if(dog) { if(last<1.e8) turned+=std::abs(std::remainder(g->pet.yaw-last,6.283185307)); last=g->pet.yaw; lay|=g->pet.mood.lie>.9 && g->pet.mood.sleep>.9; } }
        slept|=g->slaap.On() && g->slaap.at>4.; dark=e->Dark(); if(n%7==0) g->regie.moments.clear(); }
    std::printf("%-22s side %d: %4.1f s, at %.0f %.0f, %zu things, %d stars, dog turned %.1f times, bed %d\n",who.c_str(),side,steps/60.,e->x,e->y,most,stars1,turned/6.283185307,g->slaap.bed); std::fflush(stdout);
    Check(sane,who+": everything in its place"); Check(e->Done() && steps<60*18,who+": it ends"); Check(near>60*9,who+": he stands beside his dog"); Check(stars1==Morgen::Lamps,who+": every lamp became a star"); Check(slept && g->slaap.bed==(side?1:0),who+": he sleeps in his own bed"); Check(dark>.99,who+": dark at the end");
    if(dog) { Check(lay,who+": the dog lies down"); Check(turned/6.283185307>2.7 && turned/6.283185307<4.2,who+": three times round"); }
    Check(g->regie.Save()==kept,who+": what he found stays"); Check(g->stars==stars,who+": and his stars"); if(ride!=Foot && !air) Check(std::hypot(g->fleet[ride].x-was.x,g->fleet[ride].y-was.y)<2.,who+": his ride waits where he left it"); if(air) Check(std::hypot(g->fleet[ride].x-Game::Home(ride).x,g->fleet[ride].y-Game::Home(ride).y)<2.,who+": his ride stands at home");
    // The song is the song: rising times, thirteen notes.
}
int main()
{
    for(int k=1;k<Morgen::Lamps;k++) Check(Morgen::Out(k)>Morgen::Out(k-1)+.2,"one by one"); Check(Morgen::Out(Morgen::Lamps-1)<Morgen::Garden-.9,"all of them before he goes to bed");
    const Pose plane=Game::Home(Aircraft);
    Stops("at home",Foot,1.e9,0.,0,true); Stops("at home, his father",Foot,1.e9,0.,1,true); Stops("without a dog",Foot,1.e9,0.,0,false); Stops("in the old city",Foot,-2050.,1000.,0,true);
    Stops("in a car",Rally,-2050.,1000.,0,true,200,1.); Stops("in the plane",Aircraft,plane.x,plane.y,0,true,900,1.); Stops("in the new city",Foot,2250.,350.,1,true);
    { auto g=std::make_unique<Game>(); auto e=std::make_shared<Morgen>(); e->Begin(*g,0); e->skip=true; Check(e->Done(),"a key ends it at once"); }
    std::printf("Morgen: %s\n",Bad?"FAILED":"ok"); return Bad?1:0;
}
