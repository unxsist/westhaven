// The volcano from inside: the door, the mine train and its song, Grandmother Dragon, the stone that goes up when she sneezes, the crystals, the
// little sparks, and lava that is only warm: whoever falls in is thrown up again.
#include "IslandTochtKern.h"

namespace island::tocht
{
using namespace hol;
namespace
{
constexpr double Rem0=26.,StapUit=2.2;                      // so many metres before a halt it brakes; so long it waits for him
constexpr int Ladder[Berg::Klokken]={0,2,4,5,7,9,11,12,14};  // semitones above the lowest
V Grond(double r,double hoek,double op=0.) { const Plat q=Pool(r,hoek); return {q.x,q.y,Vloer(q.x,q.y)+op}; }
}

// A cliff on the mountain is one block without an underside. Where a hall or a tunnel of mine lies below it, it ends above the vault: else he walks into something nobody sees.
void Boven(std::vector<Block>& walls)
{
    static const std::vector<V> hol=[] {
        std::vector<V> v; const auto Bij=[&](double x,double y,double z) { if(InTunnel(x,y,z)) v.push_back({x,y,TunnelTop(x,y)}); };
        for(int i=0;i<Rails().n;i+=2) { const auto& p=Rails().p[i]; Bij(p[0],p[1],p[2]+1.); }
        for(double r=1.5;r<84.;r+=3.) { const int n=std::max(6,int(r*2.1)); for(int k=0;k<n;k++) { const Plat q=Pool(r,k*2.*Pi_/n); Bij(q.x,q.y,Vloer0+2.); } }
        for(double r=VoorR;r<PoortR;r+=3.) for(double w=-VoorHalf;w<=VoorHalf;w+=3.) { const Plat q=Voor(r,w); Bij(q.x,q.y,VoorZ+1.5); }
        return v; }();
    for(Block& b:walls) {
        if(b.low>-90. || b.top<Vloer0+4.) continue;
        const double ver=std::hypot(b.halfX,b.halfY)+3.; if(std::hypot(b.x-Cx,b.y-Cy)>PoortR+ver+4.) continue;
        double laag=b.low; for(const V& p:hol) if(std::abs(p.x-b.x)<ver && std::abs(p.y-b.y)<ver && b.top>p.z+2. && b.Touches(p.x,p.y,2.4)) laag=std::max(laag,p.z+.4);
        b.low=std::min(laag,b.top-.5);
    }
}
double Berg::Lang() { return double(Rails().n-1); }
Punt Berg::Op(double s)
{
    const Rondbaan& r=Rails(); const int n=r.n-1; const auto At=[&](double q) {
        q-=n*std::floor(q/n); const int i=std::min(int(q),n-1); const double t=q-i; const float *a=r.p[(i-1+n)%n],*b=r.p[i],*c=r.p[(i+1)%n],*d=r.p[(i+2)%n]; double o[3];
        for(int j=0;j<3;j++) o[j]=.5*(2.*b[j]+(c[j]-a[j])*t+(2.*a[j]-5.*b[j]+4.*c[j]-d[j])*t*t+(3.*b[j]-a[j]-3.*c[j]+d[j])*t*t*t);
        return V{o[0]+Cx,o[1]+Cy,o[2]}; };
    const V a=At(s-.6),b=At(s+.6),f=Een({b.x-a.x,b.y-a.y,b.z-a.z}),zij=Een({-f.y,f.x,0.}),u=Kruis(f,zij); double q=s-n*std::floor(s/n); const int i=std::min(int(q),n-1); q-=i;
    const double l=Meng(r.p[i][3],r.p[(i+1)%n][3],q); return {At(s),f,Een({u.x*std::cos(l)+zij.x*std::sin(l),u.y*std::cos(l)+zij.y*std::sin(l),u.z*std::cos(l)+zij.z*std::sin(l)})};
}
Punt Berg::InKar(int kar,double x,double y,double z) const
{
    Punt q=Op(trein.s-(kar-1)*KarLang); const V r=Een(Kruis(q.up,q.ahead)); q.at=Plus(Plus(Plus(q.at,q.ahead,x),r,y),q.up,z); return q;
}
double Berg::Halte(int h) { return h?Rails().hal:0.; }

// The song of the train: Brother John, twice, the second time a voice higher; one beat is so many metres at the speed of the chain.
const std::vector<Berg::Kristal>& Berg::Langs()
{
    static const std::vector<Kristal> all=[] {
        std::vector<Kristal> l; constexpr double Tel=3.9; const struct { int toon; double duur; } lied[]={{0,1},{2,1},{4,1},{0,1},{0,1},{2,1},{4,1},{0,1},{4,1},{5,1},{7,2},{4,1},{5,1},{7,2},{7,.5},{9,.5},{7,.5},{5,.5},{4,1},{0,1},{7,.5},{9,.5},{7,.5},{5,.5},{4,1},{0,1},{2,1},{-5,1},{0,2},{2,1},{-5,1},{0,2}};
        double s=Rails().klim0+44.; int kant=1;
        for(int keer=0;keer<2;keer++) { for(const auto& n:lied) { const Punt q=Op(s); const V r=Een(Kruis(q.up,q.ahead)); l.push_back({s,kant,n.toon+(keer?12:0),Plus(Plus(q.at,r,kant*2.35),{0.,0.,1.},1.5)}); if(int(l.size())%3==0) kant=-kant; s+=n.duur*Tel; } s+=Tel*2.; }
        return l; }();
    return all;
}
V Berg::Klok(int i) { const double h=(197.-i*5.4)*Rad; const Plat q=Pool(Oever(h)+5.+1.2*(i%2),h); return {q.x,q.y,Vloer(q.x,q.y)}; }
V Berg::Boven(int i) { const double h=(214.-i*11.)*Rad; const Plat q=Pool(58.,h); return {q.x,q.y,Gewelf(58./Wand(h))-3.}; }

double Berg::Wens(double s,bool vol) const
{
    const Rondbaan& r=Rails(); const double all=Lang();
    // Before a halt it slows down as it should: v² = 2as.
    const auto Voor_=[](double left) { return left<=0.?0.:std::min(30.,std::sqrt(2.*1.15*left)+.12); };
    double v=vol?9.:15.;
    if(s<r.klim0) v=std::min(v,3.4+1.5*Zacht(s/r.klim0));
    else if(s<r.klim1) v=Meng(4.9,vol?9.:15.,Zacht((s-r.klim0)/14.));
    else if(s<r.kop-46.) {
        // Out of the dark into the hall: slowly, so that he sees it; then down.
        const double q=Zacht((s-r.zaal0-20.)/26.); v=Meng(Meng(9.,4.6,Zacht((s-r.klim1)/12.)),16.,q);
        if(s>r.gordijn-34. && s<r.gordijn+8.) v=std::min(v,12.5);
    } else if(s<r.hal) v=Meng(14.,4.2,Zacht((s-r.kop+44.)/38.));
    else if(s<all-34.) v=Meng(3.6,13.,Zacht((s-r.uit)/40.));
    else v=Meng(13.,4.4,Zacht((s-all+34.)/16.));
    if(s<r.hal) v=std::min(v,Voor_(r.hal-s)); else v=std::min(v,Voor_(all-s));
    return v;
}

void Berg::Spoor(Kern& k,Game& g,const Control& c,double dt)
{
    Trein& t=trein; const hol::Rondbaan& r=Rails(); const double all=Lang(); const bool ik=k.on==Rit::Trein;
    if(gloed.size()!=Langs().size()) gloed.assign(Langs().size(),0.f);
    for(float& f:gloed) f=float(std::max(0.,f-dt*.55));
    // Who sits in it, who stands by it?
    bool vol=ik,bij=false,elders=false; const V midden=InKar(1,0.,0.,.6).at; const int ander=1-t.halte; const V daar=Op(Halte(ander)).at;
    for(const V& o:k.anderen) { const double d=std::hypot(o.x-midden.x,o.y-midden.y); if(d<3.3 && std::abs(o.z-midden.z)<1.3) vol=true; else if(d<16. && std::abs(o.z-midden.z)<3.) bij=true; if(std::hypot(o.x-daar.x,o.y-daar.y)<15. && std::abs(o.z-daar.z)<3.) elders=true; }
    if(!ik && k.hij.voet) { const double d=std::hypot(k.hij.at.x-midden.x,k.hij.at.y-midden.y); if(d<16. && std::abs(k.hij.at.z-midden.z)<3.) bij=true; if(std::hypot(k.hij.at.x-daar.x,k.hij.at.y-daar.y)<15. && std::abs(k.hij.at.z-daar.z)<3.) elders=true; }
    const bool zaalvol=k.Iemand([&](const V& p) { return std::hypot(p.x-Cx,p.y-Cy)<95. && p.z<Vloer0+Hoog0; });
    if(!t.rijdt) {
        t.v=0.; t.rest+=dt; t.roept=elders && !bij && !vol?t.roept+dt:0.;
        // With him: after a moment, a little later if a friend is still coming; before her nose it stands long enough to look at her and to get off. Empty: to whoever waits at the other halt, and home when nobody is in the hall any more.
        const bool gaat=ik?k.since>(bij?std::max(6.,t.halte?7.:0.):t.halte?7.:1.8) && t.rest>1.8:!vol && k.Leidt && (t.roept>1.2 || (t.halte==1 && !zaalvol && t.rest>12.));
        if(gaat) { t.rijdt=true; t.v=.4; t.rest=0.; t.roept=0.; const V q=InKar(0,1.,0.,1.).at; k.Tell(Zeg::Vertrek,q); k.Tell(Zeg::Fluit,q); }
    } else {
        const double was=t.s,wil=Wens(t.s,vol); const bool ketting=t.s>r.klim0 && t.s<r.klim1;
        t.v+=std::clamp(wil-t.v,-3.4*dt,2.6*dt); t.v=std::max(t.v,.25); t.s+=t.v*dt; t.roll+=t.v*dt;
        if(ketting && int(t.s/1.7)!=int(was/1.7)) k.Tell(Zeg::Ketting,InKar(1,0.,0.,0.).at);
        // Each crystal rings when the first cart passes it.
        const auto& l=Langs(); const double voor=t.s+KarLang; for(size_t i=0;i<l.size();i++) if(l[i].s>was+KarLang && l[i].s<=voor) { gloed[i]=1.f; if(vol) k.Tell(Zeg::Toon,l[i].at,.75,l[i].toon,int(i)); }
        if(was<r.zaal0 && t.s>=r.zaal0 && vol) { const V q=InKar(0,2.,0.,1.).at; k.Tell(Zeg::Klop,q); }
        if(was<r.gordijn-16. && t.s>=r.gordijn-16.) k.Tell(Zeg::Gordijn,Op(r.gordijn).at);
        if(vol && was<r.kop-14. && t.s>=r.kop-14.) Wakker(k,7.,false);
        const double doel=t.halte==0?r.hal:all; bool er=false;
        if(t.halte==0 && was<doel && t.s>=doel-.04) { t.s=doel; t.halte=1; er=true; if(ik) k.gedaan|=1u; } else if(t.halte==1 && t.s>=doel-.04) { t.s=0.; t.halte=0; ++t.rondes; er=true; }
        if(er) { t.v=0.; t.rijdt=false; t.rest=0.; if(ik) { k.since=.6; k.juich=2.2; } k.Tell(Zeg::Aankomst,InKar(1,0.,0.,.8).at); }
    }
    // Between the rails nobody is hurt: he is put beside them, softly.
    if(k.hij.voet && t.v>.3) for(int i=0;i<Karren;i++) { const Punt q=InKar(i,0.,0.,0.); Pose& p=g.fleet[size_t(Foot)]; const double x=p.x-q.at.x,y=p.y-q.at.y,a=x*q.ahead.x+y*q.ahead.y,o=x*-q.ahead.y+y*q.ahead.x; if(std::abs(a)<1.9 && std::abs(o)<1.15 && std::abs(p.z-q.at.z)<1.6) { const double duw=(o<0.?-1.:1.)*4.*dt; p.x+=-q.ahead.y*duw; p.y+=q.ahead.x*duw; } }
    if(!ik) return;
    const double was=reik; reik+=(std::clamp(c.steer,-1.,1.)-reik)*Traag(dt,9.); (void)was;
    const double me=t.s-(plaats/2-1)*KarLang; const auto& l=Langs();
    for(size_t i=0;i<l.size() && i<64;i++) if(!(gehad>>i&1u) && std::abs(l[i].s-me)<1.6 && reik*l[i].kant>.4) { gehad|=uint64_t(1)<<i; ++geraakt; gloed[i]=1.f; k.Tell(Zeg::Toon,l[i].at,1.6,l[i].toon,int(i)); }
    // At a halt he may simply walk off.
    if(!t.rijdt && t.rest>.5 && k.since>.8 && (c.go>.4 || c.brake>.4 || k.drukt)) k.Uit=true;
}

// ---------------------------------------------------------------- Grandmother Dragon
double Berg::Adem() const { const double p=klok/Ademt-std::floor(klok/Ademt); return p<.42?Zacht(p/.42):p<.48?1.:1.-Zacht((p-.48)/.46); }
double Berg::Blaast() const { const double p=klok/Ademt-std::floor(klok/Ademt); return p<.50 || p>.92?0.:std::sin((p-.50)/.42*Pi_); }
V Berg::Neus() { return Grond(DraakR,DraakH0-.4/DraakR,1.1); }
V Berg::Snuit() { return Grond(DraakR,DraakH0,2.3); }
V Berg::OogAt(int kant) { const Plat q=Pool(DraakR+2.45*kant,DraakHoek(7.5)); return {q.x,q.y,Vloer0+5.05}; }      // Tools/tocht/draak.py: OOG
void Berg::Wakker(Kern& k,double hoelang,bool mijn) { (void)mijn; if(wakker<=0. && nies<=0.) k.Tell(Zeg::Oog,OogAt(kant)); wakker=std::max(wakker,hoelang); }
void Berg::Aai(Kern& k,bool mijn)
{
    ++aaien; spint=5.; tevreden=std::min(1.,tevreden+.34); Wakker(k,6.,mijn); k.Tell(Zeg::Spin,Snuit(),1.,aaien);
    if(mijn) { k.gedaan|=8u; k.juich=1.6; if(k.praat) k.woorden.push_back({Kern::WAai,0}); if(aaien%3==0) k.blaasHem=true; }      // the third time she blows him softly through the air
}
void Berg::Draak(Kern& k,double dt)
{
    klok=k.klok; spint=std::max(0.,spint-dt); tevreden=std::max(0.,tevreden-dt*.02); lig+=dt;
    const double was=wakker; wakker=std::max(0.,wakker-dt);
    if(was>0. && wakker<=0. && nies<=0.) { knip=.9; k.Tell(Zeg::Knipoog,OogAt(kant)); }
    knip=std::max(0.,knip-dt);
    // Every now and then she opens it a crack by herself, when somebody is in her hall.
    if(inZaal && wakker<=0. && knip<=0. && nies<=0. && std::fmod(klok,47.)<dt*1.01) Wakker(k,3.5,false);
    double wil=wakker>0.?(wakker>.5?1.:.9):0.; if(knip>0.) wil=knip>.62?0.:knip>.34?1.:0.;
    if(nies>0.) wil=nies<2.3?.55+.45*std::sin(nies*7.):0.;
    oog=Naar(oog,wil,dt*(knip>0.?7.5:wil>oog?1.5:2.6));
    // It looks for the nearest of them.
    V doel=Plus(Snuit(),{0.,0.,1.},3.); double d=1.e9; const V me=OogAt(kant); const auto Dichter=[&](const V& p) { const double e=Weg(p,me); if(e<d && e<120. && p.z<Vloer0+Hoog0) { d=e; doel=Plus(p,{0.,0.,1.},1.); } }; Dichter(k.hij.at); for(const V& a:k.anderen) Dichter(a);
    if(oog<=.01) kant=std::hypot(doel.x-Cx,doel.y-Cy)<DraakR?-1:1;      // the eye on his side
    kijkt=lig<.1?doel:Plus(kijkt,Plus(doel,kijkt,-1.),Traag(dt,5.));
    kopOp+=((nies>0.?(nies<2.4?Zacht(nies/2.2):0.):spint>0.?.22:0.)-kopOp)*Traag(dt,nies>2.4?16.:3.);
}

// ---------------------------------------------------------------- the stone
bool Berg::OpSteen(V p) const { return std::hypot(p.x-Cx,p.y-Cy)<SchijfR+.2 && std::abs(p.z-(SchijfZ+.55+steenZ))<1.4; }
void Berg::Nies(Kern& k,bool mijn)
{
    if(nies>0. || steenZ>.1) return;
    nies=.0001; k.Tell(Zeg::Haa,Snuit()); if(mijn && k.praat) k.woorden.push_back({Kern::WNies,0});
}
void Berg::Lift(Kern& k,Game& g,double dt)
{
    constexpr double Los_=2.55; stoom=std::max(0.,stoom-dt*.22);
    if(nies>0.) {
        const double was=nies; nies+=dt;
        if(was<Los_*.52 && nies>=Los_*.52) k.Tell(Zeg::Haa,Snuit(),1.3,1);
        if(was<Los_ && nies>=Los_) {
            k.Tell(Zeg::Hatsjoe,Snuit()); k.Tell(Zeg::Stoom,{Cx,Cy,SchijfZ}); steenV=8.; stoom=1.;
            if(k.hij.voet && OpSteen(k.hij.at)) { liftKoers=k.hij.yaw; liftX=k.hij.at.x; liftY=k.hij.at.y; liftZ=k.hij.at.z; liftV=8.; zweeft=0.; k.Stap(g,Rit::Lift); }
        }
        if(nies>Los_+1.2) nies=0.;
    }
    // The stone itself: up on the steam to just above the crater, a moment on top of it, and slowly down again.
    if(steenV>0. || steenZ>0.) {
        const double top=KraterZ+9.-SchijfZ;
        if(steenV>0.) { steenV=std::min(46.,steenV+(steenV<20.?17.:26.)*dt); steenZ+=steenV*dt; stoom=1.; if(steenZ>=top) { steenZ=top; steenV=-.01; k.Tell(Zeg::Krater,{Cx,Cy,KraterZ+6.}); } }
        else { steenV=std::max(-34.,steenV-(steenZ>30.?8.:0.)*dt); const double v=std::min(-steenV,1.2+steenZ*.55); steenZ=std::max(0.,steenZ-std::max(.6,v)*dt); if(steenZ<=0.) { steenZ=steenV=0.; k.Tell(Zeg::Neer,{Cx,Cy,SchijfZ}); } }
    }
    if(k.on!=Rit::Lift) return;
    // He goes with it, and where the stone stays behind the steam carries him on, high above the rim.
    if(liftZ<KraterZ+9.) { liftV=std::min(46.,liftV+(liftV<20.?17.:26.)*dt); liftX+=(Cx-liftX)*Traag(dt,.9); liftY+=(Cy-liftY)*Traag(dt,.9); }
    else if(liftZ<KraterZ+62.) liftV=Naar(liftV,44.,6.*dt); else liftV-=Val*dt;
    liftZ+=std::max(0.,liftV)*dt; 
    if(liftZ>KraterZ+9.) { const Punt weg=Lucht::Route(1).Op(60.); const double sturen=.5*dt; liftKoers=Rond(liftKoers+sturen*k.stuurt+std::clamp(Rond(std::atan2(weg.ahead.y,weg.ahead.x)-liftKoers)*1.1,-.8,.8)*dt*Zacht((liftZ-KraterZ-9.)/20.)*(1.-std::abs(k.stuurt)*.7)); }      // round to where the geese will be
    if(liftV<=0.) {
        // On top of the cloud he floats for a moment: the whole archipelago lies below him.
        if(zweeft==0.) { k.Tell(Zeg::Zweef,{liftX,liftY,liftZ}); k.juich=2.6; k.gedaan|=2u; }
        zweeft+=dt; liftV=0.; if(zweeft>1.5 || (zweeft>.35 && k.drukt)) k.Vliegt=true;
    }
}

// Whoever hops into the mouth of the chimney floats down on the steam, along the rings of crystal, out of the vault and softly onto the stone.
void Berg::Daal(Kern& k,Game& g,double dt)
{
    const Pose& p=g.fleet[size_t(Foot)];
    if(k.on==Rit::Geen) {
        if(g.active!=Foot || g.Hauled() || p.z>KegelTop-2. || p.z<Vloer0+Hoog0-1. || std::hypot(p.x-Cx,p.y-Cy)>PijpR+1.) return;
        liftKoers=p.yaw; liftX=p.x; liftY=p.y; liftZ=p.z; liftV=std::clamp(p.vz,-16.,0.); zweeft=0.; k.Stap(g,Rit::Daal); k.Tell(Zeg::Zweef,{liftX,liftY,liftZ}); k.juich=2.;
    }
    if(k.on!=Rit::Daal) return;
    const double steen=SchijfZ+.55+steenZ,over=std::max(0.,liftZ-steen);
    liftV=Naar(liftV,-std::clamp(.7+over*.55,.7,liftZ>Vloer0+Hoog0?15.:11.),(over<20.?14.:7.)*dt); liftZ=std::max(steen,liftZ+liftV*dt); zweeft+=dt;
    liftX+=(Cx-liftX)*Traag(dt,.6); liftY+=(Cy-liftY)*Traag(dt,.6); liftKoers=Rond(liftKoers+(.42+.9*k.stuurt)*dt*Zacht(over/8.));      // round slowly, so that he sees everything
    if(over<=.02) { k.gedaan|=16u; k.Tell(Zeg::Neer,{Cx,Cy,steen},.6); k.Los(g,{liftX,liftY,steen},liftKoers,0.,0.); g.airborne=false; }
}

// ---------------------------------------------------------------- the big crystals, and the vault that sings back
void Berg::Tik(Kern& k,int i,bool mijn)
{
    klokGloed[size_t(i)]=1.f; const V q=Klok(i); k.Tell(Zeg::Toon,{q.x,q.y,q.z+1.6},1.4,Ladder[i],100+i);
    if(zingt<0) { if(stil>4.) { wijsje.clear(); maat.clear(); } if(wijsje.size()<14) { maat.push_back(wijsje.empty()?0.:std::clamp(stil,.16,1.1)); wijsje.push_back(i); } } stil=0.;
    if(mijn && k.praat) k.woorden.push_back({Kern::WTik,i});
}
void Berg::Zang(Kern& k,double dt)
{
    for(float& f:klokGloed) f=float(std::max(0.,f-dt*.7));
    for(float& f:bovenGloed) f=float(std::max(0.,f-dt*.6));
    stil+=dt;
    for(int i=0;i<Klokken;i++) {
        const V q=Klok(i); double& dicht=klokDicht[size_t(i)]; dicht=std::max(0.,dicht-dt); const double d=std::hypot(k.hij.at.x-q.x,k.hij.at.y-q.y); const bool raakt=k.hij.voet && d<1.75 && std::abs(k.hij.at.z-q.z)<2.6;
        if(raakt) { if(dicht<=0. || k.drukt) { Tik(k,i,true); } dicht=.35; }      // he touches it; standing against it makes no sound, a hop does
    }
    if(zingt<0) { if(wijsje.size()>=3 && stil>1.7) { zingt=0; zingtOver=.0; } return; }
    if((zingtOver-=dt)>0.) return;
    if(zingt>=int(wijsje.size())) { const bool lang=wijsje.size()>=5; zingt=-1; wijsje.clear(); maat.clear(); stil=9.; k.gedaan|=4u; if(lang) { tevreden=1.; spint=3.; Wakker(k,5.,false); } return; }
    const int i=wijsje[size_t(zingt)]; bovenGloed[size_t(i)]=1.f; k.Tell(Zeg::Echo,Boven(i),1.,Ladder[i],100+i); ++zingt; zingtOver=zingt<int(maat.size())?maat[size_t(zingt)]:.7;
}

// ---------------------------------------------------------------- the little sparks
void Berg::Vonkjes(Kern& k,Game& g,const Control& c,double dt)
{
    (void)c; const Pose& p=g.Player();
    if(!gelegd) { gelegd=true; for(int i=0;i<Vonken;i++) { Vonk& v=vonk[size_t(i)]; const double h=(205.-i*11.5)*Rad; const V q=Grond(Oever(h)+3.5+k.Kies(0.,7.),h); v.x=v.doelX=q.x; v.y=v.doelY=q.y; v.z=q.z; v.yaw=k.Kies(-3.,3.); v.wacht=k.Kies(0.,3.); } }
    const bool springt=k.hij.voet && k.hij.lucht && p.vz>3.; achterHem=0; const bool danst=stil<2.2 || zingt>=0;
    for(int i=0;i<Vonken;i++) {
        Vonk& v=vonk[size_t(i)]; const double x=k.hij.at.x-v.x,y=k.hij.at.y-v.y,d=std::hypot(x,y); const bool dichtbij=inZaal && k.hij.voet && std::abs(k.hij.at.z-v.z)<6. && k.hij.at.z<Vloer0+12.;
        v.blij=std::max(0.,v.blij-dt); v.schrik=std::max(0.,v.schrik-dt); v.wacht-=dt; double snel=1.7;
        if(v.bad>0.) {      // in its bath of lava, up to the eyes; then out again
            v.bad-=dt; v.z=Lava0-.32+.09*std::sin(k.klok*2.6+i); v.yaw+=dt*.7; if(v.bad>0.) continue;
            const double h=std::atan2(v.y-Cy,v.x-Cx); const V q=Grond(Oever(h)+3.+k.Kies(0.,3.),h); v.doelX=q.x; v.doelY=q.y; v.vz=6.5; v.z=Lava0; k.Tell(Zeg::Plop,{v.x,v.y,v.z},1.,0,i); }
        if(dichtbij && d<1.05 && v.schrik<=0.) {      // got you: it giggles and jumps into the lake
            v.schrik=6.; v.blij=2.; k.Tell(Zeg::Giechel,{v.x,v.y,v.z+.5},1.,i%4,i); const double h=std::atan2(v.y-Cy,v.x-Cx); const V q=Grond(Oever(h)-4.5,h); v.doelX=q.x; v.doelY=q.y; v.vz=5.6; v.volgt=-1; v.bad=-1.; }
        if(v.bad==0. && v.schrik<=0.) {
            if(dichtbij && d<15. && achterHem<6) {      // in a row behind him
                const int nr=achterHem++; if(v.volgt!=nr) v.volgt=nr; const double ver=2.1+1.05*nr,w=k.hij.yaw+.32*std::sin(k.klok*1.3+nr); v.doelX=k.hij.at.x-std::cos(w)*ver; v.doelY=k.hij.at.y-std::sin(w)*ver; snel=std::clamp(std::hypot(v.doelX-v.x,v.doelY-v.y)*1.7,0.,7.5);
                if(springt && v.vz==0. && v.wacht<=0.) { v.vz=5.2+.3*nr; v.wacht=.35; }
            } else { v.volgt=-1; if(v.wacht<=0.) { v.wacht=k.Kies(1.5,5.); const double h=std::atan2(v.y-Cy,v.x-Cx)+k.Kies(-.12,.12); if(k.Kies(0.,1.)<.12 && !danst) { const V q=Grond(Oever(h)-4.,h); v.doelX=q.x; v.doelY=q.y; v.bad=-1.; v.vz=5.; } else { const V q=Grond(Oever(h)+2.6+k.Kies(0.,9.),h); v.doelX=q.x; v.doelY=q.y; } } }
        }
        // It hops along: every step is a little jump, and to music a higher one.
        const double ex=v.doelX-v.x,ey=v.doelY-v.y,ver=std::hypot(ex,ey); if(v.bad<0.) snel=5.; const double stap=ver>.12?std::min(ver,snel*dt):0.;
        if(stap>0.) { double nx=v.x+ex/ver*stap,ny=v.y+ey/ver*stap,s,u,w; if(OpDraak(nx,ny,.6,s,u,w)) { const double r=std::hypot(nx-Cx,ny-Cy),h=std::atan2(ny-Cy,nx-Cx); const Plat q=Pool(r+(w<0.?-3.:3.)*dt,h); nx=q.x; ny=q.y; if(w<0. && u>-2.) { v.doelX+=(Cx-v.doelX)*.02; v.doelY+=(Cy-v.doelY)*.02; } } if(v.bad==0. && InLava(nx,ny)) { v.doelX=v.x; v.doelY=v.y; } else { v.x=nx; v.y=ny; } v.yaw=Rond(v.yaw+Rond(std::atan2(ey,ex)-v.yaw)*Traag(dt,9.)); }
        else if(dichtbij && d<20.) v.yaw=Rond(v.yaw+Rond(std::atan2(y,x)-v.yaw)*Traag(dt,5.));      // it looks at him
        const double vloer=Vloer(v.x,v.y); if(v.vz==0. && v.z<=vloer+.02 && v.bad==0. && (stap>0. || danst || v.blij>0. || (trein.v>4. && trein.s>Rails().zaal0))) v.vz=danst?4.4:2.3+.5*std::min(1.,snel/6.);
        if(v.vz!=0. || v.z>vloer+.02) { v.vz-=17.*dt; v.z+=v.vz*dt; if(v.z<=vloer) { v.z=vloer; v.vz=0.; if(v.bad<0. && InLava(v.x,v.y)) { v.bad=k.Kies(2.5,5.); k.Tell(Zeg::Plop,{v.x,v.y,v.z},1.,1,i); } } } else v.z=vloer;
        { const double r=std::hypot(v.x-Cx,v.y-Cy),h=std::atan2(v.y-Cy,v.x-Cx),muur=Wand(h)-1.4; if(r>muur) { const Plat q=Pool(muur,h); v.x=q.x; v.y=q.y; } }      // never into the wall
        if(v.bad<0. && ver<.12) v.bad=v.vz==0. && !InLava(v.x,v.y)?0.:v.bad;
    }
}

void Berg::Step(Kern& k,Game& g,const Control& c,double dt)
{
    hier=k.on==Rit::Trein || k.on==Rit::Lift || k.on==Rit::Daal || k.Iemand([](const V& p) { return std::hypot(p.x-Cx,p.y-Cy)<640.; });
    k.Leidt=g.words.Leads(); k.praat=g.words.on; k.stuurt=std::clamp(c.steer,-1.,1.);
    if(!hier) { deur=0.; return; }
    // The mouth of stone opens long before he stands in front of it, and it never shuts on anybody.
    const Plat poort=Voor(PoortR,0.); const bool wil=k.Iemand([&](const V& p) { return std::hypot(p.x-poort.x,p.y-poort.y)<58. && p.z<60.; }) || (k.on==Rit::Trein && trein.s<30.);
    if(wil!=deurWil) { deurWil=wil; k.Tell(wil?Zeg::Deur:Zeg::DeurDicht,{poort.x,poort.y,VoorZ+4.}); }
    deur=Naar(deur,wil?1.:0.,dt*(wil?.42:.20));
    const V& h=k.hij.at; inZaal=std::hypot(h.x-Cx,h.y-Cy)<Wand(std::atan2(h.y-Cy,h.x-Cx)) && h.z<Vloer0+Hoog0;
    Spoor(k,g,c,dt); Draak(k,dt); Lift(k,g,dt); Daal(k,g,dt); Zang(k,dt); Vonkjes(k,g,c,dt);
    if(k.Uit) { k.Uit=false; g.tocht.Drop(g); }
    if(k.Vliegt) { k.Vliegt=false; const double w=liftKoers; k.lucht.Op(k,g,Doek::Pak,1,{liftX,liftY,liftZ},w,16.,-1.); g.sound=Cue::Lift; }      // the wings unfold by themselves, and the geese show him the way to the trees
    Pose& p=g.fleet[size_t(Foot)];
    if(k.blaasHem) { k.blaasHem=false; if(k.on==Rit::Geen && g.active==Foot) { const double w=DraakH0-Pi_*.5-.16; p.yaw=Rond(w); p.speed=13.; p.vz=10.5; g.airborne=true; g.airTime=0.; k.Tell(Zeg::Blaas,Snuit()); k.juich=2.; } }
    // The bridge holds him: its low edge of stone stops whoever walks askew, and whoever walks towards it close beside its mouth is led onto it. A jump takes him over the edge: the lava is fun, but only when he wants it.
    if(k.on==Rit::Geen && g.active==Foot && inZaal && !g.airborne && !g.Hauled()) {
        const double c0=std::cos(Poort),s0=std::sin(Poort),dx=p.x-Cx,dy=p.y-Cy,u=dx*c0+dy*s0,w=-dx*s0+dy*c0,kant=w<0.?-1.:1.; double z=0.,nieuw=w;
        if(u<52. && OpBrug(u,w,z) && std::abs(p.z-z)<.8) nieuw=kant*std::min(std::abs(w),1.8);
        else if(u>50. && u<59. && std::abs(w)>1.4 && std::abs(w)<6. && p.speed>.5 && std::cos(p.yaw-Poort)<-.3) nieuw=w-kant*std::min(std::abs(w)-1.4,5.*dt);
        p.x=Cx+u*c0-nieuw*s0; p.y=Cy+u*s0+nieuw*c0; }
    const auto OpKrater=[&](const Pose& q) { if(!InKrater(q.x,q.y)) return false; const double top=KraterVloer(std::hypot(q.x-Cx,q.y-Cy)); return top<KraterZ+.4 && q.z>top-3. && q.z<top+.25 && Terrain(q.x,q.y)<top-.25; };
    // The lava is warm and as springy as a pudding: up he goes again, higher when he wants to.
    if(k.on==Rit::Geen && g.active==Foot && !g.Hauled() && !g.airborne && ((inZaal && p.z<Lava0+.3 && InLava(p.x,p.y)) || OpKrater(p))) { const bool hoger=c.up>.5 || c.jump; p.vz=hoger?12.5:8.6; g.airborne=true; g.airTime=0.; g.chute=g.skydive=false; p.speed=std::max(p.speed,8.); k.Tell(Zeg::Boing,{p.x,p.y,p.z},hoger?1.4:1.); k.juich=std::max(k.juich,.8); }
    // Hands off the keys: every bounce brings him nearer to the nearest shore. (With a key he goes where he likes.) Does something stand in his way, then the next bounce goes past it, on one side and then on the other.
    if(k.on==Rit::Geen && g.active==Foot && inZaal && g.airborne && g.airTime==0. && InLava(p.x,p.y) && p.z<Lava0+1.5 && std::abs(c.go-c.brake)+std::abs(c.steer)<.1) {
        const double r=std::hypot(p.x-Cx,p.y-Cy),h=std::atan2(p.y-Cy,p.x-Cx); const Plat q=Pool(r-Eiland(h)<Oever(h)-r?0.:Oever(h)+6.,h); 
        if(std::hypot(p.x-botsX,p.y-botsY)>2.) botsNee=0; else if(++botsNee>3) { botsNee=1; botsZij=-botsZij; }
        botsX=p.x; botsY=p.y; p.yaw=Rond(std::atan2(q.y-p.y,q.x-p.x)+botsZij*botsNee*.9); p.speed=std::max(p.speed,10.); }
}
}
