#pragma once
// Where the front door is in each front of the street kit (Tools/stad/winkels.py and woningen.py): 1 to 16 are the shops, 17 to 20 the homes.
// `X`: metres to the right of the middle, seen from the street; `Wide` and `High` the hole; `Up` the doorstep above the pavement; `In`: how far
// behind the front something can hang before the closed door; `Hue`: the colour of the door. Then two places before the shop windows.
namespace burgerfront
{
struct FFront { double X,Wide,High,Up,In; int Hue; double Glass[2]; };
inline const FFront& Of(int Id)
{
    static const FFront All[]={
        {0.,1.1,2.4,.15,-.2,0x5a3a24,{-1.6,1.6}},
        {2.20,1.44,2.34,.15,-.13,0x1f6fd0,{-2.1,-.5}}, {2.20,1.44,2.34,.15,-.13,0xfff6e6,{-2.1,-.5}}, {0.,1.14,2.46,.15,-.19,0xc9853f,{-2.1,2.1}}, {-2.45,1.14,2.46,.15,-.19,0x2f8f4e,{.1,1.8}},
        {0.,1.86,2.56,.15,-.07,0x2c3238,{-2.4,2.4}}, {2.45,1.14,2.46,.15,-.19,0xf0852a,{-1.8,-.1}}, {0.,1.14,2.46,.15,-.19,0x7fb77a,{-2.1,2.1}}, {-2.45,1.14,2.46,.15,-.19,0x2f5a9e,{.1,1.8}},
        {2.20,1.44,2.34,.15,-.13,0xff5fa8,{-2.1,-.5}}, {0.,1.86,2.56,.15,-.07,0x2c3238,{-2.4,2.4}}, {2.20,1.44,2.34,.15,-.13,0xe8368f,{-2.1,-.5}}, {0.,1.86,2.56,.15,-.07,0x2c3238,{-2.4,2.4}},
        {2.45,1.14,2.46,.15,-.19,0xd8342c,{-1.8,-.1}}, {0.,1.14,2.46,.15,-.19,0x1f6b4f,{-2.1,2.1}}, {0.,1.86,2.56,.15,-.07,0x2c3238,{-2.4,2.4}}, {2.20,1.44,2.34,.15,-.13,0x2aa7c9,{-2.1,-.5}},
        {0.,1.05,2.44,.28,-.05,0x1f6fd0,{0.,0.}}, {-2.80,.92,2.34,.14,-.05,0xd8332a,{0.,0.}}, {1.65,1.02,2.34,.14,-.05,0x2f8f5a,{0.,0.}}, {2.15,1.02,2.40,.28,-.05,0xe8568f,{0.,0.}}};
    return All[Id>=1 && Id<=20?Id:0];
}
}
