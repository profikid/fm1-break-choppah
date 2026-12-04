/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the ARP page (PRD B-55, docs/PRD_LAYER.md). The white keys play slices as on HOME, always. Each black key
 * plays what the pack's key map (KMAP, 3.7: bk_kind) puts on it: its effect pad (the default: no map, or a key the map
 * leaves alone), a loop (L1-L4: a tap latches it at its point, held it plays while held, in phase), a one-shot
 * (S1-S16), a fill (a MATHCORE scene once over what plays, then back) or nothing. An effect pad is a slot of the FX
 * library (all but MB COMP) over the whole mix after the chain, on while it is held; SEL + its key latches it (SEL +
 * it again lets it go); latched ones play on on the other pages. The key pressed last, or ALGORITHM, picks the one the
 * page shows: a pad in the FX page's view (PRESETS its effect, K1-K4 its settings, ARP again its next part: MAIN,
 * MORE, MOD), a loop or a shot its knobs (MAIN, MORE). The foot shows all eleven keys, each as what it plays; the
 * middle the key map, the shown key's own. The engine has BRK_PAD_V pad voices: a key pressed gets one (a free one,
 * else the oldest let go, else the oldest), a key let go keeps its voice while it fades or its tail rings.
 * ARP held on another page gives its black keys while held (LY-024). The pads are the pack's when it brought its own
 * (pfx_at).
 * The PACK tab (the first thing ARP shows when a pack is in, and after one comes in): the pack's name and author, its
 * themes, its overlay (L1-L4) and what it holds; K1 ACTIVE (the pack on or off), K2 its theme, K3 the overlay's AUTO.
 * (Part of app.c's unity: included there in order; the pads' state is in fx.c, which draws them.) */

enum { AK_PAD, AK_LOOP, AK_SHOT, AK_PACK, AK_FILL, AK_OFF };
static uint8_t arp_kind, arp_li, arp_si, ly_part;
static uint8_t pk_section, pk_item, pk_nav = 1u;   /* PACK accordion cursor: section + submenu item */   /* the key ARP shows (a pad: pfx_sel), its part (MAIN, MORE) */
static uint8_t arp_key, arp_fi;          /* the black key shown (0..10), a fill's scene */
static uint8_t arp_kk[NPFX], arp_kx[NPFX];   /* what each black key played as it went down (its release is that's) */
static void mc_fill(uint32_t s);         /* (ui/mc.c: a scene once over what plays) */
static const char *mc_name(uint32_t s);
static uint8_t arp_mom, arp_used;        /* ARP held on another page: its keys meanwhile; a key played meanwhile */
static uint8_t lk_mode[BRK_LY_LOOPS];    /* a loop key: 0 up, 1 down (a tap so far), 2 held (playing while held) */
static uint32_t lk_t[BRK_LY_LOOPS];      /* when it went down */
static uint32_t lk_sent[BRK_LY_LOOPS];   /* when its last change went to the engine */
static uint8_t ly_lat;                   /* the loops latched (by taps; AUTO's at PLAY) */
static uint32_t arp_bk;                  /* the black keys ARP took down (their release is ARP's too) */
static int arp_here(void) { return ui.page == PG_ARP || arp_mom; }

/* LY-030: the physical key identity is part of every spoken layer announcement.
 * Keep the same compact wording on key-down, latch/hold transitions and shot triggers. */
static void ly_say_loop(uint32_t i, const char *state)
{
    char n[24] = {'L', '0', ' ', 0};
    if (i >= BRK_LY_LOOPS)
        return;
    n[1] = (char)('1' + i);
    text_cat(n, lyL[i].name);
    app_say(n, state);
}
static void ly_say_shot(uint32_t i)
{
    char n[24] = {'S', '0', ' ', 0};
    if (i >= BRK_LY_SHOTS)
        return;
    if (i < 9u)
        n[1] = (char)('1' + i);
    else {
        n[1] = '1';
        n[2] = (char)('0' + (i - 9u));
        n[3] = ' ';
        n[4] = 0;
    }
    text_cat(n, lyS[i].name);
    app_say(n, "");
}

static void pfx_say(uint32_t i)
{
    char n[8] = "PAD ";
    int_text((int32_t)i + 1, n + 4);
    app_say(n, pfx_latched >> i & 1u ? "HOLD" : BRK_FXT_NAME[pfx_at(i)->type % BRK_NFXT]);
}

static uint32_t pfx_pick(uint32_t on, uint32_t busy)   /* the voice a key pressed gets */
{
    uint32_t v, pass, best = BRK_PAD_V;
    for (v = 0; v < BRK_PAD_V; v++)
        if (!pfx_owner[v] && !(busy >> v & 1u))
            return v;
    for (pass = 0; pass < 2u && best == BRK_PAD_V; pass++)   /* the oldest let go (its tail cut), else the oldest */
        for (v = 0; v < BRK_PAD_V; v++) {
            uint32_t o = pfx_owner[v];
            if (!pass && o && on >> (o - 1u) & 1u)
                continue;
            if (best == BRK_PAD_V || (int32_t)(pfx_age[v] - pfx_age[best]) < 0)
                best = v;
        }
    return best;
}

/* every input: voices for the keys just turned on, free ones back, each voice's key's effect to the engine */
static void pfx_update(uint32_t now)
{
    static uint32_t was;
    uint32_t on = pfx_on(), busy = brk_fx_pad_busy(), v, i;
    for (v = 0; v < BRK_PAD_V; v++) {    /* a key let go whose voice is quiet: the voice free */
        i = pfx_owner[v];
        if (i && !(on >> (i - 1u) & 1u) && !(busy >> v & 1u)) {
            pfx_vox[i - 1u] = 0u;
            pfx_owner[v] = 0u;
        }
    }
    for (i = 0; i < NPFX; i++)           /* (only as a key turns on: a key that lost its voice waits for a press) */
        if ((on & ~was) >> i & 1u && !pfx_vox[i] && pfx_at(i)->type != FXT_EMPTY) {
            v = pfx_pick(on, busy);
            if (pfx_owner[v]) {          /* taken over: that key quiet (a latched one let go, so it shows) */
                pfx_vox[pfx_owner[v] - 1u] = 0u;
                pfx_latched &= (uint16_t)~(1u << (pfx_owner[v] - 1u));
            }
            pfx_owner[v] = (uint8_t)(i + 1u);
            pfx_vox[i] = (uint8_t)(v + 1u);
            pfx_age[v] = now;
        }
    was = on;
    for (v = 0; v < BRK_PAD_V; v++)
        if (pfx_owner[v]) {
            i = pfx_owner[v] - 1u;
            brk_fx_set_pad(v, pfx_at(i), on >> i & 1u);
            brk_fx_set_fxx(BRK_FX_SLOTS + v, pfxx_at(i));
        }
}

