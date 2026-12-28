#include "IslandAtlas.h"
#include "IslandCityPlan.h"
#include "IslandHavens.h"
#include "IslandHamlets.h"
#include "IslandLagune.h"
#include "IslandRegenboog.h"
#include "IslandKoepel.h"
#include "IslandTochtKern.h"
#include "IslandBlok.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>

namespace island
{
using std::abs;
using std::clamp;
using std::max;
using std::min;
namespace
{
constexpr double Tau=6.283185307179586;
constexpr double Grid=92., Main=-90.;
// A corner of the way that is no point of a road: looked at already, or still to be looked at.
constexpr int Looked=-1, Unseen=-2;
std::vector<Waypoint> Fine(const std::vector<Waypoint>& raw,bool closed,double piece)
{
    std::vector<Waypoint> out;
    const int n=int(raw.size());
    for(int k=0;k<(closed?n:n-1);k++) {
        const Waypoint &a=raw[k],&b=raw[(k+1)%n];
        const int count=max(1,int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)/piece)));
        for(int i=0;i<count;i++) {
            const double t=double(i)/count;
            out.push_back({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t});
        }
    }
    if(!closed) out.push_back(raw.back());
    return out;
}
// The ground for somebody at height z: in a tunnel or a cave that is the floor, not the hill above it.
double Under(double x,double y,double z) { return shape::Below(x,y,z,Surface(x,y)); }
// A ramp, a quay wall or a cliff between two points of a road: the land steps up or down there.
bool Stepped(const Waypoint& a,const Waypoint& b)
{
    const int n=max(1,int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)/4.)));
    const double dx=(b.x-a.x)/n,dy=(b.y-a.y)/n,tiny=std::hypot(dx,dy)/8.;
    double last=a.z;
    for(int i=1;i<=n;i++) {
        const double ask=a.z+(b.z-a.z)*i/n+.2, z=Under(a.x+dx*i,a.y+dy*i,ask);
        if(abs(z-last)>.5) for(int k=1;k<=8;k++) {
            const double h=k==8?z:Under(a.x+dx*(i-1+k/8.),a.y+dy*(i-1+k/8.),ask);
            if(abs(h-last)>.2+.9*tiny) return true;
            last=h;
        }
        last=z;
    }
    return false;
}
}

// ---- Feeling the way: what it is like to stand somewhere, for somebody of this size

// A spot he can be in. A swimmer's is a metre under the water, where his feet hang.
struct Foothold
{
    double x=0.,y=0.,z=0.;
    bool open=false;          // he can be there
    bool snug=false;          // but with little room to spare
    bool roof=false;          // inside, or under a floor
    bool swim=false, wade=false;
    bool trap=false;          // a slide or a lift would take him along
    bool lure=false;          // and here one step aside would
    bool ledge=false;         // too high to step onto from where he came; from another side it may be fine
    bool rope=false;          // between the posts of the path to the beach: nothing stops him there, but it looks shut
    bool roomy=false;         // he starts or ends here with room around him (Feeler::Anchor)
};

// The same rules the game moves him by (Game::Move), asked for one spot at a time.
class Feeler
{
public:
    const Game* game;
    Kind kind;
    double bare, room, wide;  // half his width, that with a little to spare, and what is comfortable
    double tight;             // and what will do beside the place where he stands
    double pace, step;        // the squares of a search, and how far apart he looks along a straight line
    bool rough=false;         // a first look at a lot of country, with long strides
    bool brisk=false;         // only the line itself, without the edges on both sides of it
    bool indoors=false;       // a car that stands under a roof may drive out from under it
    double shelter=2.;        // how much he would rather not go through a house, when he has no business there
    double swimX=0., swimY=0., swims=-1.;   // he swims only this close to here
    mutable int looks=0, glances=0;
    Atlas::Sketch* sketch=nullptr;          // what was found in the steps before, when the way takes more than one

    Feeler(const Game* g,Kind how):game(g),kind(how)
    {
        bare=how==Kind::Walk?.28:g && g->active!=Foot && g->KindOf(g->active)==how?g->Radius(g->active):1.15;
        tight=bare*.95;
        room=bare+(how==Kind::Walk?.14:how==Kind::Car?.4:1.2);
        wide=bare+(how==Kind::Walk?.55:how==Kind::Car?1.4:4.);
        pace=how==Kind::Walk?.9:how==Kind::Car?1.2:3.;
        step=how==Kind::Walk?.38:how==Kind::Car?.9:3.;
    }
    // Where he is now and where he is going the room may be tight: whatever touches him there does not count.
    void Anchor(const Foothold& at)
    {
        anchors.push_back(at);
        if(!game) return;
        game->crash.Walls(game->walls).Near(at.x,at.y,room,[&](int i) {
            const Block& b=game->walls[i];
            if(Bars(b,at.z) && b.Touches(at.x,at.y,bare*.95)) held.push_back(i);
        });
        // Nothing beside him there: then he need not scrape along a post or a corner either.
        if(kind==Kind::Walk && !RailSolid(at.x,at.y,at.z,room)) {
            bool free=true; game->crash.Walls(game->walls).Near(at.x,at.y,room,[&](int i) { const Block& b=game->walls[i]; free&=!(Bars(b,at.z) && b.Touches(at.x,at.y,room)); });
            anchors.back().roomy=free;
        }
    }
    // The spot at x,y when he comes from `from`, `stride` metres away.
    Foothold Feel(const Foothold& from,double x,double y,double stride) const
    {
        Foothold to;
        to.x=x; to.y=y; to.z=from.z;
        ++looks;
        if(Outward(x,y)>4780.) return to;
        if(kind==Kind::Boat) {
            to.z=Afloat;
            if(!Deep(x,y)) return to;
            if(!rough && !brisk) for(int k=0;k<4;k++) if(!Deep(x+(k==0?room:k==1?-room:0.),y+(k==2?room:k==3?-room:0.))) { if(Squeezed(x,y)) to.snug=true; else return to; }
            to.open=true;
        } else {
            // From the water he can pull himself onto a quay, or over the edge of a pool.
            const double ask=from.swim?from.z+1.+(abs(from.z+1.)<.3?3.9:1.3):from.z;
            double f=game?game->Floor(x,y,ask):Under(x,y,ask);
            if(kind==Kind::Walk) {
                const Basin* pool=game?game->Pool(x,y,f+.02):nullptr;
                const double level=pool?pool->level:0., depth=pool || f<0.?level-f:0.;
                if(depth>Game::Chest) {
                    to.z=f;
                    if(std::hypot(x-swimX,y-swimY)>swims) return to;
                    to.swim=true; f=level-1.;
                }
                to.wade=depth>.25;
                // The planks from the house to the beach, with a rope on either side (Tools/house/outside.py).
                to.rope=x>HomeX+36.3 && x<HomeX+93.3 && abs(abs(y-HomeY-2.)-1.62)<.6;
            } else if(f<.35) { to.z=f; return to; }
            to.z=f;
            if(to.swim || from.swim) { if(abs(f-from.z)>5.4) return to; }
            else if(!Runs(from,to,stride)) return to;
            else if(kind==Kind::Walk && !rough && abs(f-from.z)>.1 && !Steps(from,to,stride,from.z>f && Squeezed(from.x,from.y))) { to.ledge=true; return to; }
            to.open=true;
            if(game) Around(to);
            // Off an edge or up onto one: a railing that stands along it is in the way up there, not down here.
            if(game && to.open && from.open && abs(f-from.z)>.5) {
                Foothold edge=f<from.z?to:from;
                edge.z=max(f,from.z); edge.open=true;
                Around(edge);
                to.open=edge.open;
            }
            // Wheels stay off the edge of a quay, a pier or a cliff.
            if(kind==Kind::Car && !rough && !brisk) for(int k=0;k<4 && to.open;k++) {
                const double o=bare+.2,sx=x+(k==0?o:k==1?-o:0.),sy=y+(k==2?o:k==3?-o:0.);
                const double h=game?game->Floor(sx,sy,f+.2):Under(sx,sy,f+.2);
                ++looks;
                if((h<.3 || h<f-.4-.75*o) && !Squeezed(x,y)) to.open=false;
            }
            // Nor do they go out onto a narrow pier: there is no turning round on it. On a wide one he drives in the middle.
            if(kind==Kind::Car && !rough && !brisk && to.open && Terrain(x,y)<-.5 && !Squeezed(x,y)) {
                const auto wet=[&](double dx,double dy) { return (game?game->Floor(x+dx,y+dy,f+.2):Surface(x+dx,y+dy))<.3; };
                const bool e=wet(3.6,0.),w=wet(-3.6,0.),n=wet(0.,3.6),s=wet(0.,-3.6);
                if((e && w) || (n && s)) to.open=false;
                to.snug|=e || w || n || s;
            }
            return to;
        }
        if(game) Around(to);
        return to;
    }
    // What it costs to get from one spot to the next: metres, and more where it is less pleasant.
    double Toll(const Foothold& from,const Foothold& to,double stride) const
    {
        return stride*(1.+(to.snug?.25:0.)+(to.roof?shelter:0.)+(to.swim?2.5:to.wade?.8:0.)+(to.trap?9.:to.lure?1.6:0.)+(to.rope?8.:0.))+(to.swim || from.swim?0.:abs(to.z-from.z)*1.2+(from.z-to.z>.55 && stride<2.?6.:0.));
    }
    // Straight ahead. `end` is the last good spot, also when it does not get there.
    bool Line(const Foothold& from,double x,double y,Foothold& end,double& toll) const
    {
        const double d=std::hypot(x-from.x,y-from.y);
        const int n=max(1,int(std::ceil(d/step)));
        end=from; toll=0.;
        for(int i=1;i<=n;i++) {
            const Foothold next=Feel(end,from.x+(x-from.x)*i/n,from.y+(y-from.y)*i/n,d/n);
            if(!next.open) return false;
            toll+=Toll(end,next,d/n);
            end=next;
        }
        return true;
    }
    bool Line(const Foothold& from,const Foothold& to,double& toll) const
    {
        // On the same floor: below a stair he is not on it.
        Foothold end;
        return Line(from,to.x,to.y,end,toll) && abs(end.z-to.z)<.3;
    }
    // Where he stands at a height. When something solid is there, a few places beside it, the nearest
    // first: one of them may be shut in, or lie on the wrong side of a wall.
    std::vector<Foothold> Perch(double x,double y,double z,double within) const
    {
        Foothold base;
        base.x=x; base.y=y;
        base.z=kind==Kind::Boat?Afloat:game?game->Floor(x,y,z):Under(x,y,z);
        if(kind==Kind::Walk) {
            const Basin* pool=game?game->Pool(x,y,base.z+.02):nullptr;
            const double level=pool?pool->level:0.;
            if((pool || base.z<0.) && level-base.z>Game::Chest) { base.z=level-1.; base.swim=true; }
        }
        std::vector<Foothold> out;
        // A car does not come upstairs. He parks below.
        if(kind==Kind::Car && game) if(const double below=game->Floor(x,y,base.z-2.6);below<base.z-2.) out=Perch(x,y,below,within);
        if(!out.empty()) return out;
        if(kind==Kind::Car && base.z<.35) base.z=3.;         // out on the water: the quay beside it will do
        // The height of a goal is often that of the ground. Under a platform or a low deck there is no room: he stands on it.
        if(kind==Kind::Walk && game && !base.swim) {
            Foothold top=base;
            top.z=game->Floor(x,y,base.z+1.2);
            if(top.z>base.z+.3 && top.z<base.z+1.5) if(const Foothold on=Feel(top,x,y,0.);on.open) { out.push_back(on); return out; }
        }
        const Foothold here=Feel(base,x,y,0.);
        if(here.open) { out.push_back(here); return out; }
        const double ring=max(pace*.7,bare);
        for(double far=ring;far<=within && out.size()<6;far+=ring) {
            const int spokes=max(8,int(6.28*far/(ring*1.6)));
            for(int k=0;k<spokes && out.size()<6;k++) {
                const double a=Tau*k/spokes;
                const Foothold aside=Feel(base,x+far*std::cos(a),y+far*std::sin(a),max(far*.5,pace));
                bool fresh=aside.open && abs(aside.z-base.z)<2.5;
                for(const Foothold& o:out) fresh=fresh && std::hypot(o.x-aside.x,o.y-aside.y)>max(2.5,far*.7);
                if(fresh) out.push_back(aside);
            }
            if(!out.empty() && far>2.5*std::hypot(out[0].x-x,out[0].y-y)+2.) break;
        }
        return out;
    }
    // Enough for this step: the rest waits for the next.
    bool Tired() const;
    // Only the walls: for the roads, where the ground is known to be good.
    bool Walled(double x,double y,double z,double about) const
    {
        if(!game) return false;
        // Far cheaper than to feel a spot.
        if((++glances&7)==0) ++looks;
        bool hit=false;
        game->crash.Walls(game->walls).Near(x,y,about,[&](int i) {
            const Block& b=game->walls[i];
            hit|=Bars(b,z) && b.Touches(x,y,about) && !Held(i,x,y);
        });
        return hit || RailSolid(x,y,z,about);
    }
private:
    std::vector<Foothold> anchors;
    std::vector<int> held;
    static bool Bars(const Block& b,double z) { return b.At(z) && !(b.deck && b.top<=z+.55); }
    bool Squeezed(double x,double y) const
    {
        for(const Foothold& a:anchors) if(abs(x-a.x)<bare*2.+2. && abs(y-a.y)<bare*2.+2.) return true;
        return false;
    }
    // Only beside places where he stands free.
    bool Loose(double x,double y) const
    {
        for(const Foothold& a:anchors) if(!a.roomy && abs(x-a.x)<bare*2.+2. && abs(y-a.y)<bare*2.+2.) return false;
        return true;
    }
    bool Held(int wall,double x,double y) const { return !held.empty() && Squeezed(x,y) && std::find(held.begin(),held.end(),wall)!=held.end(); }
    static bool Deep(double x,double y)
    {
        // Under a high bridge the water runs on; under a pier or a ramp it does not.
        const double top=Surface(x,y);
        return top<-1. || (top>4.5 && Terrain(x,y)<-1.);
    }
    // On foot from the lower to the higher, every few centimetres: nowhere a ledge that is higher than he can step (Game::Move). The side of a stair that runs down
    // the way he goes is high where he comes to it, and low again at the next point that is looked at; and so is a stair he comes out from under.
    // `hop`: here he may jump off something, so the way back up does not count.
    bool Steps(const Foothold& a,const Foothold& b,double stride,bool hop) const
    {
        if(!game || a.swim || b.swim) return true;
        const Foothold &low=a.z<b.z?a:b,&high=a.z<b.z?b:a; if(high.z<Surface(high.x,high.y)+.06) return true;      // only what is built has ledges, the land itself runs on
        const int parts=clamp(int(stride/.05)+1,4,24);
        if(!hop) { double z=low.z; for(int k=1;k<=parts;k++) { const double f=game->Floor(low.x+(high.x-low.x)*k/parts,low.y+(high.y-low.y)*k/parts,z); if(f>z+.55) return false; z=f; } }
        // And the way he goes it has to end on that floor: from the second tread of a stair he walks on up, and not in under it.
        double z=a.z; for(int k=1;k<=parts;k++) z=game->Floor(a.x+(b.x-a.x)*k/parts,a.y+(b.y-a.y)*k/parts,z);
        return abs(z-b.z)<.3;
    }
    // A slope or a step he manages, up as well as down, so that the same way also leads back.
    bool Runs(const Foothold& a,const Foothold& b,double stride) const
    {
        const double rise=abs(b.z-a.z);
        // Wheels take a kerb. Anything higher he would only hit at a slant, and then he hangs on it.
        if(rise<=(kind==Kind::Walk?.5:.32)) return true;
        // From where he stands now he may hop down: off the rails, or off a bench.
        if(a.z>b.z && rise<=(kind==Kind::Walk?1.2:.75) && Squeezed(a.x,a.y)) return true;
        if(rough) return rise<=.8*stride;
        if(kind==Kind::Walk?rise>max(.53,.64*stride):rise>.25+.65*stride) return false;
        // Something that high has to be a slope, and not a ledge.
        const double mx=(a.x+b.x)*.5,my=(a.y+b.y)*.5,z=max(a.z,b.z);
        const double mid=game?game->Floor(mx,my,z):Under(mx,my,z);
        return max(abs(mid-a.z),abs(b.z-mid))<=.12+.62*rise;
    }
    void Around(Foothold& to) const
    {
        const double about=!Squeezed(to.x,to.y)?room:Loose(to.x,to.y)?min(room,bare+.05):tight, reach=rough || brisk?room:wide;
        game->crash.Walls(game->walls).Near(to.x,to.y,reach,[&](int i) {
            const Block& b=game->walls[i];
            const double away=b.Away(to.x,to.y);
            if(away>=reach) return;
            if(Bars(b,to.z)) {
                if(away>=about) to.snug=true;
                else if(!Held(i,to.x,to.y)) to.open=false;
            } else if(b.low>to.z+1.5 && b.low<to.z+12. && away<0. && min(b.halfX,b.halfY)>1.2) to.roof=true;
        });
        if(RailSolid(to.x,to.y,to.z,about) && !(Squeezed(to.x,to.y) && !anchors.empty() && RailSolid(anchors[0].x,anchors[0].y,anchors[0].z,bare*.9))) to.open=false;
        if(kind==Kind::Car && to.roof && !(indoors && std::hypot(to.x-anchors[0].x,to.y-anchors[0].y)<60.)) to.open=false;
        if(kind==Kind::Walk) for(const Chute& c:game->chutes) {
            if(c.called || c.line.size()<2) continue;
            for(int end=0;end<(c.lift?2:1);end++) {
                const Waypoint& w=end?c.line.back():c.line.front();
                if(abs(w.z-to.z)>=1.4) continue;
                if(abs(w.x-to.x)<1.3 && abs(w.y-to.y)<1.3) to.trap=true;
                // Whoever does not want to go along passes with some room: a child cuts the corners.
                else if(std::hypot(w.x-to.x,w.y-to.y)<2.5) to.lure=true;
            }
        }
    }
};

