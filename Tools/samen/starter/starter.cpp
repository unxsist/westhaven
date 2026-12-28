// "Samen spelen": one thing to click for two people on one sofa. It puts two games side by side on this screen, with a server between
// them, and shows one picture over everything until both of them are ready. When one of the two stops, both keep what they have and
// go, and so does everything that was started here; nothing ever stays behind (a job of Windows sees to that, also if this program
// itself is killed). A game that he already plays by himself keeps what he has and makes room first: three of them do not fit. When one of the two falls over by itself, the other plays on and the fallen one is started again beside it.
// Nothing listens to the network: the server is only there for this PC, so Windows has nothing to ask. If the server of the house is
// on (Tools/samen/server), both halves join that one, with whoever plays there already.
//   Samen spelen.exe                       lies beside Eiland.exe of the package
//     --na <process>                       waits until that one has gone: the game that he started this from
//     --server <a.b.c.d>                   this server, without looking for one
//     --links "<flags>" --rechts "<flags>" extra words for the left and the right game, --spel <Eiland.exe> another game: for the tests
//     --blind                              no picture and no windows: for the tests
#include "../server/dienst.h"
#include "../../../Source/Eiland/IslandSamenHelft.h"
#include <windows.h>
#include <iphlpapi.h>
#include <objidl.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <algorithm>
#include <string>
#include <thread>
using std::max; using std::min;
#include <gdiplus.h>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"iphlpapi.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"advapi32.lib")

using island::samen::Halves;
namespace gp=Gdiplus;

static double Now() { return dienst::Now(); }
static std::wstring Folder;                        // where this program lies
static FILE* Book=nullptr;                         // what happened, for whoever looks for a fault: no names, no addresses
static void Note(const char* words) { if(Book) { std::fprintf(Book,"%8.2f %s\n",Now(),words); std::fflush(Book); } }

// ---------------------------------------------------------------- is there a server in the house?
static uint32_t Probe(double seconds)
{
    using namespace island::samen;
    const SOCKET s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    if(s==INVALID_SOCKET) return 0;
    const int yes=1; setsockopt(s,SOL_SOCKET,SO_BROADCAST,reinterpret_cast<const char*>(&yes),sizeof yes); u_long on=1; ioctlsocket(s,FIONBIO,&on);
    std::vector<uint32_t> nets{0xffffffffu,0x7f000001u};
    {
        ULONG size=32768; std::vector<uint8_t> room(size); auto* all=reinterpret_cast<IP_ADAPTER_ADDRESSES*>(room.data());
        if(GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_DNS_SERVER,nullptr,all,&size)==NO_ERROR)
            for(auto* a=all;a;a=a->Next) if(a->OperStatus==IfOperStatusUp) for(auto* u=a->FirstUnicastAddress;u;u=u->Next) {
                const uint32_t ip=ntohl(reinterpret_cast<sockaddr_in*>(u->Address.lpSockaddr)->sin_addr.s_addr);
                const uint32_t part=u->OnLinkPrefixLength>=8 && u->OnLinkPrefixLength<31?(1u<<(32-u->OnLinkPrefixLength))-1u:255u;
                if(HomeNetwork(ip) && (ip>>24)!=127u) nets.push_back(ip|part);
            }
    }
    Link link(uint32_t(GetTickCount64())|1u); link.seek=.25;
    link.send=[&](const Where& to,const uint8_t* what,int size) {
        const auto post=[&](uint32_t ip) { sockaddr_in there{}; there.sin_family=AF_INET; there.sin_port=htons(Port); there.sin_addr.s_addr=htonl(ip); sendto(s,reinterpret_cast<const char*>(what),size,0,reinterpret_cast<sockaddr*>(&there),sizeof there); };
        if(to.ip==AllOfThem) for(uint32_t ip:nets) post(ip); else post(to.ip);
    };
    uint32_t found=0;
    for(const double until=Now()+seconds;Now()<until && !found;) {
        const double t=Now(); link.Tick(t,nullptr);
        for(int left=256;left>0;left--) {
            uint8_t box[2048]; sockaddr_in from{}; int size=sizeof from;
            const int n=recvfrom(s,reinterpret_cast<char*>(box),sizeof box,0,reinterpret_cast<sockaddr*>(&from),&size);
            if(n<0) break;
            link.Hear({ntohl(from.sin_addr.s_addr),ntohs(from.sin_port)},box,n,t);
        }
        // Another island is what the games themselves find out about: this program has none.
        if(link.found.here && (link.found.trouble==Link::Trouble::None || link.found.trouble==Link::Trouble::OtherIsland)) found=link.found.at.ip;
        Sleep(10);
    }
    closesocket(s);
    return found;
}

