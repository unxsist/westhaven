// Football with somebody else, on the other half of the screen or on another PC. Whoever has the lowest number of all who are in the stadium plays the
// match and shows it fifteen times a second; the others move it on (Match::Unpack). Everybody runs about in his own game and tells where he is. When
// the first one drives off the next takes over from where it was. Goes over `Game.words` (IslandSamenWoord.h); alone nothing here does anything.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
enum : uint32_t { Leads1=1u, Plays1=2u, Others1=4u, Gloves1=8u, Shirt1=16u, Here1=32u, Rides1=64u, Arena1=128u };
constexpr double Often=1./15., Fresh=1.;

struct Told1 { uint32_t bits=0,presses=0,blows=0; Stadion::Show show=Stadion::Show::Match; int number=0; double x=0.,y=0.,z=0.,yaw=0.,speed=0.,half=.3,nose=.3; std::string match; };
std::string Write(const Told1& t)
{
    Bag b; b.Byte(t.bits).Byte(t.presses).Byte(uint32_t(t.show)).Byte(uint32_t(t.number)).Fix(t.x,.01,3).Fix(t.y,.01,3).Fix(t.z,.01,3).Fix(std::remainder(t.yaw,6.283185307),.0001,2).Fix(t.speed,.01,2).Byte(uint32_t(std::clamp(t.half*20.,0.,255.))).Byte(uint32_t(std::clamp(t.nose*20.,0.,255.))).Byte(t.blows);
    b.bytes+=t.match; return b.bytes;
}
bool Grasp(const std::string& from,Told1& t)
{
    Unbag u(from); t.bits=u.Byte(); t.presses=u.Byte(); const uint32_t show=u.Byte(); t.number=int(u.Byte()); t.x=u.Fix(.01,3); t.y=u.Fix(.01,3); t.z=u.Fix(.01,3); t.yaw=u.Fix(.0001,2); t.speed=std::clamp(u.Fix(.01,2),-20.,60.); t.half=std::max(.3,u.Byte()*.05); t.nose=std::max(.3,u.Byte()*.05); t.blows=u.Byte();
    if(!u.ok || show>=uint32_t(Stadion::Show::Count)) return false;
    t.show=Stadion::Show(show); t.match=from.substr(u.at); return true;
}
}