namespace
{
// Where a search may end, and what still has to be paid from there.
struct Mark { Foothold at; double more=0.; };
struct Found
{
    std::vector<Foothold> line;   // from the start to the mark, or to the nearest he can get
    double toll=0.;
    int mark=-1;                  // the one it reached, or -1
    double gap=0.;                // and otherwise how far it stays away
};

bool Rides(const Chute& c) { return c.lift && !c.called && c.line.size()>1; }

// The stairs and the lifts near a search: from any height, which way leads to the goal. It keeps
// the search from looking all over the wrong floor.
class Floors
{
public:
    Floors(const Feeler& feel,const Foothold& start,const std::vector<Mark>& marks):goals(marks)
    {
        if(!feel.game || feel.kind!=Kind::Walk) return;
        const auto add=[&](const Waypoint& a,const Waypoint& b,double toll) {
            if(abs(a.z-b.z)<1.5) return;
            bool close=std::hypot(a.x-start.x,a.y-start.y)<260.;
            for(const Mark& m:marks) close|=std::hypot(a.x-m.at.x,a.y-m.at.y)<120.;
            if(!close) return;
            ends.push_back({a,1.e18,false}); ends.push_back({b,1.e18,false}); tolls.push_back(toll);
        };
        for(const Stair& s:feel.game->stairs) add({s.x0,s.y0,s.z0},{s.x1,s.y1,s.z1},std::hypot(s.x1-s.x0,s.y1-s.y0)+1.2*abs(s.z1-s.z0));
        for(const Chute& c:feel.game->chutes) if(Rides(c)) add(c.line.front(),c.line.back(),6.+abs(c.line.back().z-c.line.front().z));
        for(End& e:ends) e.toll=Straight(e.at);
        // From the goal back over all of them.
        for(;;) {
            int k=-1;
            for(int i=0;i<int(ends.size());i++) if(!ends[i].done && (k<0 || ends[i].toll<ends[k].toll)) k=i;
            if(k<0) break;
            ends[k].done=true;
            const End now=ends[k];
            ends[k^1].toll=min(ends[k^1].toll,now.toll+tolls[k/2]);
            for(End& e:ends) if(!e.done && abs(e.at.z-now.at.z)<1.5) e.toll=min(e.toll,now.toll+std::hypot(e.at.x-now.at.x,e.at.y-now.at.y));
        }
    }
    double Ahead(const Foothold& a) const
    {
        const Waypoint at{a.x,a.y,a.z};
        double least=Straight(at);
        for(const End& e:ends) if(abs(e.at.z-at.z)<1.7) least=min(least,e.toll+std::hypot(e.at.x-at.x,e.at.y-at.y));
        return least;
    }
private:
    struct End { Waypoint at; double toll; bool done; };
    const std::vector<Mark>& goals;
    std::vector<End> ends;       // two by two: the bottom and the top
    std::vector<double> tolls;
    double Straight(const Waypoint& a) const
    {
        double least=1.e18;
        for(const Mark& m:goals) {
            const double up=abs(m.at.z-a.z),flat=std::hypot(m.at.x-a.x,m.at.y-a.y);
            least=min(least,std::hypot(flat,up)+m.more+(ends.empty()?0.:max(0.,up-2.5)*4.));
        }
        return least;
    }
};

// A* over squares of `cell` metres, floor by floor. It stops after `most` looks, so a goal nobody can
// get to costs no more than that, and it can be put aside halfway and taken up again.
class Search
{
public:
    Search(const Feeler& feel,const Foothold& from,const std::vector<Mark>& to,double size,int looks):
        start(from),marks(to),cell(size),most(looks),floors(feel,from,marks)
    {
        const int first=Lay(start,0,0,start.z);
        stones[first].toll=0.;
        open.push({floors.Ahead(start),first});
    }
    Search(const Search&)=delete;
    Search& operator=(const Search&)=delete;
    bool Same(const Foothold& from,const std::vector<Mark>& to,double size) const
    {
        return from.x==start.x && from.y==start.y && from.z==start.z && to.size()==marks.size() && size==cell &&
            to[0].at.x==marks[0].at.x && to[0].at.y==marks[0].at.y && to[0].at.z==marks[0].at.z;
    }
    // True when it is done, for better or worse.
    bool Run(const Feeler& feel,int allowed)
    {
        const int begun=feel.looks;
        while(!ended && !open.empty() && used+feel.looks-begun<most) {
            // Nothing that is still open does better than the mark he has reached.
            if(last>=0 && open.top().first>=total) break;
            if(feel.looks-begun>=allowed) { used+=feel.looks-begun; return false; }
            const int s=open.top().second;
            open.pop();
            if(!stones[s].done) Turn(feel,s);
        }
        used+=feel.looks-begun;
        return true;
    }
    Found Result(const Feeler& feel) const;
private:
    struct Stone { Foothold at; int i,j,from,next; double toll,lo,hi; bool done,ride; };
    using Entry=std::pair<double,int>;
    const Foothold start;
    const std::vector<Mark> marks;
    const double cell;
    const int most;
    const Floors floors;
    int used=0, best=0, last=-1, mark=-1;
    double least=1.e18, ending=0., total=1.e18;
    bool ended=false;
    std::vector<Stone> stones;
    std::unordered_map<int64_t,int> square;      // the first stone of a square; the other floors hang behind it
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> open;

    static constexpr double Keen=1.5;            // how much more the way ahead counts than the way behind
    static int64_t Key(int i,int j) { return int64_t(i)*1000003+j; }
    // Stones lie on the squares; only the first lies exactly where he stands.
    int Lay(const Foothold& at,int i,int j,double z)
    {
        int& head=square.try_emplace(Key(i,j),-1).first->second;
        for(int s=head;s>=0;s=stones[s].next) if(abs(stones[s].at.z-at.z)<.05 && stones[s].at.swim==at.swim) {
            stones[s].lo=min(stones[s].lo,z); stones[s].hi=max(stones[s].hi,z);
            // What cannot be stepped onto from one side may be fine from another.
            if(at.open && !stones[s].at.open) stones[s].at=at;
            return s;
        }
        stones.push_back({at,i,j,-1,head,1.e18,z,z,false,false});
        return head=int(stones.size())-1;
    }
    void Lead(int s,int to,double toll,bool ride)
    {
        if(toll>=stones[to].toll-1.e-6 || stones[to].done) return;
        stones[to].toll=toll; stones[to].from=s; stones[to].ride=ride;
        // A little greedy: the line is pulled tight afterwards anyway.
        open.push({toll+Keen*floors.Ahead(stones[to].at),to});
    }
    void Turn(const Feeler& feel,int s)
    {
        stones[s].done=true;
        const Foothold at=stones[s].at;
        const int si=stones[s].i,sj=stones[s].j;
        const double paid=stones[s].toll;
        for(int m=0;m<int(marks.size());m++) {
            const Foothold& to=marks[m].at;
            const double flat=std::hypot(to.x-at.x,to.y-at.y),away=std::hypot(flat,(to.z-at.z)*2.5)+marks[m].more;
            if(away<least) { least=away; best=s; }
            double toll=0.;
            if(flat<=cell*1.45 && abs(to.z-at.z)<1.1+.8*cell && feel.Line(at,to,toll) && paid+toll+Keen*marks[m].more<total) {
                last=s; mark=m; ending=toll; total=paid+toll+Keen*marks[m].more;
                // Of a few places beside the goal the nearest is the best, unless it is a long way round.
                ended=true;
                for(const Mark& o:marks) ended=ended && o.more>=marks[m].more;
                if(ended) return;
            }
        }
        // The four sides first. He goes across a corner only when both sides of it are free.
        bool side[4]={false,false,false,false};
        for(int k=0;k<8;k++) {
            static constexpr int Di[]={1,0,-1,0,1,-1,-1,1},Dj[]={0,1,0,-1,1,1,-1,-1};
            if(k>=4 && !(side[k-4] && side[(k-3)&3])) continue;
            const int i=si+Di[k],j=sj+Dj[k];
            const double x=start.x+i*cell,y=start.y+j*cell,stride=k>=4?cell*1.41421356:cell;
            if(feel.rough) {
                Foothold end; double toll=0.;
                if(k<4) side[k]=true;
                if(feel.Line(at,x,y,end,toll)) Lead(s,Lay(end,i,j,at.z),paid+toll,false);
                continue;
            }
            // Asked before from this height: the answer is the same.
            int to=-1;
            if(!at.swim) {
                const auto known=square.find(Key(i,j));
                for(int q=known==square.end()?-1:known->second;q>=0 && to<0;q=stones[q].next)
                    if(at.z>=stones[q].lo-.02 && at.z<=stones[q].hi+.02) to=q;
            }
            Foothold spot;
            if(to>=0 && !stones[to].at.open) continue;
            if(to>=0 && (stones[to].at.swim || abs(stones[to].at.z-at.z)<=.5)) spot=stones[to].at;
            else { spot=feel.Feel(at,x,y,stride); if(spot.ledge) continue; to=Lay(spot,i,j,at.swim?spot.z:at.z); }
            if(!spot.open) continue;
            if(k<4) side[k]=true;
            Lead(s,to,paid+feel.Toll(at,spot,stride),false);
        }
        // Into the lift, which brings him to another floor by itself.
        if(feel.game && feel.kind==Kind::Walk && at.trap) for(const Chute& c:feel.game->chutes) if(Rides(c)) for(int end=0;end<2;end++) {
            const Waypoint &a=end?c.line.back():c.line.front(),&b=end?c.line.front():c.line.back();
            if(std::hypot(a.x-at.x,a.y-at.y)>cell || abs(a.z-at.z)>1.2) continue;
            Foothold out=at;
            out.z=b.z+.3;
            const int i=int(std::lround((b.x-start.x)/cell)),j=int(std::lround((b.y-start.y)/cell));
            out=feel.Feel(out,start.x+i*cell,start.y+j*cell,0.);
            if(out.open) Lead(s,Lay(out,i,j,out.z),paid+6.+abs(b.z-a.z),true);
        }
    }
};

// Back along the stones, and then pulled tight: straight on for as long as that costs no more.
Found Search::Result(const Feeler& feel) const
{
    Found found;
    found.mark=mark; found.gap=mark<0?least:0.;
    const int tip=last>=0?last:best;
    found.toll=stones[tip].toll+ending;
    std::vector<int> back;
    for(int s=tip;s>=0;s=stones[s].from) back.push_back(s);
    std::reverse(back.begin(),back.end());
    found.line.push_back(start);
    const auto clear=[&](size_t a,size_t b) {
        for(size_t q=a+1;q<=b;q++) if(stones[back[q]].ride) return false;
        double toll=0.;
        return feel.Line(stones[back[a]].at,stones[back[b]].at,toll) && toll<=(stones[back[b]].toll-stones[back[a]].toll)*1.01+.1;
    };
    for(size_t k=0,good=1;k+1<back.size();k=good) {
        good=k+1;
        if(!feel.rough && !stones[back[good]].ride) {
            size_t leap=2;
            while(k+leap<back.size() && clear(k,k+leap)) { good=k+leap; leap*=2; }
            for(leap/=2;leap>=1;leap/=2) if(good+leap<back.size() && clear(k,good+leap)) good+=leap;
        }
        const Foothold &p=stones[back[k]].at,&q=stones[back[good]].at;
        // The floor he leaves and the one he comes out on, both in the middle of the lift.
        if(stones[back[good]].ride) for(const Chute& c:feel.game->chutes) if(Rides(c)) for(int end=0;end<2;end++) {
            const Waypoint &a=end?c.line.back():c.line.front(),&b=end?c.line.front():c.line.back();
            if(std::hypot(a.x-p.x,a.y-p.y)>cell || abs(a.z-p.z)>1.2 || std::hypot(b.x-q.x,b.y-q.y)>cell || abs(b.z-q.z)>1.2) continue;
            Foothold in=p,out=q;
            in.x=a.x; in.y=a.y; out.x=b.x; out.y=b.y;
            found.line.push_back(in); found.line.push_back(out);
        }
        found.line.push_back(q);
    }
    if(mark>=0) found.line.push_back(marks[mark].at);
    return found;
}
}

// What has been found so far. Looking for the way through a ship takes longer than a picture may
// wait, so it is spread over a few steps: what was found before is there at once, and the search
// that was not finished goes on where it stopped.
struct Atlas::Sketch
{
    struct Task { std::unique_ptr<Search> search; Found found; bool done=false; };
    std::vector<Task> tasks;     // in the order they are asked for, which is the same every time
    size_t turn=0;
    int allowed=0;               // looks for this step
    bool paused=false;
    // The last bit, from the road to the goal, is the same wherever he is.
    struct Arrival { bool looked=false, known=false, tried=false; std::vector<Foothold> perches; Foothold to; std::vector<Join> off; std::vector<Foothold> last; } arrival;
    // Of this plan: the roads he can get onto, those he can leave by, and the streets that are shut.
    std::vector<std::vector<Join>> gates;
    std::vector<std::vector<std::pair<int,int>>> shut;
    size_t gate=0, round=0;
    // Looking round for the shore from the open sea, one direction after the other.
    struct Coast { double x=1.e18, y=0., goalX=0., goalY=0., least=1.e18; int k=0; Foothold best; } coast;
    // The shores a boat can go to, from where it lies: how far each is over the water, and how far he has come with looking at them.
    struct Shores
    {
        double x=1.e18,y=0.,goalX=0.,goalY=0.,best=1.e18;
        std::vector<float> cost;
        using Entry=std::pair<float,int>;
        std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> open;
        std::vector<std::pair<double,int>> list;
        std::vector<uint8_t> bare;
        std::vector<int> tried;
        int net=-1,round=0,refused=0;
        size_t next=0;
        bool alone=true,laid=false,asked=false;
    } shores;
    void Begin(int looks) { turn=gate=round=0; allowed=looks; paused=false; }
    void Done() { tasks.clear(); gates.clear(); shut.clear(); shores={}; }
};

bool Feeler::Tired() const
{
    if(sketch && looks>sketch->allowed) sketch->paused=true;
    return sketch && sketch->paused;
}