// ---------------------------------------------------------------- the picture
struct Splash
{
    HWND window=nullptr; HDC back=nullptr; HBITMAP sheet=nullptr; void* bits=nullptr;
    int W=0,H=0; std::unique_ptr<gp::Bitmap> car[2];
    double shown[2]{},fade=-1.; int only=-1;       // only: the picture lies over that half alone
    double S() const { return W/3440.; }

    static std::unique_ptr<gp::Bitmap> Picture(const wchar_t* name)
    {
        HRSRC where=FindResourceW(nullptr,name,RT_RCDATA); if(!where) return nullptr;
        const DWORD size=SizeofResource(nullptr,where); HGLOBAL copy=GlobalAlloc(GMEM_MOVEABLE,size); if(!copy) return nullptr;
        std::memcpy(GlobalLock(copy),LockResource(LoadResource(nullptr,where)),size); GlobalUnlock(copy);
        IStream* stream=nullptr; if(CreateStreamOnHGlobal(copy,TRUE,&stream)!=S_OK) return nullptr;
        std::unique_ptr<gp::Bitmap> all(gp::Bitmap::FromStream(stream)); if(!all || all->GetLastStatus()!=gp::Ok) { stream->Release(); return nullptr; }
        // Out of the file once and for all: then drawing it takes no time.
        auto flat=std::make_unique<gp::Bitmap>(int(all->GetWidth()),int(all->GetHeight()),PixelFormat32bppPARGB);
        { gp::Graphics g(flat.get()); g.DrawImage(all.get(),0,0,int(all->GetWidth()),int(all->GetHeight())); }
        all.reset(); stream->Release(); return flat;
    }
    static LRESULT CALLBACK Hears(HWND w,UINT what,WPARAM a,LPARAM b)
    {
        auto* me=reinterpret_cast<Splash*>(GetWindowLongPtrW(w,GWLP_USERDATA));
        switch(what) {
        case WM_ERASEBKGND: return 1;
        case WM_SETCURSOR: SetCursor(nullptr); return 1;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_CLOSE: return 0;
        case WM_PAINT: { PAINTSTRUCT p; HDC dc=BeginPaint(w,&p); if(me) me->Paint(dc,p.rcPaint); EndPaint(w,&p); return 0; }
        default: return DefWindowProcW(w,what,a,b);
        }
    }
    RECT Road(int side) const { const double s=S(); return {LONG((side*1720+300)*s),LONG(1190*s),LONG((side*1720+1500)*s),LONG(1350*s)}; }
    void Paint(HDC to,const RECT& what)
    {
        const int w=what.right-what.left,h=what.bottom-what.top; if(w<=0 || h<=0) return;
        const int off=only==1?W/2:0;               // of the whole picture, when only the right half is covered
        HDC mine=CreateCompatibleDC(to); HBITMAP page=CreateCompatibleBitmap(to,w,h); HGDIOBJ old=SelectObject(mine,page);
        BitBlt(mine,0,0,w,h,back,what.left+off,what.top,SRCCOPY);
        {
            gp::Graphics g(mine); g.SetSmoothingMode(gp::SmoothingModeAntiAlias); g.SetInterpolationMode(gp::InterpolationModeHighQualityBilinear);
            const float s=float(S()); g.TranslateTransform(float(-what.left-off),float(-what.top)); g.ScaleTransform(s,s);
            for(int i=0;i<2;i++) {
                const float left=float(i*1720+358),x=left+30.f+float(shown[i])*905.f,y=1310.f;
                // The part that he has driven is yellow.
                gp::GraphicsPath path; const float r=22.f,a=left+8.f,b=(std::max)(a+2.f*r,x),t=y-r;
                path.AddArc(a,t,2.f*r,2.f*r,90.f,180.f); path.AddArc(b-2.f*r,t,2.f*r,2.f*r,270.f,180.f); path.CloseFigure();
                gp::SolidBrush paint(gp::Color(255,255,217,46)); g.FillPath(&paint,&path);
                if(car[i]) { const float hop=shown[i]<1.?float(3.*std::sin(Now()*17.+i)):0.f; g.DrawImage(car[i].get(),x-float(car[i]->GetWidth())*.5f,y-74.f+hop,float(car[i]->GetWidth()),float(car[i]->GetHeight())); }
            }
        }
        BitBlt(to,what.left,what.top,w,h,mine,0,0,SRCCOPY);
        SelectObject(mine,old); DeleteObject(page); DeleteDC(mine);
    }
    bool Open()
    {
        W=GetSystemMetrics(SM_CXSCREEN); H=GetSystemMetrics(SM_CYSCREEN);
        BITMAPINFO info{}; info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER); info.bmiHeader.biWidth=W; info.bmiHeader.biHeight=-H; info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
        HDC screen=GetDC(nullptr); back=CreateCompatibleDC(screen); sheet=CreateDIBSection(screen,&info,DIB_RGB_COLORS,&bits,nullptr,0); ReleaseDC(nullptr,screen);
        if(!sheet) return false;
        SelectObject(back,sheet);
        { gp::Graphics g(back); g.Clear(gp::Color(255,14,44,110)); g.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic); if(auto plate=Picture(L"PLAAT")) {
            const double f=(std::max)(double(W)/plate->GetWidth(),double(H)/plate->GetHeight()),w=plate->GetWidth()*f,h=plate->GetHeight()*f; g.DrawImage(plate.get(),float((W-w)*.5),float((H-h)*.5),float(w),float(h)); } }
        car[0]=Picture(L"WAGEN1"); car[1]=Picture(L"WAGEN2");
        WNDCLASSW kind{}; kind.lpfnWndProc=Hears; kind.hInstance=GetModuleHandleW(nullptr); kind.lpszClassName=L"WesthavenSamen"; kind.hIcon=LoadIconW(kind.hInstance,MAKEINTRESOURCEW(1)); RegisterClassW(&kind);
        window=CreateWindowExW(WS_EX_TOPMOST|WS_EX_LAYERED|WS_EX_TOOLWINDOW,kind.lpszClassName,L"Westhaven samen",WS_POPUP,0,0,W,H,nullptr,nullptr,kind.hInstance,nullptr);
        if(!window) return false;
        SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this)); SetLayeredWindowAttributes(window,0,255,LWA_ALPHA);
        ShowWindow(window,SW_SHOW); SetForegroundWindow(window); UpdateWindow(window); return true;
    }
    // Over everything (-1), or over one half while that one is started again and the other plays on.
    void Cover(int which)
    {
        only=which; fade=-1.; shown[0]=which==1?1.:0.; shown[1]=which==0?1.:0.;
        if(!window) return;
        SetLayeredWindowAttributes(window,0,255,LWA_ALPHA);
        SetWindowPos(window,HWND_TOPMOST,which==1?W/2:0,0,which<0?W:W/2,H,SWP_SHOWWINDOW|(which<0?0u:UINT(SWP_NOACTIVATE)));
        InvalidateRect(window,nullptr,FALSE);
    }
    void Step(double dt,const double* part)
    {
        if(!window) return;
        for(int i=0;i<2;i++) {
            // Loading goes in leaps: the car follows calmly, and creeps on a little while nothing is told.
            const double aim=(std::max)(part[i],(std::min)(.96,shown[i]+.004*dt)); shown[i]+=(aim-shown[i])*(std::min)(1.,dt*1.6);
            RECT r=Road(i); if(only>=0 && only!=i) continue; if(only==1) OffsetRect(&r,-W/2,0); InvalidateRect(window,&r,FALSE);
        }
        if(fade>=0.) { fade+=dt/.45; if(fade>=1.) { ShowWindow(window,SW_HIDE); fade=-1.; } else SetLayeredWindowAttributes(window,0,BYTE(255.*(1.-fade)),LWA_ALPHA); }
    }
    bool Open_() const { return window && IsWindowVisible(window); }
};

