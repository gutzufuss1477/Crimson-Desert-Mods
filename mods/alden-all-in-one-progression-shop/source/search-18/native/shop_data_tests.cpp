#include "shop_data.hpp"
#include "filter_core.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

using namespace alden::shop_data;
static void require(bool ok,const char* msg) {
    if(!ok) { std::fprintf(stderr,"FAIL: %s\n",msg); std::exit(1); }
}
template<class T> static void put(Address dest,const T& v) { std::memcpy(reinterpret_cast<void*>(dest),&v,sizeof(v)); }
template<class T> static Address addr(T& obj) { return reinterpret_cast<Address>(&obj); }
struct PriceRow { std::uint16_t currency; std::uint8_t pad[6]; std::uint64_t value; std::uint32_t sym; std::uint16_t wrapper; std::uint16_t tail; };
static_assert(sizeof(PriceRow)==24 && offsetof(PriceRow,wrapper)==20);
struct MockItem {
    alignas(8) unsigned char data[0x1b0]{}, level[0x68]{};
    Array levels{};
    PriceRow basePrices[2]{},tierPrices[2]{};
};
struct Fixture {
    alignas(8) unsigned char merchant[0x70]{};
    std::vector<std::array<unsigned char,104>> stock{std::size(Offers)};
    std::vector<std::array<unsigned char,128>> desc{std::size(Offers)};
    std::vector<RegisteredItem> ids;
    std::vector<MockItem> items;
    std::unordered_map<unsigned,std::uint16_t> ordinal;
    Array registry{};
    template<class T> bool get(Address from,T& out) {
        if(!from)return false;
        std::memcpy(&out,reinterpret_cast<const void*>(from),sizeof(T)); return true;
    }
    bool writable(Address,std::size_t) { return true; }
    Address item(std::uint16_t id) { return ids.at(id).data; }
    Fixture() {
        std::set<unsigned> keys{1};
        for(const auto& o:Offers) keys.insert(o.item);
        for(const auto& p:Prices) keys.insert(p.currency);
        items.resize(keys.size());
        for(auto key:keys) {
            auto ix=static_cast<std::uint16_t>(ids.size());
            ordinal[key]=ix; auto& it=items[ix]; put(addr(it.data),key);
            ids.push_back({key,0,{},addr(it.data),0});
        }
        registry={addr(ids.front()),static_cast<unsigned>(ids.size()),static_cast<unsigned>(ids.size())};
        put(addr(merchant),std::uint16_t{3101});
        put(addr(merchant)+0x50,Array{addr(stock.front()),std::size(Offers),std::size(Offers)});
        for(unsigned i=0;i<std::size(Offers);++i) {
            const auto& o=Offers[i]; Address r=addr(stock[i]),d=addr(desc[i]);
            put(r+0x28,i); put(r+0x2c,o.saved); put(r+0x38,d);
            put(d+0x50,o.dlc ? std::uint16_t{0xffff} : ordinal.at(o.item));
            put(d+0x78,std::uint8_t{0});
        }
        for(const auto& rule:Prices) {
            auto& it=items[ordinal.at(rule.item)];
            auto& row=(rule.tier?it.tierPrices:it.basePrices)[rule.slot];
            row.currency=row.wrapper=ordinal.at(rule.currency);
            row.value=rule.original;
            if(rule.tier) {
                it.levels={addr(it.level),rule.levels,rule.levels};
                put(addr(it.data)+0x190,addr(it.levels));
                put(addr(it.level)+0x48,Array{addr(it.tierPrices),2,2});
            } else put(addr(it.data)+0x198,Array{addr(it.basePrices),2,2});
        }
    }
};
int main() {
    Fixture f;
    auto& last=f.items[f.ordinal.at(Prices[std::size(Prices)-1].item)];
    const auto& lastRule=Prices[std::size(Prices)-1];
    auto& lastAmount=(lastRule.tier?last.tierPrices:last.basePrices)[lastRule.slot].value;
    lastAmount=987654;
    auto before=f.desc;
    auto result=apply(f,addr(f.merchant),f.registry);
    auto& wound=f.items[f.ordinal.at(1002580)];
    auto& destruction=f.items[f.ordinal.at(1002785)];
    require(result.error && f.desc==before && wound.basePrices[0].value==2000 &&
            destruction.tierPrices[0].value==633,"late conflicting price leaves every offer and price intact");
    lastAmount=lastRule.original;
    result=apply(f,addr(f.merchant),f.registry);
    constexpr unsigned weapons=alden::GearTab==10 ? 25 : 0;
    constexpr unsigned expansion=alden::GearTab==10 ? 234+weapons : 0;
    const auto changed=std::count_if(std::begin(Prices),std::end(Prices),[](Price p) {return p.original!=1;});
    require(!result.error && result.linked==expansion && result.priced==static_cast<unsigned>(changed),"complete catalog correction");
    require(wound.basePrices[0].value==1 && wound.tierPrices[0].value==1 &&
            destruction.basePrices[0].value==1 && destruction.tierPrices[0].value==1,
            "both screenshot prices are one, including refinement");
    for(const auto& rule:Prices) {
        const auto& it=f.items[f.ordinal.at(rule.item)];
        auto& price=(rule.tier?it.tierPrices:it.basePrices)[rule.slot];
        require(price.value==1 && price.currency==f.ordinal.at(rule.currency),"authored price and currency");
    }
    unsigned dlc=0,gear=0,weaponRows=0;
    for(unsigned i=0;i<std::size(Offers);++i) {
        std::uint16_t ix{}; f.get(addr(f.desc[i])+0x50,ix);
        unsigned id{}; f.get(f.item(ix),id);
        require(id==Offers[i].item,"native item lookup resolves each actual offer");
        auto tab=alden::category({addr(f.stock[i]),id,Offers[i].saved});
        require(tab!=255,"native row is classifiable");
        if(tab==alden::GearTab) ++gear;
        else if(tab==alden::WeaponTab) ++weaponRows;
        else if(tab==9) ++dlc;
    }
    require(dlc==expansion-weapons && gear==41 && weaponRows==weapons,"separate expansion, weapon and gear tabs");
    if constexpr(weapons!=0) {
        auto& weapon=f.items[f.ordinal.at(1004517)];
        require(weapon.levels.count==11 && weapon.tierPrices[0].value==1,"first refinement tier of expansion gear");
        weapon.levels.count=1;
        require(apply(f,addr(f.merchant),f.registry).error!=nullptr,"reject wrong number of tiers");
        weapon.levels.count=11;
    }
    result=apply(f,addr(f.merchant),f.registry);
    require(!result.error && !result.linked && !result.priced,"reopening is idempotent");
    std::printf("PASS: %zu offers, %u expansion rows, %u gear III, %zu price fields, rollback and repeat opening.\n",std::size(Offers),dlc,gear,std::size(Prices));
}
