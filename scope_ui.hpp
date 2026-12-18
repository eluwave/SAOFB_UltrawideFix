#pragma once
#include "hud_layout.hpp"
#include <Unreal/UObjectArray.hpp>
#include <atomic>
#include <UE4SSRuntime.hpp>
#include <Unreal/Hooks/Hooks.hpp>
#include <Unreal/UObjectGlobals.hpp>
#include <Unreal/UObject.hpp>
#include <Unreal/CoreUObject/UObject/Class.hpp>
#include <Unreal/UEngine.hpp>
#include <Unreal/Core/Containers/Array.hpp>

namespace scope {
using namespace RC;
using namespace RC::Unreal;

inline UObject* child(UObject* parent, const wchar_t* name) {
    if (!parent) return nullptr;
    auto ptr = parent->GetValuePtrByPropertyNameInChain<UObject*>(name);
    return ptr ? *ptr : nullptr;
}

struct Viewport { float width, height, dpi; };
inline Viewport viewport(UObject* widget, UObject* lib) {
    auto size = lib->GetFunctionByNameInChain(STR("GetViewportSize"));
    auto scale = lib->GetFunctionByNameInChain(STR("GetViewportScale"));
    if (!size || !scale) return {};
    struct { UObject* context; float x,y; } pixels{widget};
    struct { UObject* context; float value; } dpi{widget};
    lib->ProcessEvent(size,&pixels);
    lib->ProcessEvent(scale,&dpi);
    return {pixels.x,pixels.y,dpi.value};
}

inline bool resize(UObject* widget, UObject* lib) {
    constexpr const wchar_t* names[]{L"L_top",L"R_top",L"L_bottom",L"R_bottom"};
    UObject* slots[4]{};
    UFunction* setters[4]{};
    Rect current[4]{};
    // Validate the entire stock arrangement before changing any quadrant.
    for (unsigned i=0; i<4; ++i) {
        auto slot = child(child(widget,names[i]),L"Slot");
        if (!slot || slot->GetClassPrivate()->GetName() != L"CanvasPanelSlot") return false;
        auto get = slot->GetFunctionByNameInChain(STR("GetOffsets"));
        setters[i] = slot->GetFunctionByNameInChain(STR("SetOffsets"));
        if (!get || !setters[i]) return false;
        slot->ProcessEvent(get,&current[i]);
        if (!compatible(current[i],i)) return false;
        slots[i] = slot;
    }
    const auto v = viewport(widget,lib);
    const auto size = extent(v.width,v.height,v.dpi);
    if (!size.w) return false;
    bool changed = false;
    for (unsigned i=0; i<4; ++i) {
        auto rect = quadrant(size,i);
        if (rect == current[i]) continue;
        slots[i]->ProcessEvent(setters[i],&rect);
        changed = true;
    }
    if (changed)
        Output::send<LogLevel::Normal>(STR("[UltrawideFix] Scope mask resized to {} x {} UI units.\n"),size.w*2,size.h*2);
    return true;
}

struct Canvas {
    UObject* slot{};
    UFunction* set{};
    hud::Layout current{};
    explicit Canvas(UObject* widget) {
        slot = child(widget,L"Slot");
        if (!slot || slot->GetClassPrivate()->GetName()!=L"CanvasPanelSlot") return;
        auto get = slot->GetFunctionByNameInChain(STR("GetLayout"));
        if (!get) return;
        slot->ProcessEvent(get,&current);
        set = slot->GetFunctionByNameInChain(STR("SetLayout"));
    }
    bool apply(hud::Layout next) const {
        if (!set || current==next) return false;
        slot->ProcessEvent(set,&next);
        return true;
    }
};

inline UObject* panelGroup(UObject* leaf) {
    // Named child -> inner canvas -> outer group on the Status root.
    auto inner=child(child(leaf,L"Slot"),L"Parent");
    return child(child(inner,L"Slot"),L"Parent");
}

inline void alignStatus(UObject* status) {
    if (!status || status->GetClassPrivate()->GetName()!=L"WBP_StatusWidget_C") return;
    Canvas model(panelGroup(child(status,L"ModelPreview")));
    Canvas left(panelGroup(child(status,L"ParamWindow")));
    Canvas right(panelGroup(child(status,L"WBP_PlayerCard_Window")));
    Canvas money(child(status,L"money"));
    bool changed=false;
    if (model.current==hud::Layout{{440,1080,1080,1080},0,0,0,0,0,1})
        changed |= model.apply(hud::preview);
    const auto size=left.current.offsets;
    if (left.current==hud::Layout{{76,200,size.w,size.h}})
        changed |= left.apply(hud::stats(left.current));
    if (right.current==hud::Layout{{-64,192,630,708},1,0,1,0,1,0})
        changed |= right.apply(hud::equipment);
    if (money.current==hud::Layout{{0,124,640,56},1,0,1,0,1,0})
        changed |= money.apply(hud::credits);
    if (changed)
        Output::send<LogLevel::Normal>(STR("[UltrawideFix] Status layout adjusted.\n"));
}

inline void alignPrompt(UObject* client) {
    auto prompt = child(client,L"m_game_event_prompt_widget");
    if (!prompt || prompt->GetClassPrivate()->GetName()!=L"WBP_EventPromptWidget_C") return;
    Canvas base(child(prompt,L"base"));
    // Leave auto-size, localized text, key icon and opacity bindings intact.
    if (base.current==hud::stockPrompt && base.apply(hud::centeredPrompt))
        Output::send<LogLevel::Normal>(STR("[UltrawideFix] Interaction prompt anchored.\n"));
}

// Both widgets use a full-stretch canvas slot for their 16:9 background.
// Only adjust that image. The logo, tips and menu are separate siblings.
inline bool fitArtwork(UObject* owner, UObject* client, UObject* lib) {
    Canvas bg(child(owner,L"bg"));
    if (!bg.set || bg.current.minX!=0 || bg.current.minY!=0 ||
        bg.current.maxX!=1 || bg.current.maxY!=1) return false;
    const auto v=viewport(client,lib);
    return v.width>1 && v.height>1 && v.dpi>0 &&
           bg.apply(hud::artwork(v.width,v.height,v.dpi));
}

inline void alignTitle(UObject* client, UObject* lib) {
    auto mode=child(child(client,L"World"),L"AuthorityGameMode");
    auto state=child(mode,L"m_state_actor");
    auto title=child(state,L"m_title_widget");
    if (!title || title->GetClassPrivate()->GetName()!=L"WBP_TitleWidget_C") return;
    if (fitArtwork(title,client,lib))
        Output::send<LogLevel::Normal>(STR("[UltrawideFix] Title background fitted.\n"));
}

inline void alignLoading(UObject* client, UObject* lib) {
    auto supervisor=child(client,L"m_screen_effect_supervisor");
    auto fade=child(supervisor,L"m_screen_fade_widget");
    auto tips=child(fade,L"m_loading_widget");
    if (!tips) tips=child(fade,L"WBP_Loading_Tips");
    if (!tips || tips->GetClassPrivate()->GetName()!=L"WBP_Loading_Tips_C") return;
    Canvas panel(child(tips,L"Border_0"));
    if (!panel.set || (panel.current!=hud::stockPanel && panel.current!=hud::fill)) return;
    if (panel.apply(hud::fill))
        Output::send<LogLevel::Normal>(STR("[UltrawideFix] Loading tips anchored.\n"));
    fitArtwork(tips,client,lib);
}

inline void alignDamage(UObject* battle) {
    auto damage=child(battle,L"m_HudDamage");
    if (!damage) damage=child(battle,L"Damage");
    if (!damage || damage->GetClassPrivate()->GetName()!=L"WBP_HudDamage_C") return;
    Canvas panel(damage);
    if (!panel.set || (panel.current!=hud::stockPanel && panel.current!=hud::fill)) return;
    // All three colors share this parent. The other three groups already
    // use their respective corners and need no changes.
    auto wireSlot=child(child(damage,L"dmg_wire_LT"),L"Slot");
    Canvas corner(child(wireSlot,L"Parent"));
    if (!corner.set || (!hud::stockCorner(corner.current) && corner.current!=hud::upperLeft)) return;
    const bool moved=corner.apply(hud::upperLeft);
    if (panel.apply(hud::fill) || moved)
        Output::send<LogLevel::Normal>(STR("[UltrawideFix] Damage corners anchored.\n"));
}


inline void alignOrders(UObject* commands) {
    if (!commands || commands->GetClassPrivate()->GetName()!=L"WBP_AICommand_C") return;
    auto list=child(commands,L"AICommandList");
    if (!list) list=child(commands,L"m_gv_param_list");
    Canvas panel(child(child(list,L"Slot"),L"Parent"));
    auto r=panel.current;
    if (r.minX==.5f && r.maxX==.5f && r.minY==0 && r.maxY==0 &&
        r.offsets.y==770 && panel.apply(hud::partyOrders(r)))
        Output::send<LogLevel::Normal>(STR("[UltrawideFix] Party orders anchored.\n"));
}

inline bool alignOptionsList(UObject* list) {
    if (!list || list->GetClassPrivate()->GetName()!=L"WBP_OptionTabList_C") return false;
    Canvas panel(list);
    auto r=panel.current;
    // The title screen can initialize the position after construction.
    // Preserve its live horizontal inset, size and auto-size flag.
    if (!panel.set || r.minY!=r.maxY || r.alignY!=0 || r.minX!=0 || r.maxX!=0) return false;
    return panel.apply(hud::optionList(r));
}

inline void alignMenu(UObject* widget, UObject* lib) {
    const auto type=widget->GetClassPrivate()->GetName();
    if (type==L"WBP_StatusWidget_C") return alignStatus(widget);
    auto field=[&](const wchar_t* name){ return child(widget,name); };
    auto parent=[&](const wchar_t* name){ return child(child(field(name),L"Slot"),L"Parent"); };
    bool changed=false;
    // Match the cooked root slots only. Keep auto-size and animation transforms.
    auto move=[&](UObject* node,float x,float y,float nextY) {
        Canvas slot(node);
        auto r=slot.current;
        if (r.minY==0 && r.maxY==0 && r.offsets.x==x && r.offsets.y==y)
            changed |= slot.apply(hud::middle(r,nextY));
    };
    auto center=[&](UObject* node,float stockX,float stockY,float clearance) {
        Canvas slot(node);
        auto r=slot.current;
        if (!slot.set || r.alignX!=.5f ||
            !((r.minX==0 && r.offsets.x==stockX && r.offsets.y==stockY) ||
              (r.minX==.5f && r.minY==.5f && r.offsets.y==-492))) return;
        auto v=viewport(widget,lib);
        if (!(v.width>1 && v.dpi>0)) return;
        r.minX=r.maxX=.5f;
        r.offsets.x=hud::modelOffset(v.width/v.dpi,clearance);
        changed |= slot.apply(hud::middle(r,-492));
    };
    if (type==L"WBP_MemoryChipChangeCharacterList_C" ||
        type==L"WBP_HeroImpersonatorWidget_C" || type==L"WBP_Chara_VoicePlayer_C") {
        move(field(L"tab_window"),98,150,-402);
        move(field(L"tab_list"),125,140,-412);
        center(field(L"model_preview"),1440,type==L"WBP_HeroImpersonatorWidget_C"?40:104,1110);
    } else if (type==L"WBP_Chara_EventPlayer_C") {
        move(field(L"tab_window"),98,170,-402);
        for (auto name:{L"Character_List",L"SubEvent_List"}) move(field(name),125,160,-412);
        center(field(L"model_preview"),1440,104,1110);
    } else if (type==L"WBP_SoundPlayer_C") {
        move(field(L"tab_window"),98,150,-410);
        move(field(L"tab_list"),125,180,-380);
    } else if (type==L"WBP_DataBaseWidget_C") {
        move(field(L"tab_window"),98,170,-402);
        move(field(L"tab_list"),125,189,-383);
    } else if (type==L"WBP_CoordinateWidget_C") {
        // Costume colors and the page tabs share this group.
        move(field(L"coord_list"),92,92,-480);
    } else if (type==L"WBP_SaveData_C") {
        auto image=field(L"subscene");
        move(panelGroup(field(L"TabList")),100,104,-395);
        // Translation keeps the capture from resizing the auto-sized list.
        Canvas capture(image);
        if (capture.current==hud::Layout{{1320,-30,1000,1000},0,0,0,0,.5f,0}) {
            auto v=viewport(widget,lib);
            auto set=image->GetFunctionByNameInChain(STR("SetRenderTranslation"));
            auto current=image->GetValuePtrByPropertyNameInChain<hud::Translation>(L"RenderTransform");
            if (set && current && v.width>1 && v.dpi>0) {
                auto delta=hud::savePreview(v.width/v.dpi);
                if (current->x!=delta.x || current->y!=delta.y) image->ProcessEvent(set,&delta);
            }
        }
    } else if (type==L"WBP_OptionWidget_C" || type==L"WBP_PlatformOptionWidget_C") {
        changed |= alignOptionsList(field(L"TabList"));
        changed |= alignOptionsList(field(L"m_option_list"));
        move(field(L"SubMenu"),1326,381,-147);
        move(field(L"KeyCustomize"),146,870,342);
        move(field(L"KeyCustomize"),146,849,321);
    } else if (type==L"WBP_OptionTabList_C") {
        changed |= alignOptionsList(widget);
    } else if (type==L"WBP_AICommand_C") {
        alignOrders(widget);
    } else if (type==L"WBP_Accc_Evolution_C" || type==L"WBP_Accc_Rebuilding_C") {
        // The frame surrounds both columns. Stretch just the frame horizontally.
        Canvas frame(field(L"WBP_WCWindow"));
        if (frame.current==hud::Layout{{75,164,1770,800}})
            changed |= frame.apply(hud::craftFrame);
        move(field(L"WBP_Accc_List"),100,144,-404);
        move(field(L"goods_info"),-100,190,-358);
        if (type==L"WBP_Accc_Evolution_C") {
            move(field(L"WBP_Accc_recipeinfo"),-100,190,-358);
            move(field(L"result_info"),0,152,-396);
        } else {
            move(field(L"result_info1"),-440,152,-396);
            move(field(L"result_info2"),440,152,-396);
            move(field(L"WBP_Accc_com_window"),0,165,-383);
        }
    } else if (type==L"WBP_ShopWidget_C" || type==L"WBP_ItemBoxWidget_C") {
        move(field(L"shop_list"),94,154,-384);
        move(field(L"Total"),494,856,318);
        move(panelGroup(field(L"stock")),-92,161,-377);
        if (type==L"WBP_ShopWidget_C") {
            move(parent(L"goods_info"),-92,202,-336);
            move(parent(L"skill_info"),-92,202,-336);
        } else move(field(L"goods_info"),-92,202,-336);
    } else if (type==L"WBP_CustomDataWidget_C") {
        move(field(L"Window"),94,200,-325);
        move(field(L"CustomData_List"),94,200,-325);
        move(field(L"CustomData_Status"),-124,111,-404);
        Canvas bar(field(L"NavigationBar"));
        if (bar.current==hud::stockPanel) changed |= bar.apply(hud::fill);
    } else if (type==L"WBP_CustomizeWidget_C") {
        move(panelGroup(field(L"Switcher")),100,140,-400);
        move(field(L"PageHeader"),500,80,-460);
        move(field(L"Height"),-106,88,-452);
    } else if (type==L"WBP_EquipWidget_C") {
        Canvas list(field(L"EquipList")), stats(field(L"EquipInfo")), model(field(L"ModelPreview"));
        if (list.current==hud::Layout{{0,208,1032,96},0,0,1,1})
            changed |= list.apply(hud::gearList);
        if (stats.current.offsets.x==-100 && stats.current.offsets.y==-162 && stats.current.minY==1)
            changed |= stats.apply(hud::gearStats);
        if (model.current==hud::Layout{{0,80,1024,1024},.5f,0,.5f,0,.5f,0})
            changed |= model.apply(hud::gearModel);
    } else if (type==L"WBP_SEquip_SlotList_C" || type==L"WBP_Skill_Info_Set_C") {
        // Only accept the two specific placements from WBP_SkillEquip.
        // Skill Learn also uses the info widget, with a different layout.
        Canvas leaf(widget);
        if (leaf.current==hud::Layout{{0,208,1032,96},0,0,1,1} ||
            leaf.current==hud::Layout{{1054,200,756,748}}) {
            Canvas group(child(leaf.slot,L"Parent"));
            if (group.current==hud::stockPanel) changed |= group.apply(hud::skillGroup);
        }
    } else if (type==L"WBP_SkillEquip_C") {
        // Gadget Sets and Skill Sets share both canvases.
        for (auto name:{L"SkillSlotList",L"SkillSlotInfo"}) {
            Canvas group(parent(name));
            if (group.current==hud::stockPanel) changed |= group.apply(hud::skillGroup);
        }
    } else if (type==L"WBP_FriendListWidget_C") {
        move(field(L"tab_window"),98,170,-402);
        move(field(L"tab_list"),125,160,-412);
        move(field(L"mail_window"),98,170,-402);
        move(field(L"mail_list"),125,189,-383);
        move(field(L"mail_message"),138,211,-361);
        center(parent(L"model_preview"),1440,90,1110);
    } else if (type==L"WBP_PlayerCard_List_C") {
        move(field(L"tab_list"),94,160,-400);
    } else if (type==L"WBP_PlayerCard_Preview_C") {
        move(field(L"subscene"),550,124,-492);
        move(field(L"player_card_preview_set"),-124,162,-385);
        move(field(L"category_switch"),-462,90,-457);
    } else if (type==L"WBP_PlayerCard_Edit_C") {
        move(field(L"edit_list"),114,158,-407);
        center(field(L"subscene"),1280,124,1110);
    }
    if (changed) Output::send<LogLevel::Normal>(STR("[UltrawideFix] Menu aligned: {}\n"),type);
}

// Independent facilities (shops, terminals and libraries) create their own
// widgets outside the main menu. Observe widget construction and terminal startup and
// defer layout calls until the engine tick, outside ProcessEvent dispatch.
class FacilityMenus {
    static constexpr const wchar_t* names[]{
        L"WBP_Accc_Evolution_C",L"WBP_Accc_Rebuilding_C",L"WBP_Chara_VoicePlayer_C",
        L"WBP_Chara_EventPlayer_C",L"WBP_SoundPlayer_C",L"WBP_ShopWidget_C",
        L"WBP_ItemBoxWidget_C",L"WBP_CustomDataWidget_C",L"WBP_SkillEquip_C",
        L"WBP_CustomizeWidget_C",L"WBP_OptionWidget_C",L"WBP_PlatformOptionWidget_C",
        L"WBP_SaveData_C",L"WBP_CoordinateWidget_C",
        L"WBP_SEquip_SlotList_C",L"WBP_Skill_Info_Set_C",
        L"WBP_AICommand_C",L"WBP_OptionTabList_C",L"BP_PlatformOptionAgent_C",L"BP_TerminalAgent_C"
    };
    static constexpr unsigned count=sizeof(names)/sizeof(*names);
    static constexpr unsigned terminal=count-1, platform=count-2;
    uintptr_t lastGraphicsPage{};
    FName classNames[count]{};
    std::atomic<int> pending[count]{};
    int active[count]{};
    uintptr_t lastTerminalPage{};
    Hook::GlobalCallbackId hook{};
public:
    void start() {
        for (unsigned i=0;i<count;++i) classNames[i]=FName(names[i]);
        auto construct=UObjectGlobals::StaticFindObject<UObject*>(nullptr,nullptr,
            STR("/Script/UMG.UserWidget:Construct"));
        auto beginPlay=UObjectGlobals::StaticFindObject<UObject*>(nullptr,nullptr,
            STR("/Script/Engine.Actor:ReceiveBeginPlay"));
        if (construct && UE4SSRuntime::IsProcessEventAvailable())
            hook=Hook::RegisterProcessEventPostCallback(
                [this,construct,beginPlay](Hook::TCallbackIterationData<void>&,UObject* obj,UFunction* fn,void*) {
                    if (!obj || (fn!=construct && (!beginPlay || fn!=beginPlay))) return;
                    const auto name=obj->GetClassPrivate()->GetFName();
                    for (unsigned i=0;i<count;++i)
                        if (name==classNames[i]) { pending[i]=obj->GetInternalIndex(); break; }
                },{false,false,STR("UltrawideFix"),STR("FacilityMenus")});
        if (!hook) Output::send<LogLevel::Warning>(STR("[UltrawideFix] Facility menu hook unavailable.\n"));
    }
    void tick(UObject* lib,bool refresh) {
        for (unsigned i=0;i<count;++i) {
            if (pending[i].load()) active[i]=pending[i].exchange(0);
            else if (!refresh && i!=terminal && i!=platform) continue;
            const int index=active[i];
            if (!index) continue;
            // GC can recycle an index. Resolve it again and verify the exact
            // widget class before reading any children. No serial allocation.
            auto entry=index>0 && index<FUObjectArray::GetNumElements()
                ? FUObjectArray::IndexToObject(index) : nullptr;
            auto widget=entry && entry->IsValid(false) ? entry->GetUObject() : nullptr;
            if (!widget || widget->GetClassPrivate()->GetFName()!=classNames[i]) active[i]=0;
            else if (i==platform) {
                auto page=child(widget,L"m_option_widget");
                auto id=reinterpret_cast<uintptr_t>(page);
                if (page && (id!=lastGraphicsPage || refresh)) {
                    if (id!=lastGraphicsPage)
                        Output::send<LogLevel::Normal>(STR("[UltrawideFix] Graphics page: {}\n"),page->GetClassPrivate()->GetName());
                    alignMenu(page,lib);
                }
                lastGraphicsPage=id;
            } else if (i==terminal) {
                // Both terminal pages use the same agent. The widget can be
                // reused without a new Construct event when the user switches.
                auto agent=child(widget,L"m_skill_equip_agent");
                auto page=child(agent,L"m_skillequip_widget");
                auto id=reinterpret_cast<uintptr_t>(page);
                if (page && id!=lastTerminalPage)
                    Output::send<LogLevel::Normal>(STR("[UltrawideFix] Terminal page: {}\n"),page->GetClassPrivate()->GetName());
                if (page && (id!=lastTerminalPage || refresh)) alignMenu(page,lib);
                lastTerminalPage=id;
            } else alignMenu(widget,lib);
        }
    }
    ~FacilityMenus() { if (hook) Hook::UnregisterCallback(hook); }
};

class Monitor {
    FacilityMenus facilities;
    // Comparison tokens only. Never dereference a previous tick's objects.
    // Periodic rechecks cover reused addresses, late children and resizes.
    uintptr_t previous[11]{};
    void menus(UObject* owner,bool refresh) {
        auto menu=child(owner,L"m_main_menu_widget");
        if (!menu) {
            for (auto& id:previous) id=0;
            return;
        }
        auto cards=child(menu,L"m_player_card_agent");
        UObject* pages[]{
            child(child(menu,L"m_memory_chip_change_agent"),L"m_character_list_widget"),
            child(child(menu,L"m_hero_impersonator_agent"),L"m_list_widget"),
            child(child(menu,L"m_data_base_agent"),L"m_data_base_widget"),
            child(child(menu,L"m_option_agent"),L"m_option_widget"),
            child(child(menu,L"m_status_agent"),L"m_status_widget"),
            child(child(menu,L"m_equip_agent"),L"m_equip_widget"),
            child(child(menu,L"m_skillequip_agent"),L"m_skillequip_widget"),
            child(child(menu,L"m_friend_list_agent"),L"m_friend_list_widget"),
            child(cards,L"m_player_card_list_widget"),
            child(cards,L"m_player_card_preview_widget"),
            child(cards,L"m_player_card_edit_widget")
        };
        static_assert(sizeof(pages)==sizeof(previous));
        unsigned i=0;
        for (auto page:pages) {
            auto id=reinterpret_cast<uintptr_t>(page);
            if (page && (refresh || previous[i]!=id)) alignMenu(page,layoutLibrary);
            previous[i++]=id;
        }
    }
    Hook::GlobalCallbackId callback{};
    ULONGLONG nextCheck{};
    // Only the native, engine-lifetime class default object is retained.
    UObject* layoutLibrary{};
    void tick(UEngine* engine) {
        const auto now = GetTickCount64();
        if (!engine) return;
        const bool refresh=now>=nextCheck;
        auto client = child(engine,L"GameViewport");
        auto mode=child(child(client,L"World"),L"AuthorityGameMode");
        auto editor=child(child(mode,L"m_customize_agent"),L"m_customize_widget");
        if (editor && refresh) alignMenu(editor,layoutLibrary);
        facilities.tick(layoutLibrary,refresh);
        if (refresh) {
            nextCheck = now + 250;
            alignTitle(client,layoutLibrary);
            alignPrompt(client);
            alignLoading(client,layoutLibrary);
        }
        // Follow the current players, even when UE4SS hash lookups are disabled.
        // Never hold player or HUD pointers across a map change.
        auto instance = child(engine,L"GameInstance");
        if (!instance) return;
        auto players = instance->GetValuePtrByPropertyNameInChain<TArray<UObject*>>(L"LocalPlayers");
        if (!players || !players->GetData()) return;
        for (int i=0; i<players->Num(); ++i) {
            auto controller = child((*players)[i],L"PlayerController");
            auto hud = child(controller,L"MyHUD");
            menus(hud,refresh);
            if (!refresh) continue;
            auto battle = child(hud,L"m_battle_hud_widget");
            alignOrders(child(hud,L"m_party_command_widget"));
            alignDamage(battle);
            auto ads = child(battle,L"m_HudADS");
            if (!ads) ads = child(battle,L"ADS");
            auto widget = child(ads,L"RifleScope");
            if (widget && widget->GetClassPrivate()->GetName() == L"WBP_RifleScope_C")
                resize(widget,layoutLibrary);
        }
    }
public:
    void start() {
        layoutLibrary = UObjectGlobals::StaticFindObject<UObject*>(nullptr,nullptr,
            STR("/Script/UMG.Default__WidgetLayoutLibrary"));
        if (!layoutLibrary) {
            Output::send<LogLevel::Warning>(STR("[UltrawideFix] Widget layout library unavailable.\n"));
            return;
        }
        if (UE4SSRuntime::IsEngineTickAvailable())
            callback = Hook::RegisterEngineTickPostCallback(
                [this](Hook::TCallbackIterationData<void>&,UEngine* engine,float,bool){ tick(engine); },
                {false,false,STR("UltrawideFix"),STR("HUDLayout")});
        if (callback) facilities.start();
        if (!callback)
            Output::send<LogLevel::Warning>(STR("[UltrawideFix] HUD layout tick unavailable.\n"));
    }
    ~Monitor() { if (callback) Hook::UnregisterCallback(callback); }
};
}
