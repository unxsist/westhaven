// In portions. A half that starts reads four thousand models before it draws its first picture, and Nanite then takes what it always keeps of them (330 MB) over to
// the card in one go, through one sheet of half a GB that is thrown away again a moment later: exactly while the other half plays, on a card that is full.
// (Its store there is a reserved one: it grows by 16 MB at a time, nothing lies there twice for that.)
// So whenever the painting shows how far the building is (every .3 s), Nanite gets what has come in since. It is the very call that every picture makes.
//   -IslandHap=0: all at once, as before.
#include "IslandSpelersSpel.h"
#include "IslandSamenBank.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RenderGraphBuilder.h"
#include "RenderUtils.h"
#include "Rendering/NaniteStreamingManager.h"
#include "RenderingThread.h"

void wie::Hap()
{
    static const bool bOn=[] { int32 N=1; FParse::Value(FCommandLine::Get(),TEXT("IslandHap="),N); return N!=0 && bank::On(); }();
    if(!bOn) return;
    ENQUEUE_RENDER_COMMAND(WesthavenHap)([](FRHICommandListImmediate& List) {
        if(!DoesPlatformSupportNanite(GMaxRHIShaderPlatform)) return;
        FRDGBuilder Graph(List,RDG_EVENT_NAME("WesthavenHap"));
        Nanite::GStreamingManager.BeginAsyncUpdate(Graph); Nanite::GStreamingManager.EndAsyncUpdate(Graph);
        Graph.Execute();
        // The sheet of this portion goes back at once. The engine keeps such a thing for thirty pictures, and there are none while he builds: without this all portions lay there together.
        for(int i=0;i<32;i++) FRDGBuilder::TickPoolElements();
    });
}
