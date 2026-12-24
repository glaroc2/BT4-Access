/* What the screen reader says of the online pages beyond the cursor's row: what a page tells by drawing it (the
   account's answer, the ranking, the rules, who is in a Tag Team room). Included by port_tbo.c before Tb_Speak.
   It only reads. Nothing here ever says a password: Tb_SayTyped tells its length. */
#define TB_SAY_LONG 1000
#define TB_SAY_SLOTS 4
static char sSayTold[TB_SAY_SLOTS][TB_SAY_LONG];
static s32 sSayPage = -1;

/* A page within a mode: its title is said when this changes. */
static s32 Tb_SayPage(void) {
    s32 sub = 0;

    switch (sTb->mode) {
    case TB_HUB: sub = sTb->loginOpen; break;
    case TB_NAME: sub = sTb->loginField; break;
    case TB_RANKED: sub = sTb->rankedPage; break;
    case TB_TAG_HEALTH: sub = sTagFighterPage; break;
    case TB_TAG_ROOM: sub = sTb->tagChatTyping; break;
    case TB_LOBBY: sub = sTb->lbChat; break;
    }
    return sTb->mode + 100 * sub;
}

static char *Tb_SayTitle(void) {
    char *title = (u32)sTb->mode < sizeof(sTbTitle) / sizeof(sTbTitle[0]) ? sTbTitle[sTb->mode] : NULL;

    if (sTb->mode == TB_HUB && sTb->loginOpen) title = "BT4 Online account";
    else if (sTb->mode == TB_NAME) title = sTb->loginField == 1 ? "Account name" : sTb->loginField == 2 ? "Account password" : "Online name";
    else if (sTb->mode == TB_RANKED && sTb->rankedPage) title = sTbRankedActions[sTb->rankedPage];
    else if (sTb->mode == TB_TAG_ROOM && sTb->tagChatTyping) title = "Room chat";
    else if (sTb->mode == TB_TAG_ROOM && sTb->tagQuick && Port_TagPhase() < 2) title = "Quick Match";
    else if (sTb->mode == TB_JOIN) title = "Join Room";
    else if (sTb->mode == TB_WAIT && sTb->host == 1) title = "Room Open";
    return TB_SAID(title != NULL ? title : sTbTitle[TB_HUB]);
}

/* `text`, or `other` when it is empty. (Not `?:`: the 32-bit pointers.) */
static const char *Tb_SayOr(const char *text, const char *other) {
    if (text[0] != 0) return text;
    return other;
}

/* Says `text` when it is not what this slot said last on this page; queued, so that it does not cut the row. */
static void Tb_SayNews(s32 slot, const char *text) {
    if (text[0] == 0 || !strcmp(sSayTold[slot], text)) {
        return;
    }
    Ps_Copy(sSayTold[slot], text, TB_SAY_LONG);
    PortA11y_Say(text, 0);
}

static void Tb_SayPosition(char *out, s32 size, s32 at, s32 count) {
    char part[48];

    snprintf(part, sizeof(part), TB_TR(", %d of %d"), (int)(at + 1), (int)count);
    Ps_Cat(out, part, size);
}

/* A character by its name: a reader says nothing for a dot alone. */
static const char *Tb_SayChar(s32 c) {
    static const char marks[] = " -_.!?#&*+:";
    static char *const names[] = {"space", "dash", "underscore", "dot", "exclamation mark", "question mark",
                                  "number sign", "ampersand", "star", "plus", "colon"};
    static char one[2];
    s32 i;

    for (i = 0; marks[i] != 0; i++) {
        if (marks[i] == c) return TB_SAID(names[i]);
    }
    one[0] = (char)c;
    return one;
}

/* What typing changed, into `line`: the character added or taken away, else the whole. */
static void Tb_SayTyped(char *line, s32 size, const char *now, const char *was, const char *what) {
    s32 same = 0, n = Ps_Len(now), w = Ps_Len(was);

    while (now[same] != 0 && now[same] == was[same]) same++;
    if (same == w && n == w + 1) {
        Ps_Copy(line, Tb_SayChar((u8)now[w]), size);
        return;
    }
    if (same == n && w == n + 1) {
        snprintf(line, size, TB_TR("%s deleted"), Tb_SayChar((u8)was[n]));
        return;
    }
    Ps_Copy(line, TB_SAID(what), size);
    Ps_Cat(line, Tb_SayOr(now, TB_SAID("empty")), size);
}

static void Tb_SayRankedRule(char *out, const char *heading, const char *text) {
    Ps_Cat(out, TB_SAID(heading), TB_SAY_LONG);
    Ps_Cat(out, ". ", TB_SAY_LONG);
    Ps_Cat(out, TB_SAID(text), TB_SAY_LONG);
    Ps_Cat(out, " ", TB_SAY_LONG);
}

