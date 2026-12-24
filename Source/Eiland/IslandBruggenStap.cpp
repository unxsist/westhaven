// What moves on the crossings, step by step. See IslandBruggen.h.
#include "IslandBruggen.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::brug
{
namespace
{
double Naar(double nu,double doel,double stap) { return nu<doel?std::min(doel,nu+stap):std::max(doel,nu-stap); }
double Meng_(double a,double b,double t) { return a+(b-a)*t; }
constexpr double BolVloer=1.22;            // the middle of the glass ball above its floor (delta.py)
double Zacht(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
}

// In the order of Leven::Greep.
constexpr const char* GreepNaam[]={"klaphendel_a","klaphendel_b","boogbel_a","boogbel_b","wadbel_a","wadbel_b","schelpbel","rivierhendel_0","rivierhendel_1","rivierhendel_2","rivierhendel_3","rivierhendel_4"};
void Leven::Begin() { const Plan& p=Overgangen(); los=p.los; geval.clear(); tijd=0.; stand=Toestand{}; muur0=-1; liftnr[0]=liftnr[1]=bolnr[0]=bolnr[1]=-2; bezet=false;
    anderen.clear(); verteld.clear(); for(int i=0;i<Grepen;i++) { aan[i]=vandaar[i]=false; for(const Spot3& d:p.doe) if(!std::strcmp(d.id,GreepNaam[i])) greep[i]={d.x,d.y,d.z}; } }
// The clock that everybody shares when they play together; alone the one of the game.
template<class G> static double Klok(const G& game) { if constexpr(requires { game.words.on; game.words.clock; }) return game.words.on?game.words.clock:game.time; else return game.time; }

void Leven::Stap(Game& game,double dt)
{
    geval.clear(); if(los.empty()) return; tijd+=dt;
    for(int i=0;i<Grepen;i++) { aan[i]=vandaar[i]; vandaar[i]=false; if(game.used>=0 && !std::strcmp(game.spots[size_t(game.used)].id,GreepNaam[i])) { aan[i]=true; if(verteld.size()<32) verteld.push_back(i); } }
    Fjord(game,dt); Eilandjes(game,dt); Palmen(game,dt); Onderdoor(game,dt); Delta(game,dt); Bergen(game,dt); Racen(game,dt); Stranden(game,dt); Rivieren(game,dt); Ogen(game,dt); Wadden(game,dt);
}

// Which chute of the game is this one of the plan? They were put in in one row (Zet).
int Leven::Lift(const Game& game,const char* id) const { for(size_t i=0;i<game.chutes.size();i++) if(!std::strcmp(game.chutes[i].id,id)) return int(i); return -1; }

void Leven::Fjord(Game& game,double dt)
{
    const Plan& p=Overgangen(); const Manden& m=p.manden; if(m.los[0]<0) return;
    const Pose& ik=game.fleet[Foot]; const bool opvoet=game.active==Foot;
    if(liftnr[0]==-2) for(int i=0;i<2;i++) liftnr[i]=Lift(game,i?"fjordmand_b":"fjordmand_a");
    // stand.mand: how high the first basket hangs, 0 down and 1 up. The second is always at the other end of the rope.
    int zit=-1; for(int i=0;i<2;i++) if(game.riding>=0 && game.riding==liftnr[i]) zit=i;
    double doel=stand.mand,snel=0.;
    // A friend who rides in one: it hangs under HIS feet.
    int met=zit; double voet=ik.z; if(zit<0) for(const Ander& a:anderen) for(int i=0;i<2 && met<0;i++) { const double h=i?1.-stand.mand:stand.mand,z=m.onder+(m.boven[i]-m.onder)*h; if(std::hypot(a.x-m.x[i],a.y-m.y[i])<1.15 && std::abs(a.z-z)<1.5 && a.z>m.onder+.25 && a.z<m.boven[i]-.25) { met=i; voet=a.z; } }
    if(met>=0) {
        const double h=std::clamp((voet-m.onder)/(m.boven[met]-m.onder),0.,1.); const double was=stand.mand; stand.mand=met?1.-h:h; stand.mandGang=dt>0.?(stand.mand-was)/dt:0.;
    } else {
        // Empty baskets come to where he is: he never steps into thin air.
        double best=opvoet?34.*34.:0.;
        if(opvoet) for(int i=0;i<2;i++) for(int e=0;e<2;e++) {
            const double dz=ik.z-(e?m.boven[i]:m.onder); if(std::abs(dz)>9.) continue;
            const double d=(ik.x-m.x[i])*(ik.x-m.x[i])+(ik.y-m.y[i])*(ik.y-m.y[i]); if(d<best) { best=d; doel=(i==0)==(e==1)?1.:0.; }
        }
        const double ver=std::abs(doel-stand.mand); snel=std::min(.34,.03+ver*1.6); const double was=stand.mand; stand.mand=Naar(stand.mand,doel,snel*dt); stand.mandGang=dt>0.?(stand.mand-was)/dt:0.;
    }
    // The rope creaks, a basket that stops swings out a little.
    stand.mandZwaai+=(stand.mandGang*2.-stand.mandZwaai*9.-stand.mandSlinger*1.1)*dt; stand.mandSlinger+=stand.mandZwaai*dt;
    if((stand.mandRatel-=std::abs(stand.mandGang)*dt*46.)<0. && std::abs(stand.mandGang)>.004) { stand.mandRatel=1.6; geval.push_back({Gebeurt::Ratel,ik.x,ik.y,ik.z,.5}); }
    for(int i=0;i<2;i++) {
        const double h=i?1.-stand.mand:stand.mand; Los& q=los[size_t(m.los[i])]; q.z=(zit==i?ik.z:m.onder+(m.boven[i]-m.onder)*h)-.08;
        const double w=std::sin(tijd*1.1+i*2.)*.8*h*(1.-h)*4.+(zit==i?0.:stand.mandSlinger*30.); q.roll=w; q.pitch=std::cos(tijd*.83+i)*.6*h*(1.-h)*4.;
        Los& t=los[size_t(m.touw[i])]; t.lz=std::max(.05,t.pz-(q.z+3.1));
    }
    // The golden ships turn with the wind.
    for(Los& q:los) if(!std::strcmp(q.mesh,"Windschip")) q.yaw=205.+16.*std::sin(tijd*.21+q.px)+7.*std::sin(tijd*.67+q.py);
    // The goat eats, looks up when he comes near, and says something when he honks.
    for(Los& q:los) if(!std::strcmp(q.mesh,"Geit")) {
        const Pose& hij=game.fleet[game.active]; const double d=std::hypot(hij.x-q.x,hij.y-q.y); const bool kijkt=d<42.;
        q.pitch=Naar(q.pitch,kijkt?9.:-7.+3.*std::sin(tijd*3.1),40.*dt);
        const double naar=kijkt?std::atan2(hij.y-q.y,hij.x-q.x)*57.29578:q.pyaw+30.*std::sin(tijd*.13); double w=std::remainder(naar-q.yaw,360.); q.yaw+=std::clamp(w,-70.*dt,70.*dt);
        if(kijkt && game.sound==Cue::Horn && stand.geit<=0.) { stand.geit=2.; geval.push_back({Gebeurt::Blaas,q.x,q.y,q.z,1.,3}); }
        stand.geit=std::max(0.,stand.geit-dt); q.z=q.pz+.22*Zacht(std::sin(std::min(1.,stand.geit)*3.14159));
    }
}
// Every figure looks at him, blinks, and never turns its eyes inside out.
void Leven::Ogen(const Game& game,double dt)
{
    const Plan& p=Overgangen(); const Pose& hij=game.fleet[game.active]; stand.knipper.resize(p.kijk.size(),0.);
    for(size_t n=0;n<p.kijk.size();n++) {
        const Kijk& k=p.kijk[n]; const Los& rust=los[size_t(k.oog[0])]; if(k.ouder<0 && std::hypot(rust.px-hij.x,rust.py-hij.y)>320.) continue;
        if(k.ouder>=0 && std::hypot(los[size_t(k.ouder)].x-hij.x,los[size_t(k.ouder)].y-hij.y)>320.) continue;
        double& t=stand.knipper[n]; t-=dt; if(t<-.24) t=1.6+std::fmod(tijd*7.13+double(n)*1.7,4.2); double dicht=t<0.?std::sin(-t/.24*3.14159):0.; for(size_t r=0;r<p.rivier.size() && r<stand.vloot.size();r++) if(p.rivier[r].kijk==int(n)) dicht=std::max(dicht,std::min(1.,stand.vloot[r].hap*3.));
        for(int i=0;i<2;i++) {
            Los &o=los[size_t(k.oog[i])],&l=los[size_t(k.lid[i])]; double vooruit=o.pyaw,neer=0.;
            if(k.ouder>=0) {
                const Los& h=los[size_t(k.ouder)]; const double a=h.yaw/57.29578,b=h.pitch/57.29578,x=k.plek[i].x*std::cos(b)-k.plek[i].z*std::sin(b),z=k.plek[i].x*std::sin(b)+k.plek[i].z*std::cos(b),y=k.plek[i].y;
                o.x=h.x+std::cos(a)*x-std::sin(a)*y; o.y=h.y+std::sin(a)*x+std::cos(a)*y; o.z=h.z+z; vooruit=h.yaw+(i?26.:-26.); neer=h.pitch;
            }
            const double dx=hij.x-o.x,dy=hij.y-o.y,dz=hij.z+1.1-o.z,ver=std::hypot(dx,dy); double w=std::remainder(std::atan2(dy,dx)*57.29578-vooruit,360.),h=std::atan2(dz,ver)*57.29578;
            if(ver>k.bereik || std::abs(w)>105.) { w=12.*std::sin(tijd*.4+double(n)); h=-4.; }
            w=std::clamp(w,-48.,48.); h=std::clamp(h,-42.,32.);
            // They jump from one thing to the next as eyes do, but not in one frame.
            const double snel=std::min(1.,dt*11.); o.yaw+=std::remainder(vooruit+w-o.yaw,360.)*snel; o.pitch+=(neer+h-o.pitch)*snel;
            l.x=o.x; l.y=o.y; l.z=o.z; l.yaw=vooruit+w*.4; l.pitch=neer+6.+h*.45-84.*(int(n)==p.tunnels.trolkijk?std::max(dicht,1.-Zacht(stand.wakker*2.)):dicht);
        }
    }
}

// The animals in the river. He floats in at the mouth: it shuts its eyes and swallows; he comes out under the tail, with a burp. The lever sends five
// swimmers down, through the animal and to the flags; every time somebody else wins.
void Leven::Rivieren(Game& game,double dt)
{
    const Plan& p=Overgangen(); const Pose& hij=game.fleet[game.active]; stand.vloot.resize(p.rivier.size());
    for(size_t r=0;r<p.rivier.size();r++) {
        const Rivier& v=p.rivier[r]; auto& t=stand.vloot[r]; const auto &K=v.pad[size_t(v.kop)],&E=v.pad[size_t(v.eind)]; const bool trok=v.greep<5 && aan[RivierA+v.greep];
        t.trek+=dt; t.hap=std::max(0.,t.hap-dt); if(std::hypot(K.x-hij.x,K.y-hij.y)>420. && !trok) { t.hij=-1.; continue; }
        const auto Punt=[&](double s,double zij) { s=std::clamp(s,0.,double(v.pad.size())-1.001); const size_t i=size_t(s); const double u=s-double(i); const auto &a=v.pad[i],&b=v.pad[i+1]; Rivier::Punt q{Meng_(a.x,b.x,u),Meng_(a.y,b.y,u),Meng_(a.z,b.z,u),a.yaw+std::remainder(b.yaw-a.yaw,360.)*u,Meng_(a.half,b.half,u)}; const double k=q.yaw/57.29578; q.x-=std::sin(k)*zij; q.y+=std::cos(k)*zij; return q; };
        // ---- Is he in it himself? On the water, inside the way through.
        double best=1.e18; size_t bij=0; for(size_t i=0;i<v.pad.size();i++) { const double d=(v.pad[i].x-hij.x)*(v.pad[i].x-hij.x)+(v.pad[i].y-hij.y)*(v.pad[i].y-hij.y); if(d<best) { best=d; bij=i; } }
        const bool nat=std::sqrt(best)<v.pad[bij].half+1.5 && std::abs(hij.z-v.pad[bij].z)<2.2; const double was=t.hij; t.hij=nat?double(bij):-1.;
        if(nat && was>=0.) {
            if(was<v.kop && t.hij>=v.kop && t.hij<v.kop+6.) { t.hap=1.1; geval.push_back({Gebeurt::Hap,K.x,K.y,K.z+2.,1.,v.soort}); }
            if(was<v.staart && t.hij>=v.staart && t.hij<v.staart+6.) { const auto q=Punt(v.staart,0.); geval.push_back({Gebeurt::Boer,q.x,q.y,q.z+1.,1.,v.soort}); geval.push_back({Gebeurt::Schuim,q.x,q.y,q.z+.2,.8}); }
        }
        // ---- The lever. While they race it only rattles.
        if(trok) { const Waypoint& g=greep[RivierA+v.greep]; t.trek=0.; geval.push_back({Gebeurt::Klap,g.x,g.y,g.z,.4}); if(t.klok<0.) { t.klok=0.; t.eerst=-1; t.feest=0.; for(double& s:t.s) s=0.; geval.push_back({Gebeurt::Rinkel,K.x,K.y,K.z+3.,1.,1}); } }
        if(v.arm>=0) { Los& a=los[size_t(v.arm)]; a.pitch=a.ppitch+(t.trek<.9?62.*std::sin(std::min(1.,t.trek/.9)*3.14159):0.); }
        const double beurt=double((t.keer+int(r)*3)%7); bool allen=true; if(t.klok>=0.) t.klok+=dt; if(t.eerst>=0) t.feest+=dt;
        for(int i=0;i<5;i++) {
            Los& q=los[size_t(v.zwem[i])]; const double rust=1.+(i%2)*2.,baan=(i-2)/2.; double s=rust+t.s[i],op=.05*std::sin(tijd*1.7+i*1.3),draait=14.*std::sin(tijd*.7+i*2.1),kantel=5.*std::sin(tijd*1.3+i*1.9); q.weg=false;
            if(t.klok>.7+i*.05) {      // each has its own ups and downs, so that the first keeps changing; the river does the rest
                const double g=3.3+.75*std::sin(t.klok*(.41+.07*i)+i*2.3+beurt)+.55*std::sin(t.klok*(1.03-.09*i)+i*1.1+beurt*2.); if(s<v.eind+2.5+i*.8) { t.s[i]+=g*dt; allen=false; } s=rust+t.s[i]; draait=26.*std::sin(tijd*1.4+i*2.1); kantel=9.*std::sin(tijd*2.3+i*1.9);
                if(t.eerst<0 && s>=v.eind) { t.eerst=i; t.keer++; geval.push_back({Gebeurt::Juich,E.x,E.y,E.z+2.,1.}); geval.push_back({Gebeurt::Tover,E.x,E.y,E.z+2.5,1.}); geval.push_back({Gebeurt::Kwaak,E.x,E.y,E.z+1.,1.,i}); }
            }
            // The one who was first jumps for joy; when all have come in they dive, and come up again where they started.
            if(t.eerst==i && t.feest<9.) { op+=1.15*std::abs(std::sin(t.feest*3.3)); draait+=t.feest*220.; if(std::fmod(t.feest*3.3,3.14159)<dt*3.3) geval.push_back({Gebeurt::Schuim,q.x,q.y,q.z,.5}); }
            const double duik=t.eerst>=0?t.feest-9.-i*.25:-1.; if(duik>0.) { op-=1.8*std::min(1.,duik*1.6); if(duik-dt<=0.) geval.push_back({Gebeurt::Plons,q.x,q.y,q.z,.5}); q.weg=duik>.7; }
            // They make room for who floats by.
            const auto m=Punt(s,0.); const double ruim=m.half-1.; double zij=baan*ruim; const double k=m.yaw/57.29578,dx=hij.x-m.x,dy=hij.y-m.y,langs=std::abs(std::cos(k)*dx+std::sin(k)*dy),hz=-std::sin(k)*dx+std::cos(k)*dy;
            const double wijk=nat && langs<4.5 && std::abs(hz-zij)<1.9?(zij>=hz?1.9:-1.9)-(zij-hz):0.; t.opzij[i]+=(wijk-t.opzij[i])*std::min(1.,dt*2.5); zij=std::clamp(zij+t.opzij[i],-m.half-.4,m.half+.4);
            const auto w=Punt(s,zij); q.x=w.x; q.y=w.y; q.z=w.z+op; q.yaw=w.yaw+draait; q.pitch=kantel; q.roll=.6*kantel*std::sin(tijd+i);
        }
        if(t.klok>=0. && t.eerst>=0 && allen && t.feest>11.5) { t.klok=-1.; t.eerst=-1; t.feest=0.; for(double& s:t.s) s=0.; geval.push_back({Gebeurt::Plons,v.pad[2].x,v.pad[2].y,v.pad[2].z,.6}); }
    }
}

void Leven::Eilandjes(Game& game,double dt)
{
    const Plan& p=Overgangen(); const Pose& hij=game.fleet[game.active]; const bool toet=game.sound==Cue::Horn;
    if(hij.x<1900. || hij.x>4000. || hij.y<700. || hij.y>2900.) return;
    const auto ver=[&](const Los& q) { return std::hypot(q.x-hij.x,q.y-hij.y); };
    // ---- The pearl glows when he comes, and sings when he drives under it or rings its bell.
    if(p.parel>=0) {
        Los& q=los[size_t(p.parel)]; const double d=ver(q); const bool bel=aan[ParelBel];
        if((d<9. && stand.parelWas>=9.) || bel) { stand.parel=1.; geval.push_back({Gebeurt::Parel,q.x,q.y,q.z,1.,0}); }
        stand.parelWas=d;
        stand.parel=std::max(0.,stand.parel-dt*.32); const double op=Zacht(stand.parel); q.z=q.pz+.10*std::sin(tijd*1.3)+1.5*op; q.yaw=q.pyaw+tijd*14.; q.maat=1.+.06*op*std::sin(tijd*17.);
        q.gloed=float(std::clamp((70.-d)/60.,0.,1.)*(.35+.15*std::sin(tijd*2.2))+1.1*op);
    }
    // ---- The crab snaps with its thumbs when he honks, and once when he drives in between.
    if(p.duim[0]>=0) {
        Los &a=los[size_t(p.duim[0])],&c=los[size_t(p.duim[1])]; const double d=std::hypot((a.x+c.x)*.5-hij.x,(a.y+c.y)*.5-hij.y);
        if((toet && d<110. && stand.klapTijd>1.3) || (d<16. && stand.klapWas>=16.)) stand.klapTijd=0.;
        stand.klapWas=d; const double was=stand.klapTijd; stand.klapTijd+=dt;
        for(int i=0;i<2;i++) {
            double open=20.+5.*std::sin(tijd*.9+i*1.4); const double t=stand.klapTijd-i*.17;
            if(t>0. && t<1.05) { const double f=std::fmod(t,.35)/.35; open=f<.3?Meng_(26.,0.,Zacht(f/.3)):Meng_(0.,26.,Zacht((f-.3)/.7)); if(std::fmod(was-i*.17+7.,.35)/.35<.3 && f>=.3 && was-i*.17>0.) geval.push_back({Gebeurt::Knip,los[size_t(p.duim[i])].x,los[size_t(p.duim[i])].y,los[size_t(p.duim[i])].z,1.,i}); }
            los[size_t(p.duim[i])].pitch=-open;
        }
    }
    // ---- The starfish waves.
    if(p.zwaai>=0) { Los& q=los[size_t(p.zwaai)]; const double dicht=ver(q)<130.?1.:0.; stand.zwaai=Naar(stand.zwaai,dicht,dt*.9); if(toet && dicht>0.) stand.zwaaiSnel=1.;
        stand.zwaaiSnel=std::max(0.,stand.zwaaiSnel-dt*.4);
        stand.zwaaiHoek+=dt*(1.4+4.8*stand.zwaai+4.*stand.zwaaiSnel); q.roll=(3.+15.*Zacht(stand.zwaai))*std::sin(stand.zwaaiHoek)-4.*stand.zwaai; }
    // ---- The great jellyfish floats and breathes.
    if(p.ballon>=0) {
        Los& q=los[size_t(p.ballon)]; q.x=q.px+.55*std::sin(tijd*.41); q.y=q.py+.6*std::sin(tijd*.33+1.); q.maat=1.+.05*std::sin(tijd*1.15); q.z=q.pz+.45*std::sin(tijd*.57)+.30*std::sin(tijd*1.15-1.2); q.pitch=3.*std::sin(tijd*.41+.6); q.roll=3.*std::sin(tijd*.33); q.gloed=toet && ver(q)<120.?1.f:float(Naar(q.gloed,0.,dt*.5));
        const double c=std::cos(q.yaw/57.29578),s=std::sin(q.yaw/57.29578);
        for(size_t i=0;i<p.touwen.size();i++) { const Touwtje& t=p.touwen[i]; Los& r=los[size_t(p.touwlos[i])]; const Waypoint e{q.x+c*t.aan.x-s*t.aan.y,q.y+s*t.aan.x+c*t.aan.y,q.z+t.aan.z}; const double dx=e.x-t.vast.x,dy=e.y-t.vast.y,dz=e.z-t.vast.z,vlak=std::hypot(dx,dy);
            r.x=(e.x+t.vast.x)*.5; r.y=(e.y+t.vast.y)*.5; r.z=(e.z+t.vast.z)*.5; r.yaw=std::atan2(dy,dx)*57.29578; r.pitch=std::atan2(dz,vlak)*57.29578; r.lx=std::sqrt(vlak*vlak+dz*dz); }
    }
    // ---- The turtle swims on the spot and turns its head to him.
    if(p.schildpad.kop>=0) {
        const Schildpad& d=p.schildpad; Los& k=los[size_t(d.kop)]; const double a=std::hypot(hij.x-d.x,hij.y-d.y); double w=std::remainder(std::atan2(hij.y-k.y,hij.x-k.x)*57.29578-d.yaw,360.);
        if(a>150. || std::abs(w)>120.) w=16.*std::sin(tijd*.23);
        w=std::clamp(w,-58.,58.); stand.kop+=(w-stand.kop)*std::min(1.,dt*1.3); k.yaw=k.pyaw+stand.kop; k.pitch=3.*std::sin(tijd*.5)-(a<30.?4.:0.); k.z=k.pz+.18*std::sin(tijd*.7);
        for(int i=0;i<4;i++) { Los& v=los[size_t(d.vin[i])]; const double zij=i%2?1.:-1.,f=tijd*(i<2?.95:1.2)+(i<2?0.:1.7)+(i%2?.35:0.); v.roll=zij*(i<2?13.:9.)*std::sin(f); v.yaw=v.pyaw+zij*(i<2?15.:11.)*std::cos(f); }
    }
    // ---- Dolphins that race along with him: one leaps in front of him, then another on the other side.
    if(const Lijn* l=p.Van("De Dolfijnenbrug"); l && p.dolfijn[0]>=0) {
        double s=0.,zij=0.; const bool op=l->Waar(hij.x,hij.y,s,zij) && std::abs(zij)<45. && s>-60. && s<l->L+60.; stand.rust-=dt;
        const double k=l->Koers(std::clamp(s,0.,l->L))/57.29578,gang=hij.speed*std::cos(hij.yaw-k),snel=std::max(9.,std::abs(gang)*.92),kant=gang<-1.?-1.:1.;
        if(op && stand.rust<=0.) for(int i=0;i<4;i++) if(stand.duik[i]>2.2) {
            const double vooruit=s+kant*(std::abs(gang)*1.2+16.); if(vooruit<14. || vooruit>l->L-14.) break;
            stand.duik[i]=0.; stand.duikS[i]=vooruit-kant*snel*.2; stand.duikZij[i]=(stand.beurt%2?1.:-1.)*(l->rand+3.4+stand.beurt%3); stand.duikGang[i]=kant*snel; stand.beurt++; stand.rust=std::abs(gang)>6.?.62:2.4; break; }
        for(int i=0;i<4;i++) {
            Los& q=los[size_t(p.dolfijn[i])]; double& t=stand.duik[i]; const double was=t; if(t<9.) t+=dt; constexpr double T=1.9,Top=13.2,Onder=-2.2; q.weg=t>T; if(q.weg) continue;
            const double u=t/T,h=Onder+4.*Top*u*(1.-u),vz=4.*Top*(1.-2.*u)/T; stand.duikS[i]+=stand.duikGang[i]*dt; const Waypoint w=l->Op(stand.duikS[i],stand.duikZij[i]); q.x=w.x; q.y=w.y; q.z=h; q.yaw=l->Koers(stand.duikS[i])+(stand.duikGang[i]<0.?180.:0.); q.pitch=std::atan2(vz,std::abs(stand.duikGang[i])+4.)*57.29578; q.roll=10.*std::sin(u*6.283)*(stand.duikZij[i]>0.?1.:-1.);
            const double hw=Onder+4.*Top*(was/T)*(1.-was/T); if((hw<0.)!=(h<0.)) geval.push_back({Gebeurt::Plons,q.x,q.y,0.,1.}); }
    }
    // ---- Counting down: every gate lights up when he drives through it. All five in a row: fireworks from the last one.
    if(const Lijn* l=p.Van("De Raketbrug"); l && p.cijfer[0]>=0) {
        double s=0.,zij=0.; const bool op=l->Waar(hij.x,hij.y,s,zij) && std::abs(zij)<l->rand+1.; stand.weer=std::max(0.,stand.weer-dt); if(stand.weer<=0.) stand.geteld=0;
        for(int i=0;i<5;i++) {
            const double g=l->L*(.10+.18*i); Los& q=los[size_t(p.cijfer[i])];
            if(op && stand.telS<g && s>=g && s-stand.telS<20.) { stand.geteld=stand.geteld==i?i+1:i==0?1:0; stand.weer=14.; q.gloed=1.6f; geval.push_back({Gebeurt::Tel,q.x,q.y,q.z,1.,5-i}); if(stand.geteld==5) { geval.push_back({Gebeurt::Fontein,q.x,q.y,q.z-2.,1.}); stand.geteld=0; } }
            else if(op && stand.telS>g && s<=g && stand.telS-s<20.) { q.gloed=1.2f; geval.push_back({Gebeurt::Piep,q.x,q.y,q.z,1.,5-i}); }
            q.gloed=std::max(op?.25f:0.f,q.gloed-float(dt*.45)); }
        if(op) stand.telS=s; else stand.telS=s<l->L*.5?-1.:l->L+1.;
    }
}

// The parrot of the Palmenbrug, and the drawbridge. A tall ship waits beside the road and sounds its horn. Whoever pulls a lever: the lights flash, the barriers come down, his leaf goes up
// and the other one follows. Two levers at once: both go up together, and everybody cheers. It never opens while somebody stands on it.
void Leven::Palmen(Game& game,double dt)
{
    const Plan& p=Overgangen(); auto& t=stand; const Pose& hij=game.fleet[game.active];
    // ---- The parrot: it says after what it hears, flaps and nods.
    if(p.papegaai.kop>=0) {
        const Papegaai& a=p.papegaai; Los& kop=los[size_t(a.kop)]; const double d=std::hypot(hij.x-a.x,hij.y-a.y); double w=std::remainder(std::atan2(hij.y-kop.y,hij.x-kop.x)*57.29578-kop.pyaw,360.); if(d>140.) w=22.*std::sin(tijd*.31);
        if(d<130. && game.sound==Cue::Horn && t.praat<0.) t.praat=.75;
        if(t.praat>=0.) { const double was=t.praat; t.praat-=dt; if(was>=0. && t.praat<0.) { t.praat=-1.; t.kleppen=1.5; t.napraat=.32; geval.push_back({Gebeurt::Koer,kop.x,kop.y,kop.z,1.,0}); } }
        if(t.napraat>0. && (t.napraat-=dt)<=0.) geval.push_back({Gebeurt::Koer,kop.x,kop.y,kop.z,1.,1});
        t.kleppen=std::max(0.,t.kleppen-dt); const double op=Zacht(std::min(1.,t.kleppen*2.2)); w=std::clamp(w,-150.,150.); kop.yaw+=std::remainder(kop.pyaw+w-kop.yaw,360.)*std::min(1.,dt*3.2);
        const double laag=std::clamp((26.-d)/18.,0.,1.); kop.pitch=-24.*laag+4.*std::sin(tijd*.9)+op*14.*std::sin(tijd*21.); kop.roll=9.*std::sin(tijd*.43)*(1.-op); kop.z=kop.pz+.05*std::sin(tijd*.9)+.10*op*std::sin(tijd*21.);
        for(int i=0;i<2;i++) { Los& v=los[size_t(a.vleugel[i])]; const double z=i?1.:-1.; v.roll=z*(-(3.+2.*std::sin(tijd*.8))-op*(52.+34.*std::sin(tijd*17.))); v.yaw=v.pyaw+z*op*16.; }
    }
    // ---- From here the drawbridge.
    const Klapbrug& k=p.klapbrug; if(!k.aan) return;
    const Lijn* l=&p.lijn[size_t(k.lijn)]; const Waypoint m=l->Op(k.s); if(std::hypot(hij.x-m.x,hij.y-m.y)>1500. && t.fase==0 && !aan[KlapA] && !aan[KlapB]) return;
    if(muur0<0) { const Block& a=p.muur.front(); for(size_t i=0;i<game.walls.size() && muur0<0;i++) if(game.walls[i].x==a.x && game.walls[i].y==a.y && game.walls[i].halfX==a.halfX) muur0=int(i); }
    const auto muur=[&](int n,double laag,double hoog) { if(muur0<0 || n<0) return; const size_t i=size_t(muur0+n); if(i<game.walls.size()) { game.walls[i].low=laag; game.walls[i].top=hoog; } };
    // ---- Pulling.
    bool samen=false;
    for(int i=0;i<2;i++) { t.hendel[i]+=dt; if(aan[KlapA+i]) { const Waypoint& g=greep[KlapA+i]; t.hendel[i]=0.; geval.push_back({Gebeurt::Klap,g.x,g.y,g.z,.4}); if(t.hendel[1-i]<3.) samen=true; if(t.fase==0) { t.fase=1; t.faseTijd=0.; } } }
    if(samen && t.fase<=3) geval.push_back({Gebeurt::Juich,m.x,m.y,m.z+2.,1.});
    // ---- Its course.
    const auto Erop=[&](const Pose& q,double ver) { double s=0.,zij=0.; return l->Waar(q.x,q.y,s,zij) && std::abs(s-k.s)<ver && std::abs(zij)<l->rand+1. && q.z>l->Boven(k.s)-2. && q.z<l->Boven(k.s)+9.; };
    const bool erop=bezet || Erop(hij,k.open+1.2) || Erop(game.fleet[Foot],k.open+1.2); const double wasTijd=t.faseTijd; t.faseTijd+=dt; const double half=k.langs*.5;
    // Whoever comes down out of the air into the open gap is caught: the leaves come down fast, as soon as the ship is not (nearly) between them.
    const auto InGat=[&](const Pose& q) { double s=0.,zij=0.; return l->Waar(q.x,q.y,s,zij) && std::abs(s-k.s)<k.open-.4 && std::abs(zij)<l->rand && q.z>l->Boven(k.s)-1. && q.z<l->Boven(k.s)+9.; };
    t.vang=InGat(hij) || InGat(game.fleet[Foot])?t.vang+dt:0.; const double voorbij=t.kant*(t.opGeul-half); const bool vangt=t.vang>.2 && (k.schip<0 || voorbij<-31. || voorbij>15.);
    if((t.fase==2 || t.fase==3) && vangt) { t.fase=4; t.faseTijd=0.; geval.push_back({Gebeurt::Krak,m.x,m.y,m.z,1.,1}); }
    if(t.fase>0 && t.fase<5 && std::floor(wasTijd*1.9)!=std::floor(t.faseTijd*1.9) && (t.fase!=3 || t.faseTijd<2.)) geval.push_back({Gebeurt::Rinkel,m.x,m.y,m.z+2.,.8,int(std::floor(t.faseTijd*1.9))%2});
    switch(t.fase) {
    case 1: // the lights first, then the barriers; it waits until the bridge is empty
        if(t.faseTijd>1.4) t.boom=Naar(t.boom,1.,dt*.45);
        if(t.boom>=1. && !erop) { t.fase=2; t.faseTijd=0.; geval.push_back({Gebeurt::Krak,m.x,m.y,m.z,1.,1}); }
        else if(t.faseTijd>26.) { t.fase=5; t.faseTijd=0.; }
        break;
    case 2: {
        const bool een=t.hendel[0]<t.hendel[1]; const double wacht=t.hendel[0]<60. && t.hendel[1]<60. && std::abs(t.hendel[0]-t.hendel[1])<8.?0.:2.6;
        for(int i=0;i<2;i++) if((i==0)==een || t.faseTijd>wacht) { const double was=t.hef[i]; t.hef[i]=Naar(t.hef[i],1.,dt*.24*(.25+.75*std::min(1.,std::min(t.hef[i]*5.+.1,(1.-t.hef[i])*5.+.1)))); if(was<1. && t.hef[i]>=1.) geval.push_back({Gebeurt::Klap,m.x,m.y,m.z+4.,.8}); }
        if(t.hef[0]>=1. && t.hef[1]>=1.) { t.fase=3; t.faseTijd=0.; geval.push_back({Gebeurt::Hoorn,los[size_t(std::max(0,k.schip))].x,los[size_t(std::max(0,k.schip))].y,3.,1.}); }
        break; }
    case 3: // open, until the ship is through
        if(t.faseTijd>6. && (k.schip<0 || (t.kant>0?t.opGeul>half+19.:t.opGeul<half-19.) || t.faseTijd>70.)) { t.fase=4; t.faseTijd=0.; geval.push_back({Gebeurt::Krak,m.x,m.y,m.z,1.,1}); }
        break;
    case 4:
        for(int i=0;i<2;i++) t.hef[i]=Naar(t.hef[i],0.,dt*(t.vang>0.?.75:.24)*(.25+.75*std::min(1.,std::min(t.hef[i]*5.+.1,(1.-t.hef[i])*5.+.1))));
        if(t.hef[0]<=0. && t.hef[1]<=0.) { t.fase=5; t.faseTijd=0.; geval.push_back({Gebeurt::Klap,m.x,m.y,m.z,1.}); }
        break;
    case 5: t.boom=Naar(t.boom,0.,dt*.5); if(t.boom<=0.) { t.fase=0; t.faseTijd=0.; } break;
    default: break;
    }
    // ---- What one sees of it, and what stops him there.
    const double dek=m.z; { const bool los_=std::min(t.hef[0],t.hef[1])>.3; for(int i=0;i<k.randen;i++) { const Block& r=p.muur[size_t(k.muurRand+i)]; muur(k.muurRand+i,los_?-1000.:r.low,los_?-999.:r.top); } }
    for(int i=0;i<2;i++) {
        Los& q=los[size_t(k.klap[i])]; q.pitch=q.ppitch+76.*t.hef[i];
        muur(k.muurKlap[i],t.hef[i]>.02?dek-1.:-1000.,t.hef[i]>.02?dek+1.2+6.*t.hef[i]:-999.); muur(k.muurBoom[i],t.boom>.6?dek-1.5:-1000.,t.boom>.6?dek+1.25:-999.);
        Los& arm=los[size_t(k.arm[i])]; const double om=t.fase>0 && t.fase<4 && (t.hendel[i]<t.faseTijd+30.)?1.:0.; arm.pitch=Naar(arm.pitch,om>0.?32.:-32.,170.*dt); arm.gloed=t.fase==0 && k.schip>=0?float(.35+.35*std::sin(tijd*3.2)):om>0.?.8f:.1f;
    }
    for(int i=0;i<4;i++) { Los& q=los[size_t(k.slag[i])]; q.roll=-(1.-Zacht(t.boom))*80.; q.gloed=t.fase>0?1.f:0.f; Los& r=los[size_t(k.licht[i])]; r.gloed=t.fase>0 && t.fase<6?(std::fmod(tijd*1.9+i%2*.5,1.)<.5?1.5f:.05f):0.f; }
    // ---- The ship: it lies waiting, sails through when the bridge is open, turns round out there and comes back to wait on that side.
    if(k.schip>=0) {
        constexpr double Wacht=33.; const auto Plaats=[&](double u) { const double i=std::clamp(u/k.langs,0.,1.)*double(k.geul.size()-1); const size_t a=std::min(size_t(i),k.geul.size()-2); const double f=i-double(a); return Waypoint{Meng_(k.geul[a].x,k.geul[a+1].x,f),Meng_(k.geul[a].y,k.geul[a+1].y,f),0.}; };
        if(t.keer==0 && t.opGeul==0.) { t.opGeul=half-Wacht; t.kant=1; }                     // kant: which way it wants to go through
        double wil=0.; const double plek=half-t.kant*Wacht,eind=t.kant>0?k.langs-14.:14.;
        const Waypoint nu=Plaats(t.opGeul); const double koers=std::atan2(hij.y-nu.y,hij.x-nu.x),eigen=std::atan2(Plaats(t.opGeul+3.).y-Plaats(t.opGeul-3.).y,Plaats(t.opGeul+3.).x-Plaats(t.opGeul-3.).x)+(t.kant<0?3.14159265:0.);
        const double af=std::hypot(hij.x-nu.x,hij.y-nu.y); const bool inWeg=hij.z<3.5 && af<27. && std::abs(std::remainder(koers-eigen,6.2831853))<.5;
        if(t.keer==0) { if(t.fase==3 || (t.kant>0?t.opGeul>half-Wacht+2.:t.opGeul<half+Wacht-2.)) wil=5.2; const double over=std::abs(eind-t.opGeul); wil=std::min(wil,.4+over*.35); if(over<1.) { t.keer=1; t.faseTijd+=0.; } }
        if(inWeg) wil=0.;
        if(t.keer==0) t.vaart+=std::clamp(wil-t.vaart,-1.8*dt,.9*dt);
        if(t.keer==1) { t.vaart=0.; if((t.weerom+=dt/11.)>=1.) { t.weerom=0.; t.keer=2; t.kant=-t.kant; } }
        else if(t.keer==2) { const double over=std::abs(plek-t.opGeul); t.vaart+=std::clamp((inWeg?0.:std::min(3.2,.3+over*.3))-t.vaart,-1.8*dt,.8*dt); if(over<.6) { t.keer=0; t.vaart=0.; } }
        t.opGeul=std::clamp(t.opGeul+(t.kant>0?1.:-1.)*t.vaart*dt,1.,k.langs-1.);
        Los& q=los[size_t(k.schip)]; const Waypoint w=Plaats(t.opGeul),a=Plaats(t.opGeul-3.5),c=Plaats(t.opGeul+3.5); const double lijn=std::atan2(c.y-a.y,c.x-a.x)*57.29578+(t.kant<0?180.:0.);
        q.x=w.x; q.y=w.y; q.z=.30+.07*std::sin(tijd*.9); q.yaw=lijn+(t.keer==1?180.*Zacht(t.weerom):0.); q.roll=1.6*std::sin(tijd*.7); q.pitch=.9*std::sin(tijd*.9+1.);
        // It is solid where it is. While it turns round it keeps its walls: then nobody ends up inside.
        for(int i=0;i<k.schepen;i++) { const double u=(i+.5)*k.langs/k.schepen; const bool hier=std::abs(u-t.opGeul)<7.6; muur(k.muurSchip+i,hier?-1.6:-1000.,hier?2.6:-999.); }
        // It asks: a horn when he comes near, and again after a while.
        double s=0.,zij=0.; const bool bij=l->Waar(hij.x,hij.y,s,zij) && std::abs(s-k.s)<70. && std::abs(zij)<30.; if(bij && t.fase==0 && t.keer==0 && (t.toeter-=dt)<0.) { t.toeter=13.; geval.push_back({Gebeurt::Hoorn,q.x,q.y,3.,.8}); }
    }
}

// The tunnels: what lives in them.
void Leven::Onderdoor(Game& game,double dt)
{
    const Plan& p=Overgangen(); const Tunnels& q=p.tunnels; auto& t=stand; const Pose& hij=game.fleet[game.active]; const bool toet=game.sound==Cue::Horn;
    // ---- The troll sleeps. A horn, or somebody who stops, wakes him: he lifts his head, looks, grumbles and falls asleep again.
    if(q.trolkop>=0) if(const Lijn* l=p.Van("De Trollentunnel")) {
        Los& k=los[size_t(q.trolkop)]; const double d=std::hypot(k.x-hij.x,k.y-hij.y);
        if(d<130. && std::abs(hij.z-l->Boven(q.hal))<14.) {
            const double was=t.wakker; const bool wek=(toet && d<70.) || (d<24. && std::abs(hij.speed)<6.); if(wek) t.nieuws=9.; t.nieuws=std::max(0.,t.nieuws-dt); t.wakker=Naar(t.wakker,t.nieuws>0.?1.:0.,dt*(t.nieuws>0.?.8:.35));
            if(was<.3 && t.wakker>=.3 && t.nieuws>0.) geval.push_back({Gebeurt::Kreun,k.x,k.y,k.z,1.});
            const double op=Zacht(t.wakker),adem=std::sin(tijd*1.15); double w=std::clamp(std::remainder(std::atan2(hij.y-k.y,hij.x-k.x)*57.29578-k.pyaw,360.),-75.,75.);
            k.pitch=-21.*(1.-op)+2.2*adem; k.roll=11.*(1.-op); k.yaw+=std::remainder(k.pyaw+w*op-k.yaw,360.)*std::min(1.,dt*1.8); k.z=k.pz-.55*(1.-op)+.09*adem;
            if(op<.2 && (t.snurk-=dt)<0.) { t.snurk=5.46; geval.push_back({Gebeurt::Snurk,k.x,k.y,k.z,.8}); }
            if((t.vuur-=dt)<0.) { t.vuur=.11; geval.push_back({Gebeurt::Vuur,q.vuur.x,q.vuur.y,q.vuur.z,1.}); }
        }
    }
    // ---- The painted bird: it leaves its place when he drives in, flies along the wall just before him, and waits at the other end for the way back.
    if(q.vogel[0]>=0) if(const Lijn* l=p.Van("De Havikstunnel")) {
        double s=0.,zij=0.; const bool in=l->Waar(hij.x,hij.y,s,zij) && std::abs(zij)<9. && s>-60. && s<l->L+60. && std::abs(hij.z-l->Boven(s))<9.; const double H=l->weg->half+1.7;
        for(int i=0;i<2;i++) {
            const double kant=i?-1.:1.,begin=i?l->L-9.:9.,eind=i?9.:l->L-9.; double& v=t.vogel[i]; if(v==0.) v=begin;         // the left bird flies with who goes forward, the right one with who comes back
            const double gang=hij.speed*std::cos(hij.yaw-l->Koers(std::clamp(s,0.,l->L))/57.29578)*kant; const double doel=in && gang>1.?std::clamp(s+kant*(7.+.22*std::abs(gang)),std::min(begin,eind),std::max(begin,eind)):in && gang>-1.?v:begin;
            const double was=v,snel=in?std::max(9.,std::abs(gang)*1.7+4.):16.; v=Naar(v,doel,snel*dt); const double reis=std::abs(v-was)/std::max(1.e-6,dt); t.slag+=dt*(3.+std::min(11.,reis*.55))*.5; const int beeld=int(t.slag+i*3)%8;
            for(int f=0;f<8;f++) { Los& b=los[size_t(q.vogel[i]+f)]; b.weg=f!=beeld || !in; if(b.weg) continue; const Waypoint w=l->Op(v,(i?1.:-1.)*(H-.13),3.0+.45*std::sin(v*.11+i)+.12*std::sin(tijd*2.)); b.x=w.x; b.y=w.y; b.z=w.z; b.yaw=l->Koers(v)+(i?180.:0.); b.pitch=6.*std::cos(v*.11+i); b.maat=.92; }
        }
        for(int e=0;e<2;e++) if(q.havik[e]>=0) { Los& k=los[size_t(q.havik[e])]; const double d=std::hypot(k.x-hij.x,k.y-hij.y); if(d>260.) continue; double w=d<120.?std::remainder(std::atan2(hij.y-k.y,hij.x-k.x)*57.29578-k.pyaw,360.):28.*std::sin(tijd*.4+e); w=std::clamp(w,-70.,70.);
            // It looks as birds do: still, and then suddenly somewhere else.
            const double stil=std::floor(tijd*1.4+e*.5); k.yaw+=std::remainder(k.pyaw+w+9.*std::sin(stil*2.4)-k.yaw,360.)*std::min(1.,dt*9.); k.pitch=-std::clamp((90.-d)*.35,4.,24.)+4.*std::sin(stil*1.7); k.roll=7.*std::sin(stil*3.1); if(toet && d<90.) geval.push_back({Gebeurt::Lucht,k.x,k.y,k.z,1.}); }
    }
    // ---- Behind the glass: whales swim round and over him; a horn brings the great one to the window, and it sings.
    if(q.walvis[0]>=0) if(const Lijn* l=p.Van("De Walvistunnel")) {
        double s=0.,zij=0.; if(l->Waar(hij.x,hij.y,s,zij) && std::abs(zij)<12. && std::abs(s-q.zee)<150. && std::abs(hij.z-l->Boven(s))<12.) {
            const auto Op=[&](Los& w,double u,double v,double z,double u1,double v1,double z1) { const Waypoint a=l->Op(q.zee+u,v,z),c=l->Op(q.zee+u1,v1,z1); w.x=a.x; w.y=a.y; w.z=a.z; const double dx=c.x-a.x,dy=c.y-a.y,dz=c.z-a.z; w.yaw=std::atan2(dy,dx)*57.29578; w.pitch=std::atan2(dz,std::hypot(dx,dy))*57.29578; };
            // An eight on its side: along the one wall, over the tube, back along the other.
            const auto Acht=[](double a,double& u,double& v,double& z) { u=50.*std::sin(a); v=26.*std::sin(2.*a+.5); const double q2=v*v/289.; z=5.+7.6*std::exp(-q2*q2)+.7*std::sin(a*3.); };      // its belly three metres over the glass
            if(toet) { t.zang=0.; geval.push_back({Gebeurt::Zang,los[size_t(q.walvis[0])].x,los[size_t(q.walvis[0])].y,los[size_t(q.walvis[0])].z,1.}); }
            else if((t.zang+=dt)>24.) { t.zang=6.; geval.push_back({Gebeurt::Zang,los[size_t(q.walvis[2])].x,los[size_t(q.walvis[2])].y,los[size_t(q.walvis[2])].z,.5}); }
            for(int i=0;i<3;i++) { const double a=tijd*(i==1?.115:i?.085:.115)+(i==2?3.3:i==1?-.17:0.); double u,v,z,u1,v1,z1; Acht(a,u,v,z); Acht(a+.03,u1,v1,z1); if(i==1) { z+=4.4; z1+=4.4; } Los& w=los[size_t(q.walvis[i])]; Op(w,u,v,z,u1,v1,z1); w.roll=std::clamp(v*.9,-22.,22.)+4.*std::sin(tijd*.5+i); }
            for(int i=0;i<4;i++) { const double a=tijd*(.16+.03*i)*(i%2?-1.:1.)+i*1.7,r=17.5+3.*i,z=1.5+2.3*i+1.4*std::sin(tijd*.4+i); const double kant=i%2?1.:-1.; const auto P=[&](double b,double& u,double& v) { u=(34.-5.*i)*std::sin(b)+(i-1.5)*9.; v=kant*(r+4.5*std::cos(b)); }; double u,v,u1,v1; P(a,u,v); P(a+(i%2?-.03:.03),u1,v1); Op(los[size_t(q.school[i])],u,v,z,u1,v1,z); }
            { const double a=tijd*.13; double u=42.*std::cos(a),v=-17.5+4.5*std::sin(2.*a),z=3.+1.5*std::sin(a*3.),u1=42.*std::cos(a+.03),v1=-17.5+4.5*std::sin(2.*a+.06); Los& w=los[size_t(q.rog)]; Op(w,u,v,z,u1,v1,z); w.roll=9.*std::sin(tijd*1.6); }
        }
    }
}

// The Deltaboog: the glass balls come to where he is, roll with him up the arch, and on top hangs the bell.
void Leven::Delta(Game& game,double dt)
{
    const Plan& p=Overgangen(); const Boog& b=p.boog; if(!b.aan) return;
    const Pose& ik=game.fleet[Foot]; const Pose& hij=game.fleet[game.active]; auto& t=stand; if(std::hypot(hij.x-b.m.x,hij.y-b.m.y)>900.) return;
    if(bolnr[0]==-2) for(int i=0;i<2;i++) bolnr[i]=Lift(game,p.lift[size_t(b.lijn[i])].id);
    for(int i=0;i<2;i++) {
        const Chute& weg=p.lift[size_t(b.lijn[i])]; const double heel=weg.far.back(); double& s=t.bol[i]; const double was=s; const bool zit=game.riding>=0 && game.riding==bolnr[i];
        // Where is he on it? The nearest place of the line.
        const auto Zoek=[&weg](double x,double y,double z,double& ver) { double uit=0.; ver=1.e18; for(size_t k=1;k<weg.line.size();k++) { const Waypoint &A=weg.line[k-1],&B=weg.line[k]; const double dx=B.x-A.x,dy=B.y-A.y,dz=B.z-A.z,u=std::clamp(((x-A.x)*dx+(y-A.y)*dy+(z-A.z)*dz)/(dx*dx+dy*dy+dz*dz),0.,1.),ex=x-A.x-dx*u,ey=y-A.y-dy*u,ez=z-A.z-dz*u,d=ex*ex+ey*ey+ez*ez; if(d<ver) { ver=d; uit=weg.far[k-1]+(weg.far[k]-weg.far[k-1])*u; } } ver=std::sqrt(ver); return uit; };
        double mee=-1.,ver=0.; if(!zit) for(const Ander& a:anderen) if(const double f=Zoek(a.x,a.y,a.z,ver);mee<0. && ver<.9 && f>.8 && f<heel-.8) mee=f;      // a friend rides in it: it goes where he goes
        if(zit || mee>=0.) {
            s=zit?Zoek(ik.x,ik.y,ik.z,ver):Naar(s,mee,60.*dt);
            t.bolGang[i]=dt>0.?(s-was)/dt:0.;
        } else {
            const double doel=game.active==Foot && ik.z>(weg.line.front().z+weg.line.back().z)*.5?heel:0.,over=doel-s,wil=std::clamp(over*.9,-17.,17.);
            t.bolGang[i]+=std::clamp(wil-t.bolGang[i],-9.*dt,9.*dt); s=std::clamp(s+t.bolGang[i]*dt,0.,heel); if(std::abs(over)<.02) { s=doel; t.bolGang[i]=0.; }
        }
        size_t k=1; while(k+1<weg.far.size() && weg.far[k]<s) k++;
        const Waypoint &A=weg.line[k-1],&B=weg.line[k]; const double u=std::clamp((s-weg.far[k-1])/std::max(1.e-6,weg.far[k]-weg.far[k-1]),0.,1.);
        Los &q=los[size_t(b.bol[i])],&h=los[size_t(b.hoep[i])]; const double koers=std::atan2(A.y-B.y,A.x-B.x)*57.29578;       // the way its own x points: down the arch
        q.x=Meng_(A.x,B.x,u); q.y=Meng_(A.y,B.y,u); q.z=Meng_(A.z,B.z,u)+BolVloer; q.yaw=koers; q.pitch=std::clamp(t.bolGang[i]*.35,-4.,4.)*std::sin(tijd*2.1); q.roll=.8*std::sin(tijd*1.3+i)*std::min(1.,std::abs(t.bolGang[i])*.3);
        h.x=q.x; h.y=q.y; h.z=q.z; h.yaw=koers; h.pitch=std::remainder(s/1.56*57.29578,360.);
    }
    // ---- The bell: one can ring it alone; two who pull together set the whole arch alight.
    for(int i=0;i<2;i++) { t.belTrek[i]+=dt; if(aan[BoogA+i]) { const Waypoint& g=greep[BoogA+i]; const bool samen=t.belTrek[1-i]<1.4; t.belTrek[i]=0.; t.belGang+=(i?-1.:1.)*(samen?190.:105.); if(samen && t.belFeest<=0.) { t.belFeest=6.; geval.push_back({Gebeurt::Juich,g.x,g.y,g.z,1.}); geval.push_back({Gebeurt::Fontein,b.m.x,b.m.y,los[size_t(b.bel)].z+4.,1.}); } } }
    t.belFeest=std::max(0.,t.belFeest-dt); t.belGang+=(-t.belHoek*11.-t.belGang*.36)*dt; t.belHoek=std::clamp(t.belHoek+t.belGang*dt,-64.,64.);
    Los& k=los[size_t(b.bel)]; k.pitch=t.belHoek; if((t.belWas<0.)!=(t.belHoek<0.) && std::abs(t.belGang)>34.) geval.push_back({Gebeurt::Bel,k.x,k.y,k.z,std::min(1.3,std::abs(t.belGang)/140.),1}); t.belWas=t.belHoek;
    for(int i=0;i<2;i++) { Los& q=los[size_t(b.touw[i])]; q.z=q.pz-(t.belTrek[i]<.5?.35*std::sin(t.belTrek[i]/.5*3.14159):0.); q.pitch=.25*t.belHoek; }
}

// The viaducts: heads that follow him, runners on the railing, the ice that sings, the snowman and the giants.
void Leven::Bergen(Game& game,double dt)
{
    const Plan& p=Overgangen(); auto& t=stand; const Pose& hij=game.fleet[game.active]; const bool toet=game.sound==Cue::Horn; t.ren.resize(p.loper.size()); t.duik2.resize(p.loer.size(),0.);
    for(size_t i=0;i<p.loer.size();i++) {
        const Loer& w=p.loer[i]; Los& k=los[size_t(w.kop)]; const double d=std::hypot(k.x-hij.x,k.y-hij.y); if(d>340.) continue;
        double naar=std::clamp(std::remainder(std::atan2(hij.y-k.y,hij.x-k.x)*57.29578-k.pyaw,360.),-w.wijd,w.wijd);
        if(w.ruk) {
            const double stil=std::floor(tijd*.9+double(i)*.37); if(d>130.) naar=w.wijd*.6*std::sin(stil*2.7+double(i)); k.yaw+=std::remainder(k.pyaw+naar+7.*std::sin(stil*2.4+double(i))-k.yaw,360.)*std::min(1.,dt*8.); k.roll=w.duikt?0.:(d<130.?11.:5.)*std::sin(stil*1.9+double(i)); k.pitch=w.duikt?0.:-std::clamp((60.-d)*.2,0.,9.);
            if(w.duikt) { double& u=t.duik2[i]; const bool weg=d<15.+.35*std::abs(hij.speed); if(weg && u==0.) geval.push_back({Gebeurt::Fluit,k.x,k.y,k.z,.8,1}); u=Naar(u,weg?1.:0.,dt*(weg?5.:.9)); k.z=k.pz-1.05*Zacht(u)+(u<=0.?.05*std::max(0.,std::sin(stil*3.3)):0.); k.weg=u>=1.; }
            else { double& u=t.duik2[i]; u=std::max(0.,u-dt); if(u<=0. && (d<50. || (toet && d<130.))) { u=24.; geval.push_back({Gebeurt::Uil,k.x,k.y,k.z,1.}); } }      // the owl says something when he comes by
        } else { k.yaw+=std::remainder(k.pyaw+(d<260.?naar:.5*w.wijd*std::sin(tijd*.17+double(i)))-k.yaw,360.)*std::min(1.,dt*1.1); k.pitch=1.2*std::sin(tijd*.8+double(i)); }
    }
    // ---- Whoever drives over it has company: it runs before him along the railing and stops when he stops.
    for(size_t i=0;i<p.loper.size();i++) {
        const Loper& w=p.loper[i]; const Lijn& l=p.lijn[size_t(w.lijn)]; auto& r=t.ren[i]; Los& q=los[size_t(w.los)]; if(r.s<-1.e8) r.s=8.;
        if(std::hypot(q.x-hij.x,q.y-hij.y)>700.) { r.v=0.; continue; }
        double s=0.,zij=0.; const bool op=l.Waar(hij.x,hij.y,s,zij) && std::abs(zij)<l.rand+4. && s>-70. && s<l.L+70. && std::abs(hij.z-l.Boven(std::clamp(s,0.,l.L)))<7.; const double gang=op?hij.speed*std::cos(hij.yaw-l.Koers(std::clamp(s,0.,l.L))/57.29578):0.;
        if(op && std::abs(gang)>1.5) r.kant=gang>0.?1:-1;
        double doel=r.s; if(op && std::abs(gang)>1.5) doel=std::clamp(s+r.kant*(9.+.30*std::abs(gang)),6.,l.L-6.); else if(!op) doel=s<l.L*.5?8.:l.L-8.;
        const double over=doel-r.s,wil=std::clamp(over*1.6,-w.tempo,w.tempo); r.v+=std::clamp(wil-r.v,-(w.kar?16.:30.)*dt,(w.kar?16.:30.)*dt); r.s=std::clamp(r.s+r.v*dt,3.,l.L-3.);
        const double snel=std::abs(r.v); r.fase+=snel*dt/(w.springt?.95:1.)*3.14159; const double hup=w.springt?std::min(1.,snel/6.):0.; const Waypoint m=l.Op(r.s,w.zij,w.op);
        q.x=m.x; q.y=m.y; q.z=m.z+.26*hup*std::abs(std::sin(r.fase)); const double richt=(snel>.3?(r.v>0.?0.:180.):(r.kant>0?0.:180.)); q.yaw+=std::remainder(l.Koers(r.s)+(w.kar?0.:richt)-q.yaw,360.)*std::min(1.,dt*12.); q.pitch=(w.kar || richt==0.?1.:-1.)*l.Helling(r.s)+22.*hup*std::cos(r.fase); q.roll=w.kar?std::min(2.2,snel*.12)*std::sin(r.fase*.37):0.;
        if(w.kar && snel>1. && (r.ratel-=snel*dt)<0.) { r.ratel=5.; geval.push_back({Gebeurt::Ratel,q.x,q.y,q.z,.8,1}); }
    }
    // ---- The ice sings: every block a note, up the scale one way and down it the other.
    if(p.tonen.lijn>=0) { const Lijn& l=p.lijn[size_t(p.tonen.lijn)]; double s=0.,zij=0.; int nu=-1000; if(std::hypot(hij.x-l.Op(l.L*.5).x,hij.y-l.Op(l.L*.5).y)<l.L && l.Waar(hij.x,hij.y,s,zij) && s>0. && s<l.L && std::abs(zij)<l.rand && std::abs(hij.z-l.Boven(s))<3.) nu=int(s/p.tonen.stap);
        if(nu!=t.toon && nu>=0 && t.toon>=0) geval.push_back({Gebeurt::IJs,hij.x,hij.y,hij.z,.8,nu});
        t.toon=nu; }
    // ---- The snowman: his hat off for a horn, or for somebody who stands still in front of him.
    if(p.groeter.aan) { const Groeter& g=p.groeter; const double d=std::hypot(hij.x-g.x,hij.y-g.y); if(d<420.) {
        if((toet && d<170.) || (d<60. && std::abs(hij.speed)<3. && t.groet<=0.)) { if(t.groet<=0.) geval.push_back({Gebeurt::Brom,g.x,g.y,los[size_t(g.kop)].z+8.,1.5,9}); t.groet=std::max(t.groet,7.); } t.groet=std::max(t.groet>0.?0.:-12.,t.groet-dt); if(t.groet==0.) t.groet=-.001; if(t.groet<0. && t.groet<=-12.) t.groet=0.;
        const double op=t.groet>0.?Zacht(std::min(1.,(7.-t.groet)/1.3))*Zacht(std::min(1.,t.groet/1.5)):0.,adem=std::sin(tijd*.7); Los &arm=los[size_t(g.arm)],&hoed=los[size_t(g.hoed)],&kop=los[size_t(g.kop)];
        // The hand holds the rim of the hat: both turn about the shoulder.
        const double c=std::cos(arm.pyaw/57.29578),s=std::sin(arm.pyaw/57.29578); const auto Om=[&](double hoek,double v,double h,double& v1,double& h1) { const double a=hoek/57.29578; v1=v*std::cos(a)+h*std::sin(a); h1=-v*std::sin(a)+h*std::cos(a); };      // hoek: over to his own right (+v)
        const double rust=-12.,hoek=24.*op; arm.roll=rust+hoek+.4*adem; double v=0.,h=0.; Om(hoek+.4*adem,-14.5,25.4,v,h); hoed.x=arm.px-s*(14.5+v-14.5)-c*1.5; hoed.y=arm.py+c*(14.5+v-14.5)-s*1.5; hoed.z=arm.pz+h; hoed.roll=hoek+.4*adem; kop.pitch+=(-9.*op-kop.pitch)*std::min(1.,dt*3.);
        Los& z=los[size_t(g.zwaai)]; z.roll=62.-34.*op+op*17.*std::sin(tijd*4.6)+2.*adem; } }
    // ---- The giants hum when he comes by, and say something back when he honks.
    if(!p.reuzen.empty()) { t.brom-=dt; for(size_t i=0;i<p.reuzen.size();i++) { const Los& k=los[size_t(p.reuzen[i])]; const double d=std::hypot(hij.x-k.x,hij.y-k.y); if(d<34. && (t.brom<=0. || (toet && t.brom<7.)) && std::abs(hij.z-k.z)<14.) { t.brom=9.; geval.push_back({Gebeurt::Brom,k.x,k.y,k.z+3.,toet?1.4:.8,int(i)}); } } }
}

// The race bridge: whoever stands still before the line gets a start; the dial shows how fast he goes; the bears jump. And the rope bridge sways.
// The beaches: a shell sounds once for whoever comes over it and bobs for a moment; the turtles crawl to the sea, swim off, and come out of the nest again.
void Leven::Stranden(Game& game,double dt)
{
    const Plan& p=Overgangen(); auto& t=stand; const Pose& hij=game.fleet[game.active]; t.nootTijd.resize(p.noot.size(),9.); t.nootAan.resize(p.noot.size(),false); t.kruipt.resize(p.kruip.size(),0.);
    for(size_t i=0;i<p.noot.size();i++) {
        Los& q=los[size_t(p.noot[i])]; const double d=std::hypot(q.px-hij.x,q.py-hij.y); if(d>160.) continue; const bool op=d<(game.active==Foot?.95:1.7) && std::abs(hij.z-q.pz)<1.6;
        if(op && !t.nootAan[i]) { t.nootTijd[i]=0.; geval.push_back({Gebeurt::Toon,q.px,q.py,q.pz+.5,1.,int(i)}); } t.nootAan[i]=op; double& n=t.nootTijd[i]; if(n<3.) { n+=dt; const double veer=std::exp(-2.6*n)*std::sin(n*17.); q.z=q.pz+.10*std::abs(veer); q.pitch=q.ppitch+7.*veer; q.gloed=float(std::exp(-2.2*n)); }
    }
    for(size_t i=0;i<p.kruip.size();i++) {
        const Kruip& k=p.kruip[i]; Los& q=los[size_t(k.los)]; double& u=t.kruipt[i]; const double lang=std::hypot(k.x1-k.x0,k.y1-k.y0),d=std::hypot(q.x-hij.x,q.y-hij.y);
        if(u==0.) u=1.e-6+double(i)*.115;
        const bool stil=d<2.2 && u<1.; if(!stil) u+=dt*(.55+.12*double(i%3))/std::max(6.,lang); if(u>1.35) u=1.e-6;      // it waits for his feet; under water it is gone for a while
        q.weg=u>1.; if(q.weg) continue; const double f=u*16.; const int j=std::min(15,int(f)); const double h=k.hoog[j]+(k.hoog[j+1]-k.hoog[j])*(f-j),gang=stil?0.:tijd*7.+double(i)*2.;
        q.x=k.x0+(k.x1-k.x0)*u; q.y=k.y0+(k.y1-k.y0)*u; q.z=std::max(h,-.16)+.012*std::abs(std::sin(gang)); q.roll=stil?0.:7.*std::sin(gang); q.yaw=q.pyaw+(stil?0.:9.*std::sin(gang*.5)); q.pitch=std::clamp(std::atan2(k.hoog[j+1]-k.hoog[j],std::max(.01,lang/16.))*57.29578,-25.,25.)+(stil?14.:0.);
    }
}
void Leven::Racen(Game& game,double dt)
{
    const Plan& p=Overgangen(); auto& t=stand; const Pose& hij=game.fleet[game.active];
    if(p.race.aan) if(const Race& r=p.race; true) { const Lijn& l=p.lijn[size_t(r.lijn)]; double s=0.,zij=0.; const Waypoint m=l.Op(l.L*.5); if(std::hypot(hij.x-m.x,hij.y-m.y)<l.L*.5+220.) {
        l.Waar(hij.x,hij.y,s,zij); const bool op=std::abs(zij)<l.rand && std::abs(hij.z-l.Boven(std::clamp(s,0.,l.L)))<5.; const double snel=std::abs(hij.speed); const bool klaar=op && game.active!=Foot && s>r.start-26. && s<r.start+.5 && snel<1.2;
        // Five lights, one after the other; when they go out it is green.
        if(t.groen>0.) { if((t.groen-=dt)<0.) t.groen=0.; }
        else if(klaar) { const double was=t.telt; if(t.telt<0.) t.telt=0.; t.telt+=dt; for(int i=0;i<5;i++) if(was<.8+i*.9 && t.telt>=.8+i*.9) geval.push_back({Gebeurt::Tel,l.Op(r.start).x,l.Op(r.start).y,hij.z+4.,1.,i}); if(t.telt>.8+4*.9+1.1) { t.telt=-1.; t.groen=5.; t.juich=4.; geval.push_back({Gebeurt::Juich,hij.x,hij.y,hij.z,1.2}); } }
        else t.telt=-1.;
        for(int i=0;i<5;i++) { los[size_t(r.rood[i])].gloed=t.groen<=0. && t.telt>=.8+i*.9?1.f:.03f; los[size_t(r.groen[i])].gloed=t.groen>0.?1.f:0.f; los[size_t(r.groen[i])].weg=t.groen<=0.; los[size_t(r.rood[i])].weg=t.groen>0.; }
        // The needle: upright is half of the scale, all of it is 60 metres a second. It trembles at the end.
        const double wil=op && s>-120. && s<r.meter+6.?std::clamp(snel/60.,0.,1.):0.; t.wijst+=(wil-t.wijst)*std::min(1.,dt*(wil>t.wijst?7.:1.6)); for(int i:r.naald) los[size_t(i)].roll=-125.+250.*t.wijst+(t.wijst>.8?2.2*std::sin(tijd*41.):0.);
        if(op && t.wasS<r.meter && s>=r.meter && s-t.wasS<20. && snel>8.) { t.juich=std::max(t.juich,2.+3.*wil); if(snel>41.) { geval.push_back({Gebeurt::Fontein,l.Op(r.meter).x,l.Op(r.meter).y,l.Boven(r.meter)+11.,1.}); geval.push_back({Gebeurt::Juich,hij.x,hij.y,hij.z,1.2}); } } t.wasS=op?s:-1.e9;
        const bool dicht=std::hypot(hij.x-l.Op(-14.).x,hij.y-l.Op(-14.).y)<45. && game.active!=Foot; t.juich=std::max(0.,t.juich-dt); const double feest=std::max(std::min(1.,t.juich),dicht?std::min(1.,snel/14.):0.);
        for(size_t i=0;i<r.beer.size();i++) { Los& q=los[size_t(r.beer[i])]; const double f=tijd*(6.4+.5*double(i%3))+double(i)*1.7; q.z=q.pz+feest*.34*std::abs(std::sin(f)); q.roll=(4.+6.*feest)*std::sin(f*.5); q.yaw=q.pyaw+std::clamp(std::remainder(std::atan2(hij.y-q.y,hij.x-q.x)*57.29578-q.pyaw,360.),-55.,55.); }
    } }
    if(p.touwbrug.aan) if(const Touw& b=p.touwbrug; true) { const Lijn& l=p.lijn[size_t(b.lijn)]; const Waypoint m=l.Op(l.L*.5); if(std::hypot(hij.x-m.x,hij.y-m.y)<260.) {
        double s=0.,zij=0.; l.Waar(hij.x,hij.y,s,zij); const bool op=s>0. && s<l.L && std::abs(zij)<l.rand+.3 && std::abs(hij.z-l.Boven(s))<2.6; const double snel=std::abs(hij.speed);
        // It swings by itself in the wind, more under his feet, and a jump sets it going.
        t.schommelGang+=(-t.schommel*7.5-t.schommelGang*.55+(op?1.1*snel*std::sin(tijd*2.74):.35*std::sin(tijd*2.74)))*dt; t.schommel=std::clamp(t.schommel+t.schommelGang*dt,-1.6,1.6);
        for(size_t i=0;i<b.vak.size();i++) { Los& q=los[size_t(b.vak[i])]; const double u=(double(i)+.5)/double(b.vak.size()),buik=std::sin(u*3.14159),w=t.schommel*.10*buik+.03*buik*std::sin(tijd*1.3+u*7.),k=l.Koers(u*l.L)/57.29578,d=op?(s-u*l.L)/3.2:9.; q.x=q.px-std::sin(k)*w; q.y=q.py+std::cos(k)*w; q.z=q.pz-.05*buik*std::exp(-d*d); q.roll=w*26.; }
        if(op && (t.kraakt-=snel*dt)<0. && snel>.5) { t.kraakt=2.7; geval.push_back({Gebeurt::Krak,hij.x,hij.y,hij.z,.55}); }
        // Where the plank is missing he hops.
        const double g=(double(b.gat)+.5)*l.L/double(b.vak.size()); Pose& ik=game.fleet[Foot]; if(op && game.active==Foot && !game.airborne && game.riding<0 && snel>.8 && std::abs(s-g)<.42) { ik.vz=2.6; game.airborne=true; t.schommelGang+=(tijd-2.*std::floor(tijd*.5)<1.?1.:-1.)*2.2; geval.push_back({Gebeurt::Krak,hij.x,hij.y,hij.z,1.}); }
    } }
}

// The tide: two minutes dry, a minute of rising, a minute and a half of flood, and out again. It runs on the clock of the game.
double Getij(double t)
{
    constexpr double Droog=-.45,Vol=1.36; t=std::fmod(t+75.,300.); if(t<0.) t+=300.;
    return t<115.?Droog:t<165.?Meng_(Droog,Vol,Zacht((t-115.)/50.)):t<250.?Vol:Meng_(Vol,Droog,Zacht((t-250.)/50.));
}
void Leven::Wadden(Game& game,double dt)
{
    const Plan& p=Overgangen(); const Wad& w=p.wad; if(!w.aan) return;
    const Pose& hij=game.fleet[game.active]; Los& t=los[size_t(w.water)]; const double wil=Getij(Klok(game)),tij=stand.tij<-.9?wil:Naar(stand.tij,wil,.45*dt); stand.tij=tij;      // when a friend comes in the clock jumps: the water walks there
    // Swimming water beside the road, as high as what he sees. It lies on the mud as it is.
    for(size_t i=0;i<game.basins.size();i++) if(game.basins[i].lake && std::abs(game.basins[i].halfX-46.)<1.e-9) { game.basins[i].level=tij>.12?tij:-9.; game.basins[i].depth=tij>.12?tij+7.:0.; }
    if(std::hypot(hij.x-t.x,hij.y-t.y)>900.) { t.weg=tij<-.02; t.z=tij; return; }
    t.weg=tij<-.02; t.z=tij;
    // The boats lie on their side in the mud, right themselves and ride at anchor.
    for(int i=0;i<3;i++) if(w.boot[i]>=0) { Los& q=los[size_t(w.boot[i])]; const double drijft=std::clamp((tij-.42-q.pz)/.5,0.,1.),z=std::max(q.pz,tij-.52); q.z=z+drijft*.05*std::sin(tijd*1.1+i); q.roll=q.proll*(1.-Zacht(drijft))+drijft*2.6*std::sin(tijd*.9+i*2.); q.pitch=drijft*1.4*std::sin(tijd*.7+i); q.yaw=q.pyaw+Zacht(drijft)*(14.*std::sin(tijd*.05+i)); }
    // Seals: on the bank while it is dry; when the water comes they slide in, and then heads look at him.
    stand.zeeroep-=dt;
    for(int i=0;i<6;i++) if(w.zeehond[i]>=0) {
        Los &q=los[size_t(w.zeehond[i])],&k=los[size_t(w.zeekop[i])]; const double op=std::clamp((tij-q.pz-.05-.03*i)/.35,0.,1.),d=std::hypot(q.px-hij.x,q.py-hij.y); q.weg=op>=1.; k.weg=op<=.3;
        if(stand.zeeroep<=0. && d<75. && i==int(tijd*7.)%6) { stand.zeeroep=7.+3.*std::sin(tijd); geval.push_back({Gebeurt::Zeehond,op>.5?k.x:q.px,op>.5?k.y:q.py,q.pz+.5,1.}); }
        const double lui=std::sin(tijd*.6+i*1.3); q.z=q.pz-.25*op; q.pitch=2.5*lui+(d<40.?7.:0.); q.yaw=q.pyaw+6.*std::sin(tijd*.21+i)+Zacht(op)*30.; q.x=q.px+op*.9*std::cos(q.pyaw/57.29578); q.y=q.py+op*.9*std::sin(q.pyaw/57.29578);
        const double a=tijd*.16+i*1.05,r=4.+1.3*i; k.x=q.px+std::cos(a)*r; k.y=q.py+std::sin(a)*r; const double onder=std::clamp(std::sin(tijd*.23+i*1.9)*3.-1.9,0.,1.); k.z=tij+.03*std::sin(tijd*1.7+i)-.75*onder; const double naar=std::atan2(hij.y-k.y,hij.x-k.x)*57.29578; k.yaw+=std::remainder((d<60.?naar:a*57.29578+90.)-k.yaw,360.)*std::min(1.,dt*2.2);
    }
    // Oystercatchers walk about; when he comes too near they fly a round over the water and come down again when he is gone.
    for(int g=0;g<3;g++) if(w.vogel[g*7]>=0) {
        const Los& eerst=los[size_t(w.vogel[g*7])]; const double d=std::hypot(eerst.px-hij.x,eerst.py-hij.y); double& v=stand.vlieg[g]; const bool nat=tij>eerst.pz+.05;
        if(v>14. && (d<19. || nat)) { v=0.; if(!nat) geval.push_back({Gebeurt::Fluit,eerst.px,eerst.py,eerst.pz,1.}); } if(v<14. || (!nat && d>24.)) v+=dt; if(v>=14. && (nat || d<24.) && v<14.+dt*2.) v=8.;
        for(int i=0;i<7;i++) {
            Los &q=los[size_t(w.vogel[g*7+i])],&f=los[size_t(w.vlucht[g*7+i])]; const double u=std::clamp(v-i*.13,0.,14.); const bool lucht=u<14. && u>0.; q.weg=lucht; f.weg=!lucht;
            if(lucht) { const double hoog=Zacht(u/2.2)*Zacht((14.-u)/2.6),a=u*.45,r=(14.+i*.9)*hoog; f.x=q.px+std::cos(a+g)*r-std::cos(double(g))*r*(1.-hoog); f.y=q.py+std::sin(a+g)*r; f.z=q.pz+.2+hoog*(6.+.8*i+.7*std::sin(u*1.9+i)); f.yaw=(a+g)*57.29578+90.; f.roll=22.*hoog; f.gloed=1.f; }
            else { const double stap=std::sin(tijd*.37+i*2.1+g); q.x=q.px+1.1*std::sin(tijd*.11+i*1.7); q.y=q.py+1.1*std::cos(tijd*.09+i*2.3); q.yaw=q.pyaw+50.*std::sin(tijd*.13+i); q.pitch=stap>.2?-24.*std::abs(std::sin(tijd*5.+i)):0.; }
        }
    }
    // The bell: one pull lets it swing a little; pull in time, or together with somebody else, and it rings out over the flats.
    if(w.klok>=0) {
        for(int i=0;i<2;i++) { stand.trek[i]+=dt; if(aan[WadA+i]) { const Waypoint& g=greep[WadA+i]; const bool samen=stand.trek[1-i]<1.3; stand.trek[i]=0.; stand.klokGang+=(i?-1.:1.)*(samen?170.:95.); if(samen) { stand.zeelui=1.; geval.push_back({Gebeurt::Juich,g.x,g.y,g.z,.7}); } } }
        stand.klokGang+=(-stand.klokHoek*14.-stand.klokGang*.42)*dt; stand.klokHoek=std::clamp(stand.klokHoek+stand.klokGang*dt,-62.,62.); Los& k=los[size_t(w.klok)]; k.roll=stand.klokHoek;
        if((stand.klokWas<0.)!=(stand.klokHoek<0.) && std::abs(stand.klokGang)>40.) geval.push_back({Gebeurt::Bel,k.x,k.y,k.z,std::min(1.2,std::abs(stand.klokGang)/150.),2});
        stand.klokWas=stand.klokHoek;
        for(int i=0;i<2;i++) los[size_t(w.touw[i])].z=los[size_t(w.touw[i])].pz+(i?-1.:1.)*-.8*std::sin(stand.klokHoek/57.29578)-(stand.trek[i]<.4?.16*std::sin(stand.trek[i]/.4*3.14159):0.);
    }
}
}
