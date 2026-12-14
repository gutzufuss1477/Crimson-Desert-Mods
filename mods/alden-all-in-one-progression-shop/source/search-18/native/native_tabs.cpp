// Alden category tabs. Copyright 2026 Blablup. MIT.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <mutex>
#include "hash_core.hpp"
#include "filter_core.hpp"
#include "search_navigation.hpp"
#include "profile_generated.hpp"
#include "shop_data.hpp"
#ifdef ALDEN_RUNTIME_UI
#include "ui_patch_core.hpp"
#include "vendor/minhook/include/MinHook.h"
#endif

namespace alden {
using Ptr=std::uintptr_t;
using InitFn=Ptr(__fastcall*)(Ptr,Ptr);
using DestroyFn=Ptr(__fastcall*)(Ptr,unsigned);
using FillFn=void(__fastcall*)(Ptr);
using TickFn=void(__fastcall*)(Ptr,float);
using FindClassFn=Ptr(__fastcall*)(Ptr,const char*);
using ReadTextFn=void(__fastcall*)(Ptr,char*,unsigned);
using SetEditFn=void(__fastcall*)(Ptr,const char*,bool);
using InsertFn=void(__fastcall*)(Ptr,const char*,std::size_t,bool);
void __fastcall insert_hook(Ptr,const char*,std::size_t,bool);
InsertFn originalInsert{};
using TabFn=void(__fastcall*)(Ptr,Ptr,bool,unsigned,unsigned,Ptr);
using CountFn=unsigned char(__fastcall*)(Ptr,unsigned);
using BindFn=Ptr(__fastcall*)(Ptr,Ptr,Ptr,Ptr);
using InfoFn=Ptr(__fastcall*)(Ptr,std::uint32_t);
using SelectFn=void(__fastcall*)(Ptr,unsigned,bool,bool);
using AttributeFn=const char*(__fastcall*)(Ptr,Ptr,const char*);
HMODULE module{};
Ptr base{};
InitFn originalInit{};
DestroyFn originalDestroy{};
FillFn originalFill{};
TickFn originalTick{};
TabFn originalTab{};
CountFn originalCount{};
std::atomic<bool> ready{};
HANDLE logfile=INVALID_HANDLE_VALUE;
SRWLOCK logLock=SRWLOCK_INIT;
// The game initializes UI on a loader thread, then opens/updates it on its
// gameplay UI thread. Publish bindings under the same recursive lock used by
// callbacks; the first fill establishes each root's update-thread ownership.
// Recursion is needed for native Fill -> stock count and Tab -> Fill callbacks.
std::recursive_mutex stateMutex;
struct State {
    Ptr root{},stock{},bar{}; unsigned tab{}; bool busy{},fault{};
    DWORD loaderThread{},ownerThread{};
    bool active{};
    Ptr edit{},field{};
    unsigned bindRetries{};
    unsigned visible{};
    SearchNavigation nav{};
    std::string lastText{};
    search::Filter filter{};
};
State states[16]{};

void log(const char* message) {
    if(logfile==INVALID_HANDLE_VALUE) return;
    AcquireSRWLockExclusive(&logLock);
    char line[600];
    const int n=_snprintf_s(line,sizeof(line),_TRUNCATE,"[%llu] %s\r\n",GetTickCount64(),message);
    if(n>0) { DWORD wrote{}; WriteFile(logfile,line,static_cast<DWORD>(n),&wrote,nullptr); FlushFileBuffers(logfile); }
    ReleaseSRWLockExclusive(&logLock);
}
bool read(Ptr address,void* out,std::size_t bytes) {
    if(!address) return false;
    __try { std::memcpy(out,reinterpret_cast<const void*>(address),bytes); return true; }
    __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template<class T> bool value(Ptr p,T& v) { return read(p,&v,sizeof(v)); }
#ifdef ALDEN_TAB_TESTING
Ptr resolve_test_function(Ptr rva);
template<class Fn> Fn function(Ptr rva) { return reinterpret_cast<Fn>(resolve_test_function(rva)); }
#else
template<class Fn> Fn function(Ptr rva) { return reinterpret_cast<Fn>(base+rva); }
#endif
bool on_ui_thread(const State& s) { return s.ownerThread && s.ownerThread==GetCurrentThreadId(); }
State* by_root(Ptr root) { for(auto& s:states) if(s.root==root) return &s; return nullptr; }
State* by_stock(Ptr stock) { for(auto& s:states) if(s.root && s.stock==stock) return &s; return nullptr; }

#ifdef ALDEN_RUNTIME_UI
#include "runtime_ui.hpp"
#endif

Ptr lookup_info(Ptr getter,Ptr registrySlot,std::uint16_t ordinal) {
#ifdef ALDEN_TAB_TESTING
    const Ptr manager=registrySlot;
#else
    Ptr manager{};
    if(!value(base+registrySlot,manager) || !manager) return 0;
#endif
    return function<InfoFn>(getter)(manager,ordinal);
}
bool is_alden(Ptr stock) {
    Ptr vtable{}; std::uint16_t index{},key{}; std::uint8_t mode{},housing{},alternate{};
    if(!value(stock,vtable) || vtable!=base+profile::StockVtable ||
       !value(stock+0x178,mode) || mode!=0 || !value(stock+0x17a,index) || index==0xffff ||
       !value(stock+0x1f0,housing) || housing || !value(stock+0x1f1,alternate) || alternate) return false;
    const auto info=lookup_info(profile::StoreInfo,profile::StoreRegistry,index);
    return value(info,key) && key==3101;
}

#if defined(ALDEN_RUNTIME_UI) && !defined(ALDEN_TAB_TESTING)
struct ShopAccess {
    template<class T> bool get(Ptr address,T& output) const { return value(address,output); }
    Ptr item(std::uint16_t ordinal) const { return lookup_info(profile::ItemInfo,profile::ItemRegistry,ordinal); }
    bool writable(Ptr address,std::size_t width) const {
        MEMORY_BASIC_INFORMATION page{};
        if(!address || address%width || VirtualQuery(reinterpret_cast<const void*>(address),&page,sizeof(page))!=sizeof(page))
            return false;
        return page.State==MEM_COMMIT && (page.Protect==PAGE_READWRITE || page.Protect==PAGE_WRITECOPY) &&
               address+width<=reinterpret_cast<Ptr>(page.BaseAddress)+page.RegionSize;
    }
};
bool prepare_offers(Ptr stock) {
    if(!stock || !is_alden(stock)) return false;
    std::uint16_t ordinal{};
    Ptr manager{};
    shop_data::Array registry{};
    // ItemInfo's verified current-build getter loads this registry, compares
    // the ordinal against count at +0x28 and indexes 24-byte entries at +0x20.
    if(!value(stock+0x17a,ordinal) || !value(base+profile::ItemRegistry,manager) || !manager ||
       !value(manager+0x18,registry)) return false;
    const auto merchant=lookup_info(profile::StoreInfo,profile::StoreRegistry,ordinal);
    ShopAccess access;
    shop_data::FixResult result{};
    try { result=shop_data::apply(access,merchant,registry); }
    catch(const std::bad_alloc&) { log("SHOP DATA REFUSED: insufficient memory"); return false; }
    char detail[200]{};
    if(result.error) {
        std::snprintf(detail,sizeof(detail),"SHOP DATA REFUSED: %s, key %u",result.error,result.key);
        log(detail); return false;
    }
    std::snprintf(detail,sizeof(detail),"SHOP DATA READY: %zu offers validated; %u DLC item references and %u price fields updated",
                  std::size(shop_data::Offers),result.linked,result.priced);
    log(detail); return true;
}
#else
bool prepare_offers(Ptr) { return false; }
#endif
void show_bar(State& s,bool show) {
    function<FillFn>(show ? profile::Show : profile::Hide)(s.bar);
}
void select_tab(State& s,unsigned tab) {
    function<SelectFn>(profile::SelectTab)(s.bar,button_from_tab(tab),false,false);
}

#include "search_widget.hpp"

Ptr __fastcall init_hook(Ptr root,Ptr result) {
    const auto returned=originalInit(root,result);
    unsigned error{};
    if(!ready.load()) return returned;
    if(!value(result,error) || error) { log("INIT REFUSED: native shop initialization failed"); return returned; }
    Ptr element{};
    if(!value(root+8,element) || !element) { log("INIT REFUSED: root element missing"); return returned; }
    const char* selector=function<AttributeFn>(profile::Attribute)(element,base+profile::TabSelectorKey,"");
    char marker[sizeof("#AldenCategoryTabs")]{};
    if(!selector || !read(reinterpret_cast<Ptr>(selector),marker,sizeof(marker)) ||
       std::memcmp(marker,"#AldenCategoryTabs",sizeof(marker))) {
        Ptr stock{}; std::uint8_t mode=255;
        value(root+0x1f8,stock); if(stock) value(stock+0x178,mode);
        if(mode==0) log("INIT REFUSED: buy UI has no category selector; compiled shop UI overlay not active");
        return returned;
    }
    const std::lock_guard<std::recursive_mutex> lock(stateMutex);
    State* slot=by_root(root);
    if(!slot) for(auto& s:states) if(!s.root) { slot=&s; break; }
    if(!slot) { log("REFUSED: category UI state limit reached"); return returned; }
    Ptr bar{},stock{},vt{}; unsigned bindingError=~0u;
    function<BindFn>(profile::BindTab)(root,reinterpret_cast<Ptr>(&bindingError),
        reinterpret_cast<Ptr>(&bar),base+profile::TabSelectorKey);
    if(bindingError || !bar || !value(bar,vt) || vt!=base+profile::TabVtable ||
       !value(root+0x1f8,stock) || !stock) {
        char message[220];
        _snprintf_s(message,sizeof(message),_TRUNCATE,
            "BIND REFUSED: error=%u root=%p bar=%p vtable=%p stock=%p",bindingError,
            reinterpret_cast<void*>(root),reinterpret_cast<void*>(bar),reinterpret_cast<void*>(vt),reinterpret_cast<void*>(stock));
        log(message); return returned;
    }
#ifdef ALDEN_RUNTIME_UI
    if(!category_controls_ready()) {
        function<FillFn>(profile::Hide)(bar);
        *slot={};
        log("INIT BYPASS: category styles unavailable; tabs hidden and complete native shop list retained");
        return returned;
    }
#endif
    *slot={root,stock,bar,0,false,false,GetCurrentThreadId(),0};
    show_bar(*slot,false);
    char message[160];
    _snprintf_s(message,sizeof(message),_TRUNCATE,
        "BOUND: native category TabBar attached; loader_thread=%lu; awaiting first shop fill",slot->loaderThread);
    log(message);
    return returned;
}
Ptr __fastcall destroy_hook(Ptr root,unsigned flags) {
    if(ready.load()) {
        const std::lock_guard<std::recursive_mutex> lock(stateMutex);
        if(auto* s=by_root(root)) *s={};
    }
    return originalDestroy(root,flags);
}

unsigned char __fastcall count_hook(Ptr stock,unsigned count) {
    if(!ready.load()) return originalCount(stock,count);
    std::unique_lock<std::recursive_mutex> lock(stateMutex);
    auto* s=by_stock(stock);
    if(!s || !on_ui_thread(*s) || s->fault || !is_alden(stock)) {
        lock.unlock(); return originalCount(stock,count);
    }
    s->visible=count;
    if(!s->tab && !s->filter.active()) {
        lock.unlock(); return originalCount(stock,count);
    }
    Ptr entries{}; unsigned actual{},capacity{},depthRows{};
    Row rows[4096];
    bool valid=count<=4096 && value(stock+0x180,entries) && value(stock+0x188,actual) &&
        value(stock+0x18c,capacity) && actual==count && capacity>=count &&
        value(stock+0x170,depthRows) && depthRows==0;
    for(unsigned n=0;valid && n<count;++n) {
        Ptr record{},description{}; std::uint8_t type{}; std::uint16_t index{};
        valid=value(entries+n*sizeof(Ptr),record) && record && value(record+0x38,description) && description &&
            value(description+0x78,type) && type==0 && value(description+0x50,index) && index!=0xffff;
        if(!valid) break;
        const auto info=lookup_info(profile::ItemInfo,profile::ItemRegistry,index);
        rows[n].stock=record;
        // +0x28 is the compact purchase-array position; +0x2c retains the
        // authored stock identity when removed/conditional offers create holes.
        // Read the stable identity for classification; never rewrite either field.
        valid=value(info,rows[n].item) && value(record+0x2c,rows[n].index) && category(rows[n])!=255;
    }
    std::size_t selected{};
    if(!valid || !select_rows(rows,count,s->tab,reinterpret_cast<Ptr*>(entries),capacity,selected,&s->filter)) {
        s->fault=true; s->tab=0;
        s->filter={};
        const bool wasBusy=s->busy;
        s->busy=true;
        select_tab(*s,0);
        s->busy=wasBusy;
        log("REFUSED: unfamiliar stock layout/catalog; complete native assortment retained");
        lock.unlock(); return originalCount(stock,count);
    }
    s->visible=static_cast<unsigned>(selected);
    *reinterpret_cast<unsigned*>(stock+0x188)=s->visible;
    // The grid count setter clamps scrolling. Keep its focused item in bounds too.
    unsigned focus{};
    if(value(stock+0x120,focus) && (selected==0 || focus>=selected))
        *reinterpret_cast<unsigned*>(stock+0x120)=0;
    char text[150];
    _snprintf_s(text,sizeof(text),_TRUNCATE,"FILTER: tab=%u native_rows=%u visible_rows=%zu",s->tab,count,selected);
    log(text);
    lock.unlock(); return originalCount(stock,static_cast<unsigned>(selected));
}

void __fastcall fill_hook(Ptr root) {
    if(!ready.load()) { originalFill(root); return; }
    std::unique_lock<std::recursive_mutex> lock(stateMutex);
    State* s=by_root(root);
    if(!s) { lock.unlock(); originalFill(root); return; }
    if(!s->ownerThread) {
        s->ownerThread=GetCurrentThreadId();
        char message[160];
        _snprintf_s(message,sizeof(message),_TRUNCATE,
            "UI THREAD: loader=%lu update=%lu; ownership set by first shop fill",s->loaderThread,s->ownerThread);
        log(message);
    }
    if(!on_ui_thread(*s)) {
        log("FILL REFUSED: update thread changed after first fill");
        lock.unlock(); originalFill(root); return;
    }
    s->nav={};
    s->active=false; s->filter={}; s->lastText.clear();
    s->edit=s->field=0; s->bindRetries=0;
    s->tab=0; s->fault=false; s->busy=true; value(root+0x1f8,s->stock);
    const bool knownBefore=s->stock && is_alden(s->stock);
    if(knownBefore) prepare_offers(s->stock);
    originalFill(root);
    // Some openings assign the active merchant during the first native fill.
    // Refresh once in that case so icons and sale prices use the fixed data.
    if(!knownBefore && s->stock && is_alden(s->stock) && prepare_offers(s->stock)) originalFill(root);
    unsigned headers{};
    const bool active=value(s->bar+0xd0,headers) && headers==HeaderCount && is_alden(s->stock);
    if(active) {
        select_tab(*s,0);
        s->active=true;
        if(!bind_search(*s)) s->bindRetries=3;
    }
    show_bar(*s,active);
    s->busy=false;
    log(active ? "OPEN: Alden, category tabs including Original, default All" : "HIDDEN: another merchant or unsupported TabBar");
}

void __fastcall tab_hook(Ptr root,Ptr bar,bool preview,unsigned previous,unsigned selected,Ptr header) {
    if(!ready.load()) { originalTab(root,bar,preview,previous,selected,header); return; }
    std::unique_lock<std::recursive_mutex> lock(stateMutex);
    auto* s=by_root(root);
    if(!s || !on_ui_thread(*s) || s->bar!=bar) {
        lock.unlock(); originalTab(root,bar,preview,previous,selected,header); return;
    }
    if(preview || s->busy || selected>=HeaderCount || !is_alden(s->stock)) return;
    if(selected==SearchButton) {
        if(!s->active || s->fault || s->nav.selected) return;
        s->nav.begin();
        selected=0; // A navigated search always starts across the full shop.
    } else {
        s->nav={};
        selected=tab_from_button(selected);
    }
    if(s->tab==selected && !s->fault) return;
    s->tab=selected; s->fault=false; s->busy=true;
    // Use the game's existing full list/focus/tooltip refresh. Its stock count
    // callback filters the original records before any visible rows are built.
    originalFill(root);
    if(s->fault) select_tab(*s,0);
    s->busy=false;
}

bool mounted_ui(const std::wstring& directory) {
    const auto manifest=directory+L"dmm\\manifest.tsv";
    HANDLE f=CreateFileW(manifest.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,
                         OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    if(!GetFileSizeEx(f,&size) || size.QuadPart<1 || size.QuadPart>1048576) { CloseHandle(f); return false; }
    std::string contents(static_cast<std::size_t>(size.QuadPart),'\0'); DWORD got{};
    const bool ok=ReadFile(f,contents.data(),static_cast<DWORD>(contents.size()),&got,nullptr)!=FALSE;
    CloseHandle(f);
    if(!ok || got!=contents.size()) return false;
    unsigned seen=0;
    for(std::size_t start=0;start<contents.size();) {
        auto end=contents.find('\n',start);
        auto line=contents.substr(start,end==std::string::npos ? end : end-start);
        start=end==std::string::npos ? contents.size() : end+1;
        if(!line.empty() && line.back()=='\r') line.pop_back();
        const char* expected=nullptr; unsigned bit=0; std::size_t offset=0;
        const std::string html="file\tui/xml/gamemain/play/npcstorebuyview2.html\t";
#ifdef ALDEN_RUNTIME_UI
        const std::string css="file\tui/xml/gamemain/play/aldencategorytabs.css\t";
#else
        const std::string css="file\tui/xml/gamemain/play/npcstore2.css\t";
#endif
        const std::string binary="file\tui/bin__/npcstorebuyview2_game.uibinary\t";
#ifdef ALDEN_RUNTIME_UI
        // No HTML/binary replacement is required. When a compiled buy UI is
        // mounted, it must be one of the supported unmodified game/BI inputs.
        if(line.compare(0,css.size(),css)==0) { expected=runtime::CssHash; bit=2; offset=css.size(); }
        if(line.compare(0,binary.size(),binary)==0) { expected=runtime::VanillaInputHash; bit=4; offset=binary.size(); }
#else
        if(line.compare(0,html.size(),html)==0) { expected=profile::HtmlHash; bit=1; offset=html.size(); }
        if(line.compare(0,css.size(),css)==0) { expected=profile::CssHash; bit=2; offset=css.size(); }
        if(line.compare(0,binary.size(),binary)==0) { expected=profile::BinaryUiHash; bit=4; offset=binary.size(); }
#endif
        if(!expected) continue;
        if(seen&bit) return false;
        wchar_t path[32768]{}; char digest[65]{};
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,line.c_str()+offset,-1,path,32768) ||
           !mh067::Sha256File(path,digest)) return false;
#ifdef ALDEN_RUNTIME_UI
        if(std::strcmp(expected,digest) && !(bit==4 && !std::strcmp(digest,runtime::BetterInputHash))) return false;
#else
        if(std::strcmp(expected,digest)) return false;
#endif
        seen|=bit;
    }
#ifdef ALDEN_RUNTIME_UI
    return (seen&2)!=0;
#else
    return seen==7;
#endif
}
bool exchange(Ptr slot,Ptr expected,Ptr desired) {
    if(slot%sizeof(Ptr)) return false;
    DWORD old{};
    if(!VirtualProtect(reinterpret_cast<void*>(slot),sizeof(Ptr),PAGE_READWRITE,&old)) return false;
    const auto before=InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(slot),
        reinterpret_cast<void*>(desired),reinterpret_cast<void*>(expected));
    DWORD unused{};
    if(!VirtualProtect(reinterpret_cast<void*>(slot),sizeof(Ptr),old,&unused)) log("WARNING: vtable protection restore failed");
    return reinterpret_cast<Ptr>(before)==expected;
}
// Two calls in BuildStock must agree on the item getter. Steelheart can
// already own its five-byte entry, but the remaining code must still match.
bool valid_item_lookup(const cd::Image& image,const cd::Addresses& addresses) {
    const auto entry=addresses.rva(profile::sites::ItemInfo);
    constexpr unsigned char prologue[]={0x48,0x89,0x5c,0x24,0x08};
    cd::Sha sha;
    if(!cd::matches(image,entry+5,profile::sites::itemLookupBody,sha)) return false;
    if(!std::memcmp(image.base+entry,prologue,sizeof(prologue))) return true;
    if(image.get<uint8_t>(entry)!=0xe9) return false;
    const auto shoes=GetModuleHandleW(L"Steelheart Horseshoes - 20 Stamina Regen.asi");
    if(!shoes) return false;
    const auto published=GetProcAddress(shoes,"SteelheartItemLookup");
    Ptr owner{};
    return published && value(reinterpret_cast<Ptr>(published),owner) &&
           owner==reinterpret_cast<Ptr>(image.base+entry);
}

