#ifdef WIN32

#include "platform/TimerWait.h"
#include <cstdio>
#include <atomic>
#include <thread>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL Win32 timer wait:%d: %s\n",__LINE__,#c);return 1;}}while(0)
struct State
{
    std::uint32_t busy=0xa5a5a5a5;
    unsigned accepted=0,filtered=0,procedure=0,nested=0,generated=0,nonTimer=0,sent=0,quit=0;
    bool observed=true;
};
State* testState=nullptr;
bool Filter(MSG& message)
{
    testState->observed&=testState->busy==1;
    if(message.message==WM_QUIT)++testState->quit;
    if(message.message==WM_TIMER&&message.wParam==2){++testState->filtered;return true;}
    return false;
}
VOID CALLBACK TimerProcedure(HWND,UINT,UINT_PTR,DWORD)
{++testState->procedure;testState->observed&=testState->busy==1;}
LRESULT CALLBACK WindowProcedure(HWND hwnd,UINT message,WPARAM parameter,LPARAM data)
{
    if(message==WM_APP+1){++testState->nonTimer;return 0;}
    if(message==WM_APP+2){++testState->sent;testState->observed&=testState->busy==1;return 0;}
    if(message==WM_TIMER){
        testState->observed&=testState->busy==1;
        if(parameter==1){++testState->accepted;SendMessageA(hwnd,WM_APP+2,0,0);}
        if(parameter==4){
            if(!PostMessageA(hwnd,WM_TIMER,5,0))testState->observed=false;
            sc2k::platform::WaitForTimerMessages(testState->busy,0,Filter);
            testState->observed&=testState->busy==1;
        }
        if(parameter==5)++testState->nested;
        if(parameter==9)++testState->generated;
        return 0;
    }
    return DefWindowProcA(hwnd,message,parameter,data);
}
struct Window
{
    HWND handle=nullptr;
    ~Window(){if(handle)DestroyWindow(handle);}
};
int main()
{
    State state;testState=&state;
    WNDCLASSA windowClass{};windowClass.lpfnWndProc=WindowProcedure;windowClass.hInstance=GetModuleHandleA(nullptr);windowClass.lpszClassName="SC2KTimerWaitTest";
    CHECK(RegisterClassA(&windowClass));Window window;
    window.handle=CreateWindowExA(0,windowClass.lpszClassName,"",0,0,0,0,0,HWND_MESSAGE,nullptr,windowClass.hInstance,nullptr);
    CHECK(window.handle&&PostMessageA(window.handle,WM_APP+1,0,0));
    for(unsigned id=1;id<=4;++id){
        if(id==3)CHECK(SetTimer(window.handle,3,1000000,TimerProcedure));
        CHECK(PostMessageA(window.handle,WM_TIMER,id,id==3?reinterpret_cast<LPARAM>(TimerProcedure):0));
        sc2k::platform::WaitForTimerMessages(state.busy,0,Filter);
        if(id==3)KillTimer(window.handle,3);
        CHECK(state.busy==0xa5a5a5a5);
    }
    if(state.accepted!=1||state.filtered!=1||state.procedure!=1||state.nested!=1||state.sent!=1||state.nonTimer!=0||!state.observed){
        std::fprintf(stderr,"counts: accepted%u filtered%u procedure%u nested%u sent%u nonTimer%u observed%d\n",state.accepted,state.filtered,state.procedure,state.nested,state.sent,state.nonTimer,state.observed);
        CHECK(false);
    }
    MSG message;CHECK(PeekMessageA(&message,window.handle,WM_APP+1,WM_APP+1,PM_REMOVE));
    CHECK(message.message==WM_APP+1);
    // Windows retrieves WM_QUIT despite the timer range. The original wait
    // removes it without a dedicated branch, so preserve that behavior.
    PostQuitMessage(37);sc2k::platform::WaitForTimerMessages(state.busy,0,Filter);
    CHECK(state.quit==1&&!PeekMessageA(&message,nullptr,WM_QUIT,WM_QUIT,PM_REMOVE));
    CHECK(SetTimer(window.handle,9,1,nullptr));
    for(unsigned attempt=0;attempt<10&&state.generated==0;++attempt)
        sc2k::platform::WaitForTimerMessages(state.busy,100,Filter);
    KillTimer(window.handle,9);
    CHECK(state.generated>0&&state.busy==0xa5a5a5a5&&state.observed);
    // Cross-thread nonqueued sends are dispatched inside PeekMessage itself,
    // even though the requested queue filter remains WM_TIMER only.
    std::atomic<bool> finished{false},sent{false};
    std::thread sender([&]{
        DWORD_PTR result=0;
        sent=SendMessageTimeoutA(window.handle,WM_APP+2,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,2000,&result)!=0;
        finished=true;
    });
    for(unsigned attempt=0;attempt<20&&!finished;++attempt)
        sc2k::platform::WaitForTimerMessages(state.busy,100,Filter);
    sender.join();CHECK(sent&&state.sent==2&&state.observed&&state.busy==0xa5a5a5a5);
    std::puts("Win32 timer wait OK: queue filter, PreTranslate, TimerProc, nested busy, sent message, WM_QUIT, generated timer");
    return 0;
}

#endif // WIN32
