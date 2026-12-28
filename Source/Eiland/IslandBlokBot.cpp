// Bouwbot: see IslandBlokBot.h.
#include "IslandBlokWereld.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::blok
{
namespace
{
constexpr double Pi=3.14159265358979;
int Vl(double v) { return int(std::floor(v)); }
double Om(double a) { return a-2.*Pi*std::floor(a/(2.*Pi)+.5); }
double Mee(double tempo,double dt) { return 1.-std::exp(-tempo*dt); }
double Naar(double v,double doel,double stap) { return v<doel?std::min(doel,v+stap):std::max(doel,v-stap); }
constexpr double Vlucht=Bot::Vlucht;
constexpr uint8_t Bloemen[3]={BloemRood,BloemGeel,BloemBlauw};
// Does somebody stand in that cell?
bool Erin(const Voeten& v,const Cel& c) { return c.i+1>v.x-Dun-.05 && c.i<v.x+Dun+.05 && c.j+1>v.y-Dun-.05 && c.j<v.y+Dun+.05 && Onder+c.k+1.>v.z+.02 && Onder+c.k<v.z+Lang; }
// What he stands on there: ground, or the skin of the water.
double Vloer(const Grond& g,double x,double y,double z) { const double h=Stahoogte(g,x,y,z),s=Spiegel(g,x,y,z+.3); return std::max({h<-50.?-1.e9:h,s<-50.?-1.e9:s+.35,Eiland::Boven(HoekX+x,HoekY+y)?-1.e9:.4}); }
}

int Bot::Beurt() const { for(size_t n=0;n<werk.size();n++) if(!werk[n].Af()) return int(n); return -1; }
double Bot::Deel() const { const int b=Beurt(); if(b<0 || werk[size_t(b)].ruil.empty()) return 1.; const Bouwwerk& w=werk[size_t(b)]; const double d=double(std::min(w.n,w.ruil.size()))/double(w.ruil.size()); return w.weg?1.-d:d; }

bool Bot::Bij(const Wereld& w,const Handen& h) const
{
    if(!is || maat<.9 || kiest>=0 || boek || !h.richt) return false;
    const double dx=x-w.v.x,dy=y-w.v.y,ver=std::hypot(dx,dy); if(ver>3.2 || std::abs(z-w.v.z)>1.8) return false;
    // He looks at him: seen from the lens Bouwbot stands near the middle of the picture.
    const double ox=HoekX+x-h.oog[0],oy=HoekY+y-h.oog[1],oz=z+.7-h.oog[2],l=std::sqrt(ox*ox+oy*oy+oz*oz),m=std::sqrt(h.lijn[0]*h.lijn[0]+h.lijn[1]*h.lijn[1]+h.lijn[2]*h.lijn[2]); if(l<.1 || m<1.e-6) return false;
    return (ox*h.lijn[0]+oy*h.lijn[1]+oz*h.lijn[2])/(l*m)>.90;
}

void Bot::Plop(Wereld& w,double nx,double ny,double nz) { plop=.24; naar_[0]=nx; naar_[1]=ny; naar_[2]=nz; w.Meld(Wat::BotWeg,WolGeel,x,y,z+.6); }

// To a place: on his feet as long as the ground allows it, and through the air when it does not.
void Bot::Gaat(Wereld& w,double tx,double ty,double tz,bool hoog,double tempo,double dt)
{
    const Grond& g=w.g; const double dx=tx-x,dy=ty-y,ver=std::hypot(dx,dy); const double wil=ver<.12?0.:std::min(tempo,ver*2.6); snel+=(wil-snel)*Mee(6.,dt); if(ver<.12) snel*=1.-Mee(12.,dt);
    const double stap=std::min(ver,snel*dt),nx=ver>1.e-6?x+dx/ver*stap:x,ny=ver>1.e-6?y+dy/ver*stap:y;
    if(hoog) { x=nx; y=ny; z+=(tz-z)*Mee(3.4,dt); vz=0.; vlucht=Naar(vlucht,1.,dt*3.5); if(ver>.4) yaw=Om(yaw+Om(std::atan2(dy,dx)-yaw)*Mee(6.,dt)); return; }
    // A step up of a block he takes; something higher he flies over.
    const double kijk1=ver>1.e-6?std::min(.6,ver):0.,vx=ver>1.e-6?x+dx/ver*(stap+kijk1):x,vy=ver>1.e-6?y+dy/ver*(stap+kijk1):y; double h=Vloer(g,nx,ny,z+.7),voor=Vloer(g,vx,vy,z+.7); if(h<-1.e8) h=z; if(voor<-1.e8) voor=h;
    double wilz=std::max(h,voor-z>.6 && voor-z<1.3?voor:h); const bool muur=Dicht(g,vx,vy,std::max(z,wilz)+.15,.24,.75);
    if(muur && stap>1.e-5) {
        // Up along it, if there is sky above him.
        vast+=dt; const bool vrij=!Dicht(g,x,y,z+1.05,.24,.5); if(vrij) { z+=4.6*dt; vlucht=Naar(vlucht,1.,dt*7.); vz=0.; } return;
    }
    vast=std::max(0.,vast-dt*2.); x=nx; y=ny;
    if(z<wilz) { z=std::min(wilz,z+std::max(3.2,snel*1.2)*dt); vz=0.; vlucht=Naar(vlucht,wilz-z>.9?1.:0.,dt*3.); }
    else if(z>wilz+.03) { const bool diep=z>wilz+1.3; vlucht=Naar(vlucht,diep?1.:0.,dt*5.); vz=std::max(vz-(diep?9.:16.)*dt,diep?-3.4:-6.); z=std::max(wilz,z+vz*dt); }
    else { z=wilz; vz=0.; vlucht=Naar(vlucht,0.,dt*2.5); }
    if(ver>.25) yaw=Om(yaw+Om(std::atan2(dy,dx)-yaw)*Mee(9.,dt));
    pas+=stap;
}

// With what was chosen in the book he looks for the place: before his feet, where the middle of the picture meets the ground.
void Bot::Wijst(Wereld& w,const Handen& h,const std::vector<Bezet>& bezet)
{
    const double lang=std::sqrt(h.lijn[0]*h.lijn[0]+h.lijn[1]*h.lijn[1]+h.lijn[2]*h.lijn[2]); if(!h.richt || lang<1.e-6) { kan=false; return; }
    const double d[3]={h.lijn[0]/lang,h.lijn[1]/lang,h.lijn[2]/lang},yaw1=std::atan2(d[1],d[0]); const int bouw=kiest;
    if(bouw==Weghalen) {
        // The one that he looks at, or else the nearest.
        double beste=1.e9; aan=-1; for(size_t n=0;n<werk.size();n++) if(!werk[n].weg) { Cel a,b; Kader(TekeningVan(werk[n].wat),werk[n].waar,a,b); const double mx=(a.i+b.i+1)*.5-w.v.x,my=(a.j+b.j+1)*.5-w.v.y,ver=std::hypot(mx,my); if(ver>90.) continue; const double p=ver*(1.+1.2*std::abs(Om(std::atan2(my,mx)-yaw1))); if(p<beste) { beste=p; aan=int(n); } }
        kan=aan>=0; if(kan) plek=werk[size_t(aan)].waar; return;
    }
    const Tekening& t=TekeningVan(bouw); const int draai=((Vl(yaw1/(Pi*.5)+.5)%4)+4)%4; const double dicht=3.2,verst=26.; double ver=9.;
    { const double ox=h.oog[0]-HoekX,oy=h.oog[1]-HoekY,oz=h.oog[2],vlak=std::hypot(d[0],d[1]); const Raak r=Straal(w.g,ox+d[0]*(std::hypot(ox-w.v.x,oy-w.v.y)+.8),oy+d[1]*(std::hypot(ox-w.v.x,oy-w.v.y)+.8),oz+d[2]*(std::hypot(ox-w.v.x,oy-w.v.y)+.8),d[0],d[1],d[2],48.,false);
      if(r.is) ver=std::hypot(r.cel.i+.5-w.v.x,r.cel.j+.5-w.v.y)-(bouw==int(Bouwsel::Brug)?0.:t.diep*.25); else if(vlak>1.e-6 && d[2]>-.12) ver=14.; }
    ver=std::clamp(ver,dicht,verst); const int as=draai&1; const double kx=as?0.:draai==0?1.:-1.,ky=as?draai==1?1.:-1.:0.;
    // The front edge lies straight before him, square to the blocks.
    double px=w.v.x+std::cos(yaw1)*ver,py=w.v.y+std::sin(yaw1)*ver; (void)kx; (void)ky;
    Plaats uit; const Plaats oud=plek; const bool had=kan && lopend==bouw; if(had && oud.draai==draai && std::hypot(oud.i+.5-px,oud.j+.5-py)<1.6) return;      // it does not tremble with his hand
    kan=Zoek(w.g,bouw,px,py,w.v.z,draai,bezet,uit); lopend=bouw; if(kan) plek=uit;
}

// The blocks themselves: so many a second that every building takes about as long, and never one into somebody.
void Bot::Werkt(Wereld& w,double dt)
{
    const int b=Beurt(); if(b<0) return; Bouwwerk& q=werk[size_t(b)]; const size_t tot=q.ruil.size();
    const double tempo=std::clamp(double(tot)/(q.weg?9.:24.),16.,120.); if(!q.begonnen) { q.begonnen=true; gooi=q.n; aanloop=Vlucht; later.clear(); klok=0.; }
    // Out of his belly they fly through the air, and are there a third of a second later.
    if(!q.weg) { for(;gooi<tot && double(gooi)<double(q.n)+tempo*(Vlucht-std::max(0.,aanloop));gooi++) if(const Ruil& r=q.ruil[gooi];r.nieuw) { const Cel c=Uit(r.plek); w.Meld(Wat::BotGooi,r.nieuw,c.i+.5,c.j+.5,Onder+c.k+.5); klep=1.; } if((aanloop-=dt)>0.) return; }
    klok+=dt*tempo;
    while(klok>=1.) {
        klok-=1.;
        if(q.weg) {
            if(q.n==0) break;
            const Ruil& r=q.ruil[--q.n]; const Cel c=Uit(r.plek); if(w.g.At(c)==r.nieuw) { if(Van(r.oud).Vast() && Erin(w.v,c)) { continue; } w.Zet(r.plek,r.oud,nullptr); hx=c.i+.5; hy=c.j+.5; hz=Onder+c.k+.5; if(r.nieuw) { w.Meld(Wat::BotHaal,r.nieuw,hx,hy,hz); klep=1.; } } else klok+=1.;
        } else {
            if(q.n>=tot) break;
            const Ruil& r=q.ruil[q.n++]; const Cel c=Uit(r.plek); if(w.g.At(c)!=r.oud) { klok+=1.; continue; }            // he changed it himself in the meantime: it stays his
            if(Van(r.nieuw).Vast() && Erin(w.v,c)) { later.push_back(q.n-1); continue; }
            w.Zet(r.plek,r.nieuw,nullptr); hand=r.nieuw; hx=c.i+.5; hy=c.j+.5; hz=Onder+c.k+.5; w.Meld(r.nieuw?Wat::BotZet:Wat::BotWeg,r.nieuw?r.nieuw:r.oud,hx,hy,hz);
        }
    }
    // Where he stood in the way.
    if(!q.weg && !later.empty()) for(size_t n=0;n<later.size();) { const Ruil& r=q.ruil[later[n]]; const Cel c=Uit(r.plek); if(Erin(w.v,c)) { ++n; continue; } if(w.g.At(c)==r.oud) { w.Zet(r.plek,r.nieuw,nullptr); w.Meld(Wat::BotZet,r.nieuw,c.i+.5,c.j+.5,Onder+c.k+.5); } later.erase(later.begin()+std::ptrdiff_t(n)); }
    ++stempel;
    if(!q.weg && q.n>=tot && !later.empty() && (wachtte+=dt)<8.) { hand=q.ruil[later[0]].nieuw; return; }      // he waits until he steps aside
    if(q.weg?q.n==0:q.n>=tot) {
        hand=0; q.klaar=true; wachtte=0.; juicht=2.6; doet=Doet::Juicht; const bool weg=q.weg; if(weg) werk.erase(werk.begin()+b); else ++gebouwd; klok=0.; w.Meld(Wat::BotKlaar,weg?WolWit:WolGeel,x,y,z+1.); Kap(40);
    }
}
void Bot::Kap(size_t meest) { while(werk.size()>meest) { werk.erase(werk.begin()); } }

void Bot::Stap(Wereld& w,const Handen& h,bool hij,const std::vector<Bezet>& bezet,double dt)
{
    if(dt<=0.) return;
    bij=hij && !w.muur && Bij(w,h) && w.sinds>2.5;
    const Voeten& v=w.v; const Grond& g=w.g; tijd+=dt; juicht=std::max(0.,juicht-dt); nee=std::max(0.,nee-dt); hoi=std::max(0.,hoi-dt); klep=std::max(0.,klep-dt*2.5);
    // ---- His book, and the place.
    if(!hij) { boek=false; kiest=-1; kan=false; }
    const bool klik=(h.weg && !wasWeg)||(h.zet && !wasZet)||h.bouwhier; wasWeg=h.weg; wasZet=h.zet;
    if(h.boek && hij && !w.muur) { if(kiest>=0) { kiest=-1; boek=true; } else boek=!boek; kan=false; w.Meld(Wat::Boek,boek?1:0,v.x,v.y,v.z+1.); }
    if(h.af) { if(kiest>=0 || boek) w.Meld(Wat::Boek,0,v.x,v.y,v.z+1.); boek=false; kiest=-1; kan=false; }
    if(boek && h.bouw>=0 && h.bouw<=Weghalen) { bool iets=h.bouw<Weghalen; for(const Bouwwerk& q:werk) iets|=!q.weg; if(iets) { kiest=h.bouw; boek=false; kan=false; lopend=-1; hoi=1.; w.Meld(Wat::Boek,2,v.x,v.y,v.z+1.); } else { nee=1.; w.Meld(Wat::BotNee,0,x,y,z+1.); } }
    else if(kiest>=0) {
        Wijst(w,h,bezet);
        if(klik) {
            if(!kan) { nee=1.; w.Meld(Wat::BotNee,0,x,y,z+1.); }
            else if(kiest==Weghalen) { werk[size_t(aan)].weg=true; werk[size_t(aan)].begonnen=false; w.Meld(Wat::BotJa,0,x,y,z+1.); kiest=-1; ++stempel; }
            else if(werk.size()>120) nee=1.; else { Bouwwerk q; q.wat=uint8_t(kiest); q.waar=plek; Lijst(g,kiest,plek,q.ruil); if(!q.ruil.empty()) werk.push_back(std::move(q)); w.Meld(Wat::BotJa,0,x,y,z+1.); kiest=-1; ++stempel; }
            wasWeg=wasZet=true;
        }
    }

    // ---- Where he is. He is only there when somebody is.
    const auto naast=[&](double (&uit)[3]) { for(double r:{2.3,1.6,3.2}) for(int q=0;q<8;q++) { const double a=v.vx*v.vx+v.vy*v.vy>1.?std::atan2(v.vy,v.vx)+2.4+q*Pi*.25:Lot(-Pi,Pi)+q*Pi*.25,px=v.x+r*std::cos(a),py=v.y+r*std::sin(a),pz=Vloer(g,px,py,v.z+.7); if(std::abs(pz-v.z)<1.7 && !Dicht(g,px,py,pz+.15,.26,.8)) { uit[0]=px; uit[1]=py; uit[2]=pz; return true; } } return false; };
    if(!is) { if(hij || Bezig()) { double p[3]={Hier().x-HoekX+3.4,Hier().y-HoekY+2.6,Hier().z}; const bool poort=std::hypot(v.x-p[0],v.y-p[1])<14.; if(!poort && !naast(p)) return; is=true; maat=0.; x=p[0]; y=p[1]; z=p[2]; yaw=std::atan2(v.y-y,v.x-x); hoi=2.4; begroet=true; vast=0.; w.Meld(Wat::BotHoi,0,x,y,z+1.); } else return; }
    if(plop>0.) { maat=Naar(maat,0.,dt*7.); if((plop-=dt)<=0.) { plop=0.; x=naar_[0]; y=naar_[1]; z=naar_[2]; vast=0.; vz=0.; snel=0.; w.Meld(Wat::BotZet,WolGeel,x,y,z+.6); } }
    else maat=Naar(maat,1.,dt*4.);
    const double dx=v.x-x,dy=v.y-y,ver=std::hypot(dx,dy),gaat=std::hypot(v.vx,v.vy); wacht=gaat<.6?wacht+dt:0.; const bool ben=Bezig();
    if(!hij && !ben) { doet=Doet::Wacht; if(std::hypot(dx,dy)>70.) { if((maat=Naar(maat,0.,dt*5.))<=0.) is=false; } }

    if(ben && juicht<=0.) {
        Werkt(w,dt); doet=Doet::Bouwt; if(Beurt()>=0) {
            // Beside the block that he puts there, on the side that looks at the player, a little higher.
            const Bouwwerk& q=werk[size_t(Beurt())]; Cel a,b; Kader(TekeningVan(q.wat),q.waar,a,b); const double mx=(a.i+b.i+1)*.5,my=(a.j+b.j+1)*.5; double ux=hx-mx,uy=hy-my,l=std::hypot(ux,uy); if(hx==0.) { ux=v.x-mx; uy=v.y-my; l=std::hypot(ux,uy); hx=mx; hy=my; hz=Onder+a.k+2.; } if(l<.1) { ux=v.x-mx; uy=v.y-my; l=std::max(.1,std::hypot(ux,uy)); }
            // He goes round it in an even ring; only his arms follow every block.
            was_[0]+=(hx-was_[0])*Mee(1.6,dt); was_[1]+=(hy-was_[1])*Mee(1.6,dt); was_[2]+=(hz-was_[2])*Mee(2.4,dt); const double rx=(b.i-a.i+1)*.5+1.8,ry=(b.j-a.j+1)*.5+1.8,hoek=std::atan2(was_[1]-my+.35*ry*std::sin(tijd*.55),was_[0]-mx+.35*rx*std::cos(tijd*.55)); double bx=mx+rx*std::cos(hoek),by=my+ry*std::sin(hoek); bx=std::clamp(bx,1.,Breed-1.); by=std::clamp(by,1.,Breed-1.);
            const double grond=Vloer(g,bx,by,60.); double tz=std::max(was_[2]+.4,grond+.6); Gaat(w,bx,by,tz,true,13.,dt); strekt+=(1.-strekt)*Mee(7.,dt); yaw=Om(yaw+Om(std::atan2(hy-y,hx-x)-yaw)*Mee(7.,dt)); kijk=0.; knik+=(std::clamp((hz-z-1.)*.2,-.5,.5)-knik)*Mee(8.,dt);
        }
        return;
    }
    strekt+=((bloem?1.:0.)-strekt)*Mee(6.,dt); if(!ben) { hx=hy=0.; was_[0]=x; was_[1]=y; was_[2]=z; }
    if(plop>0.) return;
    if(juicht>0.) { doet=Doet::Juicht; if(vlucht>.02 && z>Vloer(g,x,y,z+.3)+.05) Gaat(w,x,y,z,false,0.,dt); else vlucht=Naar(vlucht,0.,dt*2.); snel*=1.-Mee(8.,dt); yaw=Om(yaw+Om(std::atan2(dy,dx)-yaw)*Mee(5.,dt)); return; }
    if(!hij) { snel*=1.-Mee(8.,dt); Gaat(w,x,y,z,false,0.,dt); kijk=.6*std::sin(tijd*.4)*std::sin(tijd*.23+1.); knik*=1.-Mee(4.,dt); return; }

    // Far behind, or stuck behind something: he is there with a plop.
    if((ver>22. || std::abs(v.z-z)>14. || (vast>1.6 && ver>3.) || (vast>4.)) && !v.los) { double p[3]; if(naast(p)) { Plop(w,p[0],p[1],p[2]); return; } }

    // A flower for him: when he has been going about for a while and stands still now.
    pluk-=dt; const bool rustig=wacht>2.5 && w.sinds>4. && !v.zwemt && !w.muur && !boek && kiest<0;
    if(pluk<=0. && rustig && (doet==Doet::Loopt || doet==Doet::Wacht) && !bloem) {
        for(int q=0;q<10;q++) { const double a=Lot(-Pi,Pi),r=Lot(2.6,5.2),px=std::floor(v.x+r*std::cos(a))+.5,py=std::floor(v.y+r*std::sin(a))+.5,pz=Stahoogte(g,px,py,v.z+.6); if(pz<-50. || std::abs(pz-v.z)>1.6 || g.At(Vl(px),Vl(py),Vl(pz-Onder-.05))!=Gras || Dicht(g,px,py,pz+.15,.26,.8)) continue; naar_[0]=px; naar_[1]=py; naar_[2]=pz; doet=Doet::Plukt; ruststap=0.; break; }
        if(doet!=Doet::Plukt) pluk=12.;
    }
    if(doet==Doet::Plukt) {
        const double af=std::hypot(naar_[0]-x,naar_[1]-y); if(af>.5) { Gaat(w,naar_[0],naar_[1],naar_[2],false,3.2,dt); if(vast>1.) doet=Doet::Loopt; } else { snel=0.; ruststap+=dt; knik+=(.75-knik)*Mee(7.,dt); if(ruststap>1.1) { bloem=true; hand=Bloemen[int(Lot(0.,2.99))]; w.Meld(Wat::BotWeg,hand,x,y,z+.3); doet=Doet::Geeft; ruststap=0.; } }
        if(ver>12.) doet=Doet::Loopt;
        return;
    }
    if(bloem) {
        // Before him, a step and a half away, and up with it.
        const double weg=ver>1.e-6?1.5/ver:0.,tx=v.x-dx*weg,ty=v.y-dy*weg; doet=Doet::Geeft; if(ver>2.1) { Gaat(w,tx,ty,v.z,false,gaat>2.?7.:3.6,dt); ruststap=std::min(ruststap,.6); }
        else { snel*=1.-Mee(10.,dt); Gaat(w,x,y,z,false,0.,dt); yaw=Om(yaw+Om(std::atan2(dy,dx)-yaw)*Mee(8.,dt)); knik+=(-.25-knik)*Mee(6.,dt); kijk*=1.-Mee(8.,dt); if((ruststap+=dt)>2.4) {
            // It grows between the two of them from now on, where there is room for it.
            const int i=Vl((x+v.x)*.5),j=Vl((y+v.y)*.5),k=Vl(z-Onder+.05); if(g.At(i,j,k)==Lucht && k>0 && (g.At(i,j,k-1)==Gras || g.At(i,j,k-1)==Aarde)) w.Zet(Plek(i,j,k),hand,nullptr); w.Meld(Wat::BotBloem,hand,(x+v.x)*.5,(y+v.y)*.5,z+1.1); bloem=false; hand=0; pluk=Lot(130.,240.); juicht=1.2; doet=Doet::Loopt; } }
        return;
    }

    // Along with him: a little behind him and to the side, and while he builds not where his next block comes.
    doet=Doet::Loopt; const double heen=gaat>.8?std::atan2(v.vy,v.vx):vorig; vorig=heen; double tx=v.x+2.5*std::cos(heen+2.25),ty=v.y+2.5*std::sin(heen+2.25);
    if(w.wijst || w.kan) { const double rx=w.plek.i+.5-x,ry=w.plek.j+.5-y; if(std::hypot(rx,ry)<1.3 && std::abs(Onder+w.plek.k-z)<1.6) { tx=x-rx*2.; ty=y-ry*2.; } }
    const double weg=std::hypot(tx-x,ty-y); const bool ga=ver>4.6 || (snel>.3 && weg>.5) || ver<1.05 || (w.kan && weg>.1 && std::hypot(w.plek.i+.5-x,w.plek.j+.5-y)<1.2);
    if(ga) Gaat(w,tx,ty,v.z,false,std::max(3.4,std::min(9.5,ver*1.6)),dt); else { Gaat(w,x,y,z,false,0.,dt); vast=0.; if(std::abs(Om(std::atan2(dy,dx)-yaw))>1.1 || hoi>0.) yaw=Om(yaw+Om(std::atan2(dy,dx)-yaw)*Mee(4.,dt)); }
    // He looks at him, and now and then about.
    const double naar=Om(std::atan2(dy,dx)-yaw),kijkt=std::sin(tijd*.37)>-.55?std::clamp(naar,-1.1,1.1):.9*std::sin(tijd*.8); kijk+=(kijkt-kijk)*Mee(5.,dt); knik+=((ver<3.?-.18:0.)+std::clamp((v.z-z)*-.08,-.3,.3)-knik)*Mee(5.,dt);
}

// ---- Kept beside his island, in a file of its own: what stands where, and what was there before.
namespace
{
constexpr char Kop[]="BOUWBOT1";
uint32_t Som(const std::string& s,size_t tot) { uint32_t h=2166136261u; for(size_t n=0;n<tot;n++) { h^=uint8_t(s[n]); h*=16777619u; } return h; }
void Schrijf(std::string& s,uint32_t v) { while(v>127u) { s+=char(v&127u|128u); v>>=7; } s+=char(v); }
bool Haal(const std::string& s,size_t& p,uint32_t& v) { v=0; for(int b=0;b<35;b+=7) { if(p>=s.size()) return false; const uint8_t c=uint8_t(s[p++]); v|=uint32_t(c&127u)<<b; if(!(c&128u)) return true; } return false; }
}
std::string Bot::Bewaar() const
{
    std::string s(Kop,8); Schrijf(s,uint32_t(werk.size()));
    for(const Bouwwerk& q:werk) {
        s+=char(q.wat); s+=char(q.waar.i); s+=char(q.waar.j); s+=char(q.waar.k); s+=char(q.waar.draai|(q.weg?4:0)|(q.klaar?8:0)); Schrijf(s,uint32_t(q.n)); Schrijf(s,uint32_t(q.ruil.size()));
        int32_t was=0; for(const Ruil& r:q.ruil) { const int32_t d=r.plek-was; was=r.plek; Schrijf(s,uint32_t(d)<<1^uint32_t(d>>31)); s+=char(r.oud); s+=char(r.nieuw); }
    }
    const uint32_t h=Som(s,s.size()); for(int n=0;n<4;n++) s+=char(h>>8*n&255u); return s;
}
bool Bot::Lees(const std::string& b)
{
    if(b.size()<13 || std::memcmp(b.data(),Kop,8)) return false;
    uint32_t h=0; for(size_t n=0;n<4;n++) h|=uint32_t(uint8_t(b[b.size()-4+n]))<<8*n; if(h!=Som(b,b.size()-4)) return false;
    const std::string s=b.substr(0,b.size()-4); size_t p=8; uint32_t veel=0; if(!Haal(s,p,veel) || veel>200) return false; std::vector<Bouwwerk> nieuw;
    for(uint32_t n=0;n<veel;n++) {
        if(p+5>s.size()) return false;
        Bouwwerk q; q.wat=uint8_t(s[p]); q.waar={uint8_t(s[p+1]),uint8_t(s[p+2]),uint8_t(s[p+3]),s[p+4]&3}; q.weg=(s[p+4]&4)!=0; q.klaar=(s[p+4]&8)!=0; p+=5; uint32_t af=0,tot=0; if(!Haal(s,p,af) || !Haal(s,p,tot) || tot>200000 || af>tot) return false; q.n=af; int32_t was=0;
        for(uint32_t m=0;m<tot;m++) { uint32_t z=0; if(!Haal(s,p,z) || p+2>s.size()) return false; was+=int32_t(z>>1)^-int32_t(z&1u); if(was<0 || was>=Cellen) return false; const uint8_t o=uint8_t(s[p]),w=uint8_t(s[p+1]); p+=2; q.ruil.push_back({was,o<Soorten?o:uint8_t(Steen),w<Soorten?w:uint8_t(Steen)}); }
        if(q.wat<Bouwsels) nieuw.push_back(std::move(q));
    }
    if(p!=s.size()) return false;
    werk=std::move(nieuw); return true;
}
}
