// Something good in his hand. There is a crate of apples beside the stable, and at the fair he gets ice, chips and candyfloss: whoever smells it comes
// and takes a bite, the elephant with her trunk, a monkey runs off with it, and from then on it knows him. The others wait behind one another. E throws
// the apple: one of them catches it, and what falls on the ground is found by somebody. Nobody is ever hungry, they only like it. No engine types.
#include "IslandDierenKudde.h"
#include "IslandShape.h"
#include "IslandSites.h"

namespace island
{
using namespace wildernis;
using Wild=Dieren::Wild;

bool Dieren::Lekkers(const Game& g) const
{
    if(g.active!=Foot || Busy() || Held() || g.riding>=0 || g.Swimming() || g.chute || g.skydive) return false;
    const Treats::Kind k=g.fair.treats.holds; return appel>0. || k==Treats::Sugar || k==Treats::Cornet || k==Treats::Chips;
}
V3 Dieren::Hand() const { const double c=std::cos(him.yaw),s=std::sin(him.yaw); return {him.x+.44*c-.10*s,him.y+.44*s+.10*c,him.z+hoogte}; }
V3 Dieren::Kop() const
{
    if(pats<0) return {him.x,him.y,him.z};
    const bool wilde=pats>=Wilde; const dino::Body& lijf=wilde?wild->alle[size_t(std::min(pats-Wilde,Wild::Meest-1))].body:all[size_t(std::min(pats,Count-1))].body;
    const auto& r=dino::Skeleton(lijf.breed); return lijf.World(lijf.head,{0.,r.eye[1],r.eye[2]+.45*std::abs(r.eye[0])});
}
double Dieren::Langszij() const
{
    if(pats<0) return 9.;
    if(pats<Wilde) return Gap(all[size_t(std::min(pats,Count-1))],him.x,him.y);
    const auto& w=wild->alle[size_t(std::min(pats-Wilde,Wild::Meest-1))]; const double c=std::cos(w.yaw),s=std::sin(w.yaw),dx=him.x-w.x,dy=him.y-w.y; return std::max(0.,std::abs(dy*c-dx*s)-Treden(w).breed);
}
// Crates with apples: beside his stable, and along the roads through the country, one every few hundred metres on a flat piece of the verge. Never far off,
// wherever he meets somebody who would like one.
const std::vector<Dieren::Krat>& Dieren::Kratten()
{
    static const std::vector<Krat> langs=[]() {
        std::vector<Krat> t; double wx=WeiX,wy=WeiY; WeiPlek(wx,wy);
        for(const CountryRoad& way:CountryRoads()) if(way.rank<3) for(double s=60.;s<RoadLength(way)-40.;s+=12.) for(double side:{1.,-1.}) {
            double yaw=0.; const Waypoint p=RoadAt(way,s,&yaw); const double off=side*(way.half+2.9),x=p.x-off*std::sin(yaw),y=p.y+off*std::cos(yaw); if(std::hypot(x-wx,y-wy)<170.) continue;
            bool near=false; for(const Krat& k:t) near|=std::hypot(k.x-x,k.y-y)<340.; if(near) continue;
            const double z=Terrain(x,y); if(z<1.8 || std::abs(z-p.z)>.8 || Reserved(x,y) || SiteAt(x,y,12.)) continue;
            double away=0.,high=0.,along=0.; int which=0; if(!RoadNear(x,y,30.,away,high,which,along) || away<way.half+2.2) continue;               // not on a crossing
            bool flat=true; double low=z; for(int k=0;k<8;k++) { const double q=Terrain(x+1.6*std::cos(k*.7854),y+1.6*std::sin(k*.7854)); flat&=std::abs(q-z)<.28; } for(double a:{-.35,.35}) for(double b:{-.25,.25}) low=std::min(low,Terrain(x+a,y+b));
            if(flat) t.push_back({x,y,low,yaw+(side>0.?0.:3.14159265)});
        }
        return t; }();
    return langs;
}
bool Dieren::Kist(double& x,double& y,double& z,double* yaw) const
{
    if(!wild->gebouwd) return false;
    x=wild->kistX; y=wild->kistY; z=wild->kistZ; if(yaw) *yaw=-1.4312; bool er=z>-.5 && z<1.e8; double best=er?std::hypot(x-him.x,y-him.y):1.e9;
    for(size_t i=0;i<Kratten().size();i++) if(const Krat& k=Kratten()[i]; wild->kratGoed.size()>i && wild->kratGoed[i]) if(const double q=std::hypot(k.x-him.x,k.y-him.y); q<best) { best=q; x=k.x; y=k.y; z=k.z; if(yaw) *yaw=k.yaw; er=true; }
    return er;
}

namespace
{
// Where the mouth of number `wie` is; false when there is nobody there.
bool Mond(const Dieren& d,int wie,V3& m)
{
    if(wie<0) return false;
    if(wie>=Dieren::Wilde) { const auto& w=d.wild->alle[size_t(std::min(wie-Dieren::Wilde,Wild::Meest-1))]; if(!w.is) return false; m=w.body.Mouth(); return std::hypot(m.x-w.x,m.y-w.y)<8.; }
    const auto& b=d.all[size_t(wie)]; const auto& a=Dieren::Van(wie);
    if(a.body==Breed::Count) { m={b.x+std::cos(b.yaw)*a.front*b.scale,b.y+std::sin(b.yaw)*a.front*b.scale,b.z+a.hang*b.scale+.5}; return true; }
    m=b.body.Mouth(); return std::hypot(m.x-b.x,m.y-b.y)<20.;
}
}

// The apple in the air or on the ground, and how high he holds his hand: as high as whoever comes for it likes to have it.
void Dieren::Voert(Game& g,double dt)
{
    if(worp.er) {
        Worp& w=worp; w.t+=dt; V3 m;
        if(!w.ligt && w.naar>=0 && Mond(*this,w.naar,m)) {
            const double k=std::min(1.,w.t/w.lang),high=.55+.055*std::hypot(m.x-w.van.x,m.y-w.van.y); w.x=w.van.x+(m.x-w.van.x)*k; w.y=w.van.y+(m.y-w.van.y)*k; w.z=w.van.z+(m.z-w.van.z)*k+4.*high*k*(1.-k);
            if(k>=1.) Beet(g,w.naar);
        } else if(!w.ligt) {
            // Nobody caught it: it bounces, rolls on a little and lies there.
            w.naar=-1; w.vz-=9.81*dt; w.x+=w.vx*dt; w.y+=w.vy*dt; w.z+=w.vz*dt; const double f=g.Floor(w.x,w.y,w.z+.5),nat=g.Water(w.x,w.y,w.z+.3),low=std::max(f+.05,nat>f+.2?nat:-99.);
            if(w.z<low) { w.z=low; const double hard=-w.vz; w.vz=hard>1.1?.38*hard:0.; w.vx*=.62; w.vy*=.62; if(hard>1.1) Tell(Zeg::Tik,w.x,w.y,w.z,.4,-1); if(w.vz==0. && std::hypot(w.vx,w.vy)<.5) w.ligt=true; }
        } else if(w.t>90.) w.er=false;
    }
    const bool hand=Lekkers(g); geurt=hand || (worp.er && worp.ligt)?1.:0.; double want=1.05;
    if(hapt>=0) {
        V3 m; if(geurt<=0. || (hapT+=dt)>4.5 || !Mond(*this,hapt,m)) { hapt=-1; hapT=0.; }
        else { const dino::Rig* rig=nullptr; double k=1.; const double laag=hapt>=Wilde?0.:Van(hapt).low; if(hapt>=Wilde) { const auto& w=wild->alle[size_t(hapt-Wilde)]; rig=&dino::Skeleton(w.breed); k=w.scale; } else if(Van(hapt).body!=Breed::Count) { rig=&dino::Skeleton(Van(hapt).body); k=all[size_t(hapt)].scale; } if(rig) want=std::clamp((rig->mouth[2]-laag)*k*.95,.30,1.45); if(hapt==Vlieg) want=std::clamp(m.z-him.z,.45,1.45); }      // the flyer cannot bend far: his hand goes to its beak
    }
    hoogte=Glad(hoogte,want,5.,dt); if(hand) geur=Hand(); else if(geurt>0.) geur={worp.x,worp.y,worp.z};
}

// One of his own animals. True: this is what it does now.
bool Dieren::Ruikt(Game& g,Dier& b,int i,double dt)
{
    const Aard& a=Van(i); const double k=b.scale; b.zat=std::max(0.,b.zat-dt);
    const auto kijk=[&](double x,double y,double z) { b.at.watching=true; b.at.look={x,y,z}; };
    const auto draai=[&](double x,double y) { const double e=Rond(std::atan2(y-b.y,x-b.x)-b.yaw); if(std::abs(e)<.12) return; const double yaw=Rond(b.yaw+std::clamp(e*2.4,-a.turn,a.turn)*dt); if(!Vol(g,b,b.x,b.y,yaw,b.z)) { b.yaw=yaw; if(std::abs(e)>.5) b.speed=Toe(b.speed,.3*a.walk,a.push*dt); } };
    if(b.kauwt>0.) {
        // It chews, and then: a little dance, a contented sigh, or it jumps up; a dragon with an apple in its belly puffs.
        const double was=b.kauwt; b.kauwt-=dt; Halt(g,b,dt); kijk(him.x,him.y,him.z+1.2); b.feel.happy=1.; b.feel.chew=b.kauwt>1.1?1.:0.; const int n=b.hapjes%3;
        if(b.kauwt<1.1) { if(Slurf(i)) { b.feel.hoist=1.; b.feel.open=.6; } else if(n==1) b.feel.dance=1.; else if(n==0) b.feel.hiccup=std::max(0.,std::sin(b.kauwt*17.)); }
        if(was>=1.1 && b.kauwt<1.1) { const V3 m=b.body.Mouth(); if(i==Draak) Tell(Zeg::Vuur,m.x,m.y,m.z,1.,i); else if(n==2 || Slurf(i)) Tell(Zeg::Stem,m.x,m.y,m.z,k,i); else Tell(Zeg::Zacht,m.x,m.y,m.z,k,i); }
        return true;
    }
    if(worp.er && !worp.ligt && worp.naar==i) { Halt(g,b,dt); kijk(worp.x,worp.y,worp.z); draai(worp.x,worp.y); b.feel.open=.9; b.feel.happy=1.; b.feel.ears=-1.; b.feel.hoist=Slurf(i)?1.:0.; return true; }
    if(geurt<=0. || b.zat>0. || b.swims || b.air || b.trip>0. || nightly>.85) return false;
    const double dx=geur.x-b.x,dy=geur.y-b.y,d=std::hypot(dx,dy); if(d>(i==Lang?42.:Kent(i)?28.:16.) || std::abs(geur.z-b.z)>3.) return false;
    // The llama smells it as well, but first it looks the other way for a moment.
    if(i==Lama && std::fmod(clock+b.luck*9.,10.)<2.2) { Halt(g,b,dt); const double w=std::atan2(dy,dx)+2.2; kijk(b.x+6.*std::cos(w),b.y+6.*std::sin(w),b.z+1.8); b.feel.chew=1.; return true; }
    const bool aan=hapt<0 || hapt==i; const double nose=i==Lang?8.8*k:i==Vlieg?1.60*k:a.body!=Breed::Count?-dino::Skeleton(a.body).mouth[1]*k:a.front*k,keep=nose+(aan?.04:1.3+.45*((i*5)%4));
    kijk(geur.x,geur.y,geur.z); b.feel.happy=1.; b.feel.ears=-1.;
    if(d>keep+.5) { Loop(g,b,geur.x,geur.y,std::clamp((d-keep)*1.1+him.speed,.8*a.walk,Kent(i)?a.run:1.3*a.walk),keep,dt);
        // Nearly there and somebody stands before it: he throws the apple over, instead of it giving up (28 December: a toucan had it then).
        if(b.stuck>1.4 && aan && i!=Lang && d<keep+3.5 && him.speed<.8 && appel>0. && !worp.er && Gooi(g)) { b.stuck=0.; hapt=i; hapT=0.; worp.naar=i; worp.lang=.42; return true; }
        if(b.stuck>3.) { b.stuck=0.; b.zat=4.; } return true; }
    Halt(g,b,dt); draai(geur.x,geur.y); if(!aan) { b.feel.alert=.5; return true; }
    if(him.speed>1.6 && !worp.er) return true;                        // he walks on: it comes along behind its nose
    if(hapt!=i) { hapt=i; hapT=0.; }
    const double up=Zacht(hapT/.45); if(i!=Lang) { b.at.reach=up; b.at.to=geur; b.at.nose=geur.z<b.z+.4?.8:.12; } b.feel.open=.2+.4*up;
    const V3 m=b.body.Mouth(); const double off=std::sqrt((m.x-geur.x)*(m.x-geur.x)+(m.y-geur.y)*(m.y-geur.y)+(m.z-geur.z)*(m.z-geur.z));
    // Somebody stands in its way and it cannot get its mouth to his hand: a little toss, and it has it after all.
    if(i!=Lang && hapT>1.7 && off>.55+.1*k && appel>0. && !worp.er && Gooi(g)) { worp.naar=i; worp.lang=.42; return true; }
    if(hapT>.55 && (off<(i==Lang?.55:.14+.12*k) || hapT>(i==Lang?9.:1.7))) Beet(g,i);        // her head has a long way to come down
    return true;
}

// One that lives in the wild. Something good makes friends faster than standing still does.
bool Wild::Ruikt(Game& g,Dieren& d,Wezen& w,Troep& t,double dt)
{
    const Zicht& h=d.him; const Tred& a=Treden(w); const int me=Wilde+int(&w-alle.data()); w.zat=std::max(0.,w.zat-dt); const bool aap=w.volk==int(Volk::Aap),kroko=w.volk==int(Volk::Krokodil);
    const auto kijk=[&](double x,double y,double z) { w.at.watching=true; w.at.look={x,y,z}; };
    if(w.kauwt>0.) {
        const double was=w.kauwt; w.kauwt-=dt; w.feel.happy=1.; t.schrik=0.;
        // A monkey runs off with it, sits down a little further on, and laughs.
        if(aap && w.kauwt>2.7) { const double way=std::atan2(w.y-h.y,w.x-h.x)+.5*std::sin(w.clock*3.); Naar(w,w.x+4.*std::cos(way),w.y+4.*std::sin(way),a.rent*.8,.2); return true; }
        kijk(h.x,h.y,h.z+1.2); w.feel.chew=w.kauwt>.9?1.:0.; if(aap) w.feel.sit=1.; else if(w.kauwt<.9 && w.volk==int(Volk::Olifant)) w.feel.hoist=1.; if(was>=.9 && w.kauwt<.9) { w.joy=2.; if(w.hapjes%3!=2) w.hop=w.scale*w.body.high<1.3?0.:w.hop; else Roep(d,w); }
        return true;
    }
    if(d.worp.er && !d.worp.ligt && d.worp.naar==me) { kijk(d.worp.x,d.worp.y,d.worp.z); w.feel.open=.95; w.feel.happy=1.; w.feel.ears=-1.; w.feel.rise=aap || w.volk==int(Volk::Bruin)?1.:0.; w.feel.hoist=w.volk==int(Volk::Olifant)?1.:0.; return true; }
    if(d.geurt<=0. || w.zat>0. || w.swims || w.air || w.deep>.1 || w.vliegt || w.stroke>0.) return false;
    const double dx=d.geur.x-w.x,dy=d.geur.y-w.y,ver=std::hypot(dx,dy); if(ver>26. || std::abs(d.geur.z-w.z)>2.6 || (h.speed>4.2 && !Kent(d,w.volk))) return false;
    if(ver<16.) { t.vertrouwen=std::min(1.,t.vertrouwen+(h.speed<2.?.07:.02)*dt); t.schrik=0.; }
    // The bold one first; the shy ones only when they know him better.
    if(w.rol>0 && !w.jong && t.vertrouwen<.16*std::min(4,w.rol)) return false;
    const dino::Rig& rig=dino::Skeleton(w.breed); const double k=w.scale,nose=-rig.mouth[1]*k; const bool aan=(d.hapt<0 || d.hapt==me); const double keep=nose+(kroko && !d.worp.er?1.5:aan?.03:.55+.28*((w.rol*3)%5)+.5*w.body.high*k);
    kijk(d.geur.x,d.geur.y,d.geur.z); w.feel.happy=.8; w.feel.ears=-1.;
    if(ver>keep+.30+.12*k) { Naar(w,d.geur.x,d.geur.y,std::clamp((ver-keep)*1.3+h.speed,a.loopt,Kent(d,w.volk)?a.rent*.8:std::max(a.speelt,1.2)),keep); return true; }
    if(const double e=Rond(std::atan2(dy,dx)-w.yaw);std::abs(e)>.15) w.yaw=Rond(w.yaw+std::clamp(e*3.,-a.draait,a.draait)*dt);
    if(!aan) { w.feel.alert=.5; if(w.wait<0. && w.jong) { w.wait=1.5+2.*Rand(); w.hop=0.; } return true; }
    if(h.speed>1.6 && !d.worp.er) return true;
    if(d.hapt!=me) { d.hapt=me; d.hapT=0.; }
    // A crocodile only opens its mouth, as wide as it goes, and waits: he throws it in by himself.
    if(kroko && !d.worp.er) { w.feel.open=1.; w.feel.happy=1.; if(d.hapT>1.2 && d.appel>0.) d.Gooi(g); else if(d.hapT>1.6) d.Beet(g,me); return true; }
    const double up=Zacht(d.hapT/.40); w.at.reach=up; w.at.to=d.geur; w.at.nose=d.geur.z<w.z+.25?.8:.1; w.feel.open=.2+.4*up; if(aap) w.feel.rise=up;
    const V3 m=w.body.Mouth(); const double off=std::sqrt((m.x-d.geur.x)*(m.x-d.geur.x)+(m.y-d.geur.y)*(m.y-d.geur.y)+(m.z-d.geur.z)*(m.z-d.geur.z));
    if(d.hapT>.5 && (off<.10+.12*k || d.hapT>1.6)) d.Beet(g,me);
    return true;
}

// A bite: a big one takes all of it, a small one nibbles.
int Dieren::Beet(Game& g,int wie)
{
    V3 m{}; Mond(*this,wie,m); const bool wilde=wie>=Wilde; Wild::Wezen* w=wilde?&wild->alle[size_t(wie-Wilde)]:nullptr; Dier* b=wilde?nullptr:&all[size_t(wie)]; const double maat=w?w->scale*w->body.high:b->scale*(Van(wie).body!=Breed::Count?b->body.high:2.);
    if(worp.er) worp.er=false;
    else if(appel>0.) { appel-=maat<.5 && !(w && w->volk==int(Volk::Aap))?.34:1.; if(appel<.1) appel=0.; }
    else { Treats& q=g.fair.treats; q.left-=maat<.5?.2:.34; ++q.bites; if(q.left<.1) q.holds=Treats::Nothing; }
    ++gegeten; laatst=wie; hapt=-1; hapT=0.; cheer=std::max(cheer,.8); Tell(Zeg::Hap,m.x,m.y,m.z,maat,wie);
    if(w) {
        w->kauwt=w->volk==int(Volk::Aap)?4.6:2.4; w->zat=9.; w->joy=3.; Wild::Troep& t=wild->troepen[size_t(w->volk)]; t.vertrouwen=1.; if(!Wild::Kent(*this,w->volk)) Tell(Zeg::Dans,m.x,m.y,m.z+.4,1.,wie);
        if(w->volk<Wild::Oude) kent|=1u<<(16+w->volk); else wild->kent2|=1u<<(w->volk-Wild::Oude); return ++w->hapjes;
    }
    b->kauwt=2.6; b->zat=11.; b->joy=3.; b->what=Doet::Volgt; b->clock=0.; b->wait=40.; b->stuck=0.;
    if(!Kent(wie)) Tell(Zeg::Dans,m.x,m.y,m.z+.4,1.,wie);
    if(wie<Vast) kent|=1u<<wie;
    if(wie==Klein) Groeit(.04);
    if(Van(wie).waar==Waar::Zee) { b->vz=std::max(b->vz,4.6); b->air=true; ++b->jumps; Tell(Zeg::Sprong,b->x,b->y,b->z,1.,wie); }        // it jumped for it
    return ++b->hapjes;
}

// He throws it: whoever he looks at catches it. Nobody there? Then it bounces over the grass, and somebody will find it.
bool Dieren::Gooi(Game& g)
{
    if(appel<=0. || worp.er) return worp.er;
    Pose& p=g.fleet[Foot]; const V3 h=Hand(); int best=-1; double most=1.e9;
    const auto kan=[&](int wie,double x,double y) { const double d=std::hypot(x-p.x,y-p.y),e=std::abs(Rond(std::atan2(y-p.y,x-p.x)-p.yaw)),score=d+7.*e; if(d<1.2 || d>24. || (e>1.2 && d>4.) || score>most) return; most=score; best=wie; };
    for(int i=0;i<Count;i++) { const Dier& b=all[size_t(i)]; if(Er(i) && i!=mount && i<Vast && b.what!=Doet::Ei && b.what!=Doet::Hand && b.what!=Doet::Breekt && b.what!=Doet::Mee && b.kauwt<=0. && b.deep<1.) kan(i,b.x,b.y); }
    for(int i=0;i<Wild::Meest;i++) { const Wild::Wezen& w=wild->alle[size_t(i)]; if(w.is && !w.vliegt && !w.mee && w.deep<.1 && w.kauwt<=0.) kan(Wilde+i,w.x,w.y); }
    worp=Worp{}; worp.er=true; worp.x=h.x; worp.y=h.y; worp.z=h.z; worp.van=h; worp.naar=best; V3 m;
    if(best>=0 && Mond(*this,best,m)) { const double d=std::hypot(m.x-h.x,m.y-h.y); worp.lang=.42+.036*d; p.yaw=std::atan2(m.y-p.y,m.x-p.x); }
    else { worp.naar=-1; worp.vx=6.8*std::cos(p.yaw); worp.vy=6.8*std::sin(p.yaw); worp.vz=4.2; }
    appel=0.; ++gegooid; hapt=-1; hapT=0.; return true;
}
}
