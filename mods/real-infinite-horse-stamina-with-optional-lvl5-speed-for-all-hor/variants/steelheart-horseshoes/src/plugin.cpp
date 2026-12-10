#include "steelheart.hpp"
#include "material/hash_core.hpp"
#include "vendor/minhook/include/MinHook.h"
#include <cwchar>

namespace {
using namespace steelheart;
using ItemReader = bool (*)(void*,Item*);
using ItemGetter = Item* (*)(void*,unsigned);
ItemReader original_reader{};
ItemGetter original_getter{};
Byte* game{};
wchar_t log_file[32768]{};
SRWLOCK log_lock=SRWLOCK_INIT;
volatile LONG seen{};

void log_line(const char* line) {
    AcquireSRWLockExclusive(&log_lock);
    HANDLE file=CreateFileW(log_file,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
                            nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file!=INVALID_HANDLE_VALUE) {
        DWORD written;
        WriteFile(file,line,static_cast<DWORD>(std::strlen(line)),&written,nullptr);
        WriteFile(file,"\r\n",2,&written,nullptr);
        CloseHandle(file);
    }
    ReleaseSRWLockExclusive(&log_lock);
}
void observe(Item* item) {
    if (!item || item->key!=ItemKey) return;
    Result result;
    __try { result=apply(item,buff_ordinal(game)); }
    __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        result=Result::unavailable;
    }
    const LONG bit=1L<<static_cast<int>(result);
    if (InterlockedOr(&seen,bit)&bit) return;
    switch (result) {
    case Result::changed: log_line("Applied: Steelheart 1000594, stamina buff 1000046, level 4 -> 20."); break;
    case Result::already_set: log_line("Verified: Steelheart stamina buff is already level 20."); break;
    case Result::conflict: log_line("Skipped: conflicting level or duplicate stamina buff on Steelheart."); break;
    default: log_line("Skipped: Steelheart tier or stamina buff unavailable."); break;
    }
}
bool read_item(void* stream,Item* item) {
    const bool ok=original_reader(stream,item);
    if (ok) observe(item);
    return ok;
}
Item* get_item(void* registry,unsigned index) {
    auto* item=original_getter(registry,index);
    observe(item);
    return item;
}
template<class Fn>
bool create(void* at,const Byte* expected,std::size_t size,Fn hook,Fn& original) {
    return std::memcmp(at,expected,size)==0 &&
        MH_CreateHook(at,reinterpret_cast<void*>(hook),reinterpret_cast<void**>(&original))==MH_OK;
}
DWORD WINAPI start(void*) {
    wchar_t exe[32768]{};
    const DWORD length=GetModuleFileNameW(nullptr,exe,_countof(exe));
    if (!length || length>=_countof(exe)) return 1;
    const auto slash=std::wcsrchr(exe,L'\\');
    if (!slash || _wcsicmp(slash+1,L"CrimsonDesert.exe")!=0) return 1;
    wcsncpy_s(log_file,exe,static_cast<std::size_t>(slash+1-exe));
    if (wcscat_s(log_file,L"SteelheartHorseshoes.log")) return 1;
    char digest[65]{};
    if (!mh067::Sha256File(exe,digest) || std::strcmp(digest,GameHash)) {
        log_line("Skipped: unsupported game executable (requires Steam build 27279318).");
        return 1;
    }
    game=reinterpret_cast<Byte*>(GetModuleHandleW(nullptr));
    constexpr Byte buff_head[]{0x40,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0x01,0x48,0x8b,0xfa};
    if (std::memcmp(game+BuffReaderRva,buff_head,sizeof(buff_head))) {
        log_line("Skipped: game buff reader has changed.");
        return 1;
    }
    HMODULE pinned{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCWSTR>(&start),&pinned) || MH_Initialize()!=MH_OK) {
        log_line("Skipped: plugin initialization failed.");
        return 1;
    }
    constexpr Byte reader_head[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x68,0x20,0x56,0x57,0x41,0x56};
    constexpr Byte getter_head[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57};
    const bool reader=create(game+ReaderRva,reader_head,sizeof(reader_head),read_item,original_reader);
    const bool getter=create(game+GetterRva,getter_head,sizeof(getter_head),get_item,original_getter);
    if ((!reader && !getter) || MH_EnableHook(MH_ALL_HOOKS)!=MH_OK) {
        log_line("Skipped: could not enable item callbacks.");
        MH_Uninitialize();
        return 1;
    }
    log_line(reader && getter ? "Ready: Steelheart v16, build 27279318, item load and lookup." :
             reader ? "Ready: Steelheart v16, item load only." : "Ready: Steelheart v16, item lookup only.");
    return 0;
}
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if (reason==DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        if (HANDLE thread=CreateThread(nullptr,0,start,nullptr,0,nullptr)) CloseHandle(thread);
    }
    return TRUE;
}
