// The mixer: see IslandKlank.h. No engine types, and nothing here may wait, allocate or read a file while it plays.
#include "IslandKlank.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <utility>

namespace klank
{
namespace
{
constexpr float Second=float(Rate), Turn=6.2831853f;
constexpr int Tank[Lines]={1327,1613,1867,2053,2251,2399,2617,2903};      // moments: 28 to 60 ms, no common measure
constexpr int Pass[2]={557,1117};
constexpr uint32_t Long=65536;                        // the early answers and the far echo: 1.36 s

float Clip(float v,float lo,float hi) { return v<lo?lo:v>hi?hi:v; }
// The part of the way a value goes in one step when it takes `seconds` to come close.
float Way(float seconds,int count) { return 1.f-std::exp(-float(count)/(seconds*Second)); }
// A tone above which it gets softer, as the part a one-step filter lets through.
float Pore(float hz) { return hz>=19000.f?1.f:1.f-std::exp(-Turn*std::max(20.f,hz)/Second); }

// Between four neighbours: twice as fine as the recording without losing its high tones.
float Bend(float a,float b,float c,float d,float f)
{
    const float p=.5f*(c-a), q=a-2.5f*b+2.f*c-.5f*d, r=.5f*(d-a)+1.5f*(b-c);
    return ((r*f+q)*f+p)*f+b;
}
constexpr float Unit=1.f/32768.f;
// Once through: silence before the beginning and after the end.
float Once(const Wave& w,double at)
{
    const int i=int(std::floor(at));
    if(i<-2 || i>w.frames) return 0.f;
    const auto g=[&](int k) { return k>=0 && k<w.frames?float(w.data[k]):0.f; };
    return Bend(g(i-1),g(i),g(i+1),g(i+2),float(at-i))*Unit;
}
// Round and round between `start` and `start+frames`.
float Round(const int16_t* data,int start,int frames,double at)
{
    const int i=int(at);
    const float f=float(at-i);
    if(i>0 && i+2<frames) { const int16_t* p=data+start+i; return Bend(p[-1],p[0],p[1],p[2],f)*Unit; }
    const auto g=[&](int k) { return float(data[start+(k%frames+frames)%frames]); };
    return Bend(g(i-1),g(i),g(i+1),g(i+2),f)*Unit;
}
}

Mixer::Mixer()
{
    queue=std::make_unique<Order[]>(Room4);
    active.reserve(Slots);
    waves.reserve(1024);
    for(int i=0;i<Lines;i++) tank[size_t(i)].assign(size_t(Tank[i]),0.f);
    for(int i=0;i<2;i++) pass[size_t(i)].assign(size_t(Pass[i]),0.f);
    early.assign(Long,0.f);
    deckAt[0]=0; deckAt[1]=0;
}

bool Read(const uint8_t* b,size_t size,Tune& t)
{
    const auto word=[&](size_t at) { return uint32_t(b[at])|uint32_t(b[at+1])<<8|uint32_t(b[at+2])<<16|uint32_t(b[at+3])<<24; };
    const auto real=[&](size_t at) { const uint32_t w=word(at); float f; std::memcpy(&f,&w,4); return f; };
    if(size<44 || std::memcmp(b,"RIFF",4) || std::memcmp(b+8,"WAVE",4)) return false;
    bool plain=false;
    t.data.clear(); t.layers.clear();
    for(size_t at=12;at+8<=size;) {
        const size_t n=word(at+4), in=at+8;
        if(n>size-in) return false;
        if(!std::memcmp(b+at,"fmt ",4) && n>=16) {
            t.channels=b[in+2]; t.rate=float(word(in+4));
            plain=b[in]==1 && (t.channels==1 || t.channels==2) && b[in+14]==16 && t.rate>=8000.f && t.rate<=96000.f;
        } else if(!std::memcmp(b+at,"klnk",4) && n>=4) {
            const size_t many=word(in);
            if(many>64 || n<4+many*20) return false;
            for(size_t k=0;k<many;k++) { const size_t r=in+4+k*20; t.layers.push_back({real(r),real(r+4),int(word(r+8)),int(word(r+12)),word(r+16)!=0}); }
        } else if(!std::memcmp(b+at,"data",4)) {
            if(!plain || n<4) return false;
            t.data.resize(n/2); std::memcpy(t.data.data(),b+in,n/2*2);
        }
        at=in+n+(n&1);
    }
    for(const Layer& y:t.layers) if(y.start<0 || y.frames<64 || size_t(y.start)+size_t(y.frames)>t.data.size() || y.cycles<1.f || y.rpm<=0.f) return false;
    return !t.data.empty();
}

int Mixer::AddEngine(Engine engine)
{
    const auto slow=[](const Layer& a,const Layer& b) { return a.rpm<b.rpm; };
    std::sort(engine.pull.begin(),engine.pull.end(),slow);
    std::sort(engine.coast.begin(),engine.coast.end(),slow);
    engines.push_back(std::move(engine));
    return int(engines.size())-1;
}

// ---------------------------------------------------------------- the queue

bool Mixer::Send(const Order& order)
{
    const uint32_t at=wrote.load(std::memory_order_relaxed);
    if(at-read.load(std::memory_order_acquire)>=Room4) return false;
    queue[at%Room4]=order;
    wrote.store(at+1,std::memory_order_release);
    return true;
}
bool Mixer::Shot(int wave,float gain,float rate,float pan,Bus bus,float cut,float sent,float delay,float thumps)
{
    if(half>0 && bus==Bus::World) return true;
    Order o; o.what=Do::Shot; o.bus=bus; o.id=wave; o.v={gain,rate,pan,cut,sent,delay,thumps};
    return Send(o);
}
bool Mixer::Loop(int slot,int wave,float gain,float rate,float pan,Bus bus,float cut,float sent,bool wander)
{
    Order o; o.what=Do::Loop; o.bus=bus; o.slot=uint16_t(slot); o.id=wave; o.more=wander?1:0; o.v={gain,rate,pan,cut,sent};
    return Send(o);
}
bool Mixer::Motor(int which,const Rev& r)
{
    Order o; o.what=Do::Motor; o.slot=uint16_t(which); o.id=half>0 && which>0?-1:r.engine;      // the first is his own
    o.v={r.gain,r.rpm,r.load,r.pan,r.cut,r.send,r.turbo,r.turboHz,r.whine,r.whineHz,r.breath};
    return Send(o);
}
bool Mixer::Pops(int which,float perSecond,float seconds,float gain)
{
    Order o; o.what=Do::Pops; o.slot=uint16_t(which); o.v={perSecond,seconds,gain};
    return Send(o);
}
bool Mixer::Place(const Room& r)
{
    Order o; o.what=Do::Place;
    o.v={r.wet,r.seconds,r.dull,r.slap,r.slapTime,r.echo,r.echoTime,r.nearCut,r.worldCut,r.nearGain,r.worldGain};
    return Send(o);
}
bool Mixer::Volume(float ofMusic,float ofGame)
{
    lastMusic=ofMusic; lastGame=ofGame;
    Order o; o.what=Do::Volume; o.v={ofMusic,ofGame,half<0?-.22f:half>0?.5f:0.f,half>0?.56f:1.f,half>0?0.f:1.f};
    return Send(o);
}
void Mixer::Half(int which)
{
    which=which<0?-1:which>0?1:0;
    if(which==half) return;
    half=which; Volume(lastMusic,lastGame);
}

void Mixer::Take(const Order& o)
{
    switch(o.what) {
    case Do::Shot: {
        if(o.id<0 || o.id>=int(waves.size()) || !waves[size_t(o.id)].frames || o.v[0]<=.002f) return;
        // A free voice, or else the one that is missed the least.
        Voice* best=nullptr; float least=1.e9f;
        for(Voice& v:shots) {
            if(v.wave<0) { best=&v; break; }
            const float left=1.f-float(v.at/std::max(1,waves[size_t(v.wave)].frames)), worth=v.gain*(.15f+left)+(v.age<Rate/20?.4f:0.f)+(v.bus==Bus::Screen?1.f:0.f);
            if(worth<least) { least=worth; best=&v; }
        }
        if(best->wave>=0 && o.v[0]<least) return;
        Voice& v=*best; v=Voice();
        const Wave& w=waves[size_t(o.id)];
        const float pan=Clip(o.v[2],-1.f,1.f), away=std::abs(pan);
        v.wave=o.id; v.bus=o.bus; v.gain=o.v[0];
        v.step=Clip(o.v[1],.2f,4.f)*w.rate/Second;
        // To one side: that ear a little louder, the other softer, duller and up to half a millisecond later.
        const float loud=1.f+.12f*away, soft=1.f-.74f*away;
        v.left=pan>0.f?soft:loud; v.right=pan>0.f?loud:soft;
        v.lag[pan>0.f?0:1]=int(27.f*away);
        v.cut=Pore(o.v[3]); v.far=Pore(19000.f-15200.f*std::sqrt(away)); if(away<.02f) v.far=1.f;
        v.send=o.v[4]; v.wait=int(o.v[5]*Second); v.thump=o.v[6];
        return;
    }
    case Do::Loop: {
        if(o.slot>=Slots) return;
        Hold& h=holds[o.slot];
        const bool sounds=o.id>=0 && o.id<int(waves.size()) && waves[size_t(o.id)].frames>8 && o.v[0]>0.f;
        if(!sounds) { h.aim=0.f; return; }
        const bool fresh=h.wave<0 || h.wave!=o.id;
        if(fresh && h.wave>=0 && h.gain>.01f) { h.aim=0.f; return; }      // another recording: this one fades first
        if(fresh) {
            const bool listed=std::find(active.begin(),active.end(),int(o.slot))!=active.end();
            const int n=waves[size_t(o.id)].frames;
            h=Hold(); h.wave=o.id; h.wander=o.more!=0;
            h.heads[0].at=h.wander?double(Luck())*(n-1):0.; h.heads[1].at=0.; h.stay=int((5.f+7.f*Luck())*Second);
            h.rate=o.v[1]; h.pan=o.v[2]; h.cut=Pore(o.v[3]);
            if(!listed) active.push_back(int(o.slot));
        }
        h.bus=o.bus; h.aim=Clip(o.v[0],0.f,2.f); h.rateAim=Clip(o.v[1],.2f,4.f); h.panAim=Clip(o.v[2],-1.f,1.f); h.cutAim=Pore(o.v[3]); h.send=o.v[4];
        return;
    }
    case Do::Motor: {
        if(o.slot>=Motors) return;
        Rev& r=motors[o.slot].aim;
        r.engine=o.id<int(engines.size())?o.id:-1;
        r.gain=o.v[0]; r.rpm=Clip(o.v[1],60.f,24000.f); r.load=Clip(o.v[2],0.f,1.f); r.pan=Clip(o.v[3],-1.f,1.f); r.cut=o.v[4]; r.send=o.v[5];
        r.turbo=o.v[6]; r.turboHz=o.v[7]; r.whine=o.v[8]; r.whineHz=o.v[9]; r.breath=o.v[10];
        return;
    }
    case Do::Pops: {
        if(o.slot>=Motors) return;
        Running& m=motors[o.slot]; m.popRate=o.v[0]; m.popLeft=m.popFade=std::max(.01f,o.v[1]); m.popGain=o.v[2];
        return;
    }
    case Do::Place:
        there.wet=o.v[0]; there.seconds=Clip(o.v[1],.1f,8.f); there.dull=o.v[2]; there.slap=o.v[3]; there.slapTime=Clip(o.v[4],.004f,.5f);
        there.echo=o.v[5]; there.echoTime=Clip(o.v[6],.05f,1.3f); there.nearCut=o.v[7]; there.worldCut=o.v[8]; there.nearGain=o.v[9]; there.worldGain=o.v[10];
        return;
    case Do::Speak:
        line=o.data; lineFrames=o.frames; lineAt=0.; lineGain=1.f; lineCut=false; lineTag=uint32_t(o.id); lineStep=o.v[0]/Second;
        return;
    case Do::Quiet: lineCut=true; return;
    case Do::Music: {
        Deck& d=decks[o.slot&1];
        if(o.data) { d.data=o.data; d.frames=o.frames; d.channels=o.more==1?1:2; d.step=o.v[1]/Second; d.at=double(o.v[2])*o.v[1]; d.level=0.f; if(d.at>=d.frames) d.at=0.; }
        else if(o.id==-2) d.data=nullptr;
        d.aim=o.v[0];
        return;
    }
    case Do::Organ:
        if(o.data!=organ.data) { if(organ.level>.01f && organ.data) { organ.aim=0.f; return; } organ=Deck(); organ.data=o.data; organ.frames=o.frames; organ.channels=o.more==1?1:2; organ.step=o.v[1]/Second; }
        organ.aim=o.v[0];
        return;
    case Do::Volume: musicAim=o.v[0]; hearAim=o.v[1]; leanAim=o.v[2]; ownAim=o.v[3]; theirsAim=o.v[4]; return;
    case Do::Clear: for(Voice& v:shots) v.wave=-1; for(Hold& h:holds) h.aim=0.f; return;
    }
}

void Mixer::Close()
{
    open.store(false);
    while(inside.load()) {}
}

// ---------------------------------------------------------------- the parts of a block

void Mixer::Shots(int count)
{
    int busy=0;
    for(Voice& v:shots) {
        if(v.wave<0) continue;
        busy++;
        if(v.bus!=Bus::Screen && hear<.002f && hearAim<=0.f) continue;      // the game stands still
        int from=0;
        if(v.wait>0) { if(v.wait>=count) { v.wait-=count; continue; } from=v.wait; v.wait=0; }
        if(!v.age && v.thump>0.f) thump=std::max(thump,v.thump);
        v.age+=count;
        const Wave& w=waves[size_t(v.wave)];
        float* sides[2]={Of(v.bus,0),Of(v.bus,1)};
        const float gains[2]={v.gain*v.left,v.gain*v.right};
        const float pores[2]={v.left<v.right?std::min(v.cut,v.far):v.cut,v.right<v.left?std::min(v.cut,v.far):v.cut};
        const bool plain=v.lag[0]==0 && v.lag[1]==0 && v.left==v.right;
        for(int i=from;i<count;i++) {
            const double at=v.at+double(v.step)*(i-from);
            const float x=Once(w,at), y=plain?x:Once(w,at-double(v.step)*(v.lag[0]+v.lag[1]));
            const float a=v.lag[0]?y:x, b=v.lag[0]?x:y;
            v.low[0]+=(a-v.low[0])*pores[0]; v.low[1]+=(b-v.low[1])*pores[1];
            sides[0][i]+=v.low[0]*gains[0]; sides[1][i]+=v.low[1]*gains[1];
            send[size_t(i)]+=(v.low[0]+v.low[1])*.5f*v.gain*v.send;
        }
        v.at+=double(v.step)*(count-from);
        if(v.at>w.frames+60) v.wave=-1;
    }
    busyVoices.store(busy,std::memory_order_relaxed);
}

void Mixer::Loops(int count)
{
    const bool still=hear<.002f && hearAim<=0.f;                            // the game stands still: only what belongs to a screen goes on
    const float swell=Way(.12f,count), slide=Way(.06f,count), under=1.f-.5f*thump;
    for(size_t k=active.size();k-->0;) {
        Hold& h=holds[size_t(active[k])];
        if(still && h.bus!=Bus::Screen) continue;
        const Wave& w=waves[size_t(h.wave)];
        const float g0=h.gain, r0=h.rate, p0=h.pan;
        h.gain+=(h.aim*(h.bus==Bus::World?theirs:1.f)-h.gain)*swell; h.rate+=(h.rateAim-h.rate)*slide; h.pan+=(h.panAim-h.pan)*slide; h.cut+=(h.cutAim-h.cut)*slide;
        if(h.aim<=0.f && h.gain<.0006f) { h.wave=-1; h.gain=0.f; active[k]=active.back(); active.pop_back(); continue; }
        const float inv=1.f/float(count), dg=(h.gain-g0)*inv*under, step0=r0*w.rate/Second, ds=(h.rate-r0)*w.rate/Second*inv;
        const auto side=[](float pan,int ear) { const float a=std::abs(pan); return (pan>0.f)==(ear==1)?1.f+.12f*a:1.f-.7f*a; };
        const float l0=side(p0,0), l1=side(h.pan,0), q0=side(p0,1), q1=side(h.pan,1);
        float *left=Of(h.bus,0), *right=Of(h.bus,1);
        if(h.wander && w.frames>int(w.rate*4.f)) {
            h.stay-=count;
            if(h.stay<=0) { h.stay=int((6.f+9.f*Luck())*Second); h.live^=1; h.heads[h.live].at=double(Luck())*(w.frames-1); h.turn=0.f; }
        }
        const float t0=h.turn; h.turn=std::min(1.f,h.turn+float(count)/(1.6f*Second));
        const bool two=t0<1.f;
        const float inA=two?std::sin(t0*Turn*.25f):1.f, inB=two?std::sin(h.turn*Turn*.25f):1.f, outA=two?std::cos(t0*Turn*.25f):0.f, outB=two?std::cos(h.turn*Turn*.25f):0.f;
        double at=h.heads[h.live].at, old=h.heads[h.live^1].at;
        float step=step0, gain=g0*under;
        for(int i=0;i<count;i++) {
            const float f=float(i)*inv;
            float x=Round(w.data,0,w.frames,at);
            if(two) { x=x*(inA+(inB-inA)*f)+Round(w.data,0,w.frames,old)*(outA+(outB-outA)*f); old+=double(step); if(old>=w.frames) old-=w.frames; }
            at+=double(step); if(at>=w.frames) at-=w.frames;
            h.low[0]+=(x-h.low[0])*h.cut;
            const float y=h.low[0]*gain;
            left[i]+=y*(l0+(l1-l0)*f); right[i]+=y*(q0+(q1-q0)*f);
            send[size_t(i)]+=y*h.send;
            step+=ds; gain+=dg;
        }
        h.heads[h.live].at=at; h.heads[h.live^1].at=old;
    }
}

void Mixer::Engines(int count)
{
    if(hear<.002f && hearAim<=0.f) return;
    const float quick=Way(.018f,count), calm=Way(.035f,count), under=1.f-.45f*thump, inv=1.f/float(count);
    for(int k=0;k<Motors;k++) {
        Running& m=motors[size_t(k)];
        // Another engine: the old one is out in a moment, then the new one starts.
        const bool same=m.engine==m.aim.engine;
        const float fade0=m.fade;
        m.fade+=((same && m.engine>=0 && m.aim.gain>0.f?1.f:0.f)-m.fade)*Way(same?.03f:.012f,count);
        if(!same && m.fade<.01f) { m.engine=m.aim.engine; m.now=m.aim; m.now.gain=0.f; m.fade=0.f; }
        if(m.popLeft>0.f) {
            m.popLeft-=float(count)/Second;
            const float left=std::max(0.f,m.popLeft/m.popFade);
            if(!pops.empty() && Luck()<m.popRate*(.25f+.75f*left)*float(count)/Second) {
                Order o; o.what=Do::Shot; o.id=pops[size_t(Luck()*.9999f*float(pops.size()))];
                const float size=.3f+.7f*Luck();
                o.v={m.popGain*size*(.4f+.6f*left),.85f+.4f*Luck(),m.now.pan+.16f*(Luck()-.5f),m.now.cut,.35f,Luck()*.0013f,0.f};
                Take(o);
            }
        }
        if(m.engine<0 || (fade0<.001f && m.fade<.001f)) continue;
        const Engine& e=engines[size_t(m.engine)];
        if(Luck()<.02f) m.wanderAim=Luck()*2.f-1.f;                   // no engine turns perfectly even
        m.wander+=(m.wanderAim-m.wander)*Way(.09f,count);
        const Rev was=m.now;
        m.now.gain+=(m.aim.gain-m.now.gain)*calm; m.now.rpm+=(m.aim.rpm-m.now.rpm)*quick; m.now.load+=(m.aim.load-m.now.load)*calm;
        m.now.pan+=(m.aim.pan-m.now.pan)*calm; m.now.cut+=(m.aim.cut-m.now.cut)*calm; m.now.send=m.aim.send;
        m.now.turbo+=(m.aim.turbo-m.now.turbo)*calm; m.now.turboHz+=(m.aim.turboHz-m.now.turboHz)*calm;
        m.now.whine+=(m.aim.whine-m.now.whine)*calm; m.now.whineHz+=(m.aim.whineHz-m.now.whineHz)*quick; m.now.breath+=(m.aim.breath-m.now.breath)*calm;
        const float g0=was.gain*fade0*under, g1=m.now.gain*m.fade*under;
        const float loose=1.f+.006f*m.wander*(1.5f-m.now.load);
        const double turn0=double(was.rpm*loose)/(120.*Rate), turn1=double(m.now.rpm*loose)/(120.*Rate);
        float sum[Block]={};
        // The weight of every layer at the beginning and at the end of this block. At most four of them sound.
        const auto weight=[](const std::vector<Layer>& all,size_t i,float rpm) {
            const auto logs=[](float a) { return std::log2(a); };
            const float x=logs(rpm), me=logs(all[i].rpm);
            if(x<=me) { if(i==0) return 1.f; const float before=logs(all[i-1].rpm); return Clip((x-before)/(me-before),0.f,1.f); }
            if(i+1==all.size()) return 1.f;
            const float after=logs(all[i+1].rpm); return Clip((after-x)/(after-me),0.f,1.f);
        };
        for(int side=0;side<2;side++) {
            const std::vector<Layer>& all=side?e.coast:e.pull;
            if(all.empty()) continue;
            const bool alone=(side?e.pull:e.coast).empty();
            const auto part=[&](float load) { return alone?1.f:side?1.f-load*load*(3.f-2.f*load):load*load*(3.f-2.f*load); };
            const float s0=part(was.load), s1=part(m.now.load);
            if(s0<.002f && s1<.002f) continue;
            for(size_t i=0;i<all.size();i++) {
                const float w0=weight(all,i,was.rpm)*s0, w1=weight(all,i,m.now.rpm)*s1;
                if(w0<.002f && w1<.002f) continue;
                const Layer& y=all[i];
                const double per=double(y.frames)/double(y.cycles);
                double at=std::fmod(m.cycle,double(y.cycles))*per, turn=turn0*per; const double more=(turn1-turn0)*per*double(inv);
                for(int j=0;j<count;j++) {
                    if(at>=y.frames) at-=y.frames;
                    sum[j]+=Round(e.wave.data,y.start,y.frames,at)*(w0+(w1-w0)*float(j)*inv);
                    at+=turn; turn+=more;
                }
            }
        }
        const double through=(turn0+turn1)*.5;
        const float pore=Pore(m.now.cut), airPore=Pore(2600.f), pan=m.now.pan, away=std::abs(pan);
        const float left=pan>0.f?1.f-.7f*away:1.f+.12f*away, right=pan>0.f?1.f+.12f*away:1.f-.7f*away;
        const Bus where=k?Bus::World:Bus::Near;                        // the first is his own
        float *a=Of(where,0), *b=Of(where,1);
        const bool sings=m.now.turbo>.0005f || m.now.whine>.0005f, blows=m.now.breath>.0005f;
        for(int j=0;j<count;j++) {
            float x=sum[j];
            if(blows) {
                m.air+=(Hiss()-m.air)*airPore; m.airLow+=(m.air-m.airLow)*.06f;
                const float beat=.62f+.38f*std::sin(float(std::fmod((m.cycle+through*j)*4.,1.))*Turn);
                x+=(m.air-m.airLow)*beat*m.now.breath;
            }
            if(sings) {
                m.whistle+=double(m.now.turboHz)/Rate; if(m.whistle>=1.) m.whistle-=std::floor(m.whistle);
                m.mesh+=double(m.now.whineHz)/Rate; if(m.mesh>=1.) m.mesh-=std::floor(m.mesh);
                const float p=float(m.whistle)*Turn, q=float(m.mesh)*Turn;
                x+=m.now.turbo*(std::sin(p)+.3f*std::sin(2.f*p)+.55f*Hiss()*std::sin(p));
                x+=m.now.whine*(std::sin(q)+.42f*std::sin(2.f*q+.7f)+.22f*std::sin(3.f*q)+.09f*std::sin(5.f*q));
            }
            m.low[0]+=(x-m.low[0])*pore;
            const float y=m.low[0]*(g0+(g1-g0)*float(j)*inv);
            a[j]+=y*left; b[j]+=y*right; send[size_t(j)]+=y*m.now.send;
        }
        m.cycle+=through*count;
        if(m.cycle>1.e7) m.cycle=0.;
    }
}

// The answer of the room he is in, out of everything that was sent to it.
void Mixer::Answer(int count)
{
    const float glide=Way(.22f,count);
    const auto go=[&](float& a,float b) { a+=(b-a)*glide; };
    go(here.wet,there.wet); go(here.seconds,there.seconds); go(here.dull,there.dull);
    go(here.nearCut,there.nearCut); go(here.worldCut,there.worldCut); go(here.nearGain,there.nearGain); go(here.worldGain,there.worldGain);
    // A wall that comes closer would make everything whine: its answer goes out first, and comes back from the new distance.
    const bool slapMoves=std::abs(there.slapTime-here.slapTime)>.004f, echoMoves=std::abs(there.echoTime-here.echoTime)>.02f;
    const float slap0=here.slap, echo0=here.echo;
    here.slap+=((slapMoves?0.f:there.slap)-here.slap)*Way(.1f,count); here.echo+=((echoMoves?0.f:there.echo)-here.echo)*Way(.1f,count);
    if(slapMoves && here.slap<.01f) here.slapTime=there.slapTime;
    if(echoMoves && here.echo<.01f) here.echoTime=there.echoTime;
    float back[Lines]; for(int k=0;k<Lines;k++) back[k]=std::pow(10.f,-3.f*float(Tank[k])/(here.seconds*Second));
    const float dull=Pore(here.dull);
    const uint32_t t0=uint32_t(here.slapTime*Second), taps[4]={t0,uint32_t(float(t0)*1.37f),uint32_t(float(t0)*1.83f),uint32_t(float(t0)*2.41f)}, te=uint32_t(here.echoTime*Second);
    constexpr float strong[4]={.62f,-.5f,.36f,-.27f};
    for(int i=0;i<count;i++) {
        const float x=send[size_t(i)]+1.e-15f, f=float(i)/float(count);
        early[size_t(earlyAt)]=x;
        const auto ago=[&](uint32_t n) { return early[size_t((uint32_t(earlyAt)-n)&(Long-1))]; };
        const float slap=slap0+(here.slap-slap0)*f, echo=echo0+(here.echo-echo0)*f;
        const float sl=(ago(taps[0])*strong[0]+ago(taps[2])*strong[2])*slap, sr=(ago(taps[1])*strong[1]+ago(taps[3])*strong[3])*slap;
        const float far=ago(te)*echo;
        earlyAt=int((uint32_t(earlyAt)+1)&(Long-1));
        // Two passes that smear a click into a rush, then eight long ways that feed each other.
        float in=x+.5f*(sl+sr)+far*.8f;
        for(size_t p=0;p<2;p++) { float& cell=pass[p][size_t(passAt[p])]; const float y=cell-.62f*in; cell=in+.62f*y; in=y; if(++passAt[p]>=Pass[p]) passAt[p]=0; }
        float out[Lines], all=0.f;
        for(size_t k=0;k<Lines;k++) { tankLow[k]+=(tank[k][size_t(tankAt[k])]-tankLow[k])*dull; out[k]=tankLow[k]*back[k]; all+=out[k]; }
        all*=2.f/Lines;
        for(size_t k=0;k<Lines;k++) { tank[k][size_t(tankAt[k])]=in*.35f+out[k]-all; if(++tankAt[k]>=Tank[k]) tankAt[k]=0; }
        wetL[size_t(i)]=(out[0]-out[2]+out[4]-out[6])*here.wet+sl+far*.7f;
        wetR[size_t(i)]=(out[1]-out[3]+out[5]-out[7])*here.wet+sr+far*.5f;
    }
}

void Mixer::OneBlock(float* out,int count,float* stems)
{
    const uint32_t until=wrote.load(std::memory_order_acquire);
    // After a pause of the sound card there is a pile: what was a moment ago is over, only what lasts still counts.
    const bool late=until-read.load(std::memory_order_relaxed)>1500;
    for(uint32_t at=read.load(std::memory_order_relaxed);at!=until;at++) { const Order& o=queue[at%Room4]; if(!late || o.what!=Do::Shot) Take(o); read.store(at+1,std::memory_order_release); }
    for(auto& bus:buses) std::fill_n(bus.begin(),count,0.f);
    std::fill_n(send.begin(),count,0.f);
    const float hear0=hear; hear+=(hearAim-hear)*Way(.05f,count); if(hearAim<=0.f && hear<.002f) hear=0.f;
    const float pull=Way(.2f,count); lean+=(leanAim-lean)*pull; own+=(ownAim-own)*pull; theirs+=(theirsAim-theirs)*pull;
    Shots(count); Loops(count); Engines(count);
    thump*=1.f-Way(.38f,count);
    Answer(count);
    const float near=Pore(here.nearCut), world=Pore(here.worldCut);
    const float volume0=music; music+=(musicAim-music)*Way(.06f,count);
    const auto play=[](Deck& d,float& l,float& r) {
        const int i=int(d.at); const float f=float(d.at-i); const int j=i+1<d.frames?i+1:0;
        const auto g=[&](int k,int c) { return float(d.data[k*d.channels+c])*Unit; };
        const int c=d.channels-1;
        l=g(i,0)*(1.f-f)+g(j,0)*f; r=g(i,c)*(1.f-f)+g(j,c)*f;
        d.at+=double(d.step); if(d.at>=d.frames) d.at=0.;
    };
    for(int i=0;i<count;i++) {
        const size_t n=size_t(i);
        const float f=float(i)/float(count), on=hear0+(hear-hear0)*f, loud=volume0+(music-volume0)*f;
        // The voice. Everything else makes room.
        float says=0.f;
        if(line) {
            if(lineCut) lineGain-=1.f/(.06f*Second);
            const int k=int(lineAt);
            if(k+1>=lineFrames || lineGain<=0.f) { line=nullptr; spoken.store(lineTag,std::memory_order_release); }
            else { const float g=float(lineAt-k); const auto w=[&](int q) { return float(line[q<0?0:q>=lineFrames?lineFrames-1:q]); };
                says=Bend(w(k-1),w(k),w(k+1),w(k+2),g)*Unit*lineGain; lineAt+=double(lineStep); }
        }
        duck+=((line?1.f:0.f)-duck)*(line?.00045f:.00006f);
        float ml=0.f, mr=0.f;
        for(Deck& d:decks) {
            if(!d.data || (d.level<=0.f && d.aim<=0.f)) continue;
            d.level=Clip(d.level+(d.aim>d.level?1.f:-1.f)/(2.f*Second),0.f,1.f);      // two seconds from one piece into the next
            if(loud<=.0005f) continue;
            // The end of a piece fades into its own beginning.
            const float per=d.step*Second, tail=float(d.frames-d.at)/per, edge=std::min(1.f,std::min(tail,float(d.at)/per+.1f)*2.f);
            float l,r; play(d,l,r); ml+=l*d.level*edge; mr+=r*d.level*edge;
        }
        float ol=0.f, orr=0.f;
        if(organ.data && (organ.level>0.f || organ.aim>0.f)) {
            organ.level+=(organ.aim-organ.level)*.00006f; if(organ.aim<=0.f && organ.level<.001f) organ.level=0.f;
            play(organ,ol,orr);
        }
        const float softer=1.f-.68f*duck, aside=1.f-.85f*std::min(1.f,organ.level*1.6f), organs=loud>.001f?organ.level*.3f:0.f;
        ml=(ml*loud*aside+ol*organs)*softer; mr=(mr*loud*aside+orr*organs)*softer;
        float side[2], far[2]; const float echoes[2]={wetL[n],wetR[n]};
        for(int c=0;c<2;c++) {
            const float a=Of(Bus::Near,c)[i]+echoes[c], b=Of(Bus::World,c)[i];
            float (&x)[2]=cuts[0][c], (&y)[2]=cuts[1][c];
            x[0]+=(a-x[0])*near; x[1]+=(x[0]-x[1])*near; y[0]+=(b-y[0])*world; y[1]+=(y[0]-y[1])*world;
            side[c]=x[1]*here.nearGain*on*own+Of(Bus::Screen,c)[i]*own;
            far[c]=y[1]*here.worldGain*on;
        }
        // Leaning to one side: that much of the other ear goes over to it.
        if(lean!=0.f) { const float a=std::abs(lean); const size_t from=lean>0.f?0:1; side[1-from]+=.6f*a*side[from]; side[from]*=1.f-a; }
        side[0]+=far[0]; side[1]+=far[1];
        // While she speaks the rest is at least 45% softer, and further down when it is loud, so that it stays about 9 dB under her.
        const float others=(side[0]*side[0]+side[1]*side[1])*.5f;
        rest+=(others-rest)*(others>rest?.001f:.0001f);
        const float cap=std::min(1.f,.03f/std::sqrt(rest+1.e-12f)), want=std::min(1.f-.45f*duck,1.f+(cap-1.f)*duck);
        roomGain+=(want-roomGain)*(want<roomGain?.002f:.0002f);
        const float voice=says*.82f;
        float mix[2]={side[0]*roomGain+ml,side[1]*roomGain+mr};
        if(stems) { stems[i*3]=voice; stems[i*3+1]=mix[0]; stems[i*3+2]=mix[1]; }
        for(int c=0;c<2;c++) { const float x=mix[c]+voice; dc[c]=.9993f*(dc[c]+x-dcIn[c]); dcIn[c]=x; mix[c]=dc[c]; }
        // The guard.
        constexpr float Top=.88f;
        const float peak=std::max(std::abs(mix[0]),std::abs(mix[1])), need=peak>Top?Top/peak:1.f;
        if(need<guardAim) { guardAim=need; guardHold=100; }
        else if(guardHold>0) guardHold--;
        else guardAim+=(1.f-guardAim)*.00012f;
        guard+=(guardAim-guard)*(guardAim<guard?.045f:.002f);
        const size_t w=size_t(aheadAt), r=size_t((aheadAt+128-96)&127);
        ahead[0][w]=mix[0]; ahead[1][w]=mix[1]; aheadAt=(aheadAt+1)&127;
        for(size_t c=0;c<2;c++) {
            float x=ahead[c][r]*guard;
            if(std::abs(x)>Top) x=std::copysign(Top+(.99f-Top)*std::tanh((std::abs(x)-Top)/(.99f-Top)),x);
            out[size_t(i)*2+c]=x;
        }
    }
    deckAt[0].store(int(decks[0].at),std::memory_order_relaxed); deckAt[1].store(int(decks[1].at),std::memory_order_relaxed);
}

void Mixer::Render(float* out,int count,float* stems)
{
    inside.store(true);
    if(!open.load()) { std::memset(out,0,size_t(count)*2*sizeof(float)); inside.store(false); return; }
    const auto began=std::chrono::steady_clock::now();
    for(int done=0;done<count;) {
        const int part=std::min(Block,count-done);
        OneBlock(out+done*2,part,stems?stems+done*3:nullptr);
        done+=part;
    }
    const float took=std::chrono::duration<float>(std::chrono::steady_clock::now()-began).count(), share=took*Second/float(std::max(1,count));
    cost.store(cost.load(std::memory_order_relaxed)*.96f+share*.04f,std::memory_order_relaxed);
    inside.store(false);
}
}