static void Tb_SayRankedFocus(char *focus, s32 size) {
    char name[48] = "";

    if (sTb->rankedPage == 0) {
        Ps_Copy(focus, TB_SAID(sTbRankedActions[sTb->rankedCur]), size);
        Tb_SayPosition(focus, size, sTb->rankedCur, 4);
    } else if (sTb->rankedPage == 3) {
        s32 rating = Port_RankedMasteryRating(sRankedQueueFighter);

        Tb_RankedFighterName(sRankedQueueFighter, name);
        Ps_Copy(focus, name, size);
        if (rating >= 0) {
            char part[48];
            snprintf(part, sizeof(part), TB_TR(", mastery %d"), (int)rating);
            Ps_Cat(focus, part, size);
        }
        Tb_SayPosition(focus, size, sRankedPick, sRankedRosterCount);
    } else if (sTb->rankedPage == 1 && sRankedTopFighter >= 0) {
        Tb_RankedFighterName(sRankedTopFighter, name);
        Ps_Copy(focus, name, size);
    }
}

static void Tb_SayRankedNews(void) {
    static char line[TB_SAY_LONG];
    char part[128];
    Bt4RankedView v = {0};
    s32 i;

    Tb_RankedUiView(&v);
    line[0] = 0;
    if (sTb->rankedPage == 0) {
        if (v.state != 1) {
            Ps_Copy(line, TB_SAID(v.state < 0 ? "Ranked service unavailable" : "Loading Ranked status..."), sizeof(line));
        } else {
            Ps_Copy(line, TB_SAID(sTbRankTiers[Bt4RankArt_Tier(v.rating)]), sizeof(line));
            snprintf(part, sizeof(part), TB_TR(". Rating %d. %d wins, %d losses"), v.rating, v.wins, v.losses);
            Ps_Cat(line, part, sizeof(line));
            if (v.streakScoring && v.streakWins > 0) {
                snprintf(part, sizeof(part), TB_TR(". Streak: %d wins"), v.streakWins);
                Ps_Cat(line, part, sizeof(line));
            }
        }
        Tb_SayNews(0, line);
        if (v.rankedV2) {
            Ps_Copy(line, TB_SAID("Rating filter: "), sizeof(line));
            Ps_Cat(line, TB_SAID(sRankedRatings[sRankedPointsFilter]), sizeof(line));
            Ps_Cat(line, ". ", sizeof(line));
            Ps_Cat(line, TB_SAID("Connection filter, L1 or R1: "), sizeof(line));
            Ps_Cat(line, TB_SAID(sRankedRegionFilter ? "My region" : "All regions"), sizeof(line));
            Tb_SayNews(1, line);
        }
    } else if (sTb->rankedPage == 1) {
        if (v.count <= 0) {
            Ps_Copy(line, TB_SAID(v.topState == 0 ? "Loading Global Top..." : v.topState < 0 ? "Global Top unavailable" :
                                  "No ranking published yet."), sizeof(line));
        } else {
            snprintf(line, sizeof(line), TB_TR("Page %d of %d. "), v.page + 1, v.pages);
            for (i = 0; i < v.count; i++) {
                snprintf(part, sizeof(part), "%d, %s, %d. ", v.page * 5 + i + 1, v.top[i].name, v.top[i].rating);
                Ps_Cat(line, part, sizeof(line));
            }
        }
        Tb_SayNews(0, line);
    } else if (sTb->rankedPage == 2) {
        Tb_SayRankedRule(line, "Elo rating", RANKED_RULE_ELO);
        Tb_SayRankedRule(line, "Matchmaking", v.rankedV2 ? RANKED_RULE_QUEUE_V2 : RANKED_RULE_QUEUE);
        Tb_SayNews(0, line);
        line[0] = 0;
        Tb_SayRankedRule(line, "Fighter mastery", RANKED_RULE_MASTERY);
        Tb_SayRankedRule(line, "Fair play", v.forfeitPenalty == 100 ? RANKED_RULE_QUIT_V2 : RANKED_RULE_QUIT);
        Tb_SayNews(1, line);
    }
}

/* One slot of a Tag Team room: whose it is. */
static void Tb_SayTagSlot(char *out, s32 size, s32 i) {
    const char *name = Port_TagPlayerName(i);

    if (Port_TagCPU(i)) {
        Ps_Cat(out, TB_SAID("CPU"), size);
        Ps_Cat(out, ", ", size);
        Ps_Cat(out, TB_SAID(sTagDifficulty[Port_TagDifficulty(i)]), size);
    } else {
        Ps_Cat(out, Tb_SayOr(name, TB_SAID("empty")), size);
        if (name[0] && i == Port_TagSeat()) Ps_Cat(out, TB_SAID(", you"), size);
    }
}

