#pragma once
// Whoever lives on the island of blocks, as loose blocks: from how he stands and what he does to the boxes that are drawn. No engine; IslandBlokLevenShow.cpp draws them.
#include "IslandBlokBot.h"
#include "IslandBlokKar.h"
#include "IslandBlokVolk.h"

namespace island::blok
{
// A box in the world: its middle in metres from the corner of the island (z above the sea), how it is turned, how large it is, and which pictures are on its top and on its sides.
struct Doos { double p[3]; double q[4]; double s[3]; uint8_t boven,zij; float tint,schijn; };
void BotDozen(const Bot& b,std::vector<Doos>& uit);
void WezenDozen(const Wezen& w,std::vector<Doos>& uit);       // an animal or somebody of the village; adds to `uit`, never more than Hoogstens
constexpr int Hoogstens=34;
void KarDozen(const Kar& k,std::vector<Doos>& uit);            // the mine cart: always as many boxes
void BotHand(const Bot& b,double (&p)[3]);                     // where his hands are when he holds them out
}
