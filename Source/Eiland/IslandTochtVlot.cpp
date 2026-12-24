// The raft: down the wildest river of the archipelago, from its spring under the summit to the beach where the cannon stands. A and D paddle on the left and on the
// right, W makes it go faster. It bumps off rocks as soft as a balloon, goes round in the whirlpools, flies off the falls and lands with a splash. With two each has
// a paddle: who strike at the same moment shoot ahead. Nobody falls off, nothing goes wrong.
#include "IslandTochtKern.h"

namespace island::tocht
{
void Baan::Trek(const std::vector<V>& knopen,double glad)
{
    p.clear(); if(knopen.size()<2) return;
    double over=0.; p.push_back(knopen[0]);
    for(size_t i=1;i<knopen.size();i++) { const V a=knopen[i-1],b=knopen[i]; const double l=Weg(a,b); if(l<1.e-6) continue; double t=1.-over; for(;t<=l;t+=1.) p.push_back(Plus(a,Plus(b,a,-1.),t/l)); over=l-(t-1.); }
    if(Weg(p.back(),knopen.back())>.3) p.push_back(knopen.back());
    // Rounded: three times the mean over so many metres; the ends stay where they are.
    for(int keer=0;keer<3 && glad>=1.;keer++) {
        const std::vector<V> q=p; const int n=int(q.size()); std::vector<V> som(size_t(n)+1); for(int i=0;i<n;i++) som[size_t(i)+1]=Plus(som[size_t(i)],q[size_t(i)]);
        for(int i=0;i<n;i++) { const int k=std::min({i,n-1-i,int(glad)}); const V a=Plus(som[size_t(i+k)+1],som[size_t(i-k)],-1.); p[size_t(i)]={a.x/(2*k+1),a.y/(2*k+1),a.z/(2*k+1)}; }
    }
    lang=double(p.size()-1); koers.resize(p.size());
    for(size_t i=0;i<p.size();i++) { const V a=p[i>0?i-1:0],b=p[std::min(i+1,p.size()-1)]; koers[i]=std::atan2(b.y-a.y,b.x-a.x); }
}
Punt Baan::Op(double s) const
{
    const double t=std::clamp(s,0.,lang); const size_t i=std::min(size_t(t),p.size()-2); const double f=t-double(i); const V a=p[i],b=p[i+1];
    const auto Richting=[&](size_t k) { return Een(Plus(p[std::min(k+1,p.size()-1)],p[k>0?k-1:0],-1.)); }; const V ahead=Een(Plus(Richting(i),Plus(Richting(i+1),Richting(i),-1.),f));
    const V r=Een({-ahead.y,ahead.x,0.}); return {Plus(a,Plus(b,a,-1.),f),ahead,Een(Kruis(ahead,r))};
}
double Baan::Dichtst(double x,double y,double van,double tot) const
{
    double best=1.e18,s=van; for(int i=std::max(0,int(van));i<=std::min(int(lang),int(tot));i++) { const V& q=p[size_t(i)]; const double d=(q.x-x)*(q.x-x)+(q.y-y)*(q.y-y); if(d<best) { best=d; s=i; } } return s;
}

// ---------------------------------------------------------------- the river
const Vlot::Water& Vlot::Rivier()
{
    static const Water all=[] {
        Water w; const std::vector<shape::Reach>* best=nullptr; double hoog=0.;
        for(const auto& r:shape::Rivers()) if(r.size()>20 && r.back().run>700. && r.back().run<1500. && r.front().z-r.back().z>hoog) { hoog=r.front().z-r.back().z; best=&r; }      // the wildest: from high up in a short way to the sea
        std::vector<V> k; std::vector<double> half; if(best) for(const auto& r:*best) { k.push_back({r.x,r.y,r.z}); half.push_back(r.half); } else { k={{-1420.,-3400.,179.},{-1766.,-4104.,0.}}; half={6.,6.}; }
        // From the mouth it drifts round the spit to the beach, where the cannon is.
        const double rest=Weg(k.front(),k.back()); (void)rest; std::vector<V> alles=k; const V eind=Kanon::Van(0).at; const V m=k.back();
        for(const V& q:{V{m.x+14.,m.y-6.,0.},V{m.x+34.,m.y-2.,0.},V{m.x+46.,m.y+22.,0.},V{eind.x-6.,eind.y-19.,.05}}) alles.push_back(q);
        w.loop.Trek(alles,5.);
        // The water never goes up; how wide it is and how fast it wants to go follow from the river itself.
        auto& p=w.loop.p; const int n=int(p.size()); for(int i=1;i<n;i++) p[size_t(i)].z=std::min(p[size_t(i)].z,p[size_t(i-1)].z);
        size_t j=0; double af=0.; std::vector<double> run{0.}; for(size_t i=1;i<k.size();i++) run.push_back(run.back()+Weg(k[i-1],k[i])); w.zee=run.back();
        w.half.resize(size_t(n)); w.vaart.resize(size_t(n));
        for(int i=0;i<n;i++) {
            af=double(i); while(j+1<run.size()-1 && run[j+1]<af) j++; const double t=std::clamp((af-run[j])/std::max(.01,run[j+1]-run[j]),0.,1.); w.half[size_t(i)]=float(af>w.zee?12.:Meng(half[j],half[j+1],t));
            const int a=std::max(0,i-3),b=std::min(n-1,i+3); const double val=std::max(0.,p[size_t(a)].z-p[size_t(b)].z)/std::max(1,b-a); w.vaart[size_t(i)]=float(af>w.zee?2.6:std::clamp(3.4+13.*std::sqrt(val),3.4,12.5));
        }
        return w; }();
    return all;
}
double Vlot::Ruimte(double s) { const Water& w=Rivier(); return std::max(.5,double(w.half[size_t(std::clamp(s,0.,w.loop.lang))])-Half-.55); }
const std::vector<Vlot::Steen>& Vlot::Stenen()
{
    static const std::vector<Steen> all=[] {
        std::vector<Steen> v; const Water& w=Rivier(); uint32_t d=77u; const auto K=[&] { d=d*1664525u+1013904223u; return double(d>>8)/16777216.; };
        for(double s=48.;s<w.zee-60.;s+=17.+K()*22.) { const double ruim=Ruimte(s); if(ruim<1.5 || w.vaart[size_t(s)]>10.) continue; const double r=.55+.35*K(),kant=K()<.5?-1.:1.; v.push_back({s,kant*(ruim*(.55+.45*K())+.4),r}); }
        return v; }();
    return all;
}
const std::vector<double>& Vlot::Kolken()
{
    // Where the water is quiet and wide, well after a rapid.
    static const std::vector<double> all=[] { std::vector<double> v; const Water& w=Rivier(); double was=-200.; for(double s=120.;s<w.zee-90.;s+=2.) if(s-was>260. && Ruimte(s)>1.9 && w.vaart[size_t(s)]<6. && w.vaart[size_t(s-18.)]>7.) { v.push_back(s+4.); was=s; } return v; }();
    return all;
}
double Vlot::Drijft(const V& me)
{
    if(me.x<-2300. || me.x>-1300. || me.y<-4250. || me.y>-3300. || me.z<3.) return -1.;
    const Water& w=Rivier(); double best=13.,at=-1.; for(double s=0.;s<std::min(260.,w.zee-80.);s+=3.) { const V q=w.loop.Op(s).at; const double d=std::hypot(me.x-q.x,me.y-q.y)+.5*std::abs(me.z-q.z); if(d<best && std::abs(me.z-q.z)<7.) { best=d; at=s; } }
    return at<0.?-1.:std::max(Begin,at);
}
V Vlot::Steiger() { const Punt q=Rivier().loop.Op(Begin); const V r{-q.ahead.y,q.ahead.x,0.}; const double kant=Terrain(q.at.x+r.x*11.,q.at.y+r.y*11.)<Terrain(q.at.x-r.x*11.,q.at.y-r.y*11.)?1.:-1.; return {q.at.x+r.x*kant*4.6,q.at.y+r.y*kant*4.6,q.at.z+.55}; }      // on the low side of the pool

bool Vlot::Vast(double x,double y,double z,double radius)
{
    if(std::abs(x+1420.)>60. || std::abs(y+3400.)>60.) return false;
    static const V j=Steiger(); static const Punt q=Rivier().loop.Op(Begin); static const double naar=std::atan2(q.at.y-j.y,q.at.x-j.x);
    if(z<j.z-.3 || z>j.z+.75) return false;      // from the water he comes up between the planks; over it he hops
    const double dx=x-j.x,dy=y-j.y,d=std::hypot(dx,dy); if(std::abs(d-HekR)>.06+radius*.6) return false;
    const double hoek=std::abs(Rond(std::atan2(dy,dx)-naar))*180./Pi_; return hoek>HekVan && hoek<HekTot;
}

void Vlot::Los(double bij) { *this=Vlot(); s=Begin; z=Rivier().loop.Op(s).at.z+.22; vertrek=bij; }
Punt Vlot::Op() const
{
    Punt q=Rivier().loop.Op(s); const V r=Een({-q.ahead.y,q.ahead.x,0.}); q.at=Plus(q.at,r,w); q.at.z=z;
    const double a=std::atan2(q.ahead.y,q.ahead.x)+draai,cn=std::cos(neus),sn=std::sin(neus); const V voor{std::cos(a)*cn,std::sin(a)*cn,sn},zij{-std::sin(a),std::cos(a),0.}; const V op=Een(Kruis(voor,zij));
    q.ahead=voor; q.up=Een(Plus({op.x*std::cos(rol),op.y*std::cos(rol),op.z*std::cos(rol)},zij,std::sin(rol))); return q;
}
Zit Vlot::Zitten(int plek) const
{
    const Punt q=Op(); const V r=Een(Kruis(q.up,q.ahead)); const double x=plek<2?.35:-.75,y=plek%2?.58:-.58; return {Plus(Plus(Plus(q.at,q.ahead,x),r,y),q.up,.62),q.ahead,q.up};
}

void Vlot::Step(Kern& k,Game& g,const Control& c,double dt)
{
    const Water& R=Rivier(); if(k.on!=Rit::Vlot) return;
    nat=std::max(0.,nat-dt); rust=std::max(0.,rust-dt); samen=std::max(0.,samen-dt); bots=std::max(0.,bots-dt); hop=std::max(0.,hop-dt);
    if(vertrek>0.) {
        // It lies at the jetty until both sit; whoever will not wait paddles off.
        bool vriend=false; for(const V& a:k.anderen) if(std::hypot(a.x-Steiger().x,a.y-Steiger().y)<14.) vriend=true;
        vertrek-=dt*(vriend && !k.vol?.25:1.); if(k.since>.6 && c.go>.4) vertrek=std::min(vertrek,.01);
        z=R.loop.Op(s).at.z+.22+.03*std::sin(k.klok*1.7); if(vertrek<=0.) { vertrek=0.; v=1.2; k.Tell(Zeg::Slag,Op().at,1.2); k.Tell(Zeg::Juich,Op().at); } else return;
    }
    const size_t i=size_t(std::clamp(s,0.,R.loop.lang)); const bool zee=s>R.zee; const double stuur=std::clamp(c.steer,-1.,1.),tegen=k.stuurAnder,ruim=Ruimte(s);
    // The paddle: a stroke on the side he presses; two who strike together shoot ahead.
    const bool wil=std::abs(stuur)>.3 || c.go>.4; slag=std::max(0.,slag-dt*2.1);
    if(wil && rust<=0. && !lucht) {
        rust=.62; slag=1.; kant=std::abs(stuur)>.3?(stuur>0.?1:-1):-kant; k.Tell(Zeg::Slag,Zitten(plaats).at,1.,kant); if(k.praat) k.woorden.push_back({Kern::WSlag,kant});
        if(k.klok-anderSlag<.32) { samen=1.1; anderSlag=-9.; k.Tell(Zeg::Hup,Op().at); }
        v+=.35; }
    if(kolk>0.) {
        // Round and round, and out of it with a swing.
        kolk-=dt; const double m=Kolken()[size_t(kolkNr)],fase=kolk*3.4; s+=(m+1.5*std::cos(fase)-s)*Traag(dt,3.); w+=(1.5*std::sin(fase)-w)*Traag(dt,3.); vd=Naar(vd,3.4,dt*6.); draai+=vd*dt; const Punt q=R.loop.Op(s); z+=(q.at.z+.14-z)*Traag(dt,6.); rol=.10*std::sin(fase*2.); neus*=1.-Traag(dt,4.);
        if(kolk<=0.) { v=9.; vw=0.; vd=2.5; k.Tell(Zeg::Plons,q.at,1.2); k.Tell(Zeg::Lach,q.at); }
        return;
    }
    for(size_t n=0;n<Kolken().size();n++) if(int(n)>kolkNr && std::abs(s-Kolken()[n])<1.5 && !lucht) { kolkNr=int(n); kolk=3.7; k.Tell(Zeg::Kolk,R.loop.Op(s).at); return; }
    // Along the river: down the slopes fast, over the pools calmly.
    if(!lucht) { const double wens=std::min(13.5,double(R.vaart[i])*(1.+.10*std::max(0.,c.go))+(samen>0.?3.5:0.)); v+=(wens-v)*Traag(dt,wens>v?1.5:.75); if(zee) v=std::min(v,std::max(.8,(R.loop.lang-s)*.35)); }
    s+=v*dt;
    // Across it: he paddles, the bends push it out, the banks push it back.
    const double bocht=Rond(R.loop.koers[std::min(i+3,R.loop.koers.size()-1)]-R.loop.koers[i>3?i-3:0])/6.; vw+=(lucht?.25:1.)*(5.2*(stuur+tegen)-bocht*v*v*.55-1.9*vw-.35*w)*dt; w+=vw*dt;
    if(const double over=std::abs(w)-ruim;over>0. && !lucht) { const double teken=w>0.?1.:-1.; if(vw*teken>1.6 && bots<=0.) { bots=.7; vd-=teken*1.6; k.Tell(Zeg::Bonk,Plus(Op().at,{},0.),.7); } w-=teken*std::min(over,3.*dt+over*.2); if(vw*teken>0.) vw*=-.35; } else if(std::abs(w)>ruim+1.2) w=(w>0.?1.:-1.)*(ruim+1.2);
    // Rocks with moss: it bounces off them, goes round once, and they laugh.
    if(!lucht) for(const Steen& e:Stenen()) { const double a=e.s-s,b=e.w-w; if(std::abs(a)>3. || a*a+b*b>(Half+e.r)*(Half+e.r) || bots>0.) continue; bots=1.1; const double kan=b>0.?-1.:1.; vw=kan*3.4; v=std::max(2.2,v*.45); vd=kan*5.4; vz=std::max(vz,1.6); k.Tell(Zeg::Bonk,Plus(R.loop.Op(e.s).at,{},0.),1.2); k.Tell(Zeg::Lach,Op().at); k.juich=1.; if(k.praat) k.woorden.push_back({Kern::WBots,int(kan)}); }
    // Up and down: it floats on a spring, and where the river falls away faster than it can fall, it flies.
    const Punt q=R.loop.Op(s); const double onder=q.at.z+.22+.05*std::sin(k.klok*2.3+s*.4)*std::min(1.,v/4.),helt=(R.loop.Op(s-1.5).at.z-R.loop.Op(s+1.5).at.z)/3.,mee=-helt*v;
    if(!lucht && hop<=0. && v>6.8 && R.vaart[i]>9.3f && helt>.2) { hop=6.; vz=std::max(vz,mee+3.6); z=std::max(z,onder+.12); k.Tell(Zeg::Lach,q.at); }      // over the lip of a fall it takes off
    if(z>onder+.10) { vz-=Val*dt; if(!lucht && z>onder+.35) { lucht=true; inLucht=0.; } } else vz+=((onder-z)*70.-(vz-mee)*7.5)*dt;
    z+=vz*dt; if(z<onder-.55) { z=onder-.55; vz=std::max(vz,mee); }
    if(lucht) { inLucht+=dt; if(z<=onder+.05) { lucht=false; const double plof=mee-vz; k.Tell(Zeg::Plons,{q.at.x,q.at.y,q.at.z},std::clamp(.6+plof*.16+inLucht*.5,.7,2.6)); nat=1.2; if(inLucht>.45) { k.Tell(Zeg::Lach,q.at); k.juich=1.8; otterDoet=3; otter=2.; } v*=.86; vz=std::max(vz,mee-3.2); } }
    else if(R.vaart[i]>8.3f && nat<=0.) { nat=.5; k.Tell(Zeg::Plons,q.at,.55); }
    // It turns with every stroke and finds its way back; its nose follows the water, and on a fall it goes over.
    vd+=((stuur+tegen)*1.5-vd*1.25-(lucht?.3:1.5)*std::sin(draai))*dt; draai=Rond(draai+vd*dt);
    const double nw=(lucht?std::atan2(vz,std::max(4.,v))*.8:-std::atan(helt))*std::cos(draai); neus+=(std::clamp(nw,-.95,.5)-neus)*Traag(dt,lucht?2.6:6.); rol+=(std::clamp(.10*vw*std::cos(draai)+std::atan(helt)*std::sin(draai),-.6,.6)-rol)*Traag(dt,5.);
    // The otter in front.
    if((otter-=dt)<=0.) { double val=0.; for(int e=6;e<26;e+=2) val=std::max(val,double(R.vaart[std::min(i+size_t(e),R.vaart.size()-1)])); const int doet=val>9.5?(R.vaart[std::min(i+5,R.vaart.size()-1)]>9.5f?2:1):0; if(doet==1 && otterDoet!=1) k.Tell(Zeg::Otter,Op().at); otterDoet=doet; otter=.25; }
    if(s>=R.loop.lang-1.2) { k.gedaan|=32u; k.Tell(Zeg::Juich,q.at); k.Uit=true; }
    (void)g;
}
}