namespace
{
Found Seek(const Feeler& feel,const Foothold& start,const std::vector<Mark>& marks,double cell,int most)
{
    Atlas::Sketch* sketch=feel.sketch;
    if(!sketch) {
        Search search(feel,start,marks,cell,most);
        search.Run(feel,most);
        return search.Result(feel);
    }
    Found none;
    none.gap=1.e18;
    if(sketch->paused) return none;
    const size_t k=sketch->turn++;
    auto& tasks=sketch->tasks;
    if(k<tasks.size() && !tasks[k].search->Same(start,marks,cell)) tasks.erase(tasks.begin()+std::ptrdiff_t(k),tasks.end());
    if(k>=tasks.size()) { tasks.emplace_back(); tasks[k].search=std::make_unique<Search>(feel,start,marks,cell,most); }
    if(tasks[k].done) return tasks[k].found;
    if(!tasks[k].search->Run(feel,max(400,sketch->allowed-feel.looks))) { sketch->paused=true; return none; }
    tasks[k].done=true;
    return tasks[k].found=tasks[k].search->Result(feel);
}
// Far out in the water a search square by square never gets to the shore. He looks round, and swims
// straight to where he can walk on: what is near him counts for most, then which side the goal is on.
Foothold Landfall(const Feeler& feel,const Foothold& at,double x,double y)
{
    Atlas::Sketch::Coast own;
    Atlas::Sketch::Coast& c=feel.sketch?feel.sketch->coast:own;
    if(c.x!=at.x || c.y!=at.y || c.goalX!=x || c.goalY!=y) { c={}; c.x=at.x; c.y=at.y; c.goalX=x; c.goalY=y; }
    Foothold& best=c.best;
    double& least=c.least;
    for(int &k=c.k;k<32;k++) {
        if(feel.Tired()) return Foothold();
        const double a=Tau*k/32.,dx=std::cos(a),dy=std::sin(a);
        Foothold here=at,land;
        double in=0.;
        for(double r=3.;r<600. && 3.5*r<least;r+=3.) {
            const Foothold next=feel.Feel(here,at.x+dx*r,at.y+dy*r,3.);
            if(!next.open) break;
            here=next;
            if(next.swim) { in=0.; continue; }
            // Not a rock or a raft: he has to be able to go on there.
            if(in==0.) land=next;
            if((in+=3.)<15. || next.roof || next.z>6.) continue;
            const double out=std::hypot(land.x-at.x,land.y-at.y),worth=3.5*out+std::hypot(land.x-x,land.y-y);
            // Close to the shore the search itself finds the best way out.
            if(out<25.) { k=32; best=Foothold(); return best; }
            if(worth<least) { least=worth; best=land; }
            break;
        }
    }
    return best;
}

std::vector<Waypoint> Plain(const std::vector<Foothold>& line)
{
    std::vector<Waypoint> out;
    for(const Foothold& f:line) out.push_back({f.x,f.y,f.z});
    return out;
}
}

Atlas::Atlas()
{
    // The same roads that lie in the world, as lines down their middle.
    const double g=Ground;
    for(int town=0;town<wijk::Towns();town++) for(const wijk::Street& street:wijk::Of(town).streets) if(street.way!=wijk::Way::Walk && !street.steps) {
        std::vector<Waypoint> line=street.line;
        for(Waypoint& q:line) q.z+=g;
        Add(std::move(line),street.half*2.*.9);
    }
    std::vector<Waypoint> long_;                                                         // the great bridge
    for(double x=871.;x<=wijk::Place("nieuw/poort-west").x;x+=24.) long_.push_back({x,Main,Crossing(clamp(x,EastBridgeStart,EastBridgeEnd))});
    { const auto gate=wijk::Place("nieuw/poort-west"); if(gate.x-long_.back().x>.5) long_.push_back({gate.x,gate.y,gate.z}); }      // right up to the gate of the new city
    Add(long_,21.);
    // Inside the places: from where the country road arrives to the pad, and to the square of the village.
    Add({{at::raketbasis.X(3300.),at::raketbasis.Y(2.),g},{at::raketbasis.X(3440.),at::raketbasis.Y(2.),g}},14.);
    Add({{VillageX-155.,VillageY+20.,g},{VillageX-90.,VillageY+32.,g},{VillageX-28.,VillageY+2.,g}},8.);
    Add({{at::VX(-624.),JumpY,g},{JumpStart-5.,JumpY,g}},15.);                             // on the airfield: up to the big jump
    Add({{at::VX(-357.),JumpY,g},{at::VX(888.),JumpY,g}},15.);                             // and the runway behind it
    Add({{618.,-962.,g},{618.,JumpY+4.,g}},12.);      // from the road round the airfield over the grass onto it
    std::vector<Waypoint> arch;
    for(double x=-680.;x<=-141.;x+=11.) arch.push_back({x,242.,Bridge(x)});
    Add(arch,14.);
    for(const CountryRoad& w:CountryRoads()) Add(w.line,w.half*2.);                                       // everything outside the cities
    Add({{TownX+163.,TownY,g},{TownX+200.,TownY-12.,g},{TownX+240.,TownY-48.,g},{TownX+300.,TownY-92.,g},{-684.,236.,g}},10.);
    Add({{TownX-163.,TownY,g},{TownX-190.,TownY-18.,g},{-1290.,272.,g},{-1424.,278.,g}},10.);
    Add({{TownX-163.,TownY,g},{TownX+163.,TownY,g}},8.);
    Add({{1460.,-91.,g},{1460.,-172.,g}},12.);
    Add({{-141.,242.,g},{-146.,316.,g},{-190.,372.,g},{-228.,384.,g}},8.);                 // to the lighthouse
    // The gate of the racetrack, and the track itself.
    Add({{at::racebaan.X(-2772.),TrackGateY,g},{at::racebaan.X(-2850.),TrackGateY,g}},12.);
    Add(TrackLine(),TrackWidth,true);
    for(int i=0;i<Drives;i++) Add(Drive(i),DriveWidth);                                  // to his house, and over the quay
    Link();
    water.assign(size_t(Pools)*Pools,0);
    for(int j=0;j<Pools;j++) for(int i=0;i<Pools;i++) {
        const double x=(i+.5)*Pool-Edge+140.,y=(j+.5)*Pool-Edge+140.;
        if(Outward(x,y)>4780.) continue;
        bool deep=true;
        for(int k=0;k<5 && deep;k++) deep=Terrain(x+(k==1?14.:k==2?-14.:0.),y+(k==3?14.:k==4?-14.:0.))<-1.4;
        water[size_t(j)*Pools+i]=deep;
    }
    // Which squares hang together: every lake and the sea have a number of their own.
    lake.assign(water.size(),0);
    int16_t number=0;
    std::vector<int> todo;
    for(int c=0;c<int(water.size());c++) {
        if(!water[c] || lake[c]) continue;
        lake[c]=++number; todo.assign(1,c);
        while(!todo.empty()) {
            const int n=todo.back(),i=n%Pools,j=n/Pools;
            todo.pop_back();
            for(int dj=-1;dj<=1;dj++) for(int di=-1;di<=1;di++) {
                const int o=(j+dj)*Pools+i+di;
                if(i+di<0 || j+dj<0 || i+di>=Pools || j+dj>=Pools || !water[o] || lake[o]) continue;
                lake[o]=number; todo.push_back(o);
            }
        }
    }
}

void Atlas::Add(std::vector<Waypoint> line,double width,bool closed)
{
    const auto fine=Fine(line,closed,16.);
    const int first=int(nodes.size()),n=int(fine.size());
    const auto join=[&](int a,int b) {
        const Node &p=nodes[a],&q=nodes[b];
        const float d=float(std::hypot(q.x-p.x,q.y-p.y));
        const bool cut=Stepped({p.x,p.y,p.z},{q.x,q.y,q.z});
        nodes[a].ways.push_back({b,d,cut}); nodes[b].ways.push_back({a,d,cut});
    };
    for(int i=0;i<n;i++) {
        // The height of the land itself: here and there a road is drawn lower than it lies.
        nodes.push_back({fine[i].x,fine[i].y,Under(fine[i].x,fine[i].y,fine[i].z+.2),{}});
        if(i) join(first+i-1,first+i);
    }
    if(closed) join(first+n-1,first);
    roads.push_back({std::move(line),width,closed});
}

void Atlas::Link()
{
    cells.assign(size_t(Side)*Side,{});
    const auto cell=[](double v) { return clamp(int((v+Edge)/Cell),0,Side-1); };
    for(int i=0;i<int(nodes.size());i++) cells[size_t(cell(nodes[i].y))*Side+cell(nodes[i].x)].push_back(i);
    // Where two roads touch, one can turn into the other.
    for(int i=0;i<int(nodes.size());i++) {
        const Node& a=nodes[i];
        const int cx=cell(a.x),cy=cell(a.y);
        for(int j=max(0,cy-1);j<=min(Side-1,cy+1);j++) for(int k=max(0,cx-1);k<=min(Side-1,cx+1);k++)
            for(int o:cells[size_t(j)*Side+k]) {
                if(o<=i) continue;
                const double d=std::hypot(nodes[o].x-a.x,nodes[o].y-a.y);
                if(d>13.5 || abs(nodes[o].z-a.z)>4.) continue;
                bool known=false;
                for(const auto& w:a.ways) known|=w.first==o;
                if(known) continue;
                const bool cut=abs(nodes[o].z-a.z)>.5 && Stepped({a.x,a.y,a.z},{nodes[o].x,nodes[o].y,nodes[o].z});
                nodes[i].ways.push_back({o,float(d+1.),cut}); nodes[o].ways.push_back({i,float(d+1.),cut});
            }
    }
    // A bit of street that hangs on nothing, like the one under the bridge by the container harbour, leads
    // nowhere. Whoever stands beside it would look for his way over it and find none.
    std::vector<int>& part=drive;
    part.assign(nodes.size(),-1);
    for(int s=0;s<int(nodes.size());s++) if(part[size_t(s)]<0) {
        std::vector<int> all{s};
        part[size_t(s)]=s;
        for(size_t k=0;k<all.size();k++) for(const Way& w:nodes[size_t(all[k])].ways) if(!w.cut && part[size_t(w.first)]<0) { part[size_t(w.first)]=s; all.push_back(w.first); }
        if(all.size()>=60) continue;
        // On a rock or an island of its own such a path is all there is: the one up the cliffs from the jetty of the Giants' Rock.
        bool only=all.size()>=4;
        const Node &head=nodes[size_t(all.front())],&tail=nodes[size_t(all.back())];
        for(size_t o=0;o<nodes.size() && only;o++) if(part[o]!=s && min(std::hypot(nodes[o].x-head.x,nodes[o].y-head.y),std::hypot(nodes[o].x-tail.x,nodes[o].y-tail.y))<900.) only=false;
        if(only) continue;
        for(int n:all) {
            nodes[size_t(n)].ways.clear();
            auto& here=cells[size_t(cell(nodes[size_t(n)].y))*Side+cell(nodes[size_t(n)].x)];
            here.erase(std::remove(here.begin(),here.end(),n),here.end());
        }
    }
}

int Atlas::Nearest(double x,double y,double within) const
{
    const int reach=max(1,int(std::ceil(within/Cell)));
    const auto cell=[](double v) { return clamp(int((v+Edge)/Cell),0,Side-1); };
    const int cx=cell(x),cy=cell(y);
    int best=-1; double least=within;
    for(int ring=0;ring<=reach;ring++) {
        if(best>=0 && least<(ring-1)*Cell) break;
        for(int j=cy-ring;j<=cy+ring;j++) for(int i=cx-ring;i<=cx+ring;i++) {
            if(max(abs(j-cy),abs(i-cx))!=ring || i<0 || j<0 || i>=Side || j>=Side) continue;
            for(int n:cells[size_t(j)*Side+i]) {
                const double d=std::hypot(nodes[n].x-x,nodes[n].y-y);
                if(d<least) { least=d; best=n; }
            }
        }
    }
    return best;
}

bool Atlas::OnRoad(double x,double y,double within,Pose& out) const
{
    const int n=Nearest(x,y,within);
    if(n<0) return false;
    const Node& a=nodes[n];
    out={a.x,a.y,a.z,0.};
    double least=1.e9;
    for(const auto& w:a.ways) if(w.second<least && w.second>1.5) {
        least=w.second;
        out.yaw=std::atan2(nodes[w.first].y-a.y,nodes[w.first].x-a.x);
    }
    return true;
}

double Atlas::Aslant(double x,double y,double radius)
{
    double high=-1.e9,low=1.e9;
    for(int k=0;k<8;k++) { const double z=Surface(x+radius*std::cos(k*.7853981634),y+radius*std::sin(k*.7853981634)); high=max(high,z); low=min(low,z); }
    return (high-low)/(2.*radius);
}

void Atlas::Bring(Game& game,double x,double y,double yaw,double under) const
{
    const bool drives=game.Driving(),walks=game.active==Foot; bool found=false; const double x0=x,y0=y,yaw0=yaw;
    constexpr double Shore=2.45;      // lower than this the game looks for a place by itself (Refuge::Stands in IslandSim.cpp)
    if(drives) {
        // The nearest first; not in a tunnel, because he comes down from above, and not where the road hangs aslant on the hill.
        std::vector<std::pair<double,int>> course; const auto cell=[](double v) { return clamp(int((v+Edge)/Cell),0,Side-1); };
        for(int j=cell(y-220.);j<=cell(y+220.);j++) for(int i=cell(x-220.);i<=cell(x+220.);i++) for(int n:cells[size_t(j)*Side+i])
            if(const double d=std::hypot(nodes[n].x-x,nodes[n].y-y);d<220.) course.push_back({d,n});
        std::sort(course.begin(),course.end());
        std::vector<int> looked;
        for(const auto& at:course) {
            const Node& a=nodes[at.second]; bool same=false; for(int n:looked) same=same || std::hypot(nodes[n].x-a.x,nodes[n].y-a.y)<5.;
            if(same) continue;
            looked.push_back(at.second); if(looked.size()>90) break;
            if(a.z<Shore || abs(Surface(a.x,a.y)-a.z)>1. || Aslant(a.x,a.y,2.2)>.16) continue;
            double least=1.e9; for(const auto& w:a.ways) if(w.second<least && w.second>1.5) { least=w.second; yaw=std::atan2(nodes[w.first].y-a.y,nodes[w.first].x-a.x); }
            x=a.x; y=a.y; found=true; break;
        }
    }
    if((drives && !found) || (walks && under<-90.)) {
        const double radius=walks?.8:2.2,most=walks?.34:.2,wide=walks?26.:130.,level=Surface(x,y);
        const bool wet=drives && level<Shore;
        double calm=wet?1.e9:Aslant(x,y,radius)-.05,calmX=x,calmY=y;             // nothing level anywhere: then where it is least aslant
        if(wet || calm+.05>most) for(double r=2.;r<=wide && !found;r+=r<20.?2.:5.) {
            double least=most; const int around=clamp(int(r*1.2),8,48); const double cx=x,cy=y; double bx=x,by=y;
            for(int k=0;k<around;k++) {
                const double a=k*Tau/around,px=cx+r*std::cos(a),py=cy+r*std::sin(a),z=Surface(px,py); if(z<Shore || abs(z-level)>3.+r*.35) continue;
                const double steep=Aslant(px,py,radius); if(steep<least) { least=steep; bx=px; by=py; found=true; }
                if(const double cost=steep+r*(walks?.01:.001);cost<calm) { calm=cost; calmX=px; calmY=py; }
            }
            if(found) { x=bx; y=by; }
        }
        if(!found) { x=calmX; y=calmY; }
    }
    game.Teleport(x,y,yaw);
    // In a cave: not on top of the mountain, but on the floor under it; on a ledge: not on the slope beside it. No car gets in there: it waits nearby, and he stands there himself. On the island of blocks it does.
    if(under>-90. && (walks || (drives && !blok::Eiland::Boven(x0,y0))) && !game.airborne) if(const double z=game.Floor(x0,y0,under+.3);abs(z-under)<.6) {
        if(drives) game.SetActiveForTest(Foot);
        // The nearest bit of that floor where nothing stands: the game measures its walls only when it has built everything, and a root or a stone may be one of them.
        Pose& me=game.fleet[Foot]; me.x=x0; me.y=y0; me.z=z; me.yaw=yaw0; me.speed=me.vz=0.;
        if(game.Obstructed(x0,y0,z,.35)) for(double r=.4,room=0.;r<=4. && room<.5;r+=.4) for(int k=0;k<16 && room<.5;k++) {
            const double px=x0+r*std::cos(k*Tau/16.),py=y0+r*std::sin(k*Tau/16.),pz=game.Floor(px,py,under+.3);
            if(abs(pz-under)<.6 && !game.Obstructed(px,py,pz,.35)) { me.x=px; me.y=py; me.z=pz; room=1.; }
        }
    }
}