static void Tb_SayTagFocus(char *focus, s32 size) {
    const s32 at = sTb->tagRoomCur;
    char part[64];

    if (sTb->tagQuick && Port_TagPhase() < 2) {
        Ps_Copy(focus, TB_SAID(Port_TagPhase() ? "Connecting players..." : "Searching for players..."), size);
        return;
    }
    if (sTb->tagChatTyping) {
        Ps_Copy(focus, TB_SAID("Enter to send. Esc to close."), size);
        return;
    }
    if (!Port_TagHost()) {
        Ps_Copy(focus, TB_SAID("Waiting for the host"), size);
        return;
    }
    if (sTb->tagRoomAction) {
        Ps_Copy(focus, TB_SAID("Choose Fighters"), size);
        if (!Port_TagCanStart()) Ps_Cat(focus, TB_SAID(", unavailable: each team needs a fighter"), size);
        return;
    }
    if (sTb->tagMoving >= 0) Ps_Copy(focus, TB_SAID("Move to "), size);
    snprintf(part, sizeof(part), TB_TR("Team %d, slot %d: "), (int)(Port_TagTeam(at) + 1), (int)(Port_TagTeamIndex(at) + 1));
    Ps_Cat(focus, part, size);
    Tb_SayTagSlot(focus, size, at);
    if (sTb->tagMoving < 0) { /* (what cross does here; the page's own label is still the last slot's in this frame) */
        Ps_Cat(focus, ". ", size);
        Ps_Cat(focus, TB_SAID(Port_TagCPU(at) ? "Remove CPU" : Port_TagPlayerName(at)[0] ? "Move player" : "Add CPU"), size);
    }
}

static void Tb_SayTagNews(void) {
    static char line[TB_SAY_LONG], chat[160];
    char part[32];
    s32 team, i, n = Port_TagChatCount();

    if (Port_TagSlots() <= 0) return;
    if (n > 0 && strcmp(chat, Port_TagChatLine(n - 1))) {
        Ps_Copy(chat, Port_TagChatLine(n - 1), sizeof(chat));
        PortA11y_Say(chat, 0);
    } else if (n == 0) {
        chat[0] = 0;
    }
    if (sTb->tagChatTyping || (sTb->tagQuick && Port_TagPhase() < 1)) return;
    if (!sTb->tagQuick && Port_TagCode()[0] && strcmp(Port_TagCode(), "LOCAL0")) {
        Ps_Copy(line, TB_SAID("Room code: "), sizeof(line));
        Tb_Spell(part, Port_TagCode(), sizeof(part));
        Ps_Cat(line, part, sizeof(line));
        Tb_SayNews(0, line);
    }
    line[0] = 0;
    if (Port_TagHost()) { /* (the owner's cursor reads the slots: only who comes and goes) */
        for (i = 0; i < Port_TagSlots(); i++) {
            if (!Port_TagCPU(i) && Port_TagPlayerName(i)[0]) {
                if (line[0]) Ps_Cat(line, ", ", sizeof(line));
                else Ps_Cat(line, TB_SAID("In the room: "), sizeof(line));
                Ps_Cat(line, Port_TagPlayerName(i), sizeof(line));
            }
        }
    } else {
        for (team = 0; team < 2; team++) {
            s32 first = 1;

            snprintf(part, sizeof(part), TB_TR("Team %d: "), (int)(team + 1));
            Ps_Cat(line, part, sizeof(line));
            for (i = 0; i < Port_TagSlots(); i++) {
                if (Port_TagTeam(i) != team || (!Port_TagCPU(i) && !Port_TagPlayerName(i)[0])) continue;
                if (!first) Ps_Cat(line, "; ", sizeof(line));
                first = 0;
                Tb_SayTagSlot(line, sizeof(line), i);
            }
            if (first) Ps_Cat(line, TB_SAID("empty"), sizeof(line));
            Ps_Cat(line, ". ", sizeof(line));
        }
    }
    Tb_SayNews(1, line);
}

