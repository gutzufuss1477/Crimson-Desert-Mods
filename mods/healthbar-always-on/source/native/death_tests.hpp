#include <array>
namespace death_test {
using namespace healthbar;
template<size_t N> using Blob=std::array<uint8_t,N>;
template<size_t N> uintptr_t addr(Blob<N>& b) {return reinterpret_cast<uintptr_t>(b.data());}
template<size_t N,class T> void set(Blob<N>& b,size_t i,T v) {std::memcpy(b.data()+i,&v,sizeof(v));}
struct Enemy {
    Blob<0x90> actor{}; Blob<8> category{}; Blob<0x28> components{}; Blob<0x298> state{};
    Blob<0x120> head{}; Blob<0xc0> gauge{}; Blob<16> node{};
    bool missing{};
};
Blob<0x270> stateType{};
Blob<0x190> root{};
Enemy enemies[3]{};
uintptr_t entries[3]{};
unsigned queries{},releases{},framesRun{};
bool worldReady{};
bool __fastcall defeated(uintptr_t state) {return *reinterpret_cast<const uint8_t*>(state+0x294)!=0;}
bool valid(uintptr_t fn) {return fn==reinterpret_cast<uintptr_t>(&defeated);}
ActorReference* __fastcall lookup(uintptr_t,ActorReference* ref,uint32_t id) {
    require(id>=1 && id<=3,"entry has its own actor key");
    ++queries;
    const auto& enemy=enemies[id-1];
    ref->valid=!enemy.missing;
    ref->actor=reinterpret_cast<uintptr_t>(enemy.actor.data());
    return ref;
}
void __fastcall release(ActorReference*) {++releases;}
void __fastcall hide(uintptr_t hp) {
    auto* p=reinterpret_cast<uint8_t*>(hp);p[0xbd]=0;p[0xbe]=1;
}
void __fastcall count_frame(uintptr_t) {++framesRun;}
void run() {
    constexpr uintptr_t headClass=100,gaugeClass=200;
    set(stateType,0x268,reinterpret_cast<uintptr_t>(&defeated));
    for(uint32_t i=0;i<3;++i) {
        auto& e=enemies[i];set(e.actor,0x68,addr(e.components));set(e.components,0x20,addr(e.state));
        set(e.actor,0x88,addr(e.category));e.category[1]=1;
        set(e.state,0,addr(stateType));set(e.head,0,headClass);set(e.head,0xe0,addr(e.gauge));
        set(e.gauge,0,gaugeClass);e.gauge[0xbd]=1;
        set(e.node,4,i+1);set(e.node,8,addr(e.head));entries[i]=addr(e.node);
    }
    set(root,0x174,uint32_t{3});set(root,0x188,reinterpret_cast<uintptr_t>(entries));
    death={lookup,release,hide,headClass,gaugeClass,valid,[](){return worldReady;}};
    require(!hide_defeated_bars(addr(root)) && !queries,"menu with no actor registry skips all lookups");
    worldReady=true;
    require(hide_defeated_bars(addr(root))==0 && queries==3 && releases==3,"three living actors retain bars");
    enemies[0].state[0x293]=1;enemies[1].state[0x294]=1;
    require(hide_defeated_bars(addr(root))==2 && enemies[2].gauge[0xbd]==1,"both native death paths hide only their own HP gauge");
    require(!hide_defeated_bars(addr(root)) && queries==7 && releases==7,"already hidden gauges are skipped");
    enemies[2].missing=true;
    require(hide_defeated_bars(addr(root))==1 && releases==queries,"despawn removes the remaining bar");
    enemies[0].state[0x293]=0;enemies[0].gauge[0xbd]=1;enemies[0].gauge[0xbe]=0;
    require(!hide_defeated_bars(addr(root)) && enemies[0].gauge[0xbd],"a recycled or revived living actor is never remembered as dead");
    enemies[0].category[1]=7;enemies[0].state[0x294]=1;
    require(!hide_defeated_bars(addr(root)) && enemies[0].gauge[0xbd],"breakables use their own HUD logic");
    enemies[0].category[1]=3;enemies[0].state[0x294]=0;
    installedMode=UiMode::single;patchState=0;original=count_frame;
    enemies[0].state[0x293]=1;update_hook(addr(root));
    require(patchState==0 && framesRun==1 && enemies[0].gauge[0xbe],"Classic runs corpse cleanup without changing target selection");
    std::puts("PASS: living enemies, both native death signals, despawn, reused widgets, reference lifetime and Classic selection.");
}
}