std::shared_ptr<Atlas::Sketch> Atlas::Blank() { return std::make_shared<Sketch>(); }
void Atlas::Allow(Sketch& sketch,int looks,bool sameGoal)
{
    sketch.Begin(looks);
    if(!sameGoal) { sketch.arrival={}; sketch.Done(); }
}

// ---- Onto the road, along it, and off it again

// Every bit of road near him, the nearest first, with the way he gets there. Straight on when that
// is open. Otherwise round whatever stands in between, and from far away over the open country.
std::vector<Atlas::Join> Atlas::Joins(const Feeler& feel,const Foothold& at,double within,int most) const
{
    std::vector<Join> found;
    const int close=Nearest(at.x,at.y,within);
    if(close<0) return found;
    // The road of a bridge over his head is near, but it begins somewhere else: he looks further round then.
    const auto above=[&](double z,double d) { return max(0.,abs(z-at.z)-2.5-.25*d); };
    const double nearest=std::hypot(nodes[close].x-at.x,nodes[close].y-at.y);
    const auto cell=[](double v) { return clamp(int((v+Edge)/Cell),0,Side-1); };
    double about=nearest*1.25+18.;
    if(above(nodes[close].z,nearest)>0.) {
        // Under a long bridge everything near him is that bridge, and at the foot of a cliff the road on top: as far as the nearest road at his own height then.
        double level=within;
        for(int j=cell(at.y-within);j<=cell(at.y+within);j++) for(int i=cell(at.x-within);i<=cell(at.x+within);i++) for(int n:cells[size_t(j)*Side+i])
            if(const double d=std::hypot(nodes[size_t(n)].x-at.x,nodes[size_t(n)].y-at.y);d<level && !nodes[size_t(n)].ways.empty() && above(nodes[size_t(n)].z,d)<=0.) level=d;
        about=level<within?max(about+110.,level*1.25+18.):about+110.;
    }
    std::vector<std::pair<double,Join>> sides;
    for(int j=cell(at.y-about);j<=cell(at.y+about);j++) for(int i=cell(at.x-about);i<=cell(at.x+about);i++)
        for(int n:cells[size_t(j)*Side+i]) for(const Way& w:nodes[n].ways) {
            if(w.cut || w.first<n) continue;
            const Node &a=nodes[n],&b=nodes[w.first];
            const double dx=b.x-a.x,dy=b.y-a.y,t=clamp(((at.x-a.x)*dx+(at.y-a.y)*dy)/max(1.e-6,dx*dx+dy*dy),0.,1.);
            Join side;
            side.a=n; side.b=w.first; side.x=a.x+dx*t; side.y=a.y+dy*t; side.z=a.z+(b.z-a.z)*t;
            const double d=std::hypot(side.x-at.x,side.y-at.y);
            if(d<about) sides.push_back({d+8.*above(side.z,d),side});
        }
    // Far from every road: one across the water comes after all those on his own side. (Else the sixteen pieces he tries could all lie on the next island.)
    if(nearest>150. && feel.kind!=Kind::Boat && feel.kind!=Kind::Heli) for(auto& [order,side]:sides) for(const double t:{.2,.4,.6,.8}) if(Terrain(at.x+(side.x-at.x)*t,at.y+(side.y-at.y)*t)<-.5) order+=nearest*.5;
    std::sort(sides.begin(),sides.end(),[](const auto& p,const auto& q) { return p.first<q.first; });
    std::vector<Mark> marks;
    std::vector<Join> kept;
    int high=0; double first=1.e9;           // how far the nearest road is that he can hope to walk onto
    for(auto& [order,side]:sides) {
        const double d=std::hypot(side.x-at.x,side.y-at.y);
        const bool over=above(side.z,d)>0.;
        if(over && high>=8) continue;           // a bridge has a hundred pieces, and he needs only its nearest
        bool twice=false;
        for(const Join& k:kept) twice|=std::hypot(k.x-side.x,k.y-side.y)<2.;
        if(twice) continue;
        Foothold on;
        on.x=side.x; on.y=side.y; on.z=feel.game?feel.game->Floor(side.x,side.y,side.z+.5):side.z; on.open=true;
        double toll=0.;
        bool bare=kept.size()<8 && d<160.;
        for(double s=3.;bare && s<d;s+=1.5) bare=!feel.Walled(at.x+(on.x-at.x)*s/d,at.y+(on.y-at.y)*s/d,at.z+(on.z-at.z)*s/d,feel.bare);
        if(bare && feel.Line(at,on,toll) && toll<d*1.3+2.) {
            found.push_back(side);
            found.back().toll=toll;
            found.back().leg={{at.x,at.y,at.z},{on.x,on.y,on.z}};
            if(found.size()>=4) break;
        }
        kept.push_back(side); marks.push_back({on});
        if(over) high++; else first=min(first,d);
        if(kept.size()>=16) break;
    }
    if(!found.empty() || kept.empty()) return found;
    if(first>1.e8) first=std::hypot(kept[0].x-at.x,kept[0].y-at.y);
    Found way;
    const bool fine=first<110. || most>9000;
    if(fine) way=Seek(feel,at,marks,feel.pace,most);
    if(way.mark<0 && first>40.) {
        Feeler far=feel;
        far.rough=true; far.step=3.; far.room=feel.bare+.6;
        way=Seek(far,at,marks,12.,first>110.?16000:6000);
        feel.looks+=far.looks-feel.looks;
        if(way.mark>=0) {
            std::vector<Knot> leg;
            for(const Foothold& f:way.line) leg.push_back({f.x,f.y,f.z,Unseen});
            std::pair<int,int> block;
            if(Mend(feel,at,leg,block)) {
                found.push_back(kept[way.mark]);
                found.back().toll=way.toll;
                for(const Knot& k:leg) found.back().leg.push_back({k.x,k.y,k.z});
                return found;
            }
            way.mark=-1;
        }
        // A yard or a quay is too narrow for those strides.
        if(!fine && first<320.) way=Seek(feel,at,marks,feel.pace,9000);
    }
    if(way.mark<0 && feel.kind==Kind::Walk && !at.roof) {
        // A road on a dam, or with a wall along it: beside him there is no getting onto it, a hundred metres on there is. Pieces far apart now,
        // and squares of three metres that still know a ledge from a slope.
        const double round=min(within,max(320.,first*1.25+60.));
        std::vector<std::pair<double,int>> spread;
        for(int j=cell(at.y-round);j<=cell(at.y+round);j++) for(int i=cell(at.x-round);i<=cell(at.x+round);i++) for(int n:cells[size_t(j)*Side+i])
            if(const double d=std::hypot(nodes[size_t(n)].x-at.x,nodes[size_t(n)].y-at.y);d<round && !nodes[size_t(n)].ways.empty() && !nodes[size_t(n)].ways[0].cut && above(nodes[size_t(n)].z,d)<=0.) spread.push_back({d,n});
        std::sort(spread.begin(),spread.end());
        marks.clear(); kept.clear();
        for(const auto& [d,n]:spread) {
            const Node& q=nodes[size_t(n)];
            bool twice=false;
            for(const Join& k:kept) twice|=std::hypot(k.x-q.x,k.y-q.y)<18.;
            if(twice) continue;
            Join side; side.a=n; side.b=q.ways[0].first; side.x=q.x; side.y=q.y; side.z=q.z;
            Foothold on; on.x=q.x; on.y=q.y; on.z=feel.game?feel.game->Floor(q.x,q.y,q.z+.5):q.z; on.open=true;
            kept.push_back(side); marks.push_back({on});
            if(kept.size()>=40) break;
        }
        if(!kept.empty()) {
            Feeler fair=feel;
            fair.step=1.; fair.room=feel.bare+.3;
            way=Seek(fair,at,marks,3.,40000);
            feel.looks+=fair.looks-feel.looks;
            // With strides of a metre he looks over a thin wall: once more, closely.
            if(way.mark>=0) {
                std::vector<Knot> leg;
                for(const Foothold& f:way.line) leg.push_back({f.x,f.y,f.z,Unseen});
                std::pair<int,int> block;
                if(!Mend(feel,at,leg,block)) return found;
                found.push_back(kept[way.mark]);
                found.back().toll=way.toll;
                for(const Knot& k:leg) found.back().leg.push_back({k.x,k.y,k.z});
                return found;
            }
        }
    }
    if(way.mark<0) return found;
    found.push_back(kept[way.mark]);
    found.back().toll=way.toll;
    found.back().leg=Plain(way.line);
    return found;
}

// A* over the roads, from any of the places where he can come on to any where he can leave.
double Atlas::Along(const std::vector<Join>& on,const std::vector<Join>& off,const Pose& from,bool turns,
                    const std::vector<std::pair<int,int>>& shut,std::vector<Knot>& out) const
{
    constexpr float Never=std::numeric_limits<float>::max();
    std::vector<float> cost(nodes.size(),Never),rest(nodes.size(),Never);
    std::vector<int> back(nodes.size(),-1),door(nodes.size(),-1),gate(nodes.size(),-1);
    const auto closed=[&](int a,int b) {
        for(const auto& s:shut) if((s.first==a && s.second==b) || (s.first==b && s.second==a)) return true;
        return false;
    };
    const double gx=off[0].leg.front().x,gy=off[0].leg.front().y;
    using Entry=std::pair<float,int>;
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> open;
    const auto guess=[&](int n) { return float(std::hypot(nodes[n].x-gx,nodes[n].y-gy)); };
    float best=Never;
    int last=-1,here=-1,there=-1;
    for(int e=0;e<int(off.size());e++) if(!closed(off[e].a,off[e].b)) for(int n:{off[e].a,off[e].b}) {
        const float c=float(off[e].toll+std::hypot(nodes[n].x-off[e].x,nodes[n].y-off[e].y));
        if(c<rest[n]) { rest[n]=c; gate[n]=e; }
    }
    for(int e=0;e<int(on.size());e++) {
        if(closed(on[e].a,on[e].b)) continue;
        for(int n:{on[e].a,on[e].b}) {
            const double d=std::hypot(nodes[n].x-from.x,nodes[n].y-from.y);
            // Turning round costs a little, so he is sent on in the direction he faces.
            const double away=turns && d>2.?std::cos(std::atan2(nodes[n].y-from.y,nodes[n].x-from.x)-from.yaw):1.;
            const float c=float(on[e].toll+std::hypot(nodes[n].x-on[e].x,nodes[n].y-on[e].y)+(away<0.?14.:0.));
            if(c<cost[n]) { cost[n]=c; door[n]=e; open.push({c+guess(n),n}); }
        }
        // On and off along the same piece.
        for(int o=0;o<int(off.size());o++) if(on[e].a==off[o].a && on[e].b==off[o].b) {
            const float c=float(on[e].toll+off[o].toll+std::hypot(on[e].x-off[o].x,on[e].y-off[o].y));
            if(c<best) { best=c; last=-1; here=e; there=o; }
        }
    }
    while(!open.empty()) {
        const int n=open.top().second;
        const float total=open.top().first;
        open.pop();
        if(total>=best) break;
        if(total>cost[n]+guess(n)+.01f) continue;
        if(rest[n]<Never && cost[n]+rest[n]<best) { best=cost[n]+rest[n]; last=n; }
        for(const Way& w:nodes[n].ways) {
            const float c=cost[n]+w.second;
            if(w.cut || c>=cost[w.first] || closed(n,w.first)) continue;
            cost[w.first]=c; back[w.first]=n; door[w.first]=-1;
            open.push({c+guess(w.first),w.first});
        }
    }
    out.clear();
    if(best==Never) return 1.e18;
    std::vector<int> path;
    if(last>=0) {
        for(int n=last;n>=0;n=back[n]) { path.push_back(n); if(door[n]>=0) { here=door[n]; break; } }
        std::reverse(path.begin(),path.end());
        there=gate[last];
    }
    const Join &in=on[here],&gone=off[there];
    for(const Waypoint& p:in.leg) out.push_back({p.x,p.y,p.z,Looked});
    // The point on the road belongs to the piece it lies on: name the end he does not go to.
    out.back().node=!path.empty() && path.front()==in.a?in.b:in.a;
    for(int n:path) out.push_back({nodes[n].x,nodes[n].y,nodes[n].z,n});
    for(size_t k=gone.leg.size();k-->0;) out.push_back({gone.leg[k].x,gone.leg[k].y,gone.leg[k].z,Looked});
    out[out.size()-gone.leg.size()].node=!path.empty() && path.back()==gone.b?gone.a:gone.b;
    return best;
}

// Walks the way once with his own width, and leads it round whatever stands on it. False when there
// is no way round: `block` is then the piece of road that is shut.
bool Atlas::Mend(const Feeler& feel,const Foothold& at,std::vector<Knot>& way,std::pair<int,int>& block) const
{
    block={-1,-1};
    if(!feel.game) return true;
    Feeler quick=feel;
    if(feel.kind==Kind::Boat) { quick.rough=true; quick.room=feel.bare+1.; }
    // Spots he can stand on, between him and the place he has reached.
    Foothold good=at;
    std::vector<Foothold> passed{at};
    int patches=0;
    bool fine=true;
    for(size_t k=0;k+1<way.size() && fine;k++) {
        const Knot a=way[k],b=way[k+1];
        const bool road=a.node>=0 && b.node>=0, sure=!road && a.node==Looked && b.node==Looked;
        const double d=std::hypot(b.x-a.x,b.y-a.y);
        const int n=max(1,int(std::ceil(d/(road?1.5:quick.step))));
        if(!road && !sure) { good.x=a.x; good.y=a.y; good.z=a.z; }
        for(int i=sure?n:1;i<=n;i++) {
            Foothold next;
            next.x=a.x+(b.x-a.x)*i/n; next.y=a.y+(b.y-a.y)*i/n; next.z=a.z+(b.z-a.z)*i/n;
            if(sure) next.open=true;
            else if(road) next.open=!feel.Walled(next.x,next.y,next.z,feel.room);
            else next=quick.Feel(good,next.x,next.y,d/n);
            if(next.open) { good=next; passed.push_back(next); continue; }
            // Something is there. Where does the way go on behind it?
            std::vector<Mark> marks;
            std::vector<size_t> legs;
            double run=0.,clear=0.,wanted=1.;
            Foothold under=good;
            for(size_t q=k;q+1<way.size() && run<110. && marks.size()<4;q++) {
                const Knot &u=way[q],&v=way[q+1];
                const double e=std::hypot(v.x-u.x,v.y-u.y);
                const int m=max(1,int(std::ceil(e/1.5)));
                for(int s=q==k?max(1,int(std::ceil(double(i)/n*m))):1;s<=m && marks.size()<4;s++) {
                    run+=e/m;
                    under.x=u.x+(v.x-u.x)*s/m; under.y=u.y+(v.y-u.y)*s/m; under.z=u.z+(v.z-u.z)*s/m; under.swim=false;
                    const Foothold spot=feel.Feel(under,under.x,under.y,3.);
                    clear=spot.open?clear+e/m:0.;
                    if(clear>=wanted) { marks.push_back({spot,0.}); legs.push_back(q+1); wanted=clear+9.; }
                }
            }
            // A little before it, so that he does not first run into it.
            size_t from=passed.size()-1;
            for(double room=feel.kind==Kind::Walk?1.2:5.;from>0 && room>0.;from--) room-=std::hypot(passed[from].x-passed[from-1].x,passed[from].y-passed[from-1].y);
            Foothold begin=feel.Feel(passed[from],passed[from].x,passed[from].y,1.);
            if(!begin.open) begin=passed[from];
            Found round;
            if(!marks.empty() && ++patches<=8) round=Seek(feel,begin,marks,feel.pace,3500);
            if(round.mark<0) { block={a.node,b.node}; fine=false; break; }
            // Take out what lies between, and go on from there.
            size_t keep=k+1;
            while(keep>1 && std::hypot(way[keep-1].x-good.x,way[keep-1].y-good.y)<std::hypot(begin.x-good.x,begin.y-good.y)) keep--;
            std::vector<Knot> made(way.begin(),way.begin()+keep);
            for(const Foothold& f:round.line) made.push_back({f.x,f.y,f.z,Looked});
            // The last one lies on the old way again: what follows is checked like before.
            const size_t leg=legs[round.mark];
            made.back().node=way[leg].node>=0 && way[leg-1].node>=0?way[leg-1].node:way[leg].node;
            const size_t resumed=made.size()-1;
            made.insert(made.end(),way.begin()+leg,way.end());
            way.swap(made);
            good=marks[round.mark].at;
            passed.assign(1,good);
            k=resumed-1;
            break;
        }
    }
    feel.looks+=quick.looks-feel.looks>0?quick.looks-feel.looks:0;
    return fine;
}

