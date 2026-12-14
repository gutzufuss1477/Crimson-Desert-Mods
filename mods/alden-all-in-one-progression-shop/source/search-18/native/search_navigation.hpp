#pragma once
#pragma comment(lib,"user32.lib")

namespace alden {
struct NavigationInput {
    bool foreground{},navigationHeld{},focusKey{};
};
#ifdef ALDEN_TAB_TESTING
inline NavigationInput testInput{true};
inline NavigationInput navigation_input() {return testInput;}
#else
inline NavigationInput navigation_input() {
    DWORD pid{};
    GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    if(pid!=GetCurrentProcessId()) return {};
    auto down=[](int key){return (GetAsyncKeyState(key)&0x8000)!=0;};
    return {true,down('Z') || down('C') || down(VK_LBUTTON),down(VK_F3)};
}
#endif

struct SearchNavigation {
    bool selected{},pending{},focusHeld{};
    void begin() { selected=pending=true; }
    bool focus_requested() {
        if(!selected) return false;
        const auto input=navigation_input();
        if(!input.foreground) return false;
        const bool focus=input.focusKey && !focusHeld;
        focusHeld=input.focusKey;
        if(pending && input.navigationHeld) return false;
        if(!pending && !focus) return false;
        pending=false;
        return true;
    }
};
}
