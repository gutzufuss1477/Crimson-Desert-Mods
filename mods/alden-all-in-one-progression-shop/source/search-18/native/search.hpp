#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <vector>
#include <stdexcept>
#include "names_generated.hpp"

namespace alden::search {
// The same Unicode mapping is used for typed text and every translated name.
// Decompose before case conversion so even dotted capital I maps consistently.
// Keep Japanese voicing marks and recompose Hangul syllables at the end.
inline std::wstring normalize(std::wstring_view in, NORM_FORM form) {
    if(in.empty()) return {};
    const auto n=static_cast<int>(in.size());
    int size=NormalizeString(form,in.data(),n,nullptr,0);
    if(size<=0) throw std::runtime_error("unicode length");
    std::wstring result(size,L'\0');
    size=NormalizeString(form,in.data(),n,result.data(),size);
    if(size<=0) throw std::runtime_error("unicode normalization");
    result.resize(size);
    return result;
}
inline std::wstring fold(std::wstring_view input) {
    auto text=normalize(input,NormalizationKD);
    if(text.empty()) return {};
    std::wstring lower(text.size()*2,L'\0');
    auto n=LCMapStringEx(LOCALE_NAME_INVARIANT,LCMAP_LOWERCASE,text.data(),static_cast<int>(text.size()),
                         lower.data(),static_cast<int>(lower.size()),nullptr,nullptr,0);
    if(n<=0) throw std::runtime_error("unicode lowercase");
    lower.resize(n);
    std::wstring result;
    for(auto c:lower) {
        if((c>=0x300 && c<=0x36f) || (c>=0x64b && c<=0x65f) || c==0x640 || c==0x670 ||
           (c>=0x200b && c<=0x200f) || (c>=0x202a && c<=0x202e) || c==0x61c) continue;
        if(c>=0x30a1 && c<=0x30f6) c=static_cast<wchar_t>(c-0x60);
        switch(c) {
        case L'ß': result+=L"ss"; break;
        case L'æ': result+=L"ae"; break;
        case L'œ': result+=L"oe"; break;
        case L'ł': result+=L'l'; break;
        case L'ø': result+=L'o'; break;
        case L'ı': result+=L'i'; break;
        case L'ى': result+=L'ي'; break;
        default:
            if(c<=32 || (c<128 && !(c>=L'a' && c<=L'z') && !(c>=L'0' && c<=L'9')) ||
               (c>=0x2010 && c<=0x201f) || c==0x30fb || c==0xb7) {
                if(!result.empty() && result.back()!=L' ') result+=L' ';
            } else result+=c;
        }
    }
    if(!result.empty() && result.back()==L' ') result.pop_back();
    return normalize(result,NormalizationC);
}
inline std::wstring decode(const char* utf8) {
    const auto size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8,-1,nullptr,0);
    if(size<=0) throw std::runtime_error("invalid text");
    std::wstring text(size,L'\0');
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8,-1,text.data(),size))
        throw std::runtime_error("incomplete input");
    text.pop_back();
    return text;
}

inline std::wstring german_alias(std::wstring_view name) {
    std::wstring alias;
    for(auto c:name) {
        switch(c) {
        case L'Ä': case L'ä': alias+=L"ae"; break;
        case L'Ö': case L'ö': alias+=L"oe"; break;
        case L'Ü': case L'ü': alias+=L"ue"; break;
        default: alias+=c;
        }
    }
    return fold(alias);
}
using Names=std::array<std::wstring,LanguageCount+2>;
inline const std::vector<Names>& index() {
    static const auto data=[] {
        std::vector<Names> result;
        result.reserve(std::size(Items));
        for(const auto& row:Items) {
            auto& names=result.emplace_back();
            for(unsigned n=0;n<LanguageCount;++n) names[n]=fold(row.names[n]);
            names[LanguageCount]=german_alias(row.names[German]);
            names.back()=std::to_wstring(row.key);
        }
        return result;
    }();
    return data;
}
inline bool matches(const Names& names,const std::vector<std::wstring_view>& terms) {
    for(const auto& name:names) {
        if(std::all_of(terms.begin(),terms.end(),[&](auto term){return name.find(term)!=std::wstring::npos;}))
            return true;
    }
    return false;
}
struct Filter {
    std::wstring query;
    std::vector<unsigned> results;
    bool active() const { return !query.empty(); }
    bool accepts(unsigned key) const {
        return !active() || std::binary_search(results.begin(),results.end(),key);
    }
    bool update(const char* utf8) {
        auto next=fold(decode(utf8));
        if(next==query) return false;
        std::vector<unsigned> found;
        if(!next.empty()) {
            std::vector<std::wstring_view> terms;
            for(std::size_t pos=0;pos<next.size();) {
                auto end=next.find(L' ',pos);
                terms.push_back(std::wstring_view(next).substr(pos,end-pos));
                if(end==std::wstring::npos) break;
                pos=end+1;
            }
            const auto& aliases=index();
            for(std::size_t i=0;i<aliases.size();++i)
                if(matches(aliases[i],terms)) found.push_back(Items[i].key);
        }
        query=std::move(next);
        results=std::move(found);
        return true;
    }
};
}
