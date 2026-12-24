/* The screen reader for the screens drawn with the manager's kit (src/menu/port_mmkit.c): Z Warriors (port_zw.c) and the
 * mod manager. They are the port's own, thousands of rows in twenty pages, all drawn the same way: the row under the
 * cursor lies on a lit bar, the chosen tab on a lit pill, the page's name is a heading. So the kit tells this file each
 * frame what it drew (PortA11y_Mx*), and what lies on the lit bar is said once it has come to rest there.
 *
 * With a dialog up (PortA11y_MxAsk) only what is drawn after it counts: the page under it is still drawn. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern void PortA11y_Say(const char *text, int flags); /* flags: 1 cuts what is being said */
extern void PortA11y_TboPrompt(int kind, const char *label);
extern void PortA11y_TboPromptsSay(int typing);
extern char *PortA11y_TboSaid(const char *label); /* in the screen reader's language */

#define TEXTS 160
#define LITS 24
#define REST 5 /* frames the bar's words stay the same before they are said (the bar slides from row to row) */

typedef struct { float x, y; char s[120]; } MxText;
typedef struct { float x0, y0, x1, y1; int kind; } MxLit; /* kind: 0 a row's bar, 1 a tab's or button's pill, 2 a typing field */

static MxText sText[TEXTS];
static MxLit sLit[LITS];
static int sTexts, sLits, sPrompts;
static char sHead[120], sAsk[320], sTalk[240], sNote[160], sFocus[400];
static struct { int kind; char s[60]; } sPrompt[16];

void PortA11y_MxText(float x, float cy, const char *s) {
    if (sTexts < TEXTS && s != NULL && s[0] != '\0') {
        sText[sTexts].x = x;
        sText[sTexts].y = cy;
        snprintf(sText[sTexts++].s, sizeof(sText[0].s), "%s", s);
    }
}

void PortA11y_MxLit(int kind, float x0, float y0, float x1, float y1) {
    if (sLits < LITS) {
        sLit[sLits++] = (MxLit){x0, y0, x1, y1, kind};
    }
}

void PortA11y_MxHeading(const char *s) {
    snprintf(sHead, sizeof(sHead), "%s", s != NULL ? s : "");
}

void PortA11y_MxTalk(const char *s) {
    snprintf(sTalk, sizeof(sTalk), "%s", s != NULL ? s : "");
}

void PortA11y_MxNote(const char *s) {
    snprintf(sNote, sizeof(sNote), "%s", s != NULL ? s : "");
}

/* What the cursor is on, for the pages whose cursor is on a picture (its name is drawn somewhere else). */
void PortA11y_MxFocus(const char *s, const char *value) {
    snprintf(sFocus, sizeof(sFocus), "%s%s%s", s != NULL ? s : "", value != NULL && value[0] != '\0' ? ", " : "",
             value != NULL ? value : "");
}

void PortA11y_MxAsk(const char *question, const char *more) {
    sTexts = sLits = 0;
    sFocus[0] = '\0';
    snprintf(sAsk, sizeof(sAsk), "%s%s%s", question != NULL ? question : "", more != NULL && more[0] != '\0' ? " " : "",
             more != NULL ? more : "");
}

void PortA11y_MxPrompt(int kind, const char *label) {
    if (sPrompts < 16 && label != NULL) {
        sPrompt[sPrompts].kind = kind;
        snprintf(sPrompt[sPrompts++].s, sizeof(sPrompt[0].s), "%s", label);
    }
}

/* The words on the lit places of `kind`, line by line and from left to right, into out. */
static void words(char *out, size_t cap, int kind) {
    const MxText *in[TEXTS];
    int n = 0, i, j, k;
    size_t len = 0;

    out[0] = '\0';
    for (i = 0; i < sTexts; i++) {
        for (k = 0; k < sLits; k++) {
            const MxLit *l = &sLit[k];
            if (l->kind == kind && sText[i].y >= l->y0 && sText[i].y <= l->y1 && sText[i].x >= l->x0 - 6 && sText[i].x <= l->x1 + 6) {
                break;
            }
        }
        if (k == sLits) {
            continue;
        }
        for (j = n++; j > 0 && (in[j - 1]->y > sText[i].y + 5 || (in[j - 1]->y >= sText[i].y - 5 && in[j - 1]->x > sText[i].x)); j--) {
            in[j] = in[j - 1];
        }
        in[j] = &sText[i];
    }
    for (i = 0; i < n && len + 1 < cap; i++) {
        const char *s = in[i]->s;
        /* (the marks of a folded and an open section) */
        if (n > 1 && strcmp(s, "+") == 0) {
            s = i == 0 ? "" : PortA11y_TboSaid("closed");
        } else if (n > 1 && strcmp(s, "-") == 0) {
            s = PortA11y_TboSaid("open");
        } else if (strcmp(s, "1P") == 0) { /* (the cursor's own mark) */
            s = "";
        }
        if (s[0] != '\0') {
            len += (size_t)snprintf(out + len, cap - len, "%s%s", len > 0 ? ", " : "", s);
        }
    }
}