// ---------------------------------------------------------------- the two games
struct Game { HANDLE process=nullptr; DWORD id=0; int starts=0; double began=0.,beatAt=0.,look=0.; uint32_t beat=0; bool gone=false; std::wstring extra; };

static bool Start(Game& g,int side,const std::wstring& exe,uint32_t server,HANDLE job,bool blind)
{
    const int W=GetSystemMetrics(SM_CXSCREEN),H=GetSystemMetrics(SM_CYSCREEN),half=W/2,x=side?half:0,w=side?W-half:half;
    wchar_t words[2048];
    std::swprintf(words,2048,L"\"%s\" -Bank=%s -Samen=%u.%u.%u.%u -SamenIn -Multiprocess -windowed -ResX=%d -ResY=%d -WinX=%d -WinY=%d -nosplash%s %s",exe.c_str(),side?L"rechts":L"links",
        server>>24,server>>16&255u,server>>8&255u,server&255u,w,H,x,0,blind?L" -RenderOffscreen -unattended -ForceRes":L"",g.extra.c_str());
    STARTUPINFOW how{}; how.cb=sizeof how; PROCESS_INFORMATION made{};
    if(!CreateProcessW(exe.c_str(),words,nullptr,nullptr,FALSE,CREATE_SUSPENDED|CREATE_UNICODE_ENVIRONMENT,nullptr,exe.substr(0,exe.find_last_of(L'\\')).c_str(),&how,&made)) { Note("a game does not start"); return false; }
    // It lives in our job: when this program goes, however it goes, Windows takes the games away as well.
    AssignProcessToJobObject(job,made.hProcess); ResumeThread(made.hThread); CloseHandle(made.hThread);
    if(g.process) CloseHandle(g.process);
    g.process=made.hProcess; g.id=made.dwProcessId; g.starts++; g.began=Now(); g.gone=false;
    char said[64]; std::snprintf(said,sizeof said,"%s started, time %d",side?"right":"left",g.starts); Note(said);
    return true;
}
// The game that somebody already plays by himself out of this same folder: 0 if there is none.
static DWORD Alone(const std::wstring& exe)
{
    DWORD found=0; HANDLE all=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0); if(all==INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W one{}; one.dwSize=sizeof one; const std::wstring name=exe.substr(exe.find_last_of(L'\\')+1);
    for(BOOL on=Process32FirstW(all,&one);on && !found;on=Process32NextW(all,&one)) if(!_wcsicmp(one.szExeFile,name.c_str())) {
        HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,one.th32ProcessID); if(!p) continue;
        wchar_t path[1024]; DWORD n=1024; if(QueryFullProcessImageNameW(p,0,path,&n) && !_wcsicmp(path,exe.c_str())) found=one.th32ProcessID;
        CloseHandle(p);
    }
    CloseHandle(all); return found;
}
// Asked the way the cross of a window asks: it writes down what he has and goes.
static BOOL CALLBACK AskToGo(HWND w,LPARAM who)
{
    DWORD id=0; GetWindowThreadProcessId(w,&id); if(id!=DWORD(who)) return TRUE;
    wchar_t kind[64]{}; GetClassNameW(w,kind,64);                                          // the window of the engine, not its helpers
    if(!std::wcscmp(kind,L"UnrealWindow") || !std::wcscmp(kind,L"nepspel")) PostMessageW(w,WM_CLOSE,0,0);
    return TRUE;
}
// A game that fell over can go on for minutes as far as Windows is concerned: one thread of it is left, that gives back what lay on the
// graphics card (seen with the packaged game: more than 200 s). Nobody plays in it any more. True as soon as the next one fits beside it.
static bool Hollow(const Game& g,double silent)
{
    DWORD code=0; if(GetExitCodeProcess(g.process,&code) && code!=STILL_ACTIVE) return true;
    HANDLE all=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0); if(all==INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W one{}; one.dwSize=sizeof one; DWORD threads=99;
    for(BOOL on=Process32FirstW(all,&one);on;on=Process32NextW(all,&one)) if(one.th32ProcessID==g.id) { threads=one.cntThreads; break; }
    CloseHandle(all); if(threads>2) return false;
    PROCESS_MEMORY_COUNTERS has{}; has.cb=sizeof has;
    return silent>45. || !GetProcessMemoryInfo(g.process,&has,sizeof has) || has.PagefileUsage<(SIZE_T(5)<<30);
}
static std::wstring Whole(const std::wstring& path) { wchar_t out[1024]; const DWORD n=GetFullPathNameW(path.c_str(),1024,out,nullptr); return n && n<1024?std::wstring(out):path; }

