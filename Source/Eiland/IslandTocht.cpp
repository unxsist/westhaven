// The long adventure: what all its parts share. The parts themselves: IslandTochtBerg.cpp (the volcano).
#include "IslandTochtKern.h"
#include "IslandView.h"

namespace island
{
using namespace tocht;

Tocht::Tocht() : kern(std::make_unique<Kern>()) {}
Tocht::~Tocht()=default;
Tocht::Tocht(const Tocht& t) : draagt(t.draagt),kern(std::make_unique<Kern>(*t.kern)) {}
Tocht& Tocht::operator=(const Tocht& t) { if(this!=&t) { draagt=t.draagt; kern=std::make_unique<Kern>(*t.kern); } return *this; }
// Whoever was moved from still has a heart: Restart() of the game goes on with it.
Tocht::Tocht(Tocht&& t) noexcept : draagt(t.draagt),kern(std::move(t.kern)) { t.draagt=false; t.kern=std::make_unique<Kern>(); }
Tocht& Tocht::operator=(Tocht&& t) noexcept { if(this!=&t) { std::swap(draagt,t.draagt); std::swap(kern,t.kern); } return *this; }

void Tocht::Off() { kern->Zet(Rit::Geen); draagt=false; }

bool Tocht::Use(Game& g)
{
    Kern& k=*kern; Pose& p=g.fleet[size_t(Foot)];
    switch(k.Wat(g)) {
    case Aanbod::Niets: return k.on!=Rit::Geen;
    case Aanbod::Uitstappen: if(k.since>(k.on==Rit::Touw?1.2:.5)) Drop(g); return true;      // who took the rope in his run and presses as well does not let go of it
    case Aanbod::Instappen: {
        Berg& b=k.berg; double d=1.e9;
        for(int i=0;i<Berg::Plaatsen;i++) { const V q=b.InKar(i/2,0.,i%2?.42:-.42,.6).at; double e=std::hypot(p.x-q.x,p.y-q.y); for(const V& o:k.anderen) if(std::hypot(o.x-q.x,o.y-q.y)<.5) e+=50.; if(e<d) { d=e; b.plaats=i; } }
        k.Stap(g,Rit::Trein); b.reik=0.; b.geraakt=0; b.gehad=0; draagt=true; k.Tell(Zeg::Stap,{p.x,p.y,p.z}); return true; }
    case Aanbod::Aaien: k.berg.Aai(k,true); return true;
    case Aanbod::Steen: k.berg.Nies(k,true); return true;
    case Aanbod::Vlot: {
        // The raft of a friend who still lies at the jetty, or one of his own.
        Vlot& v=k.vlot; v.Los(9.); if(const double s=g.Swimming()?Vlot::Drijft({p.x,p.y,p.z}):-1.;s>Vlot::Begin+6.) { v.s=s; v.z=Vlot::Rivier().loop.Op(s).at.z+.22; v.vertrek=1.2; } v.kolkNr=-1; v.baas=g.words.on?g.words.me:0; v.plaats=0;
        for(int i=0;i<Words::Friends;i++) if(const auto& a=k.ander[size_t(i)];a.hier && a.on==Rit::Vlot && a.baas==i && a.s<Vlot::Begin+3.) { bool vrij[Vlot::Zitplaatsen]={true,true,true,true}; for(const auto& b:k.ander) if(b.hier && b.on==Rit::Vlot && b.baas==i) vrij[b.plaats&3]=false; for(int q=0;q<Vlot::Zitplaatsen;q++) if(vrij[q]) { v.baas=i; v.plaats=q; break; } break; }
        k.Stap(g,Rit::Vlot); k.Tell(Zeg::Stap,{p.x,p.y,p.z}); return true; }
    case Aanbod::Bal: { Bal& b=k.bal; const V q=Bal::Start(); const double w=std::atan2(p.y-q.y,p.x-q.x); const auto weg=b.weg; b=Bal(); b.weg=weg; b.x=q.x; b.y=q.y; b.z=q.z+b.r; if(g.words.on && g.words.me%2) { b.x+=std::cos(w)*2.; b.y+=std::sin(w)*2.; b.z=Terrain(b.x,b.y)+b.r; } k.Stap(g,Rit::Bal); k.Tell(Zeg::Bons,q,.8); k.Tell(Zeg::Lach,q); return true; }
    case Aanbod::Pak: k.lucht.Op(k,g,Doek::Pak,0,{p.x,p.y,p.z+1.4},std::atan2(Lucht::Route(0).Op(60.).at.y-p.y,Lucht::Route(0).Op(60.).at.x-p.x),17.,11.); return true;
    case Aanbod::Scherm: k.lucht.Op(k,g,Doek::Scherm,0,{p.x,p.y,p.z+1.4},std::atan2(Lucht::Route(0).Op(60.).at.y-p.y,Lucht::Route(0).Op(60.).at.x-p.x),11.,8.); return true;
    case Aanbod::Kanon: { Kanon& q=k.kanon; for(int i=0;i<Kanon::Stuks;i++) if(std::hypot(p.x-Kanon::Van(i).at.x,p.y-Kanon::Van(i).at.y)<4. && std::abs(p.z-Kanon::Van(i).at.z)<3.) { q.welk=i; q.tijd=0.; q.los=false; q.plaats=g.words.on?g.words.me:0; k.Stap(g,Rit::Kogel); k.Tell(Zeg::Stap,{p.x,p.y,p.z}); break; } return true; }
    case Aanbod::Touw: for(int i=0;i<Boom::Touwen;i++) if(const V& a=Boom::Lijn(i).van;std::hypot(p.x-a.x,p.y-a.y)<2.6 && std::abs(p.z+3.3-a.z)<1.5) { k.boom.Pakt(k,g,i,0.,2.2); break; } return true;
    case Aanbod::Schommel: { int best=0; double d=1.e9; for(int i=0;i<Boom::Zwaaien;i++) { const auto& q=Boom::Zwaai(i); double e=std::hypot(p.x-q.haak.x,p.y-q.haak.y); for(const V& o:k.anderen) if(std::hypot(o.x-q.haak.x,o.y-q.haak.y)<1. ) e+=9.; if(e<d) { d=e; best=i; } } k.boom.zwaai=best; k.boom.hoek=-.35; k.boom.vhoek=.3; k.boom.zwier=0.; k.Stap(g,Rit::Schommel); return true; }
    case Aanbod::Springen: { // off the swing at its highest: a long arc out over the bay
        const Zit q=k.boom.Zitten(k); const auto& s=Boom::Zwaai(k.boom.zwaai); const double vh=k.boom.vhoek*s.lang; k.boom.vrij[size_t(k.boom.zwaai)]=k.boom.hoek; k.boom.vvrij[size_t(k.boom.zwaai)]=k.boom.vhoek; k.boom.zwaai=-1; draagt=false; k.Tell(Zeg::Juich,q.at); k.juich=2.; k.Los(g,Plus(q.at,{std::cos(s.yaw)*.6,std::sin(s.yaw)*.6,0.}),s.yaw,std::max(4.5,std::abs(vh)*std::cos(k.boom.hoek)+2.),std::max(3.,vh*std::sin(k.boom.hoek)+4.)); return true; }
    case Aanbod::Klimmen: for(int i=0;i<Boom::Stammen;i++) if(const auto& q=Boom::Klimt(i);std::hypot(p.x-q.voet.x,p.y-q.voet.y)<3.2 && std::abs(p.z-q.voet.z)<3.) { k.boom.stam=i; k.boom.rots=false; k.boom.hoog=.35; k.boom.om=std::atan2(p.y-q.voet.y,p.x-q.voet.x); k.Stap(g,Rit::Klim); k.Tell(Zeg::Greep,{p.x,p.y,p.z+1.}); break; } return true;
    case Aanbod::Kwal: k.diep.s=0.; k.diep.v=.5; k.Stap(g,Rit::Kwal); k.Tell(Zeg::Bel,Diep::Kwal()); k.juich=1.5; return true;
    case Aanbod::Kist: k.diep.kist=1.; ++k.diep.schat; k.Tell(Zeg::Schat,Diep::Troon()); k.juich=2.5; if(k.praat) k.woorden.push_back({Kern::WKist,0}); return true;
    }
    return false;
}

void Tocht::Drop(Game& g)
{
    Kern& k=*kern; if(k.on==Rit::Geen) return;
    const Zit q=k.Zitten(); const Rit van=k.on; const double koers=std::atan2(q.ahead.y,q.ahead.x); draagt=false;
    if(van==Rit::Trein) {
        // Beside the cart, on the side where he can stand; in the hall high above the ground with a parachute.
        const V r=Een(Kruis(q.up,q.ahead)); V best=q.at; double least=1.e9;
        for(double kant:{1.,-1.}) for(double uit:{2.1,3.}) { const V a=Plus(q.at,r,kant*uit); const double z=g.Floor(a.x,a.y,q.at.z+.6),erg=std::abs(z-(q.at.z-.75))+(g.Obstructed(a.x,a.y,z+.3,.4)?20.:0.)+uit*.1+(hol::InLava(a.x,a.y) && z<hol::Vloer0?6.:0.); if(erg<least) { least=erg; best={a.x,a.y,z}; } }
        if(q.at.z-best.z>5.) { k.Los(g,{best.x,best.y,q.at.z+.3},koers,3.,2.); g.chute=true; g.skydive=false; return; }
        k.Los(g,best,k.berg.trein.halte==1 && !k.berg.trein.rijdt?std::atan2(Berg::Neus().y-best.y,Berg::Neus().x-best.x):koers,0.,0.); g.airborne=false; return;
    }
    if(van==Rit::Daal && q.at.z>hol::Vloer0+hol::Hoog0-4.) { draagt=true; return; }      // in the chimney itself there is nowhere to go but down
    // Out of what follows the volcano: where there is ground he stands on it, over water he floats, in the air he hangs under his parachute.
    if(van==Rit::Bel || (van==Rit::Kwal && q.at.z<-3.) || van==Rit::Kogel) { draagt=true; return; }      // a moment, and it sets him down itself
    if(van==Rit::Klim || van==Rit::Vlot || van==Rit::Bal) {
        k.boom.stam=-1; k.boom.rots=false; const double vloer=g.Floor(q.at.x,q.at.y,q.at.z+.8); const bool hoog=q.at.z-std::max(vloer,-1.)>5.; k.Los(g,{q.at.x-q.ahead.x*(van==Rit::Klim?.5:0.),q.at.y-q.ahead.y*(van==Rit::Klim?.5:0.),q.at.z+(van==Rit::Klim?0.:.5)},koers,van==Rit::Klim?0.:2.,van==Rit::Klim?0.:3.); if(hoog) g.chute=true; return; }
    if(van==Rit::Vlieg || van==Rit::Vogel || van==Rit::Touw || van==Rit::Kwal) { k.lucht.vliegen=false; k.boom.touw=-1; k.Los(g,q.at,koers,van==Rit::Vlieg?9.:5.,1.); const double hoogte=q.at.z-std::max(0.,g.Floor(q.at.x,q.at.y,q.at.z)); g.chute=hoogte>4.; g.skydive=false; return; }
    // Off the stone in the air: he hangs under his parachute at once.
    k.Los(g,q.at,koers,6.,2.); g.chute=true; g.skydive=false;
}

double Tocht::Floor(double x,double y,double z,double f) const
{
    f=Boom::Vloer(x,y,z,f); if(z<hol::SchatVloer+14.) f=Diep::Vloer(x,y,z,f);
    if(std::abs(x+1420.)<60. && std::abs(y+3400.)<60.) {
        if(const V j=Vlot::Steiger();std::hypot(x-j.x,y-j.y)<2.6 && j.z>f && j.z<=z+.8) f=j.z;
        // One raft always lies at the jetty: who runs and jumps lands on its logs, not in the river under it.
        const Punt q=Vlot::Rivier().loop.Op(Vlot::Begin); const double rx=x-q.at.x,ry=y-q.at.y,dek=q.at.z+.40; if(std::abs(rx*q.ahead.x+ry*q.ahead.y)<2.4 && std::abs(ry*q.ahead.x-rx*q.ahead.y)<1.6 && dek>f && dek<=z+.8) f=dek;
    }
    const double dx=x-hol::Cx,dy=y-hol::Cy; if(dx*dx+dy*dy>7200.) return f;
    if(const double r=std::hypot(dx,dy);z>hol::KraterZ-3. && r<62.) {      // in the crater: the lake, the cone, and the stone when it lies on top of the chimney
        if(const double k=hol::KraterVloer(r);k>f && k<=z+(r<hol::KegelR?.7:3.)) f=k;
        if(const double t=hol::SchijfZ+.55+kern->berg.steenZ;r<hol::PijpR && kern->berg.steenZ>1. && t>f && t<=z+.6) f=t;
        return f;
    }
    if(z<hol::Vloer0+hol::Hoog0) {
        const double r=std::hypot(dx,dy); const Berg& b=kern->berg;
        if(r<hol::SchijfR) { const double t=hol::SchijfZ+.55+b.steenZ; if(t>f && t<=z+.6) f=t; }
        double s,u,w; if(hol::OpDraak(x,y,0.,s,u,w) && s>f && s<=z+.6) f=s;       // up her tail and over her back
    }
    return f;
}

bool Tocht::Solid(double x,double y,double z,double radius,double tall) const
{
    if(Boom::Vast(x,y,z,radius) || Diep::Vast(x,y,z,radius,tall)) return true;
    for(int i=0;i<Kanon::Stuks;i++) if(const auto& q=Kanon::Van(i);std::hypot(x-q.at.x,y-q.at.y)<1.5+radius && z<q.at.z+2.2 && z+tall>q.at.z) return true;
    const double dx=x-hol::Cx,dy=y-hol::Cy,rr=dx*dx+dy*dy; if(rr>330000.) return false;
    const Berg& b=kern->berg;
    if(rr<81.*81. && z<hol::Vloer0+hol::Hoog0) {
        double s,u,w; if(hol::OpDraak(x,y,radius,s,u,w)) { double half,hoog; hol::Omvang(std::clamp(u,0.,hol::DraakLang),half,hoog); const double q=std::max(0.,std::abs(w)-radius)/half; if(q<1. && hol::Vloer0+hoog*std::sqrt(1.-q*q)>z+.58 && z+tall>hol::Vloer0) return true; }
        for(int i=0;i<Berg::Klokken;i++) { const V q=Berg::Klok(i); if(std::hypot(x-q.x,y-q.y)<radius+.75 && z<q.z+3.) return true; }
    }
    if(kern->on!=Rit::Trein && std::abs(b.trein.v)<.3) for(int i=0;i<Berg::Karren;i++) { const Punt q=b.InKar(i,0.,0.,0.); const double ex=x-q.at.x,ey=y-q.at.y,a=ex*q.ahead.x+ey*q.ahead.y,o=ex*q.ahead.y-ey*q.ahead.x; if(std::abs(a)<1.05+radius && std::abs(o)<.72+radius && z<q.at.z+.95 && z+tall>q.at.z) return true; }
    return false;
}

void Tocht::Step(Game& g,const Control& c,double dt)
{
    Kern& k=*kern; k.klok=g.words.on?g.words.clock:k.klok+dt; k.since+=dt; k.juich=std::max(0.,k.juich-dt);
    k.drukt=c.jump && !k.hield; k.hield=c.jump;
    const Pose& p=g.Player(); k.hij={{p.x,p.y,p.z},p.yaw,g.active==Foot && k.on==Rit::Geen && !g.Hauled(),g.airborne};
    if((k.ziet-=dt)<=0.) { k.ziet=.1; k.anderen.clear(); for(const auto& f:g.company.all) if(f.here) k.anderen.push_back({f.x,f.y,f.z}); }
    if(g.words.on) k.Hoor(g);
    for(auto& a:k.ander) { a.oud+=dt; if(a.oud>1.5) a.hier=false; }
    // Who sits with him in the raft, and what they steer.
    k.stuurAnder=0.; k.vol=true; if(k.on==Rit::Vlot) { for(const V& a:k.anderen) if(std::hypot(a.x-Vlot::Steiger().x,a.y-Vlot::Steiger().y)<14.) k.vol=false; for(size_t i=0;i<k.ander.size();i++) if(const auto& a=k.ander[i];a.hier && a.on==Rit::Vlot && a.baas==k.vlot.baas && int(i)!=g.words.me) k.stuurAnder=std::clamp(k.stuurAnder+a.stuur,-1.,1.); }
    k.berg.Step(k,g,c,dt); k.vlot.Step(k,g,c,dt); k.bal.Step(k,g,c,dt); k.lucht.Step(k,g,c,dt); k.kanon.Step(k,g,c,dt); k.boom.Step(k,g,c,dt); k.diep.Step(k,g,c,dt); k.stuurt=std::clamp(c.steer,-1.,1.);
    if(k.Uit) { k.Uit=false; Drop(g); }
    // Two who got on in the same moment sit in each other: whoever comes later in the row moves up.
    if(k.on==Rit::Trein && k.since>.25 && k.since<2. && !g.words.Leads()) { const Zit q=k.Zitten(); for(const V& o:k.anderen) if(std::hypot(o.x-q.at.x,o.y-q.at.y)<.4 && std::abs(o.z+.46-q.at.z)<.9) { k.berg.plaats=(k.berg.plaats+1)%Berg::Plaatsen; break; } }
    if(k.on!=Rit::Geen) { const Zit q=k.Zitten(); Pose& me=g.fleet[size_t(Foot)]; me.x=q.at.x; me.y=q.at.y; me.z=q.at.z-(k.on==Rit::Trein || k.on==Rit::Vlot || k.on==Rit::Bal || k.on==Rit::Vogel || k.on==Rit::Touw || k.on==Rit::Schommel?.46:0.); me.yaw=std::atan2(q.ahead.y,q.ahead.x); me.pitch=me.bank=me.speed=me.vz=0.; g.airborne=false; }
    // The whole ring round: a feast in the air.
    k.feest=std::max(0.,k.feest-dt); if((k.gedaan&Kern::Rondje)==Kern::Rondje && !(k.gedaan&32768u) && k.on==Rit::Geen && !g.airborne) { k.gedaan|=32768u; k.feest=14.; k.juich=4.; k.Tell(Zeg::Feest,k.hij.at); }
    if(g.words.on) k.Toon(g,dt);
    draagt=k.on!=Rit::Geen;
}

namespace tocht
{
void Kern::Stap(Game& g,Rit r) { Pose& p=g.fleet[size_t(Foot)]; Zet(r); ++ritten; p.speed=p.vz=0.; g.airborne=g.skydive=g.chute=g.swim=false; g.sound=Cue::Switch; }
void Kern::Los(Game& g,V at,double yaw,double speed,double vz)
{
    Zet(Rit::Geen); Pose& p=g.fleet[size_t(Foot)]; p.x=at.x; p.y=at.y; p.z=at.z; p.yaw=yaw; p.pitch=p.bank=0.; p.speed=speed; p.vz=vz; g.airborne=true; g.swim=false; g.airTime=0.; g.sound=Cue::Switch;
}

Aanbod Kern::Wat(const Game& g) const
{
    if(on==Rit::Schommel) return Aanbod::Springen;
    if(on==Rit::Trein || on==Rit::Vlieg || on==Rit::Vogel || on==Rit::Vlot || on==Rit::Bal || on==Rit::Touw) return Aanbod::Uitstappen;
    if(on!=Rit::Geen) return Aanbod::Niets;
    if(g.active!=Foot || g.Hauled() || g.airborne) return Aanbod::Niets;
    const Pose& p=g.fleet[size_t(Foot)]; const V me{p.x,p.y,p.z};
    // The beginnings of the journey (what is far away costs one comparison each).
    if(std::abs(me.x+1420.)<40. && std::abs(me.y+3400.)<40.) if(const V j=Vlot::Steiger();std::hypot(me.x-j.x,me.y-j.y)<(me.z<j.z-.8?10.:5.4) && me.z<j.z+2.6 && me.z>j.z-6.) return Aanbod::Vlot;      // also for who fell in beside it
    if(g.Swimming()) return Vlot::Drijft(me)>=0.?Aanbod::Vlot:Aanbod::Niets;      // slipped into the river: the raft comes to him, he never has to climb back up the fall
    if(std::abs(me.x-SummitX)<90. && std::abs(me.y-SummitY)<90.) { if(const V b=Bal::Start();std::hypot(me.x-b.x,me.y-b.y)<3.4 && std::abs(me.z-b.z)<3.) return Aanbod::Bal; for(int d=0;d<2;d++) if(const V a=Lucht::Start(d);std::hypot(me.x-a.x,me.y-a.y)<3.2 && std::abs(me.z-a.z)<3.) return d?Aanbod::Scherm:Aanbod::Pak; }
    for(int i=0;i<(open::Zeekanon?Kanon::Stuks:1);i++) if(const V& a=Kanon::Van(i).at;std::hypot(me.x-a.x,me.y-a.y)<3.4 && std::abs(me.z-a.z)<2.5) return Aanbod::Kanon;
    if(me.x>2570. && me.x<2680. && me.y>2700. && me.y<2865.) {
        for(int i=0;i<Boom::Touwen;i++) if(open::Rotstouw || i!=1) if(const V& a=Boom::Lijn(i).van;std::hypot(me.x-a.x,me.y-a.y)<2.2 && std::abs(me.z+3.3-a.z)<1.2) return Aanbod::Touw;
        for(int i=0;i<Boom::Zwaaien;i++) if(const V& a=Boom::Zwaai(i).haak;std::hypot(me.x-a.x,me.y-a.y)<2.6 && std::abs(me.z+7.4-a.z)<1.2) return Aanbod::Schommel;
        for(int i=0;i<Boom::Stammen;i++) if(const auto& q=Boom::Klimt(i);std::hypot(me.x-q.voet.x,me.y-q.voet.y)<2.6 && me.z<q.voet.z+1.8 && me.z>q.voet.z-3.) return Aanbod::Klimmen; }
    if(diep.binnen) { if(const V q=Diep::Kwal();std::hypot(me.x-q.x,me.y-q.y)<3.6) return Aanbod::Kwal; if(const V t=Diep::Troon();diep.kist<=0. && std::hypot(me.x-t.x,me.y-t.y)<3.) return Aanbod::Kist; }
    if(!berg.hier) return Aanbod::Niets;
    if(open::Trein && std::abs(berg.trein.v)<.3) for(int i=0;i<Berg::Karren;i++) { const V c=berg.InKar(i,0.,0.,0.).at; if(std::hypot(me.x-c.x,me.y-c.y)<2.9 && std::abs(me.z-c.z)<1.8) return Aanbod::Instappen; }
    if(berg.OpSteen(me) && berg.nies<=0. && berg.steenZ<.1) return Aanbod::Steen;
    if(const V n=Berg::Neus();std::hypot(me.x-n.x,me.y-n.y)<5.2 && me.z<n.z+2.5) return Aanbod::Aaien;
    return Aanbod::Niets;
}

Zit Kern::Zitten() const
{
    if(on==Rit::Trein) {
        Punt q=berg.InKar(berg.plaats/2,0.,berg.plaats%2?.42:-.42,.62); const V r=Een(Kruis(q.up,q.ahead)); const double a=berg.reik*.40;
        q.at=Plus(q.at,r,berg.reik*.16); q.up=Een(Plus({q.up.x*std::cos(a),q.up.y*std::cos(a),q.up.z*std::cos(a)},r,std::sin(a))); return {q.at,q.ahead,q.up};
    }
    switch(on) { case Rit::Vlot: return vlot.Zitten(vlot.plaats); case Rit::Bal: return bal.Zitten(); case Rit::Vlieg: return lucht.Zitten(); case Rit::Vogel: { Zit q=lucht.Zitten(); q.at=Plus(q.at,q.up,.95); return q; } case Rit::Kogel: return kanon.Zitten(kanon.plaats); case Rit::Touw: case Rit::Schommel: case Rit::Klim: return boom.Zitten(*this); case Rit::Bel: case Rit::Kwal: return diep.Zitten(*this); default: break; }
    return {{berg.liftX,berg.liftY,berg.liftZ},{std::cos(berg.liftKoers),std::sin(berg.liftKoers),0.},{0.,0.,1.}};
}

Blik Kern::Kijkt(const Game& g) const
{
    Blik b; const Zit q=Zitten(); (void)g; b.punt=Plus(q.at,q.up,.75); b.koers=std::atan2(q.ahead.y,q.ahead.x); b.helling=std::asin(std::clamp(q.ahead.z,-1.,1.))*.7-.16; b.binnen=true;
    if(on==Rit::Trein) {
        const Berg::Trein& t=berg.trein; const auto& r=hol::Rails(); b.ver=5.4+.05*t.v; b.fov=70.+std::min(12.,t.v*.6); b.volgt=3.4;
        const bool zaal=t.s>r.zaal0+2. && t.s<r.uit-12.;
        if(!zaal) { b.ver=t.s<30. || t.s>Berg::Lang()-34.?5.2:4.4; b.hoog=.75; b.wijd=2.4; if(t.s>30. && t.s<Berg::Lang()-34.) b.fov=78.; }
        else {
            // In the hall he sees where he goes and the lake below him; by her head he looks her in the eye.
            const double x=q.at.x-hol::Cx,y=q.at.y-hol::Cy,naar=std::atan2(-y,-x),dicht=Zacht((t.s-r.zaal0-2.)/16.); b.koers+=Rond(naar-b.koers)*.24*dicht; b.helling-=.10*dicht; b.ver=6.6; b.hoog=.9;
            if(const double e=Zacht(1.-std::abs(t.s-r.kop-3.)/26.);e>0.) { const V o=Berg::OogAt(); const double w=std::atan2(o.y-b.punt.y,o.x-b.punt.x),h=std::atan2(o.z-b.punt.z,std::hypot(o.x-b.punt.x,o.y-b.punt.y)); b.koers+=Rond(w-b.koers)*.62*e; b.helling+=(h*.6-.06-b.helling)*.7*e; }
        }
    } else if(on==Rit::Vlot) {
        // Low behind the raft, along the river and not along its nose: that one goes round and round.
        const Baan& r=Vlot::Rivier().loop; const Punt a=r.Op(vlot.s+7.),e=r.Op(vlot.s); b.punt={q.at.x*.4+vlot.Op().at.x*.6,q.at.y*.4+vlot.Op().at.y*.6,vlot.z+1.1}; b.koers=std::atan2(a.at.y-e.at.y,a.at.x-e.at.x); b.helling=std::clamp((a.at.z-e.at.z)/9.,-.7,.1)*.55-.24; b.ver=7.2; b.hoog=1.2; b.fov=70.+std::min(12.,vlot.v); b.volgt=2.; b.binnen=false;
    } else if(on==Rit::Bal) {
        const double v=std::hypot(bal.vx,bal.vy); b.punt={bal.x,bal.y,bal.z+.3}; b.koers=v>1.5?std::atan2(bal.vy,bal.vx):bal.koers; b.helling=std::clamp(bal.vz/std::max(6.,v),-.9,.2)*.45-.20; b.ver=6.+bal.r*2.1; b.hoog=1.+bal.r*.5; b.fov=72.+std::min(12.,v*.7); b.volgt=2.; b.binnen=false;
    } else if(on==Rit::Vlieg) {
        const bool pak=lucht.doek==Doek::Pak; b.punt={lucht.x,lucht.y,lucht.z+(pak?.5:1.6)}; b.koers=lucht.koers; b.helling=std::clamp(lucht.vz/std::max(8.,lucht.v),-.7,.3)*.45-.13; b.ver=pak?5.6:8.4; b.hoog=pak?.9:.4; b.fov=pak?82.:76.; b.volgt=2.6; b.binnen=false;
    } else if(on==Rit::Vogel) {
        b.punt={lucht.x,lucht.y,lucht.z+1.4}; b.koers=lucht.koers+.28*std::sin(klok*.13); b.helling=-.20; b.ver=Meng(8.,12.5,Zacht(since/6.)); b.hoog=1.6; b.fov=76.; b.volgt=1.6; b.binnen=false; b.rust=2.6;
    } else if(on==Rit::Kogel) {
        const auto& p=Kanon::Van(kanon.welk); if(!kanon.los) { b.punt={p.at.x,p.at.y,p.at.z+1.9}; b.koers=p.yaw+.55*(1.-Zacht((kanon.tijd-.6)/1.8)); b.helling=-.02; b.ver=6.5; b.hoog=1.; b.fov=66.; b.volgt=2.; } else { b.punt=q.at; b.koers=p.yaw; b.helling=std::asin(std::clamp(q.ahead.z,-1.,1.))*.42-.12; b.ver=6.2; b.hoog=.6; b.fov=86.; b.volgt=2.; } b.binnen=false;
    } else if(on==Rit::Touw) {
        b.punt=Plus(q.at,{0.,0.,1.2}); b.helling=-.22; b.ver=5.6; b.hoog=.8; b.fov=78.; b.volgt=2.4; b.binnen=false;
    } else if(on==Rit::Schommel) {
        // From behind and beside it: he sees the edge go by under his feet. The lens does not swing along.
        const auto& s=Boom::Zwaai(boom.zwaai); b.punt=Plus(s.haak,{std::cos(s.yaw)*1.6+(q.at.x-s.haak.x)*.35,std::sin(s.yaw)*1.6+(q.at.y-s.haak.y)*.35,-s.lang+1.6}); b.koers=s.yaw+.42; b.helling=-.24; b.ver=7.6; b.hoog=.8; b.fov=74.; b.volgt=2.; b.binnen=false;
    } else if(on==Rit::Klim) {
        b.punt=Plus(q.at,{0.,0.,1.3}); b.helling=.05; b.ver=boom.rots?5.6:4.8; b.hoog=.5; b.fov=72.; b.volgt=2.; b.binnen=false;
    } else if(on==Rit::Bel) {
        b.punt=Plus(q.at,{0.,0.,1.}); b.helling=-.22; const double in=Zacht((diep.s-6.)/4.)*(1.-Zacht((diep.s-Diep::Bel().lang+9.)/6.)); b.ver=Meng(5.2,2.4,in); b.hoog=.4; b.fov=78.; b.volgt=2.; b.binnen=true;
    } else if(on==Rit::Kwal) {
        const double z=q.at.z,rots=Zacht((z-hol::SchatVloer-7.)/4.)*(1.-Zacht((z+27.)/5.)); b.punt=Plus(q.at,{0.,0.,.9}); b.helling=Meng(z<-5.?.12:-.22,.2,rots); b.ver=Meng(z<0.?6.4:9.5,2.3,rots); b.hoog=.2; b.fov=78.; b.volgt=1.6; b.binnen=true; b.rust=2.4;
    } else if(on==Rit::Daal) {
        // Down the chimney he looks past his feet at the glow; under the vault the hall opens.
        const double z=berg.liftZ,pijp=Zacht((z-(hol::Vloer0+hol::Hoog0)+6.)/14.); b.punt={q.at.x,q.at.y,q.at.z+1.}; b.koers=berg.liftKoers; b.volgt=2.; b.ver=Meng(9.,4.6,pijp); b.helling=Meng(-.30,-.62,pijp); b.hoog=.4; b.fov=Meng(76.,84.,pijp); b.wijd=4.;
    } else if(on==Rit::Lift) {
        const double z=berg.liftZ; b.punt={q.at.x,q.at.y,q.at.z+1.1}; b.koers=berg.liftKoers; b.volgt=2.2; b.rust=2.4;
        // Up the chimney he looks up at the light; above the crater the whole archipelago opens below him.
        const double pijp=Zacht((z-60.)/45.),uit=Zacht((z-hol::KraterZ-8.)/60.); b.ver=Meng(Meng(8.5,5.0,pijp),11.,uit); b.helling=Meng(Meng(-.10,.62,pijp),-.30,uit); b.hoog=Meng(.6,.0,pijp); b.fov=Meng(Meng(72.,84.,pijp),80.,uit); b.wijd=4.; b.binnen=z<hol::KraterZ+6.;
    }
    return b;
}

void Kern::Hoor(Game& g)
{
    for(Words::Word w;g.words.Take(Topic::Tocht,w);) {
        Unbag u(w.bytes); const int wat=int(u.Byte()),n=int(u.Byte()); if(!u.ok) continue;
        if(wat==WTik && n<Berg::Klokken) berg.Tik(*this,n,false);
        else if(wat==WAai) berg.Aai(*this,false);
        else if(wat==WNies) berg.Nies(*this,false);
        else if(wat==WSlag && on==Rit::Vlot && w.who>=0 && w.who<Words::Friends && ander[size_t(w.who)].on==Rit::Vlot && ander[size_t(w.who)].baas==vlot.baas) { vlot.anderSlag=klok; if(vlot.rust>.62-.32 && vlot.slag>.3) { vlot.samen=1.1; vlot.anderSlag=-9.; Tell(Zeg::Hup,vlot.Op().at); } Tell(Zeg::Slag,vlot.Zitten(ander[size_t(w.who)].plaats).at,1.,n>127?-1:1,w.who); }
        else if(wat==WPop && n<32) bal.weg[n]=45.;
        else if(wat==WBoem && n<Kanon::Stuks) { kanon.knal[size_t(n)]=0.; Tell(Zeg::Boem,Kanon::Baan_(n,0.),1.,n,w.who); }
        else if(wat==WKist && diep.kist<=0.) { diep.kist=1.; Tell(Zeg::Schat,Diep::Troon(),1.,0,w.who); }
    }
    // What each of them does, and from the one with the lowest number where the train is.
    const bool leidt=g.words.Leads(); bool trein=leidt;
    for(int i=0;i<Words::Friends;i++) {
        const Words::Shown *a=nullptr,*b=nullptr; double deel=0.; Ander& n=ander[size_t(i)]; if(i==g.words.me || !g.words.Two(Topic::Tocht,i,a,b,deel) || g.words.clock-b->at>1.5) { if(i==g.words.me) n.hier=false; continue; }
        const auto Lees=[&](const std::string& bytes,Ander& o,uint32_t& vlag,double& ts,double& tv) { Unbag u(bytes); vlag=u.Byte(); if(vlag&1u) { ts=u.Fix(.02,3); tv=u.Fix(.01,2); } if(vlag&8u) { o.on=Rit(std::min(u.Byte(),uint32_t(Rit::Count)-1u)); const uint32_t p=u.Byte(); o.plaats=int(p&15u); o.baas=int(p>>4); o.at.x=u.Fix(.02,3); o.at.y=u.Fix(.02,3); o.at.z=u.Fix(.02,3); o.koers=u.Fix(.005,2); o.rol=u.Fix(.01,2); o.neus=u.Fix(.01,2); o.r=u.Fix(.02,2); o.stuur=u.Fix(.1,1); if(o.on==Rit::Vlot) { o.s=u.Fix(.02,3); o.w=u.Fix(.01,2); o.v=u.Fix(.02,2); o.draai=u.Fix(.005,2); } } else o.on=Rit::Geen; return u.ok; };
        uint32_t va=0,vb=0; double sa=0.,sb=0.,ga=0.,gb=0.; Ander oa,ob; if(!Lees(b->bytes,ob,vb,sb,gb)) continue;
        if(Lees(a->bytes,oa,va,sa,ga) && oa.on==ob.on && ob.on!=Rit::Geen && Weg(oa.at,ob.at)<30.) { n=ob; n.at=Plus(oa.at,Plus(ob.at,oa.at,-1.),deel); n.koers=Rond(oa.koers+Rond(ob.koers-oa.koers)*deel); n.rol=oa.rol+Rond(ob.rol-oa.rol)*deel; n.neus=Meng(oa.neus,ob.neus,deel); } else n=ob;
        n.oud=0.; n.hier=ob.on!=Rit::Geen; n.deel=0; if(ob.on==Rit::Vlot) n.s=ob.s+ob.v*std::clamp(g.words.clock-b->at,0.,.6);
        if(!trein && (vb&1u)) {
            trein=true; Berg::Trein& t=berg.trein; const double all=Berg::Lang(),nu=sb+gb*(g.words.clock-b->at); double off=nu-t.s; off-=all*std::floor(off/all+.5); t.halte=vb&2u?1:0;
            const bool rijdt=vb&4u; if(rijdt!=t.rijdt && std::abs(off)<20.) { if(rijdt) t.v=std::max(t.v,.5); t.rijdt=rijdt; }
            if(std::abs(off)>20. && on!=Rit::Trein) { t.s+=off; t.v=gb; t.rijdt=rijdt; } else t.s+=std::clamp(off,-.02,.02);
            t.s-=all*std::floor(t.s/all); }
    }
    // In the raft of a friend: his place on the river counts; does he leave, then it is mine.
    if(on==Rit::Vlot && vlot.baas!=g.words.me && vlot.baas>=0 && vlot.baas<Words::Friends) {
        const Ander& a=ander[size_t(vlot.baas)]; if(!a.hier || a.on!=Rit::Vlot) { if(since>1.5) { vlot.baas=g.words.me; vlot.vertrek=0.; } }
        else if(a.s<Vlot::Begin+.25) vlot.vertrek=std::max(vlot.vertrek,.5);
        else { vlot.vertrek=0.; const double ds=a.s-vlot.s; if(std::abs(ds)>25.) { vlot.s=a.s; vlot.w=a.w; vlot.v=a.v; } else { vlot.s+=std::clamp(ds*.03,-.05,.05); vlot.w+=std::clamp((a.w-vlot.w)*.02,-.02,.02); vlot.v+=std::clamp(a.v-vlot.v,-.03,.03); vlot.draai=Rond(vlot.draai+std::clamp(Rond(a.draai-vlot.draai),-.012,.012)); } } }
}
void Kern::Toon(Game& g,double dt)
{
    for(const Zin& z:woorden) g.words.Tell(Topic::Tocht,Bag().Byte(uint32_t(z.wat)).Byte(uint32_t(z.wie)).bytes);
    woorden.clear(); if((toont-=dt)>0.) return;
    toont=on==Rit::Geen?.09:.055; const Berg::Trein& t=berg.trein; const bool trein=g.words.Leads() && berg.hier; if(!trein && on==Rit::Geen && !toonde) return;
    Bag b; b.Byte((trein?1u:0u)|(t.halte?2u:0u)|(t.rijdt?4u:0u)|(on!=Rit::Geen?8u:0u)); if(trein) b.Fix(t.s,.02,3).Fix(t.v,.01,2);
    if(on!=Rit::Geen) {
        const Zit q=on==Rit::Bal?Zit{{bal.x,bal.y,bal.z},{std::cos(bal.koers),std::sin(bal.koers),0.},{0.,0.,1.}}:on==Rit::Vlot?Zit{vlot.Op().at,vlot.Op().ahead,vlot.Op().up}:Zitten(); double rol=on==Rit::Vlieg || on==Rit::Vogel?lucht.rol:on==Rit::Vlot?vlot.rol:on==Rit::Touw?boom.wieg:0.; const int plaats=on==Rit::Vlot?vlot.plaats:on==Rit::Vlieg?int(lucht.doek):on==Rit::Kogel?kanon.welk*2+(kanon.los?1:0):on==Rit::Touw?boom.touw:on==Rit::Schommel?boom.zwaai:on==Rit::Klim?(boom.rots?1:0):0;
        b.Byte(uint32_t(on)).Byte(uint32_t(plaats&15)|uint32_t(std::max(0,vlot.baas)&15)<<4).Fix(q.at.x,.02,3).Fix(q.at.y,.02,3).Fix(q.at.z,.02,3).Fix(std::atan2(q.ahead.y,q.ahead.x),.005,2).Fix(rol,.01,2).Fix(on==Rit::Vlot?vlot.neus:std::asin(std::clamp(q.ahead.z,-1.,1.)),.01,2).Fix(on==Rit::Bal?bal.r:on==Rit::Schommel?boom.hoek:0.,.02,2).Fix(stuurt,.1,1);
        if(on==Rit::Vlot) b.Fix(vlot.s,.02,3).Fix(vlot.w,.01,2).Fix(vlot.v,.02,2).Fix(vlot.draai,.005,2); }
    toonde=on!=Rit::Geen || trein; g.words.Show(Topic::Tocht,b.bytes);
}
const std::vector<Kern::Begin>& Kern::Beginnen()
{
    static const std::vector<Begin> all=[] { const auto Bij=[](V a,double h) { a.z+=h; return a; }; const hol::Plat poort=hol::Voor(hol::PoortR+13.,0.); std::vector<Begin> v;
        v.push_back({Bij(Bal::Start(),3.4),1.,0}); v.push_back({Bij(Vlot::Steiger(),3.6),1.,6}); v.push_back({Bij(Kanon::Van(0).at,5.2),1.,5}); v.push_back({Bij(Lucht::Start(0),3.6),1.,9}); v.push_back({Bij(Lucht::Start(1),4.2),.8,9});
        v.push_back({{poort.x,poort.y,8.},1.7,7}); if(open::Trein) v.push_back({Bij(Berg::Op(Berg::Halte(0)).at,4.2),.8,7}); v.push_back({{hol::Cx,hol::Cy,hol::SchijfZ+5.},1.1,0});
        for(int i=0;i<Boom::Touwen;i++) if(open::Rotstouw || i!=1) v.push_back({Bij(Boom::Lijn(i).van,1.4),.7,8});
        { const V a=Boom::Zwaai(0).haak,b=Boom::Zwaai(1).haak; v.push_back({{(a.x+b.x)*.5,(a.y+b.y)*.5,a.z+1.2},.7,10}); } if(open::Zeekanon) v.push_back({Bij(Kanon::Van(1).at,5.2),.9,10});
        if(open::Schat) { v.push_back({Bij(Diep::Poort(),4.6),1.,9}); v.push_back({Bij(Diep::Kwal(),5.6),1.,13}); } return v; }();
    return all;
}

void TochtBeeld::Step(const Game& g,const Kern& k,double dx,double dy,double dt,bool fresh)
{
    if(k.on==Rit::Geen) { was=-1; return; }
    const Blik b=k.Kijkt(g); if(was!=k.ritten) fresh=true;
    was=k.ritten;
    if(fresh) { kijkX=kijkY=0.; stil=9.; koers=b.koers; helling=b.helling; ver=b.ver; hoog=b.hoog; fov=b.fov; korter=1.; }
    if(dx!=0. || dy!=0.) stil=0.; else stil+=dt;
    kijkX=std::clamp(kijkX+dx,-3.1,3.1); kijkY=std::clamp(kijkY+dy,-1.1,.9);
    if(stil>b.rust) { const double e=Traag(dt,1.8*Zacht((stil-b.rust)/1.2)); kijkX-=kijkX*e; kijkY-=kijkY*e; }
    koers=Rond(koers+Rond(b.koers-koers)*Traag(dt,b.volgt)); helling+=(b.helling-helling)*Traag(dt,b.volgt*.7); ver+=(b.ver-ver)*Traag(dt,1.7); hoog+=(b.hoog-hoog)*Traag(dt,1.7); fov+=(b.fov-fov)*Traag(dt,1.6);
    if(fresh || dt<=0. || Weg(b.punt,punt)>80.*dt+.5) vaart={}; else { const double e=Traag(dt,5.); vaart.x+=((b.punt.x-punt.x)/dt-vaart.x)*e; vaart.y+=((b.punt.y-punt.y)/dt-vaart.y)*e; vaart.z+=((b.punt.z-punt.z)/dt-vaart.z)*e; }
    punt=b.punt; const double a=koers+kijkX,t=std::clamp(helling+kijkY,-1.3,1.2),c=std::cos(t),s=std::sin(t);
    const auto Plek=[&](double e) { return V{punt.x-std::cos(a)*c*e,punt.y-std::sin(a)*c*e,punt.z-s*e+hoog*std::min(1.,e/4.)}; };
    // Never into the ground, a wall or the vault: the lens comes nearer at once and goes back slowly.
    const auto Vrij=[&](V q) {
        double top; if(InTunnel(q.x,q.y,q.z)) { top=TunnelTop(q.x,q.y); const double vloer=shape::Below(q.x,q.y,q.z,Terrain(q.x,q.y)); return q.z<top-.45 && q.z>vloer+.35; }
        const double r=std::hypot(q.x-hol::Cx,q.y-hol::Cy); if(b.binnen && r<hol::PijpR && q.z>hol::Vloer0 && q.z<hol::KraterZ+12.) return true;
        return q.z>std::max(Terrain(q.x,q.y),-1.)+.6; };
    double kan=1.; const int stuks=8; for(int i=2;i<=stuks;i++) if(const double e=ver*i/stuks;!Vrij(Plek(e))) { kan=std::max(.16,(e-ver/stuks)/ver); break; }
    // Out of doors the rock that is drawn has walls of its own, measured at the very end: the lens stops before those too, along the way it goes (up, then back).
    if(rots && !b.binnen) {
        const double knik=std::min(4.,ver); const auto Ruim=[&](double straks) {      // how far the lens can go, where he is now or so many seconds further
            const auto Punt=[&](V q) { return sight::Point{q.x+vaart.x*straks,q.y+vaart.y*straks,q.z+vaart.z*straks}; }; double e=knik*sight::Walls(g,Punt(Plek(0.)),Punt(Plek(knik)),.35);
            if(e>=knik && ver>knik) e+=(ver-knik)*sight::Walls(g,Punt(Plek(knik)),Punt(Plek(ver)),.35);
            return e/ver; };
        double vrij=Ruim(0.); if(rots>1) for(double straks:{.18,.36}) vrij=std::min(vrij,Ruim(straks)); kan=std::min(kan,std::max(rots>1?.3:.16,vrij)); }
    if(k.on==Rit::Lift && b.binnen && b.punt.z>hol::Vloer0+hol::Hoog0*.8) kan=1.;      // in the chimney there is room for it
    korter=kan<korter?korter+(kan-korter)*(fresh?1.:Traag(dt,14.)):korter+(kan-korter)*Traag(dt,1.4);
    const V q=Plek(ver*korter); x=q.x; y=q.y; z=q.z; yaw=a; pitch=t;
}
}
}
