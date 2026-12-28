// The black box: what it makes of the pictures it sees. IslandDoos.h says what each of the words in the file means.
#include "IslandDoos.h"
#include "IslandSpelers.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <ctime>

namespace island::doos
{
int Jumps=0;
const char* const ScreenName[int(Screen::Count)]={"spel","pauze","plaatsen","garage","kaart","kleren","samen","spelers","film","titel","speeldoos","potlood","wiel","voor-papa"};

namespace
{
constexpr double Sheet=100.;                 // metres of a square on the map
constexpr double Pi=3.14159265358979;
double Turned(double a) { a=std::fmod(a+Pi,2.*Pi); return a<0.?a+Pi:a-Pi; }
std::string Put(const char* form,...)
{
    char s[256]; va_list a; va_start(a,form); const int n=std::vsnprintf(s,sizeof s,form,a); va_end(a);
    return std::string(s,size_t(std::clamp(n,0,int(sizeof s)-1)));
}
// One word in the file: whatever would break the line in two becomes a dash.
std::string Word(std::string s)
{
    for(char& c:s) if(c==' ' || c=='=' || c=='|' || c=='\n' || c=='\r' || c=='\t') c='-';
    if(s.size()>40) s.resize(40);
    return s.empty()?std::string("-"):s;
}
}

Place& Places::Add(double x,double y,double size,double at,int ride,const std::string& how)
{
    ++n; sum+=size;
    for(Place& p:all) if((p.x-x)*(p.x-x)+(p.y-y)*(p.y-y)<near2 && p.how==how) {
        ++p.n; p.sum+=float(size);
        if(size>p.most) { p.most=float(size); p.at=float(at); p.ride=ride; }
        return p;
    }
    const Place now{float(x),float(y),1,float(size),float(size),float(at),ride,how};
    if(all.size()<most) { all.push_back(now); return all.back(); }
    // Full: the least of them makes room, if this one is worse.
    Place& least=*std::min_element(all.begin(),all.end(),[](const Place& a,const Place& b) { return a.sum<b.sum; });
    if(least.sum<size) least=now;
    return least;
}

void Box::Press(const std::string& what,int asks)
{
    last=what; lastAt=clock; lastPicture=pictures;
    const auto same=std::find_if(pressed.begin(),pressed.end(),[&](const Count_& c) { return c.screen==was.screen && c.what==what; });
    if(same!=pressed.end()) ++same->n; else if(pressed.size()<120) pressed.push_back({what,was.screen,1});
    if(asks>0 && was.screen==Screen::Play) wait={what,clock,asks,was.ride,was.screen,true};
}

void Box::Missed() { ++missed[size_t(was.screen)]; }

// The screen that was open goes away: how long it was there, and the press that did it.
void Box::Shut(Screen next)
{
    const double took=clock-opened;
    if(open!=Screen::Play) {
        Total& t=total[size_t(open)]; ++t.n; t.sum+=took; if(took<Short) ++t.brief;
        if(shown.size()<220) shown.push_back({float(opened),float(took),open,clock-lastAt<.3 || pictures-lastPicture<3?last:std::string("vanzelf")});
    }
    open=next; opened=clock;
}

// He is loose again, or did something about it.
void Box::Free(const char* how)
{
    if(fast) stuck.Add(sx,sy,still,stuckAt,stuckRide,how);
    fast=false; still=0.; idle=0.;
}

// The camera has its room again.
void Box::Eased() { if(pressedFor>1.) push.Add(pressX,pressY,pressedFor,clock-pressedFor,was.ride); pressedFor=0.; }

void Box::See(const Seen& now)
{
    const double dt=std::clamp(now.real,0.,Hole);
    clock+=dt; ++pictures;
    if(!any) { any=true; was=now; open=now.screen; opened=clock; sx=now.x; sy=now.y; sz=now.z; lastBlast=now.blasts; was.real=0.; }
    const bool play=now.screen==Screen::Play, same=now.ride==was.ride;
    if(play) inPlay+=dt;

    // ---- Screens, and presses that nothing came of
    if(now.screen!=open) Shut(now.screen);
    if(wait.on) {
        if(now.screen!=wait.screen || now.ride!=wait.ride || did>=wait.at) wait.on=false;
        else if(clock-wait.at>.5) { wait.on=false; dead.Add(now.x,now.y,1.,wait.at,now.ride,wait.what); }
    }

    // ---- The pace of the pictures
    calm=now.screen!=was.screen || !same || now.moved || now.reset?0.:calm+dt;
    const size_t minute=size_t(clock/60.);
    if(minute>=lateIn.size() && minute<1440) lateIn.resize(minute+1,0);
    if(now.over>0.) { if(fullMost<=0.) fullAt=clock; fullMost=std::max(fullMost,now.over); fullFor+=std::min(now.real,Hole); }
    if(now.real>Hole) holes+=now.real;
    else if(now.real>Slow) {
        ++lates; if(minute<lateIn.size() && lateIn[minute]<65535) ++lateIn[minute];
        const Late it{float(clock),float(now.real*1000.),float(now.x),float(now.y),float(calm),now.screen,now.ride};
        if(late.size()<10) late.push_back(it);
        else if(Late& least=*std::min_element(late.begin(),late.end(),[](const Late& a,const Late& b) { return a.ms<b.ms; }); least.ms<it.ms) least=it;
    }

    const double gone=std::hypot(now.x-was.x,now.y-was.y);
    const bool jump=now.moved || now.reset || !same || gone>30.+3.*std::abs(now.speed)*dt;
    settled=jump || now.cut?0.:settled+dt;          // set down somewhere else, the camera may take a moment to stand behind him
    if(now.reset) back.Add(was.x,was.y,1.,clock,was.ride,fast?"vast":"");
    else if(now.moved && play && was.screen==Screen::Play && same && !now.held && !was.held) self.Add(was.x,was.y,1.,clock,was.ride);
    if(now.nets>was.nets) net.Add(was.x,was.y,1.,clock,was.ride);

    if(play) {
        // ---- What he rides, and where he is
        auto ride=std::find_if(rides.begin(),rides.end(),[&](const Ride& r) { return r.id==now.ride; });
        if(ride==rides.end()) { rides.push_back({now.ride,1,0.,0.}); ride=rides.end()-1; } else if(!same) ++ride->times;
        ride->time+=dt; if(!jump) ride->way+=gone;
        mapped+=dt;
        if(mapped>1.) { grid[int32_t(std::floor(now.x/Sheet)+512.)*1024+int32_t(std::floor(now.y/Sheet)+512.)]+=float(mapped); mapped=0.; }

        // ---- At one place, whatever he presses
        if(jump || std::hypot(now.x-restX,now.y-restY)>3. || std::abs(now.z-restZ)>3.) {
            if(rests>15.) rest.Add(restX,restY,rests,clock-rests,restRide);
            restX=now.x; restY=now.y; restZ=now.z; rests=0.; restRide=now.ride;
        } else rests+=dt;

        // ---- Stuck: he asks, and nothing comes of it
        const bool asks=now.wants>.45 && !now.held && !now.aloft;
        if(now.reset) Free("R"); else if(!same) Free("stapte-uit"); else if(jump) Free("verzet");
        const double room=now.on==On::Foot?.8:fast?2.5:1.2;
        if(jump || now.held || now.aloft || std::hypot(now.x-sx,now.y-sy)>room || std::abs(now.z-sz)>1.5) {
            if(fast) Free("zelf");
            sx=now.x; sy=now.y; sz=now.z; still=0.; idle=0.;
        } else if(asks) {
            still+=dt; idle=0.;
            if(!fast && still>(now.on==On::Foot?2.5:now.on==On::Water?3.:2.)) { fast=true; stuckAt=clock-still; stuckRide=now.ride; }
        } else if((idle+=dt)>2.) { if(fast) Free("hield-op"); still=0.; }

        // ---- The road
        if(now.on!=On::Wheels || jump || !road) { road_=-1; left=false; away=0.; }
        else if(!now.aloft && std::abs(now.speed)>1. && (asked+=dt)>.25) {
            const bool on=road(now.x,now.y);
            (on?onRoad:off)+=asked;
            if(on) {
                if(left && clock-leftAt<10.) slip.Add(leftX,leftY,clock-leftAt,leftAt,now.ride);
                road_=1; away=0.; left=false;
            } else if(road_==1) {
                if(away==0.) { leftX=now.x; leftY=now.y; leftAt=clock; }
                away+=asked;
                if(away>.7) { road_=0; left=std::abs(now.speed)>5.; }
            }
            asked=0.;
        }

        // ---- Bangs: speed that was there and is gone, faster than any brake
        const double v=std::abs(now.speed);
        cool=std::max(0.,cool-dt);
        if(jump || now.held) peak=v;
        else {
            peak=std::max(v,peak-45.*dt);
            if(peak-v>8. && cool<=0.) { bang.Add(now.x,now.y,peak-v,clock,now.ride); cool=1.; peak=v; }
        }
        if(now.blasts>lastBlast) blast.Add(was.x,was.y,1.,clock,was.ride);

        // ---- The camera
        const bool watches=!now.cut && !jump && was.screen==Screen::Play && dt<.12 && dt>0. && !now.held && !was.held;
        if(!now.own && !jump && !now.held && now.arm<.42) { if(pressedFor<=0.) { pressX=now.x; pressY=now.y; } pressedFor+=dt; } else Eased();
        jerkCool=std::max(0.,jerkCool-dt);
        if(watches && now.own==was.own && jerkCool<=0. && settled>.25) {
            const double far=std::sqrt((now.ex-now.x)*(now.ex-now.x)+(now.ey-now.y)*(now.ey-now.y)+(now.ez-now.z)*(now.ez-now.z));
            const double swing=std::max(0.,std::abs(Turned(now.yaw-was.yaw))+std::abs(now.pitch-was.pitch)-1.5*now.hand);
            const double sx1=(now.ex-now.x)-(was.ex-was.x),sy1=(now.ey-now.y)-(was.ey-was.y),sz1=(now.ez-now.z)-(was.ez-was.z);
            const double slide=std::max(0.,std::sqrt(sx1*sx1+sy1*sy1+sz1*sz1)-1.5*now.hand*far-std::abs(now.speed)*dt*.5);
            const std::string after=(swing>.14 || slide>.6) && !shown.empty() && clock-opened<1.?std::string("na-")+ScreenName[int(shown.back().what)]:std::string();
            if(swing>.14 && swing>7.*dt) { jerk.Add(now.x,now.y,swing*180./Pi,clock,now.ride,after); jerkCool=1.; }
            else if(slide>.6 && slide>30.*dt) { shift.Add(now.x,now.y,slide,clock,now.ride,after); jerkCool=1.; }
        }

        // ---- Coming down
        if(now.on==On::Air && same && !jump) {
            if(now.aloft) {
                sunk=std::max(now.sinks,sunk-12.*dt);
                if(now.high<18. && now.sinks>1. && clock-hopped>6.) { if(!low) { lowX=now.x; lowY=now.y; lowZ=now.high; } low=true; lowZ=std::min(lowZ,now.high); }
                if(low && now.high>60.) { low=false; if(down.size()<40) down.push_back({float(clock),float(lowX),float(lowY),float(lowZ),float(v),now.ride,'d'}); }
                if(!was.aloft) { sunk=0.; hopped=clock; low=false; }
            } else if(was.aloft) {
                const char how=now.blasts>lastBlast?'k':sunk>6.?'h':'z';
                if(clock-hopped>2. || how!='z') { if(down.size()<40) down.push_back({float(clock),float(now.x),float(now.y),float(sunk),float(v),now.ride,how}); }
                low=false; sunk=0.;
            }
        } else { if(was.aloft && was.on==On::Air && now.blasts>lastBlast && down.size()<40) down.push_back({float(clock),float(was.x),float(was.y),float(sunk),float(std::abs(was.speed)),was.ride,'k'}); low=false; sunk=0.; hopped=clock; }
    } else {
        if(fast) Free(now.screen==Screen::Map?"kaart":now.screen==Screen::Garage?"garage":"scherm");
        still=0.; peak=0.; left=false; road_=-1; low=false; Eased();
    }
    lastBlast=now.blasts;
    was=now;
}

std::string Box::Text(const std::function<std::string(int)>& ride,const std::function<std::string(double,double)>& place) const
{
    std::string s="doos 1\n";
    const auto name=[&](int id) { return Word(ride?ride(id):std::to_string(id)); };
    const auto where=[&](double x,double y) { std::string w=place?place(x,y):std::string(); for(char& c:w) if(c=='\n' || c=='\r' || c=='|') c=' '; return w; };
    s+=Put("speler %d %s\n",player,side.empty()?"heel":side.c_str())+"begin "+begun+"\nbouw "+Word(stamp)+"\n";
    s+=Put("duur %.0f\nspel %.0f\nbeelden %lld\n",clock,inPlay,pictures);
    if(holes>0.) s+=Put("gat %.0f\n",holes);
    // The screens
    for(size_t i=1;i<size_t(Screen::Count);i++) {
        Total t=total[i]; if(size_t(open)==i) { ++t.n; t.sum+=clock-opened; }
        if(t.n) s+=Put("scherm %s n=%d som=%.1f kort=%d leeg=%d\n",ScreenName[i],t.n,t.sum,t.brief,missed[i]);
    }
    for(const Shown& e:shown) s+=Put("s %.1f %s %.1f ",e.at,ScreenName[int(e.what)],e.took)+Word(e.shut)+"\n";
    std::vector<Count_> p=pressed; std::stable_sort(p.begin(),p.end(),[](const Count_& a,const Count_& b) { return a.n>b.n; });
    for(size_t i=0;i<p.size() && i<60;i++) s+=Put("druk %s ",ScreenName[int(p[i].screen)])+Word(p[i].what)+Put(" %d\n",p[i].n);
    // The places
    const auto list=[&](const char* word,const Places& of) {
        if(!of.n) return;
        s+=Put("tel %s n=%d som=%.1f\n",word,of.n,of.sum);
        std::vector<Place> all=of.all; std::stable_sort(all.begin(),all.end(),[](const Place& a,const Place& b) { return a.sum>b.sum; });
        for(const Place& e:all) s+=Put("%s n=%d som=%.1f meest=%.1f t=%.0f x=%.0f y=%.0f rit=",word,e.n,e.sum,e.most,e.at,e.x,e.y)+name(e.ride)+(e.how.empty()?std::string():" hoe="+Word(e.how))+" | "+where(e.x,e.y)+"\n";
    };
    list("vast",stuck); { Places all=rest; if(rests>15.) all.Add(restX,restY,rests,clock-rests,restRide); list("stil",all); } list("terug",back); list("vanzelf",self); list("klem",net); list("klap",bang); list("knal",blast); list("slip",slip); list("duw",push); list("ruk",jerk); list("schuif",shift); list("dood",dead);
    s+=Put("weg op=%.0f af=%.0f\n",onRoad,off);
    // Slow pictures
    s+=Put("traag n=%d\n",lates);
    if(lates) { s+="traagmin"; for(const uint16_t n:lateIn) s+=" "+std::to_string(n); s+="\n"; }
    std::vector<Late> l=late; std::sort(l.begin(),l.end(),[](const Late& a,const Late& b) { return a.ms>b.ms; });
    for(const Late& e:l) s+=Put("beeld ms=%.0f t=%.0f na=%.1f in=%s x=%.0f y=%.0f rit=",e.ms,e.at,e.since,ScreenName[int(e.screen)],e.x,e.y)+name(e.ride)+" | "+where(e.x,e.y)+"\n";
    if(fullMost>0.) s+=Put("kaart over=%.0f s=%.0f t=%.0f\n",fullMost,fullFor,fullAt);
    for(const Down& e:down) s+=Put("landing %s t=%.0f %s=%.1f v=%.0f x=%.0f y=%.0f rit=",e.how=='z'?"zacht":e.how=='h'?"hard":e.how=='k'?"knal":"bijna",e.at,e.how=='d'?"hoog":"daalt",e.sinks,e.speed,e.x,e.y)+name(e.ride)+" | "+where(e.x,e.y)+"\n";
    std::vector<Ride> r=rides; std::sort(r.begin(),r.end(),[](const Ride& a,const Ride& b) { return a.time>b.time; });
    for(size_t i=0;i<r.size() && i<40;i++) s+="rit "+name(r[i].id)+Put(" n=%d s=%.0f km=%.2f\n",r[i].times,r[i].time,r[i].way*.001);
    std::vector<std::pair<float,int32_t>> g; for(const auto& e:grid) g.push_back({e.second,e.first});
    std::sort(g.begin(),g.end(),[](const auto& a,const auto& b) { return a.first!=b.first?a.first>b.first:a.second<b.second; }); if(g.size()>160) g.resize(160);
    if(!g.empty()) { s+="vak"; for(const auto& e:g) s+=Put(" %d,%d:%.0f",int(e.second/1024)-512,int(e.second%1024)-512,e.first); s+="\n"; }
    return s+"einde\n";
}

bool Write(spelers::Disk& disk,const std::string& folder,const std::string& name,const std::string& text)
{
    if(!disk.Make(folder) || !disk.Write(folder+"/"+name+".tmp",text) || !disk.Move(folder+"/"+name+".tmp",folder+"/"+name)) return false;
    // The last forty: their names begin with the moment, so they sort by themselves. Only what looks like ours: 2026-12-27_14-05-09_speler2.txt
    std::vector<std::string> ours;
    for(const auto& e:disk.List(folder)) if(!e.folder && e.name.size()>30 && e.name[0]=='2' && e.name[10]=='_' && e.name.compare(19,7,"_speler")==0 && e.name.compare(e.name.size()-4,4,".txt")==0) ours.push_back(e.name);
    std::sort(ours.begin(),ours.end());
    for(size_t i=0;i+size_t(Keep)<ours.size();i++) if(ours[i]!=name) disk.Drop(folder+"/"+ours[i]);
    // Half a file, from the moment the power went: after a day nobody is writing it any more.
    for(const auto& e:disk.List(folder)) if(!e.folder && e.name.size()>34 && e.name.compare(19,7,"_speler")==0 && e.name.compare(e.name.size()-8,8,".txt.tmp")==0 && disk.When(folder+"/"+e.name)<int64_t(std::time(nullptr))-86400) disk.Drop(folder+"/"+e.name);
    return true;
}
}
