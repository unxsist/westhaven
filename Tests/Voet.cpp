// The light hand for his feet (IslandHulpVoet.cpp): he keeps the stick against something and gets round it, or up it, when there is a way; and where there is none he stands still.
// In made-up places, with 30, 60, 90 and 144 pictures a second: the game has ninety, and what only works at sixty holds him there.
#include "Measure.h"
#include "IslandHulp.h"
#include <algorithm>
using namespace island;
namespace
{
constexpr double High=600.;
int bad=0;
void Say(bool good,const char* what,double fps,double a=0.,double b=0.) { if(!good) { ++bad; std::printf("FAIL  %s (%.0f pictures a second: %.2f, %.2f)\n",what,fps,a,b); } }
struct Room
{
    Game g;
    Room() { g.wens.hulp=speler::Gewoon; g.SetActiveForTest(Foot); Add(0.,0.,60.,60.,-1.,0.); g.walls.back().deck=true; }
    Block& Add(double x,double y,double halfX,double halfY,double low,double top,double turn=0.) { Block b{x,y,halfX,halfY,top+High,low+High}; if(turn!=0.) b.turn=turn; g.walls.push_back(b); return g.walls.back(); }
    Pose& Me() { return g.fleet[Foot]; }
    void Put(double x,double y,double z=0.) { g.SetActiveForTest(Foot); Pose p; p.x=x; p.y=y; p.z=z+High; Me()=p; g.airborne=false; }
    // Straight on along x, until he is past `far`. How long that took; or `most`.
    double Until(double far,double most,double fps) { Control c; c.go=1.; double t=0.; for(;t<most && Me().x<far;t+=1./fps) g.Step(c,1./fps); return t; }
};
void Places(double fps)
{
    {   // The notch between two boulders.
        Room r; r.Add(3.,.85,.8,.8,-.5,2.,.5); r.Add(3.,-.85,.8,.8,-.5,2.,-.5); r.Put(0.,.05); const double t=r.Until(5.,8.,fps); Say(t<5.5,"out of the notch between two boulders",fps,t,r.Me().x);
    }
    {   // The corner of a house, with a planter against it.
        Room r; r.Add(4.,10.4,2.,10.,-.5,6.); r.Add(1.65,1.1,.35,.8,-.5,.7); r.Put(-1.,.75); const double t=r.Until(5.,9.,fps); Say(t<6.5,"past the planter and round the corner of the house",fps,t,r.Me().x);
    }
    for(double aside:{.35,.6,1.,1.6}) {      // The door beside him: ninety centimetres wide.
        Room r; r.Add(3.,-10.+aside,.15,10.,-.5,3.); r.Add(3.,10.9+aside,.15,10.,-.5,3.); r.Put(0.,0.); const double t=r.Until(4.,8.,fps); Say(t<4.5,"through the door beside him",fps,t,aside);
    }
    {   // A long wall: he stands against it, and does not wander.
        Room r; r.Add(3.,0.,.3,30.,-.5,3.); r.Put(0.,0.); r.Until(4.,7.,fps); Say(std::abs(r.Me().y)<.3 && r.Me().x<2.8,"he stays where he stands against a long wall",fps,r.Me().x,r.Me().y);
    }
    for(double top:{.62,.75,.9}) {           // A step just too high to walk up.
        Room r; r.Add(6.,0.,3.,3.,-.5,top).deck=true; r.Put(0.,0.); const double t=r.Until(4.5,6.,fps); Say(t<4. && r.Me().z>High+top-.1,"up a low step",fps,t,r.Me().z-High);
    }
    {   // Too high: there he stands.
        Room r; r.Add(6.,0.,3.,30.,-.5,1.25).deck=true; r.Put(0.,0.); r.Until(4.5,6.,fps); Say(r.Me().z<High+.1 && r.Me().x<3.,"not up what is too high",fps,r.Me().x,r.Me().z-High);
    }
    {   // A table: round it, and not over it. A fence: neither.
        Room r; r.Add(3.,.1,.5,.8,-.5,.8); r.Put(0.,0.); double up=0.; Control c; c.go=1.; double t=0.; for(;t<7. && r.Me().x<4.5;t+=1./fps) { r.g.Step(c,1./fps); up=std::max(up,r.Me().z-High); } Say(t<5. && up<.1,"round a table",fps,t,up);
        Room f; f.Add(3.,0.,.06,30.,-.5,.8); f.Put(0.,0.); f.Until(4.,7.,fps); Say(f.Me().x<3. && f.Me().z<High+.1,"not over a fence",fps,f.Me().x,f.Me().z-High);
    }
    {   // On a jetty with something across it: he never goes over the edge.
        Room r; r.Add(5.,0.,8.,.75,-.5,3.).deck=true; r.Add(3.,0.,.5,.8,2.5,5.); r.Put(0.,0.,3.); double low=9.; Control c; c.go=1.; for(double t=0.;t<6.;t+=1./fps) { r.g.Step(c,1./fps); low=std::min(low,r.Me().z-High); } Say(low>2.9,"and never over an edge",fps,low,r.Me().x);
    }
    {   // Without the light hand (Groot) nobody leads him and nobody lifts him.
        Room r; r.g.wens.hulp=speler::Groot; r.Add(3.,.1,.5,.8,-.5,3.); r.Put(0.,0.); bool led=false; Control c; c.go=1.; for(double t=0.;t<4.;t+=1./fps) { r.g.Step(c,1./fps); led|=r.g.stuurhand.voet.Leads(); } Say(!led,"nobody leads him without the light hand",fps);
        Room q; q.g.wens.hulp=speler::Groot; q.Add(6.,0.,3.,3.,-.5,.75).deck=true; q.Put(0.,0.); q.Until(4.5,3.,fps); Say(q.Me().z<High+.1,"nobody lifts him without the light hand",fps,q.Me().z-High);
    }
    {   // On the way round he lets go: he stands. He steers another way: there he goes.
        Room r; r.Add(3.,.1,.5,2.,-.5,3.); r.Put(0.,0.); Control c; c.go=1.; double t=0.; for(;t<5. && !r.g.stuurhand.voet.Leads();t+=1./fps) r.g.Step(c,1./fps); Say(t<3.,"it does look for a way round",fps,t); for(double u=0.;u<.2;u+=1./fps) r.g.Step(c,1./fps);
        Room q=r; Control none; const Pose let=q.Me(); for(double u=0.;u<1.;u+=1./fps) q.g.Step(none,1./fps); Say(std::hypot(q.Me().x-let.x,q.Me().y-let.y)<.6,"he lets go and stands",fps,std::hypot(q.Me().x-let.x,q.Me().y-let.y));
        Control back; back.brake=1.; for(double u=0.;u<1.;u+=1./fps) r.g.Step(back,1./fps); Say(r.Me().x<let.x-1.,"he pulls back and goes back",fps,r.Me().x-let.x);
    }
}
}
int main() { for(double fps:{30.,60.,90.,144.}) Places(fps); std::puts(bad?"FEET NOT GOOD":"FEET PASS"); return bad?1:0; }
