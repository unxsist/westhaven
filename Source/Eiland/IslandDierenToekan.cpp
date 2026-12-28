// The three toucans of the jungle (IslandDierenWild.h). They come and sit near him, look at him with one eye and then with the other, and clap with
// their bills, all three, when he whistles or honks. Whoever holds something good in his hand gets one of them on it: it throws the bite up in the air
// and catches it. (On his shoulder they hid him from himself: opSchouder.) And whoever drives or rides through their wood has
// them flying beside him, for as long as they like. No engine types.
#include "IslandDierenKudde.h"
#include "IslandSites.h"
#include <cstring>

namespace island
{
using namespace wildernis;
using Wild=Dieren::Wild;
namespace
{
// The palms on the quay of the big ship are no jungle.
bool Haven(double x,double y) { const Site* s=SiteAt(x,y,20.); return s && std::strcmp(s->name,"haven")==0; }
constexpr double SchouderHoog=1.03,Blijft=24.,Slok=2.1,Klein=.74;  // how long they fly along at most; how long a bite takes; how big they are: .40 m tall, like a real one
}

void Wild::Toekans(Game& g,Dieren& d,Vogel& o,int nth,double dt)
{
    const Zicht& h=d.him; const double dh=std::hypot(h.x-o.x,h.y-o.y); const bool dag=d.nightly<.45 && g.weather.now!=Climate::Storm && g.weather.snow<.2;
    if(nth==0) {
        schouderRust=std::max(0.,schouderRust-dt);
        if((oerKijkt-=dt)<0.) { oerKijkt=.7; const Streek s=Welk(g,h.x,h.y); oerwoud=s.oerwoud+(h.foot?.3:.7)*s.palm+.4*s.moeras>.5 && s.wit<.3 && !Haven(h.x,h.y) && h.z>-1. && h.z<Terrain(h.x,h.y)+45. && !g.space.Busy(); }
        // The bite: in its bill, up in the air, and down in one gulp.
        if(hapje.maat>0.) {
            hapje.t+=dt; const Vogel& w=vogels[size_t(Toekan+std::clamp(hapje.wie,0,2))]; const dino::V3 m=w.body.Mouth(); const double t=hapje.t-.55,op=.62; hapje.x=m.x; hapje.y=m.y; hapje.z=m.z;
            if(t>0. && t<op) hapje.z+=.62*4.*(t/op)*(1.-t/op); else if(t>=op) hapje.maat=std::max(0.,hapje.maat-dt*5.);
            if(!w.is) hapje.maat=0.;
        }
    }
    if(!o.is) {
        o.wait-=dt; if(!dag || !oerwoud || o.wait>0. || (nth>0 && (!vogels[Toekan].is || vogels[Toekan].clock<.5+.45*nth))) return;
        const Vogel& voor=vogels[Toekan]; double x,y,z; o.wait=1.5;
        if(!(nth==0?Tak(g,h.x+9.*std::cos(h.yaw),h.y+9.*std::sin(h.yaw),3.,24.,x,y,z):Tak(g,voor.tx,voor.ty,.9,8.,x,y,z))) return;
        const Vogel leeg; o=leeg; o.is=true; o.soort=2; o.luck=Rand(); o.body.Make(Breed::Toekan); o.at.scale=Klein; const double way=std::atan2(y-h.y,x-h.x)+(nth==0?(Rand()-.5)*1.4:.2*nth); o.x=x+44.*std::cos(way); o.y=y+44.*std::sin(way); o.z=std::max(z,Terrain(o.x,o.y))+9.; o.yaw=way+Pi; o.speed=8.; o.tx=x; o.ty=y; o.tz=z; o.doet=Vlucht::Vliegt; return;
    }
    o.clock+=dt; o.wait-=dt; o.call=std::max(0.,o.call-dt); o.lag=std::max(0.,o.lag-dt); o.feel={}; o.at.reach=0.; o.at.watching=false;
    const auto go=[&](double x,double y,double z,Vlucht dan,bool gone) { if(o.doet!=Vlucht::Vliegt && o.doet!=Vlucht::Samen) d.Tell(Zeg::Stem,o.x,o.y,o.z+.2,1.,Wilde+VogelStem+3); o.tx=x; o.ty=y; o.tz=z; o.straks=dan; o.heen=gone; o.doet=Vlucht::Vliegt; o.clock=0.; o.speed=std::max(o.speed,2.8); o.vz=std::max(o.vz,1.5); };
    const auto off=[&](bool gone,double ahead) { double x,y,z; const double way=ahead>0.?h.yaw+(Rand()-.5)*.9:std::atan2(o.y-h.y,o.x-h.x)+(Rand()-.5)*.8,r=ahead>0.?ahead:15.; if(!gone && Tak(g,h.x+r*std::cos(way),h.y+r*std::sin(way),.5,20.,x,y,z)) go(x,y,z,Vlucht::Zit,false); else go(o.x+66.*std::cos(way),o.y+66.*std::sin(way),o.z+13.,Vlucht::Zit,true); };
    const auto klap=[&](double hoelang) { o.call=hoelang; if(o.voices++%2==0 || nth==0) d.Tell(Zeg::Stem,o.x,o.y,o.z+.3,1.,Wilde+VogelStem+2); };
    const auto schouder=[&](double& x,double& y) { const double q=nth%2?-.17:.17; x=h.x+q*std::sin(h.yaw); y=h.y-q*std::cos(h.yaw); };
    // Something good in his hand: one of them comes for it, off its lamp or off his shoulder. A friend of his own who stands beside him goes first.
    const auto wil=[&]() {
        const Vogel& eerst=vogels[size_t(Toekan+toekWie)]; if(!d.Lekkers(g) || h.speed>=.8 || h.quiet<=.7 || hapje.maat>0. || (toekWie!=nth && eerst.is && std::hypot(eerst.x-h.x,eerst.y-h.y)<34. && !(eerst.doet==Vlucht::Vliegt && eerst.heen))) return false;
        for(int i=0;i<3;i++) { const Vogel& q=vogels[size_t(Toekan+i)]; if(i!=nth && q.is && (q.doet==Vlucht::Hand || (q.doet==Vlucht::Vliegt && q.straks==Vlucht::Hand))) return false; }
        for(const Dier& b:d.all) if(Dieren::Er(int(b.soort)) && b.zat<=0. && b.what!=Dieren::Doet::Slaapt && std::hypot(b.x-h.x,b.y-h.y)<17.+Dieren::Van(int(b.soort)).front*b.scale) return false;      // measured from its nose: a big one is still far off when it starts to come
        for(const Wezen& w:alle) if(w.is && w.zat<=0. && !w.mee && w.deep<.1 && w.volk!=int(Volk::Zeehond) && w.volk!=int(Volk::Otter) && std::hypot(w.x-h.x,w.y-h.y)<24.) return false;       // and so does a family that is just making up its mind
        return true; };
    if(!dag || (!oerwoud && dh>70.)) { if(o.doet!=Vlucht::Vliegt || !o.heen) off(true,0.); }
    // They hear him: first the nearest one, then the others.
    if(toeter>.25 && dh<60. && o.beurt==0) { o.beurt=1; o.lag=.6*std::max(0.,o.call)+.15+.02*dh+.16*nth; } if(o.beurt==1 && o.lag<=0.) { o.beurt=0; o.lag=2.4; klap(1.3); }
    o.feel.roar=o.call>0.?std::min(1.,o.call*3.):0.; if(o.call>0.) o.feel.happy=1.;
    // He goes fast through their wood: come on!
    const bool snel=h.speed>5.5 && h.z<Terrain(h.x,h.y)+22. && !h.flies && oerwoud && dag;
    if(snel && dh<48. && o.doet!=Vlucht::Samen && !(o.doet==Vlucht::Vliegt && o.heen) && o.beurt!=2) { o.doet=Vlucht::Samen; o.clock=0.; o.speed=std::max(o.speed,3.); o.vz=std::max(o.vz,1.2); o.lookX=o.speed*std::cos(o.yaw); o.lookY=o.speed*std::sin(o.yaw); if(nth==0) klap(.9); }
    if(o.doet==Vlucht::Samen) {
        const double c=std::cos(h.yaw),s=std::sin(h.yaw),ahead=4.4-1.9*nth+1.3*std::sin(o.clock*.7+nth*2.),off0=(nth%2?-1.:1.)*(3.3+.5*nth+.5*std::sin(o.clock*.9+o.luck*6.));
        const double gx=h.x+c*ahead-s*off0,gy=h.y+s*ahead+c*off0,dx=gx-o.x,dy=gy-o.y,far=std::hypot(dx,dy); double wx=c*h.speed+dx*1.5,wy=s*h.speed+dy*1.5; const double w=std::hypot(wx,wy),most=std::min(23.,h.speed+7.); if(w>most) { wx*=most/w; wy*=most/w; }
        o.lookX=Glad(o.lookX,wx,2.4,dt); o.lookY=Glad(o.lookY,wy,2.4,dt); o.x+=o.lookX*dt; o.y+=o.lookY*dt; o.speed=std::hypot(o.lookX,o.lookY);
        const double e=o.speed>.5?Rond(std::atan2(o.lookY,o.lookX)-o.yaw):0.,turn=std::clamp(e*5.,-2.6,2.6); o.yaw=Rond(o.yaw+turn*dt); o.bank=Glad(o.bank,std::clamp(turn*.5,-.7,.7),4.,dt);
        const double land=std::max(g.Floor(o.x,o.y,o.z+3.),g.Floor(o.x+o.lookX*.5,o.y+o.lookY*.5,o.z+3.)),hoog=std::max(h.z+2.1+.5*std::sin(o.clock*1.1+nth*1.7),land+1.5); o.vz=Glad(o.vz,std::clamp((hoog-o.z)*1.9,-4.,5.),4.,dt); o.z+=o.vz*dt;
        // Beat, beat, beat, and then a long glide: that is how they fly.
        o.pitch=Glad(o.pitch,std::clamp(o.vz*.06,-.2,.3),3.,dt); o.flap=Glad(o.flap,o.vz>.5 || std::fmod(o.clock+o.luck*2.,1.9)<1.15?.95:.05,6.,dt); o.feel.flap=o.flap; o.at.watching=std::fmod(o.clock+nth,3.4)<1.5; o.at.look={h.x,h.y,h.z+1.};
        if(o.wait<0. && far<12.) { o.wait=2.6+2.6*Rand(); klap(.8); }
        if(h.speed<3. || !oerwoud || !dag) { off(!oerwoud || !dag,6.); return; }
        if(o.clock>Blijft+2.5*nth || far>75. || h.flies) { off(false,30.); o.beurt=2; }
        return;
    }
    if(!snel && o.beurt==2) o.beurt=0;
    if(o.doet==Vlucht::Vliegt) {
        o.feel.flap=o.flap; o.at.watching=true; o.at.look={h.x,h.y,h.z+1.2};
        if(o.straks==Vlucht::Schouder || o.straks==Vlucht::Hand) {
            if(h.speed>3.4 || !h.foot || d.Busy() || (o.straks==Vlucht::Hand && !d.Lekkers(g))) { off(false,0.); return; }
            if(o.straks==Vlucht::Hand) { const dino::V3 q=d.Hand(); o.tx=q.x; o.ty=q.y; o.tz=q.z+.05; } else { schouder(o.tx,o.ty); o.tz=h.z+SchouderHoog; }
        }
        if(Zweeft(g,o,o.straks==Vlucht::Zit?9.:5.,dt)) {
            if(o.heen) { o.is=false; o.wait=14.+3.*nth; return; }
            o.doet=o.straks; o.clock=0.; o.wait=3.+5.*Rand(); o.tyaw=o.yaw;
            if(o.doet==Vlucht::Schouder) { d.cheer=std::max(d.cheer,.7); klap(.9); d.Tell(Zeg::Aai,h.x,h.y,h.z+1.4,.5,-1); }
            if(o.doet==Vlucht::Hand) { hapje={nth,0.,o.x,o.y,o.z,1.}; if(d.appel>0.) d.appel=0.; ++d.gegeten; d.laatst=-1; toekWie=(nth+1)%3; d.Tell(Zeg::Hap,o.x,o.y,o.z+.3,.7,-1); }
        }
        return;
    }
    o.feel.fold=1.; o.speed=o.vz=0.; o.bank=0.; o.pitch=0.;
    // One eye, and then the other: its head turns all at once.
    const auto oog=[&](double tel) { const double part=std::fmod(o.clock+o.luck*7.+nth*.8,tel),way=std::atan2(h.y-o.y,h.x-o.x)+(part<tel*.46?1.15:part<tel*.9?-1.15:0.); o.at.watching=true; o.at.look={o.x+5.*std::cos(way),o.y+5.*std::sin(way),o.z+.35+(h.z+1.-o.z)*std::min(1.,5./std::max(1.,dh))}; };
    const bool slokt=hapje.maat>0. && hapje.wie==nth;
    if(slokt || (o.doet==Vlucht::Hand && o.clock<Slok)) {
        // Up with it, its bill after it, open: got it.
        const double t=hapje.t; if(o.doet==Vlucht::Hand) { const dino::V3 q=d.Hand(); o.x=Glad(o.x,q.x,14.,dt); o.y=Glad(o.y,q.y,14.,dt); o.z=Glad(o.z,q.z+.05,14.,dt); o.yaw=Rond(o.yaw+std::clamp(Rond(h.yaw+2.5-o.yaw)*5.,-4.,4.)*dt); }
        o.at.watching=true; o.at.look={hapje.x+.6*std::cos(o.yaw),hapje.y+.6*std::sin(o.yaw),hapje.z+(t>.35 && t<1.2?1.1:0.)}; o.feel.open=t>.40 && t<1.16?1.:0.; o.feel.happy=1.; o.feel.chew=t>1.2?1.:0.;
        if(o.doet==Vlucht::Hand && (h.speed>3. || !h.foot)) off(false,0.);
        return;
    }
    if(o.doet==Vlucht::Hand) { if(o.clock<Slok+1.6 && h.speed<1.2 && h.foot) { oog(1.9); if(o.beurt!=3) { o.beurt=3; klap(1.); } return; } o.beurt=0; o.wait=16.; off(false,0.); return; }
    if(o.doet==Vlucht::Schouder) {
        schouder(o.x,o.y); o.z=h.z+SchouderHoog; o.yaw=Rond(o.yaw+std::clamp(Rond(h.yaw-o.yaw)*9.,-9.,9.)*dt); o.feel.happy=.6;
        const double part=std::fmod(o.clock+2.*nth,8.); if(part<2.4) { o.at.watching=true; o.at.look={h.x+.3*std::cos(h.yaw),h.y+.3*std::sin(h.yaw),h.z+1.15}; } else { const double q=h.yaw+1.1*std::sin(o.clock*.9+nth*2.); o.at.watching=true; o.at.look={h.x+9.*std::cos(q),h.y+9.*std::sin(q),h.z+1.4}; }
        if(o.wait<0.) { o.wait=6.+6.*Rand(); klap(.8); }
        if(o.clock>.9 && wil()) { const dino::V3 q=d.Hand(); go(q.x,q.y,q.z+.05,Vlucht::Hand,false); return; }                  // down his arm, to his hand
        if(h.speed>4.4 || !h.foot || d.Busy() || g.airborne || o.clock>8.+3.*o.luck) off(false,h.foot?7.:0.);                       // a short visit
        return;
    }
    // On its lamp, its wall or its rock.
    if(dh>80.) { off(!oerwoud || Rand()<.4,18.); return; }
    if(dh>34. && h.quiet>2. && o.clock>3.+nth && oerwoud) { off(false,11.+3.*nth); return; }                                 // he walked on and stands still again: they come after him
    if(dh<40.) oog(2.7+.5*o.luck); else o.at.watching=false;
    o.yaw=Rond(o.yaw+std::clamp(Rond(std::atan2(h.y-o.y,h.x-o.x)+(o.luck>.5?.9:-.9)-o.yaw),-.5,.5)*std::min(1.,dt*1.4));
    if(d.Lijn(o.x,o.y,o.z+.2)<3.1) { off(false,9.+3.*nth); return; }                                                       // between the lens and him: somewhere else
    if(lawaai>14. && dh<8.) { o.wait=2.; off(false,9.+3.*nth); return; }                                                    // he runs at them: a little further on, and there they look round
    if(o.wait<0. && o.beurt==0) { o.wait=7.+8.*Rand(); if(nth==0 || Rand()<.4) { klap(.9); for(int i=0;i<3;i++) { Vogel& q=vogels[size_t(Toekan+i)]; if(i!=nth && q.is && q.doet==Vlucht::Zit && q.beurt==0) { q.beurt=1; q.lag=.45+.35*i; } } } }
    if(!h.foot || d.Busy() || g.airborne || o.clock<1.2 || dh>34.) return;
    if(wil()) { const dino::V3 q=d.Hand(); go(q.x,q.y,q.z+.05,Vlucht::Hand,false); return; }
    // On his shoulder: now and then, one of them, by turns on the left and on the right, and only out in the wood: not on a quay, a floor or a road.
    const auto erop=[&](const Vogel& q) { return q.is && (q.doet==Vlucht::Schouder || (q.doet==Vlucht::Vliegt && !q.heen && q.straks==Vlucht::Schouder)); };
    if(opSchouder && nth==schouderWie && !erop(vogels[size_t(Toekan+1-nth)]) && schouderRust<=0. && h.quiet>10. && !d.Lekkers(g) && h.z<Terrain(h.x,h.y)+.4 && !(g.paved && g.paved(h.x,h.y,h.z)) && !Reserved(h.x,h.y)) { schouderRust=170.+120.*Rand(); schouderWie=1-schouderWie; double x=0.,y=0.; schouder(x,y); go(x,y,h.z+SchouderHoog,Vlucht::Schouder,false); }
}
}
