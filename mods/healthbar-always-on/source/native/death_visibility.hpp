// The subtitle HUD and AICondition_CheckDead resolve the same actor handle.
// Run only on the HUD update thread. All actor references are frame-local.
struct ActorReference {
    uintptr_t type, actor;
    uint8_t valid, auxiliary;
    uint8_t padding[6];
    uintptr_t owner;
};
static_assert(sizeof(ActorReference)==32 && offsetof(ActorReference,valid)==16);
using LookupActor=ActorReference* (__fastcall*)(uintptr_t,ActorReference*,uint32_t);
using ReleaseActor=void (__fastcall*)(ActorReference*);
using DeadPredicate=bool (__fastcall*)(uintptr_t);
using HideGauge=void (__fastcall*)(uintptr_t);
struct DeathBindings {
    LookupActor lookup{};
    ReleaseActor release{};
    HideGauge hide{};
    uintptr_t headType{}, gaugeType{};
    bool (*validPredicate)(uintptr_t){};
    bool (*registryReady)(){};
};
DeathBindings death;

bool is_defeated(uintptr_t root,uint32_t actorId) {
    ActorReference ref{};
    death.lookup(root,&ref,actorId);
    bool hide=!ref.valid;
    uintptr_t components{},state{},type{},check{},category{};
    uint8_t deadFlag{},kind{};
    if(ref.valid && ref.actor && value(ref.actor+0x88,category) && category &&
       value(category+1,kind) && (kind==1 || (kind>=3 && kind<=9 && kind!=7)) &&
       value(ref.actor+0x68,components) && components &&
       value(components+0x20,state) && state && value(state+0x293,deadFlag)) {
        if(deadFlag) hide=true;
        else if(value(state,type) && type && value(type+0x268,check) && death.validPredicate(check))
            hide=reinterpret_cast<DeadPredicate>(check)(state);
    }
    death.release(&ref);
    return hide;
}

unsigned hide_defeated_bars(uintptr_t root) {
    uint32_t count{},generation{};
    uintptr_t entries{};
    if(!value(root+0x174,count) || !count || count>4096 ||
       !value(root+0x17c,generation) || !value(root+0x188,entries) || !entries || !death.registryReady()) return 0;
    unsigned hidden=0;
    for(uint32_t i=0;i<count;++i) {
        uint32_t currentGeneration{},id{};
        uintptr_t entry{},head{},type{},gauge{};
        uint8_t showing{},hiding{};
        if(!value(root+0x17c,currentGeneration) || currentGeneration!=generation) break;
        if(!value(entries+i*sizeof(uintptr_t),entry) || !entry || !value(entry+4,id) || !id ||
           !value(entry+8,head) || !head || !value(head,type) || type!=death.headType ||
           !value(head+0xe0,gauge) || !gauge || !value(gauge,type) || type!=death.gaugeType ||
           !value(gauge+0xbd,showing) || !value(gauge+0xbe,hiding) || !showing || hiding) continue;
        if(!is_defeated(root,id)) continue;
        // Dropping the actor reference can run game callbacks. Revalidate the entry.
        uintptr_t stillEntry{},stillHead{},stillGauge{};
        uint32_t stillId{};
        if(!value(root+0x17c,currentGeneration) || currentGeneration!=generation) break;
        if(!value(entries+i*sizeof(uintptr_t),stillEntry) || stillEntry!=entry ||
           !value(entry+4,stillId) || stillId!=id || !value(entry+8,stillHead) || stillHead!=head ||
           !value(head+0xe0,stillGauge) || stillGauge!=gauge || !value(gauge,type) || type!=death.gaugeType) continue;
        death.hide(gauge);
        ++hidden;
    }
    return hidden;
}
