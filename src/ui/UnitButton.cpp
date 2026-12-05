// The per-trooper toggles on the right-click wheel: visible laser, IR laser, light, Behaviors. The Modloader (plugin
// API 4, AddWheelButton) makes the buttons, shares the wheel's slots with other mods' buttons (3 slots, then a "..."
// panel) and asks GetState which look to show whenever the wheel is open, so a switch from the K key shows at once.
// VIS and IR are separate buttons but only the kind in view shows (like K), so they take one slot.
#include "Lasers.h"
#include "game/Game.h"

namespace {

enum Look { kOff = 0, kOn = 1, kNone = 2 }; // kNone: no laser/light on the gun, or no Behaviors set

struct Toggle {
    const char* key; // never change: the player's slot pick is saved under it
    const char* name; // the Modloader screen's slot picker
    Kind kind;
    DK2ML_WheelState looks[3];
};

#define DK2ML_VLASERS_TEX(name) "data/textures/hud/dk2ml_vlasers_" name ".dds"

const Toggle g_toggles[] = {
    {"era.lasers.visible",
     "Visible laser",
     kVisibleLaser,
     {{DK2ML_VLASERS_TEX("unit_off_normal"), DK2ML_VLASERS_TEX("unit_off_hover"), nullptr,
       "Visible laser: off. Click to turn it on for this trooper", 1},
      {DK2ML_VLASERS_TEX("unit_on_normal"), DK2ML_VLASERS_TEX("unit_on_hover"), nullptr,
       "Visible laser: on. Click to turn it off for this trooper", 1},
      {DK2ML_VLASERS_TEX("unit_none"), nullptr, nullptr, "Visible laser: this trooper's gun has none", 0}}},
    {"era.lasers.ir",
     "IR laser",
     kIrLaser,
     {{DK2ML_VLASERS_TEX("unit_ir_off_normal"), DK2ML_VLASERS_TEX("unit_ir_off_hover"), nullptr,
       "IR laser: off. Click to turn it on for this trooper", 1},
      {DK2ML_VLASERS_TEX("unit_ir_on_normal"), DK2ML_VLASERS_TEX("unit_ir_on_hover"), nullptr,
       "IR laser: on. Click to turn it off for this trooper", 1},
      {DK2ML_VLASERS_TEX("unit_ir_none"), nullptr, nullptr, "IR laser: this trooper's gun has none", 0}}},
    {"era.lasers.light",
     "Weapon light",
     kLight,
     {{DK2ML_VLASERS_TEX("light_off_normal"), DK2ML_VLASERS_TEX("light_off_hover"), nullptr,
       "Light: off. Click to turn it on for this trooper", 1},
      {DK2ML_VLASERS_TEX("light_on_normal"), DK2ML_VLASERS_TEX("light_on_hover"), nullptr,
       "Light: on. Click to turn it off for this trooper", 1},
      {DK2ML_VLASERS_TEX("light_none"), nullptr, nullptr, "Light: this trooper's gun has none", 0}}},
    {"era.lasers.behaviors",
     "Engagement behavior",
     kBehaviors,
     {{DK2ML_VLASERS_TEX("behave_off_normal"), DK2ML_VLASERS_TEX("behave_off_hover"), nullptr,
       "Engagement behavior: off. Click to turn it on for this trooper", 1},
      {DK2ML_VLASERS_TEX("behave_on_normal"), DK2ML_VLASERS_TEX("behave_on_hover"), nullptr,
       "Engagement behavior: on. Click to turn it off for this trooper", 1},
      {DK2ML_VLASERS_TEX("behave_none"), nullptr, nullptr,
       "Engagement behavior: none set (check Lasers and Lights settings)", 0}}},
};

#undef DK2ML_VLASERS_TEX

bool AnyBehavior(const Behaviors& behaviors)
{
    return behaviors.onLaser || behaviors.onLight;
}

// Behaviors in either view count. A trooper that can't be found gets the normal toggles.
bool Has(Kind kind, void* human)
{
    if (kind == kBehaviors) {
        return AnyBehavior(g_settings.visibleBehaviors) || AnyBehavior(g_settings.nvgBehaviors);
    }
    return !human || (IsLight(kind) ? Guns_HasLight(human) : Guns_HasLaser(human));
}

// Lasers: only the kind in view.
bool InView(Kind kind)
{
    bool laser = kind == kVisibleLaser || kind == kIrLaser;
    return !laser || kind == Units_KindInView(false);
}

int GetState(uint32_t trooperId, void* user)
{
    const Toggle& toggle = *static_cast<const Toggle*>(user);
    if (!g_settings.perUnitLasers || trooperId == 0 || game::Editing() || !InView(toggle.kind)) {
        return -1;
    }
    if (!Has(toggle.kind, Units_Human(trooperId))) {
        return kNone;
    }
    return Units_OnId(trooperId, toggle.kind) ? kOn : kOff;
}

void Clicked(uint32_t trooperId, void* user)
{
    Units_Toggle(trooperId, static_cast<const Toggle*>(user)->kind);
}

} // namespace

bool UnitButton_Init(const DK2ML_API* api)
{
    bool all = true;
    for (const Toggle& toggle : g_toggles) {
        DK2ML_WheelButton button = {sizeof(button)};
        button.key = toggle.key;
        button.name = toggle.name;
        button.states = toggle.looks;
        button.stateCount = sizeof(toggle.looks) / sizeof(toggle.looks[0]);
        button.getState = GetState;
        button.onClick = Clicked;
        button.user = const_cast<Toggle*>(&toggle);
        all &= dk2ml::AddWheelButton(api, button); // false (logged) on a Modloader older than API 4
    }
    return all;
}
