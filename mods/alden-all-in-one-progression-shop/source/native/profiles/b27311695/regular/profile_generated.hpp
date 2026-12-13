#pragma once
#include "alden_27311695.hpp"
namespace alden::profile {
namespace sites = cd::alden_sites;
inline constexpr char HtmlHash[]="83007609be36014f5389a1cd54aba8809b1be6eba189176adbf274889bcf22fb";
inline constexpr char CssHash[]="3c821c0cb91e31448a73b0bf889e06b7a486effab7d4d4fd6ea256460ffc6441";
inline constexpr char BinaryUiHash[]="6632acca3e3253b8bc61158abeff1ac6701589d668857b3d60144d05d5f64590";
#ifdef ALDEN_TAB_TESTING
// The fixture harness needs distinct tokens before it binds any real functions.
inline uintptr_t RootVtable = 0x5c412d8;
inline uintptr_t StockVtable = 0x5c9e950;
inline uintptr_t TabVtable = 0x5c7db58;
inline uintptr_t Init = 0xf455c0;
inline uintptr_t Destroy = 0xf45470;
inline uintptr_t Fill = 0xf45dd0;
inline uintptr_t TabChanged = 0xf48870;
inline uintptr_t SetCount = 0xea9aa0;
inline uintptr_t BindTab = 0xf4fb90;
inline uintptr_t StoreInfo = 0x7c1860;
inline uintptr_t ItemInfo = 0x3f0f50;
inline uintptr_t SelectTab = 0x10c8130;
inline uintptr_t Show = 0xea3860;
inline uintptr_t Hide = 0xea39d0;
inline uintptr_t TabSelectorKey = 0x70084f0;
inline uintptr_t Attribute = 0x4409850;
inline uintptr_t StoreRegistry = 0x70afd80;
inline uintptr_t ItemRegistry = 0x70a70b0;
inline uintptr_t MemoryReaderVtable = 0x5d12418;
inline uintptr_t MemoryRead = 0x16f9960;
inline uintptr_t Deserialize = 0x4418a20;
#else
inline uintptr_t RootVtable{};
inline uintptr_t StockVtable{};
inline uintptr_t TabVtable{};
inline uintptr_t Init{};
inline uintptr_t Destroy{};
inline uintptr_t Fill{};
inline uintptr_t TabChanged{};
inline uintptr_t SetCount{};
inline uintptr_t BindTab{};
inline uintptr_t StoreInfo{};
inline uintptr_t ItemInfo{};
inline uintptr_t SelectTab{};
inline uintptr_t Show{};
inline uintptr_t Hide{};
inline uintptr_t TabSelectorKey{};
inline uintptr_t Attribute{};
inline uintptr_t StoreRegistry{};
inline uintptr_t ItemRegistry{};
inline uintptr_t MemoryReaderVtable{};
inline uintptr_t MemoryRead{};
inline uintptr_t Deserialize{};
#endif

inline void bind(const cd::Addresses& addresses) {
    RootVtable=addresses.rva(sites::RootVtable);
    StockVtable=addresses.rva(sites::StockVtable);
    TabVtable=addresses.rva(sites::TabVtable);
    Init=addresses.rva(sites::Init);
    Destroy=addresses.rva(sites::Destroy);
    Fill=addresses.rva(sites::Fill);
    TabChanged=addresses.rva(sites::TabChanged);
    SetCount=addresses.rva(sites::SetCount);
    BindTab=addresses.rva(sites::BindTab);
    StoreInfo=addresses.rva(sites::StoreInfo);
    ItemInfo=addresses.rva(sites::ItemInfo);
    SelectTab=addresses.rva(sites::SelectTab);
    Show=addresses.rva(sites::Show);
    Hide=addresses.rva(sites::Hide);
    TabSelectorKey=addresses.rva(sites::TabSelectorKey);
    Attribute=addresses.rva(sites::Attribute);
    StoreRegistry=addresses.rva(sites::StoreRegistry);
    ItemRegistry=addresses.rva(sites::ItemRegistry);
    MemoryReaderVtable=addresses.rva(sites::MemoryReaderVtable);
    MemoryRead=addresses.rva(sites::MemoryRead);
    Deserialize=addresses.rva(sites::Deserialize);
}
}
