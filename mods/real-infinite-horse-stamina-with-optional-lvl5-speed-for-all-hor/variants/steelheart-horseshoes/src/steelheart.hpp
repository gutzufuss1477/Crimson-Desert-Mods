#pragma once
#include <windows.h>
#include <cstdint>
#include <cstddef>
#include <cstring>

namespace steelheart {
using Byte = unsigned char;
constexpr unsigned ItemKey = 1000594;
constexpr unsigned BuffKey = 1000046;
constexpr std::uint16_t Missing = 0xffff;
constexpr std::size_t ReaderRva = 0x181e4a0;
constexpr std::size_t GetterRva = 0x3f0f50;
constexpr std::size_t BuffReaderRva = 0x17dc650;
constexpr std::size_t BuffRegistrySlot = 0x70afd78;
constexpr char GameHash[] = "9a3c2ea9edebd115a3bbeb5691d335d47c82fb864f604b0ed93129cf2b3acfe3";

template<class T> struct Array { T* data; unsigned count, capacity; };
struct EquipBuff { std::uint16_t ordinal, padding; LONG level; };
struct Tier { Byte prefix[0x58]; Array<EquipBuff> equip; Byte suffix[0x18]; };
struct Item { unsigned key; Byte prefix[0x18c]; Array<Tier>* tiers; };
static_assert(sizeof(EquipBuff)==8 && offsetof(EquipBuff,level)==4);
static_assert(sizeof(Tier)==0x80 && offsetof(Tier,equip)==0x58);
static_assert(offsetof(Item,tiers)==0x190);

// The game's buff-reference reader consumes one uint32 via stream slot 5
// and resolves it against the currently loaded registry, including DLC.
struct KeyInput;
using ReadBytes = bool (*)(KeyInput*,void*,std::size_t);
struct InputMethods { void* unused[5]; ReadBytes read; };
struct KeyInput { const InputMethods* methods; unsigned key; bool consumed; };
inline bool read_key(KeyInput* in,void* out,std::size_t bytes) {
    if (!out || bytes!=sizeof(in->key) || in->consumed) return false;
    std::memcpy(out,&in->key,bytes);
    in->consumed=true;
    return true;
}
using BuffReader = bool (*)(KeyInput*,std::uint16_t*);
inline std::uint16_t buff_ordinal(Byte* game) {
    if (!*reinterpret_cast<void**>(game+BuffRegistrySlot)) return Missing;
    static constexpr InputMethods methods{{},read_key};
    KeyInput input{&methods,BuffKey,false};
    std::uint16_t id=Missing;
    const auto read=reinterpret_cast<BuffReader>(game+BuffReaderRva);
    return read(&input,&id) && input.consumed ? id : Missing;
}

enum class Result { unrelated, changed, already_set, conflict, unavailable };
inline Result apply(Item* item,std::uint16_t ordinal) {
    if (!item || item->key!=ItemKey) return Result::unrelated;
    auto* tiers=item->tiers;
    if (ordinal==Missing || !tiers || !tiers->data || tiers->count!=1 || tiers->capacity<1)
        return Result::unavailable;
    const auto& buffs=tiers->data[0].equip;
    if (!buffs.data || !buffs.count || buffs.count>buffs.capacity || buffs.count>256)
        return Result::unavailable;
    EquipBuff* stamina=nullptr;
    for (unsigned i=0;i<buffs.count;++i) {
        if (buffs.data[i].ordinal!=ordinal) continue;
        if (stamina) return Result::conflict;
        stamina=&buffs.data[i];
    }
    if (!stamina) return Result::unavailable;
    const auto before=InterlockedCompareExchange(&stamina->level,20,4);
    if (before==4) return Result::changed;
    return before==20 ? Result::already_set : Result::conflict;
}
}
