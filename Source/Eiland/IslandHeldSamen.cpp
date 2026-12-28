// The brothers' suits over the line: see IslandHeldSamen.h. Everything that comes in is somebody else's, so every number is looked at.
#include "IslandHeldSamen.h"

namespace island::held
{
constexpr double Ver=20000.,Wacht=.08,Stil=.8;            // no place lies further out; so often while the suit has him, and so often when he only wears it
static bool Goed(const V& a) { return std::isfinite(a.x+a.y+a.z) && std::abs(a.x)<Ver && std::abs(a.y)<Ver && std::abs(a.z)<Ver; }
static Bag& Plek(Bag& b,const V& a) { return b.Fix(a.x,.01,3).Fix(a.y,.01,3).Fix(a.z,.01,3); }
static V Plek(Unbag& u) { V a; a.x=u.Fix(.01,3); a.y=u.Fix(.01,3); a.z=u.Fix(.01,3); return a; }
// What the one number means depends on what he does.
static double Stap(int doet) { return doet==int(Doet::Boog)?.008:.02; }

std::string Schrijf(const Maat& m)
{
    const bool komt=m.pak && m.aan<5.; Bag b; b.Byte(uint32_t(m.pak&3)|uint32_t(m.set&7)<<2|(m.bezig?32u:0u)|(m.werpt?64u:0u)|(komt?128u:0u));
    if(komt) b.Byte(uint32_t(std::clamp(m.aan,0.,5.)*50.+.5));
    if(m.bezig) {
        const bool lijn=m.draad || m.touw; b.Byte(uint32_t(m.doet&15)|(m.draad?16u:0u)|(m.strak?32u:0u)|(m.touw?64u:0u)|(m.knop?128u:0u)).Byte(uint32_t(m.beurt)&255u);
        b.Fix(m.getal,Stap(m.doet),1).Fix(m.bank,.012,1).Byte(uint32_t(std::clamp(m.ruimte*8.,0.,255.))); if(lijn) Plek(b,m.haak);
    }
    if(m.werpt) Plek(b,m.net);
    return b.bytes;
}
bool Lees(const std::string& s,Maat& m)
{
    Unbag u(s); const uint32_t a=u.Byte(); Maat r; r.pak=int(a&3u); r.set=int(a>>2&7u); r.bezig=a&32u; r.werpt=a&64u; if(a&128u) r.aan=u.Byte()*.02;
    if(r.bezig) {
        const uint32_t d=u.Byte(); r.doet=int(d&15u); r.draad=d&16u; r.strak=d&32u; r.touw=d&64u; r.knop=d&128u; r.beurt=int(u.Byte());
        r.getal=u.Fix(Stap(r.doet),1); r.bank=u.Fix(.012,1); r.ruimte=u.Byte()*.125; if(r.draad || r.touw) r.haak=Plek(u);
    }
    if(r.werpt) r.net=Plek(u);
    if(!u.End() || r.set>5 || r.doet>=Doeten || (r.bezig && !r.pak) || !Goed(r.haak) || !Goed(r.net)) return false;
    m=r; return true;
}
std::string SchrijfNet(const Zeil& z,int set) { Bag b; b.Byte((z.rond?1u:0u)|uint32_t(set&7)<<1).Byte(uint32_t(std::clamp(z.oud,0.,255.))); Plek(b,z.a); if(!z.rond) Plek(b,z.b); return b.bytes; }
bool LeesNet(const std::string& s,Zeil& z)
{
    Unbag u(s); const uint32_t a=u.Byte(); Zeil r; r.rond=a&1u; r.kleur=int(a>>1&7u); r.oud=u.Byte(); r.a=Plek(u); r.b=r.rond?r.a:Plek(u); r.half=r.rond?1.8:1.3;
    if(!u.End() || a>15u || r.kleur>5 || r.oud>240. || !Goed(r.a) || !Goed(r.b) || Lengte(r.b-r.a)>20.) return false;
    z=r; return true;
}

void Samen::Step(Game& g,int set,int net,double dt,bool draagt)
{
    Words& w=g.words; Kern* k=g.heldpak.operator->(); const uint8_t kwam=uint8_t(w.who&~wie); wie=w.who;
    // His nets, once to everybody, and to whoever comes in later.
    if(k) for(Zeil& z:k->zeilen) if(z.van<0) {
        if(!w.on) continue;
        if(!z.verteld) { z.verteld=true; w.Tell(Topic::Held,SchrijfNet(z,net)); }
        else for(int i=0;i<Words::Friends;i++) if(kwam>>i&1) w.Tell(Topic::Held,SchrijfNet(z,net),i);
    }
    for(Words::Word e;w.Take(Topic::Held,e);) {
        Zeil z; if(e.who<0 || e.who>=Words::Friends || e.who==w.me || !LeesNet(e.bytes,z)) continue;
        z.van=e.who; z.verteld=true; Kern& mijn=g.heldpak.Kern1(); auto& r=mijn.zeilen;
        if(std::any_of(r.begin(),r.end(),[&](const Zeil& q) { return q.van==z.van && Lengte(q.a-z.a)<.05 && Lengte(q.b-z.b)<.05; })) continue;      // heard already
        if(std::count_if(r.begin(),r.end(),[&](const Zeil& q) { return q.van==z.van; })>=6) r.erase(std::find_if(r.begin(),r.end(),[&](const Zeil& q) { return q.van==z.van; }));
        const bool vers=z.oud<2.; if(vers) z.oud=0.; r.push_back(z); if(vers) mijn.Tell(Zeg::Zeil,z.rond?z.a:(z.a+z.b)*.5,1.,z.rond?1:0);
    }
    // What the others wear, a moment ago, as they are drawn themselves. Whoever is silent keeps what he had: the line may be bad for a while.
    for(int i=0;i<Words::Friends;i++) {
        Vriend& v=al[i]; if(!w.on || i==w.me || !w.There(i)) { v=Vriend{}; continue; }
        v.m.aan+=dt; const Words::Shown *a=nullptr,*b=nullptr; double deel=0.; if(!w.Two(Topic::Held,i,a,b,deel)) { v.m.bezig=v.m.draad=v.m.touw=v.m.werpt=false; continue; }
        Maat m,n; if(!Lees(a->bytes,m)) continue;
        if(b!=a && b->at-a->at<.3 && Lees(b->bytes,n) && n.pak==m.pak) {
            m.aan+=(n.aan-m.aan)*(n.aan>=m.aan?deel:0.); m.ruimte+=(n.ruimte-m.ruimte)*deel; if(m.bezig && n.bezig) m.bank+=(n.bank-m.bank)*deel;
            if(m.bezig && n.bezig && n.doet==m.doet && n.beurt==m.beurt && (m.doet!=int(Doet::Zweeft) || n.getal>=m.getal)) m.getal+=(n.getal-m.getal)*deel;
            if(m.werpt && n.werpt) m.net=m.net+(n.net-m.net)*deel;
        } else if(m.pak && m.aan<5.) m.aan=std::max(m.aan,v.m.pak==m.pak && v.m.aan<9.?v.m.aan:0.);
        v.m=m; v.klok=w.clock;
    }
    // And what they hear of him: at once when something changes, twelve times a second while the suit has him, and now and then that he wears one.
    Maat m; if(k && draagt && g.heldpak.pak!=Pak::Geen) {
        m.pak=int(g.heldpak.pak); m.set=set; m.aan=k->aan; m.bezig=g.heldpak.Busy();
        if(m.bezig) {
            const Houding h=k->Staat(g); m.doet=h.doet; m.beurt=h.beurt&255; m.draad=h.draad; m.strak=h.strak || h.trekt>0.; m.touw=h.touw; m.knop=h.knop; m.bank=h.bank; m.ruimte=h.ruimte; m.haak=k->at+h.haak;
            m.getal=h.doet==int(Doet::Zwaai)?h.hoek:h.doet==int(Doet::Boog)?h.boog:h.doet==int(Doet::Zweeft)?std::min(2.5,h.klapt):0.;
        }
    }
    if(k && k->net.vliegt) { m.werpt=true; m.net=k->net.at; }
    if(!w.on) { ik=m; rust=0.; na=0.; vers=0.; return; }
    // Whatever is new goes a few times shortly after each other: one that gets lost on the way must not leave him flying over there while he stands here.
    const bool anders=!m.Zelfde(ik); if(anders) vers=.45; vers=std::max(0.,vers-dt); const bool druk=m.bezig || m.werpt || vers>0. || (m.pak && m.aan<5.); if(anders && !m.pak) na=5.; na=std::max(0.,na-dt); ik=m; rust-=dt;
    if(!m.pak && !m.werpt && na<=0. && !anders) return;
    if(!anders && rust>0.) return;
    rust=druk?Wacht:Stil; w.Show(Topic::Held,Schrijf(m));
}
}