// Nobody walks to a corner of the road and then comes back past himself. Where the way does that, at
// either end or halfway, and he can go straight on, what lies in between is left out.
void Atlas::Straighten(const Feeler& feel,const Foothold& at,std::vector<Knot>& way) const
{
    struct Bead { Knot at; size_t leg; double run; };
    const bool boat=feel.kind==Kind::Boat;
    int tries=14;
    for(int pass=0;pass<4 && tries>0;pass++) {
        // Beads on the way, a few metres apart.
        std::vector<Bead> beads;
        double run=0.;
        for(size_t k=0;k+1<way.size();k++) {
            const Knot &a=way[k],&b=way[k+1];
            const double d=std::hypot(b.x-a.x,b.y-a.y);
            const int n=max(1,int(std::ceil(d/3.)));
            for(int i=0;i<n;i++) { const double t=double(i)/n; beads.push_back({{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,i?b.node>=0 && a.node>=0?a.node:Looked:a.node},k,run+d*t}); }
            run+=d;
        }
        if(way.empty() || beads.size()<4) return;
        beads.push_back({way.back(),way.size()-1,run});
        const size_t last=beads.size()-1;
        // The longest trip for nothing.
        size_t from=0,to=0;
        double won=0.;
        const auto weigh=[&](size_t i,size_t j) {
            const Bead &a=beads[i],&b=beads[j];
            const double trip=b.run-a.run,d=std::hypot(b.at.x-a.at.x,b.at.y-a.at.y);
            const bool edge=i==0 || j==last;
            if(trip<10. || d>(edge?.6*trip:min(4.,.35*trip)) || trip-d<=won+.5) return;
            double toll=0.;
            Foothold here,there;
            if(i==0) here=at;
            else { here.x=a.at.x; here.y=a.at.y; here.z=feel.game && !boat?feel.game->Floor(a.at.x,a.at.y,a.at.z+.5):a.at.z; here.open=true; }
            there.x=b.at.x; there.y=b.at.y; there.z=feel.game && !boat?feel.game->Floor(b.at.x,b.at.y,b.at.z+.5):b.at.z;
            if(here.z<.1 || there.z<.1 || tries--<=0 || !feel.Line(here,there,toll) || toll>(edge?.75:.6)*trip) return;
            won=trip-d; from=i; to=j;
        };
        for(size_t j=last;j>0 && tries>0;j--) if(beads[j].run<120. && std::hypot(beads[j].at.x-beads[0].at.x,beads[j].at.y-beads[0].at.y)<.6*beads[j].run) { weigh(0,j); if(won>0.) break; }
        if(won<=0.) for(size_t i=0;i<last && tries>0;i++) if(run-beads[i].run<120. && std::hypot(beads[i].at.x-beads[last].at.x,beads[i].at.y-beads[last].at.y)<.6*(run-beads[i].run)) { weigh(i,last); if(won>0.) break; }
        if(won<=0. && !boat) for(size_t i=0;i<last && won<=0. && tries>0;i++) for(size_t j=min(last,i+90);j>i+3 && won<=0.;j--)
            if(abs(beads[j].at.x-beads[i].at.x)<4. && abs(beads[j].at.y-beads[i].at.y)<4. && abs(beads[j].at.z-beads[i].at.z)<1.) weigh(i,j);
        if(won<=0.) return;
        std::vector<Knot> made(way.begin(),way.begin()+beads[from].leg+1);
        const Knot leave{beads[from].at.x,beads[from].at.y,beads[from].at.z,Looked},enter{beads[to].at.x,beads[to].at.y,beads[to].at.z,Looked};
        if(std::hypot(made.back().x-leave.x,made.back().y-leave.y)>.05) made.push_back(beads[from].at);
        made.push_back(leave);
        made.push_back(enter);
        if(beads[to].at.node>=0) made.push_back(beads[to].at);
        made.insert(made.end(),way.begin()+min(way.size(),beads[to].leg+1),way.end());
        way.swap(made);
    }
}

// Over the road. A street that turns out to be shut is left out, and then he goes another way.
bool Atlas::ByRoad(const Feeler& feel,const Pose& from,const Foothold& at,const std::vector<Join>& on,const std::vector<Join>& off,double most,std::vector<Knot>& out) const
{
    if(on.empty() || off.empty()) return false;
    std::vector<std::pair<int,int>> none;
    const size_t turn=feel.sketch?feel.sketch->round++:0;
    if(feel.sketch && feel.sketch->shut.size()<=turn) feel.sketch->shut.resize(turn+1);
    std::vector<std::pair<int,int>>& shut=feel.sketch?feel.sketch->shut[turn]:none;
    while(shut.size()<5) {
        if(Along(on,off,from,feel.kind==Kind::Car,shut,out)>most) return false;
        std::pair<int,int> block;
        if(Mend(feel,at,out,block)) return true;
        if(feel.sketch && feel.sketch->paused) return false;
        if(block.first<0 || block.second<0) return false;
        shut.push_back(block);
        if(feel.Tired()) return false;
    }
    return false;
}

bool Atlas::Afloat(double x,double y) const
{
    const int i=int((x+Edge-140.)/Pool),j=int((y+Edge-140.)/Pool);
    return i>=0 && j>=0 && i<Pools && j<Pools && water[size_t(j)*Pools+i];
}
bool Atlas::Clear(double ax,double ay,double bx,double by) const
{
    const double d=std::hypot(bx-ax,by-ay);
    const int n=max(1,int(std::ceil(d/(Pool*.2))));
    for(int i=0;i<=n;i++) if(!Afloat(ax+(bx-ax)*i/n,ay+(by-ay)*i/n)) return false;
    return true;
}

// Over open water: out of the harbour first, then from square to square, and in again at the end.
// When the goal lies on land or in another lake it ends at the nearest water he can sail to.
bool Atlas::ByWater(const Feeler& feel,const Foothold& at,double x,double y,std::vector<Knot>& out) const
{
    const auto middle=[](int cell) {
        Foothold f;
        f.x=(cell%Pools+.5)*Pool-Edge+140.; f.y=(cell/Pools+.5)*Pool-Edge+140.; f.z=.13; f.open=true;
        return f;
    };
    // The squares of open water around a place, the nearest first.
    const auto around=[&](double px,double py,int most) {
        std::vector<std::pair<double,int>> list;
        const int ci=int((px+Edge-140.)/Pool),cj=int((py+Edge-140.)/Pool);
        for(int j=max(0,cj-7);j<=min(Pools-1,cj+7);j++) for(int i=max(0,ci-7);i<=min(Pools-1,ci+7);i++)
            if(const int c=j*Pools+i;water[c]) list.push_back({std::hypot(middle(c).x-px,middle(c).y-py),c});
        std::sort(list.begin(),list.end());
        if(int(list.size())>most) list.resize(most);
        return list;
    };
    // Out onto the open water: straight on, or round the piers.
    const auto reach=[&](const Foothold& f,std::vector<Foothold>& leg) {
        const auto list=around(f.x,f.y,10);
        std::vector<Mark> marks;
        for(const auto& [d,c]:list) {
            double toll=0.;
            leg={f,middle(c)};
            if(feel.Line(f,middle(c),toll)) return c;
            marks.push_back({middle(c)});
        }
        if(marks.empty()) return -1;
        const Found way=Seek(feel,f,marks,feel.pace,4500);
        if(way.mark<0) return -1;
        leg=way.line;
        return list[way.mark].second;
    };
    std::vector<Foothold> depart,arrive;
    const int start=reach(at,depart);
    if(start<0) return false;
    int end=-1;
    const auto berths=feel.Perch(x,y,0.,60.);
    for(size_t k=0;k<berths.size() && k<3 && end<0;k++) end=reach(berths[k],arrive);
    if(end>=0 && lake[end]!=lake[start]) end=-1;
    // A search that is not done yet has found nothing yet: then the next step goes on with this same shore, and not with another.
    const auto waits=[&] { return feel.sketch && feel.sketch->paused; };
    if(end>=0 && Sail(feel,at,depart,arrive,start,end,out)) return true;
    if(waits()) return false;
    // The goal lies on land. He goes ashore where the rest is short, but he does not sail round the world for that.
    const int total=Pools*Pools;
    constexpr double Ashore=2.5;             // a metre on land counts for this many on the water
    // In the game this takes several steps: what was found in the step before is still true.
    Sketch::Shores own;
    Sketch::Shores& c=feel.sketch?feel.sketch->shores:own;
    const bool fresh=c.x!=at.x || c.y!=at.y || c.goalX!=x || c.goalY!=y || !c.laid;
    if(fresh) { c={}; c.x=at.x; c.y=at.y; c.goalX=x; c.goalY=y; c.laid=true; c.cost.assign(size_t(total),std::numeric_limits<float>::max()); c.bare.assign(size_t(total),0); c.cost[size_t(start)]=0.f; c.open.push({0.f,start}); }
    // A beach under a mountain is no place to land: he has to get on a road there. Close to the goal it is.
    const auto wild=[&](int n) {
        const double far=std::hypot(middle(n).x-x,middle(n).y-y);
        const int road=Nearest(middle(n).x,middle(n).y,420.);
        // The road of a bridge overhead is of no use to him.
        const double off=road<0 || nodes[road].z>Terrain(nodes[road].x,nodes[road].y)+2.?420.:std::hypot(nodes[road].x-middle(n).x,nodes[road].y-middle(n).y);
        return min(2.*far,9.*max(0.,off-70.));
    };
    // As far over the water as a shore can still be worth it: `more` metres of walking worse than the best.
    const auto spread=[&](double more) {
        int laid=0;
        while(!c.open.empty()) {
            // The whole sea at once takes a few hundredths of a second, and that he feels: so many squares in a step.
            if(feel.sketch && ++laid>6000) { feel.sketch->paused=true; return; }
            const auto [sum,n]=c.open.top();
            if(sum*Pool>c.best+Ashore*more) break;
            c.open.pop();
            if(sum>c.cost[size_t(n)]+.001f) continue;
            double worth=sum*Pool+Ashore*std::hypot(middle(n).x-x,middle(n).y-y);
            if(worth<c.best) worth+=wild(n);
            c.best=min(c.best,worth); c.list.push_back({worth,n});
            for(int dj=-1;dj<=1;dj++) for(int di=-1;di<=1;di++) {
                const int i=n%Pools+di,j=n/Pools+dj,o=j*Pools+i;
                if((!di && !dj) || i<0 || j<0 || i>=Pools || j>=Pools || !water[o]) continue;
                if(const float far=sum+(di && dj?1.4142f:1.f);far<c.cost[size_t(o)]) { c.cost[size_t(o)]=far; c.open.push({far,o}); }
            }
        }
    };
    // Can he walk on from there? In a straight line up the beach to the goal, or to a road on the ground that belongs to the same net as the goal.
    // Below a cliff, or on another island, he would stand still in front of an arrow that points at the rock.
    const auto climbs=[&](double ax,double ay,double bx,double by1) {
        const double d=std::hypot(bx-ax,by1-ay); const int parts=max(1,int(std::ceil(d/3.)));
        double last=-1.2,wet=0.;
        for(int i=1;i<=parts;i++) {
            const double z=max(-1.2,Terrain(ax+(bx-ax)*i/parts,ay+(by1-ay)*i/parts));
            if(z<=-1.2 && (wet+=d/parts)>120.) return false;
            if(abs(z-last)>max(.5,.6*d/parts)) return false;
            last=z;
        }
        return true;
    };
    const auto ways=[&](double px,double py,double within) {
        std::vector<std::pair<double,int>> close;
        const int ci=int((px+Edge)/Cell),cj=int((py+Edge)/Cell),wide=int(std::ceil(within/Cell));
        for(int j=max(0,cj-wide);j<=min(Side-1,cj+wide);j++) for(int i=max(0,ci-wide);i<=min(Side-1,ci+wide);i++) for(int o:cells[size_t(j)*Side+i])
            if(const double d=std::hypot(nodes[size_t(o)].x-px,nodes[size_t(o)].y-py);d<within) close.push_back({d,o});
        std::sort(close.begin(),close.end());
        return close;
    };
    // Which roads lead to the goal: one that runs past it, or one he can walk to it from. An island or a rock without one he can only sail to.
    if(fresh) { int looked=0; for(const auto& [d,o]:ways(x,y,900.)) { if(d<40. || climbs(nodes[size_t(o)].x,nodes[size_t(o)].y,x,y)) { c.net=drive[size_t(o)]; c.alone=false; break; } if(++looked>=60) break; } }
    // A town on a terrace, a street behind a wall: only a walk from the goal itself tells which roads he can really take.
    if(!c.asked) {
        if(feel.game) {
            Feeler foot(feel.game,Kind::Walk); foot.sketch=feel.sketch; foot.swimX=x; foot.swimY=y; foot.swims=1.e9;
            const auto spots=foot.Perch(x,y,Surface(x,y),14.);
            std::vector<Join> onto;
            if(!spots.empty()) { foot.Anchor(spots[0]); onto=Joins(foot,spots[0],900.,9000); }
            feel.looks+=foot.looks;
            if(feel.sketch && feel.sketch->paused) return false;
            for(const Join& j:onto) if(j.a>=0) { c.net=drive[size_t(j.a)]; c.alone=false; break; }
        }
        c.asked=true;
    }
    const int net=c.net; const bool alone=c.alone;
    const auto lands=[&](int n) {
        const Foothold f=middle(n);
        if(std::hypot(f.x-x,f.y-y)<(alone?1500.:700.) && climbs(f.x,f.y,x,y)) return true;
        if(alone) return false;
        int looked=0;
        for(const auto& [d,o]:ways(f.x,f.y,420.)) {
            const Node& q=nodes[size_t(o)];
            if(drive[size_t(o)]!=net || q.z>Terrain(q.x,q.y)+2.) continue;
            if(climbs(f.x,f.y,q.x,q.y)) return true;
            if(++looked>=30) break;
        }
        return false;
    };
    // The land between does not tell everything: rocks, walls, a dam he does not get onto. So he really tries it before the boat goes there:
    // out of the water, and by a road of the goal or straight up to it. 1 yes, 0 no, -1 not known yet.
    const auto walks=[&](int n) {
        if(!feel.game) return 1;
        Feeler foot(feel.game,Kind::Walk); foot.sketch=feel.sketch; foot.swimX=x; foot.swimY=y; foot.swims=1.e9;
        Foothold f=middle(n); f.z=feel.game->tide-1.; f.swim=true;
        foot.Anchor(f);
        const Foothold land=Landfall(foot,f,x,y);
        bool good=false;
        if(!foot.Tired()) {
            if(land.open) { f=land; foot.Anchor(f); }
            if(alone) {
                std::vector<Mark> marks;
                for(const Foothold& to:foot.Perch(x,y,Surface(x,y),14.)) marks.push_back({to});
                if(!marks.empty()) {
                    Feeler wide=foot; wide.rough=true; wide.step=3.; wide.room=foot.bare+.6;
                    const Found way=Seek(wide,f,marks,12.,16000); foot.looks+=wide.looks-foot.looks;
                    good=way.mark>=0;
                    if(!good) good=Seek(foot,f,marks,foot.pace,16000).mark>=0;
                }
            } else for(const Join& j:Joins(foot,f,700.,9000)) good|=j.a>=0 && drive[size_t(j.a)]==net;
        }
        feel.looks+=foot.looks;
        return feel.sketch && feel.sketch->paused?-1:good?1:0;
    };
    // First only such shores: near by, and only when there is none, farther and farther. In the end the nearest one as it comes.
    const auto near=[&](const std::vector<int>& those,int n,double within) { for(int o:those) if(std::hypot(middle(o).x-middle(n).x,middle(o).y-middle(n).y)<within) return true; return false; };
    const double Tiers[]={400.,alone?1500.:1000.,alone?5000.:2000.};
    for(;c.round<3;c.round++,c.next=0) {
        if(c.next==0) { spread(Tiers[c.round]); if(feel.sketch && feel.sketch->paused) return false; std::sort(c.list.begin(),c.list.end()); }
        for(;c.next<c.list.size();c.next++) {
            const auto [worth,n]=c.list[c.next];
            if(worth>c.best+Ashore*Tiers[c.round] || c.refused>=16) break;
            // Open sea is no shore: there has to be land beside it.
            bool land=std::hypot(middle(n).x-x,middle(n).y-y)<300.;
            for(int dj=-2;dj<=2 && !land;dj++) for(int di=-2;di<=2 && !land;di++) { const int i=n%Pools+di,j=n/Pools+dj; land=i>=0 && j>=0 && i<Pools && j<Pools && !water[j*Pools+i]; }
            if(!land || c.bare[size_t(n)]) continue;
            const bool may=lands(n);
            const int does=may?walks(n):0;
            if(does<0) return false;                            // the next step goes on from here
            if(does>0 && Sail(feel,at,depart,{},start,n,out)) return true;
            if(waits()) return false;
            c.refused+=may;
            for(int dj=-1;dj<=1;dj++) for(int di=-1;di<=1;di++) if(const int i=n%Pools+di,j=n/Pools+dj;i>=0 && j>=0 && i<Pools && j<Pools) c.bare[size_t(j*Pools+i)]=1;
        }
    }
    for(const auto& [worth,n]:c.list) {
        if(worth>c.best+Ashore*400. || c.tried.size()>=5) break;
        if(near(c.tried,n,70.)) continue;
        if(Sail(feel,at,depart,{},start,n,out)) return true;
        if(waits()) return false;
        c.tried.push_back(n);
    }
    return false;
}

