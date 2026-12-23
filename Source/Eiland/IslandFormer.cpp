// The island as it was until 22 December 2026, with the numbers of that time: the ground of the places that moved (IslandSites.inl) still comes from it, and what was
// saved on it finds its height here (IslandBuild.cpp). Nothing of it is changed any more. The constants below hide those of IslandSim.h, which say where a place lies now.
#include "IslandSim.h"
#include "IslandDinoLand.h"
#include "IslandSites.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "IslandSnel.h"

namespace island
{
namespace former
{
using std::abs;
using std::clamp;
using std::max;
using std::min;
namespace
{
constexpr double CircuitX=-3050., CircuitY=2450.;
constexpr double VolcanoX=3150., VolcanoY=2500., LavaHeight=93.;
constexpr double TreasureX=-80., TreasureY=3380.;
constexpr double CastleX=1200., CastleY=2400.;
constexpr double FarmX=-1150., FarmY=-470.;
constexpr double BeachX=-3700., BeachY=20.;
constexpr double SummitX=-260., SummitY=-2400., SummitTop=470.;
constexpr double VillageX=3040., VillageY=-300.;
constexpr double TownX=-1060., TownY=335.;
constexpr double WestX=1600., WestY=-1700., WestHigh=96.;
constexpr double WinterX=-520., WinterY=-1905., WinterHigh=224.;
constexpr double LaunchX=3500., LaunchY=15.;
constexpr double PassWest=-1200., PassEast=871.;
constexpr double TrackStartX=-2850., TrackStartY=150.;
constexpr Lake Lakes[]={{-2070.,-1410.,610.,391.,-1.},{2210.,1360.,730.,435.,1.}};

constexpr double Tau = 6.283185307179586;
double Square(double a) { return a*a; }
double Ease(double p)
{
    p = clamp(p, 0., 1.);
    return p*p*(3.-2.*p);
}
double Hill(double x, double y, double cx, double cy, double rx, double ry)
{
    return Square(max(0., 1. - Square((x-cx)/rx) - Square((y-cy)/ry)));
}
double Hash(int x,int y)
{
    uint32_t h=uint32_t(x)*1619U+uint32_t(y)*31337U+1500450271U;
    h=(h^(h>>13))*1274126177U;
    return double(h^(h>>16))/4294967295.;
}
double Noise(double x,double y)
{
    const int ix=int(std::floor(x)),iy=int(std::floor(y));
    const double u=Ease(x-ix),v=Ease(y-iy);
    return (Hash(ix,iy)*(1.-u)+Hash(ix+1,iy)*u)*(1.-v)+
           (Hash(ix,iy+1)*(1.-u)+Hash(ix+1,iy+1)*u)*v;
}
// A smooth curve through a few points, cut into short pieces.
std::vector<Waypoint> Curve(const std::vector<Waypoint>& p,bool closed,double piece)
{
    std::vector<Waypoint> out;
    const int n=int(p.size()),legs=closed?n:n-1;
    const auto at=[&](int i) -> const Waypoint& { return closed?p[(i%n+n)%n]:p[clamp(i,0,n-1)]; };
    for(int k=0;k<legs;k++) {
        const Waypoint &a=at(k-1),&b=at(k),&q=at(k+1),&d=at(k+2);
        const int pieces=max(2,int(std::hypot(q.x-b.x,q.y-b.y)/piece));
        for(int i=0;i<pieces;i++) {
            const double t=double(i)/pieces;
            const auto mix=[&](double e,double u,double v,double w) {
                return .5*(2.*u+(v-e)*t+(2.*e-5.*u+4.*v-w)*t*t+(3.*u-e-3.*v+w)*t*t*t);
            };
            out.push_back({mix(a.x,b.x,q.x,d.x),mix(a.y,b.y,q.y,d.y),b.z+(q.z-b.z)*Ease(t)});
        }
    }
    if(!closed) out.push_back(p.back());
    return out;
}
}

// The mountain road and the side roads as they were: only Former() still knows them. Where the roads run now: CountryRoads() (IslandShape.cpp).
static double MountainRoad(double x)
{
    const double t=clamp((x-PassWest)/(PassEast-PassWest),0.,1.);
    return -892.-std::sin(Tau*t*.5)*(966.+170.*std::sin(Tau*2.*t)+63.*std::sin(Tau*4.*t));
}
static double MountainGrade(double x)
{
    return Ground+211.*Square(std::sin(Tau*.5*clamp((x-PassWest)/(PassEast-PassWest),0.,1.)));
}
namespace {
// Islands out at sea. The flat one carries the circuit, the cone is the volcano,
// the third has a hill for the treasure and the fourth a low mound for the castle.
struct Isle { double x,y,rx,ry; int sort; };
const Isle Isles[]={{CircuitX,CircuitY,390.,235.,0},{VolcanoX,VolcanoY,320.,300.,1},
                    {TreasureX,TreasureY,190.,150.,2},{CastleX,CastleY,150.,130.,3}};
bool Offshore(double x,double y,double& h)
{
    for(const Isle& i:Isles) {
        const double a=(x-i.x)/i.rx,b=(y-i.y)/i.ry;
        if(abs(a)>1.2 || abs(b)>1.2) continue;
        const double turn=std::atan2(b,a);
        const double d=std::hypot(a,b)*(1.+.04*std::sin(turn*5.+i.x)+.025*std::sin(turn*9.+1.));
        if(d>=1.1) continue;
        const double shore=i.sort==0?13.:i.sort==1?7.:5.;
        h=-4.+(Ground+4.)*Ease((1.-d)*shore);
        if(i.sort==1) {
            // The lava lies in a crater well below the rim.
            const double cone=clamp((.74-d)/.58,0.,1.);
            h+=128.*std::pow(cone,1.35)-(128.-LavaHeight+3.)*Ease((.15-d)/.09);
        }
        if(i.sort==2) h+=17.*Hill(a,b,-.2,.12,.42,.42)*Ease((1.-d)*5.);
        if(i.sort==3) {
            h+=3.2*Ease((.8-d)*6.);
            // The moat round the castle: straight down along the walls, and a bank on the outside that he can walk out of. The road
            // to the gate goes over it on a bridge.
            const double q=max(abs(x-i.x),abs(y-i.y));
            if(q>32.4 && q<50.) h-=2.1*(q<44.5?clamp((q-32.4)/1.6,0.,1.):clamp((50.-q)/5.5,0.,1.));
        }
        return true;
    }
    return false;
}
}

// Find the cross section normal to the pass. Offsetting only Y on
// diagonal sections placed the downhill lane over a metre below the road.
static double PassGround(double x,double y,double h)
{
    double u=clamp(x,PassWest,PassEast);
    for(int k=0;k<6;k++) {
        const double a=max(PassWest,u-.02), b=min(PassEast,u+.02);
        const double d=(MountainRoad(b)-MountainRoad(a))/(b-a);
        const double shift=(x-u+d*(y-MountainRoad(u)))/(1.+d*d);
        u=clamp(u+shift,PassWest,PassEast);
        if(abs(shift)<.00001) break;
    }
    const double away=std::hypot(x-u,y-MountainRoad(u));
    if(away>=30.) return h;
    const double at=MountainGrade(u);
    return at+(h-at)*Ease((away-9.)/21.);
}
static const std::vector<Waypoint>& OldSide(int index);
static const std::vector<Waypoint>& TrackLine();
static double Desert(double x,double y)
{
    if(x<760. || y>-700.) return 0.;
    return 1.-Ease((std::hypot((x-1950.)/1180.,(y+1830.)/985.)-.8)/.2);
}

// The ground beside the side roads runs up or down to them.
static double Paved(double x,double y,double h)
{
    // Floor, wheels and camera all sample this many times per frame. Only
    // search the segments of roads that can actually be near this point.
    struct Bounds { double west=1.e9,east=-1.e9,south=1.e9,north=-1.e9; };
    static const auto bounds=[] {
        std::array<Bounds,SideRoads> out;
        for(int i=0;i<SideRoads;i++) for(const Waypoint& k:OldSide(i)) {
            Bounds& b=out[i];
            b.west=min(b.west,k.x-120.); b.east=max(b.east,k.x+120.);
            b.south=min(b.south,k.y-120.); b.north=max(b.north,k.y+120.);
        }
        return out;
    }();
    for(int i=0;i<SideRoads;i++) {
        const Bounds& b=bounds[i];
        if(x<b.west || x>b.east || y<b.south || y>b.north) continue;
        double away=0.,at=0.;
        if(Beside(OldSide(i),false,x,y,120.,away,at)) h=at+(h-at)*Ease((away-13.)/107.);
    }
    return h;
}
static double Hills(double x,double y);
// The ridge road follows the hills as they are, but lies level from one side to the other.
static double Land(double x,double y)
{
    const double h=Hills(x,y);
    if(x< -560. || x>400. || y>-60. || y< -400.) return h;
    static const auto line=[] {
        std::vector<Waypoint> out;
        for(int k=0;k<=200;k++) { const double u=-500.+840.*k/200.; out.push_back({u,PassY(u),Hills(u,PassY(u))}); }
        return out;
    }();
    double away=0.,at=0.;
    return Beside(line,false,x,y,30.,away,at)?at+(h-at)*Ease((away-7.)/23.):h;
}
static double Mainland(double x,double y);
static double Hills(double x,double y)
{
    double isle=0.,sea=0.;
    if(!dino::Near(at::dinoeiland.X(x),at::dinoeiland.Y(y)) || !dino::Isle(at::dinoeiland.X(x),at::dinoeiland.Y(y),isle,sea)) return Mainland(x,y);      // Dino-eiland (IslandDinoLand.cpp)
    return sea>0.?isle+(Mainland(x,y)-isle)*sea:isle;
}
static double Mainland(double x,double y)
{
    double isle;
    if(Offshore(x,y,isle)) return isle;
    const double extent=std::sqrt(Square(x/4030.)+Square(y/3350.));
    if (extent>1.34) return -28.+3.*(Noise(x*.011,y*.011)-.5)*Ease((1.5-extent)*4.);
    const double r=extent<.72?1.:Ease((1.002-extent+.052*std::sin(x*.0041+y*.005)
                +.024*std::cos(.013*y-.007*x)+.016*std::cos(.009*x))*14.);
    // The west inlet stays narrow by the pier. The eastern channel bends around the city.
    const double bay=std::hypot((x+420.+max(0.,y-480.)*.125)/(175.+max(0.,y-490.)*.215),
                                 min(0.,y-340.)/207.);
    const double coastBend=Ease((y-450.)/430.);
    const double channel=std::hypot((x-1190.-45.*std::sin(.005*y)+228.*coastBend)/
                                     (214.+85.*coastBend+max(0.,y-1770.)*.29),
                                     min(0.,y+335.)/256.);
    double water=min(r,Ease((min(bay,channel)-.91)*4.));
    double lakeside=0.,islet=0.;
    for(const Lake& l:Lakes) {
        const double a=(x-l.x)/l.rx,b=(y-l.y)/l.ry;
        if(abs(a)>2.35 || abs(b)>2.5) continue;
        const double d=std::hypot(a,b)+.044*std::sin(12.*a)*std::sin(8.*b)+.021*std::sin(29.*a);
        const double knob=Hill(a,b,-.49,.18,.27,.39)+Hill(a,b,.49,-.21,.19,.28);
        islet=max(islet,knob);
        water=min(water,max(Ease((d-.93)*9.),Ease(knob*3.5)));
        const double ring=std::hypot((x-l.x)/(l.rx+120.),(y-l.y)/(l.ry+120.));
        lakeside=max(lakeside,1.-Ease((ring-1.057)/.65));
    }
    const double floor=-4.+(Ground+4.)*water;
    // Below the waves: a rolling bottom with a few deep bowls, and further out the deep sea.
    if(water<.35) {
        const double open=1.-Ease((water-.1)/.25);
        const double bowls=Ease((Noise(x*.0071+11.,y*.0071-4.)-.56)*5.);
        return floor-24.*Ease((extent-1.1)/.24)-open*(2.6*Noise(x*.043,y*.043)+6.5*bowls);
    }
    if(floor<2.1) return floor;
    if (y>=-116. && y<=118.) {
        const double cut=Ease((26.-abs(x+383.+3.*std::sin(.044*y)))/9.)*
                         Ease((y+78.)/24.)*Ease((70.-y)/24.);
        return floor-8.*cut;
    }
    const double ay=abs(y);
    const double city=Ease(max(abs(abs(x)-2140.)-845.,abs(y+90.)-687.)/295.);
    if(city==0.) return Paved(x,y,floor);
    const double street=Ease((ay-118.)/140.);
    const double rock=Ridge(x,y);
    const double shoulder=Ease((floor-2.1)/.9);
    const double local=95.*Hill(x,y,10,-347,241,219)+71.*Hill(x,y,-175,-300,148,150)
         +48.*Hill(x,y,245,-360,155,172)+66.*Hill(x,y,325,313,189,169)
         +35.*Hill(x,y,-624,-150,114,124);
    const double pass=Ease((abs(y-PassY(x))-11.)/52.);
    const double ridge=336.*Hill(x,y,-260.,-2400.,1860.,1400.)+130.*Hill(x,y,720.,-1370.,992.,780.)
        +161.*Hill(x,y,355.,1840.,1030.,1230.)+147.*Hill(x,y,-2210.,1350.,1160.,1200.)
        +232.*Hill(x,y,-2380.,-2380.,1240.,1160.)+167.*Hill(x,y,2530.,-1630.,1540.,1400.);
    const double rolling=Ease((ay-435.)/445.)*48.;
    const double coast=local+street*pass*(local*(rock-.38)*.72+11.*rock);
    const double seaEdge=Ease((min(channel,bay)-1.21)/1.7)*Ease((r-.02)*1.02);
    double h=floor+shoulder*city*street*(1.-lakeside)*seaEdge*
             (coast+(rolling+ridge)*(.54+rock*.54));
    h+=islet*shoulder*(17.+19.*rock);
    // Flatten only the approaches, leaving a vista to the valley side of the pass.
    if (y>90. && x<0.) {
        const double port=std::hypot(max(0.,abs(x+410.5)-269.5),y-242.);
        const double spur=min(abs(x+680.),abs(x+141.));
        h=floor+(h-floor)*Ease((min(port,std::hypot(spur,max(0.,y-242.)))-20.)/87.);
    }
    const double passDistance=std::hypot(max(0.,max(PassWest-x,x-PassEast)),y-MountainRoad(x));
    if (passDistance<477.) h=MountainGrade(x)+(h-MountainGrade(x))*Ease((passDistance-52.)/425.);
    if (y< -90. && y>=-1080.) {
        const double approach=min(abs(x-PassWest),abs(x-PassEast));
        const double blend=Ease((approach-29.)/177.);
        h=floor+(h-floor)*(blend+(1.-blend)*Ease((-y-892.)/188.));
    }
    for (const Lake& l:Lakes) {
        if ((y+90.)*l.side>=0. && (y-l.y)*l.side<0.)
            h=floor+(h-floor)*Ease((abs(x-l.x)-33.)/150.);
    }
    // The farm's fields lie level, and so does the summit where the big jump starts.
    const double farm=std::hypot((x-FarmX)/270.,(y-FarmY)/170.);
    if(farm<1.6) h=Ground+(h-Ground)*Ease((farm-1.)/.55);
    const double village=std::hypot((x-VillageX)/168.,(y-VillageY)/142.);
    if(village<1.5) h=Ground+(h-Ground)*Ease((village-1.)/.5);
    const double summit=std::hypot(x-SummitX,y-SummitY);
    if(summit<150.) h=SummitTop+(h-SummitTop)*Ease((summit-52.)/95.);
    // The red country: the hills are cut into shelves and steep walls.
    const double dry=Desert(x,y);
    if(dry>0. && h>12.) {
        const double step=34., wave=h+9.*std::sin(x*.0093+y*.0041)+6.*std::sin(y*.013-x*.006);
        const double level=std::floor(wave/step), part=wave/step-level;
        const double shelf=(level+.16*part+.84*Ease((part-.6)/.26))*step-(wave-h);
        h+=(max(8.,shelf)-h)*dry*Ease((h-12.)/30.);
    }
    // Level ground for the towns, and the side roads that lead there.
    const auto level=[&](double cx,double cy,double rx,double ry,double at,double out) {
        const double d=std::hypot((x-cx)/rx,(y-cy)/ry);
        if(d<out) h=at+(h-at)*Ease((d-1.)/(out-1.));
    };
    level(TownX,TownY,178.,158.,Ground,1.42);
    level(BoomX,BoomY,62.,120.,Ground,1.5);
    level(WestX,WestY,120.,96.,WestHigh,1.75);
    level(WinterX,WinterY-36.,122.,138.,WinterHigh,1.75);
    h=Paved(x,y,h);
    // The pass keeps its own profile wherever another road meets it, level from one side to the other.
    return passDistance<110.?PassGround(x,y,h):h;
}
namespace {
double Natural(double x,double y)
{
    double h=Land(x,y);
    if(x< -2740. && x> -3540. && y> -710. && y<770. && h>1.5) {
        // The racetrack has its own hills.
        double away=0.,at=0.;
        if(Beside(TrackLine(),true,x,y,96.,away,at)) h=at+(h-at)*Ease((away-17.)/79.);
        return h;
    }
    if(x>-860. && x<-600. && abs(y-HomeY)<140.) {
        // The garden of his house is level. On the bay side it runs down to the beach.
        const double out=std::hypot(max(0.,abs(x+732.5)-60.),max(0.,abs(y-HomeY)-82.));
        return HomeZ-.08+(h-HomeZ+.08)*Ease(out/44.);
    }
    if(x>-380. && x<-160. && abs(y-LinerY)<262.) {
        const double away=abs(y-LinerY);
        if(x>=QuayEdge) {
            // The quay of the cruise ship, on land won from the water.
            const double out=std::hypot(max(0.,x+205.),1.6*max(0.,away-196.));
            return Ground-.2+(h-Ground+.2)*Ease(out/34.);
        }
        // Deep water for a deep ship.
        return min(h,h+(-12.-h)*Ease((238.-away)/34.)*Ease((QuayEdge-x)/3.)*Ease((x+366.)/34.));
    }
    if(x<1230. || x>PortEdge+3. || abs(y-PortY)>244.) return h;
    // The harbour basin: deep water right up to the container quay.
    const double deep=Ease((244.-abs(y-PortY))/24.)*Ease((PortEdge+3.-x)/5.)*Ease((x-1230.)/40.);
    return min(h,h+(-6.-h)*deep);
}
}

// The island as it was until 22 December 2026. It still is that where people live and work: shape::Kept says where.
static double Whole(double x,double y)
{
    double h=Natural(x,y);
    // The launch centre lies level, cut out of the hills north and south of the pad; the sea stays.
    const double out=std::hypot(max(0.,abs(x-LaunchX)-LaunchHalfX),max(0.,abs(y-LaunchY)-LaunchHalfY));
    if(out<70. && h>Ground) h=min(h,Ground+(h-Ground)*Ease(out/70.));
    return h;
}


static const std::vector<Waypoint>& TrackLine()
{
    // North along the grandstands, through the sweepers and the hill with the hairpin, back along
    // the sea side and round the two southern bends.
    static const auto line=Curve({
        {TrackStartX,TrackStartY,Ground},{-2850.,30.,Ground},{-2850.,-110.,Ground},{-2850.,-250.,Ground},{-2850.,-380.,Ground},
        {-2862.,-480.,Ground},{-2918.,-562.,4.},{-3015.,-588.,6.5},{-3104.,-548.,9.},{-3152.,-462.,11.},{-3212.,-396.,12.5},
        {-3300.,-388.,14.},{-3378.,-372.,15.},{-3414.,-312.,15.},{-3376.,-254.,14.},{-3288.,-250.,11.},{-3186.,-262.,8.},
        {-3084.,-238.,5.},{-3022.,-168.,Ground},{-3028.,-82.,4.},{-3098.,-30.,7.},{-3194.,-14.,9.},{-3290.,4.,7.},
        {-3374.,56.,4.5},{-3404.,146.,Ground},{-3364.,232.,Ground},{-3276.,272.,Ground},{-3178.,290.,4.},{-3102.,342.,5.5},
        {-3096.,430.,4.5},{-3146.,512.,Ground},{-3132.,600.,Ground},{-3044.,646.,Ground},{-2940.,634.,Ground},{-2868.,560.,Ground},
        {-2850.,450.,Ground},{-2850.,300.,Ground}},true,8.);
    return line;
}
static const std::vector<Waypoint>& OldSide(int index)
{
    // Smooth curves through a few points, cut into short pieces once.
    static const auto roads=[] {
        const std::vector<Waypoint> plans[SideRoads]={
            {{871.,-892.,Ground},{1010.,-1000.,14.},{1190.,-1090.,34.},{1330.,-1260.,55.},{1370.,-1480.,78.},{WestX-125.,WestY+14.,WestHigh},
             {WestX,WestY,WestHigh},{WestX+125.,WestY-10.,WestHigh},{1900.,-1640.,98.},{2075.,-1490.,86.},{2090.,-1290.,62.},{2235.,-1110.,36.},{2260.,-900.,12.},{2210.,-700.,Ground},{2210.,-632.,Ground}},
            {{-328.,MountainRoad(-328.),MountainGrade(-328.)},{-385.,-1705.,206.},{-470.,-1752.,213.},{WinterX,WinterY+84.,WinterHigh},{WinterX,WinterY-20.,WinterHigh}},
            {{-2684.,-90.,Ground},{-2738.,-84.,Ground},{-2768.,-40.,Ground},{-2772.,60.,Ground},{-2772.,320.,Ground},{-2776.,560.,Ground},
             {-2812.,676.,Ground},{-2920.,716.,Ground},{-3080.,716.,Ground},{-3228.,690.,Ground},{-3340.,600.,Ground},{-3420.,470.,Ground},
             {-3482.,320.,Ground},{-3540.,190.,Ground},{-3610.,96.,Ground},{-3652.,44.,Ground}}};
        std::array<std::vector<Waypoint>,SideRoads> out;
        for(int r=0;r<SideRoads;r++) out[r]=Curve(plans[r],false,14.);
        return out;
    }();
    return roads[index];
}

}
double Former(double x,double y) { return former::Whole(x,y); }
const std::vector<Waypoint>& TrackLine()
{
    static const auto line=[] { auto out=former::TrackLine(); for(Waypoint& k:out) { k.x+=at::racebaan.x; k.y+=at::racebaan.y; k.z+=at::racebaan.z; } return out; }();
    return line;
}
}
#undef hypot
