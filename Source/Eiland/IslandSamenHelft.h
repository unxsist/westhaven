#pragma once

// Two halves of one screen: the child left, his father right, two copies of the game on one PC. This is the little piece of memory
// that both of them and their starter (Tools/samen/starter) look at: who is there, who has the keyboard, and whether it is time to
// stop. No engine and no Windows in here, so that the starter can use it as well.
#include <atomic>
#include <cstdint>

namespace island
{
namespace samen
{
constexpr wchar_t HalvesName[]=L"Local\\WesthavenSamen";
struct Halves
{
    static constexpr unsigned char Again=77;       // with this number a half goes away to come back as somebody else: that is not the end, and no fall either
    static constexpr uint32_t Known=0x57484834;    // the shape of all this
    std::atomic<uint32_t> known;
    struct One {
        std::atomic<uint32_t> pid;
        std::atomic<uint32_t> beat;                // goes up once a picture: it is alive
        std::atomic<uint32_t> loaded;              // 0 to 1000
        std::atomic<uint32_t> ready;               // there is an island to see, and the curtain is open
        std::atomic<uint32_t> pad;                 // it has a controller in its hands: 1 of the Xbox sort, 2 of the PlayStation 4, 3 of the 5
        std::atomic<uint32_t> slot;                // which child it is for the server, and one more; 0: not in
        std::atomic<uint64_t> window;
    } half[2];                                     // left, right
    std::atomic<uint32_t> keys;                    // which half has the keyboard and the mouse
    std::atomic<uint32_t> stop;                    // one of them is done: both save and go
    std::atomic<uint32_t> cover;                   // the picture of the starter still lies over everything
    std::atomic<uint32_t> swaps;                   // how often they swapped: a new number is a new "ding" in both
    // For the tests, where no hand holds a controller: a controller that a robot writes down.
    std::atomic<uint32_t> robot;                   // 1: use this one; 2: and it is one of the PlayStation 5; 3: a copy beside the pipe (-SonyPijp=)
    std::atomic<uint32_t> buttons;                 // as XInput gives them
    std::atomic<int32_t> stick[6];                 // left x and y, right x and y (-32767 to 32767), left and right trigger (0 to 255)
    std::atomic<uint32_t> key;                     // a key that it holds down (its number for Windows), told to BOTH halves: only one of them may listen
    struct Seen { std::atomic<int32_t> x,y,look,menu; } seen[2];      // where he stands in centimetres, where he looks (thousandths), and whether he is in a menu
};
static_assert(std::atomic<uint32_t>::is_always_lock_free && std::atomic<uint64_t>::is_always_lock_free);
}
}