// From square to square over the water, between two legs that were looked at closely. Without the last one it ends on the water.
bool Atlas::Sail(const Feeler& feel,const Foothold& at,const std::vector<Foothold>& depart,const std::vector<Foothold>& arrive,int start,int end,std::vector<Knot>& out) const
{
    const auto middle=[](int cell) {
        Foothold f;
        f.x=(cell%Pools+.5)*Pool-Edge+140.; f.y=(cell/Pools+.5)*Pool-Edge+140.; f.z=.13; f.open=true;
        return f;
    };
    const bool got=!arrive.empty();
    out.clear();
    const int total=Pools*Pools,ei=end%Pools,ej=end/Pools;
    std::vector<float> cost(total,std::numeric_limits<float>::max());
    std::vector<int> back(total,-1);
    using Entry=std::pair<float,int>;
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> open;
    // The shortest it can be from square to square, and a hair more, so that over open sea he looks along one line and not over the whole of it.
    const auto guess=[&](int n) { const int a=abs(n%Pools-ei),b=abs(n/Pools-ej); return 1.02f*(float(max(a,b))+.4142f*float(min(a,b))); };
    cost[start]=0.f; open.push({guess(start),start});
    int tip=start,seen=0;
    while(!open.empty() && ++seen<total) {
        const int n=open.top().second; const float sum=open.top().first; open.pop();
        if(guess(n)<guess(tip)) tip=n;
        if(n==end) break;
        if(sum>cost[n]+guess(n)+.001f) continue;
        for(int dj=-1;dj<=1;dj++) for(int di=-1;di<=1;di++) {
            const int i=n%Pools+di,j=n/Pools+dj;
            if((!di && !dj) || i<0 || j<0 || i>=Pools || j>=Pools) continue;
            const int o=j*Pools+i;
            if(!water[o]) continue;
            // A little room from the shore when there is some.
            float extra=0.f;
            if(i>0 && j>0 && i<Pools-1 && j<Pools-1 && !(water[o-1] && water[o+1] && water[o-Pools] && water[o+Pools])) extra=.8f;
            // Between two squares that only touch at a corner he goes when there is nothing else: the shore sticks out there.
            if(di && dj) extra+=2.5f*float(!water[n+di])+2.5f*float(!water[n+dj*Pools]);
            const float c=cost[n]+(di && dj?1.4142f:1.f)+extra;
            if(c<cost[o]) { cost[o]=c; back[o]=n; open.push({c+guess(o),o}); }
        }
    }
    std::vector<Foothold> squares;
    for(int n=tip;n>=0;n=back[n]) squares.push_back(middle(n));
    std::reverse(squares.begin(),squares.end());
    for(const Foothold& f:depart) out.push_back({f.x,f.y,.13,Looked});
    // Pull the string tight: straight lines wherever the water allows, and nothing stands in it.
    const auto empty=[&](const Knot& a,const Foothold& b) {
        const double d=std::hypot(b.x-a.x,b.y-a.y);
        const int n=max(1,int(d/4.));
        for(int i=1;i<=n;i++) {
            const double px=a.x+(b.x-a.x)*i/n,py=a.y+(b.y-a.y)*i/n;
            if(Terrain(px,py)>-1. || feel.Walled(px,py,.13,feel.room)) return false;       // (a rock smaller than a square of water)
        }
        return true;
    };
    size_t k=0;
    while(k+1<squares.size()) {
        size_t farthest=k+1;
        for(size_t o=k+2;o<squares.size() && o<k+90;o++)
            if(Clear(out.back().x,out.back().y,squares[o].x,squares[o].y)) farthest=o;
        while(farthest>k+1 && !empty(out.back(),squares[farthest])) farthest=k+1+(farthest-k-1)/2;
        out.back().node=Unseen;
        out.push_back({squares[farthest].x,squares[farthest].y,.13,Unseen});
        k=farthest;
    }
    if(got) for(size_t q=arrive.size();q-->0;) {
        if(q+1==arrive.size()) continue;         // the square itself is there already
        out.push_back({arrive[q].x,arrive[q].y,.13,Looked});
    }
    // The middle of the first square may lie behind him, and that of the last one past the goal.
    for(int side=0;side<2;side++) {
        for(size_t q=min(out.size()-1,size_t(12));q>1;q--) {
            Foothold a,b; double toll=0.;
            a.x=out[0].x; a.y=out[0].y; a.z=b.z=.13; b.x=out[q].x; b.y=out[q].y; a.open=b.open=true;
            if(std::hypot(b.x-a.x,b.y-a.y)>600. || !feel.Line(a,b,toll)) continue;
            out.erase(out.begin()+1,out.begin()+std::ptrdiff_t(q));
            break;
        }
        std::reverse(out.begin(),out.end());
        if(!got) { if(side==0) std::reverse(out.begin(),out.end()); break; }
    }
    std::pair<int,int> block;
    return Mend(feel,at,out,block);
}

bool Atlas::Open(const Game& game,const Waypoint& from,const Waypoint& to,Kind how,double spare)
{
    if(how==Kind::Plane || how==Kind::Heli) return true;
    Feeler feel(&game,how);
    feel.tight=spare>0.?feel.bare+.005:feel.bare*.95;
    feel.room=spare>0.?feel.bare+spare:feel.bare*.95;
    feel.brisk=how!=Kind::Walk; feel.indoors=true;
    if(how==Kind::Walk) feel.step=.18;
    feel.swimX=from.x; feel.swimY=from.y; feel.swims=1.e9;
    Foothold at;
    at.x=from.x; at.y=from.y; at.z=how==Kind::Boat?.13:from.z;
    at.swim=how==Kind::Walk && game.Swimming();
    if(at.swim) at.z=game.tide-1.;
    Foothold end; double toll=0.;
    feel.Anchor(at);
    return feel.Line(at,to.x,to.y,end,toll) && (at.swim || end.swim || how==Kind::Boat || abs(end.z-to.z)<1.1);
}

// ---- The stations up in the air (IslandRailLucht.cpp)
// Only their own stairs lead there, and those begin where nobody would look for them who comes straight from the street. So the way is made of three
// pieces: over the land to the foot of the stairs, up the flights, and across the deck.
namespace
{
struct Loft
{
    const RailDeck* deck=nullptr;
    double on=-1.;                                  // he is on the stairs already: so far from their head, metres
    Waypoint Foot(double out=1.6) const { return deck->At(deck->foot.x+deck->du*out,deck->foot.y+deck->dv*out,deck->foot.z); }
    Waypoint Head() const { const auto& f=deck->flights.front(); return deck->At(f.u-deck->du*.2,f.v-deck->dv*.2,deck->top); }
    double Run() const { return double(deck->flights.size())*(RailDeck::Run+RailDeck::Rest)-RailDeck::Rest; }
    // The stairs from the head down, between two places on them.
    std::vector<Waypoint> Steps(double a0,double a1) const
    {
        std::vector<Waypoint> line; const int n=max(1,int(std::ceil((a1-a0)/1.5)));
        for(int i=0;i<=n;i++) {
            const double a=a0+(a1-a0)*i/n; const auto& f=deck->flights.front();
            const int k=clamp(int(a/(RailDeck::Run+RailDeck::Rest)),0,int(deck->flights.size())-1);
            const double down=a<=0.?0.:deck->flights[size_t(k)].fall*(k+min(1.,(a-k*(RailDeck::Run+RailDeck::Rest))/RailDeck::Run));
            line.push_back(deck->At(f.u+deck->du*a,f.v+deck->dv*a,deck->top-down));
        }
        return line;
    }
};
// The one this spot belongs to: on its platform or its deck, or (for somebody who stands there now) on its stairs.
Loft LoftAt(double x,double y,double z,bool stairs)
{
    for(int k=0;k<StationCount;k++) if(const RailDeck* d=RailDeckAt(k);d && !d->flights.empty() && std::hypot(x-d->x,y-d->y)<90.) {
        const double c=std::cos(d->yaw),s=std::sin(d->yaw),u=(x-d->x)*c+(y-d->y)*s,v=(y-d->y)*c-(x-d->x)*s;
        if(z>d->top-1.2 && z<d->top+2.6 && ((abs(u)<Rail::Halfway && v>Rail::Edge-.4 && v<Rail::Edge+Rail::Width+.6) || (abs(u)<d->half+.6 && v>0. && v<d->out+.3))) return {d,-1.};
        if(!stairs) continue;
        const auto& f=d->flights.front(); Loft l{d,-1.};
        const double a=(u-f.u)*d->du+(v-f.v)*d->dv,b=abs((u-f.u)*d->dv-(v-f.v)*d->du);
        if(a>0. && a<l.Run() && b<RailDeck::Half+.2 && z>d->foot.z+.5 && z<d->top+.5 && abs(l.Steps(a,a).front().z-z)<1.5) { l.on=a; return l; }
    }
    return {};
}
}

double Atlas::Footing(double x,double y)
{
    for(int k=0;k<StationCount;k++) if(const RailDeck* d=RailDeckAt(k);d && LoftAt(x,y,d->top,false).deck==d) return d->top;
    return Surface(x,y);
}

