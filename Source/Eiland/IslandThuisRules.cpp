// What his own house remembers and does (IslandThuisRules.h).
#include "IslandThuisRules.h"
#include "IslandSim.h"
#include "IslandSolid.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace island
{
namespace
{
constexpr double Half=3.14159265358979323846;
constexpr double DoorWest=-10.4,DoorEast=-8.,DoorInner=-7.7,DoorOuter=-7.04;       // the opening in the wall of books
}

// What is measured as a wall in his house and shuts him out. The house has a plan of its own (IslandHouse.inl); the measured walls only fill what that leaves open.
// In the cinema that were the long curtain along the glass side and a lamp in the aisle: beside the chairs 67 and 75 centimetres were left, too narrow to get
// to his chair without hooking. A curtain gives way, and behind it stands the real wall.
void OwnHome(const std::string& mesh,std::vector<Cut>& cuts)
{
    const auto drop=[&](auto what) { cuts.erase(std::remove_if(cuts.begin(),cuts.end(),what),cuts.end()); };
    if(mesh=="SM_Guest") drop([](const Cut& c) { return c.x>9.5f && c.y>-20.4f && c.y<-7.5f; });
    if(mesh=="SM_GlassIn") drop([](const Cut& c) { return std::abs(c.x-2.88f)<.3f && std::abs(c.y+13.f)<.5f && c.low>4.5f; });
}

std::string Thuis::Save() const
{
    char text[48];
    std::snprintf(text,sizeof(text),"%x,%d",been,cakes);
    return text;
}

void Thuis::Load(const std::string& words)
{
    been=0; cakes=0;
    char* end=nullptr;
    const unsigned long seen=std::strtoul(words.c_str(),&end,16);
    been=uint32_t(seen)&((1u<<TripCount)-1u);
    if(end && *end==',') cakes=int(std::clamp(std::strtol(end+1,nullptr,10),0l,99999l));
}

int Thuis::Visit(const Game& g)
{
    const Pose& me=g.Player();
    for(int i=0;i<TripCount;i++) {
        if(been>>i&1u) continue;
        const Pose at=Trip(i).start;
        if(std::hypot(me.x-at.x,me.y-at.y)<55.) { been|=1u<<i; return i; }
    }
    return -1;
}

double Thuis::Around() { return 2.*(RailX1-RailX0+RailY1-RailY0)-8.*RailBend+2.*Half*RailBend; }

void Thuis::Rail(double s,double& x,double& y,double& yaw)
{
    // From the north-west corner to the east, and on with the clock as seen from above (y runs south).
    const double wide=RailX1-RailX0-2.*RailBend,deep=RailY1-RailY0-2.*RailBend,turn=Half*.5*RailBend;
    s=std::fmod(s,Around()); if(s<0.) s+=Around();
    const double side[4]={wide,deep,wide,deep};
    const double startX[4]={RailX0+RailBend,RailX1,RailX1-RailBend,RailX0},startY[4]={RailY0,RailY0+RailBend,RailY1,RailY1-RailBend};
    for(int i=0;i<4;i++) {
        const double way=i*Half*.5,c=std::cos(way),n=std::sin(way);
        if(s<=side[i] || (i==3 && s<=side[i]+1.e-9)) { x=startX[i]+c*s; y=startY[i]+n*s; yaw=way; return; }
        s-=side[i];
        if(s<=turn || i==3) {
            const double a=std::min(s,turn)/RailBend,endX=startX[i]+c*side[i],endY=startY[i]+n*side[i];
            x=endX+RailBend*(c*std::sin(a)-n*(1.-std::cos(a))); y=endY+RailBend*(n*std::sin(a)+c*(1.-std::cos(a))); yaw=way+a; return;
        }
        s-=turn;
    }
}

void Thuis::Roll(double dt,bool awake)
{
    hurry=std::max(0.,hurry-dt); if(geleid) return;
    const double want=!awake?0.:hurry>0.?2.1:.8;
    pace+=(want-pace)*(1.-std::exp(-dt*1.6));
    train=std::fmod(train+pace*dt,Around());
}

bool Thuis::Bake()
{
    if(baking>=0.) return false;
    baking=0.; recipe=cakes%Recipes;
    return true;
}

bool Thuis::Bakes(double dt)
{
    if(baking<0.) return false;
    const double was=baking;
    baking+=dt;
    const bool lands=was<Lands && baking>=Lands;
    if(lands) cakes++;
    if(baking>=Over) baking=-1.;
    return lands;
}

void Thuis::Door(Game& g,double dt)
{
    open=std::max(0.,open-dt);
    Pose& me=g.fleet[Foot];
    const double x=me.x-HomeX,y=me.y-HomeY,z=me.z-HomeZ;
    if(g.active!=Foot || std::abs(z-5.)>1.6 || x<DoorWest-1.4 || x>DoorEast+1.4) return;
    if(y<DoorInner && y>DoorInner-2.4) open=std::max(open,1.4);                    // from inside it opens by itself
    if(x<DoorWest-.4 || x>DoorEast+.4) return;
    const double reach=.38;
    if(Open()) { if(y>DoorInner-.8 && y<DoorOuter+.8) open=std::max(open,1.); return; }     // never shut on him
    if(y>=DoorInner && y<DoorOuter+reach) {
        me.y=HomeY+DoorOuter+reach;
        if(std::sin(me.yaw)<-.3) me.speed=std::min(me.speed,.6);
    }
}

int Thuis::Key(double x,double y,double z)
{
    if(std::abs(y)>KeyHalf || std::abs(z)>.35) return -1;
    const int i=int(std::floor((x-KeyX)/KeyWide));
    return i>=0 && i<Keys?i:-1;
}

double Thuis::Note(int key)
{
    constexpr int scale[Keys]={0,2,4,5,7,9,11,12};
    return std::pow(2.,scale[std::clamp(key,0,Keys-1)]/12.);
}
}
