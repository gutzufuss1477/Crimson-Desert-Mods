#include "steelheart.hpp"
#include "material/hash_core.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <vector>
using namespace steelheart;

// Isolated fixture process. No game entry point or installed mod is started.
// Exercise the retail game's two buff readers with its actual serialized rows.
struct WireInput;
using WireRead=bool (*)(WireInput*,void*,std::size_t);
struct WireMethods { void* unused[5]; WireRead read; };
struct WireInput { const WireMethods* methods; const Byte* data; std::size_t remaining; };
bool consume(WireInput* stream,void* out,std::size_t size) {
    if (size>stream->remaining) return false;
    std::memcpy(out,stream->data,size);
    stream->data+=size;
    stream->remaining-=size;
    return true;
}
struct KeyRow { unsigned pad,key; std::uint16_t ordinal; };
struct Bucket { unsigned count,pad,key,index; Byte tail[240]; };
struct Registry {
    Byte prefix[0x58]; unsigned bucket_count,used; Byte pad[8];
    Bucket* buckets; KeyRow** rows;
};
static_assert(offsetof(Registry,buckets)==0x68 && sizeof(Bucket)==256);
struct Fixture { unsigned item, count, buff; LONG level; };
static_assert(sizeof(Fixture)==16);

int wmain(int argc,wchar_t** argv) {
    if (argc!=3) return 2;
    char hash[65]{};
    assert(mh067::Sha256File(argv[1],hash) && std::strcmp(hash,"99663eedd467a04b4c79dc1bd250003c9be49e39043eba853052efdb0c4ada8b")==0);
    auto* game=reinterpret_cast<Byte*>(LoadLibraryExW(argv[1],nullptr,DONT_RESOLVE_DLL_REFERENCES));
    assert(game);
    cd::Image image;
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(game);
    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(game+dos->e_lfanew);
    assert(image.init(game,nt->OptionalHeader.SizeOfImage));
    assert(addresses.resolve(image,sites::plan));
    auto** slot=reinterpret_cast<Registry**>(game+addresses.rva(sites::BuffRegistry));
    KeyRow row{0,BuffKey,0};
    KeyRow* rows[]{&row};
    Bucket bucket{1,0,BuffKey,0,{}};
    Registry registry{{},1,1,{},&bucket,rows};
    *slot=&registry;
    static constexpr WireMethods methods{{},consume};
    const auto decode=reinterpret_cast<bool (*)(WireInput*,Array<EquipBuff>*)>(game+addresses.rva(sites::BuffArray));
    std::ifstream file(std::filesystem::path(argv[2]),std::ios::binary);
    assert(file);
    Fixture record{};
    unsigned fixtures=0,changed=0,untouched=0;
    while (file.read(reinterpret_cast<char*>(&record),sizeof(record))) {
        assert(record.count==1 && record.buff==BuffKey && record.level==4);
        row.ordinal=static_cast<std::uint16_t>(1800+fixtures*7);
        EquipBuff entries[3]{{}, {400,77,19}, {500,88,11}};
        Tier tier{};
        std::memset(tier.prefix,0x5a,sizeof(tier.prefix));
        tier.equip={entries,0,3};
        Array<Tier> tiers{&tier,1,1};
        Item item{record.item,{},&tiers};
        WireInput input{&methods,reinterpret_cast<const Byte*>(&record.count),12};
        assert(decode(&input,&tier.equip) && input.remaining==0);
        assert(tier.equip.count==1 && entries[0].ordinal==row.ordinal && entries[0].level==4);
        const auto ordinal=buff_ordinal(game);
        assert(ordinal==row.ordinal);
        tier.equip.count=2; // Additional mod-owned buff on the same item.
        const auto tier_before=tier;
        const auto item_before=item;
        const auto neighbor=entries[1];
        const auto first=apply(&item,ordinal);
        if (record.item==ItemKey) {
            ++changed;
            assert(first==Result::changed && entries[0].level==20);
            assert(apply(&item,ordinal)==Result::already_set);
            entries[0].level=9;
            assert(apply(&item,ordinal)==Result::conflict && entries[0].level==9);
            entries[0].level=4;
            entries[2].ordinal=ordinal;
            tier.equip.count=3;
            assert(apply(&item,ordinal)==Result::conflict && entries[0].level==4);
            tier.equip.count=2;
            assert(apply(&item,Missing)==Result::unavailable && entries[0].level==4);
            assert(apply(&item,42)==Result::unavailable && entries[0].level==4);
        } else {
            ++untouched;
            assert(record.item==1000593 && first==Result::unrelated && entries[0].level==4);
        }
        assert(!std::memcmp(&entries[1],&neighbor,sizeof(neighbor)));
        assert(!std::memcmp(&item,&item_before,sizeof(item)));
        assert(!std::memcmp(&tier,&tier_before,sizeof(tier)));
        ++fixtures;
    }
    assert(file.eof() && file.gcount()==0 && fixtures==4 && changed==2 && untouched==2);
    bucket.count=0;
    assert(buff_ordinal(game)==Missing);
    *slot=nullptr;
    assert(buff_ordinal(game)==Missing);
    std::puts("Retail base + DLC: both Steelheart records 4 -> 20; both neighboring horseshoes stay at 4. Extra buffs, duplicate IDs, other levels and repeat lookup checked.");
}