Route Atlas::Find(const Pose& from,double x,double y,double z,Kind how,const Game* game,double reach,Sketch* sketch) const
{
    Route out;
    out.kind=how; out.goalX=x; out.goalY=y; out.goalZ=z;
    // To the platform of a station in the air, or down from there.
    if(how==Kind::Walk && game) {
        const Loft there=LoftAt(x,y,z,false),here=LoftAt(from.x,from.y,game->Floor(from.x,from.y,from.z+.1),true);
        if((there.deck || here.deck) && !(there.deck==here.deck && here.on<0.)) {
            // Across the deck: a small search on a flat floor.
            const auto across=[&](const Waypoint& a,double bx,double by1,double bz,std::vector<Waypoint>& line) {
                Feeler deck(game,Kind::Walk); deck.shelter=.2;
                Foothold f; f.x=a.x; f.y=a.y; f.z=game->Floor(a.x,a.y,a.z+.3); f.open=true; deck.Anchor(f);
                std::vector<Mark> marks; for(const Foothold& q:deck.Perch(bx,by1,bz+.3,8.)) if(abs(q.z-f.z)<2.) marks.push_back({q,std::hypot(q.x-bx,q.y-by1)*2.});
                if(marks.empty()) return false;
                std::vector<Foothold> legs; double toll=0.;
                if(deck.Line(f,marks[0].at,toll)) legs={f,marks[0].at};
                else { const Found way=Seek(deck,f,marks,deck.pace,9000); if(way.mark<0) return false; legs=way.line; }
                line.push_back({f.x,f.y,f.z});
                for(size_t k=1;k<legs.size();k++) {
                    const int n=max(1,int(std::ceil(std::hypot(legs[k].x-legs[k-1].x,legs[k].y-legs[k-1].y)/2.)));
                    for(int i=1;i<=n;i++) { Waypoint p{legs[k-1].x+(legs[k].x-legs[k-1].x)*i/n,legs[k-1].y+(legs[k].y-legs[k-1].y)*i/n,0.}; p.z=game->Floor(p.x,p.y,legs[k].z+.5); line.push_back(p); }
                }
                return true;
            };
            const Loft& l=there.deck && there.deck!=here.deck && !here.deck?there:here.deck?here:there;
            const bool climbs=there.deck==l.deck;           // up these stairs; otherwise down them, and on from their foot
            std::vector<Waypoint> above; const Waypoint head=l.Head(),foot=l.Foot();
            if(climbs?across(head,x,y,z,above):l.on>=0. || across({from.x,from.y,from.z},head.x,head.y,head.z,above)) {
                Route rest;
                if(climbs && l.on<0.) {
                    rest=Find(from,foot.x,foot.y,foot.z,how,game,reach,sketch);
                    if(rest.pending || !rest.possible) { rest.goalX=x; rest.goalY=y; rest.goalZ=z; if(!rest.line.empty()) rest.gap=std::hypot(rest.line.back().x-x,rest.line.back().y-y); return rest; }
                } else if(!climbs) {
                    Pose low=from; low.x=foot.x; low.y=foot.y; low.z=foot.z; low.vz=0.;
                    rest=Find(low,x,y,z,how,game,reach,sketch);
                    if(rest.pending) return rest;
                }
                std::vector<Waypoint> steps=climbs?l.Steps(0.,l.on>=0.?l.on:l.Run()):l.Steps(max(0.,l.on),l.Run());
                if(climbs) {
                    std::reverse(steps.begin(),steps.end());
                    out.line=rest.line; out.line.insert(out.line.end(),steps.begin(),steps.end()); out.line.insert(out.line.end(),above.begin(),above.end());
                    out.gap=std::hypot(above.back().x-x,above.back().y-y); out.possible=out.gap<=max(reach,4.);
                } else {
                    out.line=above; out.line.insert(out.line.end(),steps.begin(),steps.end()); out.line.insert(out.line.end(),rest.line.begin(),rest.line.end());
                    out.gap=rest.gap; out.possible=rest.possible;
                }
                if(out.gap<.05) out.gap=0.;
                out.roads=rest.roads; out.looks=rest.looks;
                for(size_t i=1;i<out.line.size();i++) out.length+=std::hypot(out.line[i].x-out.line[i-1].x,out.line[i].y-out.line[i-1].y);
                if(sketch) sketch->Done();
                return out;
            }
        }
    }
    // A pin on a station has the height of the ground there, inside the platform, and then the rails beside it lie nearer: he wants to be on top.
    if(double s=0.,side=0.,rail=0.;how==Kind::Walk && RailNear(x,y,Rail::Edge+Rail::Width,s,side,rail) && z>rail-3. && z<rail+Rail::Floor && StationNear(x,y,rail+Rail::Floor,0.)>=0) z=rail+Rail::Floor;
    const double straight=std::hypot(x-from.x,y-from.y);
    const auto measure=[&] {
        for(size_t i=1;i<out.line.size();i++) out.length+=std::hypot(out.line[i].x-out.line[i-1].x,out.line[i].y-out.line[i-1].y);
    };
    if(how==Kind::Plane || how==Kind::Heli) {
        if(sketch) sketch->Done();
        out.line=Fine({{from.x,from.y,from.z},{x,y,z}},false,8.);
        for(size_t i=1;i+1<out.line.size();i++) { Waypoint& p=out.line[i]; p.z=max(p.z,Terrain(p.x,p.y)+30.); }
        measure();
        return out;
    }
    Feeler feel(game,how);
    feel.sketch=sketch;
    const bool foot=how==Kind::Walk;
    // Where he is. Whatever touches him there does not hold him.
    Foothold at;
    feel.swimX=x; feel.swimY=y; feel.swims=1.e9;
    // Just put on land from the water by the map he still swims for a moment, but not there.
    if(foot && game && game->Swimming() && from.z<game->tide+1.5) { at.swim=true; at.z=game->tide-1.; }
    else if(how==Kind::Boat) at.z=.13;
    else { at.z=game?game->Floor(from.x,from.y,from.z+.1):Under(from.x,from.y,from.z+.1); at.swim=foot && at.z<-Game::Chest; if(at.swim) at.z=-1.; }
    at.x=from.x; at.y=from.y;
    feel.Anchor(at);
    std::vector<Waypoint> swum;
    const Foothold land=at.swim && game && straight>90.?Landfall(feel,at,x,y):Foothold();
    if(feel.Tired()) { out.pending=true; out.possible=false; out.gap=straight; out.looks=feel.looks; return out; }
    if(land.open) {
        const double d=std::hypot(land.x-at.x,land.y-at.y);
        const int n=max(1,int(std::ceil(d/2.)));
        for(int i=0;i<n;i++) swum.push_back({at.x+(land.x-at.x)*i/n,at.y+(land.y-at.y)*i/n,at.z+1.});
        at=land;
        feel.Anchor(at);
    }
    const bool swimming=at.swim;
    { const Foothold here=feel.Feel(at,at.x,at.y,0.); at.roof=here.roof; at.trap=here.trap; at.snug=here.snug; at.open=true; }
    feel.indoors=at.roof;
    // Where he is going: there, or a place beside it where he can be.
    std::vector<Foothold> perches;
    bool shore=how!=Kind::Boat;
    const bool looked=sketch && sketch->arrival.looked;
    if(!looked) for(int j=-3;j<=3;j++) for(int i=-3;i<=3;i++) shore=shore || Afloat(x+i*Pool,y+j*Pool);
    if(sketch) perches=sketch->arrival.perches;
    if(!looked && shore) perches=feel.Perch(x,y,how==Kind::Boat?0.:z,foot?14.:how==Kind::Car?30.:60.);
    if(sketch) { sketch->arrival.perches=perches; sketch->arrival.looked=true; }
    feel.Tired();
    const bool good=!perches.empty();
    Foothold to;
    to.x=x; to.y=y; to.z=z;
    if(good) to=perches[0];
    std::vector<Mark> marks;
    for(const Foothold& f:perches) marks.push_back({f,std::hypot(f.x-x,f.y-y)*2.});
    // He walks to the water and swims the last bit. Half the bay is no way to get somewhere.
    feel.swims=swimming?1.e9:to.swim?80.:-1.;
    const double lift=abs(to.z-at.z), high=max(abs(to.z-Surface(x,y)),abs(at.z-Surface(at.x,at.y)));
    if(at.roof || to.roof || max(lift*.5,high)>2.5) feel.shelter=.2;
    // Stairs and lifts make for a long search, open ground for a short one.
    const int most=foot?high>2.5?high>15.?60000:24000:9000:5000;        // the cruise ship is a town of its own
    std::vector<Knot> way,poor;
    bool done=false;
    double gap=straight,short_=straight;         // how far `way` and `poor` stay from the goal
    const auto keep=[&](const std::vector<Foothold>& line,std::vector<Knot>& into,int sort) { into.clear(); for(const Foothold& f:line) into.push_back({f.x,f.y,f.z,sort}); };
    // A driver gets out and takes the stairs, so for him only the ground counts.
    const auto shy=[&](const Foothold& f) { return std::hypot(std::hypot(f.x-x,f.y-y),foot?f.z-to.z:0.); };
    const auto local=[&](double& toll) {
        toll=0.;
        if(feel.Line(at,to,toll) && toll<straight*(at.swim?3.6:1.3)+2.) { keep({at,to},way,Looked); return true; }
        const Found found=Seek(feel,at,marks,feel.pace,most);
        toll=found.toll;
        if(found.mark>=0) { to=marks[found.mark].at; keep(found.line,way,Looked); return true; }
        if(const double d=found.line.empty()?short_:shy(found.line.back());d<short_) { short_=d; keep(found.line,poor,Looked); }
        return false;
    };
    const auto waits=[&] { return sketch && sketch->paused; };
    Sketch::Arrival fixed;
    if(sketch) fixed=sketch->arrival;
    double toll=0.;
    if(how==Kind::Boat) {
        Foothold end;
        if(good && straight<700. && feel.Line(at,to.x,to.y,end,toll)) { keep({at,to},way,Looked); done=true; }
        else if(good && straight<60.) done=local(toll);
        if(!done) { way.clear(); done=ByWater(feel,at,x,y,way) && way.size()>1; }
        if(!done) way.clear();
        else gap=std::hypot(way.back().x-x,way.back().y-y);
    } else {
        bool tried=false;
        if(good && straight<(foot?160.:35.)) { tried=true; done=local(toll); }
        else if(good && swimming && straight<700. && feel.Line(at,to,toll)) { keep({at,to},way,Looked); done=true; }
        std::vector<Join> on;
        if(!done && !waits()) {
            // What was found in the step before is still true.
            const auto joins=[&](const Foothold& spot,double within) {
                const size_t k=sketch?sketch->gate++:0;
                if(sketch && k<sketch->gates.size()) return sketch->gates[k];
                std::vector<Join> got=Joins(feel,spot,within,most);
                if(sketch && !sketch->paused) { sketch->gates.push_back(got); feel.Tired(); }
                return got;
            };
            on=joins(at,700.);
            // He stands between two walls: then he only just has to fit.
            if(on.empty() && !waits()) { feel.room=feel.bare+.08; on=joins(at,700.); }
            std::vector<Join> off;
            if(fixed.known) { off=fixed.off; if(!off.empty()) to=fixed.to; }
            else if(!on.empty()) {
                for(size_t k=0;k<perches.size() && k<3 && off.empty();k++) { off=joins(perches[k],900.); if(!off.empty()) to=perches[k]; }
                fixed.known=true; fixed.to=to; fixed.off=off;
            }
            // Going round by the road makes no sense for a short hop.
            const double detour=!foot && straight<90.?straight*1.8:1.e17;
            done=out.roads=!waits() && ByRoad(feel,from,at,on,off,detour,way);
            if(!done && !waits() && good && !tried && straight<260.) { tried=true; done=local(toll); }
            if(!done && !waits() && detour<1.e17) done=out.roads=ByRoad(feel,from,at,on,off,1.e17,way);
        }
        if(!done && !waits() && good && straight<1600.) {
            // No road anywhere near: over the hills, or round the end of a long fence with the goal right behind it.
            Feeler wide=feel;
            const bool hop=straight<=60.;           // short strides then, that cannot step over the fence itself
            wide.rough=true; wide.step=hop?1.3:3.; wide.room=feel.bare+(hop?.4:.6);
            const Found found=Seek(wide,at,{{to}},hop?4.:12.,hop?45000:9000);
            feel.looks+=wide.looks-feel.looks;
            if(found.mark>=0) {
                std::pair<int,int> block;
                keep(found.line,way,Unseen);
                done=Mend(feel,at,way,block);
            }
        }
        if(done) gap=std::hypot(to.x-x,to.y-y);
        else if(!waits()) {
            // There is no way. The road then leads him to where he comes nearest.
            way.clear();
            int close=-1; double least=min(short_,straight)*.85;
            // Only a road he can get to from here counts, not one on an island without a bridge.
            const auto mine=[&](int n) { for(const Join& j:on) if(j.a>=0 && drive[size_t(j.a)]==drive[size_t(n)]) return true; return false; };
            for(int n=0;n<int(nodes.size());n++) if(!nodes[n].ways.empty() && mine(n)) if(const double d=std::hypot(nodes[n].x-x,nodes[n].y-y);d<least) { least=d; close=n; }
            if(close>=0 && !on.empty()) {
                Join end;
                end.a=close; end.b=nodes[close].ways.empty()?close:nodes[close].ways[0].first;
                end.x=nodes[close].x; end.y=nodes[close].y; end.z=nodes[close].z; end.leg={{end.x,end.y,end.z}};
                // And from the road as near as he can get.
                if(least<320.) {
                    if(!fixed.tried) {
                        Foothold off;
                        off.x=end.x; off.y=end.y; off.z=end.z; off.open=true;
                        std::vector<Mark> aims=marks;
                        if(aims.empty()) aims.push_back({to});
                        const Found last=Seek(feel,off,aims,feel.pace,9000);
                        if(!waits()) { fixed.tried=true; fixed.last=last.line; }
                    }
                    if(fixed.last.size()>1 && shy(fixed.last.back())<least*.8) {
                        least=shy(fixed.last.back());
                        end.leg=Plain(fixed.last);
                        std::reverse(end.leg.begin(),end.leg.end());
                    }
                }
                if(!waits() && ByRoad(feel,from,at,on,{end},1.e17,way)) { gap=least; out.roads=true; }
                else way.clear();
            }
            if(way.empty() && short_<straight*.85 && poor.size()>1) { way=poor; gap=short_; }
        }
    }
    // Not found yet: the next step goes on from here.
    if(waits()) { out.pending=true; out.possible=false; out.roads=false; out.gap=straight; out.looks=feel.looks; return out; }
    if(sketch) { sketch->arrival=fixed; sketch->Done(); }
    out.gap=gap<.05?0.:gap;
    out.possible=(done || how==Kind::Car) && gap<=max(reach,foot?4.:how==Kind::Car?75.:130.);
    out.looks=feel.looks;
    if(way.size()<2) { out.roads=false; return out; }
    // He turns onto the road at an angle, and off it again.
    for(int end=0;end<2;end++) {
        for(size_t k=1;out.roads && k+1<way.size() && k<40;k++) {
            if(way[k].node<0) continue;
            const Knot a=way[k-1];
            const double d=std::hypot(way[k].x-a.x,way[k].y-a.y);
            if(d<2.5) break;
            for(double ask:{min(d*2.,36.),min(d,18.)}) {
                size_t q=k; double run=ask;
                for(;q+1<way.size() && way[q+1].node>=0;q++) { const double e=std::hypot(way[q+1].x-way[q].x,way[q+1].y-way[q].y); if(e>=run) break; run-=e; }
                if(q+1>=way.size() || way[q+1].node<0) continue;
                const Knot &u=way[q],&v=way[q+1];
                const double t=clamp(run/max(1.e-6,std::hypot(v.x-u.x,v.y-u.y)),0.,1.);
                Foothold f,on;
                f.x=a.x; f.y=a.y; f.z=a.z; f.open=true;
                on.x=u.x+(v.x-u.x)*t; on.y=u.y+(v.y-u.y)*t; on.z=u.z+(v.z-u.z)*t;
                double cut=0.;
                if(!feel.Line(f,on,cut) || cut>(d+ask)*1.1) continue;
                const Knot turn{on.x,on.y,on.z,u.node};
                way.erase(way.begin()+k,way.begin()+q+1);
                way.insert(way.begin()+k,turn);
                break;
            }
            break;
        }
        std::reverse(way.begin(),way.end());
    }
    if(out.roads || how==Kind::Boat) Straighten(feel,at,way);
    // A point every few metres, closer together where he walks between things, each on its own floor.
    out.line.push_back({way[0].x,way[0].y,way[0].z});
    Foothold under=at;
    for(size_t k=1;k<way.size();k++) {
        const Knot &a=way[k-1],&b=way[k];
        const double d=std::hypot(b.x-a.x,b.y-a.y);
        const bool open=how==Kind::Boat || (a.node>=0 && b.node>=0);
        if(d<.05) { if(abs(b.z-a.z)>.5) out.line.push_back({b.x,b.y,b.z}); under.z=b.z; under.x=b.x; under.y=b.y; continue; }
        const int n=max(1,int(std::ceil(d/(open?8.:foot?2.:4.))));
        for(int i=1;i<=n;i++) {
            Waypoint p{a.x+(b.x-a.x)*i/n,a.y+(b.y-a.y)*i/n,a.z+(b.z-a.z)*i/n};
            if(open && how!=Kind::Boat) { p.z=game?game->Floor(p.x,p.y,p.z+1.):Under(p.x,p.y,p.z+1.); under.x=p.x; under.y=p.y; under.z=p.z; under.swim=false; }
            else if(how!=Kind::Boat) {
                Foothold next; double paid=0.;
                if(feel.Line(under,p.x,p.y,next,paid)) { under=next; p.z=next.swim?next.z+1.:next.z; }
                else { under.x=p.x; under.y=p.y; under.z=p.z; }
            }
            out.line.push_back(p);
        }
    }
    if(out.line.size()<2) out.line.push_back({way.back().x,way.back().y,way.back().z});      // he is there
    out.line.insert(out.line.begin(),swum.begin(),swum.end());
    out.looks=feel.looks;
    measure();
    return out;
}

