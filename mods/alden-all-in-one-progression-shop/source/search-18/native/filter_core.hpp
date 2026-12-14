#pragma once
#include "catalog_generated.hpp"
#include "search.hpp"

namespace alden {
// Search is a navigation target, never a stock category.
inline constexpr unsigned SearchButton=static_cast<unsigned>(TabCount);
inline constexpr unsigned HeaderCount=SearchButton+1;
inline constexpr unsigned WeaponTab=static_cast<unsigned>(GearTab)+1;
// Keep the existing category IDs, but show the level III button next to Abyss.
inline unsigned tab_from_button(unsigned button) {
    if(button>GearTab) return button;
    return button==2 ? static_cast<unsigned>(GearTab) : button>2 ? button-1 : button;
}
inline unsigned button_from_tab(unsigned tab) {
    if(tab>GearTab) return tab;
    return tab==GearTab ? 2 : tab>=2 ? tab+1 : tab;
}
inline unsigned category(std::uint32_t id) {
    std::size_t lo=0, hi=sizeof(Catalog)/sizeof(Catalog[0]);
    while(lo<hi) {
        const auto mid=lo+(hi-lo)/2;
        if(Catalog[mid].id<id) lo=mid+1; else hi=mid;
    }
    return lo<sizeof(Catalog)/sizeof(Catalog[0]) && Catalog[lo].id==id ? Catalog[lo].tab : 255;
}
struct Row { std::uintptr_t stock; std::uint32_t item; std::uint32_t index; };
inline unsigned category(const Row& row) {
    if(row.index>=OfferCount) return 255;
#ifdef ALDEN_DLC
    if(row.index>=WeaponStart)
        return WeaponItems[row.index-WeaponStart]==row.item ? WeaponTab : 255u;
#endif
    if(row.index>=GearStart)
        return GearItems[row.index-GearStart]==row.item ? static_cast<unsigned>(GearTab) : 255u;
    if(row.index>=ExtraStart) return row.index<OfferCount && ExtraItems[row.index-ExtraStart]==row.item ? 6 : 255;
    if(row.index<ModOfferCount) return category(row.item);
    const auto original=row.index-ModOfferCount;
    if(original<OriginalOfferCount) return OriginalItems[original]==row.item ? 8 : 255;
#ifdef ALDEN_DLC
    const auto& item=DlcItems[row.index-DlcStart];
    return item.id==row.item ? 9 : 255;
#else
    return 255;
#endif
}
// Validate the complete input before writing. Retain the original stock pointers
// and their order, including the original purchase and stock indices they own.
inline bool select_rows(const Row* input,std::size_t count,unsigned tab,
                        std::uintptr_t* output,std::size_t capacity,std::size_t& written,
                        const search::Filter* filter=nullptr) {
    written=0;
    if(tab>=TabCount || count>capacity || (count && (!input || !output))) return false;
    for(std::size_t i=0;i<count;++i)
        if(!input[i].stock || category(input[i])==255) return false;
    for(std::size_t i=0;i<count;++i)
        if((tab==0 || category(input[i])==tab) && (!filter || filter->accepts(input[i].item)))
            output[written++]=input[i].stock;
    return true;
}
}