int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HANDLE one=CreateMutexW(nullptr,TRUE,L"Local\\WesthavenSamenSpelen");
    if(GetLastError()==ERROR_ALREADY_EXISTS) { if(HWND there=FindWindowW(L"WesthavenSamen",nullptr); there && IsWindowVisible(there)) SetForegroundWindow(there); return 0; }
    wchar_t self[1024]; GetModuleFileNameW(nullptr,self,1024); Folder=self; Folder=Folder.substr(0,Folder.find_last_of(L'\\'));
    std::wstring exe=Folder+L"\\Eiland\\Binaries\\Win64\\Eiland.exe"; Game game[2]; uint32_t server=0; DWORD after=0; bool blind=false;
    {
        int n=0; wchar_t** words=CommandLineToArgvW(GetCommandLineW(),&n);
        for(int i=1;words && i<n;i++) {
            const std::wstring w=words[i]; const auto next=[&] { return i+1<n?std::wstring(words[++i]):std::wstring(); };
            if(w==L"--na") after=DWORD(std::wcstoul(next().c_str(),nullptr,10)); else if(w==L"--links") game[0].extra=next(); else if(w==L"--rechts") game[1].extra=next();
            else if(w==L"--spel") exe=Whole(next()); else if(w==L"--blind") blind=true;
            else if(w==L"--server") { unsigned a=0,b=0,c=0,d=0; if(std::swscanf(next().c_str(),L"%u.%u.%u.%u",&a,&b,&c,&d)==4 && a<256 && b<256 && c<256 && d<256) server=a<<24|b<<16|c<<8|d; }
        }
        if(words) LocalFree(words);
    }
    if(server && !island::samen::HomeNetwork(server)) server=0;
    if(GetFileAttributesW(exe.c_str())==INVALID_FILE_ATTRIBUTES) { MessageBoxW(nullptr,L"Westhaven staat niet in deze map.\nZet \"Samen spelen\" naast Eiland.exe.",L"Samen spelen",MB_ICONINFORMATION); return 1; }
    {
        const std::wstring saved=exe.substr(0,exe.find_last_of(L'\\'))+L"\\..\\..\\Saved"; CreateDirectoryW(saved.c_str(),nullptr); CreateDirectoryW((saved+L"\\Logs").c_str(),nullptr);
        Book=_wfopen((saved+L"\\Logs\\Samen.log").c_str(),L"w");
    }
    gp::GdiplusStartupInput wish; ULONG_PTR paint=0; gp::GdiplusStartup(&paint,&wish,nullptr);
    WSADATA data; WSAStartup(MAKEWORD(2,2),&data);
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);

    HANDLE room=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,DWORD(sizeof(Halves)),island::samen::HalvesName);
    auto* both=room?static_cast<Halves*>(MapViewOfFile(room,FILE_MAP_ALL_ACCESS,0,0,sizeof(Halves))):nullptr;
    if(!both) return 1;
    for(auto& h:both->half) { h.pid=0; h.beat=0; h.loaded=0; h.ready=0; h.pad=0; h.slot=0; h.window=0; }
    both->keys=0; both->stop=0; both->swaps=0; both->robot=0; both->cover=blind?0u:1u; both->known=Halves::Known;
    HANDLE job=CreateJobObjectW(nullptr,nullptr);
    { JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit{}; limit.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE; SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limit,sizeof limit); }

    auto splash=std::make_unique<Splash>();
    if(!blind) splash->Open();
    const auto listen=[] { MSG m; while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } };
    const double none[2]={};
    double before=Now();
    const auto step=[&](const double* part) { const double t=Now(); splash->Step((std::min)(.1,t-before),part); before=t; listen(); };

    // The game that he came from keeps what he has and goes; meanwhile the house is asked for a server.
    std::atomic<bool> asked{false}; std::thread probe([&] { if(!server) server=Probe(1.4); asked=true; });
    DWORD ask=0; double askAt=0.;
    if(!after) { after=ask=Alone(exe); if(ask) Note("he already plays by himself: that one makes room"); }
    HANDLE old=after?OpenProcess(SYNCHRONIZE|PROCESS_TERMINATE,FALSE,after):nullptr;
    for(const double from=Now();!asked || (old && WaitForSingleObject(old,0)==WAIT_TIMEOUT && Now()-from<40.);) {
        if(ask && Now()>askAt) { askAt=Now()+2.; EnumWindows(AskToGo,LPARAM(ask)); }       // more than once: it may still be starting and have no window
        step(none); Sleep(15);
    }
    probe.join();
    if(old) { if(WaitForSingleObject(old,0)==WAIT_TIMEOUT) { Note("it does not go by itself"); TerminateProcess(old,0); WaitForSingleObject(old,3000); } CloseHandle(old); }
    // A server of our own, for this PC only.
    static volatile std::sig_atomic_t enough=0; std::thread hub;
    if(!server) { server=0x7f000001u; Note("a server of our own"); hub=std::thread([] { dienst::Wish w; w.local=true; dienst::Serve(w,enough,[](const char* what) { Note(what); }); }); Sleep(60); }
    else Note("the server of the house");

    bool ending=!Start(game[0],0,exe,server,job,blind) || !Start(game[1],1,exe,server,job,blind);
    // Once they stop: "tot morgen" takes twenty seconds in each of them, and then they write down what they have.
    int code=ending?1:0; double deadline=Now()+4.; bool opened=blind;
    if(ending) both->stop=1;
    const auto lives=[&](int i) {
        Game& g=game[i]; if(!g.process || g.gone || WaitForSingleObject(g.process,0)!=WAIT_TIMEOUT) return false;
        const double t=Now(); const uint32_t beat=both->half[i].beat.load();
        if(beat!=g.beat || g.beatAt<g.began) { g.beat=beat; g.beatAt=t; }
        if(t-g.beatAt<3. || t<g.look) return true;                                       // it draws pictures; or it was looked at a moment ago
        g.look=t+.5; g.gone=Hollow(g,t-g.beatAt); return !g.gone;
    };
    for(;;) {
        const double t=Now(); const bool alive[2]={lives(0),lives(1)};
        if(both->stop.load() && !ending) { ending=true; deadline=t+50.; Note("one of them is done"); }
        for(int i=0;i<2 && !ending;i++) if(!alive[i]) {
            DWORD how=0; GetExitCodeProcess(game[i].process,&how);
            char said[80]; std::snprintf(said,sizeof said,"%s has gone, code %08lx",i?"right":"left",how); Note(said);
            // Closed in the ordinary way: that was the end for both. Fallen over: once more, and the other one does not notice. Somebody else wants to play
            // in this half: it starts again as often as they like.
            const bool other=how==Halves::Again; if(other) game[i].starts=0;
            if(!how || game[i].starts>=3 || (!other && t-game[i].began<6.)) { ending=true; deadline=t+50.; both->stop=1; break; }
            both->half[i].ready=0; both->half[i].loaded=0; both->half[i].pid=0; both->half[i].slot=0; both->half[i].window=0;
            if(!blind && opened) splash->Cover(i);
            Start(game[i],i,exe,server,job,blind);
        }
        if(ending && ((!alive[0] && !alive[1]) || t>deadline)) break;
        double part[2]; bool ready=true;
        for(int i=0;i<2;i++) { part[i]=both->half[i].ready.load()?1.:both->half[i].loaded.load()*.001*.97; ready&=both->half[i].ready.load()!=0 || t-game[i].began>240.; }
        if(splash->Open_() && splash->fade<0. && (ready || ending) && (ending || (splash->shown[0]>.985 && splash->shown[1]>.985))) {
            // There they are. The windows already stand where they belong; the picture goes, and the keyboard is his.
            opened=true; both->cover=0; splash->fade=0.; Note("open");
            AllowSetForegroundWindow(ASFW_ANY); const uint32_t keys=(std::min)(1u,both->keys.load());
            if(HWND w=reinterpret_cast<HWND>(uintptr_t(both->half[keys].window.load())); w && IsWindow(w)) SetForegroundWindow(w);
        }
        step(part);
        Sleep(splash->Open_()?8:120);
    }
    // Whatever is left goes with the job.
    TerminateJobObject(job,0); enough=1; if(hub.joinable()) hub.join();
    Note("closed"); if(Book) std::fclose(Book);
    if(splash->window) DestroyWindow(splash->window);
    UnmapViewOfFile(both); CloseHandle(room); CloseHandle(job); ReleaseMutex(one); CloseHandle(one);
    return code;
}