const std::vector<Spot>& Atlas::Spots()
{
    static const std::vector<Spot> spots=[] {
        std::vector<Spot> s;
        const auto trip=[&](const char* name,int index,Sort sort) { const Pose p=Trip(index).start; s.push_back({name,p.x,p.y,sort,index}); };
        s.push_back({"Mijn huis",HomeX-42.,HomeY,Sort::Home,-1}); s.push_back({"Cruiseschip",LinerX+39.,LinerY+16.,Sort::Boat,-1});
        trip("Grote sprong",0,Sort::Car); trip("Vliegveld",1,Sort::Plane); trip("Haven",2,Sort::Boat); trip("Brugsprint",3,Sort::Car);
        trip("Hoogbouw",4,Sort::Town); trip("Bergpas",5,Sort::Nature); trip("Bergmeer",6,Sort::Boat); trip("Zuidmeer",7,Sort::Boat);
        trip("Westerstad",8,Sort::Town); trip("Stadion",9,Sort::Fun); trip("Kermis",11,Sort::Fun); trip("Boerderij",12,Sort::Nature);
        trip("Strand",13,Sort::Beach); trip("Kartbaan",14,Sort::Race); trip("Vulkaan",15,Sort::Heli); trip("Schateiland",16,Sort::Star);
        trip("Kasteel",17,Sort::Fun); trip("Booreiland",18,Sort::Heli); trip("Megasprong",19,Sort::Car); trip("Dorp",20,Sort::Town);
        trip("Waterval",21,Sort::Nature); trip("Raketbasis",22,Sort::Rocket); trip("Containerhaven",23,Sort::Boat); trip("Oude stad",24,Sort::Town);
        trip("Goudstad",25,Sort::Town); trip("Winterdorp",26,Sort::Nature); trip("Boemterrein",27,Sort::Car);
        s.push_back({"Racebaan",at::racebaan.X(-2792.),TrackGateY,Sort::Race,-1});
        s.push_back({"Vuurtoren",-230.,384.,Sort::Person,-1});
        s.push_back({"Brandweer",StationX,StationY,Sort::Rescue,-1});
        s.push_back({"Ziekenhuis",HospitalX,HospitalY,Sort::Rescue,-1});
        s.push_back({"Dino-eiland",dino::Gate.X(),dino::Gate.Y()-26.,Sort::Nature,-1});          // on the beach, the big gate in front of him
        { Spot p{"Grot",FallX-11.4,FallY-7.,Sort::Nature,-1}; p.floor=Ground; s.push_back(p); }          // behind the waterfall, where the crystals are
        // The places to find on the new land. The map's own "Grot" (behind the waterfall) comes before these: the places he found are stored by number.
        s.push_back({"Drakenhol",3050.,2250.,Sort::Nature,-1});                                 // the hidden beach before the cave with the lake
        s.push_back({"Warme bronnen",-205.,-2601.,Sort::Nature,-1});
        s.push_back({"Scheepswrak",1146.,-2084.,Sort::Beach,-1});
        s.push_back({"Verrekijker",738.,-3648.,Sort::Nature,-1});
        s.push_back({"Touwbrug",2134.,-2197.,Sort::Nature,-1});
        s.push_back({"Zandbank",-492.,3362.,Sort::Beach,-1});
        for(const Haven& h:Havens) s.push_back({h.name,h.Along(-8.,0.),h.Across(-8.,0.),Sort::Boat,-1});       // on the beach at the small harbours
        for(size_t i=0;i<s.size();i++) s[i].mark=int(i);        // these are kept by their number in the row, up to 63
        FarSpots(s);
        { Spot p{"Speelwei",at::KX(-686.5),at::KY(62.),Sort::Fun,-1}; p.mark=178; p.lookX=at::KX(-704.); p.lookY=at::KY(75.); p.yaw=std::atan2(p.lookY-p.y,p.lookX-p.x); s.push_back(p); }      // opposite the fair, before the gate of two giant pins (IslandSpelWeide.h)
        // The places of wijk that are no hamlet of gevel: marks 174 to 177 are theirs.
        {   // The village on piles (IslandLagune.h): he arrives on the dry beach at the head of its jetty, and the whole village lies before him.
            const Waypoint head=lagune::Jetties().front().line.front();
            const double out=std::atan2(head.y-lagune::PlazaY,head.x-lagune::PlazaX); Spot p{"Paaldorp",head.x,head.y,Sort::Person,-1}; p.rank=1; p.mark=174;
            for(double r=2.;r<60.;r+=1.) { p.x=head.x+r*std::cos(out); p.y=head.y+r*std::sin(out); if(Terrain(p.x,p.y)>2.6) break; }
            p.lookX=lagune::PlazaX; p.lookY=lagune::PlazaY; p.yaw=std::atan2(p.lookY-p.y,p.lookX-p.x); s.push_back(p);
        }
        {   // The fishing hamlet (IslandRegenboog.h) stands over the water: he arrives on the beach beside it, with the round deck and the light in front of him.
            const double out=std::atan2(-46.,29.); Spot p{"Regenboogbaai",regenboog::PleinX,regenboog::PleinY,Sort::Person,-1}; p.rank=1; p.mark=175;
            for(double r=24.;r<90.;r+=1.) { p.x=regenboog::PleinX+r*std::cos(out); p.y=regenboog::PleinY+r*std::sin(out); if(Terrain(p.x,p.y)>2.4) break; }
            p.lookX=regenboog::LichtX; p.lookY=regenboog::LichtY; p.yaw=std::atan2(p.lookY-p.y,p.lookX-p.x); s.push_back(p);
        }
        if(koepel::Open) { const Waypoint q=koepel::At(99.,.03); Spot p{"Koepeldorp",q.x,q.y,Sort::Person,-1}; p.rank=1; p.mark=176; p.lookX=koepel::X; p.lookY=koepel::Y; p.yaw=0.; s.push_back(p); }      // the white village, on the square on its rim (IslandKoepel.h)
        // The long adventure (tocht), marks 182 to 184 (179 to 181 are the giraffes, IslandSpots.cpp): before the dragon's head that is the door of the volcano, at the raft, under the climbing trees.
        { const auto q=tocht::hol::Voor(tocht::hol::PoortR+34.,0.); Spot p{"Draak",q.x,q.y,Sort::Star,-1}; p.rank=1; p.mark=182; p.lookX=tocht::hol::Cx; p.lookY=tocht::hol::Cy; p.yaw=std::atan2(p.lookY-p.y,p.lookX-p.x); s.push_back(p); }
        { const auto q=tocht::Vlot::Steiger(); const auto w=tocht::Vlot::Rivier().loop.Op(tocht::Vlot::Begin).at; const double r=std::max(.1,std::hypot(q.x-w.x,q.y-w.y)); Spot p{"Wildwater",q.x+(q.x-w.x)/r*7.,q.y+(q.y-w.y)/r*7.,Sort::Fun,-1}; p.rank=1; p.mark=183; p.lookX=w.x; p.lookY=w.y; p.yaw=std::atan2(p.lookY-p.y,p.lookX-p.x); s.push_back(p); }
        {   // On the ledge of rock at the foot of one of these trees (TochtBoom), as near as he can stand to where the handholds begin. Round it the hill is far too steep.
            Spot p{"Klimbomen",0.,0.,Sort::Nature,-1}; p.rank=1; p.mark=184; double least=1.e9,side=0.;
            for(int t=0;t<tocht::Boom::Stammen;t++) for(int k=0;k<48;k++) {
                const auto& tree=tocht::Boom::Klimt(t); const auto& ledge=tocht::Boom::Rots_(t); const double top=ledge.voet.z+tocht::Boom::RichelZ,a=tree.yaw+k*Tau/48.,c=std::cos(a),n=std::sin(a);
                double high=-1.e9; for(double r:{2.8,3.6,4.4}) high=max(high,Terrain(ledge.voet.x+c*r,ledge.voet.y+n*r));
                const double x=ledge.voet.x+c*3.6,y=ledge.voet.y+n*3.6,cost=(high>top+.1?100.+high-top:0.)+max(0.,top-1.-Terrain(x,y))+(1.-std::cos(a-tree.yaw));      // not in the hill, and where the hill comes up to the ledge
                if(cost<least) { least=cost; p.x=x; p.y=y; p.lookX=ledge.voet.x; p.lookY=ledge.voet.y; p.floor=top; side=std::remainder(a-tree.yaw,Tau); }
            }
            // A little further round, away from where he climbs: straight before him one of the great roots comes down, and between two of them there is room.
            { const double a=std::atan2(p.y-p.lookY,p.x-p.lookX),b=a+(side<0.?-.44:.44),x=p.lookX+std::cos(b)*3.6,y=p.lookY+std::sin(b)*3.6; if(Terrain(x,y)<p.floor+.1) { p.x=x; p.y=y; } }
            p.yaw=std::atan2(p.lookY-p.y,p.lookX-p.x); s.push_back(p);
        }
        // The island of blocks (IslandBlok.h), mark 189: just through its gate, with the square and the mountain before him. Nothing there is ground, so the floor is given.
        { Spot p{"Blokkeneiland",blok::HoekX+43.,blok::HoekY+84.5,Sort::Fun,-1}; p.mark=189; p.floor=9.; p.lookX=p.x+60.; p.lookY=p.y; p.yaw=0.; s.push_back(p); }
        return s;
    }();
    return spots;
}

// ---- Keeping him on it

Waypoint Guide::At(double run) const
{
    const auto& line=route.line;
    if(line.empty()) return goal;
    if(run<=0.) return line.front();
    if(run>=far.back()) return line.back();
    const size_t k=size_t(std::upper_bound(far.begin(),far.end(),run)-far.begin());
    const Waypoint &a=line[k-1],&b=line[k];
    const double t=(run-far[k-1])/max(1.e-6,far[k]-far[k-1]);
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
}

double Guide::Closest(const Pose& p,double from,double to,double& run) const
{
    const auto& line=route.line;
    from=max(0.,from); to=min(far.back(),to);
    size_t k=size_t(std::upper_bound(far.begin(),far.end(),from)-far.begin());
    k=k>0?k-1:0;
    const bool floors=(route.kind==Kind::Walk || route.kind==Kind::Car) && !wet;      // he may dive
    double least=1.e18,best=1.e18;
    for(;k+1<line.size() && far[k]<=to;k++) {
        const Waypoint &a=line[k],&b=line[k+1];
        const double dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z,size=max(1.e-9,far[k+1]-far[k]);
        const bool lift=dx*dx+dy*dy<.01;
        double t=lift?(p.z-a.z)/(abs(dz)>.1?dz:1.):((p.x-a.x)*dx+(p.y-a.y)*dy)/(dx*dx+dy*dy);
        t=clamp(t,max(0.,(from-far[k])/size),min(1.,(to-far[k])/size));
        const double d=std::hypot(a.x+dx*t-p.x,a.y+dy*t-p.y),s=far[k]+size*t;
        const double up=floors?max(0.,abs(a.z+dz*t-p.z)-1.8)*4.:0.;
        // Of two that are as near, the one that he has not left far behind or ahead.
        const double score=d+up+.03*abs(s-along);
        if(score<least) { least=score; best=d+up; run=s; }
    }
    return best;
}

// One step of looking for the way. The old line stays until there is a new one.
bool Guide::Plan(const Atlas& atlas,const Game& g)
{
    Route found=atlas.Find(planned,sought.x,sought.y,sought.z,wanted,&g,reach,sketch.get());
    if(found.pending) return false;
    // No road leads there. A car that can fly goes over everything.
    if(!found.possible && wanted!=Kind::Heli && g.active!=Foot && g.Shifter() && g.mayFly) found=atlas.Find(planned,sought.x,sought.y,sought.z,Kind::Heli,&g,reach);
    route=std::move(found);
    if(g.Swimming()) for(Waypoint& w:route.line) if(w.z<1. && Surface(w.x,w.y)<0.) w.z=0.;
    far.assign(route.line.size(),0.);
    for(size_t i=1;i<route.line.size();i++) {
        const Waypoint &a=route.line[i-1],&b=route.line[i];
        const double flat=std::hypot(b.x-a.x,b.y-a.y);
        far[i]=far[i-1]+(flat<.1?abs(b.z-a.z):flat);
    }
    along=off=stray=peek=0.; sight=1.e9; index=0; hidden=false;
    return true;
}

// How far along the way he is. Only what lies just ahead of him counts, so a bend of the road that
// comes back past him, or the street below a bridge, does not carry him along too far.
void Guide::Keep(const Game& g,double moved,double dt)
{
    const Pose& p=g.Player();
    // A car that cannot get there by road is shown the way through the air.
    const Kind how=route.kind;
    const bool high=how==Kind::Plane || how==Kind::Heli, foot=how==Kind::Walk;
    double run=along;
    off=Closest(p,along-12.-moved*2.,along+(high?60.:14.)+moved*2.5,run);
    along=run;
    peek-=dt;
    if(peek<=0.) {
        peek=.12;
        const Waypoint me{p.x,p.y,p.z};
        // He took a shorter way and met the line again further on. Then that is where he is.
        if(off>(foot?2.5:8.)) {
            double later=along;
            const double d=Closest(p,along+(high?60.:14.),along+600.,later);
            if(d<off*.6 && Atlas::Open(g,me,At(later),how)) { along=later; off=d; }
        }
        // The point to steer for lies as far ahead as he can go straight to.
        const double look=high?16.+abs(p.speed)*.72:foot?route.roads?12.:7.:how==Kind::Boat?24.+abs(p.speed)*.9:16.+abs(p.speed)*.72;
        sight=look;
        hidden=false;
        if(!high) for(;;) {
            if(Atlas::Open(g,me,At(along+sight),how,foot?.06:how==Kind::Car?.3:.8)) break;
            sight*=.5;
            if(sight>(foot?.4:4.)) continue;
            // Hard against a corner: first straight back to the line. Behind a wall he needs another way.
            sight=off>(foot?.1:1.)?0.:foot?1.:6.;
            hidden=!Atlas::Open(g,me,At(along+sight),how);
            break;
        }
    }
    index=size_t(std::lower_bound(far.begin(),far.end(),along)-far.begin());
    if(index>=far.size()) index=far.size()-1;
    if(index>0 && along-far[index-1]<far[index]-along) index--;
    const double allowed=high?160.:how==Kind::Boat?70.:route.roads?32.:foot?14.:26.;
    // Too far away, or something stands on the way that was not there before.
    stray=off>allowed || hidden?stray+dt:0.;
}

void Guide::Lead(const std::vector<Waypoint>& line,const Game& g)
{
    Off();
    if(line.size()<2) return;
    on=led=true; sketch.reset(); looking=false; known=false; plans=0;
    route.line=line; route.kind=Kind::Car; route.roads=route.possible=true;
    far.assign(1,0.);
    for(size_t i=1;i<line.size();i++) far.push_back(far.back()+std::hypot(line[i].x-line[i-1].x,line[i].y-line[i-1].y));
    route.length=far.back(); goal=spot=line.back(); route.goalX=goal.x; route.goalY=goal.y; route.goalZ=goal.z;
    along=off=stray=0.; sight=1.e9; was=g.Player(); index=0; kind=g.KindOf(g.active);
}

void Guide::Step(const Atlas& atlas,const Game& g,double dt)
{
    if(!on) return;
    const Pose& p=g.Player();
    if(led) {
        const double went=std::hypot(p.x-was.x,p.y-was.y);
        was=p; there=false;
        Keep(g,went,dt);
        left=far.back()-along; ahead=At(min(far.back(),along+18.)); turn=turnIn=0.;
        return;
    }
    const Kind now=g.KindOf(g.active);
    const bool swims=g.Swimming(), glides=g.active==Foot && (g.skydive || g.chute);
    const double direct=std::hypot(goal.x-p.x,goal.y-p.y),moved=std::hypot(p.x-was.x,p.y-was.y);
    was=p;
    again-=dt; age+=dt; held+=dt;
    const double shift=plans==0?1.e9:std::hypot(sought.x-goal.x,sought.y-goal.y)+(abs(sought.z-goal.z)>2.?abs(sought.z-goal.z):0.);
    if(shift>2. || plans==0) {
        const double floor=g.Floor(goal.x,goal.y,goal.z);
        spot={goal.x,goal.y,floor<0.?0.:floor};
    }
    // On another floor he is not there yet, unless there is no way to it.
    const bool level=now!=Kind::Walk || swims || glides || !route.possible || abs(p.z-spot.z)<4.5;
    there=direct<reach && level;
    if(there && route.Valid() && shift<=2.) { left=direct; ahead=goal; turn=turnIn=0.; return; }
    // A train, a slide, a lift or a jump carries him: he looks again when he is on his feet or wheels.
    const bool carried=g.Hauled() || g.riding>=0 || g.hoist>0. || (g.airborne && (now==Kind::Car || now==Kind::Boat || (now==Kind::Walk && !glides)));
    // Into the water where the way goes in is nothing new.
    const bool other=now!=kind || glides!=gliding || (swims!=wet && (off>2.5 || !route.Valid()));
    if(!other) wet=swims;
    // A goal that moves, like a dolphin or a car, is followed without looking for the way all the time.
    // And a search that has begun is not thrown away for it.
    const bool fresh=plans==0 || (shift>40. && (!looking || age>.5)) || (shift>max(2.,left*.04) && age>.6 && !looking);
    const bool lost=(stray>1.4 || !route.Valid()) && again<=0.;
    const bool flown=moved>60.;
    if((!carried || plans==0) && (other || fresh || flown || (lost && !looking))) {
        const double walked=std::hypot(p.x-planned.x,p.y-planned.y);
        const bool same=lost && !other && !fresh && walked<15.;
        // Another errand or another ride: the old line leads nowhere.
        if(other || flown || shift>40.) { route=Route(); far.clear(); index=0; }
        // Looking again from the same place finds nothing new: then not so soon.
        patience=same?min(12.,patience*1.7):2.2;
        again=patience;
        if(!sketch) sketch=Atlas::Blank();
        // The last bit of the way is remembered for half a minute.
        known=known && !other && held<30. && std::hypot(sought.x-goal.x,sought.y-goal.y)+abs(sought.z-goal.z)<.5;
        if(!known) held=0.;
        sought=goal; planned=p; kind=now; wet=swims; gliding=glides; wanted=glides?Kind::Heli:now;
        looking=true; age=0.; plans++;
    }
    if(looking) {
        // About two thousandths of a second at a time.
        Atlas::Allow(*sketch,1800,known);
        known=true;
        looking=!Plan(atlas,g);
        if(!looking && !route.possible) again=patience=max(patience,3.);
    }
    if(!route.Valid()) { left=direct; ahead=goal; turn=turnIn=0.; index=0; return; }
    Keep(g,moved>60.?0.:moved,dt);
    left=far.back()-along+route.gap;
    ahead=route.gap>0. && far.back()-along<4.?goal:At(min(far.back(),along+sight));
    // The next real corner.
    turn=turnIn=0.;
    const auto heading=[&](double run) { const Waypoint a=At(run),b=At(run+8.); return std::atan2(b.y-a.y,b.x-a.x); };
    for(double run=0.;run<260. && along+run+40.<=far.back();run+=8.) {
        const double corner=Wrap(heading(along+run+32.)-heading(along+run));
        if(abs(corner)>.6) { turn=corner; turnIn=run+24.; break; }
    }
}
}