void Stadion::Together(Game& g,double dt)
{
    using namespace voetbal;
    Words& line=g.words;
    if(!line.on || line.me<0) {
        if(!linked) return;
        // Alone again: what the other one played goes on here, from where it was.
        linked=false; if(!leads) match.Lead(); leads=true; if(me) match.Swap(me,0); me=0; friends={}; heard={}; drummed={}; seenAt=-1.; spare=false; return;
    }
    linked=true;
    // His place in the row of all who are there: the same on every PC.
    const uint32_t all=uint32_t(line.who)|1u<<line.me; int row[Words::Friends]; int count=0;
    for(int i=0;i<Words::Friends;i++) row[i]=all>>i&1u?count++:-1;
    for(int i=0;i<Words::Friends && i<int(rowOf.size());i++) rowOf[size_t(i)]=i==line.me?-1:row[i];
    const int now=std::min(row[line.me],Humans-1); spare=row[line.me]>=Humans;
    if(now!=me) { match.Swap(me,now); std::swap(heard[size_t(me)],heard[size_t(now)]); std::swap(drummed[size_t(me)],drummed[size_t(now)]); me=now; }

    // The lever is there for everybody, whoever pulls last.
    for(Words::Word w; line.Take(Topic::Voetbal,w);) { Unbag u(w.bytes); const uint32_t what=u.Byte(),which=u.Byte(); if(u.End() && what==1u && which<uint32_t(Show::Count) && Can(Show(which))) { Choose(Show(which)); told=wish; quiet=2.; } }
    if(told!=wish) { told=wish; quiet=2.; line.Tell(Topic::Voetbal,Bag().Byte(1).Byte(uint32_t(wish)).bytes); }
    quiet=std::max(0.,quiet-dt);

    std::array<Friend,Humans> fresh{}; int first=here?line.me:Words::Friends; const Words::Shown* from=nullptr; Told1 lead;
    for(int i=0;i<Words::Friends;i++) {
        if(row[i]<0 || row[i]>=Humans || i==line.me) continue;
        const Words::Shown* s=line.See(Topic::Voetbal,i); Told1 t; if(!s || line.clock-s->at>Fresh || !Grasp(s->bytes,t) || !(t.bits&Here1)) continue;
        Friend& f=fresh[size_t(row[i])]; f.here=t.bits&Plays1; f.wears=t.bits&Shirt1; f.team=t.bits&Others1?1:0; f.keeper=t.bits&Gloves1; f.presses=int(t.presses); f.blows=int(t.blows); f.number=std::clamp(t.number,1,99); f.x=t.x; f.y=t.y; f.z=t.z; f.yaw=t.yaw; f.speed=t.speed; f.foot=!(t.bits&Rides1); f.half=t.half; f.nose=t.nose;
        // A little late and even: he must not hop fifteen times a second.
        const Words::Shown *a=nullptr,*b=nullptr; double k=0.; Told1 ta,tb;
        if(line.Two(Topic::Voetbal,i,a,b,k,.07) && Grasp(a->bytes,ta) && Grasp(b->bytes,tb) && std::hypot(tb.x-ta.x,tb.y-ta.y)<6.) { f.x=ta.x+(tb.x-ta.x)*k; f.y=ta.y+(tb.y-ta.y)*k; f.z=ta.z+(tb.z-ta.z)*k; f.yaw=ta.yaw+std::remainder(tb.yaw-ta.yaw,6.283185307)*k; }
        if(!friends[size_t(row[i])].known) { heard[size_t(row[i])]=f.presses; drummed[size_t(row[i])]=f.blows; }        // what he pressed before is over
        if(int& was=drummed[size_t(row[i])]; was!=f.blows) { was=f.blows; if(here) trom.Hit(); }      // he drums: the stand hears it here as well
        f.known=true;
        if(i<first) { first=i; from=s; lead=std::move(t); }
    }
    friends=fresh;
    const bool mine=!from;                                                         // nobody with a lower number is here
    if(mine!=leads) { leads=mine; seenAt=-1.; if(mine) match.Lead(); }
    if(!mine) {
        if(from->at>seenAt && !lead.match.empty()) { const uint8_t* bytes=reinterpret_cast<const uint8_t*>(lead.match.data()); const int size=int(lead.match.size()); if(!(lead.bits&Arena1)?match.Unpack(bytes,size):arena.kind!=avond::Kind::None && arena.Unpack(bytes,size)) seenAt=from->at; }
        if(lead.show!=wish && quiet<=0. && Can(lead.show)) { Choose(lead.show); told=wish; }
    }
    match.self=me;

    beat+=dt; if(!here || beat<Often) return;
    beat=std::fmod(beat,Often);
    const Pose& p=g.Player(); Told1 t;
    t.bits=Here1|(mine?Leads1:0u)|(plays?Plays1:0u)|(team?Others1:0u)|(keeper?Gloves1:0u)|(wears?Shirt1:0u); t.presses=uint32_t(presses)&255u; t.blows=uint32_t(blows)&255u; t.show=wish; t.number=number; t.x=p.x; t.y=p.y; t.z=p.z; t.yaw=p.yaw; t.speed=p.speed;
    if(g.active!=Foot) { t.bits|=Rides1; t.half=g.Ride().width*.5; t.nose=g.Ride().length*.5; }
    if(mine) { uint8_t room[900]; const bool played=Of(show)==avond::Kind::None; if(!played) t.bits|=Arena1; const int size=played?match.Pack(room,int(sizeof room)):arena.Pack(room,int(sizeof room)); t.match.assign(reinterpret_cast<const char*>(room),size_t(std::max(0,size))); }
    line.Show(Topic::Voetbal,Write(t));
}

// Two who stand beside each other when it is a goal give each other a high five, and with the cup a hug. Nobody has to press for it, and nobody is held:
// only when he stands still or is there already, once for every goal, and it lets go as soon as he walks on (samen's `Twosome`).
namespace
{
template<class G> bool Clasp(G& g,bool hug,bool stands)
{
    if constexpr(requires { g.twosome.Near(g); }) {
        using Does=typename std::remove_cvref_t<decltype(g.twosome)>::Does;
        if(g.twosome.Busy()) return false;
        const int who=g.twosome.Near(g); if(who<0) return false;
        const auto& f=g.company.all[size_t(who)]; const Pose& p=g.Player();
        if(const double far=std::hypot(f.x-p.x,f.y-p.y); far<(stands?3.2:1.7)) return g.twosome.Ask(hug?Does::Hug:Does::Five,who,g);
    } else (void)g,(void)hug,(void)stands;
    return false;
}
}
void Stadion::Embrace(Game& g,const Control& c)
{
    using namespace voetbal;
    const bool cup=match.phase==Phase::Cup; const int now=cup?-2-match.cups:match.phase==Phase::Goal?match.score[0]+match.score[1]:-1;
    if(!linked || !here || now==-1 || g.active!=Foot) return;
    if(cheered==now || match.clock<.8) return;                                       // first the jump for joy, then each other
    int lowest=me; for(int i=0;i<Humans;i++) if(friends[size_t(i)].here && i<lowest) lowest=i;
    if(lowest!=me) return;                                                         // one of the two asks
    if(Clasp(g,cup,std::abs(c.go)+std::abs(c.steer)+std::abs(c.brake)<.1)) cheered=now;
}
}
