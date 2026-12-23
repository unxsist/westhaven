#pragma once
// The games for two that are no ride of the fair. Each of them is a part of its own; here they stand side by side (Spel::Play).
#include "IslandSpelWeide.h"
#include "IslandSpelKart.h"
#include "IslandSpelLampen.h"

namespace island
{
struct Spel::Games
{
    Weide weide;
    Karts kart;
    SpelLampen gate;
};
}
