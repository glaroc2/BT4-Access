// BT3 a11y: what the game's screen reader asks for and the setup does not have.
#include <stdint.h>
#include <string>
#include <SDL3/SDL.h>
#include "imgui.h"
#include "imgui_internal.h"

extern "C" const char *PortA11y_Tr(const char *label);

// What the game links and the setup does not have (a11y.c asks for it): no controller names the buttons here, no
// online match, no game text with icon tags, no glossary of the fight's sounds.
extern "C" void PortA11y_PadUsed(const SDL_Event *ev) { (void)ev; }
extern "C" int Port_NetActive(void) { return 0; }
extern "C" int Port_NetMe(void) { return 0; }
extern "C" int PortA11y_GameTag(const uint16_t *at, char *out, int cap) { (void)at; (void)out; (void)cap; return 0; }
extern "C" void PortA11y_GlossaryStep(int step) { (void)step; }

// The settings window's hooks in the author's reader (ui_a11y.cpp: gs/a11y_ui.cpp in the game): the setup has no
// settings window, so they do nothing; and its words through PortA11y_Tr. Four buffers in turn, as in the game.
void A11yUi_ItemAdd(ImGuiContext *ctx, ImGuiID id, const ImRect &bb, const ImGuiLastItemData *data) {
    (void)ctx; (void)id; (void)bb; (void)data;
}

void A11yUi_ItemInfo(ImGuiContext *ctx, ImGuiID id, const char *label, ImGuiItemStatusFlags flags) {
    (void)ctx; (void)id; (void)label; (void)flags;
}

const char *A11yUi_Words(const char *en) {
    static std::string buf[4];
    static int next;
    std::string &out = buf[next++ % 4];
    out = en == NULL ? "" : PortA11y_Tr(en);
    return out.c_str();
}