static void arp_pads_changed(void)       /* the pads' table changed (another pack, or its breaks left): all let go */
{
    pfx_held = pfx_latched = 0u;
    pfx_update(plat_ms());
}

static void ly_loop_key(uint32_t i, int down, uint32_t btn, uint32_t now)
{
    uint8_t b = (uint8_t)(1u << i);
    if (down) {
        lk_mode[i] = 1u;
        lk_t[i] = now;
        arp_kind = AK_LOOP;
        if (arp_li != i)
            ly_part = 0u;
        arp_li = (uint8_t)i;
        if (btn & 1u << B_SEL) {         /* SEL + the key: restart from bar 1 at the next bar (a drop) */
            ui.tap_combo = 1u;
            lk_mode[i] = 0u;
            ly_lat |= b;
            brk_ly_restart(i);
        }
        ly_say_loop(i, ly_lat & b ? "ON" : "OFF");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    lk_sent[i] = now;
    if (lk_mode[i] == 1u) {              /* a tap: latched, or let go, at its point (REC: recorded as played) */
        ly_lat ^= b;
        rc_ly_want(i, ly_lat & b, mq.lset[i].quant);
        ly_say_loop(i, ly_lat & b ? "LATCHED" : "OFF");
    } else if (lk_mode[i] == 2u) {       /* held: off as it is let go */
        ly_lat &= (uint8_t)~b;
        rc_ly_want(i, 0, LYQ_NOW);
    }
    lk_mode[i] = 0u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void ly_frame(uint32_t now)       /* every input: a loop key held long enough plays while held */
{
    uint32_t i, hold = (set.ly_hold ? set.ly_hold : 25u) * 10u;
    for (i = 0; i < BRK_LY_LOOPS; i++)
        if (lk_mode[i] == 1u && now - lk_t[i] >= hold) {
            lk_mode[i] = 2u;
            rc_ly_want(i, 1, LYQ_NOW);   /* (in phase, at once) */
            ly_say_loop(i, "HELD");
        }
    {                                    /* the latches as the engine has them (AUTO at PLAY, every loop off at STOP,
                                          * a voice given to another loop): each once its change is in */
        brk_ly_status_t ls;
        brk_ly_status(&ls);
        for (i = 0; i < BRK_LY_LOOPS; i++)
            if (!lk_mode[i] && !(ls.pend >> i & 1u) && now - lk_sent[i] > 100u)
                ly_lat = (uint8_t)((ly_lat & ~(1u << i)) | (ls.on & 1u << i));
    }
}

/* a fill's name: "A RISER" (the scene's letter and name) */
static void fill_name(uint32_t sc, char *t)
{
    t[0] = (char)('A' + sc % MC_SCENES);
    t[1] = ' ';
    t[2] = 0;
    text_cat(t, mc_name(sc));
}
/* black key i shown (as ALGORITHM picks it, or as it is pressed): its kind's view */
static void arp_show(uint32_t i)
{
    uint32_t x, k = bk_kind(i % NPFX, &x);
    /* A black-key selection leaves the PACK accordion and returns ALGORITHM
     * to its normal key-map navigation. */
    pk_nav = 0u;
    if (arp_key != i || arp_kind == AK_PACK)
        ly_part = 0u;
    arp_key = (uint8_t)(i % NPFX);
    if (k == BKK_LOOP) {
        arp_kind = AK_LOOP;
        arp_li = (uint8_t)x;
    } else if (k == BKK_SHOT) {
        arp_kind = AK_SHOT;
        arp_si = (uint8_t)x;
        if (ui.page == PG_ARP) {
            uint8_t f = mq.sset[x % BRK_LY_SHOTS].cut && mq.sset[x % BRK_LY_SHOTS].mode == SHM_ONE ?
                        (uint8_t)x : 0xFFu;
            if (set.transition_fill != f) {
                set.transition_fill = f;
                set_dirty = 1u;
            }
        }
    } else if (k == BKK_FILL) {
        arp_kind = AK_FILL;
        arp_fi = (uint8_t)x;
    } else if (k == BKK_OFF)
        arp_kind = AK_OFF;
    else {
        arp_kind = AK_PAD;
        if (pfx_sel != i) {              /* another key: its view from its first part */
            pfx_sel = (uint8_t)i;
            pfx_part = 0u;
        }
    }
}

/* the ARP keys: the black ones, each what the key map puts on it (the white keys stay the slices). They take the keys
 * they use (kdn, kup lose them) */
static void arp_keys(uint32_t *kdn, uint32_t *kup, uint32_t btn, uint32_t now)
{
    uint32_t i;
    ly_frame(now);
    for (i = 0; i < NPFX; i++) {
        uint32_t b = 1u << i, m = 1u << BK[i], k, x;
        if (*kup & m) {
            pfx_held &= (uint16_t)~b;
            if (arp_bk & m) {
                arp_bk &= ~m;
                *kup &= ~m;
                if (arp_kk[i] == BKK_LOOP && lk_mode[arp_kx[i] % BRK_LY_LOOPS])
                    ly_loop_key(arp_kx[i] % BRK_LY_LOOPS, 0, btn, now);
                else if (arp_kk[i] == BKK_SHOT)
                    rc_ly_hit(arp_kx[i], 0);
            }
        }
        if (!arp_here() || !(*kdn & m))
            continue;
        *kdn &= ~m;
        arp_bk |= m;
        arp_used = 1u;
        k = bk_kind(i, &x);
        arp_kk[i] = (uint8_t)k;
        arp_kx[i] = (uint8_t)x;
        arp_show(i);
        if (k == BKK_LOOP) {             /* a loop: tap or hold (SEL: off at once) */
            ly_loop_key(x, 1, btn, now);
            continue;
        }
        if (k == BKK_SHOT) {             /* (REC: recorded as played) */
            rc_ly_hit(x, 1);
            ly_say_shot(x);
        } else if (k == BKK_FILL) {
            char t[24];
            fill_name(x, t);
            mc_fill(x);
            app_say("FILL", t);
        } else if (k == BKK_OFF)
            app_say("KEY", "NOTHING ON IT");
        else {
            if (btn & 1u << B_SEL) {     /* SEL + the key: latched, or let go */
                pfx_latched ^= (uint16_t)b;
                ui.tap_combo = 1u;
            } else
                pfx_held |= (uint16_t)b;
            pfx_say(i);
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    pfx_update(now);
}
/* the black keys lit (by key): a pad on, a loop on (blinking while it waits for its point), a shot sounding, a fill
 * playing; mid: the keys with a loop, a shot or a fill on them (they glow, the pads don't) */
static uint32_t arp_lit(uint32_t *mid)
{
    brk_ly_status_t ls;
    brk_status_t st;
    uint32_t i, x, k, m = 0u, on = pfx_on();
    brk_ly_status(&ls);
    brk_status(&st);
    *mid = 0u;
    for (i = 0; i < NPFX; i++) {
        k = bk_kind(i, &x);
        if (k == BKK_FX ? on >> i & 1u
            : k == BKK_LOOP ? ls.on >> x & 1u || (ls.pend >> x & 1u && (plat_ms() >> 7 & 1u))
            : k == BKK_SHOT ? ls.shots >> x & 1u
            : k == BKK_FILL ? st.playing && st.mc_scene == (int8_t)x : 0)
            m |= 1u << i;
        if (k != BKK_FX && k != BKK_OFF)
            *mid |= 1u << BK[i];
    }
    return m;
}

/* the pack's own: its name (upper case, 16 at most), how many loops and shots it brought (on or off) */
static void pk_name(char *t)
{
    uint32_t k;
    for (k = 0; pk_pack && k < 16u && pk_pack->name[k] >= ' ' && pk_pack->name[k] < 127; k++)
        t[k] = pk_pack->name[k];
    t[k] = 0;                            /* (a pack without a name, a v1 pack: none; the tab says YOUR BREAKS) */
}
static uint32_t pk_nloops(void)
{
    uint32_t n = pk_loop ? rd32le(pk_loop) : pk_ovly != 0;
    return n > BRK_LY_LOOPS ? BRK_LY_LOOPS : n;
}
static uint32_t pk_nshots(void)
{
    uint32_t n = pk_shot ? rd32le(pk_shot) : 0u;
    return n > BRK_LY_SHOTS ? BRK_LY_SHOTS : n;
}
/* the pack on or off, or another of its themes: everything that follows it (the layer, the colours, the pads) */
static void pack_apply(void)
{
    uint32_t i;
    ly_scan();
    ly_apply();
    theme_apply(pack_on());
    brk_overlay_on(pack_on());
    if (!pack_on())                      /* (its loops let go: none latched, none held) */
        for (i = 0; i < BRK_LY_LOOPS; i++) {
            lk_mode[i] = 0u;
            ly_lat &= (uint8_t)~(1u << i);
        }
    arp_pads_changed();
    ui.redraw |= RG_ALL;
}

/* Number of selectable entries inside each PACK accordion section. */
static uint32_t pk_item_count(uint32_t section)
{
    switch (section % 8u) {
    case 0: return 1u;                         /* overview is a single accordion entry */
    case 1: return pk_them_n ? pk_them_n : 1u;
    case 2: return pk_nloops() ? pk_nloops() : 1u;
    case 3: return pk_pads ? NPFX : 1u;
    case 4: return n_user ? BRK_KEYS : 1u; /* active break's sixteen white-key slices */
    case 5: return pk_patn ? NPAT : 1u;
    case 6: return pk_midi && !pk_midi_invalid ? (pk_midi_tracks ? pk_midi_tracks : 1u) : 1u;
    default: return 1u;
    }
}

/* ALGORITHM on ARP: the key shown (and edited), without playing it: the pack, then the black keys in their order */
static void pk_entry_step(int32_t d)
{
    uint32_t count = pk_item_count(pk_section);
    if (d > 0) {
        if ((uint32_t)pk_item + 1u < count)
            pk_item++;
        else {
            pk_section = (uint8_t)((pk_section + 1u) % 8u);
            pk_item = 0u;
        }
        ly_part = 0u;
        pfx_part = 0u;
    } else {
        if (pk_item)
            pk_item--;
        else {
            pk_section = (uint8_t)((pk_section + 7u) % 8u);
            pk_item = (uint8_t)(pk_item_count(pk_section) - 1u);
        }
        /* Reverse traversal enters the previous item's last nested page. */
        if (pk_section == 2u && pk_nloops())
            ly_part = 1u;
        else if (pk_section == 3u && pk_pads) {
            pfx_sel = (uint8_t)(pk_item % NPFX);
            pfx_part = (uint8_t)(fx_npages(pfx_at(pfx_sel)->type) - 1u);
        } else if (pk_section == 4u && n_user)
            ly_part = 1u;
        else {
            ly_part = 0u;
            pfx_part = 0u;
        }
    }
}

static void arp_select(int32_t d)
{
    uint32_t pk = n_user != 0u, n = pk + NPFX, at;
    if (pk && arp_kind == AK_PACK && pk_nav && ui.page == PG_ARP) {
        if (pk_section == 2u && pk_nloops()) {
            if ((d > 0 && !ly_part) || (d < 0 && ly_part))
                ly_part = (uint8_t)(d > 0);
            else
                pk_entry_step(d);
        } else if (pk_section == 3u && pk_pads) {
            uint32_t pages;
            pfx_sel = (uint8_t)(pk_item % NPFX);
            pages = fx_npages(pfx_at(pfx_sel)->type);
            if ((d > 0 && (uint32_t)pfx_part + 1u < pages) || (d < 0 && pfx_part))
                pfx_part = (uint8_t)((int32_t)pfx_part + (d > 0 ? 1 : -1));
            else
                pk_entry_step(d);
        } else if (pk_section == 4u && n_user) {
            if ((d > 0 && !ly_part) || (d < 0 && ly_part))
                ly_part = (uint8_t)(d > 0);
            else
                pk_entry_step(d);
        } else
            pk_entry_step(d);
        page_say();
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    at = arp_kind == AK_PACK ? 0u : pk + (arp_kind == AK_PAD ? pfx_sel : arp_key) % NPFX;
    at = (at + (d > 0 ? 1u : n - 1u)) % n;
    if (pk && !at) {
        arp_kind = AK_PACK;
        pk_section = 0u;
        pk_item = 0u;
        pk_nav = 1u;
    } else
        arp_show(at - pk);
    ly_part = 0u;
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void arp_next_part(void)          /* ARP again: leave PACK accordion for the key map; otherwise next part */
{
    if (arp_kind == AK_PACK) {
        pk_nav = 0u;
        app_say("PACK", "KEY MAP");
    } else if (arp_kind == AK_FILL || arp_kind == AK_OFF)
        ;
    else if (arp_kind != AK_PAD)
        ly_part ^= 1u;
    else
        pfx_part = (uint8_t)((pfx_part + 1u) % fx_npages(pfx_at(pfx_sel)->type));
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* the shown loop's or shot's knobs: MAIN, MORE (docs/PRD_LAYER.md 3.3) */
static const char *const LYQ_NAME[LYQ_N] = {"NOW", "BEAT", "BAR", "LOOP"};
static const char *const SHQ_NAME[SHQ_N] = {"OFF", "1/16", "BEAT"};
static const char *const SHM_NAME[SHM_N] = {"ONE", "GATE", "LOOP"};
static const char *ly_knob_name(uint32_t i)
{
    if (arp_kind == AK_PACK) {
        static const char *const P[4] = {"ACTIVE", "THEME", "AUTO", ""};
        static const char *const L[2][4] = {{"LEVEL", "FILTER", "QUANT", "AUTO"}, {"BARS", "FROM", "GROUP", ""}};
        if (pk_section == 2u)
            return pk_nloops() ? L[ly_part ? 1u : 0u][i & 3u] : "";
        if (pk_section == 3u) {
            if (!pk_pads)
                return "";
            pfx_sel = (uint8_t)(pk_item % NPFX);
            return fx_param_name(fxk(), (int)i);
        }
        if (pk_section == 1u)
            return i == 0u && pk_them_n ? "THEME" : "";
        if (pk_section == 4u) {
            static const char *const K[2][4] = {
                {"LENGTH", "PITCH", "START", "MODE"},
                {"EFFECT", "AMOUNT", "TONE", "LEVEL"}
            };
            return n_user ? K[ly_part ? 1u : 0u][i & 3u] : "";
        }
        return pk_section == 0u ? P[i & 3u] : "";
    }
    if (arp_kind == AK_FILL || arp_kind == AK_OFF)   /* (a fill is the pack builder's: nothing to turn) */
        return "";
    static const char *const N[4][4] = {{"LEVEL", "FILTER", "QUANT", "AUTO"}, {"BARS", "FROM", "GROUP", ""},
                                        {"LEVEL", "PITCH", "DECAY", "BREAK"}, {"MODE", "CHOKE", "QUANT", ""}};
    return N[(arp_kind == AK_SHOT) * 2u + ly_part][i & 3u];
}
static void ly_value(uint32_t i, char *t)
{
    t[0] = 0;
    if (arp_kind == AK_FILL || arp_kind == AK_OFF)
        return;
    if (arp_kind == AK_PACK) {           /* section-aware PACK controls */
        if (pk_section == 2u) {
            uint8_t kind = arp_kind, li = arp_li;
            if (!pk_nloops())
                return;
            arp_kind = AK_LOOP;
            arp_li = (uint8_t)(pk_item % BRK_LY_LOOPS);
            ly_value(i, t);
            arp_kind = kind;
            arp_li = li;
            return;
        }
        if (pk_section == 3u) {
            if (!pk_pads)
                return;
            pfx_sel = (uint8_t)(pk_item % NPFX);
            fx_value(fxk(), (int)i, t);
            return;
        }
        if (pk_section == 1u) {
            if (i == 0u) {
                int_text((int32_t)pk_item + 1, t);
                text_cat(t, "/");
                int_text((int32_t)pk_them_n, t + text_len(t));
                text_cat(t, pk_item == pk_theme() ? " ACTIVE" : " SELECT");
            }
            return;
        }
        if (pk_section == 4u && n_user) {
            if (ly_part)
                slx_knob_value((int)pk_item, (int)i, t);
            else
                key_knob_value((int)pk_item, (int)i, t);
            return;
        }
        if (pk_section != 0u || !n_user)
            return;
        if (i == 0u)
            text_cat(t, pack_on() ? "ON" : "OFF");
        else if (i == 1u && pk_them_n > 1u) {
            int_text((int32_t)pk_theme() + 1, t);
            text_cat(t, "/");
            int_text((int32_t)pk_them_n, t + text_len(t));
        } else if (i == 1u)
            text_cat(t, pk_them ? "1" : "-");
        else if (i == 2u)
            text_cat(t, !pk_nloops() ? "-" : mq.lset[0].au ? "ON" : "OFF");
        return;
    }
    if (arp_kind == AK_LOOP) {
        const ly_lset_t *l = &mq.lset[arp_li % BRK_LY_LOOPS];
        int32_t v = ly_part ? (i == 0u ? (int32_t)(l->wbars ? l->wbars : lyL[arp_li].bars) : (int32_t)l->wstart + 1)
                    : i == 0u ? (int32_t)l->level : i == 1u ? (int32_t)l->filter : 0;
        if (ly_part && i == 2u) {        /* its group (LY-004): another of its group stops it at its point */
            t[0] = (char)('A' + (l->rsv[0] & 3u));
            t[1] = 0;
            return;
        }
        if (ly_part && i > 1u)
            return;
        if (!ly_part && i == 2u)
            text_cat(t, LYQ_NAME[l->quant % LYQ_N]);
        else if (!ly_part && i == 3u)
            text_cat(t, l->au ? "ON" : "OFF");
        else if (!ly_part && i == 1u && !v)
            text_cat(t, "OPEN");
        else {
            if (!ly_part && i == 1u)
                text_cat(t, v < 0 ? "LP " : "HP ");
            int_text(v < 0 ? -v : v, t + (!ly_part && i == 1u ? 3 : 0));
            if (!ly_part && !i)
                text_cat(t, "%");
        }
        return;
    }
    {
        const ly_sset_t *h = &mq.sset[arp_si % BRK_LY_SHOTS];
        if (ly_part) {
            if (i == 0u)
                text_cat(t, SHM_NAME[h->mode % SHM_N]);
            else if (i == 1u && h->choke)
                int_text(h->choke, t);
            else if (i == 1u)
                text_cat(t, "OFF");
            else if (i == 2u)
                text_cat(t, SHQ_NAME[h->quant % SHQ_N]);
        } else if (i == 0u) {
            int_text(h->level, t);
            text_cat(t, "%");
        } else if (i == 1u) {
            if (h->pitch > 0)
                text_cat(t, "+");
            int_text(h->pitch, t + (h->pitch > 0));
        } else if (i == 2u) {
            if (h->decay)
                int_text(h->decay, t);
            else
                text_cat(t, "OFF");
        } else
            text_cat(t, h->cut ? "CUT" : "OVER");
    }
}
static int32_t step_to(int32_t v, int32_t d, int32_t lo, int32_t hi) { return clamp(v + (d > 0 ? 1 : -1), lo, hi); }
static void ly_turn(uint32_t i, int32_t d)
{
    char t[16];
    if (arp_kind == AK_FILL || arp_kind == AK_OFF)
        return;
    if (arp_kind == AK_PACK) {           /* controls follow the expanded section and selected submenu item */
        if (pk_section == 2u) {
            uint8_t kind = arp_kind, li = arp_li;
            if (!pk_nloops())
                return;
            arp_kind = AK_LOOP;
            arp_li = (uint8_t)(pk_item % BRK_LY_LOOPS);
            ly_turn(i, d);
            arp_kind = kind;
            arp_li = li;
            return;
        }
        if (pk_section == 3u) {
            if (!pk_pads)
                return;
            pfx_sel = (uint8_t)(pk_item % NPFX);
            fx_knob_turn(fxk(), (int)i, d);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        }
        if (pk_section == 1u) {
            if (i == 0u && pk_them_n > 1u && pk_item != pk_theme()) {
                mq.ly_rsv[1] = (uint8_t)pk_item;
                theme_apply(pack_on());
                app_say("THEME", "APPLIED");
                changed();
                ui.redraw |= RG_ALL;
            }
            return;
        }
        if (pk_section == 4u && n_user) {
            if (ly_part)
                slx_knob_turn((int)pk_item, (int)i, d);
            else {
                uint8_t key_layer = ui.key_layer;
                ui.key_layer = 0u;       /* PACK's MAIN page always edits the slice loop, not its FX overlay */
                key_knob_turn((int)pk_item, (int)i, d);
                ui.key_layer = key_layer;
            }
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        }
        if (pk_section != 0u || !n_user)
            return;
        if (i == 0u) {
            if ((d > 0) == pack_on())
                return;
            mq.ly_rsv[2] = (uint8_t)(d > 0 ? mq.ly_rsv[2] & ~PK_OFF : mq.ly_rsv[2] | PK_OFF);
            pack_apply();
        } else if (i == 1u && pk_them_n > 1u) {
            mq.ly_rsv[1] = (uint8_t)step_to((int32_t)pk_theme(), d, 0, (int32_t)pk_them_n - 1);
            theme_apply(pack_on());
            ui.redraw |= RG_ALL;
        } else if (i == 2u && pk_nloops()) {
            mq.lset[0].au = d > 0;
            brk_ly_loop_cfg(0, ly_lcfg(0));
        } else
            return;
        ly_value(i, t);
        app_say(ly_knob_name(i), t);
        changed();
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (arp_kind == AK_LOOP) {
        ly_lset_t *l = &mq.lset[arp_li % BRK_LY_LOOPS], p;
        int32_t bars = (int32_t)lyL[arp_li].bars;
        if (ui.btn & 1u << B_SEL) {      /* SEL + a knob: back to the pack's (LY-022) */
            ly_lset_of(arp_li % BRK_LY_LOOPS, &p);
            if (ly_part && i == 0u)
                l->wbars = p.wbars;
            else if (ly_part && i == 1u)
                l->wstart = p.wstart;
            else if (ly_part && i == 2u)
                l->rsv[0] = p.rsv[0];
            else if (ly_part)
                return;
            else if (i == 0u)
                l->level = p.level;
            else if (i == 1u)
                l->filter = p.filter;
            else if (i == 2u)
                l->quant = p.quant;
            else
                l->au = p.au;
        } else if (ly_part) {
            if (i == 0u)
                l->wbars = (uint8_t)step_to(l->wbars ? l->wbars : bars, d, 1, bars > 16 ? 16 : bars);
            else if (i == 1u)
                l->wstart = (uint8_t)step_to(l->wstart, d, 0, bars - 1 < 15 ? bars - 1 : 15);
            else if (i == 2u)
                l->rsv[0] = (uint8_t)step_to(l->rsv[0] & 3u, d, 0, 3);
            else
                return;
        } else if (i == 0u)
            l->level = (uint8_t)clamp((int32_t)l->level + d * 2, 0, 100);
        else if (i == 1u)
            l->filter = (int8_t)clamp((int32_t)l->filter + d, -50, 50);
        else if (i == 2u)
            l->quant = (uint8_t)step_to(l->quant, d, 0, LYQ_N - 1);
        else
            l->au = d > 0;
        brk_ly_loop_cfg(arp_li, ly_lcfg(arp_li));
    } else {
        ly_sset_t *h = &mq.sset[arp_si % BRK_LY_SHOTS], p;
        if (ui.btn & 1u << B_SEL) {      /* SEL + a knob: back to the pack's (LY-022) */
            ly_sset_of(arp_si % BRK_LY_SHOTS, &p);
            if (ly_part && i == 0u)
                h->mode = p.mode;
            else if (ly_part && i == 1u)
                h->choke = p.choke;
            else if (ly_part && i == 2u)
                h->quant = p.quant;
            else if (ly_part)
                return;
            else if (i == 0u)
                h->level = p.level;
            else if (i == 1u)
                h->pitch = p.pitch;
            else if (i == 2u)
                h->decay = p.decay;
            else
                h->cut = p.cut;
        } else if (ly_part) {
            if (i == 0u)
                h->mode = (uint8_t)step_to(h->mode, d, 0, SHM_N - 1);
            else if (i == 1u)
                h->choke = (uint8_t)step_to(h->choke, d, 0, 4);
            else if (i == 2u)
                h->quant = (uint8_t)step_to(h->quant, d, 0, SHQ_N - 1);
            else
                return;
        } else if (i == 0u)
            h->level = (uint8_t)clamp((int32_t)h->level + d * 2, 0, 100);
        else if (i == 1u)
            h->pitch = (int8_t)clamp((int32_t)h->pitch + d, -24, 24);
        else if (i == 2u)
            h->decay = (uint8_t)clamp((int32_t)h->decay + d, 0, 31);
        else
            h->cut = d > 0;
        brk_ly_shot_cfg(arp_si, ly_scfg(arp_si));
    }
    ly_value(i, t);
    app_say(ly_knob_name(i), t);
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* PRESETS on a black key that plays a loop or a shot: which of the pack's loops or shots it plays (LY-021), kept with
 * the pack's edits (mq.ly_key); back on the map's own: the pack's again. The settings stay each sample's own */
static void ly_presets(int32_t d)
{
    uint32_t loop = arp_kind == AK_LOOP, n = loop ? ly_nl : ly_ns, x = loop ? arp_li : arp_si, own, k, j;
    const uint8_t *e = pk_kmap && arp_key < NPFX ? pk_kmap + 4u * arp_key : 0;
    if (!n || (arp_kind != AK_LOOP && arp_kind != AK_SHOT))
        return;
    for (j = 0, k = x; j < n; j++) {     /* the next one there is (a loop with no audio: passed) */
        k = (k + (d > 0 ? 1u : n - 1u)) % n;
        if (loop ? lyL[k].d != 0 : lyS[k].d != 0)
            break;
    }
    own = e ? e[1] : 0xFFu;
    mq.ly_key[arp_key % NPFX] = (uint8_t)(k == own ? 0u : k + 1u);
    arp_show(arp_key);
    if (loop)
        ly_say_loop(k, mq.ly_key[arp_key % NPFX] ? "ON THIS KEY" : "THE PACK'S");
    else
        ly_say_shot(k);
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* SEL + FX on ARP with an effect pad shown: what it works on (LY-035): the whole MIX, the LAYER (the loops and the
 * shots alone) or the BREAK (all but the layer) */
static void pad_target_step(void)
{
    brk_fxslot_t *f = pfx_at(pfx_sel);
    char t[12] = "PAD ";
    f->rsv[0] = (uint8_t)((f->rsv[0] + 1u) % PAD_TO_N);
    int_text((int32_t)pfx_sel + 1, t + 4);
    text_cat(t, " ON");
    app_say(t, PAD_TO_NAME[f->rsv[0]]);
    pfx_update(plat_ms());
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* "4 BREAKS", appended */
static void count_cat(char *t, uint32_t n, const char *one, const char *many)
{
    if (t[0])
        text_cat(t, "  ");
    int_text((int32_t)n, t + text_len(t));
    text_cat(t, " ");
    text_cat(t, n == 1u ? one : many);
}
/* the PACK tab (88..191): the pack's name large in its colours, its author, its themes' swatch; what it holds; its
 * overlay, L1-L4, each its bars, its place and AUTO; off: what that means */
static const char *const PK_SECTION[8] = {
    "OVERVIEW", "THEMES", "OVERLAY", "FX PADS", "SLICES", "PATTERNS", "MIDI", "MACROS"
};
/* The pack's selected section: compact, real metadata in the strip below its identity. */
static void pk_section_detail(uint32_t section)
{
    char t[48];
    uint32_t i;
    t[0] = 0;
    cv_text(4, 25, &FONT_XS, PK_SECTION[section % 8u], C_HI);
    switch (section % 8u) {
    case 0:
        if (n_user) count_cat(t, n_user, "BREAK", "BREAKS");
        if (pk_nloops()) count_cat(t, pk_nloops(), "LOOP", "LOOPS");
        if (pk_nshots()) count_cat(t, pk_nshots(), "SHOT", "SHOTS");
        if (pk_pads) text_cat(t, "  FX PADS");
        if (pk_scne) text_cat(t, "  SCENES");
        if (pk_patn) count_cat(t, NPAT, "PATTERN", "PATTERNS");
        if (pk_midi && !pk_midi_invalid) count_cat(t, pk_midi_tracks, "MIDI TRACK", "MIDI TRACKS");
        if (!t[0]) text_cat(t, "NO CONTENT");
        cv_text(4, 38, &FONT_XS, t, C_WHITE);
        break;
    case 1:
        if (pk_them_n) {
            int_text((int32_t)pk_item + 1, t);
            text_cat(t, " / ");
            int_text((int32_t)pk_them_n, t + text_len(t));
            text_cat(t, " THEMES  ·  ");
            text_cat(t, pk_item == pk_theme() ? "ACTIVE" : "TURN K1 TO APPLY");
        } else text_cat(t, "FM-1 DEFAULT THEME");
        cv_text(4, 38, &FONT_XS, t, C_WHITE);
        if (pk_them) {
            const uint8_t *c = pk_them + 16u * (pk_item % pk_them_n);
            for (i = 0; i < 8u; i++)
                cv_rect(4 + (int32_t)i * 29, 46, 26, 5,
                        (uint16_t)(c[2u * i] | c[2u * i + 1u] << 8));
        }
        break;
    case 2:
        if (pk_nloops()) {
            char v[16];
            const ly_lset_t *l = &mq.lset[pk_item % BRK_LY_LOOPS];
            text_cat(t, "L");
            int_text((int32_t)pk_item + 1, t + text_len(t));
            text_cat(t, "  ");
            text_cat(t, lyL[pk_item % BRK_LY_LOOPS].name);
            text_cat(t, "  ");
            int_text((int32_t)lyL[pk_item % BRK_LY_LOOPS].bars, t + text_len(t));
            text_cat(t, " BARS");
            cv_text(4, 38, &FONT_XS, t, C_WHITE);
            t[0] = 0;
            int_text((int32_t)l->level, t);
            text_cat(t, "% LEVEL  ·  ");
            if (!l->filter) text_cat(t, "FILTER OPEN");
            else {
                text_cat(t, l->filter < 0 ? "LP " : "HP ");
                int_text(l->filter < 0 ? -l->filter : l->filter, v);
                text_cat(t, v);
            }
            cv_text(4, 46, &FONT_XS, t, C_GRAY);
        } else {
            cv_text(4, 38, &FONT_XS, "NO OVERLAY LOOPS", C_GRAY);
            cv_text(4, 46, &FONT_XS, "NO LOOP CONTROLS AVAILABLE", C_DIM);
        }
        break;
    case 3:
        if (pk_pads) {
            char v[16];
            pfx_sel = (uint8_t)(pk_item % NPFX);
            int_text((int32_t)pk_item + 1, t);
            text_cat(t, "  ");
            text_cat(t, BRK_FXT_NAME[pfx_at(pfx_sel)->type % BRK_NFXT]);
            cv_text(4, 38, &FONT_XS, t, C_WHITE);
            if (pfx_at(pfx_sel)->type == FXT_EMPTY)
                cv_text(4, 46, &FONT_XS, "EMPTY PAD  ·  NO CONTROLS", C_DIM);
            else {
                t[0] = 0;
                text_cat(t, fx_param_name(fxk(), 0));
                text_cat(t, " ");
                fx_value(fxk(), 0, v);
                text_cat(t, v);
                text_cat(t, "  MIX ");
                fx_value(fxk(), 3, v);
                text_cat(t, v);
                cv_text(4, 46, &FONT_XS, t, C_GRAY);
            }
        } else {
            cv_text(4, 38, &FONT_XS, "NO PACK EFFECT PADS", C_WHITE);
        }
        break;
    case 4:
        if (n_user) {
            char v[48];
            int_text((int32_t)pk_item + 1, t);
            text_cat(t, "/16  ");
            if (ly_part) {
                slx_knob_value((int)pk_item, 0, v);
                text_cat(t, "SLICE FX  ");
                text_cat(t, v);
                cv_text(4, 38, &FONT_XS, t, C_WHITE);
                slx_knob_value((int)pk_item, 1, v);
                text_cat(v, " AMT  ");
                slx_knob_value((int)pk_item, 2, t);
                text_cat(v, t);
                text_cat(v, " TONE  ");
                slx_knob_value((int)pk_item, 3, t);
                text_cat(v, t);
                text_cat(v, " LVL");
                cv_text(4, 46, &FONT_XS, v, C_GRAY);
            } else {
                text_cat(t, "SLICE  ");
                key_knob_value((int)pk_item, 0, v);
                text_cat(t, v);
                cv_text(4, 38, &FONT_XS, t, C_WHITE);
                key_knob_value((int)pk_item, 1, v);
                text_cat(v, " PITCH  ");
                key_knob_value((int)pk_item, 2, t);
                text_cat(v, t);
                text_cat(v, " START  ");
                key_knob_value((int)pk_item, 3, t);
                text_cat(v, t);
                text_cat(v, " MODE");
                cv_text(4, 46, &FONT_XS, v, C_GRAY);
            }
        } else {
            cv_text(4, 38, &FONT_XS, "NO BREAKS IN PACK", C_GRAY);
            cv_text(4, 46, &FONT_XS, "SLICE CONTROLS UNAVAILABLE", C_DIM);
        }
        break;
    case 5:
        if (pk_patn) {
            const pat_t *p = &pats.p[pk_item % NPAT];
            uint32_t hits = 0u, lane;
            for (lane = 0; lane < NLANES; lane++) {
                uint16_t bits = p->lane[lane];
                while (bits) { hits += bits & 1u; bits >>= 1; }
            }
            int_text((int32_t)pk_item + 1, t);
            text_cat(t, "/");
            int_text(NPAT, t + text_len(t));
            text_cat(t, "  ");
            int_text((int32_t)p->bars, t + text_len(t));
            text_cat(t, " BAR  ·  ");
            int_text((int32_t)p->n, t + text_len(t));
            text_cat(t, " EVENTS");
            cv_text(4, 38, &FONT_XS, t, C_WHITE);
            t[0] = 0;
            text_cat(t, "NEXT ");
            if (p->next == RC_SELF) text_cat(t, "LOOP");
            else { int_text((int32_t)p->next + 1, t + text_len(t)); }
            text_cat(t, "  QUANT ");
            int_text((int32_t)p->quant, t + text_len(t));
            text_cat(t, "%  ·  ");
            int_text((int32_t)hits, t + text_len(t));
            text_cat(t, " LANE HITS");
            cv_text(4, 46, &FONT_XS, t, C_GRAY);
        } else {
            cv_text(4, 38, &FONT_XS, "NO RECORDED PATTERNS IN PACK", C_GRAY);
            cv_text(4, 46, &FONT_XS, "RECORDINGS ARE READ ONLY HERE", C_DIM);
        }
        break;
    case 6:
        if (pk_midi && !pk_midi_invalid) {
            text_cat(t, "TRACK ");
            int_text((int32_t)pk_item + 1, t + text_len(t));
            text_cat(t, " / ");
            int_text((int32_t)pk_midi_tracks, t + text_len(t));
            cv_text(4, 38, &FONT_XS, t, C_WHITE);
            cv_text(4, 46, &FONT_XS, "MIDI TRACK DATA  ·  READ ONLY", C_GRAY);
        } else
            cv_text(4, 38, &FONT_XS, pk_midi_invalid ? "MIDI DATA INVALID" : "NO MIDI DATA IN PACK",
                    pk_midi_invalid ? C_AMB : C_GRAY);
        break;
    default:
        cv_text(4, 38, &FONT_XS, "NO MACRO DATA IN THIS PACK", C_GRAY);
        cv_text(4, 46, &FONT_XS, "NO UNBACKED CONTROLS SHOWN", C_DIM);
        break;
    }
}
/* The PACK view owns the same 44..191 viewport as the FX accordion. It deliberately
 * has no break waveform, slicer strip or remnants from another page. The open
 * section takes 70 px; its seven folded neighbours take 11 px each across strips. */
/* Compact PACK section: one line, like a folded FX slot. */
static void pk_draw_row(uint32_t i, int32_t y)
{
    const char *hint = i == 0u ? "INFO" : i == 1u ? (pk_them_n ? "THEMES" : "DEFAULT") :
        i == 2u ? (pk_nloops() ? "L1-L4" : "EMPTY") : i == 3u ? (pk_pads ? "READY" : "EMPTY") :
        i == 4u ? "WHITE KEYS" : i == 5u ? (pk_patn ? "READY" : "EMPTY") :
        i == 6u ? (pk_midi && !pk_midi_invalid ? "READY" : "EMPTY") : "NO DATA";
    cv_rect(2, y, 236, 10, C_BLACK);
    cv_text(8, y, &FONT_T, PK_SECTION[i], C_GRAY);
    cv_text(234 - text_w(&FONT_T, hint), y, &FONT_T, hint, C_DIM);
    cv_rect(7, y + 10, 229, 1, C_LINE);
}

/* The expanded PACK section gets the same 70 px footprint as an open FX slot.
 * Its four real controls are shown in the lower part; folded neighbours stay 11 px. */
static void pk_draw_controls(void)
{
    uint32_t i, any = 0u;
    char v[48];
    for (i = 0; i < 4u; i++) {
        const char *name = ly_knob_name(i);
        int32_t x = 5 + (int32_t)i * 60;
        if (name && name[0]) {
            any++;
            ly_value(i, v);
            cv_text(x, 1, &FONT_T, name, C_GRAY);
            cv_text(x, 10, &FONT_XS, v[0] ? v : "-", C_WHITE);
        }
    }
    if (!any)
        cv_text(6, 5, &FONT_T, "NO EDITABLE CONTROLS IN THIS SECTION", C_DIM);
}

static void draw_pack(void)
{
    uint32_t i, n = 0u, on = pack_on();
    char t[32], author[20], item[20] = "ITEM ";
    pk_name(t);
    if (!t[0]) text_cat(t, n_user ? "YOUR BREAKS" : "NO PACK");

    /* Open item: 52 px of identity/detail plus 18 px of live knob context = 70 px. */
    cv_begin(240, 52, C_BLACK);
    cv_rect(0, 0, 240, 52, C_BLACK);
    cv_rect(0, 0, 3, 52, C_HI);
    cv_text(8, 1, &FONT_B, t, on ? C_HI : C_WHITE);
    cv_text(236 - text_w(&FONT_XS, on ? "ACTIVE" : "PACK OFF"), 3, &FONT_XS,
            on ? "ACTIVE" : "PACK OFF", on ? C_HI : C_AMB);
    author[0] = 0;
    if (pk_pack) {
        for (i = 0; i < 16u && pk_pack->author[i] >= ' ' && pk_pack->author[i] < 127; i++)
            author[i] = pk_pack->author[i];
        author[i] = 0;
    }
    if (!author[0]) text_cat(author, "USER PACK");
    cv_text(8, 13, &FONT_XS, "BY", C_DIM);
    cv_text(24, 13, &FONT_XS, author, C_GRAY);
    cv_rect(8, 22, 228, 1, C_LINE);
    pk_section_detail(pk_section);
    int_text((int32_t)pk_item + 1, item + 5);
    text_cat(item, "/");
    int_text((int32_t)pk_item_count(pk_section), item + text_len(item));
    cv_text(234 - text_w(&FONT_XS, item), 25, &FONT_XS, item, C_HI);
    cv_blit(0, 44u);

    /* Finish the open row (18 px), then three folded neighbours. */
    cv_begin(240, 52, C_BLACK);
    pk_draw_controls();
    for (i = 0; i < 8u; i++)
        if (i != pk_section && n < 3u)
            pk_draw_row(i, 18 + (int32_t)n++ * 11);
    cv_blit(0, 96u);

    /* The remaining four folded neighbours complete the same 147 px stack as FX. */
    cv_begin(240, 44, C_BLACK);
    for (i = 0; i < 8u; i++)
        if (i != pk_section && n < 7u)
            pk_draw_row(i, (int32_t)(n++ - 3u) * 11);
    cv_blit(0, 148u);
}
/* black key i as the key map shows it, into t: "S3 BOMBA", "L1 OVERLAY", "A RISER", "REVERB", "-" */
static const char *const KK_TAG[BKK_N] = {"", "L", "S", "", ""};
static void key_label(uint32_t i, char *t)
{
    uint32_t x, k = bk_kind(i, &x);
    t[0] = 0;
    if (k == BKK_LOOP || k == BKK_SHOT) {
        text_cat(t, KK_TAG[k]);
        int_text((int32_t)x + 1, t + text_len(t));
        text_cat(t, " ");
        text_cat(t, k == BKK_LOOP ? lyL[x].name : lyS[x].name);
    } else if (k == BKK_FILL)
        fill_name(x, t);
    else if (k == BKK_OFF)
        text_cat(t, "-");
    else
        text_cat(t, BRK_FXT_NAME[pfx_at(i)->type % BRK_NFXT]);
}
/* the ARP page's picture with a loop, a shot, a fill or an empty key shown (88..191). Above: the key map, the eleven
 * black keys and what each plays (lit as it sounds, the shown one white); below: the shown key, its state */
static void draw_layer(void)
{
    brk_ly_status_t ls;
    uint32_t i, mid, lit;
    char t[24];
    if (arp_kind == AK_PACK) {
        draw_pack();
        return;
    }
    brk_ly_status(&ls);
    lit = arp_lit(&mid);
    cv_begin(240, 52, C_BLACK);
    for (i = 0; i < NPFX; i++) {         /* three columns of four rows: 1-4, 5-8, 9-11 */
        int32_t x = (int32_t)(i / 4u) * 80, y = (int32_t)(i % 4u) * 13;
        uint32_t k, at;
        int sel = arp_key == i && arp_kind != AK_PAD;
        k = bk_kind(i, &at);
        int_text((int32_t)i + 1, t);
        cv_text(x + 2, y, &FONT_T, t, sel ? C_WHITE : C_DIM);
        key_label(i, t);
        cv_text(x + 16, y, &FONT_T, t, lit >> i & 1u ? C_HI : sel ? C_WHITE : k == BKK_FX ? C_DIM : C_GRAY);
        if (sel)
            cv_rect(x + 16, y + 11, 60, 1, C_WHITE);
    }
    cv_blit(0, 88u);
    cv_begin(240, 52, C_BLACK);
    t[0] = 0;
    text_cat(t, "KEY ");
    int_text((int32_t)arp_key + 1, t + 4);
    cv_text(4, 0, &FONT_XS, t, C_DIM);
    key_label(arp_key, t);
    cv_text(40, 0, &FONT_T, t, C_WHITE);
    if (arp_kind == AK_LOOP) {           /* its place in its window, and whether it waits for its point */
        uint32_t on = ls.on >> arp_li & 1u, pe = ls.pend >> arp_li & 1u;
        int_text((int32_t)lyL[arp_li].bars, t);
        text_cat(t, " BARS");
        cv_text(4, 18, &FONT_XS, t, C_DIM);
        cv_rect(60, 22, 120, 6, C_BLOCK);
        if (on)
            cv_rect(60 + (int32_t)(ls.ph[arp_li] * 120u / 256u), 21, 2, 8, C_HI);
        cv_text(186, 18, &FONT_XS, pe ? "NEXT" : ly_lat >> arp_li & 1u ? "LATCHED" : on ? "HELD" : "TAP OR HOLD",
                pe ? C_AMB : on ? C_HI : C_DIM);
    } else if (arp_kind == AK_SHOT) {
        const ly_sset_t *h = &mq.sset[arp_si % BRK_LY_SHOTS];
        cv_text(4, 18, &FONT_XS, h->cut ? "CUTS THE BREAK" : SHM_NAME[h->mode % SHM_N], h->cut ? C_AMB : C_DIM);
        if (ls.shots >> arp_si & 1u)
            cv_text(186, 18, &FONT_XS, "ON", C_HI);
    } else if (arp_kind == AK_FILL) {    /* a scene once, on the next beat, then back */
        const mc_scene_t *sc = &mcs.sc[arp_fi % MC_SCENES];
        int_text(sc->bars < 1u ? 1 : (int32_t)sc->bars, t);
        text_cat(t, sc->bars > 1u ? " BARS ONCE" : " BAR ONCE");
        cv_text(4, 18, &FONT_XS, t, C_DIM);
        if (lit >> arp_key & 1u)
            cv_text(186, 18, &FONT_XS, "ON", C_HI);
    } else
        cv_text(4, 18, &FONT_XS, "NOTHING ON THIS KEY", C_DIM);
    cv_text(4, 36, &FONT_XS, arp_kind == AK_SHOT && set.transition_fill == arp_si ? "BREAK FILL SELECTED" :
            "WHITE KEYS: THE SLICES", C_DIM);
    cv_blit(0, 140u);
}
static const char *pfx_short(uint32_t i) /* the foot's label: the key's effect in three letters (FILTER its mode) */
{
    static const char *const FX3[BRK_NFXT] = {"-", "LP", "CRN", "DRV", "PCH", "FLG", "RNG", "TRM", "VRB", "DLY", "EQ",
                                              "TPE", "MB", "CLP", "BGT"};
    const brk_fxslot_t *s = pfx_at(i);
    if (s->type == FXT_FILTER)
        return s->p[2] < 0.33f ? "LP" : s->p[2] < 0.67f ? "BP" : "HP";
    return FX3[s->type % BRK_NFXT];
}
/* the foot's label for black key i: its effect's three letters, L1, S3, a fill's scene letter, nothing; *k its kind */
static const char *key_short(uint32_t i, char *t, uint32_t *k)
{
    uint32_t x;
    *k = bk_kind(i, &x);
    t[0] = 0;
    if (*k == BKK_FX)
        return pfx_short(i);
    if (*k == BKK_LOOP || *k == BKK_SHOT) {
        text_cat(t, KK_TAG[*k]);
        int_text((int32_t)x + 1, t + 1);
    } else if (*k == BKK_FILL) {
        t[0] = (char)('A' + x % MC_SCENES);
        t[1] = 0;
    }
    return t;
}
