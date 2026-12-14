static void typing_tests() {
    using namespace alden;
    fixture::setup();
    fill_hook(fixture::r());
    const auto edit=fixture::address(fixture::controller);
    const auto initialFills=fixture::fillCalls;
    auto type=[&](const char* bytes) {
        insert_hook(edit,bytes,1,true);
        tick_hook(fixture::r(),0.016f);
    };
    auto checkEnd=[&]() {
        const auto sel=get<Selection>(edit+0xd8);
        check(sel.anchor==sel.caret && sel.caret==search::decode(fixture::query.c_str()).size(),
              "caret follows each typed character");
    };
    for(auto key:{"Z","e","r","s","t","\xf6","r","u","n","g"," ","I","I","I"}) {
        type(key);
        checkEnd();
    }
    check(fixture::query=="Zerstörung III" && states[0].filter.accepts(1002787),"sequential typed umlaut and lookup");
    check(fixture::fillCalls==initialFills && fixture::redraws>0 && fixture::editWrites==1,
          "no menu refill or forced caret when the controller keeps its place");
    const auto redraws=fixture::redraws;
    put(edit+0xd8,Selection{});
    tick_hook(fixture::r(),0.016f);
    check(at_start(edit) && fixture::redraws==redraws,"Home on an idle frame stays put");
    put(edit+0xd8,Selection{2,3});
    type("x");
    check(fixture::query=="Zexstörung III" && get<Selection>(edit+0xd8).caret==3,"editing in the middle keeps caret");
    fill_hook(fixture::r());
    fixture::resetOnRedraw=true;
    for(auto key:{"a","b","c","\xe4","\xf6","\xfc","\xc4","\xd6","\xdc","\xdf","ö","z"}) {
        type(key);
        checkEnd();
    }
    check(fixture::query=="abcäöüÄÖÜßöz","single bytes converted once and valid UTF-8 passes unchanged");
    check(fixture::fillCalls==initialFills+1,"typing does not reset menu even if redraw drops selection");
    fixture::resetOnRedraw=false;
    insert_hook(edit,"\xe4",1,false);
    check(fixture::delivered=="\xe4","composition is untouched");
    insert_hook(fixture::b(),"\xfc",1,true);
    check(fixture::delivered=="\xfc","other text fields are untouched");
    search::Filter f;
    f.update("zerstoerung iii");
    check(f.accepts(1002787),"oe spelling resolves German title");
    check(search::german_alias(L"Ää Öö Üü ß")==L"aeae oeoe ueue ss","German alternative spellings");
    std::puts("PASS: incremental typing, redraw, caret recovery, selection, German input, IME and field isolation.");
}
static void navigation_tests() {
    using namespace alden;
    auto change=[](unsigned from,unsigned to) { tab_hook(fixture::r(),fixture::b(),false,from,to,0); };
    auto tick=[]() { tick_hook(fixture::r(),0.016f); };
    fixture::setup();
    fill_hook(fixture::r());
    testInput.navigationHeld=true;
    tab_hook(fixture::r(),fixture::b(),true,0,SearchButton,0);
    tick();
    check(!states[0].nav.selected && !fixture::focusCalls,"preview cannot focus the field");
    change(0,SearchButton); tick();
    check(states[0].nav.selected && !fixture::focusCalls,"wait for shortcut release");
    testInput.navigationHeld=false;
    tick();tick();
    check(fixture::focusCalls==1 && fixture::query.empty(),"focus once, do not type navigation key");
    for(const char* key:{"Z","c","\xfc"}) {
        insert_hook(fixture::address(fixture::controller),key,1,true);tick();
    }
    check(fixture::query=="Zcü" && states[0].nav.selected,"typing into selected field");
    change(SearchButton,0);
    check(!states[0].nav.selected && states[0].filter.active(),"return to All retains query");
    fill_hook(fixture::r());
    change(0,SearchButton-1);
    check(states[0].visible==(GearTab==10?25u:40u),"last category before Search");
    change(SearchButton-1,SearchButton);
    tick();
    check(states[0].visible==OfferCount && fixture::focusCalls==2,"forward navigation searches all categories");
    fixture::setup();fill_hook(fixture::r());
    testInput.foreground=false;
    change(0,SearchButton);tick();
    check(!fixture::focusCalls,"no focus while game is in background");
    change(SearchButton,0);
    testInput.foreground=true;tick();
    check(!fixture::focusCalls,"tab switch cancels pending focus");
    change(0,SearchButton);tick();
    testInput.focusKey=true;tick();tick();
    check(fixture::focusCalls==2,"F3 refocuses once on press");
    testInput.focusKey=false;tick();
    fill_hook(fixture::r());
    check(!states[0].nav.selected && fixture::query.empty(),"reopen resets navigation");
#ifdef ALDEN_DLC
    change(0,WeaponTab);
    fixture::query="Lumen-Schwert";tick();
    check(states[0].visible==2 && fixture::pointers[0]==fixture::allPointers[WeaponStart] &&
          fixture::pointers[1]==fixture::allPointers[WeaponStart+11],"both Lumen sword variants match the two terms");
    fixture::query="1004316";tick();
    check(states[0].visible==1 && fixture::pointers[0]==fixture::allPointers[WeaponStart],"DLC weapon lookup");
    change(WeaponTab,button_from_tab(9));
    check(!states[0].visible,"DLC progression tab excludes weapons");
#endif
    std::puts("PASS: keyboard focus, Z/C, both navigation directions, F3, cancellation and exit.");
}
static void search_tests() {
    using namespace alden;
    typing_tests();
    navigation_tests();
    static_assert(search::LanguageCount==15);
    check(search::fold(L"  ĄŚŁİß-ÇÉ  ")==L"asliss ce","unicode lowercase and accents");
    check(search::fold(L"破壊Ⅲ")==search::fold(L"破壊III"),"compatibility numerals");
    check(search::fold(L"ギア")==search::fold(L"ぎあ"),"kana");
    check(search::fold(L"الدَّمَار")==search::fold(L"الدمار"),"arabic marks");
    const auto& aliases=search::index();
    unsigned previous=0;
    for(std::size_t i=0;i<std::size(search::Items);++i) {
        const auto& row=search::Items[i];
        check(row.key>previous,"unique sorted IDs"); previous=row.key;
        for(auto name:row.names) {
            auto term=search::fold(name);
            check(!term.empty() && search::matches(aliases[i],{term}),"every translated name resolves");
        }
    }
    for(unsigned i=0;i<TabCount;++i)
        check(tab_from_button(button_from_tab(i))==i,"logical tabs and displayed buttons agree");
    check(tab_from_button(2)==GearTab,"level III next to Abyss");
    fixture::setup();
    fill_hook(fixture::r());
    auto update=[](const char* text) {
        fixture::query=text;
        tick_hook(fixture::r(),0.016f);
        const auto visible=get<unsigned>(fixture::s()+0x188);
        return visible;
    };
    check(update("")==OfferCount,"blank field");
    unsigned target=GearStart;
    while(target<WeaponStart && GearItems[target-GearStart]!=1002787) ++target;
    check(target<WeaponStart,"reference level III offer");
    for(auto text:{"zerstorung iii","III ZERSTÖR","Destruction III","파괴 III","破壊III","破壞III","破坏III","Разрушение III","YIKIM III","Destrucción III","Distruzione III","Zniszczenie III","Destruição III","الدمار III","1002787"}) {
        check(update(text)>=1,"translated query");
        check(std::find(fixture::pointers.begin(),fixture::pointers.begin()+states[0].visible,
                        fixture::allPointers[target])!=fixture::pointers.begin()+states[0].visible,"correct native row");
    }
    check(update("1002787")==1,"ID selection");
    const auto calls=fixture::fillCalls;
    update("1002787");
    check(fixture::fillCalls==calls,"idle ticks do not rebuild the grid");
    tab_hook(fixture::r(),fixture::b(),false,0,1,0);
    check(update("1002787")==0,"category intersects search");
    tab_hook(fixture::r(),fixture::b(),false,1,2,0);
    check(update("1002787")==1 && fixture::pointers[0]==fixture::allPointers[target],"gear and query");
    fixture::fill(fixture::r());
    check(fixture::pointers[0]==fixture::allPointers[target],"restock retains filter");
    check(update("xyz-no-such-item-4099")==0,"no hits");
    check(update("")==41,"empty query restores active category");
    tab_hook(fixture::r(),fixture::b(),false,2,0,0);
    check(update("")==OfferCount,"all after clearing");
    update("1002787");
    fill_hook(fixture::r());
    check(fixture::query.empty() && update("")==OfferCount,"reopen clears native field and filter");
    fixture::setup();fixture::validWidget=false;
    fill_hook(fixture::r());tick_hook(fixture::r(),0.01f);
    check(!fixture::reads && fixture::shown,"missing edit keeps category tabs");
    fixture::validWidget=true;
    tick_hook(fixture::r(),0.01f);
    check(update("1002787")==1,"delayed child binding after first layout");
    fixture::query="\xf0\x9f";
    tick_hook(fixture::r(),0.01f);
    check(states[0].visible==1,"incomplete UTF-8 preserves previous results");
    check(update("")==OfferCount,"clear after incomplete input");
    for(auto id:OriginalItems) {
        if(category(id)==255) continue;
        check(update(std::to_string(id).c_str())==2,"overlapping item has both stock rows");
        check(fixture::pointers[0]!=fixture::pointers[1] &&
              get<unsigned>(fixture::pointers[0]+0x28)<ModOfferCount &&
              get<unsigned>(fixture::pointers[1]+0x28)>=ModOfferCount,"overlap preserves purchase indices");
    }
    fixture::setup();put(reinterpret_cast<Ptr>(fixture::storeInfo.data()),std::uint16_t{90});
    fill_hook(fixture::r());tick_hook(fixture::r(),0.01f);
    check(fixture::ticks==1 && !fixture::reads && !fixture::shown,"other merchant is untouched");
    fixture::setup();fill_hook(fixture::r());
    std::thread worker([] {tick_hook(fixture::r(),0.01f);});
    worker.join();
    check(!fixture::reads,"foreign thread does not poll input");
    put(fixture::address(fixture::textTable)+8,Ptr{0});
    tick_hook(fixture::r(),0.01f);
    check(!fixture::reads,"mismatched controller ignored");
    std::printf("PASS: native field fixture, all %zu localized names, Unicode, purchase IDs, category, empty, clear, reopen and thread ownership.\n",
                std::size(search::Items)*search::LanguageCount);
}