DWORD WINAPI initialize(void*) {
    wchar_t self[32768]{},exe[32768]{};
    if(!GetModuleFileNameW(module,self,32768) || !GetModuleFileNameW(nullptr,exe,32768)) return 1;
    const auto leaf=wcsrchr(exe,L'\\');
    if(!leaf || _wcsicmp(leaf+1,L"CrimsonDesert.exe")) return 2;
    const auto logPath=std::wstring(self)+L".log";
    logfile=CreateFileW(logPath.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,
                        CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
#ifdef ALDEN_RUNTIME_UI
    log(runtime::Version);
#else
    log("Alden Category Tabs v17.1 / Steam 26361232 / single-step keyboard and controller tabs");
#endif
    const std::wstring directory(exe,static_cast<std::size_t>(leaf-exe+1));
    if(!mounted_ui(directory)) {
#ifdef ALDEN_RUNTIME_UI
        log("REFUSED: own category CSS missing/different or legacy/unsupported buy UI overlay; remove old Alden UI files");
#else
        log("REFUSED: category HTML/CSS/compiled UI missing or different");
#endif
        return 4;
    }
    base=reinterpret_cast<Ptr>(GetModuleHandleW(nullptr));
    cd::Image image;
    cd::Addresses addresses;
    if(!cd::loaded_image(image) || !addresses.resolve(image,profile::sites::plan)) {
        char detail[192]{};
        std::snprintf(detail,sizeof(detail),"REFUSED: %s (site %u)",addresses.failure,addresses.failed_id);
        log(detail);
        return 5;
    }
    if(!valid_item_lookup(image,addresses)) {
        log("REFUSED: item lookup differs or has an unrecognized owner");
        return 5;
    }
    profile::bind(addresses);
    originalInit=function<InitFn>(profile::Init); originalDestroy=function<DestroyFn>(profile::Destroy);
    originalFill=function<FillFn>(profile::Fill); originalTab=function<TabFn>(profile::TabChanged);
    originalTick=function<TickFn>(profile::Tick);
    originalCount=function<CountFn>(profile::SetCount);
    struct Hook { Ptr slot,expected,replacement; };
    const Hook hooks[]={
        {base+profile::RootVtable+8,base+profile::Init,reinterpret_cast<Ptr>(&init_hook)},
        {base+profile::RootVtable,base+profile::Destroy,reinterpret_cast<Ptr>(&destroy_hook)},
        {base+profile::RootVtable+27*8,base+profile::Fill,reinterpret_cast<Ptr>(&fill_hook)},
        {base+profile::RootVtable+36*8,base+profile::Tick,reinterpret_cast<Ptr>(&tick_hook)},
        {base+profile::RootVtable+114*8,base+profile::TabChanged,reinterpret_cast<Ptr>(&tab_hook)},
        {base+profile::StockVtable+181*8,base+profile::SetCount,reinterpret_cast<Ptr>(&count_hook)},
    };
    for(const auto& h:hooks) { Ptr current{}; if(!value(h.slot,current) || current!=h.expected) {
        log("REFUSED: vtable already changed"); return 6; } }
    HMODULE pinned{};
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&init_hook),&pinned)) return 7;
#ifdef ALDEN_RUNTIME_UI
    if(!prepare_runtime_hook()) return 9;
