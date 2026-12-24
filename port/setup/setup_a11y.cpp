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


// The computer's own language, when the setup has it (0 Spanish, 1 English, 2 Portuguese); English for any other.
void SetupA11y_Language(int *lang) {
    int n = 0;
    SDL_Locale **l = SDL_GetPreferredLocales(&n);
    if (l != NULL && n > 0 && l[0]->language != NULL) {
        *lang = SDL_strncmp(l[0]->language, "es", 2) == 0 ? 0 : SDL_strncmp(l[0]->language, "pt", 2) == 0 ? 2 : 1;
    }
    SDL_free(l);
}

// For testing: $BT3_SETUP_KEYS, "<frame>:<key name of SDL>,...", each pressed for four frames.
void SetupA11y_TestKeys(void) {
    static const char *at = SDL_getenv("BT3_SETUP_KEYS");
    static int frame, down;
    static ImGuiKey key;
    ImGuiIO &io = ImGui::GetIO();
    frame++;
    if (down > 0 && --down == 0) {
        io.AddKeyEvent(key, false);
        return;
    }
    if (at != NULL && *at != '\0' && down == 0 && frame >= SDL_atoi(at)) {
        const char *k = SDL_strchr(at, ':'), *e = SDL_strchr(at, ',');
        if (k == NULL) { at = NULL; return; }
        std::string n(k + 1, e != NULL ? (size_t)(e - k - 1) : SDL_strlen(k + 1));
        key = n == "Tab" ? ImGuiKey_Tab : n == "Up" ? ImGuiKey_UpArrow : n == "Down" ? ImGuiKey_DownArrow :
              n == "Left" ? ImGuiKey_LeftArrow : n == "Right" ? ImGuiKey_RightArrow : n == "Escape" ? ImGuiKey_Escape :
              n == "Space" ? ImGuiKey_Space : ImGuiKey_Enter;
        io.AddKeyEvent(key, true);
        down = 4;
        at = e != NULL ? e + 1 : NULL;
    }
}