/* Dios Tube is in Spanish on the screen: said in the reader's language. */
static void Tb_SayDiosFocus(char *focus, s32 size) {
    const Bt4DiosEntry *e;
    char part[96];

    if (sDiosTubeRow < 0 || sDiosTubeRow >= sDiosTubeCatalog.count) {
        Ps_Copy(focus, TB_SAID(sDiosTubeCatalog.state < 0 ? "Fights unavailable. X to try again" :
                               sDiosTubeCatalog.state == 0 ? "Loading the featured fights..." : "No fights to watch yet."), size);
        return;
    }
    e = &sDiosTubeCatalog.entries[sDiosTubeRow];
    snprintf(focus, size, TB_TR("%s against %s"), Tb_SayOr(e->players[0], TB_TR("Player 1")),
             Tb_SayOr(e->players[1], TB_TR("Player 2")));
    snprintf(part, sizeof(part), TB_TR(", %d likes, %d views"), (int)e->likes, (int)e->views);
    Ps_Cat(focus, part, size);
    if (e->liked) Ps_Cat(focus, TB_SAID(", you like it"), size);
    if (sDiosTubeFetching) Ps_Cat(focus, TB_SAID(", opening"), size);
    Tb_SayPosition(focus, size, sDiosTubeRow, sDiosTubeCatalog.count);
}

static char *Tb_SayPromptLabel(char *label) {
    static char *const words[][2] = {{"Elegir combate", "Choose a fight"}, {"Me gusta", "Like"}, {"Abriendo...", "Opening"},
                                     {"Ver combate", "Watch"}, {"Volver", "Back"}, {"Reintentar", "Try again"}};
    u32 i;

    for (i = 0; sTb->mode == TB_DIOS_TUBE && i < sizeof(words) / sizeof(words[0]); i++) {
        if (!strcmp(label, words[i][0])) return words[i][1];
    }
    return label;
}

/* The quick match's search, as its page tells it. */
static void Tb_SayWaitNews(void) {
    static char line[TB_SAY_LONG];
    char part[64];

    line[0] = 0;
    if (sTb->found) return;
    if (sTb->host == 2) {
        const s32 widen = Port_LobbyWiden(), n = sTb->waitBack == TB_RANKED ? 0 : Port_LobbyQueueWaiting(sTb->queue);

        if (sTb->region < QK_REGIONS - 1 && widen > 0 && (sTb->frames - sTb->waitFrom) / 60 >= widen) {
            Tb_SayNews(0, TB_SAID("No one nearby: searching everywhere"));
        }
        if (n > 0) {
            snprintf(line, sizeof(line), TB_TR("%d in this queue"), (int)n);
            Tb_SayNews(1, line);
        }
    } else if (sTb->host == 1 && Port_LobbyCode()[0]) {
        Ps_Copy(line, TB_SAID("Room code: "), sizeof(line));
        Tb_Spell(part, Port_LobbyCode(), sizeof(part));
        Ps_Cat(line, part, sizeof(line));
        Tb_SayNews(0, line);
    }
}

/* Once a frame after the page's row was said. */
static void Tb_SayPageNews(void) {
    static char line[TB_SAY_LONG];

    switch (sTb->mode) {
    case TB_HUB:
        if (sTb->loginOpen) {
            const char *answer = Tb_LoginFeedback(Bt4OnlineLogin_Status());

            if (answer[0] == 0) sSayTold[0][0] = 0; /* (the same answer to another try is said again) */
            else Tb_SayNews(0, TB_SAID(answer));
        } else if (sSayTold[0][0] == 0 && !getenv("BT4_RENDER_TEST")) {
            s32 online = Port_OnlinePresence(1);

            if (online >= 0) {
                snprintf(line, sizeof(line), TB_TR("Fighters online: %d"), (int)online);
                Tb_SayNews(0, line);
            }
        }
        break;
    case TB_BANNED: {
        static char reason[TB_SAY_LONG];

        reason[0] = 0;
        Port_OnlineBanReason(reason, sizeof(reason));
        Ps_Copy(line, TB_SAID("Reason for suspension"), sizeof(line));
        Ps_Cat(line, ": ", sizeof(line));
        Ps_Cat(line, Tb_SayOr(reason, TB_SAID("No reason was provided by the server.")), sizeof(line));
        Tb_SayNews(0, line);
        Tb_SayNews(1, TB_SAID("To appeal, open a ticket on our official Discord."));
        break;
    }
    case TB_LOBBY:
    case TB_BRACKET: { /* a tournament's match waits for Ready: as it starts, and near its end */
        static s32 before;
        const s32 left = sTbLv.mode && Tb_BrReadyBit() && !(sTbLv.tourReadySides & Tb_BrReadyBit()) ? sTbLv.tourReadySeconds : 0;

        if (left > 0 && (before <= 0 || left > before || (left <= 30 && before > 30) || (left <= 10 && before > 10))) {
            snprintf(line, sizeof(line), TB_TR("Confirm Ready within %d seconds"), (int)left);
            PortA11y_Say(line, 0);
        }
        before = left;
        break;
    }
    case TB_RANKED: Tb_SayRankedNews(); break;
    case TB_TAG_ROOM: Tb_SayTagNews(); break;
    case TB_WAIT: Tb_SayWaitNews(); break;
    }
}
