// The picture book of the two of them. See IslandSamenBoek.h.
#include "IslandSamenBoek.h"
#include <algorithm>
#include <cstring>
#include <sstream>

namespace island
{
const Gedaan::Kind& Gedaan::Of(int deed)
{
    static const Kind All[Many]={{"vijf","High five"},{"knuffel","Knuffel"},{"rug","Op de rug"},{"dans","Dansen"},{"gooi","Overgooien"},{"hand","Hand in hand"},{"selfie","Selfie"},{"rit","Samen rijden"},
        {"stuur","Om de beurt sturen"},{"melding","Mensen helpen"},{"missie","Missie samen"},{"bouw","Samen bouwen"},{"race","Racen"},{"boot","Botenrace"},{"tik","Tikkertje"},{"verstop","Verstoppertje"},
        {"eerst","Wie eerst?"},{"sneeuw","Sneeuwballen"},{"vuurwerk","Vuurwerk"},{"voetbal","Voetbal"},{"kermis","Kermis"},{"dier","Op een dier"},{"schip","Op reis"},{"trein","Met de trein"},
        {"kist","Schatkist"},{"raket","De ruimte in"},{"octopus","Octopus"},{"kussen","Kussengevecht"},{"spring","Trampoline"},{"blus","Samen blussen"},{"vlieg","Samen vliegen"},{"duik","Samen duiken"},
        {"beker","De beker"},{"schommel","Schommelen"},{"kart","Karten"},{"top","Op de top"},
        {"kabel","Kabelbaan"},{"slee","Samen sleeën"},{"mijn","Mijntrein"},{"potlood","Toverpotlood"},{"slaap","Logeren"},{"pannenkoek","Pannenkoeken"},{"stook","Samen stoken"},{"goud","Goud laden"},
        {"zeil","Zeil hijsen"},{"eend","In de eend"},{"redding","Reddingsboot"},{"vuur","Bij het kampvuur"},{"vulkaan","Naar de vulkaan"},{"parachute","Parachute"},{"zwem","Samen zwemmen"},{"station","Zweven in de ruimte"}};
    return All[std::clamp(deed,0,int(Many)-1)];
}

bool Gedaan::Did(int deed,const samen::Face& with)
{
    if(deed<0 || deed>=Many || stickers[deed].has) return false;
    stickers[deed]={true,with,All()+1}; newest=deed; fresh=true;
    return true;
}

// vijf:3.2.0.1.4.0.0.0.2.56 and so on: how his friend looked, so that the picture stays that of the first time.
std::string Gedaan::Pack() const
{
    std::vector<int> row; for(int i=0;i<Many;i++) if(stickers[i].has) row.push_back(i);
    std::sort(row.begin(),row.end(),[&](int a,int b) { return stickers[a].order<stickers[b].order; });
    std::ostringstream out; out<<(fresh?"1":"0");
    for(int i:row) { const auto& f=stickers[i].with; out<<' '<<Of(i).id; char c=':'; for(int n:{int(f.head),int(f.outfit),int(f.hat),int(f.skin),int(f.hair),int(f.top),int(f.lower),int(f.shoes),int(f.hatTint),int(f.tall)}) { out<<c<<n; c='.'; } }
    for(const auto& s:strange) out<<' '<<s;
    return out.str();
}

void Gedaan::Unpack(const std::string& line)
{
    *this=Gedaan(); std::istringstream in(line.substr(0,4000)); std::string word; if(!(in>>word)) return;
    const bool news=word=="1"; int order=0;
    while(in>>word) {
        const size_t at=word.find(':'); const std::string id=word.substr(0,at); int which=-1;
        for(int i=0;i<Many;i++) if(id==Of(i).id) which=i;
        if(which<0) { if(strange.size()<40 && word.size()<80) strange.push_back(word); continue; }
        if(stickers[which].has) continue;
        int n[10]={}; if(at!=std::string::npos) { std::istringstream parts(word.substr(at+1)); std::string one; for(int& v:n) if(std::getline(parts,one,'.')) v=std::clamp(std::atoi(one.substr(0,4).c_str()),0,255); }
        samen::Face f; f.head=uint8_t(n[0]); f.outfit=uint8_t(n[1]); f.hat=uint8_t(n[2]); f.skin=uint8_t(n[3]); f.hair=uint8_t(n[4]); f.top=uint8_t(n[5]); f.lower=uint8_t(n[6]); f.shoes=uint8_t(n[7]); f.hatTint=uint8_t(n[8]); f.tall=uint8_t(n[9]);
        stickers[which]={true,f,++order}; newest=which;
    }
    fresh=news && newest>=0;
}
}
