// Made by Tools/spelers/koppen.py: do not change it here.
#pragma once
namespace koppen
{
constexpr int Side=13, Px=315, Sheet=4096, Kinds=3, Heads=9, Clothes=9, Hats=10;
constexpr int Shirt=Kinds*Heads*3, Hat=Shirt+Clothes*4;          // where they begin on the sheet
constexpr unsigned ShirtDye[][2]={{0xcc1c1a,0x3b5580},{0x2180bd,0x333847},{0xd91f1a,0xf2f2ed},{0x6b4024,0x384766},{0x1a2942,0x1a8cad},{0x332985,0xf56b14},{0x1c243d,0xede02e},{0xf0f0ed,0xe6521a},{0xf27314,0x1f2438}};
constexpr unsigned HatDye[][2]={{0xd92921,0xf2f2ed},{0xd91f1a,0x1f2129},{0x663d24,0x29211f},{0xfac21a,0x141a21},{0x9e0f1f,0x1a59d9},{0x29669e,0xf2f2eb},{0xd61a14,0xf2d926},{0xf2f2f0,0xe6521a},{0x1a1a21,0xd91f1f},{0xcc0d0a,0xf2f2eb}};
constexpr int Hides[]={1,2,2,0,1,1,1,3,1,1};
}