#endif
    std::size_t installed=0;
    for(const auto& h:hooks) {
        if(!exchange(h.slot,h.expected,h.replacement)) {
            while(installed) { const auto& prior=hooks[--installed]; exchange(prior.slot,prior.replacement,prior.expected); }
#ifdef ALDEN_RUNTIME_UI
            discard_runtime_hook();
#endif
            log("REFUSED: concurrent hook change; previous hooks rolled back"); return 8;
        }
        ++installed;
    }
#ifdef ALDEN_RUNTIME_UI
    if(!enable_runtime_hook()) {
        while(installed) { const auto& prior=hooks[--installed]; exchange(prior.slot,prior.replacement,prior.expected); }
        discard_runtime_hook();
        log("REFUSED: UI decoder hook activation failed; callback hooks rolled back"); return 10;
    }
#endif
    ready=true;
    log("ARMED: six UI callbacks installed; waiting for Alden buy screen");
    return 0;
}
}

#ifndef ALDEN_TAB_TESTING
BOOL APIENTRY DllMain(HMODULE self,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        alden::module=self;
        DisableThreadLibraryCalls(self);
        HANDLE thread=CreateThread(nullptr,0,alden::initialize,nullptr,0,nullptr);
        if(thread) CloseHandle(thread);
    }
    return TRUE;
}
#endif
