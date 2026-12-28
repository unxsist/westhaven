// A game that is no game, for the test of the starter: it says how far it is, stands ready, joins the server with a real socket, and
// stops the way it is told to. --klaar <s> ready after so long, --stop <s> done as if somebody pressed "Afsluiten", --dicht <s> closed
// like a window, --val <s> falls over (only the first time: a file beside it remembers), --hol <s> falls over, but for Windows it stays,
// --ander <s> goes away to come back as another player (once).
#include "../../../Source/Eiland/IslandSamenHelft.h"
#include <windows.h>
#include <tlhelp32.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>
// One thread is all that is left of it, as of a real game while the driver gives back what it had.
static void Empty()
{
    HANDLE all=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0); THREADENTRY32 one{}; one.dwSize=sizeof one;
    for(BOOL on=Thread32First(all,&one);on;on=Thread32Next(all,&one)) if(one.th32OwnerProcessID==GetCurrentProcessId() && one.th32ThreadID!=GetCurrentThreadId())
        if(HANDLE t=OpenThread(THREAD_TERMINATE,FALSE,one.th32ThreadID)) { TerminateThread(t,0); CloseHandle(t); }
    CloseHandle(all); Sleep(INFINITE);
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int)
{
    double klaar=2.,stop=1.e9,dicht=1.e9,val=1.e9,hol=1.e9,ander=1.e9; int side=0; std::wstring line=GetCommandLineW();
    const auto word=[&](const wchar_t* name,double& into) { const size_t at=line.find(name); if(at!=std::wstring::npos) into=std::wcstod(line.c_str()+at+std::wcslen(name),nullptr); };
    word(L"--klaar ",klaar); word(L"--stop ",stop); word(L"--dicht ",dicht); word(L"--val ",val); word(L"--hol ",hol); word(L"--ander ",ander); side=line.find(L"-Bank=rechts")!=std::wstring::npos;
    // --alleen: the game that somebody plays by himself. It has a window (far outside the screen) and goes when that is closed.
    if(line.find(L"--alleen")!=std::wstring::npos) {
        WNDCLASSW kind{}; kind.lpfnWndProc=[](HWND w,UINT m,WPARAM a,LPARAM b)->LRESULT { if(m==WM_CLOSE) { PostQuitMessage(0); return 0; } return DefWindowProcW(w,m,a,b); };
        kind.hInstance=GetModuleHandleW(nullptr); kind.lpszClassName=L"nepspel"; RegisterClassW(&kind);
        CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"nepspel",L"",WS_POPUP|WS_VISIBLE,-9000,-9000,8,8,nullptr,nullptr,kind.hInstance,nullptr);
        MSG m; while(GetMessageW(&m,nullptr,0,0)>0) DispatchMessageW(&m); Sleep(500); return 0;
    }
    HANDLE room=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,island::samen::HalvesName); if(!room) return 9;
    auto* both=static_cast<island::samen::Halves*>(MapViewOfFile(room,FILE_MAP_ALL_ACCESS,0,0,sizeof(island::samen::Halves)));
    if(!both || both->known.load()!=island::samen::Halves::Known) return 8;
    auto& me=both->half[side]; me.pid=GetCurrentProcessId();
    wchar_t mark[MAX_PATH]; GetTempPathW(MAX_PATH,mark); std::wcscat(mark,L"nepspel.gevallen");
    const ULONGLONG from=GetTickCount64();
    for(;;) {
        const double t=(GetTickCount64()-from)*.001; me.beat++; me.loaded=t>=klaar?1000u:uint32_t(1000.*t/klaar); if(t>=klaar) me.ready=1u;
        if(t>stop) both->stop=1u;
        if(both->stop.load()) { Sleep(300); return 0; }
        if(t>dicht) return 0;
        if(t>(std::min)(val,hol) && GetFileAttributesW(mark)==INVALID_FILE_ATTRIBUTES) { CloseHandle(CreateFileW(mark,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr)); if(hol<1.e8) Empty(); return 3; }
        if(t>ander && GetFileAttributesW(mark)==INVALID_FILE_ATTRIBUTES) { CloseHandle(CreateFileW(mark,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr)); return island::samen::Halves::Again; }
        Sleep(16);
    }
}