/* Each frame, before the page updates and draws (Mm_PromptReset): says what changed in the frame before, and starts
   the next one. `start`: the screen was just opened. */
void PortA11y_MxFrame(int start) {
    static char head[120], ask[320], tab[200], focus[400], field[200], talk[240], note[160];
    static char wait[400];
    static int rest, prompts;
    char row[400], pill[200], typed[200], line[1100];
    size_t n = 0;
    int fresh = 0, typing = 0, i;

    if (start) {
        head[0] = ask[0] = tab[0] = focus[0] = field[0] = talk[0] = note[0] = wait[0] = '\0';
        rest = prompts = 0;
        sTexts = sLits = sPrompts = 0;
        sHead[0] = sAsk[0] = sTalk[0] = sNote[0] = sFocus[0] = '\0';
        return;
    }
    words(row, sizeof(row), 0);
    words(pill, sizeof(pill), 1);
    words(typed, sizeof(typed), 2);
    for (i = 0; i < sLits; i++) {
        typing |= sLit[i].kind == 2;
    }
    i = (int)strlen(typed);
    while (i > 0 && (typed[i - 1] == '_' || typed[i - 1] == ' ')) { /* (the blinking caret) */
        typed[--i] = '\0';
    }
    if (sFocus[0] != '\0') {
        snprintf(row, sizeof(row), "%s", sFocus);
    }
    if (row[0] == '\0') { /* no bar on this page (a question's buttons): the pill is the cursor's */
        snprintf(row, sizeof(row), "%s", pill);
        pill[0] = '\0';
    }
    snprintf(line, sizeof(line), "%s|%s|%s|%s", sHead, sAsk, pill, row);
    if (strncmp(line, wait, sizeof(wait) - 1) != 0) {
        snprintf(wait, sizeof(wait), "%s", line);
        rest = 0;
    } else if (rest < REST && ++rest == REST) {
        line[0] = '\0';
        if (strcmp(sHead, head) != 0 && sHead[0] != '\0') {
            n += (size_t)snprintf(line + n, sizeof(line) - n, "%s. ", sHead);
            fresh = 1;
        }
        if (strcmp(sAsk, ask) != 0) {
            fresh = 1;
            if (sAsk[0] != '\0') {
                char end = sAsk[strlen(sAsk) - 1];
                n += (size_t)snprintf(line + n, sizeof(line) - n, "%s%s ", sAsk, end == '.' || end == '?' || end == '!' ? "" : ".");
            }
        }
        if (pill[0] != '\0' && (fresh || strcmp(pill, tab) != 0)) {
            n += (size_t)snprintf(line + n, sizeof(line) - n, "%s. ", pill);
        }
        if (row[0] != '\0' && (n > 0 || strcmp(row, focus) != 0)) {
            const char *a = strstr(row, ", "), *b = strstr(focus, ", ");
            /* the same row with another value: the value alone */
            int same = n == 0 && a != NULL && b != NULL && a - row == b - focus && strncmp(row, focus, (size_t)(a - row)) == 0;
            n += (size_t)snprintf(line + n, sizeof(line) - n, "%s", same ? a + 2 : row);
        }
        if (n > 0) {
            PortA11y_Say(line, 1);
        }
        if (fresh) {
            prompts = 1;
            talk[0] = '\0';
        }
        snprintf(head, sizeof(head), "%s", sHead);
        snprintf(ask, sizeof(ask), "%s", sAsk);
        snprintf(tab, sizeof(tab), "%s", pill);
        snprintf(focus, sizeof(focus), "%s", row);
    } else if (rest == REST) { /* at rest: the hint of the page or the row, then once a page its buttons */
        if (strcmp(typed, field) != 0) {
            if (typing) { /* (not when the page with the field has gone) */
                PortA11y_Say(typed[0] != '\0' ? typed : PortA11y_TboSaid("empty"), 0);
            }
            snprintf(field, sizeof(field), "%s", typed);
        }
        if (sTalk[0] != '\0' && strcmp(sTalk, talk) != 0) {
            PortA11y_Say(sTalk, 0);
            snprintf(talk, sizeof(talk), "%s", sTalk);
        } else if (prompts) {
            for (i = 0; i < sPrompts; i++) {
                PortA11y_TboPrompt(sPrompt[i].kind, sPrompt[i].s);
            }
            PortA11y_TboPromptsSay(0);
            prompts = 0;
        }
    }
    if (strcmp(sNote, note) != 0) {
        if (sNote[0] != '\0') {
            PortA11y_Say(sNote, 0);
        }
        snprintf(note, sizeof(note), "%s", sNote);
    }
    sTexts = sLits = sPrompts = 0;
    sHead[0] = sAsk[0] = sTalk[0] = sNote[0] = sFocus[0] = '\0';
}
