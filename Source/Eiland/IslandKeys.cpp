#include "IslandGame.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

// Shift is the turbo. Tapping it five times, or holding the right one, makes Windows interrupt the
// game to ask about sticky keys and filter keys. While the game runs those shortcuts are off, and
// they go back to what they were when it closes. Someone who really uses sticky keys keeps them.
// Nothing is written to the user's settings: signing out of Windows restores them in any case.
void AIslandPilot::QuietKeys(bool bQuiet)
{
#if PLATFORM_WINDOWS
    static bool bChanged=false;
    static STICKYKEYS Sticky={sizeof(STICKYKEYS),0};
    static TOGGLEKEYS Toggle={sizeof(TOGGLEKEYS),0};
    static FILTERKEYS Filters={sizeof(FILTERKEYS),0};
    if(bQuiet==bChanged) return;
    if(bQuiet) {
        if(!SystemParametersInfoW(SPI_GETSTICKYKEYS,sizeof(Sticky),&Sticky,0) ||
           !SystemParametersInfoW(SPI_GETTOGGLEKEYS,sizeof(Toggle),&Toggle,0) ||
           !SystemParametersInfoW(SPI_GETFILTERKEYS,sizeof(Filters),&Filters,0)) return;
    }
    STICKYKEYS S=Sticky; TOGGLEKEYS T=Toggle; FILTERKEYS F=Filters;
    if(bQuiet) {
        if(!(S.dwFlags&SKF_STICKYKEYSON)) S.dwFlags&=~(SKF_HOTKEYACTIVE|SKF_CONFIRMHOTKEY);
        if(!(T.dwFlags&TKF_TOGGLEKEYSON)) T.dwFlags&=~(TKF_HOTKEYACTIVE|TKF_CONFIRMHOTKEY);
        if(!(F.dwFlags&FKF_FILTERKEYSON)) F.dwFlags&=~(FKF_HOTKEYACTIVE|FKF_CONFIRMHOTKEY);
    }
    SystemParametersInfoW(SPI_SETSTICKYKEYS,sizeof(S),&S,0);
    SystemParametersInfoW(SPI_SETTOGGLEKEYS,sizeof(T),&T,0);
    SystemParametersInfoW(SPI_SETFILTERKEYS,sizeof(F),&F,0);
    bChanged=bQuiet;
#endif
}
