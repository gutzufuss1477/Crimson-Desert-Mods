// Included inside namespace alden. The Text controller owns keyboard focus,
// editing, paste and composition. Only read this shop's own compiled input.
bool valid_edit(Ptr edit,Ptr field) {
    Ptr vt{},init{},view{},model{};
    return edit && field && value(edit,vt) && vt && value(vt+8,init) && init==base+profile::TextInit &&
           value(edit+0x68,view) && view==field && value(edit+0x38,model) && model;
}

// The game's character event copies a single byte into a two-byte buffer.
// The text model, however, expects a UTF-8 string and a UTF-16 unit count.
// IME composition, paste and well-formed multibyte input use other paths.
void __fastcall insert_hook(Ptr edit,const char* text,std::size_t units,bool commit) {
    char utf8[3]{};
    if(ready.load() && text && units==1 && commit) {
        std::unique_lock<std::recursive_mutex> lock(stateMutex,std::try_to_lock);
        if(lock.owns_lock()) for(const auto& s:states) {
            if(!s.active || s.edit!=edit || s.busy || s.fault || !on_ui_thread(s)) continue;
            unsigned char pair[2]{};
            if(!valid_edit(edit,s.field) || !read(reinterpret_cast<Ptr>(text),pair,2) ||
               pair[1]!=0 || !is_alden(s.stock)) break;
            switch(pair[0]) {
            case 0xc4: case 0xd6: case 0xdc: case 0xdf: // Ä Ö Ü ß
            case 0xe4: case 0xf6: case 0xfc:           // ä ö ü
                utf8[0]=static_cast<char>(0xc0u|(pair[0]>>6));
                utf8[1]=static_cast<char>(0x80u|(pair[0]&0x3fu));
                text=utf8;
                break;
            }
            break;
        }
    }
    originalInsert(edit,text,units,commit);
}

struct Selection { unsigned anchor,caret; };
bool at_start(Ptr edit) {
    Selection selection{};
    return value(edit+0xd8,selection) && !selection.anchor && !selection.caret;
}

bool bind_search(State& s) {
    Ptr rootElement{};
    if(!value(s.root+8,rootElement) || !rootElement) return false;
    const auto find=function<FindClassFn>(profile::FindClass);
    const Ptr field=find(rootElement,"alden-search-edit");
    if(!field) return false;
    // Follow the same built-in child chain used by the game's text modal.
    Ptr node=field,edit{};
    for(int depth=0;depth<5;++depth) {
        Ptr data{};
        if(!value(node+0xa0,data) || !data || !value(data+0x70,node) || !node ||
           !value(node+0xe0,edit)) return false;
        if(edit) break;
    }
    if(!valid_edit(edit,field)) return false;
    s.field=field;
    s.edit=edit;
    function<SetEditFn>(profile::SetEdit)(edit,"",false);
    log("SEARCH: native Alden text input bound");
    return true;
}

void __fastcall tick_hook(Ptr root,float delta) {
    originalTick(root,delta);
    if(!ready.load()) return;
    const std::lock_guard<std::recursive_mutex> lock(stateMutex);
    State* s=by_root(root);
    if(!s || !s->active || !on_ui_thread(*s) || s->busy || s->fault) return;
    Ptr stock{};
    if(!value(root+0x1f8,stock) || stock!=s->stock) return;
    // Some UI children are initialized only when the parent first becomes visible.
    if(!s->edit && s->bindRetries && is_alden(stock)) {
        --s->bindRetries;
        if(!bind_search(*s) && !s->bindRetries)
            log("SEARCH: native input unavailable, category tabs retained");
    }
    if(!valid_edit(s->edit,s->field)) return;
    // A 96-character field fits even with four-byte UTF-8 and IME composition.
    char text[2049]{};
    std::uint8_t placeholder{};
    if(!value(s->edit+0xf9,placeholder)) return;
    if(!placeholder) function<ReadTextFn>(profile::ReadText)(s->field,text,sizeof(text)-1);
    if(s->nav.focus_requested() && is_alden(stock)) {
        s->busy=true;
        function<FillFn>(profile::FocusEdit)(s->edit);
        if(s->root!=root || s->stock!=stock) return;
        s->busy=false;
        log("SEARCH: keyboard focus requested");
    }
    bool appended=false;
    if(s->lastText!=text) {
        if(!is_alden(stock)) return;
        bool changed=false;
        try {
            const std::string_view current(text);
            appended=current.size()>s->lastText.size() && current.starts_with(s->lastText);
            changed=s->filter.update(text);
            s->lastText=text;
        } catch(const std::exception&) {
            // Incomplete Unicode during composition: keep the last good filter.
            return;
        }
        if(changed) {
            s->busy=true;
            // Fill also selects the first grid item and moves menu focus.
            // Reuse only its stock rebuild/count and redraw steps while typing.
            function<FillFn>(profile::BuildStock)(stock);
            if(s->root!=root || s->stock!=stock) return;
            function<FillFn>(profile::RedrawStock)(stock);
            if(s->root!=root || s->stock!=stock) return;
            s->busy=false;
        }
    }
    // Correct a collapsed caret only on the frame of an append. A user moving
    // Home, selecting text or editing the middle must retain their selection.
    if(appended && !s->fault && valid_edit(s->edit,s->field) && at_start(s->edit)) {
        function<SetEditFn>(profile::SetEdit)(s->edit,text,false);
    }
}
