// The rides of round six: what makes each of them go the way it goes. See IslandWagens.h. No engine types.
#include "IslandInner.h"
#include "IslandWagens.h"
#include "IslandWagensPet.h"
#include "IslandView.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::wagen
{
namespace
{
const Row Rows[]={
    // The big motorbike: hangs in a bend until his knee nearly touches the road, and stands on its back wheel.
    {.id="Motor",.gait=Gait::Leans,.mass=.65,.spring=13.,.damp=.42,.bump=.12,.droop=.10,.high=.17,.peak=.12,.leans=.82,
     .deed={.secs=1.9,.push=3.,.rush=.25,.rears=.62}},
    // Stands on it, sideways. Up goes the board, once round under his feet, and he lands on it again.
    {.id="Skateboard",.gait=Gait::Board,.mass=.35,.spring=20.,.damp=.42,.bump=.03,.droop=.03,.high=.11,.peak=.10,.coast=1.1,.soft=.6,.leans=.30,
     .deed={.secs=.72,.up=5.4}},
    // A bath on wheels: drives into the sea and simply goes on, full of foam.
    {.id="Badkuip",.mass=.55,.spring=15.,.damp=.28,.bump=.05,.droop=.05,.high=.20,.peak=.13,.soft=.7,.floats=true,.keel={.45,3.0,.06,.10,.14,2.6,4.5,1.3,.45,11.},
     .deed={.secs=3.2,.up=3.6,.lays=int(Toy::Duck),.many=1,.big=.5,.after=.25,.from={-1.55,0.,.7},.out={-1.4,0.,2.6}}},
    // His bed. The mattress is a trampoline: it throws the whole bed as high as a house and bounces on.
    {.id="Bed",.mass=.5,.spring=12.,.damp=.16,.bump=.09,.droop=.08,.high=.24,.peak=.13,.soft=.8,
     .deed={.secs=2.6,.up=11.5}},
    // Runners in front, a track behind. On snow and ice at its best; on a road it gives off sparks.
    {.id="Sneeuwscooter",.gait=Gait::Slides,.mass=.45,.spring=11.,.damp=.36,.bump=.15,.droop=.12,.high=.18,.peak=.15,.hold={.72,.72,.98,.80},.pace={.62,.78,1.},.coast=3.2,.leans=.34,
     .deed={.secs=2.,.push=4.,.rush=.35,.rears=.20}},
    // Wood and two irons. No motor: he pushes off with his feet, and downhill it goes by itself, faster and faster.
    {.id="Slee",.gait=Gait::Slides,.mass=.3,.spring=20.,.damp=.40,.bump=.03,.droop=.03,.high=.11,.peak=.14,.hold={.55,.60,.88,.62},.pace={.45,.62,1.},.coast=.55,.air=2.6,.soft=.5,.leans=.16,
     .deed={.secs=1.1,.push=8.,.rush=.6}},
    // Hangs on its own air: over the beach, the grass and the sea without knowing the difference, and it slides like soap.
    {.id="Hovercraft",.gait=Gait::Cushion,.mass=1.8,.spring=7.5,.damp=.30,.bump=.18,.droop=.16,.high=.30,.peak=.30,.hold={.42,.42,.40,.38},.coast=1.5,.soft=.25,.leans=.10,.loose=true,
     .floats=true,.keel={.55,3.0,.03,.30,.10,1.1,4.0,.9,.22,9.},
     .deed={.secs=1.7,.twirl=2.}},
    // As big as a boat. Every press of the button brings another duckling out from under its tail.
    {.id="Badeend",.gait=Gait::Hull,.mass=1.2,.keel={.80,2.0,.05,.06,.14,3.0,4.5,1.5,.50,9.},
     .deed={.secs=1.1,.calls=7},.hitch=1.55,.span=1.05,.tail=.35},
    // Two wings, an open cockpit and a scarf. A looping whenever he wants one, with smoke in the next colour.
    {.id="Dubbeldekker",.gait=Gait::Wings,.mass=1.1,.bank=1.05,.rolls=5.8,.quick=3.8,.pull=42.,.bumps=1.1,
     .deed={.secs=9.,.loop=true}},
    // It lies on the air and ripples. It does as his hand does: at once, and without a sound.
    {.id="Tapijt",.gait=Gait::Hovers,.mass=.4,.tilt=.30,.swing=5.6,.still=.50,.fin=4.6,
     .deed={.secs=1.5,.push=6.,.rush=.4,.roll=1.}},

    {.id="Scooter",.gait=Gait::Leans,.mass=.4,.spring=14.,.damp=.36,.bump=.09,.droop=.08,.high=.17,.nose=0.,.peak=.13,.leans=.52,
     .deed={.secs=2.4}},
    {.id="Bakfiets",.gait=Gait::Leans,.mass=.4,.spring=15.,.damp=.40,.bump=.06,.droop=.06,.high=.17,.peak=.12,.coast=1.6,.leans=.30,
     .deed={.secs=2.2,.rush=.35}},
    {.id="Tandem",.gait=Gait::Leans,.mass=.4,.spring=16.,.damp=.40,.bump=.06,.droop=.06,.high=.17,.peak=.12,.coast=1.3,.leans=.48,
     .deed={.secs=2.6,.rush=.6},.duo=.45},
    {.id="Rolschaatsen",.gait=Gait::Legs,.mass=.3,.spring=20.,.damp=.45,.bump=.02,.droop=.02,.high=.11,.peak=.10,.hold={0.,.62,.80,.72},.coast=1.4,.soft=.5,.leans=.42,
     .deed={.secs=1.25,.twirl=3.}},
    {.id="Ballonquad",.mass=.7,.spring=9.0,.damp=.19,.bump=.24,.droop=.20,.high=.22,.peak=.16,.hold={0.,.86,.90,.35},.soft=.7,
     .floats=true,.keel={.50,2.2,.09,.22,.22,2.8,5.,1.6,.45,12.},.deed={.secs=1.6,.up=8.5}},
    {.id="Dragster",.mass=1.,.spring=15.,.damp=.5,.bump=.05,.droop=.05,.high=.20,.peak=.10,.deed={.secs=3.4,.brakes=30.}},
    {.id="Zilverpijl",.mass=.9,.spring=11.5,.damp=.30,.bump=.09,.droop=.08,.high=.24,.peak=.15,.deed={.secs=1.6,.push=5.,.rush=.3}},
    {.id="Tuktuk",.mass=.7,.spring=10.5,.damp=.24,.bump=.11,.droop=.10,.high=.34,.peak=.14,.deed={.secs=3.,.rush=.15,.rears=-.146,.tips=.42},.line=.62},      // on its front wheel and the right one behind
    {.id="Kampeerbus",.mass=2.2,.spring=8.8,.damp=.26,.bump=.13,.droop=.12,.high=.42,.peak=.14,
     .deed={.secs=2.2,.keeps=true,.lays=int(Toy::Ball),.many=1,.big=.55,.after=1.7,.from={.2,1.3,1.1},.out={.3,2.4,2.2}}},
    {.id="Treintje",.mass=2.4,.spring=10.,.damp=.34,.bump=.08,.droop=.08,.high=.34,.peak=.14,.deed={.secs=2.4},.train=3,.hitch=1.95,.span=1.95,.tail=1.55},

    {.id="Roadtrain",.mass=11.,.spring=8.2,.damp=.30,.bump=.13,.droop=.12,.high=.50,.peak=.15,.deed={.secs=2.8},.train=3,.hitch=2.7,.span=6.3,.tail=2.2},
    {.id="Mijntruck",.mass=22.,.spring=6.4,.damp=.30,.bump=.30,.droop=.26,.high=.60,.peak=.16,.hold={0.,.84,.80,.25},.soft=.5,
     .deed={.secs=4.,.keeps=true,.lays=int(Toy::BrickYellow),.many=10,.after=1.5,.each=.17,.from={-5.3,0.,1.7},.out={-1.6,0.,-.5},.wide=1.45}},
    {.id="Maaidorser",.mass=9.,.spring=8.5,.damp=.30,.bump=.12,.droop=.11,.high=.50,.nose=1.,.peak=.16,.hold={0.,.86,.74,.2},.soft=.6,
     .deed={.secs=2.6,.lays=int(Toy::Bale),.many=1,.after=.35,.from={-4.4,0.,1.05},.out={-2.4,0.,1.2}}},
    {.id="Popcornwagen",.mass=1.7,.spring=9.8,.damp=.26,.bump=.11,.droop=.10,.high=.38,.nose=1.,.peak=.14,.deed={.secs=3.6}},
    {.id="Hotdogwagen",.mass=2.2,.spring=9.4,.damp=.22,.bump=.13,.droop=.12,.high=.34,.nose=1.,.peak=.14,.deed={.secs=4.}},
    {.id="Bank",.mass=.6,.spring=11.5,.damp=.22,.bump=.08,.droop=.07,.high=.24,.peak=.13,.soft=.8,.deed={.secs=1.2,.keeps=true}},
    {.id="Winkelwagen",.mass=.35,.spring=18.,.damp=.34,.bump=.04,.droop=.04,.high=.20,.peak=.12,.hold={.86,0.,0.,0.},.coast=1.2,.soft=.8,.deed={.secs=2.2,.push=7.,.rush=.7}},
    {.id="Schoen",.gait=Gait::Hops,.mass=.7,.spring=12.,.damp=.26,.bump=.08,.droop=.08,.high=.26,.peak=.13,.soft=.5,.hops=3.4,.deed={.secs=1.9,.up=11.}},
    {.id="Skippybal",.gait=Gait::Hops,.mass=.3,.spring=13.,.damp=.18,.bump=.10,.droop=.08,.high=.20,.peak=.13,.soft=.3,.hops=5.4,.deed={.secs=1.8,.up=13.}},
    {.id="Monowiel",.gait=Gait::Leans,.mass=.5,.spring=12.5,.damp=.34,.bump=.10,.droop=.09,.high=.18,.peak=.12,.leans=.70,.deed={.secs=1.3,.over=1.}},

    {.id="Hamsterbal",.gait=Gait::Ball,.mass=.4,.spring=11.,.damp=.20,.bump=.10,.droop=.08,.high=.24,.peak=.22,.hold={.62,.62,.55,.4},.coast=1.2,.soft=.3,.loose=true,
     .floats=true,.keel={.42,2.4,.0,.10,.05,1.8,5.5,1.0,.35,8.},.deed={.secs=1.7,.up=10.}},
    {.id="Zeilwagen",.mass=.45,.spring=14.,.damp=.34,.bump=.07,.droop=.06,.high=.20,.peak=.13,.hold={0.,.86,.7,.3},.coast=1.,.soft=.7,.leans=.0,.sail=1.,.deed={.secs=3.,.push=6.,.rush=.5}},
    {.id="Bobslee",.gait=Gait::Slides,.mass=.7,.spring=18.,.damp=.5,.bump=.03,.droop=.03,.high=.13,.peak=.10,.hold={.60,.62,1.05,1.},.pace={.50,.62,1.},.coast=.45,.air=1.1,.soft=.4,.leans=.42,
     .deed={.secs=1.4,.push=10.,.rush=.6}},
    {.id="Hondenslee",.gait=Gait::Slides,.mass=.6,.spring=15.,.damp=.36,.bump=.05,.droop=.05,.high=.18,.peak=.14,.hold={.70,.72,.95,.70},.pace={.60,.80,1.},.coast=2.2,.soft=.5,.leans=.18,
     .deed={.secs=3.,.rush=.6}},
    {.id="Pistenbully",.gait=Gait::Tracks,.mass=8.,.spring=9.5,.damp=.40,.bump=.12,.droop=.12,.high=.44,.peak=.18,.hold={.90,.92,.96,.85},.soft=.4,.deed={.secs=3.6}},
    {.id="Rupsauto",.gait=Gait::Tracks,.mass=4.5,.spring=9.5,.damp=.36,.bump=.14,.droop=.13,.high=.38,.peak=.18,.hold={.90,.94,.95,.85},.soft=.4,
     .floats=true,.keel={.80,2.8,.03,.04,.07,2.8,3.,1.3,.42,8.},.deed={.secs=2.4},.train=1,.hitch=2.05,.span=1.85,.tail=1.6},
    {.id="Zwaan",.gait=Gait::Paddles,.mass=.7,.keel={.70,2.4,.03,.05,.10,3.2,5.,1.7,.55,8.},.deed={.secs=2.4,.rush=.7},.duo=.45},
    {.id="Kajak",.gait=Gait::Paddles,.mass=.3,.keel={.36,2.8,.03,.08,.16,3.0,6.5,.7,.30,8.},.deed={.secs=1.25,.roll=1.}},
    {.id="Catamaran",.gait=Gait::Sails,.mass=.8,.keel={.55,2.8,.03,.16,.04,4.4,4.2,.7,.22,7.},.sail=1.,.deed={.secs=5.,.rush=.35}},
    {.id="Vleugelboot",.gait=Gait::Foils,.mass=3.5,.keel={1.55,2.6,.02,4.6,.20,5.0,4.2,1.1,.30,12.},.deed={.secs=1.6,.up=7.5}},

    {.id="Moerasboot",.gait=Gait::Cushion,.mass=1.1,.spring=10.,.damp=.34,.bump=.12,.droop=.10,.high=.26,.peak=.28,.hold={.50,.55,.50,.35},.pace={.6,.85,.9},.coast=2.,.soft=.5,.loose=true,
     .floats=true,.keel={.45,3.0,.05,.26,.14,1.7,5.,1.2,.30,11.},.deed={.secs=2.4,.blows=26.}},
    {.id="Sleepboot",.gait=Gait::Hull,.mass=28.,.keel={1.60,2.2,.03,.0,.10,3.2,2.4,1.1,.34,7.},.deed={.secs=6.},.hose={-.9,3.9}},
    {.id="Vikingschip",.gait=Gait::Paddles,.mass=12.,.keel={1.20,2.2,.02,.04,.07,3.4,2.,.9,.26,6.},.sail=.25,.deed={.secs=6.,.rush=.45},.duo=.35},
    {.id="Surfplank",.gait=Gait::Board,.mass=.2,.keel={.40,3.4,.09,.24,.55,3.2,7.5,1.4,.45,12.},.deed={.secs=6.,.rush=.35}},
    {.id="Zweefvliegtuig",.gait=Gait::Glides,.mass=.6,.bank=.95,.rolls=3.4,.quick=3.6,.pull=36.,.bumps=1.2,.lift=.30,.deed={.secs=3.4,.lifts=17.}},
    {.id="Deltavlieger",.gait=Gait::Wings,.mass=.4,.bank=.95,.rolls=4.4,.quick=4.2,.pull=38.,.bumps=1.4,.lift=.28,.deed={.secs=5.}},
    {.id="Gyrocopter",.gait=Gait::Wings,.mass=.5,.bank=.80,.rolls=4.8,.quick=4.6,.pull=42.,.bumps=.7,.lift=.18,.deed={.secs=1.8,.twirl=1.,.lifts=11.}},
    {.id="Stuntjet",.gait=Gait::Wings,.mass=5.,.bank=1.2,.rolls=6.4,.quick=3.6,.pull=52.,.bumps=.4,.deed={.secs=16.,.roll=1.}},
    {.id="Luchtschip",.gait=Gait::Hovers,.mass=3.,.tilt=.21,.swing=1.1,.still=.8,.fin=.9,.deed={.secs=11.,.lays=int(Toy::Duck),.many=6,.big=1.15,.after=.7,.each=.5,.from={-4.6,0.,1.7},.out={-.6,0.,.4},.wide=1.9}},
    {.id="Jetpack",.gait=Gait::Hovers,.mass=.25,.tilt=.55,.swing=6.4,.still=.55,.fin=4.4,.deed={.secs=1.5,.twirl=2.,.lifts=9.}},
    {.id="Drone",.gait=Gait::Hovers,.mass=.4,.tilt=.50,.swing=7.0,.still=.50,.fin=4.0,.deed={.secs=.9,.over=1.}},
    {.id="Schotel",.gait=Gait::Hovers,.mass=1.4,.tilt=.26,.swing=5.0,.still=.42,.fin=5.2,.deed={.secs=7.,.draws=.30}},
    // ---- Better with two. A motorbike with a side car: the second one (or the dog) sits in the boat, and up it goes.
    {.id="Zijspan",.mass=.8,.spring=12.,.damp=.38,.bump=.11,.droop=.10,.high=.22,.peak=.13,.deed={.secs=3.6,.tips=-.52},.line=-.46},
    // The fire engine of long ago: one drives, the other one stands behind on the step and aims the water.
    {.id="Spuitwagen",.mass=4.5,.spring=9.4,.damp=.32,.bump=.11,.droop=.10,.high=.42,.peak=.14,.deed={.secs=1.8,.keeps=true},.hose={-1.55,2.02}},
    // The long bus with a bend in the middle, that plays like an accordion.
    {.id="Harmonicabus",.mass=9.,.spring=8.4,.damp=.32,.bump=.12,.droop=.11,.high=.50,.peak=.14,.deed={.secs=4.8,.stretch=.55},.train=1,.hitch=4.15,.span=4.55,.tail=2.3},
    // The car of blocks on its fat wheels, and the robot that it becomes. Their button is not a trick but the folding itself: IslandBlokRit.cpp.
    {.id="Blokkenwagen",.mass=2.2,.spring=10.,.damp=.44,.bump=.26,.droop=.24,.high=.55,.peak=.15,.hold={0.,.95,.90,.55},.pace={1.,.94,.90},.soft=.35},
    {.id="Blokkenrobot",.gait=Gait::Legs,.mass=3.,.spring=12.,.damp=.5,.bump=.05,.droop=.05,.high=.6,.peak=.12},
};
constexpr int Many=int(std::size(Rows));
double Smooth(double u) { return inner::Ease(std::clamp(u,0.,1.)); }
}

int Count() { return Many; }
const Row& At(int i) { return Rows[std::clamp(i,0,Many-1)]; }
const Row* Find(const char* id)
{
    for(const Row& r:Rows) if(!std::strcmp(r.id,id)) return &r;
    return nullptr;
}
const Row* Of(const Model& m) { return m.wagen; }

double Holds(const Row& w,double tyre,bool road,double snow,bool ice)
{
    const auto own=[&](int k,double other) { return w.hold[k]>0.?w.hold[k]:other; };
    if(ice) return own(3,tyre);
    // What it holds without snow, and what is left of that where it lies.
    const double bare=own(road?0:1,road?1.:std::min(tyre+.2*snow,.7));
    return w.hold[2]>0.?bare+(w.hold[2]-bare)*std::clamp(snow,0.,1.):w.hold[road?0:1]>0.?bare*(1.-.12*snow):tyre;
}
double Pace(const Row& w,bool road,double snow)
{
    const double bare=w.pace[road?0:1];
    return bare+(w.pace[2]-bare)*std::clamp(snow*1.6,0.,1.);
}

double Show::Span(const Row& w) const { return w.span+(w.deed.stretch!=0. && act>=0.?w.deed.stretch*std::sin(act/std::max(.05,w.deed.secs)*inner::Tau*3.)*Smooth(6.*Part(w))*Smooth(6.*(1.-Part(w))):0.); }
double Show::Part(const Row& w) const { return act<0.?0.:std::clamp(act/std::max(.05,w.deed.secs),0.,1.); }

Wagon Straight(const Row& w,const Pose& p,int i)
{
    const double c=std::cos(p.yaw),s=std::sin(p.yaw),back=w.hitch+w.span*(i+1)+w.tail*i;
    return {p.x-c*back,p.y-s*back,p.z-back*std::tan(std::clamp(p.pitch,-.6,.6)),p.yaw,p.pitch,0.};
}

int Behind(const Game& g,int ride,Slab (&out)[MostWagons])
{
    const Model& m=g.Ride(Vehicle(ride)); const Row* w=Of(m);
    if(!w || w->train<1) return 0;
    const Show& s=g.wagens; const bool his=s.ride==ride && s.wagons>0; const int many=std::min(his?s.wagons:w->train,MostWagons);
    for(int i=0;i<many;i++) {
        const Wagon q=his?s.train[size_t(i)]:Straight(*w,g.fleet[size_t(ride)],i);
        const double mid=(w->span-w->tail)*.5; Slab& b=out[i];                  // it stands about its axle, and that is not its middle
        b.x=q.x+std::cos(q.yaw)*mid; b.y=q.y+std::sin(q.yaw)*mid; b.z=q.z; b.yaw=q.yaw;
        b.halfL=(w->span+w->tail)*.5-.15; b.halfW=m.width*.46; b.high=std::clamp(m.width*.9,1.3,2.4);
    }
    return many;
}

const Jet* JetsOf(const char* id,int& count)
{
    using B=Blast;
    static const Jet rows[]={
        {"Motor",B::Fire,{-.93,.208,.59},{-1.,0.,.35},.8},
        {"Badkuip",B::Foam,{-1.20,-.22,.30},{-1.,-.15,.35},1.},{"Badkuip",B::Foam,{-1.20,.22,.30},{-1.,.15,.35},1.},
        {"Bed",B::Down,{-1.45,-.35,.55},{-1.,-.2,.4},1.},{"Bed",B::Down,{-1.45,.35,.55},{-1.,.2,.4},1.},
        {"Sneeuwscooter",B::Fire,{-1.50,.20,.32},{-1.,0.,.2},.8},
        {"Scooter",B::Fire,{-.93,.176,.20},{-1.,0.,.15},.6},
        {"Ballonquad",B::Fire,{-1.42,.24,.52},{-1.,0.,.2},.8},
        {"Dragster",B::Fire,{-2.51,-.71,1.04},{-.5,-.45,.9},.8},{"Dragster",B::Fire,{-2.51,.71,1.04},{-.5,.45,.9},.8},{"Dragster",B::Fire,{-2.38,-.71,1.04},{-.5,-.45,.9},.8},{"Dragster",B::Fire,{-2.38,.71,1.04},{-.5,.45,.9},.8},
        {"Dragster",B::Fire,{-2.24,-.71,1.04},{-.5,-.45,.9},.8},{"Dragster",B::Fire,{-2.24,.71,1.04},{-.5,.45,.9},.8},{"Dragster",B::Fire,{-2.11,-.71,1.04},{-.5,-.45,.9},.8},{"Dragster",B::Fire,{-2.11,.71,1.04},{-.5,.45,.9},.8},
        {"Zilverpijl",B::Fire,{-1.93,.48,.475},{-1.,.05,.05},.9},
        {"Tuktuk",B::Fire,{-1.34,.35,.26},{-1.,0.,.15},.7},
        {"Kampeerbus",B::Fire,{-2.42,.50,.33},{-1.,0.,.1},.8},
        {"Treintje",B::Fire,{1.56,0.,2.10},{-.45,0.,1.},1.},
        {"Roadtrain",B::Fire,{-1.14,-.98,3.52},{-.45,0.,1.},1.3},{"Roadtrain",B::Fire,{-1.14,.98,3.52},{-.45,0.,1.},1.3},
        {"Mijntruck",B::Fire,{2.6,-1.6,4.42},{-.45,0.,1.},1.6},
        {"Maaidorser",B::Fire,{-1.9,-.7,3.52},{-.45,0.,1.},1.2},
        {"Popcornwagen",B::Fire,{-1.83,.50,.35},{-1.,0.,.1},.8},{"Hotdogwagen",B::Fire,{-2.95,.40,.34},{-1.,0.,.1},.9},
        {"Bank",B::Fire,{-.92,-.62,.27},{-1.,0.,.1},.8},{"Bank",B::Fire,{-.92,.62,.27},{-1.,0.,.1},.8},
        {"Winkelwagen",B::Foam,{-.74,-.17,.58},{-1.,-.08,.05},1.2},{"Winkelwagen",B::Foam,{-.74,.17,.58},{-1.,.08,.05},1.2},
        {"Zijspan",B::Fire,{-1.12,-.30,.33},{-1.,0.,.15},.7},
        {"Spuitwagen",B::Fire,{-3.27,.60,.38},{-1.,0.,.1},1.},
        {"Blokkenwagen",B::Fire,{-1.66,-.52,1.42},{-1.,0.,.35},.9},{"Blokkenwagen",B::Fire,{-1.66,.52,1.42},{-1.,0.,.35},.9}};
    count=0; const Jet* first=nullptr;
    for(const Jet& j:rows) if(!std::strcmp(j.ride,id)) { if(!first) first=&j; ++count; }
    return first;
}

// ---- What comes off his rides.
void Loads::Stock(Game& g)
{
    const auto more=[&](Toy kind,int many) {
        for(int k=0;k<many;k++) { const int i=g.AddProp(kind,HomeX,HomeY,0.,1.,-1,HomeZ); g.props[size_t(i)].mine=g.props[size_t(i)].gone=true; stock.push_back(i); }
    };
    more(Toy::Bale,14); more(Toy::BrickYellow,30); more(Toy::Ball,6); more(Toy::Duck,18);
}
int Loads::Lay(Game& g,const Deed& d,const Pose& at,double speed,int n)
{
    const Pose& me=g.Player();
    int best=-1; double far=-1.;
    for(int i:stock) {
        const Prop& t=g.props[size_t(i)];
        if(int(t.kind)!=d.lays) continue;
        const double away=t.gone?1.e9:std::hypot(t.x-me.x,t.y-me.y);
        if(away>far) { far=away; best=i; }
    }
    if(best<0) return -1;
    Prop& old=g.props[size_t(best)];
    if(old.body>=0) { const body::Vec was=g.bodies.bodies[size_t(old.body)].x; g.bodies.Drop(old.body); g.bodies.WakeNear(was,1.4); }
    std::erase(g.swimmers,best);
    // Never all in the same spot, and never the same twice: he lays them in a row by driving on.
    const double c=std::cos(at.yaw),s=std::sin(at.yaw),part=d.many>1?((n*2)%d.many+.5)/d.many*2.-1.:0.,off=d.from[1]+d.wide*part,turn=.35*std::sin(2.4*n+1.7*laid);
    Prop t; t.kind=Toy(d.lays); t.size=d.big; t.mine=true; t.laid=true;
    t.x=t.hx=at.x+c*d.from[0]-s*off; t.y=t.hy=at.y+s*d.from[0]+c*off; t.z=t.hz=std::max(at.z+d.from[2],g.Floor(at.x,at.y,at.z+.5)+.05); t.yaw=t.hyaw=Wrap(at.yaw+turn);
    t.q=t.hq=body::Attitude(t.yaw,0.,0.); t.body=-1;
    old=t; g.Weigh(best); ++laid;
    body::Body& b=g.bodies.bodies[size_t(g.props[size_t(best)].body)];
    const double ahead=speed+d.out[0],aside=d.out[1]+d.wide*part*.5;
    b.v={c*ahead-s*aside,s*ahead+c*aside,d.out[2]}; b.w={-s*d.out[0]*.35,c*d.out[0]*.35,0.}; b.ghost=.45;
    g.bodies.Wake(g.props[size_t(best)].body); g.props[size_t(best)].awake=true;
    return best;
}

void Show::Board(Game& g)
{
    // The wagons he left somewhere stay as they were left, until he gets into something else that pulls.
    const Show old=*this;
    *this=Show{};
    const Row* w=Of(g.Ride());
    if(!w || (w->train==0 && w->deed.calls==0)) { ride=old.ride; wagons=old.wagons; train=old.train; return; }
    ride=int(g.active);
    if(old.ride==ride && old.wagons>=w->train && std::hypot(old.train[0].x-g.Player().x,old.train[0].y-g.Player().y)<w->hitch+w->span+1.5) { wagons=old.wagons; train=old.train; return; }
    wagons=w->train;
    for(int i=0;i<wagons;i++) { train[size_t(i)]=Straight(*w,g.Player(),i); train[size_t(i)].z=std::max(g.Floor(train[size_t(i)].x,train[size_t(i)].y,g.Player().z+.6),train[size_t(i)].z-1.5); }
}

void Show::Press(Game& g)
{
    const Row* w=Of(g.Ride());
    if(!w) return;
    const Deed& d=w->deed;
    Pose& p=g.fleet[g.active];
    if(d.keeps) { keeps=!keeps; act=0.; ++count; laid=0; return; }
    // Once more while it is busy: the big ones go on, the quick ones start again when they are nearly done.
    if(act>=0. && act<d.secs*(d.up>0. || d.loop || d.twirl!=0. || d.over!=0. || d.roll!=0. || d.rears>0. || d.tips!=0. || d.stretch!=0.?.86:.35)) return;
    if(d.loop && !(g.Flying() && g.airborne && loop<0.)) { act=0.; ++count; return; }
    act=0.; ++count; laid=0;
    if(d.calls>0) {
        const Row& r=*w;
        if(ride!=int(g.active)) { ride=int(g.active); wagons=0; }
        if(wagons<std::min(d.calls,MostWagons)) {
            // It comes out from under the one before it.
            const int i=wagons++;
            const Pose& at=p;
            train[size_t(i)]=i==0?Wagon{at.x-std::cos(at.yaw)*r.hitch*.5,at.y-std::sin(at.yaw)*r.hitch*.5,at.z,at.yaw,0.,0.}:train[size_t(i-1)];
            train[size_t(i)].vz=2.6;
        }
    }
    if(d.loop && (g.wens.oud || !Loop(g))) { loop=0.; loopZ=p.z; loopV=std::max(p.speed,g.Ride().drive.top*.62); beside=Framing{}; }
    if(d.up>0. && !g.Aloft()) {
        if(g.Sailing()) { p.vz=std::max(p.vz,d.up*.72); }
        else if(!g.airborne) { p.vz=d.up; g.airborne=true; g.motion.chassis.nod=g.motion.chassis.rock=0.; }
        else if(p.vz<d.up*.4) p.vz=d.up*.55;
    }
    if(d.push>0.) {
        const double most=g.Ride().drive.top*(1.+d.rush);
        if(p.speed>-2. && p.speed<most) p.speed=std::min(most,p.speed+d.push);
    }
}

void Show::Step(Game& g,const Control& c,double dt)
{
    const Row* w=Of(g.Ride());
    if(!w) { act=-1.; return; }
    aboard+=dt;
    // Whoever rides along and holds the button for forward pedals with him, and then it goes faster than one can ever go alone.
    mates=g.helper.With();
    const bool both=w->duo>0. && mates>0 && c.go>.1 && g.helper.Works();
    if(both && together<=0.) ++joined;
    together=Approach(together,both?1.:0.,dt/(both?.9:1.6));
    const Deed& d=w->deed;
    Pose& p=g.fleet[g.active];
    const double gas=std::clamp(c.go,0.,1.),steer=std::clamp(c.steer,-1.,1.);
    if(act>=0.) {
        act+=dt;
        if(d.lays>=0 && (keeps || !d.keeps)) for(;laid<d.many && act>=d.after+d.each*laid;++laid) g.loads.Lay(g,d,p,p.speed,laid);
        if(d.brakes>0. && g.Driving() && !g.airborne && act>.25) p.speed-=std::clamp(p.speed-6.,0.,d.brakes*dt);
        if(d.lifts>0. && g.Aloft() && g.airborne && act<d.secs) p.vz=std::max(p.vz,std::min(d.lifts,p.vz+d.lifts*3.*dt));
        if(act>=d.secs) act=-1.;
    }
    Draw(g,*w,dt); Blow(g,*w,dt);
    if(d.keeps) {
        // Nothing stands open while he drives: with the gas down it folds itself.
        if(keeps && w->gait!=Gait::Hops && gas>.1 && std::abs(p.speed)>2.) { keeps=false; act=0.; }
        open=Approach(open,keeps?1.:0.,dt/std::max(.2,d.secs));
    }
    // ---- What hops goes on hopping, as long as he wants to go somewhere. In the air it still goes on and turns.
    if(w->hops>0. && g.Driving()) {
        const double top=g.Ride().drive.top*(1.+.4*g.boost);
        if(!g.airborne) {
            ground+=dt;
            if(ground>.05 && (gas>.08 || std::abs(steer)>.4) && c.brake<.1 && act<0.) {
                const double fast=std::clamp(std::abs(p.speed)/std::max(1.,top),0.,1.);
                p.vz=w->hops*(.72+.5*fast); g.airborne=true; ground=0.; ++beat;
            }
        } else {
            ground=0.;
            if(p.speed<gas*top) p.speed=Approach(p.speed,gas*top,g.Ride().drive.power*.8*dt);
            else if(c.brake>.05) p.speed=Approach(p.speed,0.,14.*dt);
            p.yaw=Wrap(p.yaw+steer*g.Ride().drive.agility*1.1*dt);
            g.motion.slip*=std::exp(-dt*7.);             // and it goes where it looks: he lands facing the way he wants
        }
    }
    // ---- The wind in the sail. It never stands still: dead into the wind it still goes at half its speed.
    if(w->sail>0.) {
        const Breeze wind=g.Wind(4.);
        const double strong=std::hypot(wind.x,wind.y),way=std::atan2(wind.y,wind.x),rel=Wrap(way-p.yaw),off=std::abs(rel);
        const double blows=.80+.60*std::min(1.,strong/7.);
        const double from=.55+.55*Smooth((inner::Tau*.5-off)/1.35)-.14*Smooth((.7-off)/.7);
        const double goal=1.+w->sail*(std::clamp(from*blows,.5,1.4)-1.);
        pull+=(goal-pull)*(1.-std::exp(-dt*1.6));
        // It hangs away from the wind: close in when he goes against it, right out when he runs before it.
        const double out=.16+1.24*Smooth((inner::Tau*.5-off)/(inner::Tau*.5)),side=std::abs(std::sin(rel))<.10 && std::abs(boom)>.05?(boom<0.?-1.:1.):(rel<0.?-1.:1.);
        swing+=((side*out-boom)*22.-swing*6.4)*dt;
        boom+=swing*dt;
        const double push=std::sin(rel)*(.35+.65*std::min(1.,strong/7.))*w->sail;
        heel+=(push-heel)*(1.-std::exp(-dt*2.2));
    } else { pull=1.; heel=0.; }
}

// The ray of the saucer. Whatever lies loose under it comes up, goes round in the light and travels along, as long as the ray shines; then it falls.
void Show::Draw(Game& g,const Row& w,double dt)
{
    drawn=0;
    if(w.deed.draws<=0. || act<.25 || !g.Aloft()) return;
    const Pose& p=g.Player();
    const double floor=std::max(0.,g.Floor(p.x,p.y,p.z)),deep=p.z-floor;
    if(deep<2.5 || deep>30.) return;
    const double wide=1.1+w.deed.draws*deep,vx=p.speed*std::cos(p.yaw),vy=p.speed*std::sin(p.yaw);
    g.bodies.Near(p.x,p.y,wide+1.5,[&](int k) {
        body::Body& b=g.bodies.bodies[size_t(k)];
        if(b.tag!=body::Tag::Toy || b.mover || b.mass>.5 || b.id<0 || g.props[size_t(b.id)].held) return;
        const double dx=b.x.x-p.x,dy=b.x.y-p.y,far=std::max(.05,std::hypot(dx,dy)),down=p.z-b.x.z;
        if(down<0. || down>deep+1.5 || far>1.6+w.deed.draws*down+b.reach) return;
        g.bodies.Wake(k); b.touched=true; ++drawn;
        // Up to its own height under the belly, the one a little higher than the other, and round in a ring that gets narrower.
        // It comes loose slowly; once it hangs the ray holds it fast, or he flies away from under it.
        const double goal=p.z-1.9-b.reach-.45*(b.id%4),up=std::clamp((goal-b.x.z)*1.5,-3.,7.),ring=std::min(.7+.35*(b.id%3),wide),in=(ring-far)*2.2,round=1.9;
        const double grip=1.-std::exp(-dt*(4.+9.*std::clamp((b.x.z-floor)*.4-.6,0.,1.))),nx=dx/far,ny=dy/far;
        b.v.x+=(vx+nx*in-ny*round-b.v.x)*grip; b.v.y+=(vy+ny*in+nx*round-b.v.y)*grip;
        b.v.z+=body::Gravity*dt+(p.vz+up-b.v.z)*grip;
        b.w=b.w*(1.-.6*grip); b.w.z+=1.4*grip;
    });
}

// The wind behind a great propeller. It pulls at everything as the air does at whatever flies (body::Body::drag): a ball takes off, a duck slides away, a crate stays.
void Show::Blow(Game& g,const Row& w,double dt)
{
    blown=0;
    if(w.deed.blows<=0. || act<0.) return;
    const Pose& p=g.Player(); const Model& m=g.Ride(); const double c=std::cos(p.yaw),s=std::sin(p.yaw),reach=16.,full=std::min(1.,std::min(act/.3,(w.deed.secs-act)/.5));
    const double x=p.x-c*m.length*.45,y=p.y-s*m.length*.45,z=p.z+1.;
    g.bodies.Near(x-c*reach*.5,y-s*reach*.5,reach*.62,[&](int k) {
        body::Body& b=g.bodies.bodies[size_t(k)];
        if(b.tag!=body::Tag::Toy || b.mover || b.drag<=0. || b.id<0 || g.props[size_t(b.id)].held) return;
        const double dx=b.x.x-x,dy=b.x.y-y,behind=-dx*c-dy*s,aside=std::abs(-dx*s+dy*c),up=std::abs(b.x.z-z);
        if(behind<-.2 || behind>reach || std::max(aside,up)>1.3+.22*behind+b.reach) return;
        // Slower the further away; and a little to the side and up, as the jet gets wider.
        const double fast=w.deed.blows*full/(1.+.09*behind); const body::Vec air{-c*fast+(dx+c*behind)*.5,-s*fast+(dy+s*behind)*.5,fast*.10},rel=air-b.v;
        const double push=b.drag*std::sqrt(body::Dot(rel,rel));
        if(push*fast<3.) return;                                  // too heavy: it does not budge
        g.bodies.Wake(k); b.touched=true; ++blown;
        b.v=b.v+rel*std::min(.5,push*dt);
    });
}

// How long the round is: about three seconds of flying, for a fast one as well.
// (With the turbo it is flown faster, not larger: or he would be a speck at the top.)
static double Round(const Game& g,double v) { return std::clamp((g.wens.oud?v:std::min(v,g.Ride().drive.top))*2.5,60.,g.wens.oud?150.:380.); }
bool Show::Loop(Game& g)
{
    if(loop>=0. || !g.Flying() || !g.airborne || g.roll>0.) return false;
    const Pose& p=g.Player();
    const double v=std::max(p.speed,g.Ride().drive.top*.62),r=Round(g,v)/inner::Tau,half=.5*std::max(g.Ride().width,g.Ride().length);
    if(p.z-std::max(0.,g.Floor(p.x,p.y,p.z))<5.) return false;
    // It needs the air over it, and what lies under the way out must not be higher than the way in.
    for(int k=0;k<16;k++) {
        const double a=k*inner::Tau/16.,d=r*std::sin(a),x=p.x+std::cos(p.yaw)*d,y=p.y+std::sin(p.yaw)*d,z=p.z+r*(1.-std::cos(a));
        if(z>865. || Terrain(x,y)+4.>z || g.Obstructed(x,y,z-1.,half,3.)) return false;
    }
    loop=0.; loopZ=p.z; loopV=v;
    // From where the whole round is to be seen, half behind him still. The lens stays where it stands and as high as it was: so it looks up
    // at it. It turns along with him part of the way (sight::LoopEyes) through a narrower lens, and therefore stands much nearer.
    beside=Framing{};
    const double rest=p.z+7.*std::clamp(std::max(g.Ride().length/7.6,g.Ride().width/12.5),.82,5.2)+sight::LoopRise*r;
    for(double way:{1.,-1.}) {
        Framing f; f.hold=true; f.x=p.x; f.y=p.y; f.z=p.z+r; f.yaw=Wrap(p.yaw+way*sight::LoopAside);
        sight::Point eye;
        for(f.away=std::max(1.1*r,1.6*half)+half;f.away<260.;f.away*=1.05) {
            f.tilt=std::asin(std::clamp((f.z-rest)/f.away,-.4,.75)); eye=sight::Point{f.x,f.y,f.z}+sight::Along(f.yaw,f.tilt)*-f.away;
            bool all=true;
            for(int k=0;k<16 && all;k++) { const double a=k*inner::Tau/16.; all=sight::Follows(f,eye,{p.x+std::cos(p.yaw)*r*std::sin(a),p.y+std::sin(p.yaw)*r*std::sin(a),p.z+r*(1.-std::cos(a))+1.},.4*half); }
            if(all) break;
        }
        if(beside.hold && (Terrain(eye.x,eye.y)>rest-3. || g.Obstructed(eye.x,eye.y,rest,1.5,2.))) continue;
        beside=f; if(way>0. && Terrain(eye.x,eye.y)<rest-3. && !g.Obstructed(eye.x,eye.y,rest,1.5,2.)) break;
    }
    return true;
}

// A looping: round once, nose up, and out again exactly as he went in.
bool Show::Looping(Game& g,double dt)
{
    if(loop<0.) return false;
    Pose& p=g.fleet[g.active];
    const Row* w=Of(g.Ride());
    if(g.wens.oud?!w || !w->deed.loop || !g.airborne:!g.Flying() || !g.airborne) { loop=-1.; height=0.; return false; }
    const double round=Round(g,loopV);                             // metres along the way
    // Slower over the top, as it is.
    const double pace=loopV*(1.-(g.wens.oud?.28:1.-.72*std::min(1.,g.Ride().drive.top/loopV))*std::sin(loop*.5)*std::sin(loop*.5));
    loop+=pace/round*inner::Tau*dt;
    if(loop>=inner::Tau) { loop=-1.; height=0.; p.speed=loopV; p.vz=0.; if(!g.wens.oud) { g.aloft.lift=g.aloft.nod=0.; g.stuurhand.vlucht.Stays(g,loopZ); } return false; }
    const double c=std::cos(loop),s=std::sin(loop);
    // Move() takes it ahead by its speed: what the looping goes less than that is taken off here.
    p.speed=loopV;
    p.x+=(pace*c-loopV)*std::cos(p.yaw)*dt; p.y+=(pace*c-loopV)*std::sin(p.yaw)*dt;
    p.z+=pace*s*dt; p.vz=0.;
    height=round/inner::Tau*(1.-c);
    p.pitch+=(0.-p.pitch)*(1.-std::exp(-dt*4.)); p.bank+=(0.-p.bank)*(1.-std::exp(-dt*6.));
    if(g.wens.oud) g.framing.range=std::max(g.framing.range,16.*std::sin(loop*.5));
    else if(loop<sight::LoopOut && beside.hold) { g.framing=beside; }        // the picture stands still beside it, and is behind him again when he comes out
    return true;
}

void Show::Follow(Game& g,double dt)
{
    const Row* w=Of(g.Ride());
    if(!w) { lean=tip=0.; return; }
    const Pose& p=g.Player();
    roll+=p.speed*dt;
    if(w->leans>0.) {
        // Into the bend, as far as the bend asks for it. In the air it comes upright.
        const double v=std::abs(p.speed),rate=g.Sailing() || g.Aloft()?0.:g.motion.yawRate;
        const double want=std::clamp(std::atan(v*rate/13.)*w->leans/.8,-w->leans,w->leans)*(g.airborne?.4:1.);
        const double quick=11.;
        tip+=((want-lean)*quick*quick-2.*.8*quick*tip)*dt;
        lean+=tip*dt;
    } else lean=tip=0.;
    if(ride!=int(g.active) || wagons<1) return;
    // ---- Each hangs on the hook of the one before it, and its own axle rolls after that.
    double hx=p.x-std::cos(p.yaw)*w->hitch,hy=p.y-std::sin(p.yaw)*w->hitch,hz=p.z-w->hitch*std::sin(p.pitch);
    double yaw=p.yaw;
    const double span=Span(*w);
    const bool wet=g.Sailing();
    for(int i=0;i<wagons;i++) {
        Wagon& t=train[size_t(i)];
        double dx=hx-t.x,dy=hy-t.y,far=std::hypot(dx,dy);
        if(far>w->span+25.) { t=Straight(*w,p,i); t.z=std::max(t.z,g.Floor(t.x,t.y,p.z+1.)); dx=hx-t.x; dy=hy-t.y; far=std::hypot(dx,dy); }     // he was put somewhere else
        if(far<1e-4) { dx=std::cos(yaw); dy=std::sin(yaw); far=1.; }
        const bool chick=w->deed.calls>0;
        if(chick) {
            // A duckling paddles after it by itself: it hurries when it falls behind, and never nearer than its own place.
            const double gap=far-w->span;
            if(gap>0.) { const double go=std::min(gap,(1.2+4.2*gap)*dt); t.x+=dx/far*go; t.y+=dy/far*go; }
            const double want=std::atan2(dy,dx);
            t.yaw=Wrap(t.yaw+Wrap(want-t.yaw)*(1.-std::exp(-dt*7.)));
        } else {
            // Not further round than a hook goes.
            double want=std::atan2(dy,dx);
            const double most=1.35,bent=Wrap(want-yaw);
            if(std::abs(bent)>most) want=Wrap(yaw+std::copysign(most,bent));
            t.yaw=want;
            t.x=hx-std::cos(want)*span; t.y=hy-std::sin(want)*span;
        }
        double floor=wet?g.Surf(t.x,t.y,chick?2.:0.,Game::OwnWake).z+Afloat:g.Floor(t.x,t.y,std::max(t.z,hz)+.6);
        if(!wet && floor<-.2 && w->floats) floor=Afloat;
        t.vz-=15.*dt; t.z+=t.vz*dt;
        // It never comes loose: what flies over a jump takes the rest along.
        const double top=hz+.75*w->span,low=hz-.75*w->span;
        if(!chick) { if(t.z<low) { t.z=low; t.vz=std::max(t.vz,0.); } if(t.z>top) { t.z=top; t.vz=std::min(t.vz,0.); } }
        if(t.z<=floor) {
            const double up=floor-t.z; t.z+=std::min(up,std::max(.02,(2.+.5*std::abs(p.speed))*dt)); if(up<.5) t.vz=std::max(0.,t.vz)*.2;
            if(up>=.5) { t.z=floor; t.vz=0.; }
        }
        const double steep=std::clamp(std::atan2(hz-t.z,w->span),-.7,.7);
        t.pitch+=(steep-t.pitch)*(1.-std::exp(-dt*9.));
        hx=t.x-std::cos(t.yaw)*w->tail; hy=t.y-std::sin(t.yaw)*w->tail; hz=t.z-w->tail*std::sin(t.pitch); yaw=t.yaw;
    }
}

Show::Tilted Show::Turned(const Row& w) const
{
    Tilted t; t.lean=lean;
    if(w.sail>0. && w.gait!=Gait::Sails && w.gait!=Gait::Paddles) t.lean+=.20*heel;
    if(loop>=0.) t.pitch+=loop;
    if(act<0.) return t;
    const Deed& d=w.deed;
    const double u=Part(w),turn=inner::Tau*inner::Ease(u);
    if(d.twirl!=0.) t.yaw+=turn*d.twirl;
    if(d.over!=0.) t.pitch-=turn*d.over;
    if(d.roll!=0.) t.roll+=turn*d.roll;
    if(d.tips!=0.) {
        const double how=Smooth(u/.20)*(1.-Smooth((u-.80)/.20))*(1.+.10*std::sin(act*7.));
        t.lean+=d.tips*how; if(d.rears<0.) t.rear+=d.rears*how;              // with one wheel in front its nose goes down along, or that one hangs in the air
    }
    if(d.rears>0.) t.rear+=d.rears*Smooth(u/.22)*(1.-Smooth((u-.72)/.28));
    return t;
}

// ---------------------------------------------------------------- the pieces
namespace
{
const Piece Pieces[]={
#define WAGEN_PART(Ride,Name,How,Ax,Ay,Az,Bx,By,Bz,Amount,Rate,Phase,On,Coat,Clear) {Ride,Name,Move::How,{Ax,Ay,Az},{Bx,By,Bz},Amount,Rate,Phase,On,Coat,Clear},
#include "IslandWagensParts.inl"
    {"","",Move::Fixed,{0.,0.,0.},{0.,0.,1.},0.,0.,0.,"",false,false}};
const Place Seats[]={
#define WAGEN_SEAT(Ride,X,Y,Z,Back,Wheel,Stands,Yaw) {Ride,X,Y,Z,Back,Wheel,Stands,Yaw},
#include "IslandWagensParts.inl"
    {"",0.,0.,0.,0.,false,false,0.}};
struct Size { const char* ride; double high; };
const Size Sizes[]={
#define WAGEN_SIZE(Ride,High) {Ride,High},
#include "IslandWagensParts.inl"
    {"",0.}};
struct Named { const char* ride; const char* word; };
const Named Words[]={
    {"Motor","Wheelie"},{"Skateboard","Kickflip"},{"Badkuip","Schuimbad"},{"Bed","Trampoline"},{"Sneeuwscooter","Sneeuwwolk"},{"Slee","Afzetten"},{"Hovercraft","Tollen"},
    {"Badeend","Kwak"},{"Dubbeldekker","Looping"},{"Tapijt","Toverrol"},{"Scooter","Bellenblaas"},{"Bakfiets","Tringeling"},{"Tandem","Samen trappen"},{"Rolschaatsen","Pirouette"},
    {"Ballonquad","Stuiteren"},{"Dragster","Remparachute"},{"Zilverpijl","Vlammen"},{"Tuktuk","Op twee wielen"},{"Kampeerbus","Kamperen"},{"Treintje","Stoomfluit"},
    {"Roadtrain","Toeteren"},{"Mijntruck","Kiepen"},{"Maaidorser","Strobalen"},{"Popcornwagen","Popcorn"},{"Hotdogwagen","Ketchup"},{"Bank","Relaxen"},{"Winkelwagen","Colaraket"},
    {"Schoen","Stampen"},{"Skippybal","Superspring"},{"Monowiel","Over de kop"},{"Hamsterbal","Stuiteren"},{"Zeilwagen","Windvlaag"},{"Bobslee","Aanduwen"},{"Hondenslee","Awoe"},
    {"Pistenbully","Sneeuwkanon"},{"Rupsauto","Toeteren"},{"Zwaan","Hartjes"},{"Kajak","Omrollen"},{"Catamaran","Bol zeil"},{"Vleugelboot","Vliegen"},{"Moerasboot","Blazen"},
    {"Sleepboot","Waterkanon"},{"Vikingschip","Trommelen"},{"Surfplank","Mega golf"},{"Zweefvliegtuig","Warme lucht"},{"Deltavlieger","Confetti"},{"Gyrocopter","Opspringen"},
    {"Stuntjet","Rood wit blauw"},{"Luchtschip","Eendjesregen"},{"Jetpack","Schroef"},{"Drone","Salto"},{"Schotel","Trekstraal"},{"Zijspan","Zijspan omhoog"},{"Spuitwagen","Ladder uit"},{"Harmonicabus","Harmonica"},{"Blokkenwagen","Word een robot"},{"Blokkenrobot","Word een auto"},{"",""}};
const Holdfast Holdfasts[]={
#define WAGEN_GRASP(Ride,Kind,X,Y,Z,Half,Tilt,Ahead,Out,Up,Elbows) {Ride,Grasp::Kind,X,Y,Z,Half,Tilt,Ahead,Out,Up,Elbows},
#include "IslandWagensParts.inl"
    {"",Grasp::Wheel,0.,0.,0.,0.,0.,0.,0.,0.,0.}};
const Guest Guests[]={
#define WAGEN_GUEST(Ride,X,Y,Z,Back,How,Yaw) {Ride,X,Y,Z,Back,Sits::How,Yaw},
#include "IslandWagensParts.inl"
    {"",0.,0.,0.,0.,Sits::Sits,0.}};
const Guest Dogs[]={
#define WAGEN_DOG(Ride,X,Y,Z,Yaw,How) {Ride,X,Y,Z,0.,Sits::How,Yaw},
#include "IslandWagensParts.inl"
    {"",0.,0.,0.,0.,Sits::Sits,0.}};
template<typename T,size_t N> const T* Search(const T (&list)[N],const char* id,int k=0)
{
    for(size_t i=0;i+1<N;i++) if(!std::strcmp(list[i].ride,id) && k--==0) return &list[i];
    return nullptr;
}
}
const Piece* PiecesOf(const char* id,int& count)
{
    const Piece* first=Search(Pieces,id);
    count=0;
    if(first) while(!std::strcmp(first[count].ride,id)) ++count;
    return first;
}
const Place* SeatFor(const char* id) { return Search(Seats,id); }
double Tall(const char* id) { const Size* s=Search(Sizes,id); return s?s->high:0.; }
double Reach(const Model& m) { const Row* w=Of(m); const double own=std::max(m.length,m.width); return w?own+w->train*(w->span+w->tail):own; }
// Found by Tools/wagens/beeld.py --zoek: the nearest place from which the ride hides about a tenth of the way ahead, 12 to 60 metres off (the mine truck and
// the ships more: they are that big; at the ship of the Vikings he looks along under the sail). Behind the two trains it hangs over the second wagon, so that he sees the engine over the roof of the first.
static const Lens Lenses[]={{"Badkuip",5.3,2.4,1.2},{"Badeend",8.,3.6,1.8},{"Tuktuk",6.,2.5,1.2},{"Kampeerbus",7.6,2.9,1.2},{"Treintje",12.,4.2,1.35},{"Roadtrain",21.5,7.7,2.6},{"Mijntruck",22.5,11.4,6.05},
    {"Popcornwagen",7.8,3.4,1.65},{"Hotdogwagen",7.6,2.7,.95},{"Monowiel",5.6,2.4,1.2},{"Hamsterbal",5.8,2.7,1.4},{"Pistenbully",10.8,4.6,2.19},{"Rupsauto",14.5,5.1,1.65},{"Maaidorser",15.2,6.4,3.},
    {"Zwaan",7.2,3.,1.4},{"Moerasboot",8.2,3.5,1.6},{"Sleepboot",17.2,7.6,3.76},{"Vikingschip",12.4,3.4,.75},{"Spuitwagen",9.8,4.3,2.1},{"Harmonicabus",18.5,7.1,2.7},
    // The small ones that fly: as close behind him as a kart, or he is a dot over the land.
    {"Tapijt",6.4,2.6,.8},{"Jetpack",5.4,2.3,.8},{"Drone",8.6,3.2,.8},{"Luchtschip",30.,10.,3.},
    // Up a steep slope the one on the runners behind his dogs fell out of the picture.
    {"Hondenslee",10.4,3.7,1.25},
    // A robot of five metres walks as high as a house front: from behind its shoulder he sees the street before its feet.
    {"Blokkenwagen",9.2,3.9,1.7},{"Blokkenrobot",12.6,6.3,3.5},{"",0.,0.,0.}};
const Lens* LensFor(const char* id) { return Search(Lenses,id); }
const char* Word(const char* id) { const Named* n=Search(Words,id); return n?n->word:""; }
const Holdfast* HoldFor(const char* id) { return Search(Holdfasts,id); }
const Guest* GuestFor(const char* id,int k) { return Search(Guests,id,k); }
const Guest* DogFor(const char* id) { return Search(Dogs,id); }
const Pet::Place3* DogPlace(const char* id)
{
    constexpr size_t many=sizeof(Dogs)/sizeof(Dogs[0]);
    static const std::array<Pet::Place3,many> told=[] {
        std::array<Pet::Place3,many> all{};
        for(size_t i=0;i<many;i++) { const Guest& d=Dogs[i]; all[i]={d.ride,d.how==Sits::Seat || d.how==Sits::Sits?Pet::Perch::Seat:Pet::Perch::Stand,d.x,d.y,d.z,d.yaw}; }
        return all;
    }();
    for(size_t i=0;i+1<many;i++) if(!std::strcmp(told[i].id,id)) return &told[i];
    return nullptr;
}

Moved MovedBy(const Piece& p,const Does& d,double& spun,double dt)
{
    // How far a trick has something open: once there and back, or as often as its rate says; of one that stays, as far as it is.
    const auto part=[&] {
        if(d.keeps) return Smooth(d.open);
        if(d.act<0.) return 0.;
        const double u=std::clamp(d.act,0.,1.);
        if(p.rate>1.5) { const double s=std::sin(inner::Tau*.5*p.rate*u); return s*s; }
        return Smooth(u/.18)*(1.-Smooth((u-.74)/.26));
    };
    switch(p.move) {
    case Move::Steer: return {p.amount*d.steer,0.};
    case Move::Spin: spun=Wrap(spun+std::copysign(1.,p.rate)*d.whirl*(p.amount+std::abs(p.rate)*d.gas)*dt); return {spun,0.};
    case Move::Drive: spun=Wrap(p.amount*d.roll); return {spun,0.};
    case Move::Sway: return {p.amount*std::sin(d.time*p.rate+p.phase)*(.18+.82*std::min(1.,std::abs(d.speed)/9.)),0.};
    case Move::Act: return {p.amount*part(),0.};
    case Move::Arm: return {0.,p.amount*part()};
    case Move::Slide: return {0.,p.amount>0.?p.amount*(d.roll/p.amount-std::floor(d.roll/p.amount)):0.};
    case Move::Boom: return {p.amount*d.boom,0.};
    case Move::Bob: return {0.,p.amount*std::sin(d.time*p.rate+p.phase)};
    case Move::Gas: return {p.amount*d.gas,0.};
    case Move::Wind: return {p.amount*d.heel,0.};
    case Move::Fold: return {p.amount*Smooth(d.fold),0.};
    case Move::Clip: return {d.act<0.?0.:p.amount*Smooth(d.act),0.};
    case Move::Grow: {
        // A little too far and back again, as a sail that catches the wind.
        const double k=part();
        return {0.,0.,k<=0.?0.:k*(1.+.16*std::sin(inner::Tau*.5*std::min(1.,k*1.02)))};
    }
    default: return {};
    }
}
}
